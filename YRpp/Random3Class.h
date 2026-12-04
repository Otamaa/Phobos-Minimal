#pragma once

#include <Base/Macros.h>

#include <array>
#include <Straws.h>

template<class T>
COMPILETIMEEVAL int Pick_Random_Number(T& generator, int minval, int maxval)
{
	/*
	**	Test for shortcut case where the range is null and thus
	**	the number to return is actually implicit from the
	**	parameters.
	*/
	if (minval == maxval) return(minval);

	/*
	**	Ensure that the min and max range values are in proper order.
	*/
	if (minval > maxval)
	{
		int temp = minval;
		minval = maxval;
		maxval = temp;
	}

	/*
	**	Find the highest bit that fits within the magnitude of the
	**	range of random numbers desired. Notice that the scan is
	**	limited to the range of significant bits returned by the
	**	random number algorithm.
	*/
	int magnitude = maxval - minval;
	int highbit = T::SIGNIFICANT_BITS - 1;
	while ((magnitude & (1 << highbit)) == 0 && highbit > 0)
	{
		highbit--;
	}

	/*
	**	Create a full bit mask pattern that has all bits set that just
	**	barely covers the magnitude of the number range desired.
	*/
	int mask = ~((~0L) << (highbit + 1));

	/*
	**	Keep picking random numbers until it fits within the magnitude desired. With a
	**	good random number generator, it will have to perform this loop an average
	**	of one and a half times.
	*/
	int pick = magnitude + 1;
	while (pick > magnitude)
	{
		pick = generator() & mask;
	}

	/*
	**	Finally, bias the random number pick to the start of the range
	**	requested.
	*/
	return(pick + minval);
}

// Random3 — Random3Straw (RandomStraw<Random3Class>)
//   Pool of 32 Random3Class instances — high-quality PRNG pool.
//   Used exclusively in PKStraw ENCODE path for Blowfish session key generation.
//   Template: RandomStraw<T> — generic Straw adapter for any RNG class.
// ---------------------------------------------------------------------------
class Random3Class
{
public:

	enum {
		TABLE_SIZE = 20,
		SIGNIFICANT_BITS = 32				// Random number bit significance.
	};
	
	COMPILETIMEEVAL explicit Random3Class(unsigned seed1, unsigned seed2) noexcept
		: Seed(seed1), Index(seed2)
	{}

	COMPILETIMEEVAL operator int() { return operator()(); }

	COMPILETIMEEVAL int operator()()
	{
		int loword = this->Seed;
		int hiword = this->Index++;
		for (int i = 0; i < 4; i++)
		{
			int hihold = hiword;                                   /// save hiword for later
			int temp = hihold ^ Mix1[i];                        /// mix up bits of hiword
			int itmpl = temp & 0xffff;                         /// decompose to hi & lo
			int itmph = temp >> 16;                             /// 16-bit words
			temp = itmpl * itmpl + ~(itmph * itmph);             /// do a multiplicative mix
			temp = (temp >> 16) | (temp << 16);                  /// swap hi and lo halves
			hiword = loword ^ ((temp ^ Mix2[i]) + itmpl * itmph);  /// loword mix
			loword = hihold;                                       /// old hiword is loword
		}
		return(hiword);
	}

	COMPILETIMEEVAL int operator()(int min, int max)
	{
		return(Pick_Random_Number(*this, min, max));
	}

	template<typename T> T 
	COMPILETIMEEVAL operator()(T minval, T maxval) { return (T)(*this)(int(minval), int(maxval)); }

protected:
	int Seed;
	int Index;

private:
	static COMPILETIMEEVAL reference<unsigned, 0x839644u, TABLE_SIZE> Mix1 {};
	static COMPILETIMEEVAL reference<unsigned, 0x839690u, TABLE_SIZE> Mix2 {};
};
static_assert(sizeof(Random3Class) == 0x8);

class Random3Straw : public Straw
{
public:
	static COMPILETIMEEVAL reference<Random3Straw, 0xA8E7B0u> const Instance {};

	virtual ~Random3Straw() override { JMP_THIS(0x661C70); }
	virtual int Get(void* source, int slen) override { JMP_THIS(0x661C10); }

private:
	DWORD m_currentSeedBits;
	DWORD m_currentRandoms;
	Random3Class m_randomArray[32];

private:
	Random3Straw(const Random3Straw&) = delete;
	Random3Straw& operator=(const Random3Straw&) = delete;
};
