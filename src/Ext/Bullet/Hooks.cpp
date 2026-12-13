#include "Body.h"

#include <Ext/Anim/Body.h>
#include <Ext/WeaponType/Body.h>
#include <Ext/WarheadType/Body.h>
#include <Ext/BulletType/Body.h>
#include <Ext/CaptureManager/Body.h>
#include <Ext/VoxelAnim/Body.h>
#include <Ext/Techno/Body.h>
#include <Ext/TechnoType/Body.h>
#include <Ext/House/Body.h>

#include <Utilities/Macro.h>
#include <Utilities/Patch.h>

#include <TechnoClass.h>
#include <TacticalClass.h>
#include <AircraftClass.h>

#include <Ext/Bullet/Trajectories/StraightTrajectory.h>


ASMJIT_PATCH(0x469276, BulletClass_Logics_ApplyMindControl , 0xA)
{
	GET(ObjectClass* const, pVictimObject, EDI);
	GET(FakeBulletClass*, pThis, ESI);
	const auto payback = pThis->Owner;

	if(pVictimObject) {
		if(pVictimObject->IsAlive) {
			if(pVictimObject->AttachedTag) {
			  pVictimObject->AttachedTag->SpringEvent(TriggerEvent::AttackedByAnybody,				pVictimObject,
				CellStruct::Empty,
				false,
				payback);
			}

			// #1708: this mofo was raising an event without checking whether
			// there is a valid tag. this is the only faulty call of this kind.
			if(pVictimObject->AttachedTag) {
				pVictimObject->AttachedTag->SpringEvent(TriggerEvent::AttackedByHouse,
				pVictimObject,
				CellStruct::Empty,
				false,
				payback);
			}
		}
	}

	const auto pControlledAnimType = pThis->_GetWarheadTypeExtData()->MindControl_Anim.Get(RulesClass::Instance->ControlledAnimationType);
	const auto pTechno = flag_cast_to<TechnoClass*>(pThis->Target);
	auto const threatDelay = pThis->_GetWarheadTypeExtData()->MindControl_ThreatDelay.Get(FakeRulesClass::Instance()->AttackMindControlledDelay);

	R->AL(((FakeCaptureManagerClass*)payback->CaptureManager)->__CaptureUnit(
		pTechno,
		GET_TECHNOTYPEEXT(payback)->MultiMindControl_ReleaseVictim.Get(FakeRulesClass::Instance->MultiMindControl_ReleaseVictim),
		false,
		pControlledAnimType,
		threatDelay));

	return 0x4692D5;
}

// we handle ScreenShake thru warhead
//DEFINE_JUMP(LJMP, 0x4690D4, 0x469130)

#include <Misc/PhobosGlobal.h>
#include <InfantryClass.h>

static FORCEDINLINE void TryDetonateFull(BulletClass* pThis, TechnoClass* pTechno, WarheadTypeExtData* pWHExt, HouseClass* pOwner)
{
	if (pWHExt->EligibleForFullMapDetonation(pTechno, pOwner) == FullMapDetonateResult::TargetValid)
	{
		pThis->Target = pTechno;
		pThis->Location = pTechno->GetCoords();
		pThis->Detonate(pTechno->GetCoords());
	}
}

static FORCEDINLINE void TryDetonateDamageArea(BulletClass* pThis, TechnoClass* pTechno, WarheadTypeExtData* pWHExt, HouseClass* pOwner)
{
	if (pWHExt->EligibleForFullMapDetonation(pTechno, pOwner) == FullMapDetonateResult::TargetValid)
	{
		int damage = (pThis->Health * pThis->DamageMultiplier) >> 8;
		pWHExt->DamageAreaWithTarget(pTechno->GetCoords(), damage, pThis->Owner, pThis->WH, true, pOwner, pTechno);
	}
}

ASMJIT_PATCH(0x4690D4, BulletClass_Logics_ApplyAdditionals, 0x6)
{
	enum { SkipShaking = 0x469130, GoToExtras = 0x469AA4  , ReturnFromFunction = 0x46A2FB };

	GET(FakeBulletClass*, pBullet, ESI);
	GET(FakeWarheadTypeClass*, pWarhead, EAX);
	//GET_BASE(CoordStruct*, pCoords, 0x8);

	if (pBullet->WH)
	{
		const auto pWHExt = pBullet->_GetWarheadTypeExtData();

		if (pWHExt->DetonateOnAllMapObjects &&
			!pWHExt->WasDetonatedOnAllMapObjects &&
			pWHExt->DetonateOnAllMapObjects_AffectTargets != AffectedTarget::None &&
			pWHExt->DetonateOnAllMapObjects_AffectHouses != AffectedHouse::None)
		{
			pWHExt->WasDetonatedOnAllMapObjects = true;
			auto const originalLocation = pBullet->Location;
			const auto pHouse = BulletExtData::GetHouse(pBullet);
			BulletExtContainer::Instance.Find(pBullet)->OriginalTarget = pBullet->Target;

			COMPILETIMEEVAL auto copy_dvc = []<typename T>(std::vector<T>&dest, const DynamicVectorClass<T>&dvc)
			{
				dest.resize(dvc.Count);
				std::ranges::copy(dvc, dest.begin());
				return &dest;
			};

			void (*tryDetonate)(BulletClass*, TechnoClass*, WarheadTypeExtData*, HouseClass*)
				= pWHExt->DetonateOnAllMapObjects_Full ? TryDetonateFull : TryDetonateDamageArea;

			auto& CurCopyArray = PhobosGlobal::Instance()->CurCopyArray[pBullet->WH];

			if ((pWHExt->DetonateOnAllMapObjects_AffectTargets & AffectedTarget::Aircraft) != AffectedTarget::None)
			{
				auto const aircraft = copy_dvc(CurCopyArray.Aircraft, *AircraftClass::Array);

				for (auto pAircraft : *aircraft)
					tryDetonate(pBullet, pAircraft, pWHExt, pHouse);
			}

			if ((pWHExt->DetonateOnAllMapObjects_AffectTargets & AffectedTarget::Building) != AffectedTarget::None)
			{
				auto const buildings = copy_dvc(CurCopyArray.Building, *BuildingClass::Array);

				for (auto pBuilding : *buildings)
					tryDetonate(pBullet, pBuilding, pWHExt, pHouse);
			}

			if ((pWHExt->DetonateOnAllMapObjects_AffectTargets & AffectedTarget::Infantry) != AffectedTarget::None)
			{
				auto const infantry = copy_dvc(CurCopyArray.Infantry, *InfantryClass::Array);

				for (auto pInf : *infantry)
					tryDetonate(pBullet, pInf, pWHExt, pHouse);
			}

			if ((pWHExt->DetonateOnAllMapObjects_AffectTargets & AffectedTarget::Unit) != AffectedTarget::None)
			{
				auto const units = copy_dvc(CurCopyArray.Unit, *UnitClass::Array);

				for (auto const pUnit : *units)
					tryDetonate(pBullet, pUnit, pWHExt, pHouse);
			}

			pBullet->Target = pBullet->_GetExtData()->OriginalTarget;
			pBullet->Location = originalLocation;
			pWHExt->WasDetonatedOnAllMapObjects = false;
			return ReturnFromFunction;
		}
	}


	if (auto pTarget = flag_cast_to<ObjectClass*>(pBullet->Target)) {
		// Check if the WH should affect the techno target or skip it
		if (!pWarhead->_GetExtData()->IsHealthInThreshold(pTarget))
			return GoToExtras;

		auto const pTargetTech = flag_cast_to<TechnoClass*>(pBullet->Target);

		if (pTargetTech && !pWarhead->_GetExtData()->IsVeterancyInThreshold(pTargetTech))
			return GoToExtras;

		const auto pBulletExt = pBullet->_GetExtData();
		TechnoClass* pBulletOwner = pBullet->Owner ? pBullet->Owner : nullptr;
		HouseClass* pBulletHouseOwner = pBulletOwner ? pBulletOwner->GetOwningHouse() : (pBulletExt ? pBulletExt->Owner : HouseExtData::FindNeutral());

		if(!pWarhead->_GetExtData()->CanAffectHouse(pBulletHouseOwner, pTarget->GetOwningHouse())){
			return GoToExtras;
		}

		if(pTargetTech && !pWarhead->_GetExtData()->IsInvokerAllowed(pTargetTech, pBulletOwner))
			return GoToExtras;
	}

	return SkipShaking;
}


ASMJIT_PATCH(0x469B44, BulletClass_Logics_LandTypeCheck, 0x6)
{
	enum { SkipChecks = 0x469BA2 };

	GET(FakeBulletClass*, pThis, ESI);

	return pThis->_GetWarheadTypeExtData()->Conventional_IgnoreUnits ? SkipChecks : 0;
}

#include <Misc/AresTrajectoryHelper.h>

ASMJIT_PATCH(0x468B72, BulletClass_MoveTo_End, 0x5)
{
	GET(FakeBulletClass*, pThis, EBX);
	GET_STACK(CoordStruct*, pCoord, STACK_OFFS(0x54, -0x4));
	GET_STACK(VelocityClass*, pOriginalVelocity, STACK_OFFS(0x54, -0x8));
	
	auto pType = pThis->Type;
	auto pTypeExt = pThis->_GetTypeExtData();

	PhobosTrajectory::CreateInstance(pThis, pCoord, pOriginalVelocity);

	// Parasite=yes will make the bullet MoveTo twice, and may cause some issue.
	// Before we know how to deal with it, just exclude it.
	if ((!pThis->WeaponType || !pThis->WeaponType->Warhead->Parasite)
		&& !pThis->WH->Parasite
		&& pTypeExt->UpdateImmediately.Get(pType->Inviso && FakeRulesClass::Instance()->UpdateInvisoImmediately))
	{
		pThis->Update();
	}

	return 0;
}

bool FakeBulletClass::_Is_Forced_To_Explode(CoordStruct& coord)
{
	coord = this->Location;
	auto pType = this->Type;
	auto pExt = this->_GetExtData();

#pragma region Trajectory

	if (AresBulletObstacleHelper::SubjectToAnything(pType))
	{
		auto const Map = MapClass::Instance();
		auto const pCellSource = Map->GetCellAt(this->SourceCoords);
		auto const pCellTarget = Map->GetCellAt(this->TargetCoords);
		auto const pCellLast = Map->GetCellAt(this->LastMapCoords);

		auto const pOwner = this->Owner ? this->Owner->Owner : pExt->Owner;

		if (AresBulletObstacleHelper::GetObstacle(
			pCellSource,
			pCellTarget,
			this->Owner,
			this->Target,
			pCellLast,
			coord,
			pType, pOwner))
		{
			return true;
		}
	}

	if (PhobosBulletObstacleHelper::SubjectToObstacles(pType))
	{
		auto const pCellSource = MapClass::Instance->GetCellAt(this->SourceCoords);
		auto const pCellTarget = MapClass::Instance->GetCellAt(this->TargetCoords);
		auto const pCellCurrent = MapClass::Instance->GetCellAt(this->LastMapCoords);
		auto const pOwner = this->Owner ? this->Owner->Owner : pExt->Owner;
		if (PhobosBulletObstacleHelper::GetObstacle(
			pCellSource,
			pCellTarget,
			pCellCurrent, 
			this->Location, 
			this->Owner,
			this->Target,
			pOwner,
			pType,
			false))
			return true;
	}

#pragma endregion

	if (this->GetHeight() <= -CellClass::BridgeHeight) {
		return true;
	}

	if (this->Target != NULL && pType->FlakScatter) {
		CoordStruct pos = this->Location;
		if (pos.Z < this->Target->GetCoords().Z && this->GetHeight() < 0) {
			return true;
		}
	}

	//BulletClass_Is_Forced_To_Explode
	// Skip a forced detonation check for Level=true projectiles that is now handled in Hooks.Obstacles.cpp.
	//if (Class->Level && cell->On_Ground())
	//{
	//	return(true);
	//}

	if (pType->AA && this->Target != NULL) {
		if (pExt->Trajectory && PhobosTrajectory::CanSnap(pExt->Trajectory)) {
			return false;
		}

		if (this->Target->IsInAir() && this->DistanceFromSquared(this->Target) < 128) {
			return true;
		}
	}
		
	return false;
}

#pragma optimize("", off )
//optimizing this will cause game to crash
void DetonateTheBullet(BulletClass* pThis, CoordStruct coords, CoordStruct original)
{
	pThis->Location = coords;
	pThis->Detonate(coords);
	pThis->Location = original;
}
#pragma optimize("", on )

ASMJIT_PATCH(0x469008, BulletClass_Explode_Cluster, 0x8)
{
	GET(FakeBulletClass*, pThis, ESI);
	LEA_STACK(CoordStruct*, origCoords, (0x3C - 0x30));

	if (pThis->Type->Cluster > 0)
	{
		const auto pTypeExt = pThis->_GetTypeExtData();
		const int min = pTypeExt->Cluster_Scatter_Min.Get();
		const int max = pTypeExt->Cluster_Scatter_Max.Get();
		CoordStruct coord = *origCoords;

		for (int i = 0; i < pThis->Type->Cluster; i++)
		{

			DetonateTheBullet(pThis, coord, *origCoords);

			if (!BulletExtData::IsReallyAlive(pThis))
				break;

			const int distance = ScenarioClass::Instance->Random.RandomRanged(min, max);
			const bool center = ScenarioClass::Instance->Random.RandomBool();
			coord = MapClass::GetRandomCoordsNear(coord, distance, center);
		}
	}

	return 0x469091;
}

void FakeBulletClass::_Explodes(bool forced)
{
	CoordStruct coord = PositionCoord;
	auto pExt = this->_GetExtData();
	auto pType = this->Type;
	auto pTypeExt = this->_GetTypeExtData();

	FootClass* target = NULL;
	if (flag_cast_to<FootClass*>(this->Target) && this->Target->IsInAir()) {
		target = (FootClass*)this->Target;
	}

	const bool HasSplit = pTypeExt->HasSplitBehavior();

	if (!pType->Inaccurate && !pExt->IsInstantDetonation) {
		if (this->Target != NULL) {
			auto targetCoords = this->Target->GetCoords();

			if (coord.DistanceFrom(targetCoords) < 32) {
				auto check_TrajectorySnap = [this, pType, pTypeExt , pExt]() {
					if (pExt->Trajectory
						&& PhobosTrajectory::CanSnap(pExt->Trajectory)
						&& !pExt->SnappedToTarget ){
						return true;
					}

					return false;
				};

				//0x468E61, BulletClass_Explode_TargetSnapChecks1, 0x6
				if (pType->Inviso || 
					check_TrajectorySnap() || 
					(!pType->Arcing && pType->ROT <= 0 && !HasSplit) && !pType->Inaccurate
					) {
					coord = targetCoords;
				}
			}
		}

		if (!this->WH && !this->WH->EMEffect && !HasSplit) {
			if (!forced && !pType->Arcing && pType->ROT <= 0 && this->Data.Location.IsValid()) {
				coord = this->Data.Location;
			}

			if (target != NULL && target->InWhichLayer() != Layer::Ground) {
				if (this->DistanceFromSquared(target) < 128) {
					coord = target->GetTargetCoords();
				}
			}
			else if (this->Target != NULL && this->DistanceFromSquared(this->Target) < 42) {
				coord = this->Target->GetCoords();
				if (auto pBld = cast_to<BuildingClass*, false>(this->Target)) {
					auto const& offset = pBld->Type->TargetCoordOffset;
					if (offset.IsValid()) {
						coord = pBld->GetTargetCoords();
					}
				}
			}
		}
	}

	if (!HasSplit) {
		if (pType->Cluster > 0) {
			const int min = pTypeExt->Cluster_Scatter_Min.Get();
			const int max = pTypeExt->Cluster_Scatter_Max.Get();
			CoordStruct _coord = coord;

			for (int i = 0; i < pType->Cluster; i++) {
				DetonateTheBullet(this, coord, coord);

				if (!BulletExtData::IsReallyAlive(this))
					break;

				const int distance = ScenarioClass::Instance->Random.RandomRanged(min, max);
				const bool center = ScenarioClass::Instance->Random.RandomBool();
				_coord = MapClass::GetRandomCoordsNear(coord, distance, center);
			}
		}
	} else {
		this->Detonate(coord);
	}
}