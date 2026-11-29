#pragma once

#include <Ext/Foot/Body.h>
#include <UnitClass.h>

class UnitTypeExtData;
class UnitExtData : public FootExtData
{
public:
	using base_type = UnitClass;
	static COMPILETIMEEVAL const char* ClassName = "UnitExtData";
	static COMPILETIMEEVAL const char* BaseClassName = "UnitClass";
	static COMPILETIMEEVAL DWORD Canary = 0x0AE020BF;

public:
#pragma region classMembers

	CDTimerClass SimpleDeployerAnimationTimer {};
	CDTimerClass UnitAutoDeployTimer {};
	CDTimerClass Convert_Deploy_Delay {};

	// if the unit marks cell occupation flags, this is set to whether it uses the "high" occupation members
	OptionalStruct<bool, true> AltOccupation {};

	CDTimerClass MultiWeaponTurretResetTimer {};
#pragma endregion

public:

	UnitExtData(UnitClass* pObj);

	UnitExtData() = default;

	virtual ~UnitExtData() = default;

	virtual void InvalidatePointer(AbstractClass* ptr, bool bRemoved, AbstractType  type) override
	{
		this->FootExtData::InvalidatePointer(ptr, bRemoved, type);
	}

	virtual void LoadFromStream(PhobosStreamReader& Stm) override
	{
		this->FootExtData::LoadFromStream(Stm);
		Stm.Process(this->AltOccupation)
		.Process(this->SimpleDeployerAnimationTimer)
		.Process(this->UnitAutoDeployTimer)
		.Process(this->Convert_Deploy_Delay)
		.Process(this->MultiWeaponTurretResetTimer)
			
			;
	}

	virtual void SaveToStream(PhobosStreamWriter& Stm) override
	{
		const_cast<UnitExtData*>(this)->FootExtData::SaveToStream(Stm);
		Stm.Process(this->AltOccupation)
		.Process(this->SimpleDeployerAnimationTimer)
		.Process(this->UnitAutoDeployTimer)
		.Process(this->Convert_Deploy_Delay)
		.Process(this->MultiWeaponTurretResetTimer)
		;
	}

	virtual AbstractType WhatIam() const { return base_type::AbsID; }
	virtual int GetSize() const { return sizeof(*this); };

	virtual void CalculateCRC(CRCEngine& crc) const
	{
		this->FootExtData::CalculateCRC(crc);
	}

	FORCEDINLINE UnitClass* This() const { return reinterpret_cast<UnitClass*>(this->AttachedToObject); }
	FORCEDINLINE const UnitClass* This_Const() const { return reinterpret_cast<const UnitClass*>(this->AttachedToObject); }
	FORCEDINLINE UnitTypeExtData* GetTypeExtData() const { return ((UnitTypeExtData*)TypeExtData); }

	static double GetPrimaryRadian(UnitClass* pThis);

public:

};

class UnitExtContainer final : public Container<UnitExtData>
	, public ContainerSaveLoad<UnitExtContainer, UnitExtData>
{
public:
	static COMPILETIMEEVAL const char* ClassName = "UnitExtContainer";

public:
	static UnitExtContainer Instance;

	static bool HasDeployingAnim(TechnoTypeClass* pUnitType);
	static bool CheckDeployRestrictions(FootClass* pUnit, bool isDeploying);
	static void CreateDeployingAnim(UnitClass* pUnit, bool isDeploying);

	virtual bool SaveGlobal(PhobosStreamWriter& stm) { return true; }
	virtual bool LoadGlobal(PhobosStreamReader& stm) { return true; }

};

class UnitTypeExtData;
class NOVTABLE FakeUnitClass : public UnitClass
{
public:
	HRESULT __stdcall __Load(IStream* pStm);
	HRESULT __stdcall __Save(IStream* pStm, BOOL fClearDirty);

	int  __GetCrewCount();

	bool _Paradrop(CoordStruct* pCoords);
	bool _Harvesting();

	CoordStruct* _GetFLH(CoordStruct* buffer, int wepon, int baseX , int baseY , int baseZ);
	int _Mission_Attack();
	int _Mission_AreaGuard();

	FireError _Can_Fire(AbstractClass* target, int which, bool check_fire_coord);

	void _Deploy();
	void _UnDeploy();

	void _SetOccupyBit(CoordStruct* pCrd);
	void _ClearOccupyBit(CoordStruct* pCrd);

	void _RemoveGunner(FootClass* gunner);

	void _Detach(AbstractClass* target, bool all);
	DamageState _Take_Damage(int* damage, int distance, WarheadTypeClass* warhead, TechnoClass* source, bool ignoreDefenses, bool PreventsPassengerEscape, HouseClass* sourceHouse);

	FORCEDINLINE UnitExtData* _GetExtData() {
		return *reinterpret_cast<UnitExtData**>(((DWORD)this) + AbstractExtOffset);
	}

	FORCEDINLINE UnitTypeExtData* _GetTypeExtData() {
		return ((UnitTypeExtData*)this->_GetExtData()->TypeExtData);
	}
};
static_assert(sizeof(FakeUnitClass) == sizeof(UnitClass), "Invalid Size !");