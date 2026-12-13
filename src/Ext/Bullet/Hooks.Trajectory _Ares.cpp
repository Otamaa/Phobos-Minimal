#include "Body.h"

#include <Ext/BulletType/Body.h>
#include <Ext/Rules/Body.h>
#include <Ext/BuildingType/Body.h>

#include <Misc/AresTrajectoryHelper.h>

ASMJIT_PATCH(0x6F7511, TechnoClass_InRange_Obstacle, 6)
{
	GET_BASE(WeaponTypeClass* const, pWeapon, 0x10);
	GET_BASE(AbstractClass* const, pTarget, 0xC);
	GET(CoordStruct const* const, pSource, ESI);
	REF_STACK(CoordStruct const, dest, STACK_OFFS(0x3C, 0x1C));

	auto const pThis = (R->Origin() == 0x6F7631)
		? R->EDI<TechnoClass*>()
		: R->EAX<TechnoClass*>();

	auto pResult = AresBulletObstacleHelper::FindFirstImpenetrableObstacle(
		*pSource, dest, pThis, pTarget, pWeapon, pThis->Owner);
	if(!pResult){
		auto subjectToGround = BulletTypeExtContainer::Instance.Find(pWeapon->Projectile)->SubjectToGround.Get();
		const auto newSourceCoords = subjectToGround ? PhobosBulletObstacleHelper::AddFLHToSourceCoords(*pSource, dest, pThis, pTarget, pWeapon, subjectToGround) : *pSource;
		pResult = PhobosBulletObstacleHelper::FindFirstImpenetrableObstacle(newSourceCoords, dest, pThis, pTarget, pThis->Owner, pWeapon, true, subjectToGround);
	}

	// Enable aircraft carriers to search for suitable attack positions on their own
	if (!pResult && pThis->SpawnManager && (pThis->AbstractFlags & AbstractFlags::Foot) && !pThis->IsInAir())
	{
		const auto coords = pThis->Location;
		pThis->Location = *pSource; // Temporarily adjust the coordinates based on the path finding.

		if (pThis->IsNearBridge()) // Near by elevated bridge
		pResult = MapClass::Instance->GetCellAt(*pSource);

		pThis->Location = coords;
	}

	R->EAX(pResult);

	return 0x6F7647;
}ASMJIT_PATCH_AGAIN(0x6F7631, TechnoClass_InRange_Obstacle, 6)


ASMJIT_PATCH(0x4CC360, TrajectoryHelper_GetObstacle, 5)
{
	GET(CellClass* const, pCellSource, ECX);
	GET(CellClass* const, pCellTarget, EDX);
	GET_STACK(CellClass* const, pCellBullet, 0x4);
	REF_STACK(CoordStruct const, crdCur, 0x8);
	GET_STACK(BulletTypeClass*, pType, 0x14);
	GET_STACK(HouseClass*, pOwner, 0x18);

	auto const ret = AresBulletObstacleHelper::GetObstacle(
		pCellSource, pCellTarget, nullptr, nullptr, pCellBullet, crdCur, pType,
		pOwner);

	R->EAX(ret);
	return 0x4CC671;
}

ASMJIT_PATCH(0x4CC100, TrajectoryHelper_FindFirstObstacle, 7)
{
	GET(CoordStruct const* const, pSource, ECX);
	GET(CoordStruct const* const, pTarget, EDX);
	GET_STACK(BulletTypeClass*, pType, 0x4);
	GET_STACK(HouseClass*, pOwner, 0x8);

	auto const ret = AresBulletObstacleHelper::FindFirstObstacle(
		*pSource, *pTarget, nullptr, nullptr, pType, pOwner);

	R->EAX(ret);
	return 0x4CC30B;
}

ASMJIT_PATCH(0x4CC310, TrajectoryHelper_FindFirstImpenetrableObstacle, 5)
{
	GET(CoordStruct const* const, pSource, ECX);
	GET(CoordStruct const* const, pTarget, EDX);
	GET_STACK(WeaponTypeClass*, pWeapon, 0x4);
	GET_STACK(HouseClass*, pOwner, 0x8);

	auto const ret = AresBulletObstacleHelper::FindFirstImpenetrableObstacle(
		*pSource, *pTarget, nullptr, nullptr, pWeapon, pOwner);

	R->EAX(ret);
	return 0x4CC357;
}
