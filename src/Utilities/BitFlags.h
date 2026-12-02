#include <array>
#include <bit>
#include <cstdint>
#include <tuple>
#include <type_traits>

#include <Utilities/Savegame.h>

template <typename EnumT>
struct BitFlags
{
	using UnderlyingT = std::underlying_type_t<EnumT>;

	static constexpr size_t BitCount = static_cast<size_t>(EnumT::Count);

	// Smallest native word that holds all flags; capped at 32-bit (native on x86-32)
	using WordT = std::conditional_t<(BitCount <= 8), uint8_t,
		std::conditional_t<(BitCount <= 16), uint16_t, uint32_t>>;

	static constexpr size_t WordBits = sizeof(WordT) * 8;
	static constexpr size_t WordCount = (BitCount == 0) ? 1 : (BitCount + WordBits - 1) / WordBits;

	// --- Compile-Time Safety Guardrails ---
	static_assert(std::is_unsigned_v<UnderlyingT>,
		"BitFlags enum must have an unsigned underlying type (e.g., enum class MyFlag : uint32_t).");
	static_assert(BitCount > 0,
		"BitFlags enum must define at least one flag before EnumT::Count.");
	static_assert(BitCount <= 1024,
		"BitFlags exceeded 1024 flags—consider splitting into separate components!");

	std::array<WordT, WordCount> words { }; // Always zero-initialized

private:
	// ------------------------------------------------------------
	// Internal helpers
	// ------------------------------------------------------------
	static constexpr size_t WordOf(size_t idx) noexcept { return idx / WordBits; }

	static constexpr WordT MaskOf(size_t idx) noexcept
	{
		return static_cast<WordT>(WordT { 1 } << (idx % WordBits));
	}

	constexpr bool TestIdx(size_t idx) const noexcept
	{
		return (words[WordOf(idx)] & MaskOf(idx)) != 0;
	}

	constexpr void SetIdx(size_t idx, bool value) noexcept
	{
		const WordT mask = MaskOf(idx);
		WordT& word = words[WordOf(idx)];

		if (value)
			word |= mask;
		else
			word &= static_cast<WordT>(~mask);
	}

public:
	// ------------------------------------------------------------
	// Single-Flag Operations
	// ------------------------------------------------------------
	constexpr bool Has(EnumT flag) const noexcept
	{
		return TestIdx(static_cast<size_t>(flag));
	}

	template <bool value>
	constexpr void Set(EnumT flag) noexcept
	{
		SetIdx(static_cast<size_t>(flag), value);
	}

	constexpr void SetWith(EnumT flag, bool value) noexcept
	{
		SetIdx(static_cast<size_t>(flag), value);
	}

	constexpr bool ExchangeWith(EnumT flag, bool value) noexcept
	{
		const bool oldValue = Has(flag);
		SetIdx(static_cast<size_t>(flag), value);
		return oldValue;
	}

	template <bool value>
	constexpr bool Exchange(EnumT flag) noexcept
	{
		return ExchangeWith(flag, value);
	}

	constexpr void Flip(EnumT flag) noexcept
	{
		const auto idx = static_cast<size_t>(flag);
		words[WordOf(idx)] ^= MaskOf(idx);
	}

	// ------------------------------------------------------------
	// Multi-Flag & Query Operations
	// ------------------------------------------------------------
	template <typename... Flags>
	constexpr auto GetMany(Flags... flags) const noexcept
	{
		static_assert(sizeof...(Flags) > 0, "GetMany() requires at least one flag!");
		static_assert((std::is_same_v<Flags, EnumT> && ...), "All arguments must match EnumT!");
		return std::make_tuple(Has(flags)...);
	}

	template <typename... Flags>
	constexpr bool HasAny(Flags... flags) const noexcept
	{
		static_assert((std::is_same_v<Flags, EnumT> && ...), "All arguments must match EnumT!");
		return (Has(flags) || ...);
	}

	template <typename... Flags>
	constexpr bool HasAll(Flags... flags) const noexcept
	{
		static_assert((std::is_same_v<Flags, EnumT> && ...), "All arguments must match EnumT!");
		return (Has(flags) && ...);
	}

	constexpr bool Any() const noexcept
	{
		for (const WordT w : words)
			if (w != 0) return true;
		return false;
	}

	constexpr bool None() const noexcept { return !Any(); }

	constexpr size_t CountSet() const noexcept
	{
		size_t total = 0;
		for (const WordT w : words)
			total += static_cast<size_t>(std::popcount(w));
		return total;
	}

	constexpr void Clear() noexcept { words.fill(0); }

	constexpr bool operator==(const BitFlags&) const noexcept = default;

	// ------------------------------------------------------------
	// Version-Safe Save / Load Serialization
	// Stream format is unchanged (count + one bool per bit),
	// so existing save files stay compatible.
	// ------------------------------------------------------------
	bool Save(PhobosStreamWriter& Stm) const
	{
		uint32_t savedBitCount = static_cast<uint32_t>(BitCount);
		if (!Stm.Process(savedBitCount))
			return false;

		for (size_t i = 0; i < BitCount; ++i)
		{
			bool bit = TestIdx(i);
			if (!Stm.Process(bit))
				return false;
		}
		return true;
	}

	bool Load(PhobosStreamReader& Stm, bool RegisterForChange)
	{
		Clear();

		uint32_t savedBitCount = 0;
		if (!Stm.Process(savedBitCount))
			return false;

		for (uint32_t i = 0; i < savedBitCount; ++i)
		{
			bool bit = false;
			if (!Stm.Process(bit))
				return false;

			// Only apply bits that still exist in the current EnumT::Count
			if (!bit || i >= BitCount)
				continue;

			SetIdx(i, true);
		}
		return true;
	}
};