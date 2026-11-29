#pragma once

// CppArc<T>: Rust's Arc, in C++.
//
// One pointer (8 bytes) to a single heap block holding the count and the
// value together. std::shared_ptr is 16 bytes because it carries a pointer to
// the value AND a pointer to a separate control block; here the value lives
// inside the block, so one pointer reaches both.
//
// Shared access is read-only (const T&), as in Rust. No weak references.
// A moved-from Arc is null; only assign or destroy it.

#include <atomic>
#include <cstddef>
#include <expected>
#include <utility>

template <typename T>
struct CppArc
{
	// ---- Construction --------------------------------------------------

	CppArc() = default; // null

	template <typename... Args>
	static CppArc make(Args&&... args)
	{
		return CppArc(new Block(std::forward<Args>(args)...));
	}

	// Copy = Arc::clone: one relaxed increment.
	CppArc(const CppArc& other) noexcept : Ptr(other.Ptr)
	{
		if (this->Ptr)
			this->Ptr->Count.fetch_add(1, std::memory_order_relaxed);
	}

	CppArc(CppArc&& other) noexcept : Ptr(std::exchange(other.Ptr, nullptr)) {}

	CppArc& operator=(const CppArc& other) noexcept
	{
		CppArc copy(other);
		std::swap(this->Ptr, copy.Ptr);
		return *this;
	}

	CppArc& operator=(CppArc&& other) noexcept
	{
		CppArc moved(std::move(other));
		std::swap(this->Ptr, moved.Ptr);
		return *this;
	}

	~CppArc() { this->release(); }

	// ---- Access --------------------------------------------------------

	const T& operator*() const noexcept { return this->Ptr->Value; }
	const T* operator->() const noexcept { return &this->Ptr->Value; }
	explicit operator bool() const noexcept { return this->Ptr != nullptr; }

	void reset() noexcept
	{
		this->release();
		this->Ptr = nullptr;
	}

	// ---- Count / identity ----------------------------------------------

	std::size_t use_count() const noexcept
	{
		if (!this->Ptr)
			return 0;
		return this->Ptr->Count.load(std::memory_order_acquire);
	}

	// Arc::ptr_eq: same block, not equal values.
	bool operator==(const CppArc& other) const noexcept { return this->Ptr == other.Ptr; }

	// ---- Take the value out --------------------------------------------

	// Arc::try_unwrap: the value if this is the last handle, else the Arc back.
	static std::expected<T, CppArc> try_unwrap(CppArc&& self)
	{
		std::size_t one = 1;
		if (!self.Ptr->Count.compare_exchange_strong(one, 0, std::memory_order_acq_rel, std::memory_order_relaxed))
			return std::unexpected(std::move(self));

		T value(std::move(self.Ptr->Value));
		delete self.Ptr;
		self.Ptr = nullptr;
		return value;
	}

	// Arc::unwrap_or_clone: moved out if last handle, otherwise copied.
	static T unwrap_or_clone(CppArc&& self)
	{
		auto result = try_unwrap(std::move(self));
		if (result)
			return std::move(*result);

		return T(*result.error());
	}

private:
	struct Block
	{
		template <typename... Args>
		explicit Block(Args&&... args) : Value(std::forward<Args>(args)...) {}

		std::atomic<std::size_t> Count { 1 };
		T Value;
	};

	explicit CppArc(Block* ptr) noexcept : Ptr(ptr) {}

	void release() noexcept
	{
		if (!this->Ptr)
			return;
		if (this->Ptr->Count.fetch_sub(1, std::memory_order_release) != 1)
			return;

		std::atomic_thread_fence(std::memory_order_acquire);
		delete this->Ptr;
	}

	Block* Ptr = nullptr;
};