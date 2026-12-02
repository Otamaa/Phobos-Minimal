#include "Body.h"

#include <unordered_map>

#include <Ext/Aircraft/Body.h>
#include <Ext/Techno/Body.h>
#include <Ext/Building/Body.h>
#include <Ext/BuildingType/Body.h>
#include <Ext/SWType/Body.h>
#include <Ext/Event/Body.h>
#include <Ext/Team/Body.h>
#include <Ext/InfantryType/Body.h>
#include <Ext/Scenario/Body.h>
#include <Ext/Super/Body.h>
#include <Ext/HouseType/Body.h>

#include <Utilities/Cast.h>
#include <Utilities/Macro.h>
#include <Utilities/Patch.h>

#include <BeaconClass.h>
#include <BeaconManagerClass.h>
#include <VocClass.h>
#include <VoxClass.h>

ASMJIT_PATCH(0x4FD95F, HouseClass_CheckFireSale_LimboID, 0x6)
{
	GET(BuildingClass*, pBld, EAX);
	return BuildingExtContainer::Instance.Find(pBld)->LimboID >= 0 ? 0x4FD983 : 0x0;
}

ASMJIT_PATCH(0x4FD203, HouseClass_RecalcCenter_Optimize, 0x6)
{
	GET(BuildingClass*, pBld, ESI);
	LEA_STACK(CoordStruct*, pBuffer_2, 0x38);
	LEA_STACK(CoordStruct*, pBuffer, 0x2C);

	const auto coord = pBld->GetCoords();
	*pBuffer = coord;
	*pBuffer_2 = coord;
	R->EBP(R->EBP<int>() + coord.X);
	R->EBX(R->EBX<int>() + coord.Y);
	R->EAX(R->Stack<int>(0x18));
	return 0x4FD228;
}

//ASMJIT_PATCH(0x4FA5B8, HouseClass_BeginProduction_CompareType, 0x8)
//{
//	GET(TechnoClass*, pObject, ECX);
//	GET(TechnoTypeClass*, pTypeCompare, EBP);
//
//	return pObject->GetTechnoType() == pTypeCompare || GET_TECHNOTYPE(pObject) == pTypeCompare ?
//		0x4FA5C4 : 0x4FA5C8;
//}

ASMJIT_PATCH(0x4FAB4D, HouseClass_AbandonProduction_GetObjectType, 0x8)
{
	GET(TechnoClass*, pObject, ECX);

	// use cached type instead of `->GetTechnoType()` the pointer was changed !
	R->EAX(GET_TECHNOTYPE(pObject));
	return R->Origin() + 0x8;
}

//HouseClass_Calc_Cost_Mult_Disable
DEFINE_JUMP(LJMP, 0x50BF60, 0x50C04A)// Disable CalcCost mult

ASMJIT_PATCH(0x4FF9C9, HouseClass_ExcludeFromMultipleFactoryBonus, 0x6)
{
	GET(FakeBuildingClass*, pBuilding, ESI);
	GET(FakeHouseClass*, pThis, EDI);
	GET(bool, isNaval, ECX);

	if (pBuilding->_GetTypeExtData()->ExcludeFromMultipleFactoryBonus) {
		pThis->_GetExtData()->UpdateNonMFBFactoryCounts(pBuilding->Type->Factory, R->Origin()
			== 0x4FF9C9, isNaval);
	}

	return 0;
}ASMJIT_PATCH_AGAIN(0x4FFA99, HouseClass_ExcludeFromMultipleFactoryBonus, 0x6)

// Gets the superweapons used by AI for Chronoshift script actions.
void TeamExtData::GetAIChronoshiftSupers(HouseClass* pThis, SuperClass*& pSuperCSphere, SuperClass*& pSuperCWarp)
{
	//Bypass the avaible checking entirely
	int idxCS = FakeRulesClass::Instance()->AIChronoSphereSW;
	int idxCW = FakeRulesClass::Instance()->AIChronoWarpSW;

	if (idxCS >= 0)
	{
		pSuperCSphere = pThis->Supers[idxCS];

		if (idxCW < 0)
		{
			auto const pSWTypeExt = SWTypeExtContainer::Instance.Find(pSuperCSphere->Type);
			int idxWarp = SuperWeaponTypeClass::FindIndexById(pSWTypeExt->SW_PostDependent);

			if (idxWarp >= 0)
				pSuperCWarp = pThis->Supers.Items[idxWarp];
		}
	}

	if (idxCW >= 0)
		pSuperCWarp = pThis->Supers[idxCW];

	if (pSuperCSphere && pSuperCWarp)
		return;

	for (auto const pSuper : pThis->Supers)
	{
		if (!SWTypeExtData::IsAvailable(pThis, pSuper))
			continue;

		if (pSuper->Type->Type == SuperWeaponType::ChronoSphere)
			pSuperCSphere = pSuper;

		if (pSuper->Type->Type == SuperWeaponType::ChronoWarp)
			pSuperCWarp = pSuper;
	}
}

ASMJIT_PATCH(0x65E997, HouseClass_SendAirstrike_PlaceAircraft, 0x6)
{
	enum { SkipGameCode = 0x65E9EE, SkipGameCodeNoSuccess = 0x65EA8B };

	GET(AircraftClass*, pAircraft, ESI);
	GET(CellStruct, edgeCell, EDI);

	const bool result = AircraftExtData::PlaceReinforcementAircraft(pAircraft, edgeCell);

	return result ? SkipGameCode : SkipGameCodeNoSuccess;
}

ASMJIT_PATCH(0x65E881, HouseClass_SendAirstrike_PickEdgeCell, 0x5)
{
	enum { SkipGameCode = 0x65E8A0 };

	GET(AircraftTypeClass* const, pAircraftType, EBP);
	GET(Edge const, edge, EAX);
	GET_STACK(AbstractClass* const, navCom, STACK_OFFSET(0x38, 0x10));
	GET_STACK(AbstractClass* const, tarCom, STACK_OFFSET(0x38, 0xC));
	REF_STACK(CellStruct, edgeCell, STACK_OFFSET(0x38, -0x1C));

	const auto pTarget = tarCom ? tarCom : navCom;
	const auto targetCell = pTarget ? CellClass::Coord2Cell(pTarget->GetCoords()) : CellStruct::Empty;
	edgeCell = AircraftExtData::PickEdgeCellForPlane(pAircraftType, targetCell, edge);

	R->EAX(&edgeCell);
	return SkipGameCode;
}

ASMJIT_PATCH(0x65E73A, HouseClass_SendParadrop_PlaceAircraft, 0x5)
{
	enum { SkipGameCode = 0x65E79B, SkipGameCodeNoSuccess = 0x65E82C };

	GET(AircraftClass* const, pAircraft, ESI);
	GET(CellStruct, edgeCell, EDI);

	const bool result = AircraftExtData::PlaceReinforcementAircraft(pAircraft, edgeCell);

	return result ? SkipGameCode : SkipGameCodeNoSuccess;
}

#pragma region LimboTracking

ASMJIT_PATCH(0x6F6BC9, TechnoClass_Limbo_AddTracking, 0x6)
{
	GET(TechnoClass* const, pThis, ESI);

	if(pThis->IsAlive){
		HouseExtContainer::Instance.LimboTechno.push_back_unique(pThis);
	}

	return 0;
}

ASMJIT_PATCH(0x6F6D85, TechnoClass_Unlimbo_RemoveTracking, 0x6)
{
	GET(TechnoClass* const, pThis, ESI);
	HouseExtContainer::Instance.LimboTechno.remove(pThis);
	return 0;
}

HouseClass* OldOwner = nullptr;

ASMJIT_PATCH(0x70173B , TechnoClass_SetOwningHouse_AfterHouseWasSet, 0x5)
{
	GET(TechnoClass*, pThis, ESI);
	auto pNewOwner= pThis->Owner;

	if(OldOwner){
		bool IgnoreRevertOnExit = false;
		bool I_am_human = false;
		bool humanAndComputer = false;
		bool hasTransporter = false;

		if(auto pMe = flag_cast_to<FootClass*, false>(pThis))
		{
			const auto pTypeExt = GET_TECHNOTYPEEXT(pMe);
			auto pExt = TechnoExtContainer::Instance.Find(pMe);

			if (pTypeExt->Death_Method != KillMethod::None ||
				pExt->AE.flags.Has(AEFlag::HasOwnerChangeDiscardables) || pTypeExt->Convert_HumanToComputer.Get() || pTypeExt->Convert_ComputerToHuman.Get())
			{
				IgnoreRevertOnExit = pMe ? FootExtContainer::Instance.Find(pMe)->IsOwnerChangeFromRevertOnExit : false;
				I_am_human = pThis->Owner->IsControlledByHuman();
				humanAndComputer = I_am_human != pNewOwner->IsControlledByHuman();
				hasTransporter = pThis->Transporter;
			}
			bool You_are_human = pNewOwner->IsControlledByHuman();
			TechnoTypeClass* pConvertTo = (I_am_human && !You_are_human) ? pTypeExt->Convert_HumanToComputer.Get() :
				(!I_am_human && You_are_human) ? pTypeExt->Convert_ComputerToHuman.Get() : nullptr;

			if (!pConvertTo) {
				auto& map = pTypeExt->Convert_ToHouseOrCountry;
				for(auto it = map.begin(); it != map.end(); ++it) {
					if(it->first == pNewOwner->Type ||
					 	it->first == SideClass::Array->Items[pNewOwner->Type->SideIndex]){
						 pConvertTo = it->second;
						 break;
					}
				}
			}

			if (pConvertTo)
				TechnoExtData::ConvertToType(pMe, pConvertTo,true , false);
		}

		if (FakeRulesClass::Instance()->ExtendedBuildingPlacing
			&& pThis->WhatAmI() == AbstractType::Unit
			&& ((UnitClass*)pThis)->Type->DeploysInto)
		{
			HouseExtContainer::Instance.Find(OldOwner)->OwnedDeployingUnits.remove((UnitClass*)pThis);
		}

		OldOwner = nullptr;
	}

	if (GET_TECHNOTYPEEXT(pThis)->Passengers_SyncOwner.Get(FakeRulesClass::Instance->Passengers_SyncOwner) && pThis->Passengers.NumPassengers > 0)
	{
		for (NextObject j(pThis->Passengers.GetFirstPassenger());
			j && ((*j)->AbstractFlags & AbstractFlags::Foot);
			++j)
		{
			((FootClass*)(*j))->SetOwningHouse(pNewOwner, false);

		}
	}

	return 0x0;
}

ASMJIT_PATCH(0x7015EB, TechnoClass_SetOwningHouse_UpdateTracking, 0x7)
{
	GET(TechnoClass* const, pThis, ESI);
	GET(HouseClass* const, pNewOwner, EBP);

	auto const pType = GET_TECHNOTYPE(pThis);
	auto pOldOwnerExt = HouseExtContainer::Instance.Find(pThis->Owner);
	auto pNewOwnerExt = HouseExtContainer::Instance.Find(pNewOwner);
	auto pExt = TechnoExtContainer::Instance.Find(pThis);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
	const auto pFoot = flag_cast_to<FootClass*>(pThis);
	bool IgnoreRevertOnExit = false;
	bool I_am_human = false;
	bool humanAndComputer = false;
	bool hasTransporter = false;

	if (pTypeExt->Death_Method != KillMethod::None
		|| pExt->AE.flags.Has(AEFlag::HasOwnerChangeDiscardables)
		|| pTypeExt->Convert_HumanToComputer.Get()
		|| pTypeExt->Convert_ComputerToHuman.Get()) {
		IgnoreRevertOnExit = pFoot ? FootExtContainer::Instance.Find(pFoot)->IsOwnerChangeFromRevertOnExit : false;
		I_am_human = pThis->Owner->IsControlledByHuman();
		humanAndComputer = I_am_human != pNewOwner->IsControlledByHuman();
		hasTransporter = pThis->Transporter;
	}

	if (pTypeExt->Death_Method != KillMethod::None) {

		const bool humanToComputer = pTypeExt->AutoDeath_OnOwnerChange_HumanToComputer.Get(pTypeExt->AutoDeath_OnOwnerChange);
		const bool computerToHuman = pTypeExt->AutoDeath_OnOwnerChange_ComputerToHuman.Get(pTypeExt->AutoDeath_OnOwnerChange);

		if (pTypeExt->AutoDeath_OnOwnerChange_IgnoreRevertOnExit.Get(FakeRulesClass::Instance->AutoDeath_OnOwnerChange_IgnoreRevertOnExit) && IgnoreRevertOnExit) {
			pExt->ShouldBeDead = true;//kill this next update frame;
		}else if (humanToComputer && computerToHuman) {
				pExt->ShouldBeDead = true;//kill this next update frame;
		} else if (humanToComputer || computerToHuman) {

			if (I_am_human != pNewOwner->IsControlledByHuman()) {
				if ((I_am_human && humanToComputer) || (!I_am_human && computerToHuman)) {
					pExt->ShouldBeDead = true;//kill this next update frame;
				}
			}
		}

			if (pExt->ShouldBeDead && pThis->Transporter
			&& !IgnoreRevertOnExit
			&& !pTypeExt->AutoDeath_AllowLimboed.Get(FakeRulesClass::Instance->AutoDeath_AllowLimboed))
				pExt->ShouldBeDead = false; //oooor nevermind i guess
	}

	if (!pNewOwner->Type->MultiplayPassive &&  pThis->WhatAmI() != BuildingClass::AbsID && TechnoTypeExtContainer::Instance.Find(pType)->IsGenericPrerequisite())
	{
		pThis->Owner->RecheckTechTree = true;
		pNewOwner->RecheckTechTree = true;
	}

	if (pTypeExt->Harvester_Counted && !HouseClass::IsCurrentPlayerObserver())
	{
		auto& vec = pOldOwnerExt->OwnedCountedHarvesters;
		vec.erase(pThis);

		pNewOwnerExt->OwnedCountedHarvesters.emplace(pThis);
	}


	if (pType->DeploysInto)
	{
		auto& vec = pOldOwnerExt->OwnedDeployingUnits;
		const auto it = std::ranges::find(vec, static_cast<UnitClass*>(pThis));

		if (it != vec.end()) {
			vec.erase(it);
			pNewOwnerExt->OwnedDeployingUnits.push_back(static_cast<UnitClass*>(pThis));
		}
	}

	//this kind a dangerous
	//const KillMethod nMethod = pTypeExt->Death_Method.Get();
	//if (pTypeExt->Death_IfChangeOwnership && nMethod != KillMethod::None) {
	//	TechnoExtData::KillSelf(pThis, nMethod, pTypeExt->AutoDeath_VanishAnimation);
	//}
	if (FakeRulesClass::Instance()->ExtendedBuildingPlacing && pThis->WhatAmI() == AbstractType::Unit && pType->DeploysInto)
	{
		pOldOwnerExt->OwnedDeployingUnits.remove((UnitClass*)pThis);
	}


	if (((InfantryTypeExtData*)pTypeExt)->IsHero)
	{
		const auto pOldOwner = pThis->Owner;

		if (pOldOwner->ControlledByCurrentPlayer())
		{
			if (!pNewOwner->ControlledByCurrentPlayer())
			{
				ScenarioExtData::Instance()->OwnedUniqueTechnos.remove(pThis);
			}
		}
		else if (pNewOwner->ControlledByCurrentPlayer())
		{
			ScenarioExtData::Instance()->OwnedUniqueTechnos.push_back_unique(pThis);
		}
	}

	SidebarClass::Instance->OnTechnoDestroyed(pThis);
	OldOwner = pThis->Owner;
	if (pExt->AE.flags.Has(AEFlag::HasOwnerChangeDiscardables))
	{
		for (const auto& attachEffect : pExt->PhobosAE)
		{
			const auto type = attachEffect->GetType();

			if ((type->DiscardOn & DiscardCondition::OwnerChange) != DiscardCondition::None)
			{
				const bool humanToComputer = type->DiscardOn_OwnerChange_HumanToComputer;
				const bool computerToHuman = type->DiscardOn_OwnerChange_ComputerToHuman;

				if (type->DiscardOn_OwnerChange_IgnoreRevertOnExit && IgnoreRevertOnExit)
				{
					attachEffect->ShouldBeDiscarded = false;
				}
				else if (humanToComputer && computerToHuman)
				{
					attachEffect->ShouldBeDiscarded = true;
				}
				else if (humanToComputer || computerToHuman)
				{
					if (humanAndComputer)
					{
						if ((I_am_human && humanToComputer) || (!I_am_human && computerToHuman))
							attachEffect->ShouldBeDiscarded = true;
					}
				}

				if (attachEffect->ShouldBeDiscarded && hasTransporter && !IgnoreRevertOnExit)
				{
					attachEffect->ShouldBeDiscarded = false;
				}
			}
		}
	}

	const auto pNewOwnerTypeExt = HouseTypeExtContainer::Instance.Find(pNewOwner->Type);

	if (pNewOwnerTypeExt->AttachEffects_AttachOnOwnerChange.Get(FakeRulesClass::Instance->AttachEffects_AttachOnOwnerChange))
		PhobosAttachEffectClass::Attach(pThis, pNewOwner, pThis, pThis, &pNewOwnerTypeExt->AttachEffects, false, true);

	return 0;
}

#pragma endregion

// I must not regroup my forces.
ASMJIT_PATCH(0x739920, UnitClass_TryToDeploy_DisableRegroupAtNewConYard, 0x6)
{
	enum { SkipRegroup = 0x73992B, DoNotSkipRegroup = 0 };

	if (!FakeRulesClass::Instance()->RegroupWhenMCVDeploy)
		return SkipRegroup;
	else
		return DoNotSkipRegroup;
}

ASMJIT_PATCH(0x4F9BFC, HouseClass_ClearForceEnemy, 0xA)	// HouseClass_MakeAlly
{
	GET(FakeHouseClass*, pThis, ESI);

	pThis->_GetExtData()->SetForceEnemy(-1);
	pThis->UpdateAngerNodes(0u,nullptr);
	return R->Origin() + 0xA;
}

ASMJIT_PATCH(0x536FA0, ToggleRepariModeCommandClass_Execute_PlayerAutoRepair, 0x7)
{
	if (Phobos::Config::TogglePowerInsteadOfRepair)
		SidebarClass::Instance->SetTogglePowerMode(-1);
	else if (!FakeRulesClass::Instance()->ExtendedPlayerRepair)
		SidebarClass::Instance->SetRepairMode(-1);
	else
		EventExt::TogglePlayerAutoRepair::Raise();

	return 0x536FAC;
}

ASMJIT_PATCH(0x6A78F6, SidebarClass_Update_ToggleRepair, 0x9)
{
	GET(SidebarClass* const, pThis, ESI);

	if (Phobos::Config::TogglePowerInsteadOfRepair)
		pThis->SetTogglePowerMode(-1);
	else if(!FakeRulesClass::Instance()->ExtendedPlayerRepair)
		pThis->SetRepairMode(-1);
	else
		EventExt::TogglePlayerAutoRepair::Raise();

	return 0x6A7A82;
}

ASMJIT_PATCH(0x6A7AE1, SidebarClass_Update_RepairButton, 0x6)
{
	GET(SidebarClass* const, pThis, ESI);
	enum { Continue = 0x6A7AFE, TurnOffButton = 0x6A7AF4 };

	auto pButton = &Make_Global<ShapeButtonClass>(0xB0B3A0);

	if (Phobos::Config::TogglePowerInsteadOfRepair)
		return !pThis->PowerToggleMode && pButton->IsOn ? TurnOffButton : Continue;

	if(!FakeRulesClass::Instance()->ExtendedPlayerRepair)
		return !pThis->RepairMode && pButton->IsOn ? TurnOffButton : Continue;

	return !HouseExtContainer::Instance.Find(HouseClass::CurrentPlayer())->PlayerAutoRepair && pButton->IsOn ? TurnOffButton : Continue;
}

//======================================================================================================================================

// ASMJIT_PATCH(0x450651, BuildingClass_UpdateRepairSell_PlayerAutoRepair, 0x8)
// {
// 	enum { ContinueChecks = 0x450659, CanNotAutoRepair = 0x450813 };
// 	GET(BuildingClass*, pThis, ESI);

// 	if(FakeRulesClass::Instance()->ExtendedPlayerRepair && pThis->Owner->IsControlledByHuman()){
// 		if (HouseExtContainer::Instance.Find(pThis->Owner)->PlayerAutoRepair) {
// 			return ContinueChecks;
// 		} else {

// 			if (pThis->IsBeingRepaired)
// 				pThis->SetRepairState(0);

// 			return CanNotAutoRepair;
// 		}
// 	}

// 	return pThis->Owner->IQLevel2 <= RulesClass::Instance->RepairSell ? CanNotAutoRepair : ContinueChecks ;

// }
// ASMJIT_PATCH(0x450821, BuildingClass_Repair_AI_Step, 0x5)// B
// {
// 	GET(FakeBuildingClass* const, pThis, ESI);
// 	R->EAX(int(pThis->_GetTypeExtData()->RepairRate.Get(RulesClass::Instance->RepairRate) * 900.0));
// 	return 0x450837;
// }

// ASMJIT_PATCH(0x4509B4, BuildingClass_UpdateRepair_Funds, 7)
// {
// 	GET(BuildingClass*, pThis, ESI);
// 	return !pThis->Owner->IsControlledByHuman() || FakeRulesClass::Instance()->RepairStopOnInsufficientFunds
// 		? 0x0 : 0x4509BB;
// }

//==========================================================================================================================================
ASMJIT_PATCH(0x50CA12, HouseClass_RecalcCenter_DeadTechno, 0xA)
{
	enum { NextLoop = 0x50CAB4, ContinueCheck = 0x0 };
	GET(FootClass*, pTechno, ESI);

	if (!pTechno->IsAlive || pTechno->InLimbo || pTechno->BunkerLinkedItem)
		return NextLoop;

	return ContinueCheck;
}

ASMJIT_PATCH(0x7084E9, HouseClass_BaseIsAttacked_StopRecuiting, 0x6)
{
	GET(UnitClass*, pCandidate, EBX);
	bool allow = true;

	if (pCandidate->IsTethered)
	{
		allow = false;
	}
	else if (auto pContact = pCandidate->GetRadioContact())
	{
		if (auto pBldC = cast_to<BuildingClass*, false>(pContact))
		{
			if (pBldC->Type->Bunker)
				allow = false;
		}
	}
	else if (auto pBld = pCandidate->GetCell()->GetBuilding())
	{
		if (pBld->Type->Bunker)
			allow = false;
	}

	return allow ? 0x0 : 0x708622;//continue
}

ASMJIT_PATCH(0x4F671D, HouseClass_CanAfforBase_MissingPointer, 0x5)
{
	GET(HouseClass*, pThis, ESI);
	GET(BuildingClass*, pBld, EAX);

	if (!pBld)
	{
		Debug::FatalErrorAndExit("Cannot Find BuildWeapons For [%s - %ls] , BuildWeapons Count %d\n", pThis->Type->ID, pThis->Type->UIName, RulesClass::Instance->BuildWeapons.Count);
	}

	return 0x0;
}

ASMJIT_PATCH(0x4FB63A, HouseClass_PlaceObject_EVA_UnitReady, 0x5)
{
	GET(TechnoClass* const, pProduct, ESI);
	VoxClass::PlayIndex(GET_TECHNOTYPEEXT(pProduct)->Eva_Complete.Get());
	return 0x4FB649;
}

ASMJIT_PATCH(0x4FB7CA, HouseClass_RegisterJustBuild_CreateSound_PlayerOnly, 0x6) //9
{
	enum { ReturnNoVoiceCreate = 0x4FB804, Continue = 0x0 };

	GET(HouseClass* const, pThis, EDI);
	GET(TechnoClass* const, pTechno, EBP);

	if (pTechno)
	{
		const auto pTechnoTypeExt = GET_TECHNOTYPEEXT(pTechno);

		if (pTechnoTypeExt->VoiceCreate >= 0)
		{

			if (!pTechnoTypeExt->VoiceCreate_Instant)
				pTechno->QueueVoice(pTechnoTypeExt->VoiceCreate);
			else
			{
				if (pThis->IsControlledByHuman() && !pThis->IsCurrentPlayerObserver())
					VocClass::SafeImmedietelyPlayAt(pTechnoTypeExt->VoiceCreate, &pTechno->Location);
			}
		}

		if (!pTechnoTypeExt->CreateSound_Enable.Get())
			return ReturnNoVoiceCreate;

		if (!EnumFunctions::IsPlayerTypeEligible((AffectPlayerType::Observer | AffectPlayerType::Player), HouseClass::CurrentPlayer()))
			return ReturnNoVoiceCreate;

		if (!EnumFunctions::CanTargetHouse(pTechnoTypeExt->CreateSound_afect.Get(FakeRulesClass::Instance()->CreateSound_PlayerOnly), pThis, HouseClass::CurrentPlayer()))
			return ReturnNoVoiceCreate;
	}

	return Continue;
}

#pragma region BeaconOrder

ASMJIT_PATCH(0x43131B, BeaconManagerClass_DeleteBeacon_RecordOrder, 0x5)
{
	GET(int, beaconIdx, EBX);
	GET(int, houseIdx, ECX);

	const auto pHouse = HouseClass::Array->at(houseIdx);
	const auto pExt = HouseExtContainer::Instance.Find(pHouse);

	const int oldValue = std::exchange(pExt->BeaconsPlacedOrder[beaconIdx],0);

	if (oldValue != 0) {
		for (int i = 0; i < 3; ++i) {
			if (i != beaconIdx && pExt->BeaconsPlacedOrder[i] > oldValue)
				--pExt->BeaconsPlacedOrder[i];
		}
	}

	return 0;
}

ASMJIT_PATCH(0x430C64, BeaconManagerClass_PlaceBeacon_RecordOrder, 0x5)
{
	GET(int, beaconIdx, EAX);
	GET(int, houseIdx, EBX);

	const auto pHouse = HouseClass::Array->at(houseIdx);
	const auto pExt = HouseExtContainer::Instance.Find(pHouse);

	pExt->BeaconsPlacedOrder[beaconIdx] = 
		std::max({ pExt->BeaconsPlacedOrder[0]
			, pExt->BeaconsPlacedOrder[1]
			, pExt->BeaconsPlacedOrder[2] 
			}) + 1;

	return 0;
}ASMJIT_PATCH_AGAIN(0x430E5D, BeaconManagerClass_PlaceBeacon_RecordOrder, 0x5)

ASMJIT_PATCH(0x4AC9B2, MouseClass_ToggleBeaconMode_AllUsed, 0x6)
{
	GET(bool, canPlace, EAX);

	if (canPlace)
		return 0x4AC9B8;

	const auto pHouse = HouseClass::CurrentPlayer();
	const auto pExt = HouseExtContainer::Instance.Find(pHouse);

	for (int i = 0; i < 3; ++i) {
		if (pExt->BeaconsPlacedOrder[i] == 1) {
			auto& pBeacon = BeaconManagerClass::Instance->Beacons[pHouse->ArrayIndex][i];
			// Select and delete beacon.
			// If you don't select the beacon, the game will not send the IPX packet.
			MapClass::UnselectAll();
			pBeacon->Bitfield |= 2;
			BeaconManagerClass::Instance->DeleteBeacon(-1, -1);
			break;
		}
	}

	return 0x4AC9B8;
}

#pragma endregion

// Hook into HouseClass::RegisterObjectGain_FromFactory (0x4FB6B0).
// Fires when a unit or building is delivered from a factory.
// At this point: EDI = HouseClass*, EBP = TechnoClass* (the object being delivered).
// We track the delivered type per sidebar tab so the "Build Last" commands can re-queue it.

ASMJIT_PATCH(0x4FB6C2, HouseClass_RegisterObjectGain_TrackLastBuiltTab, 0x7)
{
	GET(FakeHouseClass* const, pThis, EDI);
	GET(TechnoClass* const, pTechno, EBP);

	if (pThis != HouseClass::CurrentPlayer())
		return 0;

	auto const pType = pTechno->GetTechnoType();
	if (!pType)
		return 0;

	auto const absType = pType->WhatAmI();
	auto const isNaval = pType->Naval;

	auto buildCat = BuildCat::DontCare;
	if (absType == AbstractType::BuildingType)
		buildCat = static_cast<BuildingTypeClass const*>(pType)->BuildCat;

	int const tabIdx = SidebarClass::GetObjectTabIdx(absType, buildCat, isNaval);

	if (tabIdx >= 0 && tabIdx < 4) {

		auto const pExt = pThis->_GetExtData();
		pExt->LastBuilt[tabIdx].PerTab = pType->GetArrayIndex();
		pExt->LastBuilt[tabIdx].RTTIPerTab = absType;
		pExt->LastBuilt[tabIdx].IsNavalPerTab = isNaval;

		// Track per-subtype within tab 3 for dedicated rebuild commands.
		if (tabIdx == 3)
		{
			if (absType == AbstractType::AircraftType)
			{
				pExt->LastBuiltAircraftTypeIndex = pType->GetArrayIndex();
				pExt->LastBuiltAircraftRTTI = absType;
			}
			else if (isNaval)
			{
				pExt->LastBuiltNavalTypeIndex = pType->GetArrayIndex();
				pExt->LastBuiltNavalRTTI = absType;
			}
			else
			{
				pExt->LastBuiltVehicleTypeIndex = pType->GetArrayIndex();
				pExt->LastBuiltVehicleRTTI = absType;
			}
		}
	}

	return 0;
}

ASMJIT_PATCH(0x4F9286, HouseClass_Update_RecheckOwnerBitfield, 0x6)
{
	enum { SkipLoop = 0x4F92DD, StartLoop = 0x4F928C };

	GET(const int, buildingCount, EBP);

	R->EBX(0);

	if (!buildingCount)
		return SkipLoop;

	HouseExtData::RecheckOwnerBitfieldForCurrentPlayer();
	return StartLoop;
}

ASMJIT_PATCH(0x45033C, BuildingClass_AI_Factory_BuiltAt, 0x7)
{
	enum { ReturnFromFunction = 0x4503CA };

	GET(BuildingClass*, pFactoryBuilding, ESI);
	GET(TechnoTypeClass*, pTechnoType, EDI);

	return TechnoTypeExtData::CanBeBuiltAt
		(pTechnoType, pFactoryBuilding->Type) ? 
			0 : ReturnFromFunction;
}