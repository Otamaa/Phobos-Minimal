#include "Body.h"

#include <Ext/Anim/Body.h>
#include <Ext/RadSite/Body.h>
#include <Ext/WeaponType/Body.h>
#include <Ext/BulletType/Body.h>
#include <Ext/Techno/Body.h>
#include <Ext/TechnoType/Body.h>
#include <Ext/House/Body.h>
#include <Ext/WarheadType/Body.h>
#include <Ext/Cell/Body.h>
#include <Ext/LaserDraw/Body.h>

#include "Trajectories/PhobosTrajectory.h"

#include <Utilities/Macro.h>
#include <Utilities/Helpers.h>

#include <New/Entity/FlyingStrings.h>
#include <New/Entity/PrismRelay.h>

#include <InfantryClass.h>
#include <AircraftClass.h>
#include <RadBeam.h>
#include <VocClass.h>

static bool IsAllowedSplitsTarget(TechnoClass* pSource, HouseClass* pOwner, WeaponTypeClass* pWeapon, TechnoClass* pTarget, bool useverses)
{
	auto const pWH = pWeapon->Warhead;
	auto const pType = GET_TECHNOTYPE(pTarget);
	const auto pWHExt = WarheadTypeExtContainer::Instance.Find(pWH);

	if (!pType->LegalTarget || !pWHExt->CanDealDamage(pTarget, false, !useverses))
		return false;

	auto const pWeaponExt = WeaponTypeExtContainer::Instance.Find(pWeapon);

	if (pWeaponExt->SkipAdditionalWeaponChecks)
		return true;

	if (!EnumFunctions::CanTargetHouse(pWeaponExt->CanTargetHouses, pOwner, pTarget->Owner)
		|| !EnumFunctions::IsCellEligible(pTarget->GetCell(), pWeaponExt->CanTarget, true, true)
		|| !EnumFunctions::IsTechnoEligible(pTarget, pWeaponExt->CanTarget, false)
		|| !pWeaponExt->IsVeterancyInThreshold(pTarget))
	{
		return false;
	}

	if (!TechnoExtData::ObjectHealthAllowFiring(pTarget, pWeapon))
		return false;

	if (!pWeaponExt->HasRequiredAttachedEffects(pTarget, pSource))
		return false;

	return true;
}

CoordStruct BulletExtData::GetTargetCoords(BulletClass* pBullet)
{
	//wtf is this , idk
	if (pBullet->WeaponType) {
		auto pData = WeaponTypeExtContainer::Instance.Find(pBullet->WeaponType);

		if (pData->VisualScatter) {
			const auto pRulesExt = FakeRulesClass::Instance();
			auto min = pData->VisualScatter_Min.Get(pRulesExt->VisualScatter_Min);
			auto max = pData->VisualScatter_Max.Get(pRulesExt->VisualScatter_Max);
			const auto radius = ScenarioClass::Instance->Random.RandomRanged(min, max);
			return MapClass::GetRandomCoordsNear(pBullet->GetDestinationCoords(), radius, false);

		}
	}

	//brrr
	if (pBullet->Type->Inviso && pBullet->Type->FlakScatter)
		return pBullet->Location;

	//yeah sure
	if (auto pTargetObj = flag_cast_to<ObjectClass*>(pBullet->Target))
		return pTargetObj->GetTargetCoords();

	//dont blame me
	return pBullet->TargetCoords;
}

void BulletExtData::ApplyArcingFix(const CoordStruct& sourceCoords, const CoordStruct& targetCoords, VelocityClass& velocity)
{
	const auto distanceCoords = targetCoords - sourceCoords;
	const auto horizontalDistance = Point2D { distanceCoords.X, distanceCoords.Y }.Length();
	const bool lobber = (This()->WeaponType && This()->WeaponType->Lobber) || static_cast<int>(horizontalDistance) < distanceCoords.Z; // 0x70D590
	// The lower the horizontal velocity, the higher the trajectory
	// WW calculates the launch angle (and limits it) before calculating the velocity
	// Here, some magic numbers are used to directly simulate its calculation
	const auto speedMult = (lobber ? 0.45 : (distanceCoords.Z > 0 ? 0.68 : 1.0)); // Simulated 0x48A9D0
	const double gravity = BulletTypeExtData::GetAdjustedGravity(This()->Type);
	const double speed = speedMult * Math::sqrt(horizontalDistance * gravity * 1.2); // 0x48AB90

	if (horizontalDistance < 1e-10 || speed < 1e-10)
	{
		// No solution
		velocity.Z = speed;
	}
	else
	{
		const auto mult = speed / horizontalDistance;
		velocity.X = static_cast<double>(distanceCoords.X) * mult;
		velocity.Y = static_cast<double>(distanceCoords.Y) * mult;
		velocity.Z = static_cast<double>(distanceCoords.Z) * mult + (gravity * horizontalDistance) / (2 * speed);
	}
}

static bool SplitsCanTarget(BulletTypeClass* pProjectile, TechnoClass* pBulletOwner, HouseClass* pBulletHouseOwner, WeaponTypeClass* pWeapon, TechnoClass* pTarget, bool useWeaponTargeting)
{
	auto const pTypeExt = BulletTypeExtContainer::Instance.Find(pProjectile);
	bool inAir = pTarget->IsInAir();

	if (!useWeaponTargeting)
	{

		const auto pWHExt = WarheadTypeExtContainer::Instance.Find(pWeapon->Warhead);

		if (!pWHExt->CanDealDamage(pTarget, false, !pTypeExt->Splits_TargetingUseVerses.Get()))
			return false;

		if (!pTarget->IsInPlayfield || !pTarget->IsOnMap || (!pTypeExt->RetargetOwner.Get() && pTarget == pBulletOwner))
			return false;

		if (pWHExt->CanTargetHouse(pBulletHouseOwner, pTarget))
		{
			const auto nLayer = pTarget->InWhichLayer();

			if (nLayer == Layer::Underground || nLayer == Layer::None)
				return false;

			if (((!inAir && pWeapon->Projectile->AG)
				|| (inAir && pWeapon->Projectile->AA)))
			{
				return true;
			}
		}

		return false;
	}

	auto const pType = pWeapon->Projectile;

	if (!pType->AA && inAir)
		return false;

	if (pType->AA && !inAir)
	{

		if (pTypeExt->AAOnly)
			return false;
	}

	if (pTarget->IsInPlayfield && pTarget->IsOnMap && pTarget->Health > 0 && (pTypeExt->RetargetOwner || pTarget != pBulletOwner))
	{
		auto const coords = pTarget->GetCoords();

		if (IsAllowedSplitsTarget(pBulletOwner, pBulletHouseOwner, pWeapon, pTarget, pTypeExt->Splits_TargetingUseVerses))
		{
			return true;
		}
	}

	return false;
}

// ─── helpers ────────────────────────────────────────────────────────────────

static WeaponTypeClass* PickAirburstWeapon(BulletTypeClass* pType, BulletTypeExtData* pExt)
{
	if (pExt->AirburstWeapons.empty())
		return pType->AirburstWeapon;

	auto& rng = ScenarioClass::Instance->Random;
	return pExt->AirburstWeapons[rng.RandomFromMax(pExt->AirburstWeapons.size() - 1)];
}

// ─── target-list builders ────────────────────────────────────────────────────

static std::vector<AbstractClass*> BuildCellTargetList(
	const CoordStruct& crdDest,
	BulletTypeExtData* pExt,
	int& cluster /*in-out*/)
{
	const CellStruct cellDest = CellClass::Coord2Cell(crdDest);
	std::vector<AbstractClass*> targets;
	targets.reserve(cluster + 1);

	CellRangeIterator<CellClass>{}(cellDest, pExt->AirburstSpread.Get(),
		[&targets](CellClass* pCell) { targets.push_back(pCell); return true; });

	if (!pExt->Airburst_UseCluster.Get(FakeRulesClass::Instance->Airburst_UseCluster))
	{
		cluster = static_cast<int>(targets.size());
		return targets;
	}

	auto& rng = ScenarioClass::Instance->Random;
	int targetCount = static_cast<int>(targets.size());
	HelperedVector<AbstractClass*> picked;
	picked.reserve(cluster + 1);

	if (pExt->Airburst_RandomClusters)
	{
		for (int count = 0; count < cluster; )
		{
			auto* pCandidate = targets[rng.RandomFromMax(targetCount - 1)];
			if (count >= targetCount || picked.find(pCandidate) == picked.end())
			{
				picked.push_back(pCandidate);
				++count;
			}
		}
	}
	else
	{
		double step = (targets.size() - 1.0) / (cluster - 1.0);
		for (int i = 0; i < cluster; ++i)
			picked.push_back(targets[static_cast<int>(std::round(step * i))]);
	}

	return picked;
}

static std::vector<AbstractClass*> BuildSplitsTargetList(
	BulletClass* pThis,
	BulletTypeExtData* pExt,
	WeaponTypeClass* pWeapon,
	TechnoClass* pBulletOwner,
	HouseClass* pBulletHouseOwner,
	const CoordStruct& crdDest,
	int& cluster /*in-out*/)
{
	auto targets = Helpers::Alex::getCellTechnoRangeItems(
		crdDest,
		pExt->Splits_Range,
		pExt->Splits_TargetingDistance_Cylindrical.Get(FakeRulesClass::Instance->Splits_TargetingDistance_Cylindrical),
		true,
		[pThis, pWeapon, pExt, pBulletOwner, pBulletHouseOwner](AbstractClass* pAbs)
		{
			auto* pTechno = static_cast<TechnoClass*>(pAbs);
			return pTechno && SplitsCanTarget(
				pThis->Type, pBulletOwner, pBulletHouseOwner,
				pWeapon, pTechno, pExt->Splits_UseWeaponTargeting.Get(FakeRulesClass::Instance->Splits_UseWeaponTargeting));
		});

	if (!pExt->Splits_FillRemainingClusterWithRandomcells)
	{
		cluster = static_cast<int>(targets.size());
		return targets;
	}

	auto& rng = ScenarioClass::Instance->Random;
	const CellStruct cellDest = CellClass::Coord2Cell(crdDest);
	const bool useHardcoded = pExt->Splits_RandomCellUseHarcodedRange.Get();
	const int nMin = useHardcoded ? pExt->Splits_TargetCellRange : pWeapon->MinimumRange / Unsorted::LeptonsPerCell;
	const int nMax = useHardcoded ? pExt->Splits_TargetCellRange : pWeapon->Range / Unsorted::LeptonsPerCell;

	while (static_cast<int>(targets.size()) < cluster)
	{
		CellStruct cell {
			static_cast<short>(cellDest.X + rng.RandomRanged(-nMin, nMax)),
			static_cast<short>(cellDest.Y + rng.RandomRanged(-nMin, nMax))
		};
		targets.push_back(MapClass::Instance->GetCellAt(cell));
	}

	return targets;
}

// ─── per-bullet helpers ──────────────────────────────────────────────────────

static AbstractClass* PickNextTarget(
	std::vector<AbstractClass*>& targets,
	TechnoClass* pOwner,
	double retargetSelfProb,
	double retargetAccuracy,
	bool allowRepeat,
	int& cycledIdx /*in-out*/)
{
	if (targets.empty())
		return nullptr;

	auto& rng = ScenarioClass::Instance->Random;

	auto pickIndex = [&]() -> int
		{
			return allowRepeat
				? cycledIdx
				: rng.RandomRanged(0, static_cast<int>(targets.size()) - 1);
		};

	int idx = pickIndex();
	auto* pTarget = targets[idx];

	// avoid hitting self unless RNG allows it
	if (pTarget == pOwner && rng.RandomDouble() > retargetSelfProb)
	{
		if (allowRepeat) ++cycledIdx %= targets.size();
		idx = pickIndex();
		pTarget = targets[idx];
	}

	if (allowRepeat)
		++cycledIdx %= targets.size();
	else
		targets.erase(targets.begin() + idx);

	return pTarget;
}

static CoordStruct CalcSourceCoords(
	BulletClass* pThis,
	BulletTypeExtData* pExt,
	AbstractClass* pTarget)
{
	CoordStruct coords = pThis->Location;

	if (pThis->Type->Airburst && pExt->Airburst_TargetAsSource)
	{
		coords = pTarget->GetCoords();
		if (pExt->Airburst_TargetAsSource_SkipHeight.Get(FakeRulesClass::Instance->Airburst_TargetAsSource_SkipHeight))
			coords.Z = pThis->Location.Z;
	}

	const int scatterMin = pExt->AirburstWeapon_SourceScatterMin.Get();
	const int scatterMax = pExt->AirburstWeapon_SourceScatterMax.Get();

	if (scatterMin > 0 || scatterMax > 0)
	{
		int distance = ScenarioClass::Instance->Random.RandomRanged(scatterMin, scatterMax);
		coords = MapClass::GetRandomCoordsNear(coords, distance, false);
	}

	return coords;
}

static void FireSingleBullet(
	BulletClass* pThis,
	BulletTypeExtData* pExt,
	WeaponTypeClass* pWeapon,
	HouseClass* pBulletHouseOwner,
	AbstractClass* pTarget,
	RadialFireStruct& radial,
	DirStruct& targetDir,
	int& radialFireCounter,
	int radialFireSegments,
	bool headToTarget,
	bool useFiringEffects)
{
	auto* pBullet = BulletTypeExtContainer::Instance
		.Find(pWeapon->Projectile)
		->CreateBullet(pTarget, pThis->Owner, pBulletHouseOwner,
					   pWeapon, pExt->AirburstWeapon_ApplyFirepowerMult.Get(FakeRulesClass::Instance->AirburstWeapon_ApplyFirepowerMult), true);

	if (!pBullet)
		return;

#ifdef DEBUG_AIRBURSTSPLITS_TARGETING
	if (auto* pTechno = generic_cast<TechnoClass*>(pTarget))
		Debug::LogInfo("Airburst [{}] targeting Target [{}]", pWeapon->get_ID(), pTechno->get_ID());
#endif

	if (radialFireSegments > 0) {
		radial.Segments = radialFireSegments;
		radial.Index = radialFireCounter;
		radial.Direction = targetDir;
		radialFireCounter = (radialFireCounter + 1) % radialFireSegments;
	}

	const CoordStruct sourceCoords = CalcSourceCoords(pThis, pExt, pTarget);
	BulletExtContainer::Instance.Find(pBullet)->IgnoreShooter = true;
	BulletExtData::SimulatedFiringUnlimbo(pBullet, pBulletHouseOwner, pWeapon, sourceCoords, true, radial);
	BulletExtData::SimulatedFiringEffects(pBullet, pBulletHouseOwner, nullptr, useFiringEffects, true);
}

// ─── main entry point ────────────────────────────────────────────────────────

void BulletExtData::ApplyAirburst(BulletClass* pThis)
{
	auto* pType = pThis->Type;
	auto* pExt = BulletTypeExtContainer::Instance.Find(pType);

	WeaponTypeClass* pWeapon = PickAirburstWeapon(pType, pExt);
	if (!pWeapon)
		return;

	// ownership
	const auto* pBulletExt = BulletExtContainer::Instance.Find(pThis);
	TechnoClass* pBulletOwner = pThis->Owner ? pThis->Owner : nullptr;
	HouseClass* pHouseOwner = pBulletOwner
		? pBulletOwner->GetOwningHouse()
		: (pBulletExt ? pBulletExt->Owner : HouseExtData::FindNeutral());

	// destination
	const CoordStruct crdDest = pExt->AroundTarget.Get(pExt->Splits.Get())
		? pThis->GetBulletTargetCoords()
		: pThis->GetCoords();

	// build target list
	int cluster = pType->Cluster;
	auto targets = pExt->Splits.Get()
		? BuildSplitsTargetList(pThis, pExt, pWeapon, pBulletOwner, pHouseOwner, crdDest, cluster)
		: BuildCellTargetList(crdDest, pExt, cluster);

	// shared loop state
	AbstractClass* const targetForDir = MapClass::Instance->TryGetCellAt(crdDest);
	auto targetDir = pThis->GetDirectionOverObject(targetForDir ? targetForDir: pThis);
	const bool   allowRepeat = pExt->Splits_AllowRepeatTargets.Get(FakeRulesClass::Instance->Splits_AllowRepeatTargets);
	const double retargetSelfProb = pExt->RetargetSelf_Probability;
	const bool   useFiringEffects = pExt->AirburstWeapon_UseFiringEffects.Get(FakeRulesClass::Instance->AirburstWeapon_UseFiringEffects);
	auto& rng = ScenarioClass::Instance->Random;
	int cycledIdx = allowRepeat ? rng.RandomRanged(0, static_cast<int>(targets.size()) - 1) : 0;
	bool const headToTarget = pExt->AirburstWeapon_HeadToTarget.Get(FakeRulesClass::Instance->AirburstWeapon_HeadToTarget);
	int const radialFireSegments = pExt->AirburstWeapon_RadialFireSegments;
	int radialFireCounter = 0;

	RadialFireStruct radialFire  {};

	// fire one bullet per cluster slot
	for (int i = 0; i < cluster; ++i)
	{
		AbstractClass* pTarget = pThis->Target;

		if (!pExt->Splits)
		{
			pTarget = targets[i];
		}
		else if (!pTarget || pExt->RetargetAccuracy < rng.RandomDouble())
		{
			pTarget = PickNextTarget(
				targets, pThis->Owner,
				retargetSelfProb, pExt->RetargetAccuracy,
				allowRepeat, cycledIdx);
		}

		if (pTarget)
			FireSingleBullet(pThis, pExt, pWeapon, pHouseOwner, pTarget, radialFire,targetDir, radialFireCounter, radialFireSegments, headToTarget , useFiringEffects);
	}
}

void BulletExtData::CreateAttachedSystem()
{
	auto pThis = This();

	if (!this->AttachedSystem)
	{
		if (auto pAttach = BulletTypeExtContainer::Instance.Find(pThis->Type)->AttachedSystem)
		{
			const auto pOwner = pThis->Owner ? pThis->Owner->GetOwningHouse() : this->Owner;

			this->AttachedSystem.reset(GameCreate<ParticleSystemClass>(
				pAttach,
				pThis->Location,
				pThis->Owner,
				pThis,
				CoordStruct::Empty,
				pOwner
			));
		}
	}
}

VelocityClass BulletExtData::GenerateVelocity(BulletClass* pThis, AbstractClass* pTarget, const int nSpeed, bool bCalculateSpeedFirst)
{
	VelocityClass velocity { 100.0 ,0.0,0.0 };
	//OPTIONALINLINE get Direction from 2 coords
	CoordStruct const nCenter = pTarget->GetCoords();
	DirStruct const dir_fromXY((double)(pThis->Location.Y - nCenter.Y), (double)(pThis->Location.X - nCenter.X));
	double const nFirstMag = velocity.LengthXY();
	double const radians_fromXY = dir_fromXY.GetRadian();
	double const sin_rad = Math::sin(radians_fromXY);
	double const cos_rad = Math::cos(radians_fromXY);

	double nMult_Cos = Math::COS_PI_BY_FOUR_ACCURATE;
	double nMult_Sin = Math::SIN_PI_BY_FOUR_ACCURATE;
	velocity.X = cos_rad * nFirstMag;
	velocity.Y -= sin_rad * nFirstMag;

	if (!bCalculateSpeedFirst)
	{
		double const nSecMag = velocity.LengthXY();
		DirStruct const dir_forZ(velocity.Z, nSecMag);
		double const radians_foZ = dir_forZ.GetRadian();
		double const nThirdMag = velocity.LengthXY();

		if (radians_foZ != 0.0)
		{
			velocity.X /= Math::cos(radians_foZ);
			velocity.Y /= Math::cos(radians_foZ);
		}

		velocity.X *= (double)nMult_Cos;
		velocity.Y *= (double)nMult_Cos;
		velocity.Z *= nMult_Sin * nThirdMag;
		velocity.SetXIfZeroXYZ();

		const double nFullMag = velocity.Length();
		const double nDevidedBySpeed = nSpeed / nFullMag;
		velocity *= nDevidedBySpeed;
	}
	else
	{
		const double nFullMag = velocity.Length();
		const double nDevidedBySpeed = nSpeed / nFullMag;
		velocity *= nDevidedBySpeed;
		double const nSecMag = velocity.LengthXY();
		DirStruct const dir_forZ(velocity.Z, nSecMag);
		double const radians_foZ = dir_forZ.GetRadian();
		double const nThirdMag = velocity.LengthXY();

		if (radians_foZ != 0.0)
		{
			velocity.X /= Math::cos(radians_foZ);
			velocity.Y /= Math::cos(radians_foZ);
		}

		velocity.X *= nMult_Cos;
		velocity.Y *= nMult_Cos;
		velocity.Z *= nMult_Sin * nThirdMag;

		velocity.SetXIfZeroXYZ();
	}

	return velocity;
}

int BulletExtData::GetShrapAmount(BulletClass* pThis)
{
	if (pThis->Type->ShrapnelCount < 0)
	{
		if (const auto pOwner = pThis->Owner)
		{
			return (-pThis->Type->ShrapnelCount) -
				static_cast<int>(pOwner->GetCoords().
				DistanceFrom(pThis->Location) / Unsorted::d_LeptonsPerCell);
		}
		else
		{
			return 3;
		}
	}

	return pThis->Type->ShrapnelCount;
};

bool BulletExtData::AllowShrapnel(BulletClass* pThis, CellClass* pCell)
{
	auto const pData = BulletTypeExtContainer::Instance.Find(pThis->Type);

	// Shrapnel_Chance is the probability of shrapnel being allowed (0.0 = never, 1.0 = always)
	// If chance is set and random roll fails (random > chance), deny shrapnel
	if (pData->Shrapnel_Chance.isset()
		&& ScenarioClass::Instance->Random.RandomDouble() >= Math::abs(pData->Shrapnel_Chance.Fetch()))
	{
		return false;
	}

	if (const auto pObject = pCell->FirstObject)
	{
		if ((((DWORD*)pObject)[0]) == BuildingClass::vtable) {
			return pData->Shrapnel_AffectsBuildings.Get(FakeRulesClass::Instance->Shrapnel_AffectsBuildings);
		}

		return true;
	}
	else if (pData->Shrapnel_AffectsGround.Get(FakeRulesClass::Instance->Shrapnel_AffectsGround))
		return true;

	return false;
}

bool BulletExtData::ShrapnelTargetEligible(BulletClass* pThis,
	AbstractClass* pTarget,
	BuildingClass* pInitialTargetBuilding,  // Building at impact point
	const std::set<BuildingClass*>& hitBuildings,  // Already targeted buildings
	bool ignorePreviouslyHit,
	bool checkOwner)
{
	if (!pTarget || pThis->Target == pTarget)
		return false;

	if (auto pTargetBuilding = cast_to<BuildingClass*>(pTarget))
	{
		// Never target the building we impacted on
		if (pTargetBuilding == pInitialTargetBuilding)
			return false;

		// Skip if already hit (when feature enabled)
		if (ignorePreviouslyHit && hitBuildings.contains(pTargetBuilding))
			return false;
	}

	// === Rest of your existing eligibility checks ===
	const auto pBulletExt = BulletTypeExtContainer::Instance.Find(pThis->Type);
	const auto pWH = pThis->Type->ShrapnelWeapon->Warhead;

	if (pBulletExt->Shrapnel_UseWeaponTargeting)
	{
		const auto pWhExt = WarheadTypeExtContainer::Instance.Find(pWH);
		const auto pWeaponExt = WeaponTypeExtContainer::Instance.Find(pThis->Type->ShrapnelWeapon);

		if (const auto pTargetObj = flag_cast_to<ObjectClass*, false>(pTarget))
		{
			if (!pWeaponExt->SkipAdditionalWeaponChecks && !TechnoExtData::ObjectHealthAllowFiring(pTargetObj, pThis->Type->ShrapnelWeapon))
				return false;

			auto pTargetType = pTargetObj->GetType();

			switch ((((DWORD*)pTargetObj)[0]))
			{
			case AircraftClass::vtable:
			case InfantryClass::vtable:
			case UnitClass::vtable:
			case BuildingClass::vtable:
			{

				if (!pTargetType->LegalTarget || !pWhExt->CanDealDamage(static_cast<TechnoClass*>(pTargetObj), false, false))
					return false;

				if (pBulletExt->Shrapnel_ObeyWarheadTriggerConditions.Get(FakeRulesClass::Instance()->Shrapnel_ObeyWarheadTriggerConditions)) {
					if(!pWhExt->CanDealDamage(static_cast<TechnoClass*>(pTargetObj), false, false))
						return false;
	
					if (!pWhExt->IsHealthInThreshold(static_cast<TechnoClass*>(pTargetObj))
						|| (!pWhExt->AffectsNeutral && static_cast<TechnoClass*>(pTargetObj)->Owner->IsNeutral())
						|| !pWhExt->IsInvokerAllowed(static_cast<TechnoClass*>(pTargetObj), pThis->Owner))
						return false;
				}

				if (!pWeaponExt->SkipAdditionalWeaponChecks)
				{
					if (!EnumFunctions::IsTechnoEligible(static_cast<TechnoClass*>(pTargetObj), pWeaponExt->CanTarget, false))
						return false;

					if (!pWeaponExt->IsVeterancyInThreshold(static_cast<TechnoClass*>(pTargetObj)))
						return false;

					if (!pWeaponExt->HasRequiredAttachedEffects(static_cast<TechnoClass*>(pTargetObj), pThis->Owner))
						return false;
				}
			}
			break;
			default:
			{
				if (const auto pType = pTargetObj->GetType())
				{
					if (GeneralUtils::GetWarheadVersusArmor(pWH, TechnoExtData::GetTechnoArmor(pTargetObj, pWH)) < 0.001)
					{
						return false;
					}
				}
			}
			break;
			}

			if (!pWeaponExt->SkipAdditionalWeaponChecks)
			{
				if (!EnumFunctions::CanTargetHouse(pWeaponExt->CanTargetHouses, pThis->Owner ? pThis->Owner->Owner : BulletExtContainer::Instance.Find(pThis)->Owner, pTargetObj->GetOwningHouse()))
					return false;

				if (!EnumFunctions::IsCellEligible(pTargetObj->GetCell(), pWeaponExt->CanTarget, true, true))
					return false;
			}
		}
		else if (pTarget->WhatAmI() == CellClass::AbsID)
		{
			auto pTargetCell = (CellClass*)pTarget;

			if (!pWeaponExt->SkipAdditionalWeaponChecks && !EnumFunctions::IsCellEligible(pTargetCell, pWeaponExt->CanTarget, true, true))
			{
				return false;
			}
		}
	}
	else
	{
		if (pThis->Owner && checkOwner)
		{
			if (pThis->Owner->Owner->IsAlliedWith(pTarget))
			{
				return false;
			}
		}
	}

	return true;
}

void BulletExtData::ApplyShrapnel(BulletClass* pThis)
{
	auto const pType = pThis->Type;
	auto const pShrapWeapon = pType->ShrapnelWeapon;

	if (!pShrapWeapon)
		return;

	const int nCount = BulletExtData::GetShrapAmount(pThis);
	if (nCount <= 0)
		return;

	auto const pBulletCell = pThis->GetCell();
	auto const pBulletExt = BulletTypeExtContainer::Instance.Find(pThis->Type);

	// === Setup tracking state ===
	std::set<BuildingClass*> hitBuildings;  // Buildings already targeted
	BuildingClass* pInitialTargetBuilding = nullptr;  // Building at impact point

	// Check if we should enable "ignore previously hit buildings" feature
	bool ignorePreviouslyHit = pBulletExt->Shrapnel_IgnoreHitBuildings.Get(
		FakeRulesClass::Instance()->Shrapnel_IgnoreHitBuildings);

	// Store initial target building (if impact point has one)
	if (auto pImpactObject = pBulletCell->FirstObject)
	{
		if (auto pImpactBuilding = cast_to<BuildingClass*>(pImpactObject))
		{
			pInitialTargetBuilding = pImpactBuilding;
			hitBuildings.insert(pImpactBuilding);  // Don't re-hit impact building
		}
	}

	// === Check if shrapnel is allowed ===
	if (!BulletExtData::AllowShrapnel(pThis, pBulletCell))
		return;

	auto const nRange = pShrapWeapon->Range.ToCell();
	if (nRange < 1)
		return;

	// === Main shrapnel targeting loop ===
	int nTotal = 0;

	for (CellSpreadEnumerator it((short)nRange); it; ++it)
	{
		auto cellCoords = pBulletCell->MapCoords + *it;
		auto pCurCell = MapClass::Instance->GetCellAt(cellCoords);
		auto pTarget = pCurCell->FirstObject;

		if (!pTarget)
			continue;

		// Check eligibility with building tracking
		if (!BulletExtData::ShrapnelTargetEligible(
			pThis, pTarget, pInitialTargetBuilding, hitBuildings, ignorePreviouslyHit))
		{
			continue;
		}

		// === Create shrapnel bullet ===
		const auto pShrapExt = BulletTypeExtContainer::Instance.Find(pShrapWeapon->Projectile);
		auto pBullet = pShrapExt->CreateBullet(pTarget, pThis->Owner, pShrapWeapon);

		if (pBullet)
		{
			pBullet->MoveTo(pThis->Location,
				BulletExtData::GenerateVelocity(pThis, pTarget, pShrapWeapon->Speed));
			BulletExtData::SimulatedFiringEffects(pBullet,
				pThis->Owner ? pThis->Owner->Owner : BulletExtContainer::Instance.Find(pBullet)->Owner,
				pThis->Owner, true, true);

			// Add to hit list AFTER successful creation (original Phobos behavior)
			if (ignorePreviouslyHit)
			{
				if (auto pTargetBuilding = cast_to<BuildingClass*>(pTarget))
					hitBuildings.insert(pTargetBuilding);
			}
		}

		// Check if we've created enough shrapnel
		if (++nTotal >= nCount)
			break;
	}

	// === Random fallback shrapnel ===
	int nRemaining = nCount - nTotal;
	if (nRemaining > 0)
	{
		for (int i = 0; i < nRemaining; ++i)
		{
			short nX = ScenarioClass::Instance->Random.RandomRangedSpecific<short>(-2, 2);
			short nY = ScenarioClass::Instance->Random.RandomRangedSpecific<short>(-2, 2);
			CellStruct targetCoord = pThis->InlineMapCoords();
			targetCoord.X += nX;
			targetCoord.Y += nY;

			auto pCellTarget = MapClass::Instance->GetCellAt(targetCoord);
			if (!pCellTarget)
				continue;

			// Check if cell has a building we already hit
			if (ignorePreviouslyHit)
			{
				if (auto pCellBuilding = pCellTarget->GetBuilding())
				{
					if (hitBuildings.contains(pCellBuilding))
						continue;

					hitBuildings.insert(pCellBuilding);
				}
			}

			const auto pShrapExt = BulletTypeExtContainer::Instance.Find(pShrapWeapon->Projectile);
			auto pBullet = pShrapExt->CreateBullet(pCellTarget, pThis->Owner, pShrapWeapon);

			if (pBullet)
			{
				BulletExtContainer::Instance.Find(pBullet)->IgnoreShooter = true;
				pBullet->MoveTo(pThis->Location,
					BulletExtData::GenerateVelocity(pThis, pCellTarget, pShrapWeapon->Speed, true));
				BulletExtData::SimulatedFiringEffects(pBullet,
					pThis->Owner ? pThis->Owner->Owner : BulletExtContainer::Instance.Find(pBullet)->Owner,
					pThis->Owner, true, true);
			}
		}
	}
}

bool BulletExtData::HandleBulletRemove(BulletClass* pThis, bool bDetonate, bool bRemove)
{
	if (bDetonate)
		pThis->Detonate(pThis->GetCoords());

	if (bRemove)
	{
		if (!pThis->InLimbo)
			pThis->Limbo();

		const auto pTechno = pThis->Owner;
		const bool isLimbo =
			pTechno &&
			pTechno->InLimbo &&
			pThis->WeaponType &&
			pThis->WeaponType->LimboLaunch;

		if (isLimbo)
		{
			pThis->SetTarget(nullptr);
			auto damage = pTechno->GetType()->Strength;
			pTechno->SetLocation(pThis->GetCoords());
			pTechno->ReceiveDamage(&damage, 0, RulesClass::Instance->C4Warhead, nullptr, true, false, nullptr);
		}

		pThis->UnInit();
		pThis->LastMapCoords = CellClass::Coord2Cell(pThis->Location);
		return true;
	}

	return false;
}

bool BulletExtData::ApplyMCAlternative(BulletClass* pThis)
{
	if (!pThis->WH->MindControl || !pThis->Owner)
		return false;

	auto const pWarheadExt = WarheadTypeExtContainer::Instance.Find(pThis->WH);
	//if(!pWarheadExt->MindControl_UseTreshold)
	//	return false;

	const auto pTarget = flag_cast_to<TechnoClass*>(pThis->Target);

	if (!pTarget || !pTarget->IsAlive)
		return false;

	const double currentHealthPerc = pTarget->GetHealthRatio();
	const bool flipComparations = pWarheadExt->MindControl_Threshold_Inverse;
	double nTreshold = pWarheadExt->MindControl_Threshold;

	// If inversed threshold: mind control works until the target health is lower than the threshold percentage.
	// If not inversed: mind control only works when the target health is lower than the threshold percentage.
	if (nTreshold < 0.0 || nTreshold > 1.0)
		nTreshold = flipComparations ? 0.0 : 1.0;

	// Targets health threshold calculations
	const bool skipMindControl = flipComparations ? (nTreshold > 0.0) : (nTreshold < 1.0);
	const bool healthComparation = flipComparations ? (currentHealthPerc <= nTreshold) : (currentHealthPerc >= nTreshold);

	if (skipMindControl
		&& healthComparation
		&& pWarheadExt->MindControl_AlternateDamage.isset()
		&& pWarheadExt->MindControl_AlternateWarhead.isset())
	{
		// Alternate damage
		const int altDamage = pWarheadExt->MindControl_AlternateDamage.Fetch();
		// Alternate warhead
		WarheadTypeClass* pAltWarhead = pWarheadExt->MindControl_AlternateWarhead.Fetch();
		// Get the damage the alternate warhead can produce against the target
		auto const armor_ = TechnoExtData::GetTechnoArmor(pTarget, pAltWarhead);
		int realDamage = FakeWarheadTypeClass::ModifyDamage(altDamage, pAltWarhead, armor_, 0);
		const int animDamage = realDamage;

		const auto pAttacker = pThis->Owner;
		const auto pAttackingHouse = pThis->Owner->Owner;

		// Keep the target alive if necessary
		if (!pWarheadExt->MindControl_CanKill.Get() && realDamage >= pTarget->Health)
			realDamage = pTarget->Health - 1;

		pTarget->ReceiveDamage(&realDamage, 0, pAltWarhead, pAttacker, true, false, pAttackingHouse);

		// Alternate Warhead's animation from AnimList
		const auto nLandType = MapClass::Instance()->GetCellAt(pTarget->Location)->LandType;

		if (const auto pAnimType = MapClass::SelectDamageAnimation(animDamage, pAltWarhead, nLandType, pTarget->Location))
		{
			AnimExtData::SetAnimOwnerHouseKind(GameCreate<AnimClass>(pAnimType, pTarget->Location),
				pThis->Owner->Owner,
				pTarget->Owner,
				pThis->Owner,
				false, false
			);
		}

		return true;
	}

	// Run mind control code
	return false;
}

bool BulletExtData::IsReallyAlive(BulletClass* pThis)
{
	return pThis && pThis->IsAlive;
}

HouseClass* BulletExtData::GetHouse(BulletClass* const pThis)
{
	if (pThis->Owner)
	{
		return pThis->Owner->Owner;
	}

	return BulletExtContainer::Instance.Find(pThis)->Owner;
}

void BulletExtData::InvalidatePointer(AbstractClass* ptr, bool bRemoved, AbstractType type)
{

	this->ObjectExtData::InvalidatePointer(ptr, bRemoved, type);

	switch (type)
	{
	case AbstractType::House:
		AnnounceInvalidPointer(Owner, ptr);
		break;
	case AbstractType::Super:
		AnnounceInvalidPointer(NukeSW, ptr);
		break;
	case AbstractType::ParticleSystem:
		break;
	default:

		AnnounceInvalidPointer(OriginalTarget, ptr, bRemoved);
		AnnounceInvalidPointer(PrismRelayMaster, ptr, bRemoved);

		if (auto& pTraj = Trajectory)
			pTraj->InvalidatePointer(ptr, bRemoved);

		break;
	}
}

static RadTypeClass* default_rad;

void BulletExtData::ApplyRadiationToCell(CellClass* pCell, int Spread, int RadLevel)
{
	if (!default_rad)
	{
		default_rad = RadTypeClass::FindOrAllocate(GameStrings::Radiation());
	}

	const auto pThis = This();
	const auto pWeapon = pThis->GetWeaponType();
	const auto pWeaponExt = WeaponTypeExtContainer::Instance.Find(pWeapon);
	const auto pRadType = pWeaponExt->RadType ? pWeaponExt->RadType  : default_rad;
	auto const pCellExt = CellExtContainer::Instance.Find(pCell);

	auto const it = pCellExt->RadSites.find_if([=](RadSiteClass* const pSite)
 {
	 if (pSite->RadTimeLeft <= 0)
		 return false;

	 auto const pRadExt = RadSiteExtContainer::Instance.Find(pSite);
	 if (pRadExt->Type != pRadType)
		 return false;

	 if (Spread != pSite->Spread)
		 return false;

	 if (pWeapon != pRadExt->Weapon)
		 return false;

	 if (pRadExt->TechOwner && pThis->Owner)
		 return pRadExt->TechOwner == pThis->Owner;

	 return true;
	});

	if (it != pCellExt->RadSites.end())
	{

		const auto nMax = pRadType->GetLevelMax();
		const auto nCurrent = (*it)->GetCurrentRadLevel();

		if (nCurrent + RadLevel > nMax)
		{
			RadLevel = nMax - nCurrent;
		}

		// Handle It
		RadSiteExtContainer::Instance.Find((*it))->Add(RadLevel);
		return;
	}

	RadSiteExtData::CreateInstance(pCell, Spread, RadLevel, pWeaponExt, pThis->Owner);
}

void BulletExtData::InitializeLaserTrails()
{
	const auto pThis = This();

	if (!LaserTrails.empty())
		return;

	auto const pTypeExt = BulletTypeExtContainer::Instance.Find(pThis->Type);
	if (!pTypeExt || pTypeExt->LaserTrail_Types.empty())
		return;

	const auto pOwner = pThis->Owner ?
		pThis->Owner->Owner : (this->Owner ? this->Owner : HouseExtData::FindFirstCivilianHouse());

	this->LaserTrails.reserve(pTypeExt->LaserTrail_Types.size());

	for (auto const& idxTrail : pTypeExt->LaserTrail_Types)
	{
		this->LaserTrails.emplace_back(
			std::move(std::make_unique<LaserTrailClass>(
				LaserTrailTypeClass::Array[idxTrail].get(), pOwner->LaserColor)));
	}
}

void BulletExtData::InterceptBullet(BulletClass* pThis, TechnoClass* pSource, BulletClass* pInterceptor)
{
	if (pInterceptor)
	{

		auto const pExt = BulletExtContainer::Instance.Find(pThis);
		auto pTypeExt = BulletTypeExtContainer::Instance.Find(pThis->Type);
		const auto pInterceptorType = TechnoTypeExtContainer::Instance.Find(BulletExtContainer::Instance.Find(pInterceptor)->InterceptorTechnoType);

		if (!pTypeExt->Armor.isset())
		{
			if (!pInterceptorType->Interceptor_KeepIntact)
				pExt->InterceptedStatus |= InterceptedStatus::Intercepted;
		}
		else
		{
			auto const pWHExt = WarheadTypeExtContainer::Instance.Find(pInterceptor->WH);
			const bool canAffect = Math::abs(pWHExt->GetVerses(pTypeExt->Armor.Fetch()).Verses) >= 0.001;

			if (canAffect)
			{

				const int damage = static_cast<int>(pInterceptor->Health * pWHExt->GetVerses(pTypeExt->Armor.Fetch()).Verses);
				pExt->CurrentStrength -= damage;

				FlyingStrings::Instance.DisplayDamageNumberString(damage, DamageDisplayType::Intercept, pThis->GetRenderCoords(), pExt->DamageNumberOffset, Phobos::Debug_DisplayDamageNumbers);

				if (pExt->CurrentStrength <= 0)
				{
					pExt->CurrentStrength = 0;

					if (!pInterceptorType->Interceptor_KeepIntact)
						pExt->InterceptedStatus |= InterceptedStatus::Intercepted;
				}
			}
		}

		pExt->DetonateOnInterception = !pInterceptorType->Interceptor_DeleteOnIntercept.Get(pTypeExt->Interceptable_DeleteOnIntercept);

		if (const auto pWeaponOverride = pInterceptorType->Interceptor_WeaponOverride.Get(pTypeExt->Interceptable_WeaponOverride))
		{

			pThis->WeaponType = pWeaponOverride;
			pThis->Health = pInterceptorType->Interceptor_WeaponCumulativeDamage.Get() ? pThis->Health + pWeaponOverride->Damage : pWeaponOverride->Damage;
			pThis->WH = pWeaponOverride->Warhead;
			pThis->Bright = pWeaponOverride->Bright;

			if (pInterceptorType->Interceptor_WeaponReplaceProjectile
				&& pWeaponOverride->Projectile
				&& pWeaponOverride->Projectile != pThis->Type)
			{
				pThis->Speed = pWeaponOverride->Speed;
				pThis->Type = pWeaponOverride->Projectile;
				pTypeExt = BulletTypeExtContainer::Instance.Find(pThis->Type);

				pExt->LaserTrails.clear();
				pExt->InitializeLaserTrails();

				//TrailsManager::CleanUp(pExt->This());
				//TrailsManager::Construct(pExt->This());

				// Lose target if the current bullet is no longer interceptable.

				if (pSource && (!pTypeExt->Interceptable.Get(FakeRulesClass::Instance->Interceptable) || (pTypeExt->Armor.isset() &&
					Math::abs(WarheadTypeExtContainer::Instance.Find(pInterceptor->WH)->GetVerses(pTypeExt->Armor.Fetch()).Verses) < 0.001)))
					pSource->SetTarget(nullptr);
			}
		}
	}
}

static COMPILETIMEEVAL bool TimerIsRunning(CDTimerClass& nTimer)
{
	const auto nStart = nTimer.StartTime;

	if (nStart == -1 && nTimer.TimeLeft)
	{
		return true;
	}

	auto nTimerLeft = nTimer.TimeLeft;

	if (Unsorted::CurrentFrame() - nStart < nTimerLeft)
	{
		nTimerLeft -= Unsorted::CurrentFrame() - nStart;

		if (nTimerLeft)
		{
			return true;
		}
	}

	return false;
}

Fuse BulletExtData::FuseCheckup(BulletClass* pBullet, CoordStruct* newlocation)
{
	auto& nFuse = pBullet->Data;

	if (TimerIsRunning(nFuse.ArmTimer))
		return Fuse::DontIgnite;

	const int proximity = (int)(newlocation->DistanceFrom(nFuse.Location)) / 2;

	int nProx = 32;
	const auto pExt = BulletTypeExtContainer::Instance.Find(pBullet->Type);
	if (pExt->Proximity_Range.isset())
		nProx = pExt->Proximity_Range.Fetch() * 256;

	if (proximity < nProx)
	{
		return Fuse::Ignite;
	}

	if (proximity < 256 && proximity > nFuse.Distance)
	{
		return Fuse::Ignite_DistaceFactor;
	}

	nFuse.Distance = proximity;

	return Fuse::DontIgnite;
}

// void BulletExtData::DetonateAt(BulletClass* pThis, AbstractClass* pTarget, TechnoClass* pOwner, CoordStruct nCoord , HouseClass* pBulletOwner)
// {
//
// 	if (!nCoord.IsValid() && pTarget)
// 		nCoord = pTarget->GetCoords();
//
// 	if(pBulletOwner && !pOwner) {
// 		BulletExtContainer::Instance.Find(pThis)->Owner = pBulletOwner;
// 	}
//
// 	pThis->Limbo();
// 	pThis->SetLocation(nCoord);
// 	pThis->Explode(true);
// 	pThis->UnInit();
//
// }


#pragma region BulletAffects
//TODO : fuckton more stuffs from the `Fire` function
//		 Use proper function call for some of these shits

static inline int SetBuildingFireAnimZAdjust(BuildingClass* pBuilding, int animY)
{
	if (pBuilding->GetOccupantCount() > 0)
		return -200;

	const auto renderCoords = pBuilding->GetRenderCoords();
	const auto zAdj = (animY - renderCoords.Y) / -4;
	return (zAdj >= 0) ? 0 : zAdj;
}

#include <Ext/Anim/Body.h>

// Make sure pBullet and pBullet->WeaponType is not empty before call
void BulletExtData::SimulatedFiringAnim(BulletClass* pBullet, HouseClass* pHouse, ObjectClass* pAttach)
{
	const auto pWeapon = pBullet->WeaponType;
	const auto animCounts = pWeapon->Anim.Count;

	if (animCounts <= 0)
		return;

	const auto pFirer = pBullet->Owner;
	const auto pAnimType = pWeapon->Anim[(animCounts % 8 == 0) // Have direction
		? (static_cast<int>((Math::atan2(pBullet->Velocity.Y, pBullet->Velocity.X) / Math::GAME_TWOPI + 1.5) * animCounts - (animCounts / 8) + 0.5) % animCounts) // Calculate direction
		: ScenarioClass::Instance->Random.RandomRanged(0, animCounts - 1)]; // Simple random;
	/*
		const auto velocityRadian = std::atan2(pBullet->Velocity.Y , pBullet->Velocity.X);
		const auto ratioOfRotateAngle = velocityRadian / Math::GAME_TWOPI;
		const auto correctRatioOfRotateAngle = ratioOfRotateAngle + 1.5; // Correct the Y-axis in reverse and ensure that the ratio is a positive number
		const auto animIndex = correctRatioOfRotateAngle * animCounts;
		const auto correctAnimIndex = animIndex - (animCounts / 8); // A multiple of 8 greater than 8 will have an additional offset
		const auto trueAnimIndex = static_cast<int>(correctAnimIndex + 0.5) % animCounts; // Round down and prevent exceeding the scope
	*/

	if (!pAnimType)
		return;

	const auto pAnim = GameCreate<AnimClass>(pAnimType, pBullet->SourceCoords);

	AnimExtData::SetAnimOwnerHouseKind(pAnim, pHouse, nullptr, pFirer, false, false);

	if (pAttach)
	{
		if (pAttach->WhatAmI() == AbstractType::Building)
			pAnim->ZAdjust = SetBuildingFireAnimZAdjust(static_cast<BuildingClass*>(pAttach), pBullet->SourceCoords.Y);
		else
			pAnim->SetOwnerObject(pAttach);
	}
	else if (const auto pBuilding = cast_to<BuildingClass*>(pFirer))
	{
		pAnim->ZAdjust = SetBuildingFireAnimZAdjust(pBuilding, pBullet->SourceCoords.Y);
	}
}

// Make sure pBullet and pBullet->WeaponType is not empty before call
void BulletExtData::SimulatedFiringReport(BulletClass* pBullet)
{
	const auto pWeapon = pBullet->WeaponType;

	if (pWeapon->Report.Count <= 0)
		return;

	const auto pFirer = pBullet->Owner;
	const auto reportIndex = pWeapon->Report[(pFirer ? pFirer->weapon_sound_randomnumber_3C8 : ScenarioClass::Instance->Random.Random()) % pWeapon->Report.Count];
	VocClass::SafeImmedietelyPlayAt(reportIndex, &pBullet->Location, nullptr);
}

// Make sure pBullet and pBullet->WeaponType is not empty before call
void BulletExtData::SimulatedFiringLaser(BulletClass* pBullet, HouseClass* pHouse)
{
	// Can not use 0x6FD210 because the firer may die
	const auto pWeapon = pBullet->WeaponType;

	if (!pWeapon->IsLaser)
		return;

	const auto pWeaponExt = WeaponTypeExtContainer::Instance.Find(pWeapon);
	CoordStruct _Target =  BulletExtData::GetTargetCoords(pBullet);
	LaserDrawClass* pLaser = 0;

	if (pWeapon->IsHouseColor || pWeaponExt->Laser_IsSingleColor)
	{
		const auto black = ColorStruct { 0, 0, 0 };
		pLaser = GameCreate<LaserDrawClass>(pBullet->SourceCoords, _Target,
			((pWeapon->IsHouseColor && pHouse) ? pHouse->LaserColor : pWeapon->LaserInnerColor), black, black, pWeapon->LaserDuration);

		pLaser->IsHouseColor = true;
		pLaser->Thickness = pWeaponExt->Laser_Thickness;
		pLaser->IsSupported = (pLaser->Thickness > 3);
	}
	else
	{
		pLaser = GameCreate<LaserDrawClass>(pBullet->SourceCoords, _Target,
			pWeapon->LaserInnerColor, pWeapon->LaserOuterColor, pWeapon->LaserOuterSpread, pWeapon->LaserDuration);

		pLaser->IsHouseColor = false;
		pLaser->Thickness = 3;
		pLaser->IsSupported = false;
	}

	if (pLaser) {
		auto mode = pWeaponExt->LaserPositionUpdate;
		const bool isSplit = BulletExtContainer::Instance.Find(pBullet)->IgnoreShooter;

		if (isSplit) {
			if (mode == PositionFollow::Firer)
				mode = PositionFollow::None;
			else if (mode == PositionFollow::All)
				mode = PositionFollow::Target;
		}

		if (mode != PositionFollow::None) {
			auto const pTarget = flag_cast_to<ObjectClass*>(pBullet->Target);
			LaserDrawClassExtData::GetExtData(pLaser)->AssignTracking(pBullet->Owner, pTarget, 0, mode, isSplit);
		}
	}
}

#include <Ext/Ebolt/Body.h>

// Make sure pBullet and pBullet->WeaponType is not empty before call
void BulletExtData::SimulatedFiringElectricBolt(BulletClass* pBullet)
{
	// Can not use 0x6FD460 because the firer may die
	const auto pWeapon = pBullet->WeaponType;

	if (!pWeapon->IsElectricBolt)
		return;

	const auto pWeaponExt = WeaponTypeExtContainer::Instance.Find(pWeapon);
	int zAdjust = pWeaponExt->EBoltZAdjust.Get(FakeRulesClass::Instance()->EBoltZAdjust);

	const auto pOwner = pBullet->Owner;
	if (pOwner && pOwner->WhatAmI() == AbstractType::Building)
	{
		const bool clamp = pWeaponExt->EBoltZAdjust_ClampInitialDepthForBuilding.Get(FakeRulesClass::Instance()->EBoltZAdjust_ClampInitialDepthForBuilding);
		if (clamp && zAdjust > 0)
			zAdjust = 0;
	}

	const auto pEBolt = EboltExtData::_CreateOneOf(pWeapon, nullptr);
	pEBolt->Fire(pBullet->SourceCoords, BulletExtData::GetTargetCoords(pBullet), zAdjust);
}

// Make sure pBullet and pBullet->WeaponType is not empty before call
void BulletExtData::SimulatedFiringRadBeam(BulletClass* pBullet, HouseClass* pHouse)
{
	const auto pWeapon = pBullet->WeaponType;

	if (!pWeapon->IsRadBeam)
		return;

	const auto pWH = pWeapon->Warhead;
	const bool isTemporal = pWH && pWH->Temporal;
	const auto pRadBeam = RadBeam::Allocate(isTemporal ? RadBeamType::Temporal : RadBeamType::RadBeam);

	pRadBeam->SetCoordsSource(pBullet->SourceCoords);
	pRadBeam->SetCoordsTarget(BulletExtData::GetTargetCoords(pBullet));

	const auto pWeaponExt = WeaponTypeExtContainer::Instance.Find(pWeapon);

	pRadBeam->Color = (pWeaponExt->Beam_IsHouseColor && pHouse) ? pHouse->LaserColor
		: pWeaponExt->GetBeamColor();

	pRadBeam->Period = pWeaponExt->Beam_Duration;
	pRadBeam->Amplitude = pWeaponExt->Beam_Amplitude;
}

// Make sure pBullet and pBullet->WeaponType is not empty before call
void BulletExtData::SimulatedFiringParticleSystem(BulletClass* pBullet, HouseClass* pHouse)
{
	if (const auto pPSType = pBullet->WeaponType->AttachedParticleSystem)
	{
		GameCreate<ParticleSystemClass>(pPSType, pBullet->SourceCoords, pBullet->Target, pBullet->Owner,
			BulletExtData::GetTargetCoords(pBullet), pHouse);
	}
}

// Make sure pBullet is not empty before call
void BulletExtData::SimulatedFiringUnlimbo(BulletClass* pBullet, HouseClass* pHouse, WeaponTypeClass* pWeapon, const CoordStruct& sourceCoords, bool headToTarget, const RadialFireStruct& radialFire)
{
	// Velocity
	VelocityClass velocity = VelocityClass::Empty;
	const auto pType = pBullet->Type;

	if (pType->FirersPalette)
		pBullet->InheritedColor = pHouse->ColorSchemeIndex;

	if (pType->Arcing)
	{
		// The target must exist during launch
		const auto targetCoords = pBullet->Target->GetCenterCoords();
		auto pTypeExtData = BulletTypeExtContainer::Instance.Find(pType);
		const auto gravity = pTypeExtData->GetAdjustedGravity();
		const auto distanceCoords = targetCoords - sourceCoords;
		const auto horizontalDistance = distanceCoords.LengthXY();
		const bool lobber = pWeapon->Lobber || static_cast<int>(horizontalDistance) < distanceCoords.Z; // 0x70D590
		// The lower the horizontal velocity, the higher the trajectory
		// WW calculates the launch angle (and limits it) before calculating the velocity
		// Here, some magic numbers are used to directly simulate its calculation
		const auto speedMult = (lobber ? 0.45 : (distanceCoords.Z > 0 ? 0.68 : 1.0)); // Simulated 0x48A9D0
		const auto speed = speedMult * Math::sqrt(horizontalDistance * gravity * 1.2); // 0x48AB90

		// Simulate firing Arcing bullet
		if (horizontalDistance < 1e-10 || speed < 1e-10)
		{
			// No solution
			velocity.Z = speed;
		}
		else
		{
			const auto mult = speed / horizontalDistance;
			velocity.X = static_cast<double>(distanceCoords.X) * mult;
			velocity.Y = static_cast<double>(distanceCoords.Y) * mult;
			velocity.Z = static_cast<double>(distanceCoords.Z) * mult + (gravity * horizontalDistance) / (2 * speed);
		}
	}else
	{
		const double speed = pBullet->Speed;

		if (headToTarget) // Home in on target.
		{
			const auto targetCoords = pBullet->Target->GetCenterCoords();
			const auto distanceCoords = targetCoords - sourceCoords;

			Vector3D<double> distanceVector {
				static_cast<double>(distanceCoords.X),
				static_cast<double>(distanceCoords.Y),
				static_cast<double>(distanceCoords.Z) };

			double len = distanceVector.Length();

			if (len > 0.0)
			{
				distanceVector /= len;
				velocity = { distanceVector.X * speed, distanceVector.Y * speed, distanceVector.Z * speed };
			}
		}
		else // Drop down.
		{
			DirStruct dir;
			dir.SetValue<5>(ScenarioClass::Instance->Random.RandomRanged(0, 31));
			const auto cos_factor = -2.44921270764e-16; // cos(1.5 * Math::Pi * 1.00001)
			const auto flatSpeed = cos_factor * speed;
			const auto radians = dir.GetRadian<32>();
			velocity = { Math::cos(radians) * flatSpeed, Math::sin(radians) * flatSpeed, -speed };
		}
	}

	if (radialFire.Segments > 0)
	velocity = ApplyRadialFireVelocityWarp(velocity, radialFire);
	
	// Unlimbo
	pBullet->MoveTo(sourceCoords, velocity);
}

VelocityClass BulletExtData::ApplyRadialFireVelocityWarp(VelocityClass& velocity, const RadialFireStruct& radialFire)
{
	if (radialFire.Segments <= 0)
		return velocity;

	const double speedXY = std::hypot(velocity.X, velocity.Y);

	if (speedXY <= 0.0)
		return velocity;

	const double offset =
		(Math::GAME_PI / radialFire.Segments)
		* radialFire.Index
		- Math::PI_BY_TWO_ACCURATE;

	const double baseAngle = radialFire.Direction.GetRadian<32>();
	const double angle = baseAngle + offset;

	velocity.X = Math::cos(angle) * speedXY;
	velocity.Y = -Math::sin(angle) * speedXY;

	return velocity;
}

// Make sure pBullet and pBullet->WeaponType is not empty before call
void BulletExtData::SimulatedFiringEffects(BulletClass* pBullet, HouseClass* pHouse, ObjectClass* pAttach, bool firingEffect, bool visualEffect)
{
	if (firingEffect)
	{
		BulletExtData::SimulatedFiringAnim(pBullet, pHouse, pAttach);
		BulletExtData::SimulatedFiringReport(pBullet);
	}

	if (visualEffect)
	{
		BulletExtData::SimulatedFiringLaser(pBullet, pHouse);
		BulletExtData::SimulatedFiringElectricBolt(pBullet);
		BulletExtData::SimulatedFiringRadBeam(pBullet, pHouse);
		BulletExtData::SimulatedFiringParticleSystem(pBullet, pHouse);
	}
}

#pragma endregion
// =============================
// load / save

template <typename T>
void BulletExtData::Serialize(T& Stm)
{
	// Define the debug wrapper
	auto debugProcess = [&Stm](auto& field, const char* fieldName) -> auto&
		{
			if constexpr (std::is_same_v<T, PhobosStreamWriter>)
			{
				size_t beforeSize = Stm.Getstream()->Size();
				auto& result = Stm.Process(field);
				size_t afterSize = Stm.Getstream()->Size();
				GameDebugLog::Log("[BulletExtData] SAVE %s: size %zu -> %zu (+%zu)\n",
					fieldName, beforeSize, afterSize, afterSize - beforeSize);
				return result;
			}
			else
			{
				size_t beforeOffset = Stm.Getstream()->Offset();
				bool beforeSuccess = Stm.Success();
				auto& result = Stm.Process(field);
				size_t afterOffset = Stm.Getstream()->Offset();
				bool afterSuccess = Stm.Success();

				GameDebugLog::Log("[BulletExtData] LOAD %s: offset %zu -> %zu (+%zu), success: %s -> %s\n",
					fieldName, beforeOffset, afterOffset, afterOffset - beforeOffset,
					beforeSuccess ? "true" : "false", afterSuccess ? "true" : "false");

				if (!afterSuccess && beforeSuccess)
				{
					GameDebugLog::Log("[BulletExtData] ERROR: %s caused stream failure!\n", fieldName);
				}
				return result;
			}
		};

	// Use the debug wrapper for each field
	debugProcess(this->CurrentStrength, "CurrentStrength");
	debugProcess(this->InterceptorTechnoType, "InterceptorTechnoType");
	debugProcess(this->InterceptedStatus, "InterceptedStatus");
	debugProcess(this->DetonateOnInterception, "DetonateOnInterception");
	debugProcess(this->LaserTrails, "LaserTrails");
	debugProcess(this->SnappedToTarget, "SnappedToTarget");
	debugProcess(this->NukeSW, "NukeSW");
	debugProcess(this->BrightCheckDone, "BrightCheckDone");
	debugProcess(this->Owner, "Owner");
	debugProcess(this->AttachedSystem, "AttachedSystem");
	debugProcess(this->DamageNumberOffset, "DamageNumberOffset");
	debugProcess(this->OriginalTarget, "OriginalTarget");
	debugProcess(this->ParabombFallRate, "ParabombFallRate");
	debugProcess(this->DistanceTraveled, "DistanceTraveled");
	debugProcess(this->FirepowerMult, "FirepowerMult");
	debugProcess(this->IsInstantDetonation, "IsInstantDetonation");
	debugProcess(this->PrismRelayMaster, "PrismRelayMaster");
	debugProcess(this->PrismRelaySupportBullet, "PrismRelaySupportBullet");
	debugProcess(this->PrismRelayCounted, "PrismRelayCounted");
	debugProcess(this->IgnoreShooter, "IgnoreShooter");
	PhobosTrajectory::ProcessFromStream(Stm, this->Trajectory);
}

// =============================
// container
BulletExtContainer BulletExtContainer::Instance;

// =============================
// container hooks

ASMJIT_PATCH(0x4664BA, BulletClass_CTOR, 0x5)
{
	// skip this Allocate just left BulletClass_Load_Suffix => LoadKey to Allocate
	// when is loading a save game.
	if (!Phobos::Otamaa::DoingLoadGame)
	{
		GET(BulletClass*, pItem, ESI);
		BulletExtContainer::Instance.Allocate(pItem);
	}
	return 0;
}

ASMJIT_PATCH(0x4665E9, BulletClass_DTOR, 0xA)
{
	GET(BulletClass*, pItem, ESI);
	PrismRelay::NotifyBulletDestroyed(pItem);
	BulletExtContainer::Instance.Remove(pItem);
	return 0;
}

void FakeBulletClass::_Detach(AbstractClass* target, bool all)
{
	if (auto pExt = this->_GetExtData())
		pExt->InvalidatePointer(target, all, target->WhatAmI());
	this->BulletClass::PointerExpired(target, all);
}

DEFINE_FUNCTION_JUMP(VTABLE, 0x7E470C, FakeBulletClass::_Detach)
DEFINE_FUNCTION_JUMP(VTABLE, 0x7E4744, FakeBulletClass::_AnimPointerExpired)

HRESULT __stdcall FakeBulletClass::__Load(IStream* pStm)
{
	HRESULT hr = this->BulletClass::Load(pStm);

	if (SUCCEEDED(hr)) {
		if (!BulletExtContainer::Instance.LoadByKey(this, pStm))
			return PHOBOS_E_EXTDATA_LOAD_FAILED;
	}

	return hr;
}
DEFINE_FUNCTION_JUMP(VTABLE, 0x7E46F8, FakeBulletClass::__Load)

HRESULT __stdcall FakeBulletClass::__Save(IStream* pStm, BOOL fClearDirty)
{
	HRESULT hr = this->BulletClass::Save(pStm, fClearDirty);

	if (SUCCEEDED(hr)) {
		if (!BulletExtContainer::Instance.SaveByKey(this, pStm))
			return PHOBOS_E_EXTDATA_SAVE_FAILED;
	}

	return hr;
}
DEFINE_FUNCTION_JUMP(VTABLE, 0x7E46FC, FakeBulletClass::__Save)