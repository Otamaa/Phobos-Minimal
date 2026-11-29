#include "Body.h"

#include <Utilities/Macro.h>

#include <Locomotor/Cast.h>

#include <Ext/Anim/Body.h>
#include <Ext/UnitType/Body.h>
#include <Ext/WarheadType/Body.h>
#include <Ext/AnimType/Body.h>
#include <Ext/Cell/Body.h>

#include <RadarEventClass.h>
#include <SlaveManagerClass.h>
#include <GameModeOptionsClass.h>
#include <ScenarioClass.h>
#include <GameOptionsClass.h>
#include <VocClass.h>
#include <VoxClass.h>

UnitExtContainer UnitExtContainer::Instance;

UnitExtData::UnitExtData(UnitClass* pObj) : FootExtData(pObj)
{
	this->PreviousType = this->CreatedType = pObj->Type;
	this->Name = pObj->Type->ID;
	this->AbsType = UnitClass::AbsID;
	this->TypeExtData = UnitTypeExtContainer::Instance.Find(pObj->Type);
}

bool UnitExtContainer::HasDeployingAnim(TechnoTypeClass* pUnitType) {
	return pUnitType->DeployingAnim || !TechnoTypeExtContainer::Instance.Find(pUnitType)->DeployingAnims.empty();
}

bool UnitExtContainer::CheckDeployRestrictions(FootClass* pUnit, bool isDeploying)
{
	// Movement restrictions.
	if (isDeploying && pUnit->Locomotor->Is_Moving_Now())
		return true;

	FacingClass* currentDir = &pUnit->PrimaryFacing;
	bool isJumpjet = false;

	if (auto const pJJLoco = locomotion_cast<JumpjetLocomotionClass*>(pUnit->Locomotor))
	{
		// Jumpjet rotating is basically half a guarantee it is also moving and
		// may not be caught by the Is_Moving_Now() check.
		if (isDeploying && pJJLoco->Facing.Is_Rotating())
			return true;

		currentDir = &pJJLoco->Facing;
		isJumpjet = true;
	}

	// Facing restrictions.
	auto const pType = GET_TECHNOTYPE(pUnit);
	auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
	auto const defaultFacing = (FacingType)(RulesClass::Instance->DeployDir >> 5);
	auto const facing = pTypeExt->DeployDir.Get(defaultFacing);

	if (facing == FacingType::None || (!pTypeExt->DeployDir.isset() && !HasDeployingAnim(pType)))
		return false;

	if (facing != (FacingType)currentDir->Current().GetFacing<8>())
	{
		auto dir = DirStruct();
		dir.SetFacing<8>((size_t)facing);

		if (isDeploying)
		{
			static_cast<UnitClass*>(pUnit)->Deploying = true;

			if (isJumpjet)
				currentDir->Set_Desired(dir);

			pUnit->Locomotor->Do_Turn(dir);

			return true;
		}
		else
		{
			currentDir->Set_Desired(dir);
		}
	}

	return false;
}

void UnitExtContainer::CreateDeployingAnim(UnitClass* pUnit, bool isDeploying)
{
	if (!pUnit->DeployAnim)
	{
		auto const pType = pUnit->Type;
		auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
		const auto pAnimType = !pTypeExt->DeployingAnims.empty() ?
			GeneralUtils::GetItemForDirection<AnimTypeClass*>(pTypeExt->DeployingAnims, pUnit->PrimaryFacing.Current())
			: pUnit->Type->DeployingAnim;

		auto const pAnim = GameCreate<AnimClass>(pAnimType, pUnit->Location, 0, 1, 0x600, 0,
			!isDeploying && pTypeExt->DeployingAnim_ReverseForUndeploy);

		pUnit->DeployAnim = pAnim;
		pAnim->SetOwnerObject(pUnit);
		AnimExtData::SetAnimOwnerHouseKind(pAnim, pUnit->Owner, nullptr, pUnit, false, true);
		auto const pExt = UnitExtContainer::Instance.Find(pUnit);

		if (pTypeExt->DeployingAnim_UseUnitDrawer)
		{
			pAnim->LightConvert = pUnit->GetRemapColour();
			pAnim->IsBuildingAnim = true; // Hack to make it use tint in drawing code.
		}

		// Set deploy animation timer. Required to be independent from animation lifetime due
		// to processing order / pointer invalidation etc. adding additional delay - simply checking
		// if the animation is still there wouldn't work well as it'd lag one frame behind I believe.
		const int rate = pAnimType->Normalized ?
			GameOptionsClass::Instance->GetAnimSpeed(pAnimType->Rate) :
			pAnimType->Rate;

		auto& timer = pExt->SimpleDeployerAnimationTimer;

		if (pAnimType->Reverse || pAnim->Reverse)
			timer.Start(pAnim->Animation.Stage * rate);
		else
			timer.Start(pAnimType->End * rate);
	}
}

void FakeUnitClass::_Deploy()
{
	auto pThis = this;
	auto const pType = pThis->Type;

	if (!pType->IsSimpleDeployer)
		return;

	if (!pThis->Deployed)
	{
		if (!pThis->InAir && pType->DeployToLand && pThis->GetHeight() > 0)
			pThis->InAir = true;

		if (pThis->Deploying && pThis->DeployAnim)
		{
			auto const pExt = UnitExtContainer::Instance.Find(pThis);
			auto& timer = pExt->SimpleDeployerAnimationTimer;

			if (timer.Completed())
			{
				timer.Stop();
				pThis->Deployed = true;
				pThis->Deploying = false;
			}
		}
		else if (!pThis->InAir)
		{
			if (UnitExtContainer::CheckDeployRestrictions(pThis, true))
				return;

			if (UnitExtContainer::HasDeployingAnim(pType))
			{
				UnitExtContainer::CreateDeployingAnim(pThis, true);
				pThis->Deploying = true;
			}
			else
			{
				pThis->Deployed = true;
				pThis->Deploying = false; // DeployDir != -1 + no DeployingAnim case needs this reset here.
			}
		}
	}

	if (pThis->Deployed)
	{
		int maxAmmo = -1;

		auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pThis->Type);

		if (pTypeExt->Convert_Deploy)
			maxAmmo = pTypeExt->Convert_Deploy->Ammo;

		TechnoExtData::HandleOnDeployAmmoChange(pThis, maxAmmo);

		VocClass::SafeImmedietelyPlayAt(pType->DeploySound, pThis->Location);
	}
}

DEFINE_FUNCTION_JUMP(LJMP, 0x739AC0 , FakeUnitClass::_Deploy)

void FakeUnitClass::_UnDeploy()
{
	auto pThis = this;
	auto const pType = pThis->Type;

	if (!pType->IsSimpleDeployer)
		return;

	if (pThis->Deployed)
	{
		if (pThis->Undeploying && pThis->DeployAnim)
		{
			auto const pExt = UnitExtContainer::Instance.Find(pThis);
			auto& timer = pExt->SimpleDeployerAnimationTimer;

			if (timer.Completed())
			{
				timer.Stop();
				pThis->Deployed = false;
				pThis->Undeploying = false;
				auto cell = CellStruct::Empty;
				pThis->NearbyLocation(&cell, pThis);
				auto const pCell = MapClass::Instance->GetCellAt(cell);
				pThis->SetDestination(pCell, true);
			}
		}
		else
		{
			if (UnitExtContainer::HasDeployingAnim(pType))
			{
				UnitExtContainer::CreateDeployingAnim(pThis, false);
				pThis->Undeploying = true;
			}
			else
			{
				pThis->Deployed = false;
			}
		}

		if (pThis->IsDisguised())
			pThis->Disguised = false;

		if (!pThis->Deployed)
		{
			TechnoExtData::HandleOnDeployAmmoChange(pThis);

			VocClass::SafeImmedietelyPlayAt(pType->UndeploySound, pThis->Location);
		}
	}

}

DEFINE_FUNCTION_JUMP(LJMP, 0x739CD0, FakeUnitClass::_UnDeploy)

int FakeUnitClass::_Mission_AreaGuard()
{
	auto pTypeExt = this->_GetTypeExtData();
	auto nFrame = pTypeExt->Harvester_KickDelay.Get(RulesClass::Instance->SlaveMinerKickFrameDelay);

	if (this->SlaveManager
			&& !(nFrame < 0 || nFrame + this->CurrentMissionStartTime >= Unsorted::CurrentFrame())) {

		this->SlaveManager->Guard();
		return static_cast<int>((this->GetCurrentMissionControl()->Rate
				* 900) + ScenarioClass::Instance->Random(1, 5));

	} else {

		if (TechnoExtData::CannotMove(this, true)) {

			if (this->CanPassiveAcquireTargets() && this->TargetingTimer.Completed())
				this->TargetAndEstimateDamage(&this->Location, ThreatType::Range);

			int delay = 1;

			if (!this->Target) {
				this->UpdateIdleAction();
				delay = static_cast<int>(this->GetCurrentMissionControl()->Rate
					* 900) + ScenarioClass::Instance->Random(1, 5);
			}

			return delay;
		}
	}

	return FootClass::Mission_AreaGuard();
}

DEFINE_FUNCTION_JUMP(VTABLE , 0x7F5E90 , FakeUnitClass::_Mission_AreaGuard)
DEFINE_FUNCTION_JUMP(CALL , 0x744100, FakeUnitClass::_Mission_AreaGuard)

DamageState FakeUnitClass::_Take_Damage(int* damage, 
	int distance,
	WarheadTypeClass* warhead, 
	TechnoClass* source,
	bool ignoreDefenses,
	bool PreventsPassengerEscape,
	HouseClass* sourceHouse
	)
{
	DamageState _res = DamageState::Unaffected;
	if (this->DeathFrameCounter > 0) {
		return _res;
	}

	auto pWHExt = WarheadTypeExtContainer::Instance.Find(warhead);
	bool isPlayerControlled = this->Owner->ControlledByCurrentPlayer();
	bool selected = this->IsSelected && isPlayerControlled;

	if (!ignoreDefenses) {
		if (auto pBld = cast_to<BuildingClass*>(this->GetRadioContact())) {
			// #895584: ships not taking damage when repaired in a shipyard. bug
			// was that the logic that prevented units from being damaged when
			// exiting a war factory applied here, too. added the Naval check.
			if (pBld->Type->WeaponsFactory
				&& !pBld->Type->Naval
				&& MapClass::Instance->TryGetCellAt(this->Location)->GetBuilding() == pBld) {
				return _res;
			}
		}
	}

	_res = FakeFootClass::__Take_Damage(this, discard_t(), damage, distance, warhead, source, ignoreDefenses, PreventsPassengerEscape, sourceHouse);

	// Immediately release locomotor warhead's hold on a crashable unit if it dies while attacked by one.
	if (_res == DamageState::NowDead)
	{
		if (this->IsAttackedByLocomotor && this->Type->Crashable)
			this->IsAttackedByLocomotor = false;

		//this cause desync ?
		if (!this->Type->Voxel && this->Type->Strength > 0)
		{
			if (this->Type->MaxDeathCounter > 0
				&& !this->InLimbo
				&& !this->IsCrashing
				&& !this->IsSinking
				&& !this->TemporalTargetingMe
				&& !this->IsInAir()
				&& this->DeathFrameCounter <= 0
				)
			{

				this->Stun();
				const auto loco = this->Locomotor.GetInterfacePtr();

				if (loco->Is_Moving_Now())
					loco->Stop_Moving();

				this->DeathFrameCounter = 1;
			}
		}
	}

	if (_res != DamageState::PostMortem && this->DeathFrameCounter > 0) {
		return DamageState::PostMortem;
	}

	auto _CurCoord = this->GetCoords();
	auto _CurCell = CellClass::Coord2Cell(_CurCoord);
	auto pType = this->Type;
	auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(pType);
	const auto pExt = TechnoExtContainer::Instance.Find(this);

	if (_res != DamageState::PostMortem)
	{
		if (_res != DamageState::NowDead)
		{
			if (_res != DamageState::Unaffected)
			{

				if (this->Type->Harvester
					&& pWHExt->Malicious
					&& !pWHExt->Nonprovocative
					&& this->Owner == HouseClass::CurrentPlayer()
					&& !this->Owner->IsObserver())
				{
					if (RadarEventClass::Create(RadarEventType::HarvesterAttacked, _CurCell))
					{
						VoxClass::Play(GameStrings::EVA_OreMinerUnderAttack());
					}
				}

				if (!this->HaveAttackMoveTarget
					&& source
					&& source->IsAlive
					&& !source->IsSinking
					&& !source->IsCrashing
					&& !source->TemporalTargetingMe
					&& !this->IsTethered
					&& this->Owner->IsAlliedWith(source->Owner)
					&& isPlayerControlled) {

					if (this->ShouldCrushIt(source)) {
						this->SetDestination(source, true);
						this->QueueMission(Mission::Move, false);
						return _res;
					}

					if ((pType->Harvester || pType->Weeder)
						&& this->GetPipFillLevel() > 0
						&& this->GetHealthRatio() <= RulesClass::Instance->ConditionYellow)
					{
						TechnoClass* pDock = nullptr;
						for (int i = 0; i < pType->Dock.Count; ++i) {
							pDock = this->FindDockingBay(pType->Dock.Items[i], 0, false);
							if (pDock)
								break;
						}

						if (pType->Dock.Count > 0 && !pDock)
						{
							return _res;
						}

						if (!this->HasLinkOrFreeSlot(pDock) && this->SendCommand(RadioCommand::RequestLink, pDock) == RadioCommand::AnswerPositive) {
							this->QueueMission(Mission::Enter, false);
						}
					}
				}
			}

			return _res;
		}

		if (auto pBunker = cast_to<BuildingClass*>(this->BunkerLinkedItem)) {
			pBunker->ClearBunker();
		}

		if (pType->DeathFrames <= 0 && !this->Transporter)
		{
			bool ShouldSink = pType->Weight > RulesClass::Instance->ShipSinkingWeight && pType->Naval && !pType->Underwater && !pType->Organic;
			auto isHeldInAir = [this]() {
					auto const pLoco = this->Locomotor.GetInterfacePtr();
					const bool isHover = pLoco && locomotion_cast<HoverLocomotionClass*>(pLoco);
					return isHover ? this->IsAttackedByLocomotor : this->GetHeight() > 0;
			};

			if (!pTypeExt->Sinkable.Get(ShouldSink)
			   || this->GetCell()->LandType != LandType::Water
			   || this->WarpingOut
			   || this->OnBridge
			   || isHeldInAir())
			{
				this->Destroyed(source);

				if (this->GetHeight() <= 10
				  && this->IsABomb
				  && (this->GetCell()->LandType == LandType::Water))
				{
					GameCreate<AnimClass>(RulesClass::Instance->Wake, this->Location, 0, 1, AnimFlag(0x600), 0, 0);
					auto coord_splash = this->Location;
					coord_splash += CoordStruct(0, 0, 5);
					GameCreate<AnimClass>(RulesClass::Instance->SplashList.Items[RulesClass::Instance->SplashList.Count - 1], this->Location, 0, 1, AnimFlag(0x600), 0, 0);
				} else {

					pExt->ReceiveDamage = true;
					AnimTypeExtData::ProcessDestroyAnims(this, source ? source->Owner : sourceHouse, warhead);
					this->Explode();
				}
			} else {
				this->Destroyed(source);
				this->Health = 1;
				this->IsAlive = 1;
				this->IsSinking = 1;
				this->Stun();
			}
		} else {
			if (this->DeathFrameCounter == -1) {
				this->DeathFrameCounter = 0;
				this->Destroyed(source);
			}

			this->Health = 1;
			this->IsAlive = 1;
		}

		this->Mark(MarkType::Remove);

		if (this->Passengers.NumPassengers > 0 && this->Passengers.GetFirstPassenger()) {
			if (pTypeExt->Passengers_SyncOwner.Get(FakeRulesClass::Instance->Passengers_SyncOwner) && pTypeExt->Passengers_SyncOwner_RevertOnExit.Get(FakeRulesClass::Instance->Passengers_SyncOwner_RevertOnExit)) {
				auto pPassenger = this->Passengers.GetFirstPassenger();
				auto pPassengerExt = TechnoExtContainer::Instance.Find(pPassenger);

				if (pPassengerExt->OriginalPassengerOwner)
					pPassenger->SetOwningHouse(pPassengerExt->OriginalPassengerOwner, false);

				while (pPassenger->NextObject)
				{
					pPassenger = flag_cast_to<FootClass*, false>(pPassenger->NextObject);
					pPassengerExt = TechnoExtContainer::Instance.Find(pPassenger);

					if (pExt->OriginalPassengerOwner)
						pPassenger->SetOwningHouse(pExt->OriginalPassengerOwner, false);
				}
			}
		}

		if (pType->OpenTopped)
			this->MarkPassengersAsExited();

		if(!this->Transporter){

			TechnoExtData::SpawnSurvivors(this, source, selected, ignoreDefenses, pWHExt->PreventPassengerEscape.Get(PreventsPassengerEscape), 	WarheadTypeExtContainer::Instance.Find(warhead)->PreventCrew);

			if (GameModeOptionsClass::Instance->Crates)
			{
				if (pType->CrateGoodie
				  && (ScenarioClass::Instance->TruckCrate && !pType->IsTrain
					  || ScenarioClass::Instance->TrainCrate && pType->IsTrain))
				{

					const auto crate_cell = MapClass::Instance->NearByLocation(this->GetMapCoords(), SpeedType::Track, ZoneType::None, MovementZone::Normal, 0, 1, 1, true, false, false, true, CellStruct::Empty, false, false);
					if (crate_cell.IsValid())
					{
						MapClass::Instance->Place_Crate(crate_cell, PowerupEffects(0x14));
					}
				}
			}
		}

		if ((!pType->Crashable || !this->Crash(source)) && !this->IsSinking)
			this->UnInit();
	}

	return _res;
}

ASMJIT_PATCH(0x73544D, UnitClass_CTOR, 0x7)
{
	GET(UnitClass*, pItem, ESI);
	if (!Phobos::Otamaa::DoingLoadGame)
		UnitExtContainer::Instance.Allocate(pItem);
	return 0;
}

ASMJIT_PATCH(0x735897, UnitClass_DTOR, 0x6)
{
	GET(UnitClass*, pItem, ESI);
	UnitExtContainer::Instance.Remove(pItem);
	return 0;
}

void FakeUnitClass::_Detach(AbstractClass* target, bool all)
{
	if(auto pExt = this->_GetExtData())
		pExt->InvalidatePointer(target, all, target->WhatAmI());
	this->UnitClass::PointerExpired(target, all);
}

DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5C98, FakeUnitClass::_Detach)

bool FakeUnitClass::_Paradrop(CoordStruct* pCoords)
{
	if (!this->ObjectClass::SpawnParachuted(*pCoords))
	{
		return false;
	}

	auto pExt = TechnoExtContainer::Instance.Find(this);
	if (pExt->Is_DriverKilled || !FakeRulesClass::Instance()->AssignUnitMissionAfterParadropped)
		return true;

	auto const pTypeExt = TechnoTypeExtContainer::Instance.Find(this->Type);

	if (pTypeExt->ParadropMission.Get(FakeRulesClass::Instance()->ParadropMission) != Mission::None)
	{
		this->QueueMission(pTypeExt->ParadropMission.Get(FakeRulesClass::Instance()->ParadropMission), false);
	}
	else if (this->Type->ResourceGatherer || this->Type->Harvester)
	{
		this->QueueMission(Mission::Harvest, false);
	}
	else if (this->IsArmed())
	{
		this->QueueMission(Mission::Hunt, false);
	}
	else if (!this->Owner->IsControlledByHuman())
	{
		this->QueueMission(pTypeExt->AIParadropMission.Get(FakeRulesClass::Instance()->AIParadropMission), false);
	}
	else
	{
		this->QueueMission(Mission::Area_Guard, false);
	}

	return true;
}
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5D58, FakeUnitClass::_Paradrop);

CoordStruct* FakeUnitClass::_GetFLH(CoordStruct* outBuffer, int weaponIdx, int baseX , int baseY , int baseZ)
{
	const auto pThis = static_cast<UnitClass*>(this);

	do
	{
		const auto pTransporter = pThis->Transporter;

		if (pThis->InOpenToppedTransport && pTransporter
			&& GET_TECHNOTYPEEXT(pTransporter)->AlternateFLH_ApplyVehicle.Get(FakeRulesClass::Instance->AlternateFLH_ApplyVehicle))
		{
			if (const int idx = pTransporter->Passengers.IndexOf(pThis))
			{
				*outBuffer = pTransporter->GetFLH(-idx, baseX , baseY , baseZ);
				break;
			}
		}

		FakeTechnoClass::__Get_FLH(pThis, discard_t(), outBuffer, weaponIdx, {baseX , baseY , baseZ});
	}
	while (false);

	return outBuffer;
}

DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5D20, FakeUnitClass::_GetFLH);

// issue #895788: cells' high occupation flags are marked only if they
// actually contains a bridge while unmarking depends solely on object
// height above ground. this mismatch causes the cell to become blocked.
void FakeUnitClass::_SetOccupyBit(CoordStruct* pCrd)
{
	CellClass* pCell = MapClass::Instance->GetCellAt(pCrd);
	int height = MapClass::Instance->GetCellFloorHeight(pCrd) + Unsorted::BridgeHeight;
	bool alt = (pCrd->Z >= height && pCell->ContainsBridge());
	//auto pCellExt = CellExtContainer::Instance.TryFind(pCell);

	// remember which occupation bit we set
	this->_GetExtData()->AltOccupation = alt;

	if (alt)
	{
		pCell->AltOccupationFlags |= 0x20;
		//if(pCellExt && !TechnoExtData::DoesntOccupyCellAsChild(this))
		//	pCellExt->IncomingUnitAlt = this;
	}
	else
	{
		pCell->OccupationFlags |= 0x20;

		//if(pCellExt && !TechnoExtData::DoesntOccupyCellAsChild(this))
		//	pCellExt->IncomingUnit = this;
	}
}

void FakeUnitClass::_ClearOccupyBit(CoordStruct* pCrd)
{
	enum { obNormal = 1, obAlt = 2 };

	CellClass* pCell = MapClass::Instance->GetCellAt(pCrd);
	//auto pCellExt = CellExtContainer::Instance.TryFind(pCell);
	int height = MapClass::Instance->GetCellFloorHeight(pCrd) + Unsorted::BridgeHeight;
	int alt = (pCrd->Z >= height) ? obAlt : obNormal;

	// also clear the last occupation bit, if set

	if (!this->_GetExtData()->AltOccupation.empty())
	{
		int lastAlt = this->_GetExtData()->AltOccupation ? obAlt : obNormal;
		alt |= lastAlt;
		this->_GetExtData()->AltOccupation.clear();
	}

	if (alt & obAlt)
	{
		pCell->AltOccupationFlags &= ~0x20;
		//if(pCellExt && !TechnoExtData::DoesntOccupyCellAsChild(this))
		//	pCellExt->IncomingUnitAlt= this;
	}

	if (alt & obNormal)
	{
		pCell->OccupationFlags &= ~0x20;
		//if(pCellExt && !TechnoExtData::DoesntOccupyCellAsChild(this))
		//	pCellExt->IncomingUnit = this;
	}

}

DEFINE_FUNCTION_JUMP(LJMP, 0x744210, FakeUnitClass::_ClearOccupyBit);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5D64, FakeUnitClass::_ClearOccupyBit);

DEFINE_FUNCTION_JUMP(LJMP, 0x7441B0, FakeUnitClass::_SetOccupyBit);
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5D60, FakeUnitClass::_SetOccupyBit);

bool FakeUnitClass::_Harvesting()
{
	CoordStruct loc = this->Location;
	auto pCell = (FakeCellClass*)MapClass::Instance->GetCellAt(loc);
	if (this->NavCom)
		return true;

	const bool canharvest = (this->Type->Harvester && pCell->LandType == LandType::Tiberium) 
		|| (this->Type->Weeder && pCell->LandType == LandType::Weeds);
	const auto storagesPercent = this->GetStoragePercentage();
	const bool canStoreHarvest = storagesPercent < 1.0;

	if (canharvest && canStoreHarvest) {
		auto pExt = TechnoExtContainer::Instance.Find(this);

		auto storage = &pExt->TiberiumStorage;
		if (storage->m_values.empty())
			storage->m_values.resize(TiberiumClass::Array->Count);
		
		auto const pTypeExt = UnitExtContainer::Instance.Find(this)->GetTypeExtData();
		int loadRate = pTypeExt->HarvesterLoadRate.Get(RulesClass::Instance->HarvesterLoadRate);

		if (this->Type->Weeder) {
			pCell->RemoveWeed();
			storage->IncreaseAmount(FakeRulesClass::Instance()->Veins_PerCellAmount, 0);
			this->Animation.Start(loadRate* 3);
			return true;
		} else {

			double amount = 1.0;

			int tibType = pCell->_GetTiberiumType();
			double cur = storage->GetAmounts();

			if (((double)this->Type->Storage - cur) <= 1.0) {
				amount = (double)this->Type->Storage - cur;
			}

			int reduced = pCell->_Reduce_Tiberium((int)amount);

			if (reduced > 0) {
				storage->IncreaseAmount((float)amount, tibType);
				this->Animation.Start(loadRate);
				return true;
			}
		}

	} else {
		this->Animation.Start(0);
	}

	return false;
}

DEFINE_FUNCTION_JUMP(LJMP, 0x73D450, FakeUnitClass::_Harvesting);
DEFINE_FUNCTION_JUMP(CALL, 0x73E987, FakeUnitClass::_Harvesting);

HRESULT __stdcall FakeUnitClass::__Load(IStream* pStm)
{
	HRESULT hr = this->UnitClass::Load(pStm);

	if (SUCCEEDED(hr)) {
		if (!UnitExtContainer::Instance.LoadByKey(this, pStm))
			return PHOBOS_E_EXTDATA_LOAD_FAILED;
	}

	return hr;
}
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5C84, FakeUnitClass::__Load)

HRESULT __stdcall FakeUnitClass::__Save(IStream* pStm, BOOL fClearDirty)
{
	HRESULT hr = this->UnitClass::Save(pStm, fClearDirty);

	if (SUCCEEDED(hr)) {
		if (!UnitExtContainer::Instance.SaveByKey(this, pStm))
			return PHOBOS_E_EXTDATA_SAVE_FAILED;
	}

	return hr;
}
DEFINE_FUNCTION_JUMP(VTABLE, 0x7F5C88, FakeUnitClass::__Save)

ASMJIT_PATCH(0x735780, UnitClass_DTOR_ReleaseGunnerTemporalAlias, 0x6)
{
	GET(FakeUnitClass*, pUnit, ECX);

	auto const pExt = pUnit->_GetExtData();

	// Avoid double deletion when Ares' slot aliases the active controller.
	if (pUnit->TemporalImUsing && pExt->MyOriginalTemporal == pUnit->TemporalImUsing)
		pExt->MyOriginalTemporal = nullptr;

	return 0;
}

void FakeUnitClass::_RemoveGunner(FootClass* gunner)
{
	if (gunner) {

		auto const pExt = this->_GetExtData();

		//ASMJIT_PATCH(0x7464F4, UnitClass_RemoveGunner_KeepVehicleTemporal_Gunner, 0x6)
		if (this->Type->Gunner && pExt->MyOriginalTemporal) {
			if (!(this->TemporalImUsing && this->TemporalImUsing != pExt->MyOriginalTemporal)) {
				auto const pTemporal = std::exchange(pExt->MyOriginalTemporal, nullptr);

				this->TemporalImUsing = pTemporal;

				// Vanilla's skipped LetGo would leave this controller attached.
				if (pTemporal->Target)
					pTemporal->LetGo();

				this->SwitchTurretWeapon(0);
				return;
			}
		}

		if (auto& temporal = this->TemporalImUsing) {

			if (temporal->Owner != this)
				Debug::FatalErrorAndExit("Unit %s has missmatch temporal(%x - Owner %s)\n", this->Type->ID, temporal, temporal->Owner->GetTechnoType()->ID);

			temporal->TransferTo(gunner,
			//ASMJIT_PATCH(0x74653C, UnitClass_RemoveGunner_ForwardOriginalTemporal, 0xA)
			std::exchange(pExt->MyOriginalTemporal, nullptr));

			if (auto pGunnerTemporal = gunner->TemporalImUsing) {
				pGunnerTemporal->CheckAndLetGoTarget();
			}

			if (this->RearmTimer.GetTimeLeft() > 0) {
				++gunner->CurrentBurstIndex;
				gunner->RearmTimer.Start(gunner->GetROF(0));
			}
		}
	}

	this->SwitchTurretWeapon(0);
}

DEFINE_FUNCTION_JUMP(VTABLE, 0x7F6148, FakeUnitClass::_RemoveGunner)
DEFINE_FUNCTION_JUMP(LJMP, 0x7464E0, FakeUnitClass::_RemoveGunner)

#include <BulletClass.h>

ASMJIT_PATCH(0x4694B4, BulletClass_Detonate_CheckTemporalController, 0x6)
{
	enum { SkipTemporalFire = 0x4694C6 };

	GET(BulletClass*, pBullet, ESI);

	auto const pFirer = pBullet->Owner;

	if (pFirer->TemporalImUsing)
		return 0;

	GET(TechnoClass*, pTarget, EDI);
	if (!pTarget || pTarget == pFirer)
		return SkipTemporalFire;

	auto const pUnit = cast_to<UnitClass*>(pFirer);

	if (!pUnit || !pUnit->Type->Gunner || pUnit->CurrentTurretNumber)
		return SkipTemporalFire;

	auto const pExt = TechnoExtContainer::Instance.Find(pUnit);

	auto const pTemporal = pExt->MyOriginalTemporal;
	if (!pTemporal || pTemporal->Owner != pUnit)
		return SkipTemporalFire;

	pUnit->TemporalImUsing = pTemporal;
	return 0; // Replay the native Fire call.
}