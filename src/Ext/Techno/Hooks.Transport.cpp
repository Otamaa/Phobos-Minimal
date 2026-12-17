#include "Body.h"
#include <Ext/TechnoType/Body.h>

#include <InfantryClass.h>

#include <Ext/House/Body.h>
#include <Ext/HouseType/Body.h>


#include <CaptureManagerClass.h>
#include <Locomotor/Cast.h>
#include <VoxClass.h>
#include <VocClass.h>
#include <Utilities/Macro.h>

#define SET_THREATEVALS(addr , techreg , name ,size , ret)\
ASMJIT_PATCH(addr, name, size) {\
GET(TechnoClass* , pThis , techreg);\
	return GET_TECHNOTYPEEXT(pThis->Transporter)->Passengers_SyncOwner.Get(FakeRulesClass::Instance->Passengers_SyncOwner) ?  ret : 0; }

SET_THREATEVALS(0x6F89F4, ESI, TechnoClass_EvaluateCell_ThreatEvals_OpenToppedOwner, 0x6, 0x6F8A0F)

ASMJIT_PATCH(0x71067B, TechnoClass_EnterTransport_ApplyChanges, 0x7)
{
	GET(TechnoClass*, pThis, ESI);
	GET(FootClass*, pPassenger, EDI);

	if (pPassenger)
	{
		auto const pTransTypeExt = GET_TECHNOTYPEEXT(pThis);
		auto pPassExt = TechnoExtContainer::Instance.Find(pPassenger);
		//auto const pPassTypeExt = TechnoTypeExtContainer::Instance.Find(pPassenger->GetTechnoType());

		if (pTransTypeExt->Passengers_SyncOwner.Get(FakeRulesClass::Instance->Passengers_SyncOwner) && pTransTypeExt->Passengers_SyncOwner_RevertOnExit.Get(FakeRulesClass::Instance->Passengers_SyncOwner_RevertOnExit))
			pPassExt->OriginalPassengerOwner = pPassenger->Owner;

		for (auto& pLaserTrail : pPassExt->LaserTrails)
		{
			pLaserTrail->Visible = false;
			pLaserTrail->LastLocation.clear();
		}

	}

	return 0;
}

#include <Ext/Foot/Body.h>

ASMJIT_PATCH(0x4DE722, FootClass_LeaveTransport, 0x6)
{
	GET(TechnoClass*, pThis, ESI);
	GET(FootClass*, pPassenger, EAX);

	if (pPassenger)
	{
		auto const pTransTypeExt = GET_TECHNOTYPEEXT(pThis);
		auto pPassExt = FootExtContainer::Instance.Find(pPassenger);
		//auto const pPassTypeExt = TechnoTypeExtContainer::Instance.Find(pPassenger->GetTechnoType());

		if (pTransTypeExt->Passengers_SyncOwner.Get(FakeRulesClass::Instance->Passengers_SyncOwner) && pTransTypeExt->Passengers_SyncOwner_RevertOnExit.Get(FakeRulesClass::Instance->Passengers_SyncOwner_RevertOnExit) &&
			pPassExt->OriginalPassengerOwner)
		{
			pPassExt->IsOwnerChangeFromRevertOnExit = true;
			pPassenger->SetOwningHouse(pPassExt->OriginalPassengerOwner, false);
			pPassExt->IsOwnerChangeFromRevertOnExit = false;
		}
	}

	return 0;
}

ASMJIT_PATCH(0x710552, TechnoClass_SetOpenTransportCargoTarget_ShareTarget, 0x6)
{
	enum { ReturnFromFunction = 0x71057F, Continue = 0x0 };

	GET(TechnoClass* const, pThis, ECX);
	GET_STACK(AbstractClass* const, pTarget, STACK_OFFSET(0x8, 0x4));

	const auto pTypeExt = GET_TECHNOTYPEEXT(pThis);
	return pTarget && !pTypeExt->OpenTopped_ShareTransportTarget.Get(FakeRulesClass::Instance->OpenTopped_ShareTransportTarget)
		? ReturnFromFunction : Continue;
}

#pragma region NoQueueUpToEnterAndUnload

// Use a square range because it doesn't seem necessary to calculate the circular range
static FORCEDINLINE bool IsCloseEnoughToEnter(UnitClass* pTransport, FootClass* pPassenger)
{
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pTransport->Type);
	const int boardDistance = pTypeExt->NoQueueUpToEnter_BoardDistance.Get(FakeRulesClass::Instance->NoQueueUpToEnter_BoardDistance);

	return (Math::abs(pPassenger->Location.X - pTransport->Location.X) < boardDistance
		&& Math::abs(pPassenger->Location.Y - pTransport->Location.Y) < boardDistance
		&& Math::abs(pPassenger->Location.Z - pTransport->Location.Z) < Unsorted::CellHeight);
}

// Rewrite from 0x73758A, replace send RadioCommand::QueryCanEnter
static FORCEDINLINE bool CanEnterNow(UnitClass* pTransport, FootClass* pPassenger)
{
	if (!pTransport->Owner->IsAlliedWith(pPassenger) || pTransport->IsBeingWarpedOut())
		return false;

	// Added to prevent unexpected enter action
	if (pTransport->OnBridge || pPassenger->Deactivated || pPassenger->IsUnderEMP())
		return false;

	if (pPassenger->IsMindControlled() || pPassenger->ParasiteEatingMe)
		return false;

	const auto pManager = pPassenger->CaptureManager;

	if (pManager && pManager->IsControllingSomething())
		return false;

	const auto pTransportType = pTransport->Type;

	// Added to fit with AmphibiousEnter
	if (pTransport->GetCell()->LandType == LandType::Water
		&& !TechnoTypeExtContainer::Instance.Find(pTransportType)->AmphibiousEnter.Get(FakeRulesClass::Instance->AmphibiousEnter))
		return false;

	const bool bySize = TechnoTypeExtContainer::Instance.Find(pTransportType)->Passengers_BySize;
	const int passengerSize = static_cast<int>(GET_TECHNOTYPE(pPassenger)->Size);

	if (passengerSize > static_cast<int>(pTransportType->SizeLimit))
		return false;

	const int maxSize = pTransportType->Passengers;
	const int predictSize = bySize ? (pTransport->Passengers.GetTotalSize() + passengerSize) : (pTransport->Passengers.NumPassengers + 1);
	const auto pLink = flag_cast_to<FootClass*>(pTransport->GetNthLink());
	const bool needCalculate = pLink && pLink != pPassenger && pLink->Destination == pTransport;

	// When the most important passenger is close, need to prevent overlap
	if (needCalculate)
	{
		auto pLinkType = GET_TECHNOTYPE(pLink);

		if (IsCloseEnoughToEnter(pTransport, pLink))
			return (predictSize <= (maxSize - (bySize ? static_cast<int>(pLinkType->Size) : 1)));

		if (predictSize > (maxSize - (bySize ? static_cast<int>(pLinkType->Size) : 1)))
		{
			pLink->QueueMission(Mission::None, false);
			pLink->SetDestination(nullptr, true);
			pLink->SendCommand(RadioCommand::NotifyUnlink, pTransport);
		}
	}

	return predictSize <= maxSize;
}

#include <PlanningTokenClass.h>

// Rewrite from 0x51A21B/0x73A6D1
static FORCEDINLINE void DoEnterNow(UnitClass* pTransport, FootClass* pPassenger)
{
	// Vanilla only for infantry, but why
	if (const auto pTag = pTransport->AttachedTag)
		pTag->RaiseEvent(TriggerEvent::EnteredBy, pPassenger, CellStruct::Empty);

	// Vanilla did not handle SpawnManager and SlaveManager, so I don't care about these here either
	pPassenger->SetArchiveTarget(nullptr);
	pPassenger->MissionAccumulateTime = 0;
	pPassenger->GattlingValue = 0;
	pPassenger->CurrentGattlingStage = 0;

	pPassenger->Limbo(); // Don't swap order casually
	pPassenger->OnBridge = false; // Don't swap order casually, important
	pPassenger->NextObject = nullptr; // Don't swap order casually, very important

	if (FakeRulesClass::Instance->Passengers_KeepPlanningNode) // will be reset in TechnoClass_EnterTransport if it's set to false
	{
		const auto pPlanningToken = pPassenger->PlanningToken;

		if (!pPlanningToken || pPlanningToken->PlanningNodes.Count <= 0)
			pPassenger->SetDestination(nullptr, true); // Added, to prevent passengers from return to board position when survive
	}

	//pPassenger->SetDestination(nullptr, true); // Added, to prevent passengers from return to board position when survive
	pPassenger->QueueUpToEnter = nullptr; // Added, to prevent passengers from wanting to get on after getting off
	pPassenger->FrozenStill = true; // Added, to prevent the vehicles from stacking together when unloading
	pPassenger->SetSpeedPercentage(0.0); // Added, to stop the passengers and let OpenTopped work normally

	const auto pPassengerType = GET_TECHNOTYPE(pPassenger);

	pTransport->AddPassenger(pPassenger); // Don't swap order casually, very very important
	pPassenger->Transporter = pTransport;

	if (pTransport->Type->OpenTopped)
		pTransport->EnteredOpenTopped(pPassenger);

	if (pPassengerType->OpenTopped)
		pPassenger->SetTargetForPassengers(nullptr);

	pPassenger->Undiscover();
	TechnoExtContainer::Instance.Find(pPassenger)->ResetLocomotor = true;
}

void TechnoExtData::Fastenteraction(FootClass* pThis) {
	if (const auto pDest = cast_to<UnitClass*>(pThis->CurrentMission == Mission::Enter ? pThis->GetNthLink() : pThis->QueueUpToEnter))
	{
		const auto pType = pDest->Type;

		if (pType->Passengers > 0 && TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToEnter.Get(FakeRulesClass::Instance->NoQueueUpToEnter))
		{
			if (IsCloseEnoughToEnter(pDest, pThis))
			{
				const auto absType = pThis->WhatAmI();

				if ((absType == AbstractType::Infantry || absType == AbstractType::Unit) && CanEnterNow(pDest, pThis))
					DoEnterNow(pDest, pThis);
			}
			else if (!pThis->Destination // Move to enter position, prevent other passengers from waiting for call and not moving early
				&& !pDest->OnBridge && !pDest->Destination)
			{
				auto cell = CellStruct::Empty;
				pThis->NearbyLocation(&cell, pDest);

				if (cell != CellStruct::Empty)
				{
					pThis->SetDestination(MapClass::Instance->GetCellAt(cell), true);
					pThis->QueueMission(Mission::Move, false);
					pThis->NextMission();
				}
			}
		}
	}
}


// Rewrite from 0x4835D5/0x74004B, replace check pThis->GetCell()->LandType != LandType::Water
static FORCEDINLINE bool CanUnloadNow(UnitClass* pTransport, FootClass* pPassenger)
{
	if (TechnoTypeExtContainer::Instance.Find(pTransport->Type)->AmphibiousUnload.Get(FakeRulesClass::Instance->AmphibiousUnload))
		return GroundType::Array[static_cast<int>(pTransport->GetCell()->LandType)]
		.Cost[static_cast<int>(GET_TECHNOTYPE(pPassenger)->SpeedType)] != 0.0;

	return pTransport->GetCell()->LandType != LandType::Water;
}

namespace TransportUnloadTemp
{
	bool ShouldPlaySound = false;
}

// Interrupted due to insufficient location or other reasons
ASMJIT_PATCH(0x73DC9C, UnitClass_Mission_Unload_NoQueueUpToUnloadBreak, 0xA)
{
	enum { SkipGameCode = 0x73E289 };

	GET(UnitClass* const, pThis, ESI);
	GET(FootClass* const, pPassenger, EDI);

	// Restore vanilla function
	pPassenger->Undiscover();

	// Clean up the unload space
	const bool alt = pThis->OnBridge;
	const auto pCell = pThis->GetCell();
	const auto coord = pCell->GetCoords();

	for (int i = 0; i < 8; ++i)
	{
		const auto pAdjCell = pCell->GetNeighbourCell(static_cast<FacingType>(i));
		const auto pTechno = pAdjCell->FindTechnoNearestTo(Point2D::Empty, alt, pThis);

		if (pTechno && pTechno->Owner->IsAlliedWith(pThis))
			pAdjCell->ScatterContent(coord, true, true, alt);
	}

	// Play the sound when interrupted
	if (TransportUnloadTemp::ShouldPlaySound) // Only when NoQueueUpToUnload enabled
	{
		TransportUnloadTemp::ShouldPlaySound = false;
		const auto pType = pThis->Type;

		if (TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToUnload.Get(FakeRulesClass::Instance->NoQueueUpToUnload))
			VocClass::PlayIndexAtPos(pType->LeaveTransportSound, pThis->Location, false);
	}

	return SkipGameCode;
}

// Within a single frame, cycle to get off the car
ASMJIT_PATCH(0x73DC1E, UnitClass_Mission_Unload_NoQueueUpToUnloadLoop, 0xA)
{
	enum { UnloadLoop = 0x73D8CB, UnloadReturn = 0x73E289, NoUnloadReturn = 0x73D8AA };

	GET(UnitClass* const, pThis, ESI);

	const auto pType = pThis->Type;
	const auto pPassenger = pThis->Passengers.GetFirstPassenger();

	if (TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToUnload.Get(FakeRulesClass::Instance->NoQueueUpToUnload))
	{
		if (!pPassenger || pThis->Passengers.NumPassengers <= pThis->NonPassengerCount)
		{
			// If unloading is required within one frame, the sound will only be played when the last passenger leaves
			VocClass::PlayIndexAtPos(pType->LeaveTransportSound, pThis->Location , false);
			TransportUnloadTemp::ShouldPlaySound = false;
			return UnloadReturn;
		}
		else if (!CanUnloadNow(pThis, pPassenger))
		{
			VocClass::PlayIndexAtPos(pType->LeaveTransportSound, pThis->Location, false);
			TransportUnloadTemp::ShouldPlaySound = false;
			pThis->MissionStatus = 0; // Retry
			return NoUnloadReturn;
		}

		TransportUnloadTemp::ShouldPlaySound = true;
		R->EBX(0); // Reset
		return UnloadLoop;
	}

	// PlayAtPos has already handled the situation where Sound is less than 0 internally, so unnecessary checks will be skipped
	VocClass::PlayIndexAtPos(pType->LeaveTransportSound, pThis->Location, false);

	if (!pPassenger || CanUnloadNow(pThis, pPassenger))
		return UnloadReturn;

	pThis->MissionStatus = 0; // Retry
	return NoUnloadReturn;
}

#pragma endregion

#pragma region TransportFix

ASMJIT_PATCH(0x51D45B, InfantryClass_Scatter_NoProcess, 0x6)
{
	enum { SkipGameCode = 0x51D47B };

	REF_STACK(const int, addr, STACK_OFFSET(0x50, 0));
	// Skip process in InfantryClass::UpdatePosition which can create invisible barrier
	return (addr == 0x51A4B5) ? SkipGameCode : 0;
}

ASMJIT_PATCH(0x4D92BF, FootClass_Mission_Enter_CheckLink, 0x5)
{
	enum { NextAction = 0x4D92ED, NotifyUnlink = 0x4D92CE, DoNothing = 0x4D946C };

	GET(UnitClass* const, pThis, ESI);
	GET(const RadioCommand, answer, EAX);
	// Restore vanilla check
	if (pThis->IsTethered || answer == RadioCommand::AnswerPositive)
		return NextAction;
	// The link should not be disconnected while the transporter is in motion (passengers waiting to enter),
	// as this will result in the first passenger not getting on board
	return answer == RadioCommand::RequestLoading ? DoNothing : NotifyUnlink;
}

ASMJIT_PATCH(0x70D842, FootClass_UpdateEnter_NoMoveToBridge, 0x5)
{
	enum { NoMove = 0x70D84F };

	GET(TechnoClass* const, pEnter, EDI);
	// If the transport vehicle is on the bridge, passengers should wait in place for the transport vehicle to arrive
	return pEnter->OnBridge && (pEnter->WhatAmI() == AbstractType::Unit && static_cast<UnitClass*>(pEnter)->Type->Passengers > 0) ? NoMove : 0;
}

ASMJIT_PATCH(0x70D910, FootClass_QueueEnter_NoMoveToBridge, 0x5)
{
	enum { NoMove = 0x70D977 };

	GET(TechnoClass* const, pEnter, EAX);
	// If the transport vehicle is on the bridge, passengers should wait in place for the transport vehicle to arrive
	return pEnter->OnBridge && (pEnter->WhatAmI() == AbstractType::Unit && static_cast<UnitClass*>(pEnter)->Type->Passengers > 0) ? NoMove : 0;
}

#pragma endregion

#pragma region AmphibiousEnterAndUnload

// Related fix
ASMJIT_PATCH(0x4B08EF, DriveLocomotionClass_Process_CheckUnload, 0x5)
{
	enum { SkipGameCode = 0x4B078C, ContinueProcess = 0x4B0903 };

	GET(ILocomotion* const, iloco, ESI);

	const auto pFoot = static_cast<LocomotionClass*>(iloco)->LinkedTo;

	if (pFoot->GetCurrentMission() != Mission::Unload)
		return ContinueProcess;

	return (GET_TECHNOTYPE(pFoot)->Passengers > 0
	&& pFoot->Passengers.GetFirstPassenger()) ? ContinueProcess : SkipGameCode;
}

ASMJIT_PATCH(0x69FFB6, ShipLocomotionClass_Process_CheckUnload, 0x5)
{
	enum { SkipGameCode = 0x69FE39, ContinueProcess = 0x69FFCA };

	GET(ILocomotion* const, iloco, ESI);

	const auto pFoot = static_cast<LocomotionClass*>(iloco)->LinkedTo;

	if (pFoot->GetCurrentMission() != Mission::Unload)
		return ContinueProcess;

	return (GET_TECHNOTYPE(pFoot)->Passengers > 0
	&& pFoot->Passengers.GetFirstPassenger()) ? ContinueProcess : SkipGameCode;
}

// Enter building
// BuildingClass_Receive_Message
DEFINE_JUMP(LJMP, 0x43C38D, 0x43C3FF); // Skip amphibious and naval check if no Ares

// Enter unit
ASMJIT_PATCH(0x73796B, UnitClass_ReceiveCommand_AmphibiousEnter, 0x7)
{
	enum { ContinueCheck = 0x737990, MoveToPassenger = 0x737974 };

	GET(UnitClass* const, pThis, ESI);

	if (pThis->OnBridge)
		return MoveToPassenger;

	if (TechnoTypeExtContainer::Instance.Find(pThis->Type)->AmphibiousEnter.Get(FakeRulesClass::Instance->AmphibiousEnter))
		return ContinueCheck;

	GET(CellClass* const, pCell, EBP);

	return (pCell->LandType != LandType::Water) ? ContinueCheck : MoveToPassenger;
}

// Unit unload
ASMJIT_PATCH(0x7400B5, UnitClass_MouseOverObject_AmphibiousUnload, 0x7)
{
	enum { ContinueCheck = 0x7400C6, CannotUnload = 0x7400BE };

	GET(CellClass* const, pCell, EBX);

	if (pCell->LandType == LandType::Water) // I don't know why WW made a reverse judgment here? Because of the coast/beach?
		return ContinueCheck;

	GET(UnitClass* const, pThis, ESI);

	return TechnoTypeExtContainer::Instance.Find(pThis->Type)->AmphibiousUnload.Get(FakeRulesClass::Instance->AmphibiousUnload) ? ContinueCheck : CannotUnload;
}

ASMJIT_PATCH(0x70107A, TechnoClass_CanDeploySlashUnload_AmphibiousUnload, 0x7)
{
	enum { ContinueCheck = 0x701087, CannotUnload = 0x700DCE };

	GET(CellClass* const, pCell, EBP);

	if (pCell->LandType != LandType::Water)
		return ContinueCheck;

	GET(UnitClass* const, pThis, ESI);

	return TechnoTypeExtContainer::Instance.Find(pThis->Type)->AmphibiousUnload.Get(FakeRulesClass::Instance->AmphibiousUnload) ? ContinueCheck : CannotUnload;
}

ASMJIT_PATCH(0x73D769, UnitClass_Mission_Unload_AmphibiousUnload, 0x7)
{
	enum { MoveToLand = 0x73D772, UnloadCheck = 0x73D7E4 };

	GET(UnitClass* const, pThis, ESI);

	const auto pPassenger = pThis->Passengers.GetFirstPassenger();

	return (!pPassenger || CanUnloadNow(pThis, pPassenger)) ? UnloadCheck : MoveToLand;
}

ASMJIT_PATCH(0x73D7AB, UnitClass_Mission_Unload_FindUnloadPosition, 0x5)
{
	GET(UnitClass* const, pThis, ESI);

	if (TechnoTypeExtContainer::Instance.Find(pThis->Type)->AmphibiousUnload.Get(FakeRulesClass::Instance->AmphibiousUnload))
	{
		if (const auto pPassenger = pThis->Passengers.GetFirstPassenger())
		{
			REF_STACK(SpeedType, speedType, STACK_OFFSET(0xBC, -0xB4));
			REF_STACK(MovementZone, movementZone, STACK_OFFSET(0xBC, -0xAC));

			const auto pType = pPassenger->GetTechnoType();
			speedType = pType->SpeedType; // Replace hard code SpeedType::Wheel
			movementZone = pType->MovementZone; // Replace hard code MovementZone::Normal
		}
	}

	return 0;
}

ASMJIT_PATCH(0x73D7B7, UnitClass_Mission_Unload_CheckInvalidCell, 0x6)
{
	enum { CannotUnload = 0x73D87F };

	GET(const CellStruct, cell, EAX);

	return cell != CellStruct::Empty ? 0 : CannotUnload;
}

ASMJIT_PATCH(0x740C9C, UnitClass_GetUnloadDirection_CheckUnloadPosition, 0x7)
{
	GET(UnitClass* const, pThis, EDI);

	if (TechnoTypeExtContainer::Instance.Find(pThis->Type)->AmphibiousUnload.Get(FakeRulesClass::Instance->AmphibiousUnload))
	{
		if (const auto pPassenger = pThis->Passengers.GetFirstPassenger())
		{
			GET(const int, speedType, EDX);
			R->EDX(speedType + static_cast<int>(GET_TECHNOTYPE(pPassenger)->SpeedType)); // Replace hard code SpeedType::Foot
		}
	}

	return 0;
}

ASMJIT_PATCH(0x73DAD8, UnitClass_Mission_Unload_PassengerLeavePosition, 0x5)
{
	GET(UnitClass* const, pThis, ESI);

	if (TechnoTypeExtContainer::Instance.Find(pThis->Type)->AmphibiousUnload.Get(FakeRulesClass::Instance->AmphibiousUnload))
	{
		GET(FootClass* const, pPassenger, EDI);
		REF_STACK(MovementZone, movementZone, STACK_OFFSET(0xBC, -0xAC));
		movementZone = GET_TECHNOTYPE(pPassenger)->MovementZone; // Replace hard code MovementZone::Normal
	}

	return 0;
}

#pragma endregion


#pragma region BuildingEnterExtension
#include <Ext/BuildingType/Body.h>

ASMJIT_PATCH(0x51EE36, InfantryClass_MouseOverObject_NoQueueUpToEnter, 0x5)
{
	GET(ObjectClass*, pObject, ESI);
	enum { NewAction = 0x51EE3B };

	if (auto pBuilding = cast_to<BuildingClass*, false>(pObject))
	{
		const auto pType = pBuilding->Type;

		if (TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToEnter.Get(
			FakeRulesClass::Instance->NoQueueUpToEnter_Buildings.Get(FakeRulesClass::Instance->NoQueueUpToEnter)))
		{
			if (pType->Passengers > 0)
			{
				R->EBP(Action::Repair);
				return NewAction;
			}

			if (const auto pTunnel = BuildingTypeExtContainer::Instance.Find(pType)->TunnelType)
			{
				R->EBP(Action::Repair);
				return NewAction;
			}
		}
	}

	return 0;
}

ASMJIT_PATCH(0x740375, UnitClass_MouseOverObject_NoQueueUpToEnter, 0x5)
{
	GET(ObjectClass*, pObject, EDI);
	enum { NewAction = 0x74037A };

	if (pObject->WhatAmI() == AbstractType::Building)
	{
		const auto pType = static_cast<BuildingClass*>(pObject)->Type;

		if (TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToEnter.Get(
			FakeRulesClass::Instance->NoQueueUpToEnter_Buildings.Get(FakeRulesClass::Instance->NoQueueUpToEnter)))
		{
			if (pType->Passengers > 0)
			{
				R->EBP(Action::Repair);
				return NewAction;
			}

			if (const auto pTunnel = BuildingTypeExtContainer::Instance.Find(pType)->TunnelType)
			{
				R->EBP(Action::Repair);
				return NewAction;
			}
		}
	}

	return 0;
}

ASMJIT_PATCH(0x73F63F, UnitClass_IsCellOccupied_NoQueueUpToEnter, 0x6)
{
	GET(BuildingClass*, pThis, ESI);
	enum { SkipGameCode = 0x73F64F };

	const auto pType = pThis->Type;

	if (TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToEnter.Get(
		FakeRulesClass::Instance->NoQueueUpToEnter_Buildings.Get(FakeRulesClass::Instance->NoQueueUpToEnter)))
	{
		if (pType->UnitAbsorb && pType->Passengers > 0)
			return SkipGameCode;

		if (const auto pTunnel = BuildingTypeExtContainer::Instance.Find(pType)->TunnelType)
			return SkipGameCode;
	}

	return 0;
}

ASMJIT_PATCH(0x4DFC83, FootClass_EnterBioReactor_NoQueueUpToUnload, 0x6)
{
	GET(FootClass*, pThis, ESI);
	GET(BuildingClass*, pBuilding, EDI);
	enum { SkipGameCode = 0x4DFC91 };

	const Mission mission = TechnoTypeExtContainer::Instance.Find(pBuilding->Type)->NoQueueUpToEnter.Get(
		FakeRulesClass::Instance->NoQueueUpToEnter_Buildings.Get(FakeRulesClass::Instance->NoQueueUpToEnter))
		? Mission::Eaten : Mission::Enter;

	pThis->QueueMission(mission, true);
	return SkipGameCode;
}

ASMJIT_PATCH(0x44DCB1, BuildingClass_Mission_Unload_NoQueueUpToUnload, 0x7)
{
	GET(BuildingClass*, pThis, EBP);

	if (TechnoTypeExtContainer::Instance.Find(pThis->Type)->NoQueueUpToUnload.Get(
		FakeRulesClass::Instance->NoQueueUpToUnload_Buildings.Get(FakeRulesClass::Instance->NoQueueUpToUnload)))
	{
		R->EAX(0);
	}

	return 0;
}

ASMJIT_PATCH(0x519776, InfantryClass_UpdatePosition_NoQueueUpToEnter, 0x5)
{
	GET(InfantryClass*, pThis, ESI);
	GET(BuildingClass*, pBuilding, EBX);

	enum { EnterBuilding = 0x51A2AD, CannotEnter = 0x51A488 };

	const auto pType = pBuilding->Type;

	if (TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToEnter.Get(
		FakeRulesClass::Instance->NoQueueUpToEnter_Buildings.Get(FakeRulesClass::Instance->NoQueueUpToEnter)))
	{
		if (BuildingTypeExtContainer::Instance.Find(pType)->TunnelType || pType->Passengers > 0)
		{
			if (pThis->SendCommand(RadioCommand::QueryCanEnter, pBuilding) == RadioCommand::AnswerPositive)
			{
				if (const auto pTag = pBuilding->AttachedTag)
					pTag->RaiseEvent(TriggerEvent::EnteredBy, pThis, CellStruct::Empty);

				R->EBP(0);
				R->EDI(pBuilding);
				return EnterBuilding;
			}

			R->EBP(0);
			return CannotEnter;

		}
	}

	return 0;
}

ASMJIT_PATCH(0x4D9510, FootClass_SetDestination_OpenToppedFireWhileMoving, 0x6)
{
	GET(FootClass*, pThis, EBP);
	GET(void*, moving, ESI);

	if (!moving)
		return 0;

	auto pUnit = cast_to<UnitClass*, false>(pThis);

	if (!pUnit)
		return 0;

	auto pType = pUnit->Type;

	if (pType->OpenTopped && pUnit->Passengers.NumPassengers > 0)
	{
		const bool fireWhileMoving = TechnoTypeExtContainer::Instance.Find(pType)->OpenTopped_FireWhileMoving.Get(FakeRulesClass::Instance->OpenTopped_FireWhileMoving);
		auto pPassenger = pUnit->Passengers.GetFirstPassenger();

		while (pPassenger)
		{
			const bool canFire = fireWhileMoving && GET_TECHNOTYPEEXT(pPassenger)->OpenTransport_FireWhileMoving.Get(FakeRulesClass::Instance->OpenTransport_FireWhileMoving);

			// Technically these 2 can't exist in the same time, but just in case
			if (auto const pLocoTarget = pPassenger->LocomotorTarget)
			{
				if (!canFire)
				{
					pPassenger->ReleaseLocomotor(true);
				}
				else if (auto const pWeapon = pPassenger->GetWeapon(pPassenger->SelectWeapon(pLocoTarget))->WeaponType)
				{
					if (pWeapon->Warhead->IsLocomotor && !pWeapon->FireWhileMoving)
						pPassenger->ReleaseLocomotor(true);
				}
			}

			if (auto const pTemporal = pPassenger->TemporalImUsing)
			{
				if (auto const pTarget = pTemporal->Target)
				{
					if (!canFire)
					{
						pTemporal->LetGo();
					}
					else if (auto const pWeapon = pPassenger->GetWeapon(pPassenger->SelectWeapon(pTarget))->WeaponType)
					{
						if (pWeapon->Warhead->Temporal && !pWeapon->FireWhileMoving)
							pTemporal->LetGo();
					}
				}
			}

			pPassenger = flag_cast_to<FootClass*>(pPassenger->NextObject);
		}
	}

	return 0;
}

ASMJIT_PATCH(0x739FA2, UnitClass_UpdatePosition_NoQueueUpToEnter, 0x5)
{
	GET(UnitClass*, pThis, EBP);
	GET(BuildingClass*, pBuilding, EBX);

	enum { EnterBuilding = 0x73A28A, CannotEnter = 0x73A796, SkipGameCode = 0x73A315 };

	const auto pType = pBuilding->Type;
	if (TechnoTypeExtContainer::Instance.Find(pType)->NoQueueUpToEnter.Get(
		FakeRulesClass::Instance->NoQueueUpToEnter_Buildings.Get(FakeRulesClass::Instance->NoQueueUpToEnter)))
	{
		if (BuildingTypeExtContainer::Instance.Find(pType)->TunnelType || pType->Passengers > 0)
		{
			if (pThis->SendCommand(RadioCommand::QueryCanEnter, pBuilding) == RadioCommand::AnswerPositive)
			{
				if (const auto pTag = pBuilding->AttachedTag)
					pTag->RaiseEvent(TriggerEvent::EnteredBy, pThis, CellStruct::Empty);

				// This might fix a bug where hover vehicles enter tunnels.
				FootExtContainer::Instance.Find(pThis)->ResetLocomotor = true;

				if (BuildingTypeExtContainer::Instance.Find(pType)->TunnelType)
				{
					const auto pTunnelData = HouseExtData::GetTunnelVector(pBuilding->Type, pBuilding->Owner);
					if (!pTunnelData)
						return CannotEnter;

					HouseExtData::EnterTunnel(&pTunnelData->Vector, pBuilding, pThis);
					return SkipGameCode;
				}

				return EnterBuilding;
			}

			return CannotEnter;
		}
	}

	return 0;
}

#pragma endregion
