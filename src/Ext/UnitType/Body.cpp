#include "Body.h"
#include <Utilities/Macro.h>

#include <TerrainTypeClass.h>

UnitTypeExtContainer UnitTypeExtContainer::Instance;

bool UnitTypeExtData::LoadFromINI(CCINIClass * pINI, bool parseFailAddr)
{
	if (!this->FootTypeExtData::LoadFromINI(pINI, parseFailAddr))
		return false;

	auto pThis = this->This();
	const char* pSection = pThis->ID;

	INI_EX exINI(pINI);
	
	this->DefaultMirageDisguises.Read(exINI, pSection, "DefaultMirageDisguises");
	this->HarvesterLoadRate.Read(exINI, pSection, "HarvesterLoadRate");
	this->HarvesterDumpRate.Read(exINI, pSection, "HarvesterDumpRate");
	this->TheaterImage.Read(exINI, pSection, "Image.", AbstractType::UnitType);
	this->Crush_SelfUncloak.Read(exINI, pSection, "Crush.SelfUncloak");
	this->AttackTarget_WaitForTurreReset.Read(exINI, pSection, "AttackTarget.WaitForTurreReset");

	// MultiWeapon stuff
	if (this->MultiWeapon.Get())
	{
		this->MultiWeapon_ChangeTurret.Read(exINI, pSection, "MultiWeapon.ChangeTurret");
		this->MultiWeapon_TurretResetDelay.Read(exINI, pSection, "MultiWeapon.TurretResetDelay");
		this->MultiWeapon_IdleTurretIndex.Read(exINI, pSection, "MultiWeapon.IdleTurretIndex");
		int const weaponCount = pThis->WeaponCount;
		this->MultiWeapon_TurretIndices.resize(weaponCount, -1);
		std::string _wpIdx = "WeaponTurretIndex";

		for (auto i = 0; i < weaponCount; ++i) {

			Nullable<int> turretIndex = Nullable<int>()(exINI,
				pSection, 
				(_wpIdx + std::to_string(i + 1)).c_str(), false);

			if (turretIndex.isset() && turretIndex.Fetch() >= 0)
				this->MultiWeapon_TurretIndices[i] = turretIndex.Fetch();
		}
	}
	return true;
}

int UnitTypeExtData::GetMultiWeaponTurretIndex(int weaponIndex)
{
	if (weaponIndex >= static_cast<int>(this->MultiWeapon_TurretIndices.size()) || weaponIndex < 0)
		return -1;

	int const index = this->MultiWeapon_TurretIndices[weaponIndex];

	return index < 0 ? weaponIndex : index;
}


template<typename T>
void UnitTypeExtData::Serialize(T& Stm)
{
	Stm
		.Process(this->TurretShape)
		.Process(this->DefaultMirageDisguises)
		.Process(this->HarvesterLoadRate)
		.Process(this->HarvesterDumpRate)
		.Process(this->TheaterImage)
		.Process(this->Crush_SelfUncloak)
		.Process(this->AttackTarget_WaitForTurreReset)

		.Process(this->MultiWeapon_ChangeTurret)
		.Process(this->MultiWeapon_TurretResetDelay)
		.Process(this->MultiWeapon_IdleTurretIndex)
		.Process(this->MultiWeapon_TurretIndices)
		;
}

void UnitTypeExtContainer::LoadFromINI(ext_t::base_type* key, CCINIClass* pINI, bool parseFailAddr)
{
	if (auto ptr = this->Find(key))
	{
		if (!pINI)
		{
			return;
		}

		// Rules first 
		// Other files 
		// when this doesnt match the case it will causing weirdd issues like some value wont be initialized or replaced to default value after parsing
		switch (ptr->Initialized)
		{
		case InitState::Blank:
		{
			if (pINI == CCINIClass::INI_Rules())
			{
				ptr->SetInitState(InitState::Inited);
				ptr->Initialize();
			}
			[[fallthrough]];
		} 
		case InitState::Inited:
		case InitState::Ruled:
		{
			ptr->LoadFromINI(pINI, parseFailAddr);
			ptr->SetInitState(InitState::Ruled);
			[[fallthrough]];
		}
		default:
			break;
		}
	}
}

void UnitTypeExtContainer::WriteToINI(ext_t::base_type* key, CCINIClass* pINI)
{

	if (auto ptr = this->TryFind(key))
	{
		if (!pINI)
		{
			return;
		}

		ptr->WriteToINI(pINI);
	}
}

ASMJIT_PATCH(0x7472B1, UnitTypeClass_CTOR, 0x6)
{
	GET(UnitTypeClass*, pItem, ESI);
	if (!Phobos::Otamaa::DoingLoadGame)
		UnitTypeExtContainer::Instance.Allocate(pItem);
	return 0;
}

ASMJIT_PATCH(0x747316, UnitTypeClass_DTOR, 0x6)
{
	GET(UnitTypeClass*, pItem, ESI);

	UnitTypeExtContainer::Instance.Remove(pItem);

	return 0;
}

#include <Misc/ImageSwapModules.h>

bool FakeUnitTypeClass::_ReadFromINI(CCINIClass* pINI)
{
	bool status = this->UnitTypeClass::LoadFromINI(pINI);
	UnitTypeExtContainer::Instance.LoadFromINI(this, pINI, !status);
	return status;
}

DEFINE_FUNCTION_JUMP(VTABLE, 0x7F627C, FakeUnitTypeClass::_ReadFromINI)

HRESULT __stdcall FakeUnitTypeClass::__Load(IStream* pStm)
{
	HRESULT hr = this->UnitTypeClass::Load(pStm);

	if (SUCCEEDED(hr)) {
		//if (!UnitTypeExtContainer::Instance.LoadByKey(this, pStm))
		//	return PHOBOS_E_EXTDATA_LOAD_FAILED;

		if (Phobos::Config::ArtImageSwap)
			TechnoImageReplacer::Replace(this);
	}

	return hr;
}
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F622C, FakeUnitTypeClass::__Load)

//HRESULT __stdcall FakeUnitTypeClass::__Save(IStream* pStm, BOOL fClearDirty)
//{
//	HRESULT hr = this->UnitTypeClass::Save(pStm, fClearDirty);
//
//	if (SUCCEEDED(hr)) {
//		if (!UnitTypeExtContainer::Instance.SaveByKey(this, pStm))
//			return PHOBOS_E_EXTDATA_SAVE_FAILED;
//	}
//
//	return hr;
//}
//DEFINE_FUNCTION_JUMP(VTABLE, 0x7F6230, FakeUnitTypeClass::__Save)
