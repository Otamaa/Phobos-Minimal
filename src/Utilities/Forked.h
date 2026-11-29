#pragma once

// A world field as a copy-on-write value that knows whether it was written.
//
// An object's turn runs on a private fork of the world. Every world field is
// a Forked<T>: a fork takes one Arc handle per field, a turn copies
// only the fields it writes, and the fork can say which those were and drop
// them again.
//
//  - Inline (ordinary play): the value sits in the field. A NON-const access
//    marks it written; use get() / std::as_const() to read without marking.
//  - Forked::share(f) moves the value behind an Arc before the world
//    is forked. Forked::fork(f) of a shared field is another handle on the
//    same value, no copy.
//  - The first write through a handle gives it its own copy (inline again)
//    and keeps the base it copied. Forked::restore_from() drops the copy and
//    reads the kept base again without touching the refcount.
//  - Forked::unshare(f) takes the value back inline once the forks are gone.
//
// Forked never changes a value; a copy is a full, independent, unwritten
// inline value. Writes through interior mutability are not noted, and on a
// shared value every fork sees them.
//
// The operations are static functions (as Arc's are) so
// they never collide with a name on the value itself.
//
// A moved-from Forked is valid but unspecified: only assign or destroy it.

#include <concepts>
#include <optional>
#include <stdexcept>
#include <utility>

#include <Utilities/Arc.h>

template <typename T>
struct Forked
{
	// ---- Construction --------------------------------------------------

	Forked() requires std::default_initializable<T> : Forked(T()) {}
	Forked(T value) : Value(std::move(value)) {}

	Forked(Forked&&) noexcept = default;
	Forked& operator=(Forked&&) noexcept = default;

	// A copy is a full, independent value, inline and unwritten.
	Forked(const Forked& other) requires std::copy_constructible<T>
		: Value(std::in_place, other.get())
	{}

	Forked& operator=(const Forked& other) requires std::copy_constructible<T>
	{
		if (this == &other)
			return *this;

		T copy(other.get());
		this->Value.emplace(std::move(copy));
		this->Handle.reset();
		this->Written = false;
		return *this;
	}

	// ---- Read ----------------------------------------------------------

	const T& get() const noexcept
	{
		if (this->Value) [[likely]]
			return *this->Value;
		return *this->Handle;
	}

	const T& operator*() const noexcept { return this->get(); }
	const T* operator->() const noexcept { return &this->get(); }

	// ---- Write (marks written; copies a shared value first) ------------

	T& operator*() requires std::copy_constructible<T> { return this->write(); }
	T* operator->() requires std::copy_constructible<T> { return &this->write(); }

	// ---- State ---------------------------------------------------------

	// Whether a non-const access handed the value out since the flag was
	// last cleared, or since the value was shared. A shared value is not written.
	static bool written(const Forked& self) noexcept
	{
		return self.is_inline() && self.Written;
	}

	static void clear_written(Forked& self) noexcept
	{
		self.Written = false;
	}

	// ---- Share / unshare -----------------------------------------------

	// Move the value behind an Arc, unwritten, for a world about to be
	// forked. A shared value stays as it is.
	static void share(Forked& self)
	{
		if (!self.is_inline())
			return;

		self.Handle = CppArc<T>::make(std::move(*self.Value));
		self.Value.reset();
		self.Written = false;
	}

	// Take a shared value back inline, unwritten, once every fork is gone.
	// An inline value stays as it is and lets go of any base it kept.
	// Throws std::logic_error when a fork still holds the shared value.
	static void unshare(Forked& self)
	{
		if (self.is_inline())
		{
			self.Handle.reset();
			return;
		}

		auto result = CppArc<T>::try_unwrap(std::move(self.Handle));
		if (!result)
		{
			self.Handle = std::move(result.error());
			throw std::logic_error("a fork still holds a shared value");
		}

		self.Value.emplace(std::move(*result));
		self.Written = false;
	}

	// ---- Fork / restore ------------------------------------------------

	// A fork's handle on this field: shared -> another handle on the same
	// value, no copy; inline -> a full copy.
	static Forked fork(const Forked& self) requires std::copy_constructible<T>
	{
		if (self.is_inline())
			return Forked(self);

		return Forked(SharedTag { }, self.Handle);
	}

	// Become `base`'s fork again, dropping whatever this fork wrote. A fork
	// of a shared `base` goes back to the handle it kept, refcount untouched.
	static void restore_from(Forked& self, const Forked& base) requires std::copy_constructible<T>
	{
		if (!self.has_base(base))
		{
			self = fork(base);
			return;
		}

		self.Value.reset(); // no-op when already shared
		self.Written = false;
	}

	// ---- Take apart ----------------------------------------------------

	// The value itself, moved out. A shared value is copied unless this is
	// its last handle.
	T into_inner() && requires std::copy_constructible<T>
	{
		if (this->Value)
			return std::move(*this->Value);

		return CppArc<T>::unwrap_or_clone(std::move(this->Handle));
	}

private:
	struct SharedTag {};

	Forked(SharedTag, CppArc<T> handle) : Handle(std::move(handle)) {}

	bool is_inline() const noexcept { return this->Value.has_value(); }

	// Whether `base` is shared and is the value this handle shares or kept.
	bool has_base(const Forked& base) const noexcept
	{
		return !base.is_inline() && this->Handle == base.Handle;
	}

	T& write() requires std::copy_constructible<T>
	{
		if (this->Value) [[likely]]
		{
			this->Written = true;
			return *this->Value;
		}
		return this->write_shared();
	}

	// First write on a shared field: take an own copy, written, keep the base.
	T& write_shared() requires std::copy_constructible<T>
	{
		T copy(*this->Handle);
		this->Value.emplace(std::move(copy));
		this->Written = true;
		return *this->Value;
	}

	// Engaged = Inline. Empty = Shared (Handle set).
	std::optional<T> Value;
	// Shared: the value the forks read together.
	// Inline: the base this handle copied on its first write, or null.
	CppArc<T> Handle;
	bool Written = false;
};