#include "Body.h"

#include <Ext/BulletType/Body.h>

#include <AircraftClass.h>
#include <InfantryClass.h>
#include <BuildingClass.h>

#include <Utilities/Patch.h>
#include <Utilities/Macro.h>

//BulletClass_Logics
DEFINE_JUMP(LJMP, 0x469AC1, 0x469AF0) // Skip random scatter in vanilla code

int GetScatterResult(BulletClass* pThis
	, int SecondaryScatter_Proportion
	, Nullable<Leptons>& SecondaryScatter_Min
	, Nullable<Leptons>& SecondaryScatter_Max

	)
{
	const auto pTypeExt = BulletTypeExtContainer::Instance.Find(pThis->Type);
	int min = pTypeExt->BallisticScatterMin.Get(static_cast<Leptons>(0));
	const auto nMaxDef = Leptons(2 * RulesClass::Instance->BallisticScatter);
	int max = pTypeExt->BallisticScatterMax.Get(nMaxDef);

	if(ScenarioClass::Instance->Random.RandomFromMax(99) < SecondaryScatter_Proportion)
	{
		min = SecondaryScatter_Min.Get(static_cast<Leptons>(0));
		max = SecondaryScatter_Max.Get(nMaxDef);
	}

	return ScenarioClass::Instance->Random.RandomRanged(min , max);
}

ASMJIT_PATCH(0x46874E, BulletClass_Unlimbo_FlakScatter, 0x5)
{
	GET(FakeBulletClass*, pThis, EBX);
	GET_BASE(CoordStruct*, pDest, 0x8);

	const auto nDistance = pDest->DistanceFrom(pThis->TargetCoords);
	const auto pTypeExt = pThis->_GetTypeExtData();
	const int min = pTypeExt->BallisticScatterMin.isset() ? pTypeExt->BallisticScatterMin.Fetch() : static_cast<Leptons>(0);
	const int max = pTypeExt->BallisticScatterMax.Get(RulesClass::Instance->BallisticScatter);
	const auto range = pThis->WeaponType ? pThis->WeaponType->Range : pThis->Range;

	R->EAX(int((nDistance * ScenarioClass::Instance->Random.RandomRanged(2 * min, 2 * max)))
		/ range);

	return 0x4687EB;
}
