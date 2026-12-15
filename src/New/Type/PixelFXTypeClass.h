#pragma once

#include <Utilities/Enumerable.h>
#include <Utilities/TemplateDefB.h>
#include <Point3D.h>

class PixelFXTypeClass final : public Enumerable<PixelFXTypeClass>
{
public:
	static COMPILETIMEEVAL const char* MainSection = "PixelFXTypes";
	static COMPILETIMEEVAL const char* ClassName = "PixelFXTypeClass";

public:

	Valueable<Point3D> Color { };
	Valueable<Point3D> Dim { };
	Valueable<int> Jitter { };
	Valueable<int> LifeMask { };
	Valueable<int> RateMax { };
	Valueable<int> RateMin { };

	PixelFXTypeClass(const char* pTitle) : Enumerable<PixelFXTypeClass>(pTitle) {}
	virtual ~PixelFXTypeClass() = default;

	static void AddDefaults();

	void LoadFromINI(CCINIClass* pINI);
	void LoadFromStream(PhobosStreamReader& Stm);
	void SaveToStream(PhobosStreamWriter& Stm);

private:
	template <typename T>
	void Serialize(T& Stm);
};