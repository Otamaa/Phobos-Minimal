#include "Body.h"

#include <InfantryClass.h>
#include <ScenarioClass.h>
#include <BuildingClass.h>
#include <UnitClass.h>
#include <SlaveManagerClass.h>
#include <VocClass.h>
#include <VoxClass.h>

#include <Ext/Anim/Body.h>
#include <Ext/AnimType/Body.h>
#include <Ext/Building/Body.h>
#include <Ext/BuildingType/Body.h>
#include <Ext/House/Body.h>
#include <Ext/TechnoType/Body.h>
#include <Ext/WarheadType/Body.h>
#include <Ext/WeaponType/Body.h>
#include <Ext/Infantry/Body.h>
#include <Ext/Aircraft/Body.h>
#include <Ext/BulletType/Body.h>
#include <Ext/Cell/Body.h>
#include <Ext/CaptureManager/Body.h>
#include <Ext/Team/Body.h>
#include <Ext/Event/Body.h>
#include <Ext/Unit/Body.h>
#include <Ext/UnitType/Body.h>

#include <Utilities/EnumFunctions.h>
#include <Utilities/GeneralUtils.h>
#include <Utilities/Cast.h>
#include <Utilities/Debug.h>
#include <Utilities/Macro.h>

#include <New/PhobosAttachedAffect/Functions.h>
#include <New/Entity/FlyingStrings.h>

#include <Misc/SyncLogging.h>

#include <BombClass.h>
#include <SpawnManagerClass.h>
#include <PlanningTokenClass.h>

void TechnoExtData::InitializeItems(TechnoClass* pThis, TechnoTypeClass* pType)
{
	auto pExt = TechnoExtContainer::Instance.Find(pThis);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
	pExt->CurrentShieldType = pTypeExt->ShieldType;

	if (pExt->AbsType != BuildingClass::AbsID)
	{
		if (!pTypeExt->LaserTrailData.empty() && !pType->Invisible)
			pExt->LaserTrails.reserve(pTypeExt->LaserTrailData.size());

		TechnoExtData::InitializeLaserTrail(pThis, false);
	}

	pTypeExt->LinkedTechnoInstances.insert(pThis);
}

// Skip vanilla animation counter code in 
// UnitClass_AI.
DEFINE_JUMP(LJMP, 0x7363C9, 0x7363DE);

// AFAIK, only used by the teleport of the Chronoshift SW
ASMJIT_PATCH(0x70337D, HouseClass_RegisterDestruction_SaveKillerInfo, 0x6)
{
	GET(HouseClass*, pHouse, EDI);
	GET(TechnoClass*, pVictim, ESI);

	TechnoExtData::ObjectKilledBy(pVictim, pHouse);

	return 0;
}

ASMJIT_PATCH(0x51AA40, InfantryClass_Assign_Destination_DisallowMoving, 0x5)
{
	GET(InfantryClass*, pThis, ECX);
	GET_STACK(AbstractClass*, pDest, 0x4);
	GET_STACK(unsigned int, callerAddress, 0x0);

	//const auto pExt = TechnoExtContainer::Instance.Find(pThis);

	if (!SyncLogger::HooksDisabled)
		SyncLogger::AddDestinationChangeSyncLogEvent(pThis, pDest, callerAddress);

	//if (pExt->IsWebbed && pThis->ParalysisTimer.HasTimeLeft())
	//{
	//	if (pThis->Target)
	//	{
	//		pThis->SetTarget(nullptr);
	//		pThis->FootClass::SetDestination(nullptr, false);
	//		pThis->QueueMission(Mission::Sleep, false);
	//	}
	//
	//	return 0x51B1DE;
	//}

	if (pThis->Type->Speed <= 0) {
		pThis->AbortMotion();

		if (pThis->Target) {
			pThis->SetTarget(nullptr);
			pThis->FootClass::SetDestination(nullptr, false);
			pThis->QueueMission(Mission::Sleep, false);
		}

		return 0x51B1DE;
	}


	return 0;
}

ASMJIT_PATCH(0x702E4E, TechnoClass_RegisterDestruction_SaveKillerInfo, 0x6)
{
	GET(TechnoClass*, pKiller, EDI);
	GET(TechnoClass*, pVictim, ECX);

	TechnoExtData::ObjectKilledBy(pVictim, pKiller);

	return 0;
}

#include <Locomotor/TunnelLocomotionClass.h>

ASMJIT_PATCH(0x708FC0, TechnoClass_ResponseMove_Pickup, 0x5)
{
	enum { SkipResponse = 0x709015 };

	GET(TechnoClass*, pThis, ECX);

	if (auto const pAircraft = cast_to<AircraftClass*, false>(pThis))
	{
		if (pAircraft->Type->Carryall && pAircraft->HasAnyLink() &&
			pAircraft->Destination && (pAircraft->Destination->AbstractFlags & AbstractFlags::Foot) != AbstractFlags::None)
		{

			auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pAircraft->Type);

			if (!pTypeExt->VoicePickup.empty())
			{

				pThis->QueueVoice(pTypeExt->VoicePickup[Random2Class::NonCriticalRandomNumber->Random() % pTypeExt->VoicePickup.size()]);

				R->EAX(1);
				return SkipResponse;
			}
		}
	}else if (auto const pUnit = flag_cast_to<FootClass*, false>(pThis)){
		if (TechnoExtData::CannotMove(pUnit, true))
			return SkipResponse;
	}

	return 0;
}

#include <Ext/Super/Body.h>

ASMJIT_PATCH(0x6F6CFE, TechnoClass_Unlimbo_LaserTrails, 0x6)
{
	GET(TechnoClass*, pThis, ESI);

	auto const pExt = TechnoExtContainer::Instance.Find(pThis);
	//const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pThis->GetTechnoType());

	for (auto& pLaserTrail : pExt->LaserTrails)
	{
		pLaserTrail->LastLocation.clear();
		pLaserTrail->Visible = true;
	}

	//TrailsManager::Hide(pThis);

	return 0;
}

ASMJIT_PATCH(0x6FB086, TechnoClass_Reload_ReloadAmount_UpdateSharedAmmo, 0x8)
{
	GET(TechnoClass* const, pThis, ECX);

	TechnoExtData::UpdateSharedAmmo(pThis);

	return 0;
}

ASMJIT_PATCH(0x70EFE0, TechnoClass_GetMaxSpeed, 0x8) //6
{
	enum { SkipGameCode = 0x70EFF2 };

	GET(TechnoClass*, pThis, ECX);

	int maxSpeed = 0;

	auto pType = GET_TECHNOTYPE(pThis);

	{
		if (TechnoTypeExtContainer::Instance.Find(pType)->UseDisguiseMovementSpeed.Get(FakeRulesClass::Instance->UseDisguiseMovementSpeed))
			pType = TechnoExtData::GetSimpleDisguiseType(pThis, false, false);

		maxSpeed = pType->Speed;
	}

	R->EAX(maxSpeed);
	return SkipGameCode;
}

ASMJIT_PATCH(0x6B0B9C, SlaveManagerClass_Killed_DecideOwner, 0x6) //0x8
{
	//Kill slave is buged because it doesnt do IgnoreDamage -Otamaa
	enum { KillTheSlave = 0x6B0BDF, SkipSetEax = 0x6B0BB4, LoopCheck = 0x6B0C0B };

	GET_STACK(const SlaveManagerClass*, pThis, STACK_OFFS(0x24, 0x10));
	GET(InfantryClass*, pSlave, ESI);
	GET(TechnoClass*, pKiller, EBX);
	GET_STACK(HouseClass*, pDefaultRetHouse, STACK_OFFS(0x24, 0x14));

	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pSlave->Type);
	{
		if (pTypeExt->Death_WithMaster.Get() || pTypeExt->Slaved_ReturnTo == SlaveReturnTo::Suicide)
		{
			auto nStr = pSlave->Health;
			pSlave->ReceiveDamage(&nStr, 0, RulesClass::Instance->C4Warhead, nullptr, true, true, nullptr);
			return LoopCheck;
		}

		const auto pVictim = pThis->Owner ? pThis->Owner->GetOwningHouse() : pSlave->GetOwningHouse();
		R->EAX(HouseExtData::GetSlaveHouse(pTypeExt->Slaved_ReturnTo, pKiller->GetOwningHouse(), pVictim ? pVictim : pDefaultRetHouse));
		return SkipSetEax;
	}

	//	return 0x0;
}

ASMJIT_PATCH(0x6FD054, TechnoClass_RearmDelay_ForceFullDelay, 0x6)
{
	GET(TechnoClass*, pThis, ESI);
	GET(WeaponTypeClass*, pWeapon, EDI);
	GET(int, currentBurstIdx, ECX);

	auto pExt = TechnoExtContainer::Instance.Find(pThis);
	pExt->LastRearmWasFullDelay = false;

	bool rearm = currentBurstIdx >= pWeapon->Burst;

	if (pExt->ForceFullRearmDelay) {
		pExt->ForceFullRearmDelay = false;
		pThis->CurrentBurstIndex = 0;
		rearm = true;
	}

	if (!rearm)
	{
		const int burstDelay = WeaponTypeExtData::GetBurstDelay(pWeapon, pThis->CurrentBurstIndex);

		if (burstDelay >= 0)
		{
			R->EAX(burstDelay);
			return 0x6FD099;
		}

		// Restore overridden instructions
		return currentBurstIdx <= 0 || currentBurstIdx > 4 ? 0x6FD084 : 0x6FD067;
	}

	TechnoExtContainer::Instance.Find(pThis)->LastRearmWasFullDelay = true;
	int nResult = 0;
	auto const pTypeExt = GET_TECHNOTYPEEXT(pThis);

	if (pTypeExt->ROF_Random.Get())
	{
		const auto nDefault = Point2D { FakeRulesClass::Instance()->ROF_RandomDelay->X , FakeRulesClass::Instance()->ROF_RandomDelay->Y };
		nResult += GeneralUtils::GetRangedRandomOrSingleValue(pTypeExt->Rof_RandomMinMax.Get(nDefault));
	}

	const auto pWeaponExt = WeaponTypeExtContainer::Instance.Find(pWeapon);

	if (pWeaponExt->ROF_RandomDelay.isset())
	{
		nResult += GeneralUtils::GetRangedRandomOrSingleValue(pWeaponExt->ROF_RandomDelay.Fetch());
	}

	int _ROF = int(
		(double)pWeapon->ROF *
		TechnoExtContainer::Instance.Find(pThis)->AE.ROFMultiplier *
		pThis->Owner->ROFMultiplier + nResult
	);

	if (pThis->HasAbility(AbilityType::ROF))
		_ROF = int(_ROF * RulesClass::Instance->VeteranROF);

	auto const Building = cast_to<BuildingClass*, false>(pThis);

	if (pThis->CanOccupyFire())
	{
		const auto occupant = pThis->GetOccupantCount();

		if (occupant > 0)
		{
			_ROF /= occupant;
		}

		auto OccupyRofMult = RulesClass::Instance->OccupyROFMultiplier;

		if (Building)
		{
			OccupyRofMult = BuildingTypeExtContainer::Instance.Find(Building->Type)->BuildingOccupyROFMult.Get(OccupyRofMult);
		}

		if (OccupyRofMult > 0.0)
			_ROF = int(float(_ROF) / OccupyRofMult);

	}

	if (pThis->BunkerLinkedItem && !Building)
	{
		auto BunkerMult = RulesClass::Instance->BunkerROFMultiplier;
		if (auto const pBunkerIsBuilding = cast_to<BuildingClass*, false>(pThis->BunkerLinkedItem))
		{
			BunkerMult = BuildingTypeExtContainer::Instance.Find(pBunkerIsBuilding->Type)->BuildingBunkerROFMult.Get(BunkerMult);
		}

		if (BunkerMult != 0.0)
			_ROF = int(float(_ROF) / BunkerMult);
	}

	R->EAX(_ROF);
	return 0x6FD1F5;
}

ASMJIT_PATCH(0x4D9992, FootClass_PointerGotInvalid_Parasite, 0x7)
{
	enum { SkipGameCode = 0x4D99D3 };

	GET(FootClass*, pThis, ESI);
	GET(AbstractClass*, pAbstract, EDI);
	GET(FootClass*, pParasiteOwner, EAX);
	GET(bool, bRemoved, EBX);

	if (pParasiteOwner == pAbstract && (!pParasiteOwner->Health || !Game::UserInputLocked())) {
		pThis->ParasiteEatingMe = nullptr;
		return SkipGameCode;
	}

	if (pThis->IsAlive && !bRemoved ) {
		const auto pTypeExt = GET_TECHNOTYPEEXT(pThis);
		bRemoved = pTypeExt->Cloak_KickOutParasite.Get(FakeRulesClass::Instance()->Cloak_KickOutParasite);
	}

	if (pParasiteOwner && pParasiteOwner->Health > 0)
		pParasiteOwner->ParasiteImUsing->PointerExpired(pAbstract, bRemoved);

	if (pThis == pAbstract && bRemoved)
		pThis->ParasiteEatingMe = nullptr;

	return SkipGameCode;
}

#include <New/SelectedButton/SelectedInfoClass.h>

ASMJIT_PATCH(0x5F44FC, ObjectClass_Deselect, 0x7)
{
	GET(ObjectClass*, pThis, ESI);

	pThis->IsSelected = false;

	SelectedInfoClass::Instance.ShouldUpdate = true;

	return 0;
}

ASMJIT_PATCH(0x5F46AE, ObjectClass_Select, 0x7)
{
	GET(ObjectClass*, pThis, ESI);

	auto pOwner = pThis->GetOwningHouse();
	const bool isControlledbyCurrentPlayer = pOwner->ControlledByCurrentPlayer();
	const bool IsCurrentPlayer = pOwner->IsCurrentPlayer();
	pThis->IsSelected = true;

	SelectedInfoClass::Instance.ShouldUpdate = true;

	if (FakeRulesClass::Instance->SetTabBySelectingFactory && pThis->WhatAmI() == AbstractType::Building && IsCurrentPlayer) {
		auto pBld = static_cast<BuildingClass*>(pThis);
		auto const pBldTypeExt = BuildingTypeExtContainer::Instance.Find(pBld->Type);
		const int tabIndex = pBldTypeExt->SetTabBySelecting;

		if (tabIndex >= 0 && tabIndex < 4)
			TabClass::Instance->ChangeTab(tabIndex);
		else if (tabIndex < 0)
			switch (pBld->Type->Factory)
			{
			case AbstractType::InfantryType:
				TabClass::Instance->ChangeTab(2);
				break;
			case AbstractType::UnitType:
			case AbstractType::AircraftType:
				TabClass::Instance->ChangeTab(3);
				break;
			case AbstractType::BuildingType:
				TabClass::Instance->ChangeTab(SidebarClass::Instance->ActiveTabIndex == 0 ? 1 : 0); // A controversial design, but no one has yet proposed a better one.
				break;
			default:
				break;
			}
	}

	if (Phobos::Config::ShowFlashOnSelecting) {
		if (FakeRulesClass::Instance()->SelectFlashTimer > 0 && isControlledbyCurrentPlayer)
			pThis->Flash(FakeRulesClass::Instance()->SelectFlashTimer);
	}

	return 0x0;
}

ASMJIT_PATCH_AGAIN(0x5F4718, ObjectClass_Select, 0x7)

#include <EventClass.h>

void UpdateKeepTargetOnMove(TechnoClass* pThis)
{	auto const pExt = TechnoExtContainer::Instance.Find(pThis);
	auto const pTypeExt = GET_TECHNOTYPEEXT(pThis);

	if (!pExt->KeepTargetOnMove)
		return;

	if (!pThis->Target)
	{
		pExt->KeepTargetOnMove = false;
		return;
	}

	if (!pTypeExt->KeepTargetOnMove)
	{
		pThis->SetTarget(nullptr);
		pExt->KeepTargetOnMove = false;
		return;
	}

	if (pThis->CurrentMission == Mission::Guard)
	{
		if (!pTypeExt->KeepTargetOnMove_NoMorePursuit)
		{
			pThis->QueueMission(Mission::Attack, false);
			pExt->KeepTargetOnMove = false;
			return;
		}
	}
	else if (pThis->CurrentMission != Mission::Move)
	{
		return;
	}

	const int weaponIndex = pTypeExt->KeepTargetOnMove_Weapon >= 0 ? pTypeExt->KeepTargetOnMove_Weapon : pThis->SelectWeapon(pThis->Target);

	if (auto const pWeapon = pThis->GetWeapon(weaponIndex)->WeaponType)
	{
		pExt->AdditionalRange = static_cast<int>(pTypeExt->KeepTargetOnMove_ExtraDistance.Get());

		if (!pThis->IsCloseEnough(pThis->Target, weaponIndex))
		{
			pThis->SetTarget(nullptr);
			pExt->KeepTargetOnMove = false;
		}
	}
}

// Subterranean harvester factory exit state machine.
void UpdateSubterraneanHarvester(UnitClass* pThis)
{
	// Unnecessary for AI players.
	if (!pThis->Owner->IsControlledByHuman())
		return;

	auto const pExt = TechnoExtContainer::Instance.Find(pThis);

	switch (pExt->CurrentSubterraneanHarvStatus)
	{
		{
	case SubterraneanHarvStatus::None: // No state to handle.
		break;
	case SubterraneanHarvStatus::Created: // Unit has been created.
		// If we're still in the factory do not advance.
		if (pThis->HasAnyLink())
			break;

		pThis->ClearNavQueue();

		// If we have rally point available, move to it and advance to next state, otherwise end here.
		if (pExt->SubterraneanHarvRallyPoint)
		{
			pThis->SetDestination(pExt->SubterraneanHarvRallyPoint, false);
			pThis->QueueMission(Mission::Move, true);
			pExt->SubterraneanHarvRallyPoint = nullptr;
			pExt->CurrentSubterraneanHarvStatus = SubterraneanHarvStatus::OutOfFactory;
			break;
		}
		else
		{
			pExt->CurrentSubterraneanHarvStatus = SubterraneanHarvStatus::None;
		}

		break;
	case SubterraneanHarvStatus::OutOfFactory: // Out of factory and on move.
		// If we're still moving don't start harvesting.
		if (pThis->Destination || pThis->CurrentMission == Mission::Move)
			break;

		// If harvester stops moving and becomes anything except idle, reset the state machine.
		if (pThis->CurrentMission != Mission::Guard)
		{
			pExt->CurrentSubterraneanHarvStatus = SubterraneanHarvStatus::None;
			break;
		}

		// Go harvest ore.
		pThis->ClearNavQueue();
		pThis->QueueMission(Mission::Harvest, true);
		pExt->CurrentSubterraneanHarvStatus = SubterraneanHarvStatus::None;
		break;
	default:
		break;
		}
	}
}

// Reset the target if beyond weapon range.
// This was originally in UnitClass::Mission_Move() but because that
// is only checked every ~15 frames, it can cause responsiveness issues.
ASMJIT_PATCH(0x736480, UnitClass_AI_Additionals, 0x6)
{
	GET(UnitClass*, pThis, ESI);

	//auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pThis->Type);
	auto const pExt = UnitExtContainer::Instance.Find(pThis);

	UpdateKeepTargetOnMove(pThis);
	pExt->DepletedAmmoActions();
	UpdateSubterraneanHarvester(pThis);
	//pExt->UpdateGattlingRateDownReset();

	// Replace vanilla animation counter code in UnitClass::AI.
	if (pThis->IsAlive && !pExt->DelayedFireSequencePaused && !((pThis->IsWarpingIn() && pThis->TemporalTargetingMe) || pThis->IsBeingWarpedOut()))
	{
		int animCounter = pThis->CurrentFiringFrame - 1;

		if (animCounter < -1)
			animCounter = -1;

		pThis->CurrentFiringFrame = animCounter;
	}
	
	auto const pTypeExt = UnitTypeExtContainer::Instance.Find(pThis->Type);

	if (pTypeExt->MultiWeapon_ChangeTurret && pExt->MultiWeaponTurretResetTimer.Completed())
		pThis->CurrentTurretNumber = pTypeExt->MultiWeapon_IdleTurretIndex.Get(pTypeExt->GetMultiWeaponTurretIndex(0));


	return 0;
}

ASMJIT_PATCH(0x6B7600, SpawnManagerClass_AI_InitDestination, 0x6)
{
	enum { SkipGameCode1 = 0x6B795A, SkipGameCode2 = 0x6B795A };

	GET(SpawnManagerClass* const, pThis, ESI);
	GET(AircraftClass* const, pSpawnee, EDI);

	auto const pTypeExt = GET_TECHNOTYPEEXT(pThis->Owner);

	if (pTypeExt->Spawner_AttackImmediately.Get(FakeRulesClass::Instance->Spawner_AttackImmediately))
	{
		pSpawnee->SetTarget(pThis->Target);
		pSpawnee->QueueMission(Mission::Attack, true);
		pSpawnee->IsReturningFromAttackRun = false;
	}
	else
	{
		auto const mapCoords = pThis->Owner->GetMapCoords();
		auto const pCell = MapClass::Instance->GetCellAt(mapCoords);
		pSpawnee->SetDestination(pCell->GetNeighbourCell(FacingType::North), true);
		pSpawnee->QueueMission(Mission::Move, false);
	}

	return R->Origin() == 0x6B7600 ? SkipGameCode1 : SkipGameCode2;
}ASMJIT_PATCH_AGAIN(0x6B769F, SpawnManagerClass_AI_InitDestination, 0x7)

 ASMJIT_PATCH(0x6B7663 , SpawnManageClass_AI_Label55 , 0x5){
 	GET(SpawnManagerClass* const, pThis, ESI);
 	GET(AircraftClass* const, pSpawned, EDI);
 	GET(int, idx, EBX);

 	if(!pSpawned || !pSpawned->IsAlive || (VTable::Get(pSpawned) != AircraftClass::vtable
 	&& VTable::Get(pSpawned) != UnitClass::vtable
 	&& VTable::Get(pSpawned) != InfantryClass::vtable)
 	){
 		pThis->SpawnedNodes.Items[idx]->Status = SpawnNodeStatus::Dead;
 		pThis->SpawnedNodes.Items[idx]->Unit = nullptr;

		if(!pSpawned->IsAlive || (VTable::Get(pSpawned) != AircraftClass::vtable
			&& VTable::Get(pSpawned) != UnitClass::vtable
			&& VTable::Get(pSpawned) != InfantryClass::vtable))
			pThis->SpawnedNodes.Items[idx]->NodeSpawnTimer.Start(pThis->RegenRate);

 		return 0x6B795A;
 	}

 	return 0x0;
 }

void DrawFactoryProgress(TechnoClass* pThis, Point2D* pLocation, RectangleStruct* pBounds)
{
	if (pThis->WhatAmI() != AbstractType::Building)
		return;

	if (!FakeRulesClass::Instance()->FactoryProgressDisplay)
		return;

	if (!HouseClass::IsCurrentPlayerObserver())
		return;

	BuildingClass* const pBuilding = static_cast<BuildingClass*>(pThis);

	if(pBuilding->Type->InvisibleInGame || pBuilding->Type->Invisible )
		return;

	//CellClass* pCell = pBuilding->GetCell();
	BuildingTypeClass* const pBuildingType = pBuilding->Type;
	HouseClass* const pHouse = pBuilding->Owner;
	FactoryClass* pPrimaryFactory = nullptr;
	FactoryClass* pSecondaryFactory = nullptr;

	if (pHouse->IsControlledByHuman())
	{
		if (!pBuilding->IsPrimaryFactory)
			return;

		switch (pBuilding->Type->Factory)
		{
		case AbstractType::BuildingType:
			pPrimaryFactory = pHouse->GetPrimaryFactory(AbstractType::BuildingType, false, BuildCat::DontCare);
			pSecondaryFactory = pHouse->GetPrimaryFactory(AbstractType::BuildingType, false, BuildCat::Combat);
			break;
		case AbstractType::InfantryType:
			pPrimaryFactory = pHouse->GetPrimaryFactory(AbstractType::InfantryType, false, BuildCat::Combat);
			break;
		case AbstractType::UnitType:
			pPrimaryFactory = pHouse->GetPrimaryFactory(AbstractType::UnitType, pBuildingType->Naval, BuildCat::Combat);
			break;
		case AbstractType::AircraftType:
			pPrimaryFactory = pHouse->GetPrimaryFactory(AbstractType::AircraftType, false, BuildCat::Combat);
			break;
		default:
			return;
		}
	}
	else // AIs have no Primary factories
	{
		pPrimaryFactory = pBuilding->Factory;

		if (!pPrimaryFactory)
			return;
	}

	const bool havePrimary = pPrimaryFactory && pPrimaryFactory->Object;
	const bool haveSecondary = pSecondaryFactory && pSecondaryFactory->Object;

	if (!havePrimary && !haveSecondary)
		return;

	const int maxLength = pBuildingType->GetFoundationHeight(false) * 15 >> 1;
	const Point2D location = TechnoExtData::GetBuildingSelectBracketPosition(pBuilding, BuildingSelectBracketPosition::Top) + Point2D { 5, 3 };

	if (havePrimary)
	{
		const int curLength = std::clamp(static_cast<int>((static_cast<double>(pPrimaryFactory->GetProgress()) / 54) * maxLength), 0, maxLength);
		Point2D position = location;

		for (int frameIdx = curLength; frameIdx; --frameIdx, position.X -= 4, position.Y += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPS_SHP(), 3, &position, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);

		for (int frameIdx = maxLength - curLength; frameIdx; --frameIdx, position.X -= 4, position.Y += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPS_SHP(), 0, &position, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
	}

	if (haveSecondary)
	{
		const int curLength = std::clamp(static_cast<int>((static_cast<double>(pSecondaryFactory->GetProgress()) / 54) * maxLength), 0, maxLength);
		Point2D position = havePrimary ? location + Point2D { 6, 3 } : location;

		for (int frameIdx = curLength; frameIdx; --frameIdx, position.X -= 4, position.Y += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPS_SHP(), 3, &position, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);

		for (int frameIdx = maxLength - curLength; frameIdx; --frameIdx, position.X -= 4, position.Y += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPS_SHP(), 0, &position, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
	}
}

void DrawSuperProgress(TechnoClass* pThis, Point2D* pLocation ,  RectangleStruct* pBounds)
{
	if (pThis->WhatAmI() != AbstractType::Building)
		return;

	if (!FakeRulesClass::Instance()->FactoryProgressDisplay)
		return;

	if (!HouseClass::IsCurrentPlayerObserver())
		return;

	BuildingClass* const pBuilding = static_cast<BuildingClass*>(pThis);

	if(pBuilding->Type->InvisibleInGame || pBuilding->Type->Invisible )
		return;

	//CellClass* pCell = pBuilding->GetCell();
	BuildingTypeClass* const pBuildingType = pBuilding->Type;

	if (pBuildingType->SuperWeapon == -1)
		return;

	SuperClass* const pSuper = pThis->Owner->Supers.Items[pBuildingType->SuperWeapon];

	if (!pSuper || pSuper->RechargeTimer.TimeLeft <= 1)
		return;

	const int maxLength = pBuildingType->GetFoundationHeight(false) * 15 >> 1;
	const int curLength = std::clamp(static_cast<int>((static_cast<double>(pSuper->RechargeTimer.TimeLeft - pSuper->RechargeTimer.GetTimeLeft()) / pSuper->RechargeTimer.TimeLeft) * maxLength), 0, maxLength);
	Point2D position = TechnoExtData::GetBuildingSelectBracketPosition(pBuilding , BuildingSelectBracketPosition::Top) + Point2D { 5, 3 };

	for (int frameIdx = curLength; frameIdx; --frameIdx, position.X -= 4, position.Y += 2)
		DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPS_SHP(), 5, &position, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);

	for (int frameIdx = maxLength - curLength; frameIdx; --frameIdx, position.X -= 4, position.Y += 2)
		DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPS_SHP(), 0, &position, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
}

struct DrawFrameStruct
{
	int TopLength;
	int TopFrame;
	SHPCaches* TopPipSHP;
	int MidLength;
	int MidFrame;
	SHPCaches* MidPipSHP;
	int MaxLength;
	int BrdFrame;
	Point2D* Location;
	RectangleStruct* Bounds;
};

void DrawVanillaStyleFootBar(DrawFrameStruct* pDraw)
{
	const auto pLocation = pDraw->Location;
	const auto pBounds = pDraw->Bounds;

	if (pDraw->BrdFrame >= 0)
	{
		pLocation->X += 17;
		DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPBRD_SHP(), pDraw->BrdFrame, pLocation, pBounds, BlitterFlags(0xE00), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
		pLocation->X -= 15;
	}
	else
	{
		pLocation->X += 2;
	}

	pLocation->Y += 1;

	const auto topLength = pDraw->TopLength;
	const auto midLength = pDraw->MidLength;
	const auto maxLength = pDraw->MaxLength;

	auto length = topLength > maxLength ? maxLength : topLength;

	if (pDraw->TopFrame >= 0 && pDraw->TopPipSHP)
	{
		for (auto drawIdx = length; drawIdx > 0; --drawIdx, pLocation->X += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), pDraw->TopPipSHP, pDraw->TopFrame, pLocation, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
	}

	length = midLength > maxLength ? maxLength - length : midLength - length;

	if (pDraw->MidFrame >= 0 && pDraw->MidPipSHP)
	{
		for (auto drawIdx = length; drawIdx > 0; --drawIdx, pLocation->X += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), pDraw->MidPipSHP, pDraw->MidFrame, pLocation, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
	}
}

void DrawVanillaStyleBuildingBar(DrawFrameStruct* pDraw)
{
	const auto pLocation = pDraw->Location;
	++pLocation->X;
	const auto pBounds = pDraw->Bounds;

	const auto topLength = pDraw->TopLength;
	const auto midLength = pDraw->MidLength;
	const auto maxLength = pDraw->MaxLength;

	auto length = topLength > maxLength ? maxLength : topLength;

	if (pDraw->TopFrame >= 0 && pDraw->TopPipSHP)
	{
		for (auto drawIdx = length; drawIdx > 0; --drawIdx, pLocation->X -= 4, pLocation->Y += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), pDraw->TopPipSHP, pDraw->TopFrame, pLocation, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
	}

	length = midLength > maxLength ? maxLength - length : midLength - length;

	if (pDraw->MidFrame >= 0 && pDraw->MidPipSHP)
	{
		for (auto drawIdx = length; drawIdx > 0; --drawIdx, pLocation->X -= 4, pLocation->Y += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), pDraw->MidPipSHP, pDraw->MidFrame, pLocation, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
	}

	length = length >= 0 ? maxLength - midLength : maxLength - topLength;

	if (pDraw->BrdFrame >= 0)
	{
		for (auto drawIdx = length; drawIdx > 0; --drawIdx, pLocation->X -= 4, pLocation->Y += 2)
			DSurface::Temp->DrawSHP(FileSystem::PALETTE_PAL(), FileSystem::PIPS_SHP(), pDraw->BrdFrame, pLocation, pBounds, BlitterFlags(0x600), 0, 0, ZGradient::Ground, 1000, 0, 0, 0, 0, 0);
	}
}

void DrawIronCurtainProgress(TechnoClass* pThis, RectangleStruct* pBounds, Point2D basePosition, bool isBuilding, bool isInfantry)
{
	if (!pThis->IsIronCurtained())
		return;

	auto pRulesExt = FakeRulesClass::Instance();
	const auto timer = &pThis->IronCurtainTimer;

	if (isBuilding)
	{
		const auto pBuilding = static_cast<BuildingClass*>(pThis);
		const auto pType = pBuilding->Type;
		const auto maxLength = pType->GetFoundationHeight(false) * 15 >> 1;
		const auto offset = pRulesExt->InvulnerableDisplay_Buildings_Offset.Get();
		auto position = basePosition + Point2D { offset.X, pType->PixelSelectionBracketDelta + offset.Y };

		DrawFrameStruct pDraw
		{
			static_cast<int>((static_cast<double>(timer->GetTimeLeft()) / timer->TimeLeft) * maxLength + 0.99),
			(pThis->ProtectType == ProtectTypes::ForceShield ? pRulesExt->InvulnerableDisplay_Buildings_Pips.Get().X : pRulesExt->InvulnerableDisplay_Buildings_Pips.Get().Y),
			pRulesExt->ProgressDisplay_Buildings_PipsShape.Get(),
			0,
			-1,
			nullptr,
			maxLength,
			-1,
			&position,
			pBounds
		};

		if (offset == Point2D::Empty && (pThis->IsSelected || pThis->IsMouseHovering)) // Layer fix
		{
			RulesClass* const pRules = RulesClass::Instance();
			const auto ratio = pBuilding->GetHealthPercentage();
			pDraw.MidLength = static_cast<int>(ratio * maxLength);
			pDraw.MidFrame = (ratio > pRules->ConditionYellow) ? 1 : (ratio > pRules->ConditionRed ? 2 : 4);
			pDraw.MidPipSHP = FileSystem::PIPS_SHP();
			pDraw.BrdFrame = 0;
		}

		DrawVanillaStyleBuildingBar(&pDraw);
	}
	else
	{
		const int maxLength = isInfantry ? 8 : 17;
		auto position = basePosition + Point2D { 0, pThis->GetTechnoType()->PixelSelectionBracketDelta + 2 } + pRulesExt->InvulnerableDisplay_Others_Offset.Get();

		DrawFrameStruct pDraw
		{
			static_cast<int>((static_cast<double>(timer->GetTimeLeft()) / timer->TimeLeft) * maxLength + 0.99),
			(pThis->ProtectType == ProtectTypes::ForceShield ? pRulesExt->InvulnerableDisplay_Others_Pips.Get().X : pRulesExt->InvulnerableDisplay_Others_Pips.Get().Y),
			pRulesExt->ProgressDisplay_Others_PipsShape.Get(),
			0,
			-1,
			nullptr,
			maxLength,
			-1,
			&position,
			pBounds
		};

		DrawVanillaStyleFootBar(&pDraw);
	}
}

void DrawTemporalProgress(TechnoClass* pThis, RectangleStruct* pBounds, Point2D basePosition, bool isBuilding, bool isInfantry)
{
	const auto pTemporal = pThis->TemporalTargetingMe;

	if (!pTemporal)
		return;
	auto pRulesExt = FakeRulesClass::Instance();

	if (isBuilding)
	{
		const auto pBuilding = static_cast<BuildingClass*>(pThis);
		const auto pType = pBuilding->Type;
		const auto maxLength = pType->GetFoundationHeight(false) * 15 >> 1;
		const auto offset = pRulesExt->TemporalLifeDisplay_Buildings_Offset.Get();
		auto position = basePosition + Point2D { offset.X, pType->PixelSelectionBracketDelta + offset.Y };

		DrawFrameStruct pDraw
		{
			static_cast<int>((static_cast<double>(pTemporal->WarpRemaining) / (pType->Strength * 10)) * maxLength + 0.99),
			pRulesExt->TemporalLifeDisplay_Buildings_Pips,
			pRulesExt->ProgressDisplay_Buildings_PipsShape.Get(),
			0,
			-1,
			nullptr,
			maxLength,
			-1,
			&position,
			pBounds
		};

		if (offset == Point2D::Empty && (pThis->IsSelected || pThis->IsMouseHovering)) // Layer fix
		{
			RulesClass* const pRules = RulesClass::Instance();
			const auto ratio = pBuilding->GetHealthPercentage();
			pDraw.MidLength = static_cast<int>(ratio * maxLength);
			pDraw.MidFrame = (ratio > pRules->ConditionYellow) ? 1 : (ratio > pRules->ConditionRed ? 2 : 4);
			pDraw.MidPipSHP = FileSystem::PIPS_SHP();
			pDraw.BrdFrame = 0;
		}

		DrawVanillaStyleBuildingBar(&pDraw);
	}
	else
	{
		const int maxLength = isInfantry ? 8 : 17;
		const auto pType = pThis->GetTechnoType();
		auto position = basePosition + Point2D { 0, (pType->PixelSelectionBracketDelta + 2) } + pRulesExt->TemporalLifeDisplay_Others_Offset.Get();

		DrawFrameStruct pDraw
		{
			static_cast<int>((static_cast<double>(pTemporal->WarpRemaining) / (pType->Strength * 10)) * maxLength + 0.99),
			pRulesExt->TemporalLifeDisplay_Others_Pips,
			pRulesExt->ProgressDisplay_Others_PipsShape.Get(),
			0,
			-1,
			nullptr,
			maxLength,
			-1,
			&position,
			pBounds
		};

		DrawVanillaStyleFootBar(&pDraw);
	}
}

ASMJIT_PATCH(0x6F5EE3, TechnoClass_DrawExtras_DrawAboveHealth, 0x9)
{
	GET(TechnoClass*, pThis, EBP);
	GET(Point2D*, pLoc, EDI);
	GET_STACK(RectangleStruct*, pBounds, STACK_OFFSET(0x98, 0x8));


	const auto pCell = MapClass::Instance->TryGetCellAt(pThis->GetCenterCoords());

	if ((pCell && !pCell->IsFogged() && !pCell->IsShrouded()) || pThis->IsSelected || pThis->IsMouseHovering) {
		const auto absType = pThis->WhatAmI();

		if (absType == AbstractType::Building) {
			const auto pBuilding = static_cast<BuildingClass*>(pThis);
			const auto basePosition = TechnoExtData::GetBuildingSelectBracketPosition(pBuilding, BuildingSelectBracketPosition::Top);

			DrawTemporalProgress(pThis, pBounds, basePosition, true, false);
			DrawIronCurtainProgress(pThis, pBounds, basePosition, true, false);

			if (!pThis->Owner->IsNeutral()) {
				DrawFactoryProgress(pThis, pLoc, pBounds);
				DrawSuperProgress(pThis, pLoc, pBounds);
			}
		}
		else
		{
			const bool isInfantry = absType == AbstractType::Infantry;
			const auto basePosition = TechnoExtData::GetFootSelectBracketPosition(pThis, Anchor(HorizontalPosition::Left, VerticalPosition::Top));

			DrawTemporalProgress(pThis, pBounds, basePosition, false, isInfantry);
			DrawIronCurtainProgress(pThis, pBounds, basePosition, false, isInfantry);
		}
	}


	return 0;
}

ASMJIT_PATCH(0x6B7793, SpawnManagerClass_Update_RecycleSpawned, 0x7)
{
	enum { Recycle = 0x6B77FF, NoRecycle = 0x6B7838 };

	GET(SpawnManagerClass* const, pThis, ESI);
	GET(TechnoClass* const, pSpawned, EDI);
	GET(int, idx, EBX);

	 if(!pSpawned || !pSpawned->IsAlive || (VTable::Get(pSpawned) != AircraftClass::vtable
	 									&& VTable::Get(pSpawned) != UnitClass::vtable
	 									&& VTable::Get(pSpawned) != InfantryClass::vtable)
	 ){

	 	pThis->SpawnedNodes.Items[idx]->Status = SpawnNodeStatus::Dead;
	 	pThis->SpawnedNodes.Items[idx]->Unit = nullptr;

		if (!pSpawned->IsAlive || (VTable::Get(pSpawned) != AircraftClass::vtable
			&& VTable::Get(pSpawned) != UnitClass::vtable
			&& VTable::Get(pSpawned) != InfantryClass::vtable))
			pThis->SpawnedNodes.Items[idx]->NodeSpawnTimer.Start(pThis->RegenRate);

	 	return 0x6B795A;
	 }

	auto CarrierMapCrd = pThis->Owner->GetMapCoords();

	auto const pCarrier = pThis->Owner;
	auto const pCarrierTypeExt = GET_TECHNOTYPEEXT(pCarrier);
	auto const spawnerCrd = pSpawned->GetCoords();

	auto shouldRecycleSpawned = [&]()
	{
		auto const recycleCrd = pCarrierTypeExt->Spawner_RecycleFLH->IsValid()
			? TechnoExtData::GetFLHAbsoluteCoords(pCarrier, pCarrierTypeExt->Spawner_RecycleFLH, 
				pCarrierTypeExt->Spawner_RecycleOnTurret.Get(FakeRulesClass::Instance->Spawner_RecycleOnTurret))
			: pCarrier->GetCoords();

		auto const deltaCrd = spawnerCrd - recycleCrd;
		const int recycleRange = pCarrierTypeExt->Spawner_RecycleRange.Get(FakeRulesClass::Instance->Spawner_RecycleRange);

		if (recycleRange < 0)
		{
			// This is a fix to vanilla behavior. Buildings bigger than 1x1 will recycle the spawner correctly.
			// 182 is √2/2 * 256. 20 is same to vanilla behavior.
			return (pCarrier->WhatAmI() == AbstractType::Building)
				? (deltaCrd.X <= 182 && deltaCrd.Y <= 182 && deltaCrd.Z < 20)
				: (pSpawned->GetMapCoords() == CarrierMapCrd && deltaCrd.Z < 20);
		}
		return deltaCrd.Length() <= recycleRange;
	};

	if (shouldRecycleSpawned())
	{
		if (pCarrierTypeExt->Spawner_RecycleAnim) {
			AnimExtData::SetAnimOwnerHouseKind(GameCreate<AnimClass>(pCarrierTypeExt->Spawner_RecycleAnim, spawnerCrd), pSpawned->Owner, nullptr, pSpawned, false, true);
		}

		pSpawned->Limbo();
		pSpawned->SetLocation(pCarrier->GetCoords());
		return Recycle;
	}

	return NoRecycle;
}

// Change destination to RecycleFLH.
ASMJIT_PATCH(0x4D962B, FootClass_SetDestination_RecycleFLH, 0x5)
{
	GET(FootClass* const, pThis, EBP);
	GET(CoordStruct*, pDestCrd, EAX);

	auto pCarrier = pThis->SpawnOwner;
	auto pType = GET_TECHNOTYPE(pThis);

	if (pCarrier && pCarrier == pThis->Destination) // This is a spawner returning to its carrier.
	{
		auto pCarrierTypeExt = GET_TECHNOTYPEEXT(pCarrier);

		if (pCarrierTypeExt->Spawner_RecycleFLH->IsValid())
			*pDestCrd += TechnoExtData::GetFLHAbsoluteCoords(pCarrier, pCarrierTypeExt->Spawner_RecycleFLH, 
				pCarrierTypeExt->Spawner_RecycleOnTurret.Get(FakeRulesClass::Instance->Spawner_RecycleOnTurret)) - pCarrier->GetCoords();

	}else if (!pType->MissileSpawn && pThis->Destination && pThis->Destination->WhatAmI() == AbstractType::Building
	&& pThis->SendCommand(RadioCommand::QueryCanEnter, static_cast<BuildingClass*>(pThis->Destination)) != RadioCommand::AnswerPositive)
	{
		auto crd = pThis->Destination->GetCoords();
		//crd.Snap();
		crd.X = ((crd.X >> 8) << 8) + 128;
		crd.Y = ((crd.Y >> 8) << 8) + 128;
		*pDestCrd = crd;
	}

   return 0;
}

ASMJIT_PATCH(0x7364DC, UnitClass_Update_SinkSpeed, 0x7)
{
	GET(UnitClass* const, pThis, ESI);
	GET(int, CoordZ, EDX);

	auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pThis->Type);
	R->EDX(CoordZ - (pTypeExt->SinkSpeed - 5));
	return 0;
}

#include <Ext/InfantryType/Body.h>

ASMJIT_PATCH(0x521D94, InfantryClass_CurrentSpeed_ProneSpeed, 0x6)
{
	GET(FakeInfantryClass*, pThis, ESI);
	GET(int, currentSpeed, ECX);

	auto multiplier = pThis->_GetTypeExtData()->ProneSpeed.Get(
		FakeRulesClass::Instance()->InfantrySpeedData.getSpeed(pThis->Type->Crawls));
	currentSpeed = (int)(currentSpeed * multiplier);

	//if (pThis->Type->Crawls) {
	//	// Crawling: move at one-third speed
	//	currentSpeed /= 3;
	//}
	//else {
	//	// Prone but not crawling: move at 1.5x speed
	//	currentSpeed += (currentSpeed / 2);
	//}

	R->ECX(currentSpeed);
	return 0x521DC5;
}

ASMJIT_PATCH(0x4B3DF0, LocomotionClass_Process_DamagedSpeedMultiplier, 0x6)// Drive
{
	GET(FootClass*, pLinkedTo, ECX);
	const auto pTypeExt = GET_TECHNOTYPEEXT(pLinkedTo);

	const double multiplier = pTypeExt->DamagedSpeed.Get(FakeRulesClass::Instance()->DamagedSpeed);
	__asm fmul multiplier;

	return R->Origin() + 0x6;
}ASMJIT_PATCH_AGAIN(0x6A343F, LocomotionClass_Process_DamagedSpeedMultiplier, 0x6)// Ship

ASMJIT_PATCH(0x655DDD, RadarClass_ProcessPoint_RadarInvisible, 0x6)
{
	enum { Invisible = 0x655E66, GoOtherChecks = 0x655E19 , Continue = 0x0};

	GET_STACK(bool, isInShrouded, STACK_OFFSET(0x40, 0x4));
	GET(ObjectClass*, pObject, EBP);

	if (auto pTechno = flag_cast_to<TechnoClass*>(pObject)){

		if (isInShrouded && !pTechno->Owner->IsControlledByHuman())
			return Invisible;

		auto pType = GET_TECHNOTYPE(pTechno);

		if (pType->RadarInvisible)
		{
			auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

			if (!pTypeExt->RadarInvisibleToHouse.isset() ||
				EnumFunctions::CanTargetHouse(pTypeExt->RadarInvisibleToHouse.Fetch(), pTechno->Owner, HouseClass::CurrentPlayer()))
				return Invisible;
		}
	}

	return GoOtherChecks;
}


ASMJIT_PATCH(0x6B74F0, SpawnManagerClass_AI_UseTurretFacing, 0x5)
{
	GET(SpawnManagerClass* const, pThis, ESI);

	auto const pTechno = pThis->Owner;

	if (pTechno->HasTurret() && GET_TECHNOTYPEEXT(pTechno)->Spawner_UseTurretFacing.Get(FakeRulesClass::Instance->Spawner_UseTurretFacing))
		R->EAX(pTechno->SecondaryFacing.Current().Raw);

	return 0;
}

#include <AirstrikeClass.h>

// Allow airstrike flare draw to foot
//TacticalClass_Render_AirstrikeFlares_AllowFoot
DEFINE_JUMP(LJMP, 0x6D481D, 0x6D482D)

ASMJIT_PATCH(0x41DA52, AirstrikeClass_ResetTarget_OriginalTarget, 0x6)
{
	enum { SkipGameCode = 0x41DA7C };

	R->EDI(R->ESI());

	return SkipGameCode;
}

ASMJIT_PATCH(0x41DA80, AirstrikeClass_ResetTarget_NewTarget, 0x6)
{
	enum { SkipGameCode = 0x41DA9C };

	R->ESI(R->EBX());

	return SkipGameCode;
}

ASMJIT_PATCH(0x41DAA4, AirstrikeClass_ResetTarget_ResetForOldTarget, 0xA)
{
	enum { SkipGameCode = 0x41DAAE };

	GET(TechnoClass*, pTargetTechno, EDI);
	const auto pTargetExt = TechnoExtContainer::Instance.Find(pTargetTechno);
	pTargetExt->AirstrikeTargetingMe = nullptr;

	return SkipGameCode;
}

ASMJIT_PATCH(0x41DAD4, AirstrikeClass_ResetTarget_ResetForNewTarget, 0x6)
{
	enum { SkipGameCode = 0x41DADA };

	GET(AirstrikeClass*, pThis, EBP);
	GET(TechnoClass*, pTargetTechno, ESI);
	const auto pTargetExt = TechnoExtContainer::Instance.Find(pTargetTechno);
	pTargetExt->AirstrikeTargetingMe = pThis;

	return SkipGameCode;
}

ASMJIT_PATCH(0x41DBD4, AirstrikeClass_Stop_ResetForTarget, 0x7)
{
	enum { SkipGameCode = 0x41DC3A };

	GET(AirstrikeClass*, pThis, EBP);
	GET(ObjectClass*, pTarget, ESI);

	if (const auto pTargetTechno = flag_cast_to<TechnoClass*>(pTarget))
	{
		auto vtable = VTable::Get(pTargetTechno);

		if(!pTargetTechno->IsAlive || (vtable != UnitClass::vtable && vtable != InfantryClass::vtable && vtable != AircraftClass::vtable && vtable != BuildingClass::vtable))
			return SkipGameCode;

		AirstrikeClass* pLastTargetingMe = nullptr;

		for (int idx = AirstrikeClass::Array->Count - 1; idx >= 0; --idx)
		{
			const auto pAirstrike = AirstrikeClass::Array->Items[idx];

			if (pAirstrike != pThis && pAirstrike->Target == pTarget)
			{
				pLastTargetingMe = pAirstrike;
				break;
			}
		}

		const auto pTargetExt = TechnoExtContainer::Instance.Find(pTargetTechno);
		pTargetExt->AirstrikeTargetingMe = pLastTargetingMe;

		if (!pLastTargetingMe && Game::IsActive.get())
			pTarget->Mark(MarkType::Redraw);
	}

	return SkipGameCode;
}

ASMJIT_PATCH(0x41D604, AirstrikeClass_PointerGotInvalid_ResetForTarget, 0x6)
{
	enum { SkipGameCode = 0x41D634 };

	GET(ObjectClass*, pTarget, EAX);

	if (const auto pTargetTechno = flag_cast_to<TechnoClass*>(pTarget))
		TechnoExtContainer::Instance.Find(pTargetTechno)->AirstrikeTargetingMe = nullptr;

	return SkipGameCode;
}

ASMJIT_PATCH(0x65E97F, HouseClass_CreateAirstrike_SetTargetForUnit, 0x6)
{
	GET_STACK(AirstrikeClass*, pThis, STACK_OFFSET(0x38, 0x1C));
	GET(AircraftClass*, pFirer, ESI);

	if(const auto pOwner = pThis->Owner){
		if (const auto pTarget = flag_cast_to<TechnoClass*>(pOwner->Target)) {
			pFirer->SetTarget(pTarget);
			return 0x65E992;
		}
	}

	return 0;
}

ASMJIT_PATCH(0x51EAE0, TechnoClass_WhatAction_AllowAirstrike, 0x7)
{
	enum { CanAirstrike = 0x51EB06, Cannot = 0x51EB15 };

	GET(ObjectClass*, pObject, ESI);

	if (const auto pTechno = flag_cast_to<TechnoClass*>(pObject))
	{
		const auto pTypeExt = GET_TECHNOTYPEEXT(pTechno);

		if (const auto pBuilding = cast_to<BuildingClass* , false>(pTechno))
		{
			const auto pBuildingType = pBuilding->Type;
			return pTypeExt->AllowAirstrike.Get(pBuildingType->CanC4) && !pBuildingType->InvisibleInGame ? CanAirstrike : Cannot;
		}
		else
		{
			return pTypeExt->AllowAirstrike.Get(true) ? CanAirstrike : Cannot;
		}
	}

	return Cannot;
}

#pragma region GetEffectTintIntensity

ASMJIT_PATCH(0x43F9E0, BuildingClass_Mark_Airstrike, 0x6)
{
	enum { ContinueTintIntensity = 0x43FA0F, NonAirstrike = 0x43FA19 };

	GET(BuildingClass*, pThis, EDI);
	const auto pExt = TechnoExtContainer::Instance.Find(pThis);

	return pExt->AirstrikeTargetingMe ? ContinueTintIntensity : NonAirstrike;
}

ASMJIT_PATCH(0x448DF1, BuildingClass_SetOwningHouse_Airstrike, 0x6)
{
	enum { ContinueTintIntensity = 0x448E0D, NonAirstrike = 0x448E17 };

	GET(BuildingClass*, pThis, ESI);
	const auto pExt = TechnoExtContainer::Instance.Find(pThis);

	return pExt->AirstrikeTargetingMe ? ContinueTintIntensity : NonAirstrike;
}

ASMJIT_PATCH(0x452041, BuildingClass_452000_Airstrike, 0x6)
{
	enum { ContinueTintIntensity = 0x452070, NonAirstrike = 0x45207A };

	GET(BuildingClass*, pThis, ESI);
	const auto pExt = TechnoExtContainer::Instance.Find(pThis);

	return pExt->AirstrikeTargetingMe ? ContinueTintIntensity : NonAirstrike;
}

ASMJIT_PATCH(0x456E5A, BuildingClass_Flash_Airstrike, 0x6)
{
	enum { ContinueTintIntensity = 0x456E89, NonAirstrike = 0x456E93 };

	GET(BuildingClass*, pThis, ESI);
	const auto pExt = TechnoExtContainer::Instance.Find(pThis);

	return pExt->AirstrikeTargetingMe ? ContinueTintIntensity : NonAirstrike;
}

DEFINE_FUNCTION_JUMP(CALL, 0x450A5D, FakeBuildingClass::_GetAirstrikeInvulnerabilityIntensity); // BuildingClass_Animation_AI

#pragma endregion

ASMJIT_PATCH(0x4D6D34, FootClass_Mission_AreaGuard_Harvester, 0x5)
{
	enum { GoGuardArea = 0x4D6D69 };

	GET(FootClass*, pThis, ESI);

	const auto pTypeExt = GET_TECHNOTYPEEXT(pThis);

	if (pTypeExt->Harvester_CanGuardArea && pThis->Owner->IsControlledByHuman()) {
		if (!pTypeExt->Harvester_CanGuardArea_RequireTarget || pThis->TargetAndEstimateDamage(&pThis->Location, ThreatType::Area))
		return GoGuardArea;
	}

	return 0;
}

//UnitClass_Fire_At
DEFINE_JUMP(LJMP, 0x741406, 0x741427);

ASMJIT_PATCH(0x736F61, UnitClass_FiringAI_FireUp, 0x6)
{
	GET(UnitClass*, pThis, ESI);
	GET(int, weaponIndex, EDI);

	enum {
		SkipFiring = 0x737063,
		ContineFiring = 0x0
	};

	const auto pType = pThis->Type;

	if (pType->Turret || pType->Voxel || pThis->InLimbo)
		return 0;

	const auto pExt = TechnoExtContainer::Instance.Find(pThis);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

	// SHP vehicles have no secondary action frames, so it does not need SecondaryFire.
	const int fireUp = pTypeExt->FireUp;

	if (fireUp >= 0 && !pType->OpportunityFire && pThis->Locomotor->Is_Really_Moving_Now())
	{
		if (pThis->CurrentFiringFrame != -1)
			pThis->CurrentFiringFrame = -1;

		return SkipFiring;
	}

	const int firingFrames = pType->FiringFrames;
	const int frames = 2 * firingFrames - 1;

	auto const pWeapon = pThis->GetWeapon(weaponIndex)->WeaponType;
	auto const pWeaponExt = WeaponTypeExtContainer::Instance.Find(pWeapon);

	if (frames >= 0)
	{
		bool updateFiringFrame = true;

		if (!pTypeExt->IsSecondary(weaponIndex))
		{
			const int value = pThis->CurrentBurstIndex % pWeapon->Burst;
			const int syncFrame = value >= 2 ? -1
				: (value == 0 ? pType->FiringSyncFrames[0] : pType->FiringSyncFrames[1]);

			updateFiringFrame = syncFrame == -1;
		}

		if (pThis->CurrentFiringFrame == -1
			|| (fireUp < 0 && updateFiringFrame))
		{
			pThis->CurrentFiringFrame = frames;
		}
	}

	if (fireUp >= 0)
	{
		int cumulativeDelay = 0;
		int projectedDelay = 0;
		const bool allowBurst = pWeaponExt && pWeaponExt->Burst_FireWithinSequence;

		// Calculate cumulative burst delay as well cumulative delay after next shot (projected delay).
		if (allowBurst)
		{
			for (int i = 0; i <= pThis->CurrentBurstIndex; i++)
			{
				const int burstDelay = WeaponTypeExtData::GetBurstDelay(pWeapon , i);
				int delay = 0;

				if (burstDelay > -1)
					delay = burstDelay;
				else
					delay = ScenarioClass::Instance->Random.RandomRanged(3, 5);

				// Other than initial delay, treat 0 frame delays as 1 frame delay due to per-frame processing.
				if (i != 0)
					delay = MaxImpl(delay, 1);

				cumulativeDelay += delay;

				if (i == pThis->CurrentBurstIndex)
					projectedDelay = cumulativeDelay + delay;
			}
		}

		const int frame = pThis->Animation.Stage;
		const int firingFrame = fireUp + cumulativeDelay;

		if (TechnoExtData::HandleDelayedFireWithPauseSequence(pThis, pWeapon, weaponIndex, frame, firingFrame))
			return SkipFiring;

		if (frame != firingFrame) {
			return SkipFiring;
		} else if (allowBurst) {
			// If projected frame for firing next shot goes beyond the sequence frame count, cease firing after this shot and start rearm timer.
			if (fireUp + projectedDelay > frames)
				pExt->ForceFullRearmDelay = true;
		}
	} else if (TechnoExtData::HandleDelayedFireWithPauseSequence(pThis, pWeapon, weaponIndex, 0, -1)) {
		return SkipFiring;
	}

	return ContineFiring;
}

ASMJIT_PATCH(0x70DE40, TechnoClass_GattlingValueRateDown_GattlingRateDownDelay, 0xA)
{
	enum { Return = 0x70DE62 };

	GET(BuildingClass* const, pThis, ECX);

	const auto pExt = TechnoExtContainer::Instance.Find(pThis);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pThis->Type);

	if (pTypeExt->RateDown_Delay < 0)
		return Return;

	++pExt->AccumulatedGattlingValue;
	auto remain = pExt->AccumulatedGattlingValue;

	if (!pExt->ShouldUpdateGattlingValue)
		remain -= pTypeExt->RateDown_Delay;

	if (remain <= 0)
		return Return;

	// Time's up
	GET_STACK(int, rateDown, STACK_OFFSET(0x0, 0x4));
	pExt->AccumulatedGattlingValue = 0;
	pExt->ShouldUpdateGattlingValue = true;

	if (pThis->Ammo <= pTypeExt->RateDown_Ammo)
		rateDown = pTypeExt->RateDown_Cover;

	if (!rateDown)
	{
		pThis->GattlingValue = 0;
		return Return;
	}

	const int newValue = pThis->GattlingValue - (rateDown * remain);
	pThis->GattlingValue = (newValue <= 0) ? 0 : newValue;
	return Return;
}

ASMJIT_PATCH(0x70DE70, TechnoClass_GattlingRateUp_GattlingRateDownReset, 0x5)
{
	GET(TechnoClass* const, pThis, ECX);

	const auto pExt = TechnoExtContainer::Instance.Find(pThis);
	pExt->AccumulatedGattlingValue = 0;
	pExt->ShouldUpdateGattlingValue = false;

	return 0;
}

ASMJIT_PATCH(0x70E01E, TechnoClass_GattlingRateDown_GattlingRateDownDelay, 0x6)
{
	enum { SkipGameCode = 0x70E04D };

	GET(TechnoClass* const, pThis, ESI);

	const auto pExt = TechnoExtContainer::Instance.Find(pThis);
	const auto pTypeExt = GET_TECHNOTYPEEXT(pThis);

	if (pTypeExt->RateDown_Delay < 0)
		return SkipGameCode;

	GET_STACK(int, rateMult, STACK_OFFSET(0x10, 0x4));

	pExt->AccumulatedGattlingValue += rateMult;
	auto remain = pExt->AccumulatedGattlingValue;

	if (!pExt->ShouldUpdateGattlingValue)
		remain -= pTypeExt->RateDown_Delay;

	if (remain <= 0 && rateMult)
		return SkipGameCode;

	// Time's up
	pExt->AccumulatedGattlingValue = 0;
	pExt->ShouldUpdateGattlingValue = true;

	if (!rateMult)
	{
		pThis->GattlingValue = 0;
		return SkipGameCode;
	}

	const auto rateDown = (pThis->Ammo <= pTypeExt->RateDown_Ammo) ?
			pTypeExt->RateDown_Cover.Get() : pTypeExt->This()->RateDown;

	if (!rateDown)
	{
		pThis->GattlingValue = 0;
		return SkipGameCode;
	}

	const int newValue = pThis->GattlingValue - (rateDown * remain);
	pThis->GattlingValue = (newValue <= 0) ? 0 : newValue;
	return SkipGameCode;
}

#pragma region SetTarget

ASMJIT_PATCH(0x4DF4A5, FootClass_UpdateAttackMove_SetTarget, 0x6)
{
	GET(FootClass*, pThis, ESI);

	const auto pExt = TechnoExtContainer::Instance.Find(pThis);

	if (R->Origin() != 0x4DF4A5)
	{
		pThis->Target = nullptr;
		pExt->UpdateGattlingRateDownReset();

		return R->Origin() + 0xA;
	}
	else
	{
		GET(AbstractClass*, pTarget, EAX);

		pThis->Target = pTarget;
		pExt->UpdateGattlingRateDownReset();

		return 0x4DF4AB;
	}
}ASMJIT_PATCH_AGAIN(0x4DF3D3, FootClass_UpdateAttackMove_SetTarget, 0xA)
ASMJIT_PATCH_AGAIN(0x4DF46A, FootClass_UpdateAttackMove_SetTarget, 0xA)

ASMJIT_PATCH(0x6FCF3E, TechnoClass_SetTarget_After, 0x6)
{
	GET(TechnoClass*, pThis, ESI);
	GET(AbstractClass*, pTarget, EDI);

	const auto pExt = TechnoExtContainer::Instance.Find(pThis);

	if (pThis->LocomotorTarget != pTarget)
		pThis->ReleaseLocomotor(true);

	if (const auto pUnit = cast_to<UnitClass*, false>(pThis))
	{
		const auto pUnitType = pUnit->Type;

		if (!pUnitType->Turret && !pUnitType->Voxel)
		{
			const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pUnit->Type);

			if (!pTarget || pTypeExt->FireUp < 0 || pTypeExt->FireUp_ResetInRetarget
				|| !pThis->IsCloseEnough(pTarget, pThis->SelectWeapon(pTarget)))
			{
				pUnit->CurrentFiringFrame = -1;
				pExt->ResetDelayedFireTimer();
			}
		}
	}

	pThis->Target = pTarget;
	pExt->UpdateGattlingRateDownReset();

	if (!pThis->Target)
		pExt->ResetDelayedFireTimer();


	return 0x6FCF44;
}

#pragma endregion


// Skip incorrect retn to restore the auto deploy behavior of infantry
ASMJIT_PATCH(0x522373, InfantryClass_ApproachTarget_InfantryAutoDeploy, 0x5)
{
	enum { Deploy = 0x522378 };
	GET(FakeInfantryClass*, pThis, ESI);
	return pThis->_GetTypeExtData()->InfantryAutoDeploy.Get(FakeRulesClass::Instance()->InfantryAutoDeploy)
		? Deploy : 0;
}

ASMJIT_PATCH(0x746720, UnitClass_ClearDisguise_DefaultDisguise, 0x5)
{
	GET(UnitClass*, pThis, ECX);
	const auto pType = pThis->Type;

	if (!pType->PermaDisguise)
		return 0;

	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
	const auto pDefault = pTypeExt->DefaultVehicleDisguise.Get();
	pThis->Disguise = pDefault ? pDefault : pType;
	pThis->DisguisedAsHouse = pThis->Owner;
	pThis->Disguised = true;
	return 0x746747;
}

ASMJIT_PATCH(0x7466DC, UnitClass_DisguiseAs_DisguiseAsVehicle, 0x6)
{
	GET(UnitClass*, pThis, EDI);
	GET(UnitClass*, pTarget, ESI);
	const bool targetDisguised = pTarget->IsDisguised();

	pThis->Disguise = targetDisguised ? pTarget->GetDisguise(true) : pTarget->Type;
	pThis->DisguisedAsHouse = targetDisguised ? pTarget->GetDisguiseHouse(true) : pTarget->Owner;
	pThis->TechnoClass::DisguiseAs(pTarget);
	return 0x746712;
}

ASMJIT_PATCH(0x74659B, UnitClass_RemoveGunner_ClearDisguise, 0x6)
{
	GET(UnitClass*, pThis, EDI);

	if (!pThis->IsDisguised())
		return 0;

	if (const auto pWeapon = pThis->GetWeapon(pThis->CurrentWeaponNumber)->WeaponType)
	{
		const auto pWarhead = pWeapon->Warhead;

		if (pWarhead && pWarhead->MakesDisguise)
			return 0;
	}

	pThis->ClearDisguise();
	return 0;
}

#ifndef _disabled

ASMJIT_PATCH(0x740414, UnitClass_WhatAction_Immune_FakeEngineer1, 0x5)
{
	enum { ForceNewValue = 0x74049F };

	GET(TechnoClass* const, pThis, ESI);
	GET(TechnoClass* const, pTarget, EDI);

	if(const auto pBuilding = cast_to<BuildingClass*>(pTarget)){
		const auto&[allow1 , allow2 , canBeDefused] = TechnoExtData::CanBeAffectedByFakeEngineer(pThis, pBuilding, true, true, true);

		if (allow1 || allow2 || canBeDefused)
		{
			if (canBeDefused)
				R->EBX(Action::DisarmBomb);
			else
				R->EBX(Action::Attack);

			return ForceNewValue;
		}
	}

	return 0;
}

ASMJIT_PATCH(0x74049A, UnitClass_WhatAction_Immune_FakeEngineer2, 0x5)
{
	enum { ForceNewValue = 0x74049F };

	GET(TechnoClass* const, pThis, ESI);
	GET(TechnoClass* const, pTarget, EDI);

	if (const auto pBuilding = cast_to<BuildingClass*>(pTarget))
	{
		const auto& [allow1, allow2, canBeDefused] = TechnoExtData::CanBeAffectedByFakeEngineer(pThis, pBuilding, true, true, true);

		if (allow1 || allow2 || canBeDefused)
		{
			if (canBeDefused)
				R->EBX(Action::DisarmBomb);
			else
				R->EBX(Action::Attack);

			return ForceNewValue;
		}
	}

	return 0;
}

ASMJIT_PATCH(0x447527, BuildingClass_WhatAction_Immune_FakeEngineer, 0x5)
{
	enum { ForceNewValue = 0x44752C };

	GET(TechnoClass* const, pThis, ESI);
	GET(BuildingClass* const, pBuilding, EBP);

	const auto& [allow1, allow2, canBeDefused] = TechnoExtData::CanBeAffectedByFakeEngineer(pThis, pBuilding, true, true, true);

	if (allow1 || allow2 || canBeDefused)
	{
		if (canBeDefused)
			R->EBP(Action::DisarmBomb);
		else
			R->EBP(Action::Attack);

		return ForceNewValue;
	}

	return 0;
}

ASMJIT_PATCH(0x51F179, InfantryClass_WhatAction_Immune_FakeEngineer, 0x5)
{
	enum { ForceNewValue = 0x51F17E };

	GET(TechnoClass* const, pThis, EDI);
	GET(BuildingClass* const, pBuilding, ESI);

	const auto& [allow1, allow2, canBeDefused] = TechnoExtData::CanBeAffectedByFakeEngineer(pThis, pBuilding, true, true, true);

	if (allow1 || allow2 || canBeDefused)
	{
		if (canBeDefused)
			R->EBP(Action::DisarmBomb);
		else
			R->EBP(Action::Attack);

		return ForceNewValue;
	}
	return 0;
}

#endif

#include <Locomotor/TunnelLocomotionClass.h>
#include <Locomotor/Cast.h>

// Prevent subterranean units from deploying while underground.
ASMJIT_PATCH(0x73D63B, UnitClass_Mission_Unload_Subterranean, 0x6)
{
	enum { ReturnFromFunction = 0x73DFB0,
		   SkipHarvester = 0x73D694, 
		   SkipPassengers = 0x73DCD3,
		   Harvester = 0x73DEE7, 
		   Continue = 0x73D6EC,
		   ReturmMissionRate = 0x73E289
	};

	GET(UnitClass* const, pThis, ESI);

	if (pThis->BunkerLinkedItem)
	{
		auto const pCell = pThis->GetCell();

		if (auto const pBuilding = pCell->GetBuilding())
			pBuilding->EmptyBunker();

		pThis->ForceMission(Mission::Guard);

		return ReturmMissionRate;
	}

	if (auto const pLoco = locomotion_cast<TunnelLocomotionClass*>(pThis->Locomotor))
	{
		if (pLoco->State != TunnelLocomotionClass::State::IDLE)
			return ReturnFromFunction;
	}

	auto const pType = pThis->Type;
	auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pThis->Type);

	// It should be the highest priority.
	if (pThis->BunkerLinkedItem)
	{
		if (auto const pBuilding = pThis->GetCell()->GetBuilding())
			pBuilding->EmptyBunker();

		// It can fix the issue where mining carts cannot move.
		R->EAX(pType);
		return SkipHarvester;
	}

	// Miners should not be hindered by other deployment actions while unloading minerals.
	if (pType->Harvester || pType->Weeder)
	{
		const bool hasAnyLink = pThis->HasAnyLink();

		if (hasAnyLink || pThis->Unloading)
		{
			R->AL(hasAnyLink);
			return Harvester;
		}
	}

	R->EAX(pType);

	if (pTypeExt->Unload_SkipPassengers)
		return SkipPassengers;
	else if (pTypeExt->Unload_NoPassengers && pThis->Passengers.NumPassengers <= 0 && pThis->MissionStatus == 0)
		return SkipPassengers;

	return Continue;
}

ASMJIT_PATCH(0x73DEEB, UnitClass_Mission_Unload_SkipHarvester, 0x5)
{
	GET(UnitClass* const, pThis, ESI);
	enum { SkipHarvester = 0x73D694 };

	auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pThis->Type);

	if (!pThis->Unloading
		&& (pTypeExt->Unload_SkipHarvester || (pTypeExt->Unload_NoTiberiums && pThis->Tiberium.GetTotalValue() == 0)))
	{
		R->EAX(pThis->Type);
		return SkipHarvester;
	}

	return 0;
}

ASMJIT_PATCH(0x740015, UnitClass_MouseOverObject_SkipPassengers, 0x6)
{
	enum { SkipPassengers = 0x7400F0 };

	GET(UnitClass* const, pThis, ESI);
	GET(UnitTypeClass* const, pType, EAX);

	auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

	if(pTypeExt->NoManualEject)
		return SkipPassengers;

	return pTypeExt->Unload_SkipPassengers
		|| (pTypeExt->Unload_NoPassengers && pThis->Passengers.NumPassengers <= 0)
		? SkipPassengers : 0;
}

ASMJIT_PATCH(0x74312A, UnitClass_SetDestination_ReplaceWithHarvestMission, 0x5)
{
	enum { SkipGameCode = 0x742F48 };

	GET(UnitClass*, pThis, EBP);

	// Jumpjet will overlap when entering buildings,
	// which can cause errors in the connection between jumpjet harvester and refinery building,
	// leading to game crashes in drawing
	// Here change the Mission::Enter to Mission::Harvest
	pThis->QueueMission(Mission::Harvest, false);
	pThis->NextMission();
	pThis->MissionStatus = 2; // Status: returning to refinery
	pThis->IsHarvesting = false;
	// Note: jumpjet harvester should not be allowed to comply with this behavior alone, otherwise
	// it may still overlap with other types and crash

	return SkipGameCode;
}

ASMJIT_PATCH(0x4D6E83, FootClass_Mission_AreaGuard_FollowStray, 0x6)
{
	enum { SkipGameCode = 0x4D6E8F };

	GET(FootClass* const, pThis, ESI);

	int range = RulesClass::Instance->GuardModeStray;
	const auto pTypeExt = GET_TECHNOTYPEEXT(pThis);

	R->EDI(range = pThis->Owner->IsControlledByHuman() ? pTypeExt->PlayerGuardModeStray.Get(Leptons(range)) : pTypeExt->AIGuardModeStray.Get(Leptons(range)));
	return SkipGameCode;
}

ASMJIT_PATCH(0x4D6E97, FootClass_Mission_AreaGuard_Pursuit, 0x6)
{
	enum { KeepTarget = 0x4D6ED1, RemoveTarget = 0x4D6EB3 };

	GET(FootClass* const, pThis, ESI);
	GET(int, range, EDI);
	GET(AbstractClass* const, pFocus, EAX);

	const auto pTypeExt = GET_TECHNOTYPEEXT(pThis);
	const bool isPlayer = pThis->Owner->IsControlledByHuman();

	if ((pFocus->AbstractFlags & AbstractFlags::Foot) == AbstractFlags::None)
	{
		const Leptons stationaryStray = isPlayer ? pTypeExt->PlayerGuardStationaryStray.Get(FakeRulesClass::Instance()->PlayerGuardStationaryStray) : pTypeExt->AIGuardStationaryStray.Get(FakeRulesClass::Instance()->AIGuardStationaryStray);

		if (stationaryStray != Leptons(-256))
			range = stationaryStray;
	}

	return ((!(isPlayer ? pTypeExt->PlayerGuardModePursuit.Get(FakeRulesClass::Instance()->PlayerGuardModePursuit) : pTypeExt->AIGuardModePursuit.Get(FakeRulesClass::Instance()->AIGuardModePursuit))
		|| (!pThis->IsFiring && !pThis->Destination))
		&& pThis->DistanceFrom(pFocus) > range)
		? RemoveTarget
		: KeepTarget;
}

ASMJIT_PATCH(0x42EBA2, BaseClass_GetBaseNodeIndex_AIAdjacentMax, 0x8)
{
	GET(BaseClass*, pThis, ESI);
	GET(const int, nodeIdx, EDI);

	bool isValid = pThis->IsBuilt(nodeIdx);
	const int rangeLimit = SessionClass::Instance->IsCampaign()
		? FakeRulesClass::Instance()->AIAdjacentMax_Campaign.Get(FakeRulesClass::Instance()->AIAdjacentMax)
		:FakeRulesClass::Instance()->AIAdjacentMax;

	if (rangeLimit >= 0 && isValid)
	{
		const auto& node = pThis->BaseNodes[nodeIdx];
		const auto pOwner = pThis->Owner;
		const auto pBuildingType = BuildingTypeClass::Array->Items[node.BuildingTypeIndex];
		const CellStruct offset
		{
			static_cast<short>(pBuildingType->GetFoundationWidth() / 2),
			static_cast<short>(pBuildingType->GetFoundationHeight(false) / 2)
		};

		const auto center = node.MapCoords + offset;
		std::vector<CellStruct> cellList = GeneralUtils::AdjacentCellsInRange((short)rangeLimit);
		bool hasAdjacent = false;

		for (const auto& cell : cellList)
		{
			const auto pBuilding = MapClass::Instance->GetCellAt(cell + center)->GetBuilding();

			if (!pBuilding || pBuilding->Owner != pOwner)
				continue;

			const auto pType = pBuilding->Type;
			const auto baseNormalDefault = (!pType->UndeploysInto || !pType->ResourceGatherer) && !pBuilding->IsStrange();

			if (BuildingTypeExtContainer::Instance.Find(pType)->AIBaseNormal.Get(baseNormalDefault)) {
				hasAdjacent = true;
				break;
			}
		}

		isValid = hasAdjacent;
	}

	R->AL(isValid);
	return R->Origin() + 0x8;
}ASMJIT_PATCH_AGAIN(0x42EB6A, BaseClass_GetBaseNodeIndex_AIAdjacentMax, 0x8);

#include <RadarEventClass.h>

ASMJIT_PATCH(0x65FC6E, RadarEventClass_CTOR_SkipSetRadarEventCell, 0x6)
{
	if (!FakeRulesClass::Instance()->IgnoreCenterMinorRadarEvent)
		return 0;

	GET(RadarEventClass*, pThis, ESI);

	switch (pThis->Type)
	{
	case RadarEventType::UnitProduced:
	case RadarEventType::UnitRepaired:
	case RadarEventType::BuildingInfiltrated:
	case RadarEventType::BuildingCaptured:
	case RadarEventType::BridgeRepaired:
	case RadarEventType::GarrisonAbandoned:
		break;
	default:
		return 0;
	}

	R->ECX(RadarEventClass::Array->Count); // RadarEventClass::Array.Count
	return 0x65FC9E;
}

namespace ApproachTargetTemp
{
	bool FromMaximumRange = true;
	int SearchRange = 0;
}

ASMJIT_PATCH(0x4D5FBD, FootClass_ApproachTarget_BeforeSearching, 0xA)
{
	enum { WantAggressiveCrush = 0x4D6892, StartSearching = 0x4D5FE0 };
	
	GET(FootClass*, pThis, EBX);
	GET(TechnoTypeClass*, pType, EAX);
	R->ESI(pType->MovementZone);
	GET_STACK(const int, weaponIdx, STACK_OFFSET(0x158, -0xAC));
	const auto pWeapon = pThis->GetWeapon(weaponIdx)->WeaponType;
	GET_STACK(int, searchRange, STACK_OFFSET(0x158, -0x120));
	ApproachTargetTemp::FromMaximumRange = true;
	ApproachTargetTemp::SearchRange = searchRange;

	// Range=-2 makes the vanilla search range negative, so it takes the "too small ->
	// charge target" path and never does the normal search; widen it so these weapons
	// back out of MinimumRange like regular weapons.
	if (pWeapon && pWeapon->Range == -512) {
		const int minSearch = pWeapon->MinimumRange + Unsorted::LeptonsPerCell;
		if (searchRange < minSearch)
			searchRange = minSearch;
	}

	if (searchRange <= 204)
		return WantAggressiveCrush;

	GET_STACK(bool, inRange, STACK_OFFSET(0x158, -0x146));

	if (!inRange 
		&& pWeapon 
		&& !flag_cast_to<FootClass*, true>(pThis->Target)
		&& pWeapon->Range != -512
		) {
		const int distance = (pThis->IsInAir() || pWeapon->Projectile->Arcing || pThis->WhatAmI() == AircraftClass::AbsID || pThis->IsInAir())
			? pThis->DistanceFrom(pThis->Target)
			: pThis->DistanceFromSquared(pThis->Target);

		if (distance < pWeapon->MinimumRange) {
			ApproachTargetTemp::FromMaximumRange = false;
			searchRange = Unsorted::LeptonsPerCell;
		}
	}

	R->ECX(searchRange);
	R->Stack(STACK_OFFSET(0x158, -0xF4), searchRange);
	return StartSearching;
}

ASMJIT_PATCH(0x4D6874, FootClass_ApproachTarget_NextRadius, 0xC)
{
	enum { ContinueNextRadius = 0x4D5FE0, BreakOut = 0x4D68E7 };

	REF_STACK(int, searchRadius, STACK_OFFSET(0x158, -0xF4));

	if (ApproachTargetTemp::FromMaximumRange)
	{
		searchRadius -= Unsorted::LeptonsPerCell;
		return  searchRadius >= 204 ? ContinueNextRadius : BreakOut;
	}

	searchRadius += Unsorted::LeptonsPerCell;
	return searchRadius <= ApproachTargetTemp::SearchRange ? ContinueNextRadius : BreakOut;
}

ASMJIT_PATCH(0x700387, TechnoClass_MouseOverObject_AttackFriendlies, 0x6)
{
	GET(TechnoClass*, pThis, ESI);
	GET(WeaponTypeClass*, pWeapon, EBP);
	GET_STACK(const bool, IvanBomb, STACK_OFFSET(0x1C, -0xC));

	enum { canAttack = 0x7003BB , continueChecks = 0x7003BD };

	const auto pType = pThis->GetTechnoType();
	const auto pWeaponTypeExt = WeaponTypeExtContainer::Instance.Find(pWeapon);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

	if (pWeaponTypeExt->AttackFriendlies.Get(pType->AttackFriendlies)
	|| (pWeaponTypeExt->AttackCursorOnFriendlies.Get(pType->AttackCursorOnFriendlies) && !IvanBomb)
	|| R->BL() //can attack
		)
	{
		if (pTypeExt->AttackFriendlies_WeaponIdx != -1) {
			const auto pWeapons = pThis->GetWeapon(pTypeExt->AttackFriendlies_WeaponIdx);
			if (!pWeapons || pWeapon != pWeapons->WeaponType)
			{
				R->BL(0); // set false;
				return continueChecks;
			}
		}

		return canAttack;
	}

	return continueChecks;

}

ASMJIT_PATCH(0x6F8A92, TechnoClass_CheckAutoTarget_AttackFriendlies, 0xA)
{
	GET(TechnoClass*, pThis, ESI);
	R->CL(TechnoExtData::IsAttackFriendlies(pThis));
	return R->Origin() + 0x10;
}ASMJIT_PATCH_AGAIN(0x6F8BBC, TechnoClass_CheckAutoTarget_AttackFriendlies, 0xA)	// TechnoClass::TryAutoTargetObject

#include <Ext/WeaponType/Body.h>

#pragma region AreaGuard

ASMJIT_PATCH(0x4D6E9F, FootClass_Mission_AreaGuard_UseSelfAsCenter, 0x6)
{
	enum { CheckDist = 0x4D6EAF, ResetTarget = 0x4D6ED1 };

	GET(FootClass*, pThis, ESI);

	if (!FakeRulesClass::Instance()->AreaGuard_StrayIgnoreDestination && pThis->Destination)
		return ResetTarget;

	R->EAX(pThis->DistanceFrom(FakeRulesClass::Instance()->AreaGuard_UseSelfAsCenter ? pThis->Target : pThis->ArchiveTarget));
	return CheckDist;
}

ASMJIT_PATCH(0x4D6EEF, FootClass_Mission_AreaGuard_Extend, 0x6)
{
	enum { SkipGameCode = 0x4D6F03 };

	GET(FootClass*, pThis, ESI);
	LEA_STACK(CoordStruct*, CoordBuffer, 0x34);

	(FakeRulesClass::Instance()->AreaGuard_UseSelfAsCenter ? pThis : pThis->ArchiveTarget)->GetCoords(CoordBuffer);
	pThis->TargetAndEstimateDamage(CoordBuffer, FakeRulesClass::Instance()->AreaGuard_TargetingInRange ? ThreatType::Range : ThreatType::Area);
	return 0x4D6F0C;
}

#pragma endregion

#pragma region AttackUnderGround

ASMJIT_PATCH(0x70023B, TechnoClass_WhatAction_AttackUnderGround, 0x5)
{
	enum { FireIsOK = 0x700246, FireIsNotOK = 0x70056C };

	GET(ObjectClass*, pObject, EDI);
	GET(TechnoClass*, pThis, ESI);
	GET(int, wpIdx, EAX);

	if (pObject->IsSurfaced())
		return FireIsOK;

	auto const pWeapon = pThis->GetWeapon(wpIdx)->WeaponType;

	return (!pWeapon || !BulletTypeExtContainer::Instance.Find(pWeapon->Projectile)->AU) ? FireIsNotOK : FireIsOK;
}

ASMJIT_PATCH(0x772AB3, WeaponTypeClass_AllowedThreats_AU, 0x5)
{
	GET(BulletTypeClass* const, pType, ECX);
	GET(ExtendedThreatType, flags, EAX);

	if (BulletTypeExtContainer::Instance.Find(pType)->AU)
		R->EAX<ExtendedThreatType>(flags | ExtendedThreatType::Underground);

	return 0;
}
#pragma endregion

ASMJIT_PATCH(0x6FBFE9, TechnoClass_Select_SkipVoice, 0x6)
{
	GET(TechnoClass*, pThis, ESI);
	return TechnoExtContainer::Instance.Find(pThis)->SkipVoice ? 0x6FC01E : 0x0;
}

ASMJIT_PATCH(0x736595, TechnoClass_IsSinking_SinkAnim, 0x6)
{
	GET(AnimClass*, pAnim, EAX);
	GET(UnitClass* const, pThis, ESI);
	GET_STACK(CoordStruct, nCoord, STACK_OFFS(0x30, 0x18));

	pAnim->AnimClass::AnimClass(TechnoTypeExtData::GetSinkAnim(pThis), nCoord, 0, 1, AnimFlag::AnimFlag_600, 0, false);
	AnimExtData::SetAnimOwnerHouseKind(pAnim, pThis->GetOwningHouse(), nullptr, false);

	return 0x7365BB;
}

#include <Ext/CaptureManager/Body.h>

bool NOINLINE __fastcall ___CanPassiveAquire(TechnoClass* pThis)
{
    // ==================== Early Exit Conditions ====================
    // Cannot passive acquire if abstract, enslaved, or type doesn't allow it

	auto pExt = TechnoExtContainer::Instance.Find(pThis);

	// prevent units with killed drivers from looking for victims.
	if(pExt->Is_DriverKilled)
		return false;

    if (pThis->IsWarpingIn())
        return false;

    if (pThis->SlaveOwner)
        return false;

	auto pOwner = pThis->Owner;
	auto pType = pExt->TypeExtData->This();

	if (pExt->TypeExtData->PassiveAcquire_AI.isset())
	{
		if (!pOwner->Type->MultiplayPassive
			&& !pOwner->IsControlledByHuman()
			)
		{
			if(!pExt->TypeExtData->PassiveAcquire_AI.Fetch())
				return false;
		}
	}

	if(pType->Naval && pExt->TypeExtData->CanPassiveAquire_Naval.isset()){
		if(!pExt->TypeExtData->CanPassiveAquire_Naval.Fetch())
			return false;
	}

	if (!pType->CanPassiveAquire){

        return false;
	}

    // ==================== Building Occupancy Check ====================
    // If this is a building that can be occupied, it must have occupants to passive acquire

    const auto pBuilding = cast_to<BuildingClass*, false>(pThis);

    if (pBuilding && pBuilding->Type->CanBeOccupied)
    {
        if (!pThis->GetOccupantCount())
            return false;  // Can be occupied but has no occupants
    }

    // ==================== Final Eligibility Checks ====================
    // Must meet all weapon/control conditions

    // Check renovator and player control condition

    if (pThis->IsEngineer() && pOwner->IsControlledByHuman())
        return false;  // Renovator under player control cannot passive acquire

	// ==================== Capture Manager Check ====================
	// Check if capture manager can control more units
	if (pThis->CaptureManager && ((FakeCaptureManagerClass*)pThis->CaptureManager)->__CanControlMore())
        return false;  // Capture manager can control more - cannot passive acquire

    if (!pThis->IsArmed())
        return false;  // Must have weapon to passive acquire

    // All conditions satisfied
    return true;
}

DEFINE_FUNCTION_JUMP(CALL, 0x4D6EDB, ___CanPassiveAquire)
DEFINE_FUNCTION_JUMP(LJMP, 0x7091D0, ___CanPassiveAquire)

#include <TeamTypeClass.h>

bool __fastcall FakeTechnoClass::___ShouldPassiveAcquire(TechnoClass* pThis)
{
	// ==================== Special Case: AI Team Aggressive Move ====================
	// AI-controlled units on aggressive team missions can acquire targets while moving
	auto pExt = TechnoExtContainer::Instance.Find(pThis);
	auto pOwner = pThis->Owner;
	auto pType = pExt->TypeExtData->This();

	if (!pThis->TarCom && !pOwner->IsControlledByHuman())
	{
		if (auto pThisFoot = flag_cast_to<FootClass*, false>(pThis))
		{
			if (TeamClass* team = pThisFoot->Team)
			{
				TeamTypeClass* teamType = team->Type;
				if (!teamType->Suicide && teamType->Aggressive && pThis->CurrentMission == Mission::Move)
				{
					return true;  // Aggressive team on move mission can acquire
				}
			}
		}
	}

	// ==================== Basic Eligibility Check ====================
	// Must pass the basic passive acquire check first

	if (!___CanPassiveAquire(pThis))
		return false;

	// ==================== Move Mission Special Cases ====================
	// Units on move missions have special acquisition rules based on type

	if (pThis->CurrentMission == Mission::Move)
	{
		// --- Balloon Hover Units ---
		if (pType->BalloonHover)
		{
			auto pThisFoot = flag_cast_to<FootClass*, false>(pThis);
			// Must have target bitfield set
			if (!pThisFoot)
				return false;

			// If at destination and no planning path, can acquire
			if (pThisFoot->NavCom == pThisFoot->GetCell())
			{
				PlanningTokenClass* planningToken = pThisFoot->PlanningToken;

				if (!planningToken || planningToken->NodeCount() <= 0)
				{
					return true;  // Balloon at destination with no queued moves
				}
			}
		}

		// --- Special Unit Type Check ---
		// Check for units with specific properties (offset 150 byte flag check)
		if (pThis->CurrentMission == Mission::Move)  // Reconfirm mission still MOVE
		{
			if (auto pThisUnit = cast_to<UnitClass*,false>(pThis))
			{
				if (pThisUnit->Type->IsSimpleDeployer)
				{
					// If at destination waypoint and no planning path, can acquire
					if (pThisUnit->NavCom == pThisUnit->GetCell())
					{
						PlanningTokenClass* planningToken = pThisUnit->PlanningToken;
						if (!planningToken || planningToken->NodeCount() <= 0)
						{
							return true;  // Special unit at waypoint with no queued moves
						}
					}
				}
			}
		}
	}

	// ==================== Opportunity Fire Override ====================
	// Units with opportunity fire always acquire targets

	if (pType->OpportunityFire)
		return true;

	// ==================== Guard Mission Weapon Check ====================
	// Only guard mission units continue to weapon-specific checks

	if (pThis->CurrentMission != Mission::Guard)
		return false;

	// --- Area Fire Weapon Restriction ---
	// Guard units with area fire weapons have additional restrictions

	const int weaponSlot = pThis->IsNotSprayAttack();
	WeaponStruct* weapon = pThis->GetWeapon(weaponSlot);

	bool isAreaFire = false;
	if (weapon) {
		WeaponTypeClass* weaponType = weapon->WeaponType;

		if (weaponType && weaponType->AreaFire) {
			isAreaFire = true;
		}
	}

	const bool isSameTarget = pThis->SelectWeapon(pThis->TarCom) == weaponSlot;

	// Area fire weapons can only acquire if it's NOT the same target
	// (prevents spamming area fire on the same spot)
	if (isAreaFire && isSameTarget)
		return false;

	// All other guard mission cases can acquire
	return true;
}

DEFINE_FUNCTION_JUMP(LJMP, 0x709290, FakeTechnoClass::___ShouldPassiveAcquire)

ASMJIT_PATCH(0x70D219, TechnoClass_IsRadarVisible_Dummy, 0x6)
{
	enum { Continue = 0x0, DoNotDrawRadar = 0x70D407 };

	GET(TechnoClass* const, pThis, ESI);

	if (pThis->WhatAmI() == BuildingClass::AbsID)
	{
		if (BuildingExtContainer::Instance.Find(static_cast<BuildingClass*>(pThis))->LimboID >= 0)
		{
			return DoNotDrawRadar;
		}
	}

	return
		GET_TECHNOTYPEEXT(pThis)->IsDummy ?
		DoNotDrawRadar :
		Continue;
}

ASMJIT_PATCH(0x70FB50, TechnoClass_Bunkerable, 0x5)
{
	GET(TechnoClass* const, pThis, ECX);

	if (const auto pFoot = flag_cast_to<FootClass*, false>(pThis))
	{

		const auto pType = GET_TECHNOTYPE(pFoot);

		if (pType->Bunkerable)
		{
			const auto nSpeedType = pType->SpeedType;
			if (nSpeedType == SpeedType::Hover
				|| nSpeedType == SpeedType::Winged
				|| nSpeedType == SpeedType::None)
			{
				R->EAX(false);
				return 0x70FBCA;
			}

			if (pFoot->ParasiteEatingMe)
			{
				R->EAX(false);
				return 0x70FBCA;
			}

			//crash the game , dont allow it
			//maybe because of force_track stuffs,..
			const auto loco = VTable::Get(pFoot->Locomotor.GetInterfacePtr());
			if (loco == HoverLocomotionClass::vtable
				|| loco == MechLocomotionClass::vtable
				|| loco == FlyLocomotionClass::vtable
				|| loco == DropPodLocomotionClass::vtable
				|| loco == RocketLocomotionClass::vtable
				|| loco == ShipLocomotionClass::vtable)
			{

				R->EAX(false);
				return 0x70FBCA;
			}

			auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

			if (pTypeExt->BunkerableAnyway)
			{
				R->EAX(true);
				return 0x70FBCA;
			}

			if (!pType->Turret || !pFoot->IsArmed())
			{
				R->EAX(false);
				return 0x70FBCA;
			}

			R->EAX(true);
			return 0x70FBCA;
		}
	}

	R->EAX(false);
	return 0x70FBCA;
}

ASMJIT_PATCH(0x708F77, TechnoClass_ResponseToSelect_BugFixes, 0x5)
{
	GET(TechnoClass* const, pThis, ESI);

	return pThis->IsCrashing || pThis->Health < 0 ?
		0x708FAD : 0x0;
}

ASMJIT_PATCH(0x7008E5, TechnoClass_WhatAction_FixGetCellAtCallTwice, 0x9)
{
	GET(CellClass* const, pCell, EAX);
	GET(TechnoClass* const, pThis, ESI);

	R->EBP(pThis->SelectWeapon(pCell));
	return 0x7008FB;
}

ASMJIT_PATCH(0x7043E7, TechnoClass_Get_ZAdjustment_IncludeWeeder, 0x6)
{
	GET(UnitTypeClass*, pUnitType, ECX);

	R->AL(pUnitType->Harvester || pUnitType->Weeder);
	return 0x7043ED;
}

//real adjusment place , maybe make this customizable ?
ASMJIT_PATCH(0x70440C, TechnoClass_Get_ZAdjustment_IncludeWeederBuilding, 0x6)
{
	GET(BuildingTypeClass*, pBuildingType, EAX);
	R->CL(pBuildingType->Refinery || pBuildingType->Weeder);
	return 0x704412;
}

//this thing checking shit backwards ,..
// ASMJIT_PATCH(0x6D4764, TechnoClass_PsyhicSensor_DisableWhenTechnoDies, 0x7)
// {
// 	GET(TechnoClass*, pThis, ESI);


// 	if (pThis->InLimbo || pThis->IsCrashing || pThis->IsSinking
// 		|| (pThis->WhatAmI() == UnitClass::AbsID && ((UnitClass*)pThis)->DeathFrameCounter > 0))
// 	{
// 		return 0x6D4793;
// 	}

// 	auto pExt = TechnoExtContainer::Instance.Find(pThis);

// 	if (pExt->AE.flags.Untrackable || TechnoExtData::IsUntrackable(pThis))
// 	{
// 		return 0x6D4793;
// 	}

// 	if (pThis->CurrentlyOnSensor())
// 	{
// 		return 0x6D478C; //draw dashed line
// 	}

// 	return 0x6D4793;
// }

ASMJIT_PATCH(0x6FFD25, TechnoClass_PlayerAssignMission_Capture_InfantryToBld, 0xA)
{
	GET_STACK(ObjectClass*, pTarget, 0x98 + 0xC);
	GET(TechnoClass*, pThis, ESI);

	if (pThis->WhatAmI() == InfantryClass::AbsID && pTarget && pTarget->WhatAmI() == BuildingClass::AbsID)
	{
		auto pInf = ((InfantryClass*)pThis);
		if (pInf->Type->Assaulter || pInf->Type->Infiltrate || pInf->Type->Engineer)
			return 0x0;

		auto pInfTypeExt = InfantryTypeExtContainer::Instance.Find(pInf->Type);

		if (!pInfTypeExt->VoiceGarrison.empty())
		{
			if (((BuildingClass*)pTarget)->Type->MaxNumberOccupants > 0)
			{
				pThis->QueueVoice(pInfTypeExt->VoiceGarrison[Random2Class::NonCriticalRandomNumber->Random() % pInfTypeExt->VoiceGarrison.size()]);
				return 0x6FFDA5;
			}
		}
	}

	return 0x0;
}

ASMJIT_PATCH(0x70FF65, TechnoClass_ApplyLocomotorToTarget_CleaupFirst_Crash, 0x6)
{
	GET(TechnoClass*, pFirer, ESI);

	return pFirer->LocomotorTarget ? 0x0 : 0x70FF77;
}

ASMJIT_PATCH(0x6FBB35, TechnoClass_CloakingAI_detachsensed, 0x6)
{
	GET(TechnoClass*, pTechno, EDI);
	GET(TechnoClass*, pThis, ESI);

	if (!pTechno || pTechno->Target != pThis || !pTechno->Owner)
		return 0x6FBBC3; // to next check

	if (!pTechno->IsAlive || pTechno->IsCrashing || pTechno->IsSinking)
		return 0x6FBBC3;

	return 0x6FBB3D;
}

ASMJIT_PATCH(0x70D0D0, TechnoClass_HasAbility_Check, 0x5)
{
	GET_STACK(AbilityType, abi, 0x4);
	//GET_STACK(DWORD, caller, 0x0);

	if (abi >= AbilityType::count)
	{
		//Debug::FatalError("TechnoClass HasAbility input is too big ! %d [caller %x]\n", abi, caller);
		return 0x70D148;
	}

	return 0x0;
}
ASMJIT_PATCH(0x6F5EAC, TechnoClass_Talkbuble_playVoices, 0x5)
{
	GET(TechnoClass*, pThis, EBP);

	const auto pTypeExt = GET_TECHNOTYPEEXT(pThis);

	if (pTypeExt->TalkbubbleVoices.empty())
		return 0x0;

	const auto& vec = pTypeExt->TalkbubbleVoices[FileSystem::TALKBUBL_Frame() - 1];

	if (!vec.empty())
	{
		auto coord = pThis->GetCoords();
		VocClass::SafeImmedietelyPlayAt(Random2Class::Global->RandomFromMax(vec.size() - 1)
			, &coord, &pThis->Audio3);
	}

	return  0x0;
}

ASMJIT_PATCH(0x7043B9, TechnoClass_GetZAdjustment_Link, 0x6)
{
	GET(TechnoClass*, pNthLink, EAX);
	return pNthLink ? 0 : 0x7043E1;
}

// Gives player houses names based on their spawning spot
static int GetPlayerPosByName(const char* pName)
{
	if (pName[0] != '<' || strlen(pName) != 12)
		return -1;

	for (size_t i = 0; i < GameStrings::PlayerAt.size(); ++i)
	{
		if (IS_SAME_STR_(GameStrings::PlayerAt[7u - i], pName))
			return i;
	}

	return -1;
}

ASMJIT_PATCH(0x44F8A6, TechnoClass_FromINI_CreateForHouse, 0x7)
{
	GET(const char*, pHouseName, EAX);

	const int startingPoints = GetPlayerPosByName(pHouseName);

	const int idx = startingPoints != -1
		?
		//Hopefully the HouseIndices is fine
		ScenarioClass::Instance->HouseIndices[startingPoints] :
		HouseClass::FindIndexByName(pHouseName)
		;

	//if (Phobos::Otamaa::IsAdmin)
	//	Debug::LogInfo("%s , With House Index [%d]", pHouseName, idx);

	if (idx == -1)
	{
		Debug::LogInfo("Failed To fetch house index by name of [{}]", pHouseName);
		Debug::RegisterParserError();
	}

	R->EAX(idx);
	return R->Origin() + 0x7;
}
ASMJIT_PATCH_AGAIN(0x74330D, TechnoClass_FromINI_CreateForHouse, 0x7)
ASMJIT_PATCH_AGAIN(0x41B17B, TechnoClass_FromINI_CreateForHouse, 0x7)
ASMJIT_PATCH_AGAIN(0x51FB6B, TechnoClass_FromINI_CreateForHouse, 0x7)

// Skips checking the gamemode or who the player is when assigning houses
// BuildingClass::Read_INI
DEFINE_JUMP(LJMP, 0x44F8CB, 0x44F8E1)

//TechnoClass_KillCargo_SupplyKiller
DEFINE_PATCH(0x707CF2, 0x55);

ASMJIT_PATCH(0x6B7230, SpawnManagerClass_AI_Dead, 0x5)
{
	GET(SpawnManagerClass*, pThis, ECX);

	if (!pThis->Owner || !pThis->Owner->IsAlive)
		return 0x6B7B6A;

	return 0x0;
}

ASMJIT_PATCH(0x6B7282, SpawnManagerClass_AI_PromoteSpawns, 0x5)
{
	GET(SpawnManagerClass*, pThis, ESI);

	if (auto pOwner = pThis->Owner)
	{
		if (GET_TECHNOTYPEEXT(pOwner)->Promote_IncludeSpawns.Get(FakeRulesClass::Instance->Promote_IncludeSpawns))
		{
			for (const auto& i : pThis->SpawnedNodes)
			{
				if (i->Unit && i->Unit->Veterancy.Veterancy < pOwner->Veterancy.Veterancy)
					i->Unit->Veterancy.Add(pOwner->Veterancy.Veterancy - i->Unit->Veterancy.Veterancy);
			}
		}
	}

	return 0;
}

ASMJIT_PATCH(0x73D223, UnitClass_DrawIt_OreGath, 0x6)
{
	GET(UnitClass*, pThis, ESI);
	GET(int, nFacing, EDI);
	GET_STACK(RectangleStruct*, pBounds, STACK_OFFS(0x50, -0x8));
	LEA_STACK(Point2D*, pLocation, STACK_OFFS(0x50, 0x18));
	GET_STACK(int, nBrightness, STACK_OFFS(0x50, -0x4));

	const auto pType = GET_TECHNOTYPE(pThis);

	ConvertClass* pDrawer = FileSystem::ANIM_PAL();
	SHPCaches* pSHP = FileSystem::OREGATH_SHP();
	int idxFrame = -1;
	auto idxTiberium = ((FakeCellClass*)pThis->GetCell())->_GetTiberiumType();

	if (idxTiberium != -1)
	{
		const auto pData = TechnoTypeExtContainer::Instance.Find(pType);
		const auto idxArray = pData->OreGathering_Tiberiums.IndexOf(idxTiberium);

		if (idxArray != -1)
		{
			const auto nFramesPerFacing = pData->OreGathering_FramesPerDir.GetItemAtOrDefault(idxArray, 15);

			if (auto pAnimType = pData->OreGathering_Anims.GetItemAtOrMax(idxArray))
			{
				pSHP = pAnimType->GetImage();
				if (const auto pPalette = AnimTypeExtContainer::Instance.Find(pAnimType)->Palette.GetConvert())
					pDrawer = pPalette;
			}

			idxFrame = nFramesPerFacing * nFacing + (Unsorted::CurrentFrame() + pThis->WalkedFramesSoFar) % nFramesPerFacing;
		}
	}

	if (idxFrame == -1)
		idxFrame = 15 * nFacing + (Unsorted::CurrentFrame() + pThis->WalkedFramesSoFar) % 15;

	DSurface::Temp->DrawSHP(
		pDrawer, pSHP, idxFrame, pLocation, pBounds,
		BlitterFlags::Flat | BlitterFlags::Alpha | BlitterFlags::Centered,
		0, pThis->GetZAdjustment() - 2, ZGradient::Ground, nBrightness,
		0, nullptr, 0, 0, 0
	);

	R->EBP(nBrightness);
	R->EBX(pBounds);

	return 0x73D28C;
}

ASMJIT_PATCH(0x700C58, TechnoClass_CanPlayerMove_NoManualMove, 0x6)
{
	GET(TechnoClass*, pThis, ESI);
	return GET_TECHNOTYPEEXT(pThis)->NoManualMove.Get() ? 0x700C62 : 0;
}

ASMJIT_PATCH(0x4437B3, BuildingClass_CellClickedAction_NoManualMove, 0x6)
{
	GET(BuildingClass*, pThis, ESI);
	GET(BuildingTypeClass*, pType, EDX);

	if (TechnoTypeExtContainer::Instance.Find(pType)->NoManualMove)
		return 0x44384E;

	const bool _bl = R->BL();
	if (pType->UndeploysInto && !_bl) {
		TargetClass _Target(pThis);
		EventExt::CreateEvent(pThis->GetOwningHouseIndex(), EventType::SELL, _Target.m_ID, (AbstractType)_Target.m_RTTI);
	}

	return 0x44384E;
}

ASMJIT_PATCH(0x44F62B, BuildingClass_CanPlayerMove_NoManualMove, 0x6)
{
	GET(BuildingTypeClass*, pType, EDX);
	R->ECX(TechnoTypeExtContainer::Instance.Find(pType)->NoManualMove ? 0 : pType->UndeploysInto);
	return 0x44F631;
}

ASMJIT_PATCH(0x744745, UnitClass_RegisterDestruction_Trigger, 0x5)
{
	GET(UnitClass*, pThis, ESI);
	GET(TechnoClass*, pAttacker, EDI);

	if (pThis && pThis->IsAlive && pAttacker)
	{
		if (auto pTag = pThis->AttachedTag)
		{
			pTag->RaiseEvent((TriggerEvent)AresTriggerEvents::DestroyedByHouse, pThis, CellStruct::Empty, false, pAttacker->GetOwningHouse());
		}
	}

	return 0x0;
}

int GetVoiceAttack(TechnoTypeClass* pType, int WeaponIndex, bool isElite, WeaponTypeClass* pWeaponType)
{
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
	int VoiceAttack = -1;

	if (pWeaponType && pWeaponType->Damage < 0)
	{
		VoiceAttack = pTypeExt->VoiceIFVRepair.Get();

		if (VoiceAttack < 0)
			VoiceAttack = !strcmp(pType->ID, "FV") ? RulesClass::Instance->VoiceIFVRepair : -1;

		if (VoiceAttack >= 0)
			return VoiceAttack;
	}

	if (WeaponIndex >= 0 && int(pTypeExt->VoiceWeaponAttacks.size()) > WeaponIndex)
		VoiceAttack = isElite ? pTypeExt->VoiceEliteWeaponAttacks[WeaponIndex] : pTypeExt->VoiceWeaponAttacks[WeaponIndex];

	if (VoiceAttack < 0)
	{
		if (pTypeExt->IsSecondary(WeaponIndex))
			VoiceAttack = isElite && pType->VoiceSecondaryEliteWeaponAttack != -1 ? pType->VoiceSecondaryEliteWeaponAttack : pType->VoiceSecondaryWeaponAttack;
		else
			VoiceAttack = isElite && pType->VoicePrimaryEliteWeaponAttack != -1 ? pType->VoicePrimaryEliteWeaponAttack : pType->VoicePrimaryWeaponAttack;
	}

	return VoiceAttack;
}

ASMJIT_PATCH(0x7090A0, TechnoClass_VoiceAttack, 0x7)
{
	GET(TechnoClass*, pThis, ECX);
	GET_STACK(AbstractClass*, pTarget, 0x4);

	const auto pType = GET_TECHNOTYPE(pThis);
	const int WeaponIndex = pThis->SelectWeapon(pTarget);
	int VoiceAttack = GetVoiceAttack(pType, WeaponIndex, pThis->Veterancy.IsElite(), pThis->GetWeapon(WeaponIndex)->WeaponType);

	if (VoiceAttack >= 0)
	{
		pThis->QueueVoice(VoiceAttack);
		return 0x7091C7;
	}

	const auto& Lists = pType->VoiceAttack;

	if (Lists.Count > 0)
	{
		int idx = Random2Class::Global->RandomRanged(0, Lists.Count - 1);
		pThis->QueueVoice(Lists[idx]);
	}

	return 0x7091C7;
}

#ifndef _MultiWeapon

ThreatType __forceinline GetThreatType(TechnoClass* pThis, TechnoTypeExtData* pTypeExt, ThreatType result)
{
	ThreatType flags = pThis->Veterancy.IsElite() ? pTypeExt->ThreatTypes.Y : pTypeExt->ThreatTypes.X;
	return result | flags;
}

ASMJIT_PATCH(0x7431C9, FootClass_SelectAutoTarget_MultiWeapon, 0x7)				// UnitClass_SelectAutoTarget
{
	GET(FootClass*, pThis, ESI);
	GET(ThreatType, result, EDI);
	enum { InfantryReturn = 0x51E31B, UnitReturn = 0x74324F, UnitGunner = 0x7431E4 };

	const bool isUnit = R->Origin() == 0x7431C9;
	const auto pType = GET_TECHNOTYPE(pThis);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

	if (isUnit
		&& !pType->IsGattling && pType->TurretCount > 0
		&& (pType->Gunner || !pTypeExt->MultiWeapon))
	{
		return UnitGunner;
	}

	R->EDI(GetThreatType(pThis, pTypeExt, result));
	return isUnit ? UnitReturn : InfantryReturn;
}ASMJIT_PATCH_AGAIN(0x51E2CF, FootClass_SelectAutoTarget_MultiWeapon, 0x6)	// InfantryClass_SelectAutoTarget

ASMJIT_PATCH(0x445F04, BuildingClass_SelectAutoTarget_MultiWeapon, 0xA)
{
	GET(BuildingClass*, pThis, ESI);
	GET_STACK(ThreatType, result, STACK_OFFSET(0x8, 0x4));
	enum { ReturnThreatType = 0x445F58, Continue = 0x445F0E };

	if (pThis->UpgradeLevel > 0 || pThis->CanOccupyFire())
	{
		R->EAX(pThis->GetWeapon(0));
		return Continue;
	}

	R->EDI(GetThreatType(pThis, TechnoTypeExtContainer::Instance.Find(pThis->Type), result));
	return ReturnThreatType;
}

ASMJIT_PATCH(0x6F398E, TechnoClass_CombatDamage_MultiWeapon, 0x7)
{
	enum { ReturnDamage = 0x6F3ABB, GunnerDamage = 0x6F39AD, Continue = 0x6F39F4 };

	GET(TechnoClass*, pThis, ESI);

	const AbstractType rtti = pThis->WhatAmI();

	if (rtti == AbstractType::Building)
	{
		const auto pBuilding = static_cast<BuildingClass*>(pThis);

		if (pBuilding->UpgradeLevel > 0 || pBuilding->CanOccupyFire())
			return Continue;
	}

	const auto pType = GET_TECHNOTYPE(pThis);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

	if (rtti == AbstractType::Unit
		&& !pType->IsGattling && pType->TurretCount > 0
		&& (pType->Gunner || !pTypeExt->MultiWeapon))
	{
		return GunnerDamage;
	}

	R->EAX(pThis->Veterancy.IsElite() ? pTypeExt->CombatDamages.Y : pTypeExt->CombatDamages.X);
	return ReturnDamage;
}

static int GetMultiWeaponRange(TechnoClass* pThis)
{
	int range = -1;
	const auto pType = pThis->GetTechnoType();
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);

	if (pTypeExt->MultiWeapon)
	{
		int selectCount = MinImpl(pType->WeaponCount, pTypeExt->MultiWeapon_SelectCount);
		range = 0;

		for (int index = selectCount - 1; index >= 0; --index)
		{
			int weaponRange = pThis->GetWeaponRange(index);

			if (weaponRange > range)
				range = weaponRange;
		}
	}

	return range;
}

#endif

int __fastcall FakeTechnoClass::__GetGuardRange(TechnoClass* pThis, discard_t, int control)
{
	if (control == -1)
		return -1;

	auto const pType = pThis->GetTechnoType();
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
	int range = pType->GuardRange;

	if (pThis->CurrentMission == Mission::Area_Guard && pTypeExt->AreaGuardRange.isset())
		range = pTypeExt->AreaGuardRange.Fetch();

	if (!control) // Control = 0, used for ThreatType=Range target acquisition.
	{
		if (range && !pThis->IsEngineer())
			return range;

		return 0;
	}

	// Set range from weapon range if GuardRange is not set.
	if (!range)
	{
		// Handle special weapon configurations.
		if (!pType->IsGattling && (pType->HasMultipleTurrets() || pTypeExt->MultiWeapon))
		{
#ifndef _MultiWeapon
			if (pType->HasMultipleTurrets())
				range = pThis->GetWeaponRange(pThis->CurrentWeaponNumber);
			else
				range = GetMultiWeaponRange(pThis);
#else
			range = pThis->GetWeaponRange(pThis->CurrentWeaponNumber);
#endif
		}
		else
		{
			int weaponRange0 = pThis->GetWeaponRange(0);
			int weaponRange1 = pThis->GetWeaponRange(1);

			if (weaponRange0 < weaponRange1)
				range = weaponRange1;
			else
				range = weaponRange0;
		}
	}


	//TechnoClass_GetGuardRange_AreaGuardRange
	const bool isPlayer = pThis->Owner->IsControlledByHuman();
	const auto pRulesExt = FakeRulesClass::Instance();

	double multiplier, addend, max = {};

	if (isPlayer)
	{
		multiplier = pTypeExt->PlayerGuardModeGuardRangeMultiplier.Get(pRulesExt->PlayerGuardModeGuardRangeMultiplier);
		addend = pTypeExt->PlayerGuardModeGuardRangeAddend.Get(pRulesExt->PlayerGuardModeGuardRangeAddend);
		max = pTypeExt->MaxGuardRange.Get(pRulesExt->PlayerGuardModeGuardRangeMax);
	}
	else
	{
		multiplier = pTypeExt->AIGuardModeGuardRangeMultiplier.Get(pRulesExt->AIGuardModeGuardRangeMultiplier);
		addend = pTypeExt->AIGuardModeGuardRangeAddend.Get(pRulesExt->AIGuardModeGuardRangeAddend);
		max = pTypeExt->MaxGuardRange.Get(pRulesExt->AIGuardModeGuardRangeMax);
	}

	const int min = ((control == 2) ? 1792 : 0);
	const int areaGuardRange = (static_cast<int>(range * multiplier + static_cast<int>(addend)));
	//

	return std::clamp(areaGuardRange, min, (int)max);
}

DEFINE_FUNCTION_JUMP(LJMP, 0x707E60, FakeTechnoClass::__GetGuardRange);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7E25C0, FakeTechnoClass::__GetGuardRange);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7E41D8, FakeTechnoClass::__GetGuardRange);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7E8FB0, FakeTechnoClass::__GetGuardRange);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7EB374, FakeTechnoClass::__GetGuardRange);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F4C7C, FakeTechnoClass::__GetGuardRange);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5F8C, FakeTechnoClass::__GetGuardRange);

#include <Ext/Unit/Body.h>
#include <Ext/UnitType/Body.h>

// ASMJIT_PATCH(0x73D5D5, UnitClass_Harvesting_HarvesterLoadRate, 6)
// {
// 	GET(UnitClass* const, pThis, ESI);
// 	auto const pTypeExt = UnitExtContainer::Instance.Find(pThis)->GetTypeExtData();
//
// 	R->EAX(pTypeExt->HarvesterLoadRate.Get(RulesClass::Instance->HarvesterLoadRate));
//
// 	return R->Origin() + 0x6;
// }ASMJIT_PATCH_AGAIN(0x73D515, UnitClass_Harvesting_HarvesterLoadRate, 6)

ASMJIT_PATCH(0x73E951, UnitClass_MI_Harvest_HarvesterLoadRate, 6)
{
	GET(UnitClass* const, pThis, EBP);
	auto const pTypeExt = UnitExtContainer::Instance.Find(pThis)->GetTypeExtData();

	R->EAX(pTypeExt->HarvesterLoadRate.Get(RulesClass::Instance->HarvesterLoadRate));

	return 0x73E957;
}

ASMJIT_PATCH(0x6FD3FD, TechnoClass_LaserZap_ZAdjust, 0x5)
{
	GET_STACK(WeaponTypeClass*, pWeapon, STACK_OFFSET(0x6C, 0xC));
	GET(int, zAdjust, EAX);

	zAdjust += WeaponTypeExtContainer::Instance.Find(pWeapon)->LaserZAdjust.Get(FakeRulesClass::Instance()->LaserZAdjust);
	R->EAX(zAdjust);

	return 0;
}

ASMJIT_PATCH(0x44B214, BuildingClass_Mission_Attack_Gattling, 0x6)
{
	enum { SkipGameCode = 0x44B228 };

	GET(BuildingClass*, pThis, ESI);

	if (TechnoExtData::HasWeaponsDisabled(pThis))
	{
		pThis->GattlingRateDown(pThis->MissionAccumulateTime);
		pThis->MissionAccumulateTime = 0;
		return SkipGameCode;
	}

	return 0;
}

ASMJIT_PATCH(0x737086, UnitClass_FiringAI_Gattling, 0x9)
{
	enum { SkipGameCode = 0x7370AE };

	GET(UnitClass*, pThis, ESI);
	GET(FireError, fireError, EBP);

	if (fireError == FireError::REARM && TechnoExtData::HasWeaponsDisabled(pThis))
		pThis->GattlingRateDown(1);
	else
		pThis->GattlingRateUp(1);

	return SkipGameCode;
}

//std::string GuidToString(const GUID& guid)
//{
//	wchar_t ws[40];
//
//	if (StringFromGUID2(guid, ws, 40) == 0)
//	{
//		return "";
//	}
//
//	std::wstring wstr(ws);
//	return std::string(wstr.begin(), wstr.end());
//}
//
//ASMJIT_PATCH(0x4D94B0, FootClass_AssignDest_log, 0x5)
//{
//	GET(FootClass*, pThis, ECX);
//
//	auto coord = pThis->GetCoords();
//	auto loco = pThis->Locomotor.GetInterfacePtr();
//	CLSID _id {};
//	((LocomotionClass*)loco)->GetClassID(&_id);
//
//	Debug::Log("FootClass::AssignDest called for [%s - %x] Owner [%s] at [%d, %d , %d] status : alive %d , loco [%x , GUID : %s] \n", 
//		pThis->GetTechnoType()->ID, pThis, pThis->Owner->Type->ID, coord.X, coord.Y, coord.Z, pThis->IsAlive, loco, GuidToString(_id).c_str());
//
//	return 0x0;
//
//}

ASMJIT_PATCH(0x54C8F6, JumpjetLocomotionClass_State4_PCP_checkAlive, 0x5) {
	GET(JumpjetLocomotionClass*, pThis, ESI);

	if (!pThis->LinkedTo || !pThis->LinkedTo->IsAlive)
		return 0x54CA7C;//dead

	return 0x0;
}

#pragma region CheckRepairDone

static inline bool ShouldResetSpawnManagerTarget(SpawnManagerClass* pThis)
{
	if (!pThis->Target)
		return true;

	if (TechnoTypeExtContainer::Instance.Find(pThis->Owner->GetTechnoType())->Spawner_ReturnOnRepairDone)
	{
		auto pTarget = flag_cast_to<TechnoClass*>(pThis->Target);

		if (pTarget && pTarget->GetHealthPercentage() >= RulesClass::Instance->ConditionGreen)
			return true;
	}

	return false;
}

ASMJIT_PATCH(0x6B7702, SpawnManagerClass_AI_CheckRepairDone1, 0x5)
{
	enum { KeepTarget = 0x6B770D, ResetTarget = 0x6B7663 };

	GET(SpawnManagerClass*, pThis, ESI);

	R->EAX(pThis->Target);
	return ShouldResetSpawnManagerTarget(pThis) ? ResetTarget : KeepTarget;
}

ASMJIT_PATCH(0x6B7752, SpawnManagerClass_AI_CheckRepairDone2, 0x5)
{
	enum { KeepTarget = 0x6B7759, ResetTarget = 0x6B7793 };

	GET(SpawnManagerClass*, pThis, ESI);

	R->EAX(pThis->Target);
	return ShouldResetSpawnManagerTarget(pThis) ? ResetTarget : KeepTarget;
}

ASMJIT_PATCH(0x6B79BF, SpawnManagerClass_AI_CheckRepairDone3, 0x5)
{
	enum { ResetTarget = 0x6B79C4, KeepTarget = 0x6B79D3 };
	GET(SpawnManagerClass*, pThis, ESI);
	return ShouldResetSpawnManagerTarget(pThis) ? ResetTarget : KeepTarget;
}

#pragma endregion


void __fastcall _Uncloak(UnitClass* pWho , discard_t,bool silent)
{
	if (UnitTypeExtContainer::Instance.Find(pWho->Type)->Crush_SelfUncloak
		.Get(FakeRulesClass::Instance->Crush_SelfUncloak)) {
		pWho->Uncloak(silent);
	}
}

DEFINE_FUNCTION_JUMP(CALL6, 0x741933 , _Uncloak)

ASMJIT_PATCH(0x6FBC5B, TechnoClass_Cloaking_AI_UncloakWhenLowHealth, 0x6)
{
	GET(TechnoClass*, pThis, ESI);

	if (TechnoTypeExtContainer::Instance.Find(pThis->GetTechnoType())->UncloakWhenLowHealth
		.Get(FakeRulesClass::Instance->UncloakWhenLowHealth) && ScenarioClass::Instance->Random.RandomFromMax(99) < 10) {
		//dont play sound
		pThis->Uncloak(true);
	}

	return 0x6FBC80;
}

ASMJIT_PATCH(0x70821F, TechnoClass_BaseIsAttacked_Ignore1, 0x6)
{
	enum { CheckDefend = 0x70822B, SkipDefend = 0x7083BC };
	GET(TeamClass*, pTeam, EAX);
	GET(bool, isBaseDefense, ECX);
	GET(FootClass*, pThis, ESI);

	if (isBaseDefense)
		return CheckDefend;

	if (FootTypeExtContainer::Instance.Find(pThis->GetTechnoType())->AIDefendBase_Ignore)
		return SkipDefend;

	return pTeam ? SkipDefend : CheckDefend;
}

ASMJIT_PATCH(0x708455, TechnoClass_BaseIsAttacked_Ignore2, 0x6)
{
	enum { CheckDefend = 0x708461, SkipDefend = 0x708622 };
	GET(TeamClass*, pTeam, EAX);
	GET(bool, isBaseDefense, ECX);
	GET(FootClass*, pThis, ESI);

	if (isBaseDefense)
		return CheckDefend;

	if (FootTypeExtContainer::Instance.Find(pThis->GetTechnoType())->AIDefendBase_Ignore)
		return SkipDefend;

	return pTeam ? SkipDefend : CheckDefend;
}

static bool __fastcall TechnoClass_Limbo_Wrapper(TechnoClass* pThis)
{
	// Do not remove attached effects from undeploying buildings.
	if (auto const pBuilding = cast_to<BuildingClass*>(pThis)) {
		if (pBuilding->Type->UndeploysInto && pBuilding->CurrentMission == Mission::Selling && pBuilding->MissionStatus == 2)
			return pThis->TechnoClass::Limbo();
	}

	auto const pExt = TechnoExtContainer::Instance.Find(pThis);
	bool markForRedraw = false;
	bool requiresRecalc = false;
	bool requiresUpdateAnim = false;
	std::vector<std::unique_ptr<PhobosAttachEffectClass>>::iterator it;
	const auto sz = pExt->PhobosAE.size();
	std::vector<AEWeaponParams> expireWeapons;

	for (it = pExt->PhobosAE.begin(); it != pExt->PhobosAE.end(); )
	{
		auto const attachEffect = it->get();
		auto const pType = attachEffect->GetType();

		if ((pType->DiscardOn & DiscardCondition::Entry) != DiscardCondition::None)
		{
			if (pType->Tint.Enabled)
				markForRedraw = true;

			if (attachEffect->ResetIfRecreatable())
			{
				if (attachEffect->ShouldUpdateAnim)
				{
					requiresUpdateAnim = true;
					attachEffect->ShouldUpdateAnim = false;
				}

				++it;
				continue;
			}

			if (pType->RequiresAnimUpdate)
				requiresUpdateAnim = true;

			attachEffect->AddExpireWeaponParams(ExpireWeaponCondition::Discard, expireWeapons);
			it = pExt->PhobosAE.erase(it);
		}
		else
		{
			++it;
		}
	}

	if (sz != pExt->PhobosAE.size())
		AEProperties::Recalculate(pThis);

	if (requiresUpdateAnim)
		PhobosAEFunctions::UpdateAEAnimDrawingLogic(pThis);

	if (markForRedraw)
	{
		pThis->MarkForRedraw();
		pExt->Tints.Update();
	}

	return pThis->TechnoClass::Limbo();
}

DEFINE_FUNCTION_JUMP(VTABLE, 0x7F4A34, TechnoClass_Limbo_Wrapper); // TechnoClass
DEFINE_FUNCTION_JUMP(CALL, 0x4DB3B1, TechnoClass_Limbo_Wrapper);   // FootClass
DEFINE_FUNCTION_JUMP(CALL, 0x445DDA, TechnoClass_Limbo_Wrapper)    // BuildingClass


ASMJIT_PATCH(0x6FFCD1, TechnoClass_PlayerAssignMission_Voices, 0x5)
{
	GET(TechnoClass*, pThis, ESI);
	GET(Mission, nMission, EDI);
	GET_STACK(ObjectClass* const, pTarget, STACK_OFFSET(0x98, 0xC));
	auto pType = pThis->GetTechnoType();

	switch (nMission)
	{
	case Mission::Harvest:
		pThis->VoiceHarvest();
		break;
	case Mission::Attack:
		pThis->VoiceAttack(pTarget);
		break;
	case Mission::Move:
	case Mission::AttackMove:
		pThis->VoiceMove();
		break;
	case Mission::Enter:
		pThis->VoiceEnter();
		break;
	case Mission::Capture:
		pThis->VoiceCapture();
		break;
	case Mission::Unload:
		pThis->VoiceDeploy();
		break;
	case Mission::Eaten:
	{
		if(auto const pBuilding = cast_to<BuildingClass*>(pTarget)){ 
			auto pBuildingTypeExt = BuildingTypeExtContainer::Instance.Find(pBuilding->Type);

			if (pBuilding->Type->Grinding) {
				auto const pTypeExt = FootTypeExtContainer::Instance.Find(pType);

				if (pTypeExt->VoiceEnterGrinder.isset()) {
					pThis->QueueVoice(pTypeExt->VoiceEnterGrinder.Fetch());
					break;
				}
			} else if (pBuilding->Type->Passengers > 0 || pBuildingTypeExt->TunnelType >= 0) {
				const bool noQueueUpToEnter = pBuildingTypeExt->NoQueueUpToEnter
					.Get(FakeRulesClass::Instance->NoQueueUpToEnter_Buildings
					.Get(FakeRulesClass::Instance->NoQueueUpToEnter)
					);

				if (noQueueUpToEnter)
				{
					const auto whatIam = pThis->WhatAmI();
					const bool canEnter = 
						(whatIam == AbstractType::Infantry  && pBuilding->Type->InfantryAbsorb) || 
						(whatIam == AbstractType::Unit && pBuilding->Type->UnitAbsorb) ;

					if (canEnter) { pThis->VoiceEnter(); break; }
				}
			}
		}

		auto& specialAttackVoice = pType->VoiceSpecialAttack;
		if (specialAttackVoice.Count > 0) {
			pThis->QueueVoice(ScenarioClass::Instance->Random.RandomFromMax(specialAttackVoice.Count));
		}

		break;
	}
	default:
	{
		auto& specialAttackVoice = pType->VoiceSpecialAttack;
		if (specialAttackVoice.Count > 0) {
			pThis->QueueVoice(ScenarioClass::Instance->Random.RandomFromMax(specialAttackVoice.Count));
		}

		break;
	}
	}

	return 0x6FFDA5;
}