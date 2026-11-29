#pragma once

// Large state the presentation copy of the world keeps in step with the live
// world by copying only what changed.
//
//  - Synced<T>     : a value that rarely changes as a whole; the mirror takes
//                    it again only after a write.
//  - ChunkedVec<T> : large per-cell state written in small parts; the mirror
//                    takes only the CHUNK-sized chunks a write touched.
//
// A source remembers which mirror it last synced (by the mirror's id);
// syncing into any other mirror copies everything.
//
// Access rule (C++ has no Deref/DerefMut split): a NON-const access marks the
// value as written. Use a const ref (std::as_const) or get()/at() when you
// only read.

#include <algorithm>
#include <atomic>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <ranges>
#include <span>
#include <utility>
#include <vector>

// ============================================================================
// Ids
// ============================================================================

inline std::uint64_t next_sync_id()
{
	static std::atomic<std::uint64_t> next { 1 };
	return next.fetch_add(1, std::memory_order_relaxed);
}

// ============================================================================
// SyncMark
// ============================================================================

// Which mirror a source last synced. A clone is a new value: fresh id, nothing synced.
struct SyncMark
{
	SyncMark() = default;
	SyncMark(SyncMark&&) noexcept = default;
	SyncMark& operator=(SyncMark&&) noexcept = default;

	SyncMark(const SyncMark&) { }
	SyncMark& operator=(const SyncMark&)
	{
		renew();
		return *this;
	}

	// Whether `mirror` is the copy this source last synced.
	bool knows(const SyncMark& mirror) const
	{
		return this->SyncedTo != 0 && this->SyncedTo == mirror.Id;
	}

	// Note `mirror` as the copy this source last synced.
	void synced(const SyncMark& mirror)
	{
		this->SyncedTo = mirror.Id;
	}

	void renew()
	{
		this->Id = next_sync_id();
		this->SyncedTo = 0;
	}

private:
	std::uint64_t Id = next_sync_id();
	std::uint64_t SyncedTo = 0; // 0 = none
};

// ============================================================================
// Synced<T>
// ============================================================================

template <typename T>
struct Synced
{
	Synced() requires std::default_initializable<T> : Synced(T()) { }
	Synced(T v) : Value(std::move(v)) { }

	Synced(Synced&&) noexcept = default;
	Synced& operator=(Synced&&) noexcept = default;

	// A clone is a full, independent value.
	Synced(const Synced& other) : Value(other.Value) { }
	Synced& operator=(const Synced& other)
	{
		if (this == &other)
			return *this;

		this->Value = other.Value;
		this->Changed = true;
		this->Mark.renew();
		return *this;
	}

	// ---- Access --------------------------------------------------------

	const T& get() const noexcept { return this->Value; }
	const T& operator*() const noexcept { return this->Value; }
	const T* operator->() const noexcept { return &this->Value; }

	T& operator*() noexcept { return this->write(); }
	T* operator->() noexcept { return &this->write(); }

	// ---- Sync ----------------------------------------------------------

	// Bring `mirror`, a presentation copy, up to this value.
	void sync_into(Synced& mirror)
	{
		if (this->Changed || !this->Mark.knows(mirror.Mark))
			mirror.Value = this->Value;

		this->Changed = false;
		this->Mark.synced(mirror.Mark);
	}

	// ---- Comparison ----------------------------------------------------

	bool operator==(const Synced& other) const { return this->Value == other.Value; }

private:
	T& write() noexcept
	{
		this->Changed = true;
		return this->Value;
	}

	T Value;
	bool Changed = true;
	SyncMark Mark;
};

// ============================================================================
// DerivedCache<T>
// ============================================================================

// A derived cache a copy leaves empty: rebuilt from its sources on the first
// read, so the presentation copy never copies it. Thread-safe get_or_init
// (init may run more than once in a race, but only one result is kept).
template <typename T>
struct DerivedCache
{
	DerivedCache() = default;
	DerivedCache(const DerivedCache&) { }
	DerivedCache(DerivedCache&& other) noexcept { this->Slot.store(other.Slot.load()); }

	DerivedCache& operator=(const DerivedCache&)
	{
		this->reset();
		return *this;
	}

	DerivedCache& operator=(DerivedCache&& other) noexcept
	{
		this->Slot.store(other.Slot.load());
		return *this;
	}

	// nullptr when not built yet.
	const T* get() const { return this->Slot.load().get(); }

	template <typename F>
	const T& get_or_init(F&& init) const
	{
		if (auto cur = this->Slot.load())
			return *cur;

		std::shared_ptr<const T> fresh = std::make_shared<const T>(std::forward<F>(init)());
		std::shared_ptr<const T> expected;
		this->Slot.compare_exchange_strong(expected, fresh);
		return *this->Slot.load(); // the winner's value
	}

	// Needs exclusive access (no concurrent readers holding a reference).
	void reset() { this->Slot.store(nullptr); }

private:
	mutable std::atomic<std::shared_ptr<const T>> Slot;
};

// ============================================================================
// ChunkedVec<T>
// ============================================================================

// Elements per chunk: small enough that a scattered write costs the copy
// little, large enough that the change marks stay few.
inline constexpr std::size_t CHUNK = 256;

template <typename T>
struct ChunkedVec
{
	// ---- Construction --------------------------------------------------

	ChunkedVec() = default;

	explicit ChunkedVec(std::vector<T> values)
		: Len(values.size())
	{
		this->Chunks.reserve((this->Len + CHUNK - 1) / CHUNK);
		for (std::size_t at = 0; at < this->Len; at += CHUNK)
			this->Chunks.emplace_back(
				std::make_move_iterator(values.begin() + at),
				std::make_move_iterator(values.begin() + std::min(at + CHUNK, this->Len)));
	}

	template <std::ranges::input_range R>
	ChunkedVec(std::from_range_t, R&& range)
		: ChunkedVec(std::vector<T>(std::from_range, std::forward<R>(range)))
	{ }

	// A vector of `len` copies of `value`.
	static ChunkedVec filled(const T& value, std::size_t len)
	{
		ChunkedVec out;
		out.Len = len;
		for (std::size_t left = len; left > 0;)
		{
			const std::size_t take = std::min(left, CHUNK);
			out.Chunks.emplace_back(take, value);
			left -= take;
		}
		return out;
	}

	ChunkedVec(ChunkedVec&&) noexcept = default;
	ChunkedVec& operator=(ChunkedVec&&) noexcept = default;

	// A clone is a full, independent vector that has synced nothing.
	ChunkedVec(const ChunkedVec& other)
		: Chunks(other.Chunks)
		, Len(other.Len)
	{ }

	ChunkedVec& operator=(const ChunkedVec& other)
	{
		if (this == &other)
			return *this;

		this->Chunks = other.Chunks;
		this->Len = other.Len;
		this->Changed.clear();
		this->Reshaped = true;
		this->Mark.renew();
		return *this;
	}

	// ---- Size ----------------------------------------------------------

	std::size_t size() const noexcept { return this->Len; }
	bool empty() const noexcept { return this->Len == 0; }

	// ---- Read ----------------------------------------------------------

	const T* get(std::size_t index) const
	{
		if (index >= this->Len)
			return nullptr;
		return &this->Chunks[index / CHUNK][index % CHUNK];
	}

	const T& operator[](std::size_t index) const
	{
		assert(index < this->Len);
		return this->Chunks[index / CHUNK][index % CHUNK];
	}

	auto iter() const { return this->Chunks | std::views::join; }

	std::vector<T> to_vec() const
	{
		std::vector<T> out;
		out.reserve(this->Len);
		for (const auto& chunk : this->Chunks)
			out.insert(out.end(), chunk.begin(), chunk.end());
		return out;
	}

	// ---- Write (marks the touched chunk) -------------------------------

	T* get_mut(std::size_t index)
	{
		if (index >= this->Len)
			return nullptr;
		this->note(index / CHUNK);
		return &this->Chunks[index / CHUNK][index % CHUNK];
	}

	T& operator[](std::size_t index)
	{
		assert(index < this->Len);
		this->note(index / CHUNK);
		return this->Chunks[index / CHUNK][index % CHUNK];
	}

	void push(T value)
	{
		if (this->Len % CHUNK == 0)
			this->Chunks.emplace_back().reserve(CHUNK);

		this->Chunks.back().push_back(std::move(value));
		++this->Len;
		this->note_all();
	}

	// Every element mutably; the copy takes every chunk again.
	auto iter_mut()
	{
		this->note_all();
		return this->Chunks | std::views::join;
	}

	void fill(const T& value)
	{
		for (auto& chunk : this->Chunks)
			std::ranges::fill(chunk, value);
		this->note_all();
	}

	// ---- Sync ----------------------------------------------------------

	// Bring `mirror`, a presentation copy, up to this vector: only the chunks
	// written since the last sync into it, or all of it when it is another
	// copy or the layout changed.
	void sync_into(ChunkedVec& mirror)
	{
		if (this->Reshaped || !this->Mark.knows(mirror.Mark))
			this->copy_all_into(mirror);
		else
			this->copy_changed_into(mirror);

		std::ranges::fill(this->Changed, std::uint64_t { 0 });
		this->Reshaped = false;
		this->Mark.synced(mirror.Mark);
	}

	// ---- Comparison ----------------------------------------------------

	bool operator==(const ChunkedVec& other) const
	{
		return this->Len == other.Len && std::ranges::equal(this->iter(), other.iter());
	}

	// Also covers std::vector<T>, std::array<T, N>, C arrays.
	bool operator==(std::span<const T> other) const
	{
		return this->Len == other.size() && std::ranges::equal(this->iter(), other);
	}

private:
	void note(std::size_t chunk)
	{
		const std::size_t word = chunk / 64;
		if (word >= this->Changed.size())
			this->Changed.resize(word + 1, 0);
		this->Changed[word] |= std::uint64_t { 1 } << (chunk % 64);
	}

	void note_all() { this->Reshaped = true; }

	void copy_all_into(ChunkedVec& mirror) const
	{
		mirror.Chunks = this->Chunks;
		mirror.Len = this->Len;
	}

	void copy_changed_into(ChunkedVec& mirror) const
	{
		for (std::size_t word = 0; word < this->Changed.size(); ++word)
		{
			std::uint64_t bits = this->Changed[word];
			while (bits != 0)
			{
				const std::size_t chunk = word * 64 + std::countr_zero(bits);
				bits &= bits - 1;
				mirror.Chunks[chunk] = this->Chunks[chunk];
			}
		}
	}

	std::vector<std::vector<T>> Chunks;
	std::size_t Len = 0;
	std::vector<std::uint64_t> Changed; // one bit per chunk written since last sync
	bool Reshaped = true;               // chunk layout changed (push, resize)
	SyncMark Mark;
};

// ============================================================================
// std::hash (content hash, same as the Rust impls)
// ============================================================================

template <typename T>
struct std::hash<Synced<T>>
{
	std::size_t operator()(const Synced<T>& s) const
	{
		return std::hash<T> {}(s.get());
	}
};

template <typename T>
struct std::hash<ChunkedVec<T>>
{
	std::size_t operator()(const ChunkedVec<T>& v) const
	{
		std::size_t seed = v.size();
		for (const T& e : v.iter())
			seed ^= std::hash<T> {}(e) + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2);
		return seed;
	}
};
