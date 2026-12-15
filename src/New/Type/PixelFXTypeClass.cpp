#include "PixelFXTypeClass.h"

Enumerable<PixelFXTypeClass>::container_t Enumerable<PixelFXTypeClass>::Array;

void PixelFXTypeClass::AddDefaults()
{
	struct PixelFXType
	{
		const char* Name;
		Point3D Color;
		Point3D Dim;
		int Jitter;
		int LifeMask;
		int RateMax;
		int RateMin;
	};

	static constexpr PixelFXType PixelArray[2] =
	{
		{
			{ "DefaultFirst" },
			{ 158, 158, 224 },  // Color
			{ 40,  40,  80 },  // Dim
			5,                  // Jitter
			4095,               // LifeMask
			12,                 // RateMax
			3                   // RateMin
		},
		{ 
			{ "DefaultSecond" },
			{ 255, 255, 240 },  // Color
			{ 176, 144,   0 },  // Dim
			0,                  // Jitter
			4095,               // LifeMask
			30,                 // RateMax
			15                  // RateMin
		}
	};

	for (auto const nDefault : PixelArray) {
		if (auto pVanillaArmor = FindOrAllocate(nDefault.Name)) {
			pVanillaArmor->Color = nDefault.Color;
			pVanillaArmor->Dim = nDefault.Dim;
			pVanillaArmor->Jitter = nDefault.Jitter;
			pVanillaArmor->LifeMask = nDefault.LifeMask;
			pVanillaArmor->RateMax = nDefault.RateMax;
			pVanillaArmor->RateMin = nDefault.RateMin;
		}
	}
}

void PixelFXTypeClass::LoadFromINI(CCINIClass* pINI)
{
	const char* pSection = this->Name.c_str();

	INI_EX exINI(pINI);

	this->Color.Read(exINI, pSection, "Color");
	this->Dim.Read(exINI, pSection, "Dim");
	this->Jitter.Read(exINI, pSection, "Jitter");
	this->LifeMask.Read(exINI, pSection, "LifeMask");
	this->RateMax.Read(exINI, pSection, "RateMax" );
	this->RateMin.Read(exINI, pSection, "RateMin");
}

template <typename T>
void PixelFXTypeClass::Serialize(T& Stm)
{
	Stm
		.Process(this->Color)
		.Process(this->Dim)
		.Process(this->Jitter)
		.Process(this->LifeMask)
		.Process(this->RateMax)
		.Process(this->RateMin)
		;
};

void PixelFXTypeClass::LoadFromStream(PhobosStreamReader& Stm)
{
	this->Serialize(Stm);
}

void PixelFXTypeClass::SaveToStream(PhobosStreamWriter& Stm)
{
	this->Serialize(Stm);
}
