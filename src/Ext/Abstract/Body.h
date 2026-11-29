// ============================================================================
// - Game stable-ID entity store (hybrid with entt)   [v2]
//
// Mental model
//   StableId      permanent identity: saves, replays, lockstep, scripts.
//   GameEntity    pooled "stable object". Owns the StableId + the entt handle.
//   entt::entity  storage handle for components. Can be attached / detached.
//                 Never save, sort or compare it: entt recycles + versions it.
//   EntityRef     weak handle (intrusive observer list). Auto-invalidates when
//                 the target is destroyed; can also react to Cloak / Limbo.
//   EntityStore   pool + ordered slots + id lookup + owner index + barrier.
//
// Determinism contract (lockstep)
//   1. Iteration is ALWAYS ascending StableId (ordered slots, see below).
//   2. id_lookup_ is lookup-only. NEVER iterate it: unordered_map order differs
//      between standard libraries, which would desync MSVC vs libstdc++ peers.
//   3. Authoritative state (entity fields) is saved + hashed. Derived state
//      (slots' tombstones, id_lookup_, owned_ lists, observers, ecs_ handle)
//      is never saved or hashed and can be rebuilt (rebuild_indexes()).
//   4. Sim state is integers only (leptons). Floats can differ across
//      compilers / CPUs and silently desync.
//
// Design ideas borrowed from the Vera20K review (written fresh, no code copied):
//   - ordered slots with tombstones + lazy compaction (no swap-and-pop)
//   - owner / category are written only by the store, which keeps a per
//     (owner, category) ascending id index
//   - derived-vs-authoritative split, state hash, invariant checker
//
// Requirements
//   - C++17 or newer (entt 4.x needs C++20).
//   - The entt::registry passed to EntityStore must OUTLIVE the store.
//
// Typical frame
//   for (GameEntity* e : store.active_entities()) { ...logic...; store.queue_destroy(id); }
//   store.flush_removals();   // end-of-tick barrier, deterministic order
// ============================================================================
#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <new>
#include <unordered_map>
#include <utility>
#include <vector>

#include <Lib/entt/entt.hpp>
#include <Utilities/Forked.h>
#include <Utilities/Synced.h>

using StableId = uint64_t;
constexpr StableId INVALID_STABLE_ID = 0;

class EntityStore;
class EntityRef;

// ============================================================================
// 1. Detach reasons (why a reference is being notified)
// ============================================================================
enum class DetachReason : uint8_t
{
	Cloaked,    // Target became untargetable, still alive in memory
	Destroyed   // Target is dead and about to be freed to the pool
};

// ============================================================================
// 2. DetachHandler (zero-overhead callback: plain function pointer + owner)
// ============================================================================
struct DetachHandler
{
	using CallbackFn = bool (*)(void* owner, StableId target_id, DetachReason reason);

	void* owner = nullptr;
	CallbackFn fn = nullptr;

	// Bind a member function at compile time (no std::function, no allocation):
	//     DetachHandler::bind<MyTurret, &MyTurret::on_target_event>(this)
	// The member must be:  bool T::on_target_event(StableId, DetachReason)
	// Return value: true = "detach me", false = "stay attached".
	// NOTE: `instance` must be at its FINAL address. If the owner is
	// relocated (vector growth, move), rebind with set_detach_handler().
	template<typename T, bool (T::* Method)(StableId, DetachReason)>
	static constexpr DetachHandler bind(T* instance) noexcept
	{
		return DetachHandler {
			instance,
			[](void* ctx, StableId id, DetachReason reason) -> bool
 {
return (static_cast<T*>(ctx)->*Method)(id, reason);
}
		};
	}

	// Ask the handler what to do. With no callback bound, the default is to
	// detach only when the target goes away (Cloaked / Limboed). Reappear
	// events (Uncloaked / Unlimboed) never detach by default.
	// Destroyed always detaches no matter what is returned (see EntityRef).
	bool invoke(StableId id, DetachReason reason) const
	{
		if (fn) return fn(owner, id, reason);
		return false;
	}
};

// ============================================================================
// 3. StableIdHash (splitmix64 finalizer: monotonic ids -> well spread buckets)
// ============================================================================
struct StableIdHash
{
	size_t operator()(StableId x) const noexcept
	{
		x ^= x >> 30;
		x *= 0xbf58476d1ce4e5b9ULL;
		x ^= x >> 27;
		x *= 0x94d049bb133111ebULL;
		x ^= x >> 31;
		return static_cast<size_t>(x);
	}
};

// ============================================================================
// 4. StateHasher (FNV-1a over fixed-width little-endian bytes)
// ============================================================================
// Platform independent on purpose: it never hashes raw memory, padding or
// pointers, only values you feed it. Used for desync detection / replays.
class StateHasher
{
public:
	// Feed one unsigned value (8 bytes, little-endian whatever the platform).
	void add(uint64_t value) noexcept
	{
		for (int i = 0; i < 8; ++i) mix(static_cast<uint8_t>(value >> (8 * i)));
	}

	// Feed one signed value (two's complement, same bytes on every platform).
	void add_signed(int64_t value) noexcept { add(static_cast<uint64_t>(value)); }

	uint64_t value() const noexcept { return hash_; }

private:
	void mix(uint8_t byte) noexcept
	{
		hash_ ^= byte;
		hash_ *= 0x100000001b3ULL;
	}

	uint64_t hash_ = 0xcbf29ce484222325ULL;
};

// ============================================================================
// 5. ECS bridge component (entt::entity -> StableId reverse lookup)
// ============================================================================
// Added automatically by EntityStore::attach_ecs(). Systems that iterate an
// entt view use it to get back to the StableId (make_ref, queue_destroy, ...).
struct EcsStableId
{
	StableId id = INVALID_STABLE_ID;
};

// ============================================================================
// 6. GameEntity (the stable object)
// ============================================================================
// Class of object. Immutable while stored (replace through insert()).
// Placeholder list: adapt to the real OpenTS classes.
enum class EntityCategory : uint8_t { Infantry, Unit, Aircraft, Building, Other };
constexpr size_t kEntityCategoryCount = 5;

// Behavioural entity
struct MissionComponent
{

};

struct RadioComponent
{

};

struct IFlyComponent
{

};

struct FlasherComponent
{

};

struct FootComponent
{

};

struct UnitComponent
{

};

struct AnimComponent
{

};

struct AircraftComponent
{

};

struct InfantryComponent
{

};

struct UnitTypeComponent
{

};

struct AnimTypeComponent
{

};

struct AircraftTypeComponent
{

};

struct InfantryTypeComponent
{

};

struct BuildingTypeComponent
{

};

struct BuildingComponent
{

};

struct AITriggerTypeComponent
{

};

struct AlphaShapeComponent
{

};

//
//struct GameEntity
//{
//	// --- identity ---
//	StableId stable_id = INVALID_STABLE_ID;
//	uint64_t spawn_frame = 0;
//
//	// --- state flags ---
//	// Change cloak / limbo through EntityStore::set_state() so observers get
//	// notified. pending_destroy is owned by the store (queue_destroy).
//	bool is_cloaked = false;
//	bool is_alive = false;
//	bool pending_destroy = false;
//
//	// Build a fresh entity description to hand to EntityStore::insert().
//	// owner / category are fixed here; after insert() only the store can
//	// change the owner (EntityStore::change_owner), which keeps its index right.
//	static GameEntity create_at_frame(StableId id, uint64_t frame,
//									  EntityCategory category = EntityCategory::Unit,
//									  uint64_t owner = INVALID_STABLE_ID) noexcept
//	{
//		GameEntity e;
//		e.stable_id = id;
//		e.spawn_frame = frame;
//		e.category_ = category;
//		e.owner_ = owner;
//
//		return e;
//	}
//
//	uint64_t owner() noexcept { return owner_; }
//	EntityCategory category() const noexcept { return category_; }
//
//	// entt handle of this entity (entt::null if it is not attached to the ECS).
//	entt::entity ecs() const noexcept { return ecs_; }
//	bool has_ecs() const noexcept { return ecs_ != entt::null; }
//
//private:
//	friend class EntityStore;
//	friend class EntityRef;
//
//	// Called by EntityStore::insert() on the pooled copy. The data passed to
//	// insert() may carry stale link state (copy/move copies private fields),
//	// so wipe everything that belongs to the store.
//	void reset_links() noexcept
//	{
//		slot_ = std::numeric_limits<size_t>::max();
//		first_observer_ = nullptr;
//		ecs_ = entt::null;
//		pending_destroy = false;
//	}
//
//	uint64_t owner_ { INVALID_STABLE_ID };
//	EntityCategory category_ = EntityCategory::Unit;
//	size_t slot_ = std::numeric_limits<size_t>::max();  // index in the store's ordered slots
//	EntityRef* first_observer_ = nullptr;                // head of the intrusive observer list
//	entt::entity ecs_ = entt::null;
//};
//
//// ============================================================================
//// 7. EntityRef (smart weak handle, auto-invalidates when the target dies)
//// ============================================================================
//// Rules
////   - Destroyed always wipes the ref (target + id).
////   - Cloaked / Limboed: the handler decides. A soft detach drops the target
////     pointer but KEEPS the id, so the holder can call relink() later.
////   - A detached ref is no longer in the observer list, so it does NOT receive
////     Uncloaked / Unlimboed. Poll relink() (e.g. once per tick) instead.
////   - Copy never touches the handler (a copy usually has a different owner).
////     Move transfers the source's handler if it has one.
////   - A handler may reset its OWN ref. It must not reset a sibling ref of the
////     same target during the callback (the notify loop caches `next`).
////   - Saved / hashed gameplay fields should hold a plain StableId. EntityRef
////     is a convenience layer for transient holders (turret target, AI scratch).
//class EntityRef
//{
//public:
//	EntityRef() = default;
//
//	// Observe `target_id`. Links immediately if the entity exists and is not
//	// pending destruction; otherwise stays unlinked (id is kept for relink()).
//	EntityRef(EntityStore& store, StableId target_id, DetachHandler handler = { }) noexcept;
//
//	// Copy: same target, handler NOT copied (copy-assign keeps its own handler).
//	EntityRef(const EntityRef& other) noexcept : store_(other.store_), id_(other.id_)
//	{
//		if (other.target_) link(other.target_);
//	}
//
//	EntityRef& operator=(const EntityRef& other) noexcept
//	{
//		if (this == &other) return *this;
//		reset();
//		store_ = other.store_;
//		id_ = other.id_;
//		if (other.target_) link(other.target_);
//		return *this;
//	}
//
//	// Move: takes target (+ handler if the source has one), source is reset.
//	EntityRef(EntityRef&& other) noexcept { adopt(other); }
//
//	EntityRef& operator=(EntityRef&& other) noexcept
//	{
//		if (this == &other) return *this;
//		reset();
//		adopt(other);
//		return *this;
//	}
//
//	~EntityRef() { reset(); }
//
//	// Replace the detach handler (use after the owning object was relocated).
//	void set_detach_handler(DetachHandler handler) noexcept { handler_ = handler; }
//
//	// Try to re-observe the remembered id after a soft detach.
//	// Ignores cloak / limbo on purpose: gate it with EntityStore::get_visible()
//	// if you want visibility rules. Returns true if the ref is linked afterwards.
//	bool relink() noexcept;
//
//	bool is_valid() const noexcept { return target_ != nullptr; }
//	explicit operator bool() const noexcept { return is_valid(); }
//
//	StableId id() const noexcept { return id_; }
//	GameEntity* get() const noexcept { return target_; }
//	GameEntity* operator->() const noexcept { return target_; }
//
//	// Fully clear: unlink, forget the id and the store. Handler is kept.
//	void reset() noexcept
//	{
//		drop_target();
//		id_ = INVALID_STABLE_ID;
//		store_ = nullptr;
//	}
//
//private:
//	friend class EntityStore;
//
//	// Push this ref at the head of the target's observer list.
//	void link(GameEntity* entity) noexcept
//	{
//		target_ = entity;
//		prev_ = nullptr;
//		next_ = entity->first_observer_;
//		if (entity->first_observer_) entity->first_observer_->prev_ = this;
//		entity->first_observer_ = this;
//	}
//
//	// Remove this ref from the observer list (O(1), needs target_ for the head case).
//	void unlink() noexcept
//	{
//		if (prev_)
//		{
//			prev_->next_ = next_;
//		}
//		else if (target_)
//		{
//			target_->first_observer_ = next_;
//		}
//		if (next_) next_->prev_ = prev_;
//		prev_ = nullptr;
//		next_ = nullptr;
//	}
//
//	// Soft detach: leave the observer list but keep id_ / store_ / handler_.
//	void drop_target() noexcept
//	{
//		if (!target_) return;
//		unlink();
//		target_ = nullptr;
//	}
//
//	// Shared body of move-ctor / move-assign. `this` must be unlinked + empty.
//	void adopt(EntityRef& other) noexcept
//	{
//		store_ = other.store_;
//		id_ = other.id_;
//		if (other.handler_.fn) handler_ = other.handler_;
//		GameEntity* ent = other.target_;
//		other.reset();
//		if (ent) link(ent);
//	}
//
//	// Called by EntityStore when the target cloaks, limbos, reappears or dies.
//	void notify_event(DetachReason reason)
//	{
//		const bool wants_detach = handler_.invoke(id_, reason);
//
//		if (reason == DetachReason::Destroyed)
//		{
//			reset();  // permanent death ALWAYS wipes, regardless of the handler
//			return;
//		}
//		if (wants_detach) drop_target();  // id_ stays -> relink() possible
//	}
//
//	EntityStore* store_ = nullptr;
//	StableId id_ = INVALID_STABLE_ID;
//	GameEntity* target_ = nullptr;
//	EntityRef* prev_ = nullptr;
//	EntityRef* next_ = nullptr;
//	DetachHandler handler_ { };
//};
//
//// ============================================================================
//// 8. DynamicEntityPool (pointer-stable chunks + O(1) free-list recycling)
//// ============================================================================
//class DynamicEntityPool
//{
//public:
//	// chunk_capacity = slots per chunk. Chunks are never moved or freed until
//	// the pool dies, so GameEntity* stays valid for the entity's lifetime.
//	explicit DynamicEntityPool(size_t chunk_capacity = 1024) : chunk_capacity_(chunk_capacity)
//	{
//		assert(chunk_capacity_ > 0);
//		allocate_chunk();
//	}
//
//	// Frees raw memory only. The owner (EntityStore) destroys live entities first.
//	~DynamicEntityPool()
//	{
//		for (Slot* chunk : chunks_)
//		{
//			::operator delete[](chunk, std::align_val_t { alignof(Slot) });
//		}
//	}
//
//	DynamicEntityPool(const DynamicEntityPool&) = delete;
//	DynamicEntityPool& operator=(const DynamicEntityPool&) = delete;
//
//	// Pop a free slot (growing by one chunk if needed) and placement-new an entity.
//	template<typename... Args>
//	GameEntity* construct(Args&&... args)
//	{
//		if (!free_head_) allocate_chunk();
//		Slot* slot = free_head_;
//		free_head_ = slot->next_free;
//		return new (&slot->entity) GameEntity(std::forward<Args>(args)...);
//	}
//
//	// Run the destructor and push the slot back on the free list (LIFO reuse).
//	void destroy(GameEntity* entity) noexcept
//	{
//		if (!entity) return;
//		entity->~GameEntity();
//		Slot* slot = reinterpret_cast<Slot*>(entity);
//		slot->next_free = free_head_;
//		free_head_ = slot;
//	}
//
//private:
//	// A slot is either a live entity or a free-list link (never both).
//	union Slot
//	{
//		GameEntity entity;
//		Slot* next_free;
//		Slot() {}
//		~Slot() {}
//	};
//
//	// Allocate a raw chunk and thread it onto the free list. Iterates in
//	// reverse so the FIRST slot of the chunk is handed out first (locality).
//	void allocate_chunk()
//	{
//		Slot* chunk = static_cast<Slot*>(
//			::operator new[](chunk_capacity_ * sizeof(Slot), std::align_val_t { alignof(Slot) }));
//		chunks_.push_back(chunk);
//		for (size_t i = chunk_capacity_; i-- > 0;)
//		{
//			chunk[i].next_free = free_head_;
//			free_head_ = &chunk[i];
//		}
//	}
//
//	size_t chunk_capacity_;
//	std::vector<Slot*> chunks_;
//	Slot* free_head_ = nullptr;
//};
//
//// ============================================================================
//// 9. IdAllocator (monotonic StableIds, never reused)
//// ============================================================================
//class IdAllocator
//{
//public:
//	// Hand out the next id. 0 is reserved as INVALID_STABLE_ID.
//	// Monotonic + never reused is what lets the store append instead of sort.
//	// Save/load: persist next_id_ (add a getter/setter when you need it).
//	StableId allocate() noexcept
//	{
//		StableId id = next_id_;
//		if (next_id_ < std::numeric_limits<StableId>::max()) ++next_id_;
//		return id;
//	}
//
//private:
//	StableId next_id_ = 1;
//};
//
//// ============================================================================
//// 10. ActiveRange (ascending-id walk that skips tombstones)
//// ============================================================================
//// The end is captured when the range is created, so entities inserted DURING
//// the walk are not visited in the same pass (they get their first turn next
//// frame). Do not call flush_removals() while walking: compaction moves slots.
//class ActiveRange
//{
//public:
//	class Iterator
//	{
//	public:
//		using iterator_category = std::input_iterator_tag;
//		using value_type = GameEntity*;
//		using difference_type = std::ptrdiff_t;
//		using pointer = GameEntity**;
//		using reference = GameEntity*;
//
//		Iterator(const std::vector<GameEntity*>* slots, size_t index, size_t end) noexcept
//			: slots_(slots), index_(index), end_(end)
//		{
//			skip_tombstones();
//		}
//
//		GameEntity* operator*() const noexcept { return (*slots_)[index_]; }
//
//		Iterator& operator++() noexcept
//		{
//			++index_;
//			skip_tombstones();
//			return *this;
//		}
//
//		bool operator==(const Iterator& other) const noexcept { return index_ == other.index_; }
//		bool operator!=(const Iterator& other) const noexcept { return index_ != other.index_; }
//
//	private:
//		void skip_tombstones() noexcept
//		{
//			while (index_ < end_ && !(*slots_)[index_]) ++index_;
//		}
//
//		const std::vector<GameEntity*>* slots_;
//		size_t index_;
//		size_t end_;
//	};
//
//	explicit ActiveRange(const std::vector<GameEntity*>& slots) noexcept
//		: slots_(&slots), end_(slots.size())
//	{}
//
//	Iterator begin() const noexcept { return Iterator(slots_, 0, end_); }
//	Iterator end() const noexcept { return Iterator(slots_, end_, end_); }
//
//private:
//	const std::vector<GameEntity*>* slots_;
//	size_t end_;
//};
//
//// ============================================================================
//// 11. EntityStore (ordered slots + lookup + owner index + invalidation + entt)
//// ============================================================================
//// Storage layout
////   slot_ids_[i]       id of slot i, strictly ascending. A tombstone keeps its id.
////   slot_entities_[i]  entity, or nullptr for a tombstone.
////   Ids are monotonic, so a new entity normally APPENDS. A death leaves a
////   tombstone (order kept, no pointer fix-ups); compaction squeezes the holes
////   out at the end-of-tick barrier once enough of them pile up.
//class EntityStore
//{
//public:
//	// `registry` must outlive the store. pool_chunk_size = slots per pool chunk.
//	explicit EntityStore(entt::registry& registry, size_t pool_chunk_size = 1024, size_t initial_capacity = 1024)
//		: registry_(registry), pool_(pool_chunk_size)
//	{
//		slot_ids_.reserve(initial_capacity);
//		slot_entities_.reserve(initial_capacity);
//		id_lookup_.reserve(initial_capacity);
//		pending_destroy_.reserve(256);
//		flush_scratch_.reserve(256);
//	}
//
//	// Shutdown: every observer gets Destroyed, every entt entity is destroyed,
//	// every pool slot is released.
//	~EntityStore()
//	{
//		for (GameEntity* entity : slot_entities_)
//		{
//			if (!entity) continue;
//			entity->pending_destroy = true;
//			notify_all_observers(entity, DetachReason::Destroyed);
//			destroy_ecs(entity);
//			pool_.destroy(entity);
//		}
//	}
//
//	EntityStore(const EntityStore&) = delete;
//	EntityStore& operator=(const EntityStore&) = delete;
//
//	// ------------------------------------------------------------------------
//	// Creation / lookup
//	// ------------------------------------------------------------------------
//
//	// Add an entity (its stable_id must be set and non-zero). If the id already
//	// exists the old one is destroyed immediately. Use at spawn / load time,
//	// not while iterating active_entities().
//	GameEntity* insert(GameEntity&& entity_data)
//	{
//		const StableId id = entity_data.stable_id;
//		assert(id != INVALID_STABLE_ID);
//
//		if (GameEntity* existing = get_unfiltered(id)) destroy_immediate(existing);
//
//		GameEntity* pooled = pool_.construct(std::move(entity_data));
//		pooled->reset_links();
//		place_in_slot(pooled);
//		id_lookup_.emplace(id, pooled);
//		index_owned(pooled);
//		return pooled;
//	}
//
//	// Convenience: build + insert in one call, returns the stored entity.
//	// `id` must come from your IdAllocator. `native_id` is the engine's own
//	// object id (read it from the game object, never consume the game's counter).
//	GameEntity* spawn(StableId id, uint64_t native_id, uint64_t frame,
//					  EntityCategory category = EntityCategory::Unit, uint8_t owner = 0)
//	{
//		return insert(GameEntity::create_at_frame(id, native_id, frame, category, owner));
//	}
//
//	// Gameplay lookup. Returns the entity ONLY if it is alive, not in limbo and
//	// not pending destruction. A cloaked entity is hidden from every house
//	// except its owner, unless the viewer has a detector.
//	GameEntity* get_visible(StableId id, uint8_t viewer_house, bool has_detector = false) const noexcept
//	{
//		GameEntity* e = get_unfiltered(id);
//		if (!e || e->is_alive || e->pending_destroy) return nullptr;
//		if (e->is_cloaked && e->owner() != viewer_house && !has_detector) return nullptr;
//		return e;
//	}
//
//	// Raw lookup for owners, transports, save/load and internal systems.
//	// Also returns cloaked / limboed / pending-destroy entities.
//	GameEntity* get_unfiltered(StableId id) const noexcept
//	{
//		auto it = id_lookup_.find(id);
//		return (it != id_lookup_.end()) ? it->second : nullptr;
//	}
//
//	// Create an observer reference to `id` (see EntityRef for the rules).
//	EntityRef make_ref(StableId id, DetachHandler handler = { }) noexcept
//	{
//		return EntityRef(*this, id, handler);
//	}
//
//	// Ascending-StableId walk of every live entity (tombstones skipped).
//	// Do NOT insert / destroy immediately while walking; use queue_destroy().
//	ActiveRange active_entities() const noexcept { return ActiveRange(slot_entities_); }
//
//	// Live entities.
//	size_t count() const noexcept { return slot_entities_.size() - tombstones_; }
//
//	// Slots including tombstones (diagnostics / tests).
//	size_t slot_count() const noexcept { return slot_entities_.size(); }
//
//	// Holes waiting for compaction (diagnostics / tests).
//	size_t tombstone_count() const noexcept { return tombstones_; }
//
//	// ------------------------------------------------------------------------
//	// Owner / category index
//	// ------------------------------------------------------------------------
//
//	// Ids of one owner's entities of one category, ascending. Walk one house's
//	// buildings without touching anyone else's entities. Includes entities
//	// pending destruction until the flush. The reference is valid until the
//	// next insert / destroy / change_owner.
//	const std::vector<StableId>& owned_ids(uint8_t owner, EntityCategory category) const noexcept
//	{
//		static const std::vector<StableId> none;
//		const size_t key = owned_key(owner, category);
//		return key < owned_.size() ? owned_[key] : none;
//	}
//
//	// The ONLY way to change an owner after insert (keeps the index correct).
//	void change_owner(StableId id, uint8_t new_owner)
//	{
//		GameEntity* e = get_unfiltered(id);
//		if (!e || e->owner_ == new_owner) return;
//
//		unindex_owned(e);
//		e->owner_ = new_owner;
//		index_owned(e);
//	}
//
//	// ------------------------------------------------------------------------
//	// State changes
//	// ------------------------------------------------------------------------
//
//	// Mark an entity for death. Safe to call mid-frame while iterating
//	// active_entities(); the real destruction happens in flush_removals().
//	// Existing refs stay valid until the flush; NEW refs refuse to link.
//	void queue_destroy(StableId id)
//	{
//		GameEntity* target = get_unfiltered(id);
//		if (!target || target->pending_destroy) return;
//		target->pending_destroy = true;
//		pending_destroy_.push_back(id);
//	}
//
//	// End-of-tick barrier: destroys all queued entities in ascending StableId
//	// order (deterministic for lockstep). Deaths queued by Destroyed handlers
//	// are resolved in follow-up rounds of the same flush, each round sorted.
//	// Finishes by compacting the slots if enough tombstones piled up.
//	void flush_removals()
//	{
//		while (!pending_destroy_.empty())
//		{
//			flush_batch();
//		}
//		compact_if_sparse();
//	}
//
//	// ------------------------------------------------------------------------
//	// Hash / derived-state maintenance
//	// ------------------------------------------------------------------------
//
//	// Hash of the AUTHORITATIVE entity state in ascending StableId order.
//	// Independent of slot layout, tombstones, compaction, insert order, pool
//	// addresses and entt handles. Compare it between peers each N ticks.
//	// Component data in the registry needs its own pass (walk active_entities()
//	// and feed each entity's components in a fixed order).
//	uint64_t state_hash() const noexcept
//	{
//		StateHasher hasher;
//		hasher.add(count());
//		for (const GameEntity* e : active_entities())
//		{
//			hash_entity(hasher, *e);
//		}
//		return hasher.value();
//	}
//
//	// Recompute every DERIVED index (id lookup, owner lists) from the slots.
//	// For bulk load paths and as a repair tool; the incremental maintenance in
//	// insert / destroy / change_owner must always agree with it.
//	void rebuild_indexes()
//	{
//		id_lookup_.clear();
//		for (GameEntity* e : slot_entities_)
//		{
//			if (e) id_lookup_.emplace(e->stable_id, e);
//		}
//		owned_ = build_owned_lists();
//	}
//
//	// Debug / test aid: true when slots, lookup and owner index all agree.
//	bool check_invariants() const
//	{
//		return slots_are_consistent() && lookup_is_consistent() && owned_index_is_consistent();
//	}
//
//	// ------------------------------------------------------------------------
//	// entt bridge
//	// ------------------------------------------------------------------------
//
//	entt::registry& registry() noexcept { return registry_; }
//
//	// Give the stable object an entt entity (idempotent). The entity gets an
//	// EcsStableId component for reverse lookup. Returns entt::null if the id
//	// is unknown or the entity is pending destruction.
//	entt::entity attach_ecs(StableId id)
//	{
//		GameEntity* e = get_unfiltered(id);
//		if (!e || e->pending_destroy) return entt::null;
//		if (e->has_ecs()) return e->ecs_;
//
//		e->ecs_ = registry_.create();
//		registry_.emplace<EcsStableId>(e->ecs_).id = id;
//		return e->ecs_;
//	}
//
//	// Take the entity OUT of the ECS: destroys the entt entity and ALL its
//	// components, keeps the stable object alive. For temporary exclusion
//	// (cloak, limbo) prefer tag components + exclude<> in views, so you do
//	// not lose component data.
//	void detach_ecs(StableId id)
//	{
//		GameEntity* e = get_unfiltered(id);
//		if (!e) return;
//		destroy_ecs(e);
//	}
//
//	// StableId behind an entt entity (INVALID_STABLE_ID if it has no bridge component).
//	StableId stable_id_of(entt::entity entity) const
//	{
//		const EcsStableId* bridge = registry_.try_get<EcsStableId>(entity);
//		return bridge ? bridge->id : INVALID_STABLE_ID;
//	}
//
//	// Component pointer for a StableId, or nullptr. Unfiltered like
//	// get_unfiltered() (works inside Destroyed handlers). Do not cache the
//	// pointer: component pools may move on emplace.
//	template<typename T>
//	T* try_get(StableId id) const
//	{
//		GameEntity* e = get_unfiltered(id);
//		if (!e || !e->has_ecs()) return nullptr;
//		return registry_.try_get<T>(e->ecs_);
//	}
//
//private:
//	using OwnedLists = std::vector<std::vector<StableId>>;
//
//	// ------------------------------------------------------------------------
//	// Slots (ordered storage)
//	// ------------------------------------------------------------------------
//
//	// Put a freshly constructed entity into the ordered slots. The normal
//	// case (id above every stored id) is a plain append.
//	void place_in_slot(GameEntity* e)
//	{
//		if (slot_ids_.empty() || slot_ids_.back() < e->stable_id)
//		{
//			push_slot(e);
//			return;
//		}
//		insert_slot_ordered(e);
//	}
//
//	// Append at the end (ids are monotonic, this is the hot path).
//	void push_slot(GameEntity* e)
//	{
//		e->slot_ = slot_ids_.size();
//		slot_ids_.push_back(e->stable_id);
//		slot_entities_.push_back(e);
//	}
//
//	// Out-of-order id (bulk load, replaced id): reuse its tombstone if it has
//	// one, otherwise shift the tail up and fix the shifted slot indexes.
//	void insert_slot_ordered(GameEntity* e)
//	{
//		const auto it = std::lower_bound(slot_ids_.begin(), slot_ids_.end(), e->stable_id);
//		const size_t pos = static_cast<size_t>(it - slot_ids_.begin());
//
//		if (it != slot_ids_.end() && *it == e->stable_id)
//		{
//			assert(!slot_entities_[pos] && "live entity with this id must be destroyed first");
//			slot_entities_[pos] = e;
//			e->slot_ = pos;
//			--tombstones_;
//			return;
//		}
//		slot_ids_.insert(it, e->stable_id);
//		slot_entities_.insert(slot_entities_.begin() + static_cast<std::ptrdiff_t>(pos), e);
//		reindex_slots_from(pos);
//	}
//
//	// Re-stamp GameEntity::slot_ for every live slot from `first` on.
//	void reindex_slots_from(size_t first)
//	{
//		for (size_t s = first; s < slot_entities_.size(); ++s)
//		{
//			if (slot_entities_[s]) slot_entities_[s]->slot_ = s;
//		}
//	}
//
//	// Turn an entity's slot into a tombstone (id stays, order stays).
//	void release_slot(GameEntity* target)
//	{
//		slot_entities_[target->slot_] = nullptr;
//		++tombstones_;
//	}
//
//	// Compact once a quarter of the slots are holes (and at least 64 of them),
//	// so walks skip few tombstones and the cost is spread over many deaths.
//	bool is_sparse() const noexcept { return tombstones_ >= 64 && tombstones_ * 4 >= slot_ids_.size(); }
//
//	void compact_if_sparse()
//	{
//		if (is_sparse()) compact();
//	}
//
//	// Squeeze the tombstones out, keeping the ascending order.
//	void compact()
//	{
//		size_t kept = 0;
//		for (size_t s = 0; s < slot_entities_.size(); ++s)
//		{
//			GameEntity* e = slot_entities_[s];
//			if (!e) continue;
//			slot_ids_[kept] = slot_ids_[s];
//			slot_entities_[kept] = e;
//			e->slot_ = kept;
//			++kept;
//		}
//		slot_ids_.resize(kept);
//		slot_entities_.resize(kept);
//		tombstones_ = 0;
//	}
//
//	// ------------------------------------------------------------------------
//	// Owner index
//	// ------------------------------------------------------------------------
//
//	static size_t owned_key(uint8_t owner, EntityCategory category) noexcept
//	{
//		return static_cast<size_t>(owner) * kEntityCategoryCount + static_cast<size_t>(category);
//	}
//
//	// Add an id to a list, keeping it ascending (append in the normal case).
//	static void list_add(OwnedLists& lists, size_t key, StableId id)
//	{
//		if (key >= lists.size()) lists.resize(key + 1);
//		std::vector<StableId>& list = lists[key];
//		if (list.empty() || list.back() < id)
//		{
//			list.push_back(id);
//			return;
//		}
//		list.insert(std::lower_bound(list.begin(), list.end(), id), id);
//	}
//
//	// Remove an id from a list (binary search, keeps the order).
//	static void list_remove(OwnedLists& lists, size_t key, StableId id)
//	{
//		if (key >= lists.size()) return;
//		std::vector<StableId>& list = lists[key];
//		const auto it = std::lower_bound(list.begin(), list.end(), id);
//		if (it != list.end() && *it == id) list.erase(it);
//	}
//
//	void index_owned(const GameEntity* e)
//	{
//		list_add(owned_, owned_key(e->owner(), e->category()), e->stable_id);
//	}
//
//	void unindex_owned(const GameEntity* e)
//	{
//		list_remove(owned_, owned_key(e->owner(), e->category()), e->stable_id);
//	}
//
//	// Owner lists computed from scratch (rebuild + invariant check).
//	OwnedLists build_owned_lists() const
//	{
//		OwnedLists lists;
//		for (const GameEntity* e : active_entities())
//		{
//			list_add(lists, owned_key(e->owner(), e->category()), e->stable_id);
//		}
//		return lists;
//	}
//
//	// ------------------------------------------------------------------------
//	// Teardown
//	// ------------------------------------------------------------------------
//
//	// Walk the observer list of `target` and notify each ref. `next` is cached
//	// first because notify_event() may unlink the current node.
//	void notify_all_observers(GameEntity* target, DetachReason reason)
//	{
//		EntityRef* current = target->first_observer_;
//		while (current)
//		{
//			EntityRef* next = current->next_;
//			current->notify_event(reason);
//			current = next;
//		}
//		if (reason == DetachReason::Destroyed) target->first_observer_ = nullptr;
//	}
//
//	// Full teardown of one entity. Order matters:
//	//   1. flag pending (new refs created by handlers refuse to link)
//	//   2. notify observers (components are still readable)
//	//   3. destroy the entt entity
//	//   4. drop it from the owner index + lookup, leave a tombstone, free the slot
//	void destroy_immediate(GameEntity* target)
//	{
//		target->pending_destroy = true;
//		notify_all_observers(target, DetachReason::Destroyed);
//		destroy_ecs(target);
//		unindex_owned(target);
//		release_slot(target);
//		id_lookup_.erase(target->stable_id);
//		pool_.destroy(target);
//	}
//
//	// Destroy the entt entity (if any) and forget the handle.
//	void destroy_ecs(GameEntity* target)
//	{
//		if (!target->has_ecs()) return;
//		registry_.destroy(target->ecs_);
//		target->ecs_ = entt::null;
//	}
//
//	// One round of the barrier. The queue is swapped out first so handlers can
//	// call queue_destroy() safely while we iterate (they feed the next round).
//	void flush_batch()
//	{
//		flush_scratch_.clear();
//		flush_scratch_.swap(pending_destroy_);
//		std::sort(flush_scratch_.begin(), flush_scratch_.end());
//
//		for (StableId id : flush_scratch_)
//		{
//			destroy_if_pending(id);
//		}
//	}
//
//	// Skip ids that are gone, or whose id was re-used by a fresh insert()
//	// (the new entity has pending_destroy == false and must survive).
//	void destroy_if_pending(StableId id)
//	{
//		GameEntity* target = get_unfiltered(id);
//		if (!target || !target->pending_destroy) return;
//		destroy_immediate(target);
//	}
//
//	// ------------------------------------------------------------------------
//	// State flags / hashing
//	// ------------------------------------------------------------------------
//
//	// Set a bool flag, report whether it actually changed.
//	static bool set_flag(bool& flag, bool value) noexcept
//	{
//		if (flag == value) return false;
//		flag = value;
//		return true;
//	}
//
//	// Feed the authoritative fields of one entity. Derived state (slot index,
//	// observers, ecs handle) is deliberately NOT hashed.
//	static void hash_entity(StateHasher& hasher, const GameEntity& e) noexcept
//	{
//		const uint64_t flags = (e.is_cloaked ? 1u : 0u) | (!e.is_alive ? 2u : 0u) | (e.pending_destroy ? 4u : 0u);
//
//		hasher.add(e.stable_id);
//		hasher.add(e.native_unique_id);
//		hasher.add(e.spawn_frame);
//		hasher.add(e.owner());
//		hasher.add(static_cast<uint64_t>(e.category()));
//		hasher.add_signed(e.health);
//		hasher.add_signed(e.x);
//		hasher.add_signed(e.y);
//		hasher.add(flags);
//	}
//
//	// ------------------------------------------------------------------------
//	// Invariant checks (check_invariants)
//	// ------------------------------------------------------------------------
//
//	// Slot ids strictly ascending, every live slot points back at itself,
//	// tombstone counter matches.
//	bool slots_are_consistent() const
//	{
//		if (slot_ids_.size() != slot_entities_.size()) return false;
//
//		size_t live = 0;
//		for (size_t s = 0; s < slot_ids_.size(); ++s)
//		{
//			if (s > 0 && slot_ids_[s - 1] >= slot_ids_[s]) return false;
//
//			const GameEntity* e = slot_entities_[s];
//			if (!e) continue;
//			if (e->slot_ != s || e->stable_id != slot_ids_[s]) return false;
//			++live;
//		}
//		return live + tombstones_ == slot_ids_.size();
//	}
//
//	// Lookup holds exactly the live entities.
//	bool lookup_is_consistent() const
//	{
//		if (id_lookup_.size() != count()) return false;
//
//		for (const GameEntity* e : slot_entities_)
//		{
//			if (e && get_unfiltered(e->stable_id) != e) return false;
//		}
//		return true;
//	}
//
//	// Incremental owner lists equal the lists rebuilt from scratch.
//	bool owned_index_is_consistent() const
//	{
//		OwnedLists expected = build_owned_lists();
//		OwnedLists actual = owned_;
//		const size_t keys = std::max(expected.size(), actual.size());
//		expected.resize(keys);
//		actual.resize(keys);
//		return expected == actual;
//	}
//
//	entt::registry& registry_;
//	DynamicEntityPool pool_;
//
//	// Ordered slots (see the class comment).
//	std::vector<StableId> slot_ids_;
//	std::vector<GameEntity*> slot_entities_;
//	size_t tombstones_ = 0;
//
//	// Derived: lookup only, NEVER iterate (see the determinism contract).
//	std::unordered_map<StableId, GameEntity*, StableIdHash> id_lookup_;
//	// Derived: ids per (owner, category), ascending.
//	OwnedLists owned_;
//
//	std::vector<StableId> pending_destroy_;
//	std::vector<StableId> flush_scratch_;
//};
//
//// ============================================================================
//// EntityRef out-of-line definitions (need the complete EntityStore)
//// ============================================================================
//inline EntityRef::EntityRef(EntityStore& store, StableId target_id, DetachHandler handler) noexcept
//	: store_(&store), id_(target_id), handler_(handler)
//{
//	relink();
//}
//
//inline bool EntityRef::relink() noexcept
//{
//	if (target_ || !store_ || id_ == INVALID_STABLE_ID) return false;
//
//	GameEntity* entity = store_->get_unfiltered(id_);
//	if (!entity || entity->pending_destroy) return false;
//
//	link(entity);
//	return true;
//}
//
//// ============================================================================
//// 12. ScriptEntityAPI (safe scripting bridge: no raw pointers, no crashes)
//// ============================================================================
//class ScriptEntityAPI
//{
//public:
//	explicit ScriptEntityAPI(EntityStore& store) : store_(store) {}
//
//	// True if the id exists and is not about to die.
//	bool is_alive(StableId id) const noexcept
//	{
//		GameEntity* e = store_.get_unfiltered(id);
//		return e != nullptr && !e->pending_destroy;
//	}
//
//	// Visibility from a viewer's point of view (cloak / limbo aware).
//	bool is_visible_to(StableId id, uint8_t viewer_house, bool has_detector = false) const noexcept
//	{
//		return store_.get_visible(id, viewer_house, has_detector) != nullptr;
//	}
//
//	// Health, or -1 for dead / unknown ids (safe sentinel instead of a crash).
//	int get_health(StableId id) const noexcept
//	{
//		GameEntity* e = store_.get_unfiltered(id);
//		if (!e || e->pending_destroy) return -1;
//		return e->health;
//	}
//
//	// Set health; hp <= 0 queues the entity for death. False if dead / unknown.
//	bool set_health(StableId id, int new_hp) noexcept
//	{
//		GameEntity* e = store_.get_unfiltered(id);
//		if (!e || e->pending_destroy) return false;
//
//		e->health = new_hp;
//		if (new_hp <= 0) store_.queue_destroy(id);
//		return true;
//	}
//
//private:
//	EntityStore& store_;
//};