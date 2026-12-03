#include "Body.h"


#include <Ext/Techno/Body.h>
#include <Ext/WeaponType/Body.h>
#include <Ext/WarheadType/Body.h>
#include <Ext/Infantry/Body.h>
#include <Ext/AnimType/Body.h>

#include <Ext/House/Body.h>
#include <Ext/TechnoType/Body.h>
#include <Ext/Tiberium/Body.h>
#include <Ext/Cell/Body.h>

#include <Utilities/Helpers.h>
#include <Utilities/Macro.h>

#include <Misc/DamageArea.h>

#include <SmudgeClass.h>
#include <SmudgeTypeClass.h>

#include <Memory.h>
#include <VocClass.h>

ASMJIT_PATCH(0x685078, Generate_OreTwinkle_Anims, 0x7)
{
	GET(FakeCellClass* const, location, ESI);

	const int tib_idx = location->_GetTiberiumType();
	const int value = tib_idx == -1 ? 0 : TiberiumClass::Array->Items[tib_idx]->Value;

	if (value > 0)
	{
		const auto pTibExt = ((FakeTiberiumClass*)TiberiumClass::Array->Items[tib_idx])->_GetExtData();

		if (!ScenarioClass::Instance->Random.RandomFromMax(pTibExt->GetTwinkleChance() - 1))
		{
			if (auto pAnimtype = pTibExt->GetTwinkleAnim())
			{
				GameCreate<AnimClass>(pAnimtype, location->GetCoords(), 1);
			}
		}
	}

	return 0x6850E5;
}

/// replae this entirely since the function using lea for getting int and seems broke everyone else stacks
void NOINLINE FakeAnimClass::_Middle()
{
	auto center = this->GetCoords();
	auto centercell = MapClass::Instance->GetCellAt(center);
	int width = 30;
	int height = 30;
	if (auto pSHP = this->Type->GetImage())
	{
		RectangleStruct bounds {};
		if (this->Type->MiddleFrameWidth == -1 || this->Type->MiddleFrameHeight == -1)
			bounds = pSHP->GetFrameBounds(this->Type->MiddleFrameIndex);

		if (this->Type->MiddleFrameWidth == -1)
		{
			this->Type->MiddleFrameWidth = bounds.Width;
		}

		if (this->Type->MiddleFrameHeight == -1)
		{
			this->Type->MiddleFrameHeight = bounds.Height;
		}

		width = this->Type->MiddleFrameWidth;
		height = this->Type->MiddleFrameHeight;
	}

	AnimExtData::OnMiddle(this);
	AnimExtData::OnMiddle_SpawnSmudge(this, centercell, { width ,height });
	this->_GetExtData()->OnMiddle();
}

void NOINLINE FakeAnimClass::_Start()
{
	this->Mark(MarkType::Change);

	auto pTypeExt = this->_GetTypeExtData();
	auto _gCoords = this->GetCoords();

	if (pTypeExt->AdditionalHeight > 0)
		_gCoords.Z += pTypeExt->AdditionalHeight;

	if (pTypeExt->DetachedReport.isset())
	{
		VocClass::SafeImmedietelyPlayAt(pTypeExt->DetachedReport.Fetch(), &_gCoords);
	}

	if (pTypeExt->AltReport.isset())
	{
		VocClass::SafeImmedietelyPlayAt(pTypeExt->AltReport.Fetch(), &_gCoords, nullptr);
	}

	if (this->IsPlaying || this->Type->Report == -1)
	{
		this->Audio3.AudioEventHandleStop();
	}
	else
	{
		VocClass::SafeImmedietelyPlayAt(this->Type->Report, &_gCoords, &this->Audio3);
	}

	this->Audio4.AudioEventHandleStop();

	if (!this->Type->MiddleFrameIndex)
	{
		this->_Middle();
	}

	if (!this->IsPlaying && this->Type->TiberiumChainReaction)
	{
		auto gCoords = this->GetCoords();
		if(CellClass* cptr = MapClass::Instance->TryGetCellAt(gCoords)){
			int tib = cptr->GetContainedTiberiumIndex();

			if (tib != -1)
			{
				TiberiumClass* tiberium = TiberiumClass::Array->Items[tib];
				auto pExt = TiberiumExtContainer::Instance.Find(tiberium);

				cptr->ReduceTiberium(cptr->OverlayData + 1);

				if (tiberium->Debris.size() > 0)
				{
					int chance = pExt->GetDebrisChance();
					if (ScenarioClass::Instance->Random.RandomFromMax(99) < chance)
					{
						auto SpawnLoc = gCoords;
						SpawnLoc.Z += 10;

						auto pSpawn = GameCreate<AnimClass>(tiberium->Debris[ScenarioClass::Instance->Random.RandomFromMax((int)tiberium->Debris.size() - 1)], SpawnLoc);
						pSpawn->LightConvert = ColorScheme::Array->Items[tiberium->Color]->LightConvert;
						pSpawn->TintColor = cptr->Color1.Red;
					}
				}

				int damage = pExt->GetExplosionDamage();
				auto pWarhead = pExt->GetExplosionWarhead();

				DamageArea::Apply(&gCoords, damage, nullptr, pWarhead, false, nullptr);

				cptr->RecalcAttributes(-1);
				MapClass::Instance->ResetZones(cptr->MapCoords);
				MapClass::Instance->RecalculateSubZones(cptr->MapCoords);
			}
		}
	}

	this->_GetExtData()->OnStart();
}

bool __fastcall Is_Visible_To_Psychic(HouseClass* house, CellClass* cell)
{
	JMP_FAST(0x43B4C0);
}

void NOINLINE AnimExtData::OnTypeChange()
{
	const auto pTypeExt = AnimTypeExtContainer::Instance.Find(this->This()->Type);

	if (this->AttachedSystem && this->AttachedSystem->Type != pTypeExt->AttachedSystem.Get())
		this->AttachedSystem.detachptr();

	if (!this->AttachedSystem && pTypeExt->AttachedSystem)
		this->CreateAttachedSystem();
}

#include <GameOptionsClass.h>
#include <OverlayClass.h>
#include <OverlayTypeClass.h>
#include <TacticalClass.h>

void NOINLINE FakeAnimClass::_ApplySpawns(CoordStruct& nCoord)
{
	if (!this->Type->Spawns || this->Type->SpawnCount <= 0)
		return;

	const auto nMax = ScenarioClass::Instance->Random.RandomFromMax((this->Type->SpawnCount)) +
		ScenarioClass::Instance->Random.RandomFromMax((this->Type->SpawnCount));

	if (nMax <= 0)
		return;

	const auto pAnimTypeExt = this->_GetTypeExtData();
	TechnoClass* pTech = AnimExtData::GetTechnoInvoker(this);
	HouseClass* pOwner = this->Owner ? this->Owner : pTech ? pTech->GetOwningHouse() : nullptr;
	auto nDelay = pAnimTypeExt->Spawns_Delay.Get();

	for (int i = nMax; i > 0; --i)
	{
		AnimExtData::SetAnimOwnerHouseKind(GameCreate<AnimClass>(this->Type->Spawns, nCoord, nDelay, 1, AnimFlag::AnimFlag_600, 0, false),
		pOwner,
		nullptr,
		pTech,
		false, false
		);
	}
}

void NOINLINE FakeAnimClass::_ApplyVeinsDamage()
{
	if (this->Type->IsVeins && FakeRulesClass::Instance()->Veinhole_Warhead && FakeRulesClass::Instance()->VeinsAttack_interval)
	{
		auto coord = this->GetCoords();
		auto pCoorCell = MapClass::Instance->GetCellAt(coord);
		auto pFirst = pCoorCell->FirstObject;

		if (!pFirst
			|| pFirst->GetHeight() > 0
			|| pCoorCell->OverlayTypeIndex != 126
			|| pCoorCell->OverlayData < 0x30u
			|| pCoorCell->SlopeIndex
			)
		{
			this->__ToDelete_197 = true; // wut
			return;
		}

		if (Unsorted::CurrentFrame.get() % FakeRulesClass::Instance()->VeinsAttack_interval == 0)
		{
			while (pFirst != nullptr)
			{
				ObjectClass* pNext = pFirst->NextObject;

				if (auto pTechno = flag_cast_to<TechnoClass*, false>(pFirst))
				{
					const auto pType = GET_TECHNOTYPE(pTechno);
					if (!TechnoTypeExtContainer::Instance.Find(pType)->IsDummy && pTechno->IsAlive && pTechno->Health > 0 && !pTechno->InLimbo)
					{
						if (pTechno->WhatAmI() != UnitClass::AbsID || ((UnitClass*)pTechno)->DeathFrameCounter <= 0)
						{
							if ((!FakeRulesClass::Instance()->VeinsDamagingWeightTreshold.isset() || pType->Weight >= FakeRulesClass::Instance->VeinsDamagingWeightTreshold.Fetch())
								&& !pType->ImmuneToVeins
								&& !pTechno->HasAbility(AbilityType::VeinProof)
								&& pTechno->GetHeight() <= 5
								)
							{
								int dmg = RulesClass::Instance->VeinDamage;
								pFirst->ReceiveDamage(&dmg, 0, FakeRulesClass::Instance()->Veinhole_Warhead, nullptr, false, false, nullptr);
							}
						}
					}
				}

				pFirst = pNext;
			}
		}
	}
}

void FakeAnimClass::_ApplyDeformTerrrain()
{

}

void NOINLINE FakeAnimClass::_SpreadTiberium(CoordStruct& coords, bool isOnbridge)
{
	RectangleStruct updaterect(0, 0, 0, 0);

	if (this->Type->IsTiberium && !isOnbridge && this->Type->TiberiumSpawnType) {
		const int _radius = this->Type->TiberiumSpreadRadius;

		for (int x = -_radius; x <= _radius; ++x) {
			for (int y = -_radius; y <= _radius; y++) {
				if ((int)Math::sqrt((double)x * (double)x + (double)y * (double)y) <= _radius) {
					CellClass* cellptr = MapClass::Instance->GetCellAt(CellClass::Coord2Cell(coords) + CellSpread::AdjacentCell[(int)x & 7]);

					if (cellptr->CanTiberiumGerminate(nullptr)) {
						if (auto pType = OverlayTypeClass::Array->get_or_default(this->Type->TiberiumSpawnType->ArrayIndex + ScenarioClass::Instance->Random.RandomFromMax(3))) {

							if (!pType->Tiberium)
								return; // not valid

							GameCreate<OverlayClass>(
								pType,
								cellptr->MapCoords,
								-1);

							cellptr->OverlayData = ScenarioClass::Instance->Random.RandomFromMax<unsigned char>(2);
							RectangleStruct overlayrect = cellptr->GetOverlayShapeRect();
							overlayrect.Y -= TacticalClass::view_bound->Y;
							updaterect = RectangleStruct::Union(updaterect, overlayrect);
						}
						else {
							return; // not valid
						}
					}
				}
			}
		}

		TacticalClass::Instance->RegisterDirtyArea(updaterect, false);
	}
}

void NOINLINE FakeAnimClass::_PlayExtraAnims(bool onWater, bool onBridge)
{
	auto coords = this->GetCoords();

	if (!onWater || onBridge)
	{
		if (this->Type->ExpireAnim)
		{
			GameCreate<AnimClass>(this->Type->ExpireAnim,
				coords,
				0,
				1,
				AnimFlag::AnimFlag_2600,
				-30
			);
		}

		auto coord_ = this->Bounce.GetCoords();
		DamageArea::Apply(&coord_, (int)this->Type->Damage, nullptr, this->Type->Warhead, true, nullptr);
		MapClass::FlashbangWarheadAt((int)this->Type->Damage, this->Type->Warhead, coord_);
	}
	else if (this->Type->IsMeteor)
	{
		GameCreate<AnimClass>(RulesClass::Instance->SplashList[0],
			coords,
			0,
			1,
			AnimFlag::AnimFlag_600,
			0
		);
	}
	else
	{
		GameCreate<AnimClass>(RulesClass::Instance->Wake,
			coords,
			0,
			1,
			AnimFlag::AnimFlag_600,
			0
		);

		CoordStruct _splashCoord = coords;
		_splashCoord.Z += 3;
		GameCreate<AnimClass>(RulesClass::Instance->SplashList[0],
			_splashCoord,
			0,
			1,
			AnimFlag::AnimFlag_600,
			0
		);
	}
}

void NOINLINE FakeAnimClass::_DrawTrailerAnim() {
	if (this->Type->TrailerAnim && this->Type->TrailerSeperation >= 1) {

		CoordStruct _coord = this->GetCoords();
		if (!_coord.IsValid()) //yeah , fuck , lagging the game
			return;

		TechnoClass* const pTech = AnimExtData::GetTechnoInvoker(this);
		HouseClass* const pOwner = !this->Owner && pTech ? this->Owner : this->Owner;

		if(this->Type->TrailerSeperation == 1 || !(Unsorted::CurrentFrame() % this->Type->TrailerSeperation)) {

			AnimExtData::SetAnimOwnerHouseKind(GameCreate<AnimClass>(this->Type->TrailerAnim, _coord, 1, 1, AnimFlag::AnimFlag_600, 0, 0), pOwner, nullptr, pTech, false, false);
		}
	}
}

CoordStruct* FakeAnimClass::__GetCenterCoords(CoordStruct* pBuffer) {

	if (auto pObj = this->OwnerObject) {
		pObj->GetCoords(pBuffer);
		*pBuffer = pBuffer->operator+(this->Location);

		if (this->Type) {

			auto pTypeExt = this->_GetTypeExtData();

			if (pTypeExt->AttachedAnimPosition != AttachedAnimPosition::Default) {

				//save original coords because centering it broke damage
				//pThis->_GetExtData()->BackupCoords = pCoords->operator+(pThis->Location);

				if (pTypeExt->AttachedAnimPosition & AttachedAnimPosition::Ground) {
					pBuffer->Z = MapClass::Instance->GetCellFloorHeight(pBuffer);
				}

				if (pTypeExt->AttachedAnimPosition & AttachedAnimPosition::Center) {
					pBuffer->X += 128;
					pBuffer->Y += 128;
				}
			}
		}
	} else {
		*pBuffer = this->Location;
	}

	return pBuffer;
}

DEFINE_FUNCTION_JUMP(VTABLE , 0x7E339C , FakeAnimClass::__GetCenterCoords)

void NOINLINE FakeAnimClass::_ApplyHideIfNoOre()
{
	if (!this->Type->HideIfNoOre)
		return;

	auto pCell = MapClass::Instance->GetCellAt(this->GetCoords());
	this->Invisible = !pCell || pCell->GetContainedTiberiumValue()
		<= Math::abs(this->_GetTypeExtData()->HideIfNoOre_Threshold.Get());
}

void FakeAnimClass::UpdateAsFiringAnim()
{
	auto pExt = this->_GetExtData();
	if(!pExt->FiringAnim_Weapon)
		return;

	if (auto pOwner = flag_cast_to<TechnoClass*>(this->OwnerObject))
	{
		auto const currentFacing = pOwner->GetRealFacing();

		bool facingChanged = currentFacing != pExt->FiringAnim_LastFacing;
	
		if (facingChanged)
		{
			pExt->FiringAnim_LastFacing = currentFacing;
			if (AnimTypeClass* pNewType = GeneralUtils::GetItemForDirection<AnimTypeClass*>( pExt->FiringAnim_Weapon->Anim, currentFacing)) {
				AnimExtData::ChangeAnimType(this, pNewType, false , false);
			}
		}

		auto const currentCoords = pOwner->GetRenderCoords();

		if (currentCoords != pExt->FiringAnim_LastCoords || facingChanged)
		{
			pExt->FiringAnim_LastCoords = currentCoords;
			auto burstIdx = pOwner->CurrentBurstIndex;
			pOwner->CurrentBurstIndex = pExt->FiringAnim_BurstIndex;
			auto flh = pOwner->GetFLH(pExt->FiringAnim_WeaponIndex, 0,0,0);
			pOwner->CurrentBurstIndex = burstIdx;
			this->SetLocation(flh - currentCoords);
		}
	}
}

void NOINLINE FakeAnimClass::_CreateFootApplyOccupyBits()
{
	if (!this->Location.IsValid())
		return;

	if (this->Type->MakeInfantry != -1) {

		this->MarkAllOccupationBits(this->Location);
		this->_GetExtData()->CreateUnitLocation = this->Location;
	}
	else
	{
		AnimTypeExtData::CreateUnit_MarkCell(this);
	}
}

void NOINLINE FakeAnimClass::_CreateFoot()
{
	if (this->Type->MakeInfantry != -1)
	{
		if (!this->Location.IsValid())
			return;

		this->UnmarkAllOccupationBits(this->_GetExtData()->CreateUnitLocation);

		if (this->Location != this->_GetExtData()->CreateUnitLocation)
			return;

		const auto& toInf = RulesClass::Instance->AnimToInfantry;

		if ((size_t)this->Type->MakeInfantry < toInf.size() && toInf.Items[this->Type->MakeInfantry]) {


			if (HouseClass* pInfOwner = !this->Owner || this->Owner->Defeated ?
				HouseExtData::FindFirstCivilianHouse() : this->Owner) {

				auto pInf = (InfantryClass*)toInf.Items[this->Type->MakeInfantry]->CreateObject(pInfOwner);

				if (!pInf->Unlimbo(this->Location, DirType::SouthEast))
				{
					--this->Animation.Stage;
					pInf->UnInit();
					return;
				}

				auto pAnimCoords = this->GetCoords();
				auto pCell = MapClass::Instance->GetCellAt(pAnimCoords);

				if(pCell->ContainsBridge()) {
					if (this->Location.Z > pAnimCoords.Z + Unsorted::BridgeHeight) {
						pInf->Mark(MarkType::Remove);
						pInf->OnBridge = true;
						pInf->Mark(MarkType::Put);
					}
				}

				if (!pInfOwner->Type->MultiplayPassive)
				{
					const auto Is_AI = !pInfOwner->IsControlledByHuman();

					if (!this->_GetTypeExtData()->ScatterAnimToInfantry(Is_AI))
						pInf->QueueMission(this->_GetTypeExtData()->GetAnimToInfantryMission(Is_AI), false);
					else
						pInf->Scatter(CoordStruct::Empty, true, false);
				}
			}
		}
	}
	else
	{
		AnimTypeExtData::CreateUnit_Spawn(this);
	}
}

bool NOINLINE PingPong(FakeAnimClass* pThis) {
	if (pThis->Type->PingPong)
	{
		if ((pThis->RemainingIterations <= 1 && (pThis->Animation.Stage >= pThis->Type->End || pThis->Animation.Stage == 0))
			|| (pThis->RemainingIterations > 1 && (pThis->Animation.Stage >= pThis->Type->LoopEnd - pThis->Type->Start || pThis->Animation.Stage == pThis->Type->Start))
			)
		{
			pThis->Animation.Step = -pThis->Animation.Step;
			return true;
		}
	}

	return false;
}

bool NOINLINE StageLoops(FakeAnimClass* pThis)
{
	const auto remaining = pThis->RemainingIterations;
	if ((remaining > 1u && pThis->Animation.Stage >= pThis->Type->LoopEnd - pThis->Type->Start)
		|| (remaining <= 1u && pThis->Animation.Stage >= pThis->Type->End))
	{
		return false;
	}

	return true;
}

bool NOINLINE ReverseAndShadow(FakeAnimClass* pThis) {

	if ((!pThis->Type->Shadow && (!pThis->Type->Reverse && !pThis->Reverse || pThis->Animation.Stage > 0))
		|| (pThis->Type->Reverse && pThis->Animation.Stage > 0)
		|| (pThis->Reverse || pThis->Animation.Stage < pThis->Type->LoopEnd - pThis->Type->Start) && (
			!pThis->Type->Reverse && !pThis->Reverse || pThis->Animation.Stage > 0))
	{
			return true;
	}

	return false;
}

void NOINLINE SwapType(FakeAnimClass* pThis, AnimTypeClass* pNewType) {
	pThis->Type = pNewType;
}

bool NOINLINE UpdateLoopDelay(FakeAnimClass* pThis) {
	if (pThis->LoopDelay > 0) {
		const int delay = pThis->LoopDelay - 1;
		pThis->LoopDelay = delay;
		if (delay == 0)
			pThis->_Start();

		return true;
	}

	return false;
}

void OnDone(AnimClass* pThis)
{
}

void FakeAnimClass::_AI()
{
	if (this->IsAlive) {

		if (!this->GetCoords().IsValid() || !MapClass::Instance->IsValid(this->GetCoords())) {
			this->__ToDelete_197 = true;
			this->TimeToDie = true;
			this->UnInit();
			OnDone(this);
			return;
		}

		if (!this->IsPlaying) {
			auto coord = this->GetCoords();
			VocClass::SafeImmedietelyPlayAt(this->Type->Report, &coord, &this->Audio3);
		}

		if (this->Type->IsFlamingGuy) {
			this->FlamingGuy_AI();
			this->ObjectClass::Update();
		} else {
			TechnoExtData::UpdateAlphaShape(this);
		}

		if (this->Type->PsiWarning) {
			this->Invisible = !Is_Visible_To_Psychic(this->Owner, MapClass::Instance->GetCellAt(this->GetCoords()));
		}

		if (this->Type == RulesClass::Instance->Behind) {
			this->Invisible = !GameOptionsClass::Instance->ShowHidden;
		}

		if(this->_GetExtData()->IsFiringAnim)
			this->UpdateAsFiringAnim();

		this->_ApplyHideIfNoOre();
		this->_CreateFootApplyOccupyBits();

		if (this->Unpaused && this->PausedAnimFrame == this->Animation.Stage) {
			this->Unpaused = false;
		}

		if (this->HasExtras) {
			const auto bounceStatus = this->AnimExtras();

			if (bounceStatus == BounceClass::Status::Impact || bounceStatus == BounceClass::Status::Bounce)
			{
				auto pAnimCoords = this->GetCoords();
				auto pAnimCell = MapClass::Instance->GetCellAt(pAnimCoords);
				const bool water = pAnimCell->LandType == LandType::Water;
				const bool isBridge = pAnimCoords.Z >= CellClass::BridgeHeight + MapClass::Instance->GetCellFloorHeight(this->Location);

				AnimExtData::OnExpired(this, water, isBridge);

				if (!water || isBridge)
				{
					auto _bounceCoords = this->Bounce.GetCoords();
					this->_ApplySpawns(_bounceCoords);
					this->_ApplyDeformTerrrain();
					this->_SpreadTiberium(_bounceCoords, isBridge);
				}

				this->TimeToDie = true;
				this->UnInit();
				OnDone(this);
				return;
			}
		}

		if (this->IsAlive && !this->__ToDelete_197) {
			this->_DrawTrailerAnim();
		}

		if (this->Type == RulesClass::Instance->DropZoneAnim) {
			this->__ToDelete_197 = MapClass::Instance->GetCellAt(this->GetCoords())->GetBuilding() != nullptr;
		}

		if (this->__ToDelete_197) {
			this->TimeToDie = true;
			this->UnInit();
			OnDone(this);
			return;;
		}

		if (this->SkipProcessOnce) {
			this->SkipProcessOnce = false;
			OnDone(this);
			return;
		}

		if (UpdateLoopDelay(this)) {
			OnDone(this);
			return;
		}

		if (this->IsAlive)
		{
			if (this->Type->IsVeins) {
				this->_ApplyVeinsDamage();
			}

			if (this->Type->IsAnimatedTiberium) {
				auto _animated_coords = this->GetCoords() - CoordStruct(384, 384, 0);
				auto pCell = MapClass::Instance->GetCellAt(_animated_coords);

				if (pCell->OverlayTypeIndex == -1 || OverlayTypeClass::Array->Items[pCell->OverlayTypeIndex]->CellAnim != this->Type) {
					this->__ToDelete_197 = true;
				}
			}

			if (this->Type->End == -1)
			{

				if(auto pImage = this->Type->GetImage())
					this->Type->End = pImage->CurrentHeader.Frames;

				if (this->Type->Shadow)
					this->Type->End /= 2;
			}

			if (this->Type->LoopEnd == -1)
			{
				this->Type->LoopEnd = this->Type->End;
			}

			this->Mark(MarkType::Change);

			if (!this->PowerOff && !this->Paused && this->Animation.Update())
			{
				if (this->Type->Damage > 0.0 && !this->HasExtras && !this->InLimbo) {
					AnimExtData::DealDamageDelay(this);
					if (!this->IsAlive) {
						OnDone(this);
						return;
					}
				}

				if (this->Type->MiddleFrameIndex
					&& this->Animation.Stage + this->Type->Start == this->Type->MiddleFrameIndex
					&& !this->HasExtras) {
					this->_Middle();
				}

				if (PingPong(this)) {
					OnDone(this);
					return;
				}

				if (StageLoops(this)){
					if (ReverseAndShadow(this)) {
						OnDone(this);
						return;
					}
				}

				if (this->RemainingIterations && this->RemainingIterations != UCHAR_MAX) this->RemainingIterations--;
				if (this->RemainingIterations)
				{
					if (this->Type->Reverse && !this->Reverse)
					{
						this->Animation.Stage = this->Type->LoopStart - this->Type->Start;			
					}
					else
					{
						this->Animation.Stage = this->Type->LoopEnd;
					}

					if (this->Type->RandomLoopDelay.IsValid())
					{
						this->LoopDelay = ScenarioClass::Instance->Random.RandomRanged(this->Type->RandomLoopDelay);
					}

					OnDone(this);
					return;
				}

				this->_GetExtData()->OnEnd();

				if (const auto pNext = this->Type->Next)
				{
					SwapType(this, pNext);

					this->_GetExtData()->OnTypeChange();

					if (this->Type->End == -1)
					{
						if (auto pImage = this->Type->GetImage())
							this->Type->End = pImage->CurrentHeader.Frames;

						if (this->Type->Shadow)
							this->Type->End /= 2;
					}

					if (this->Type->LoopEnd == -1)
					{
						this->Type->LoopEnd = this->Type->End;
					}

					this->__ToDelete_197 = false;
					this->RemainingIterations = (BYTE)this->Type->LoopCount;
					this->Accum = 0.0;
					int delay = this->Type->Rate;
					if (this->Type->RandomRate.IsValid())
					{
						delay = ScenarioClass::Instance->Random.RandomRanged(this->Type->RandomRate);
					}

					if (this->Type->Normalized)
					{
						delay = GameOptionsClass::Instance->GetAnimSpeed(delay);
					}

					this->Animation.Start(delay);
					this->Animation.Stage = this->Type->Start;
					if(this->_GetTypeExtData()->Damaging_UseSeparateState){
						int damagedelay = this->_GetTypeExtData()->Damaging_Rate == -1 ? this->Animation.Step : this->_GetTypeExtData()->Damaging_Rate;
						this->_GetExtData()->DamagingState.Start(damagedelay);
					}
					this->_Start();
					OnDone(this);
					return;
				}

				this->_CreateFoot();

				this->TimeToDie = true;
				this->UnInit();
				OnDone(this);
			} else {
				this->TimeToDie = true;
				this->UnInit();
				OnDone(this);
				return;
			}
		}
	}


}

int FakeAnimClass::_BounceAI()
{
	BounceClass* pBounce = &this->Bounce;
	this->_GetExtData()->CreateAttachedSystem();

	const BounceClass::Status status  = pBounce->Update();

	if (this->Type->IsMeteor) {
		pBounce->Velocity.Z += (int)pBounce->Gravity;
	}

	auto _coord = pBounce->GetCoords();

	if (status == BounceClass::Status::Bounce)
	{
		TechnoClass* pTechnoInvoker = AnimExtData::GetTechnoInvoker(this);

		if (auto pBounceAnim = this->Type->BounceAnim)
		{
			HouseClass* pHouse = this->Owner ? this->Owner : (pTechnoInvoker ? pTechnoInvoker->GetOwningHouse() : nullptr);
			AnimExtData::SetAnimOwnerHouseKind(GameCreate<AnimClass>(pBounceAnim, _coord, 0, 1, AnimFlag::AnimFlag_600, 0, 0),
				pHouse,
				nullptr,
				pTechnoInvoker,
				false, false
			);
		}

		if (this->Type->DamageRadius < 0 || CLOSE_ENOUGH(this->Type->Damage, 0.0) || !this->Type->Warhead) {
			this->SetLocation(_coord);
			return (int)status;
		}

		const auto pCell = MapClass::Instance->GetCellAt(_coord);

		for (auto pObject = pCell->FirstObject; pObject; pObject = pObject->NextObject) {
			auto _objCoord = pObject->GetCoords();
			const int nDist = Math::abs(_coord.Y - _objCoord.Y) + Math::abs(_coord.X - _objCoord.X);

		if (nDist <= this->Type->DamageRadius) {
			auto nDamage = (int)this->Type->Damage;
			pObject->ReceiveDamage(&nDamage, Game::AdjustHeight(nDist), this->Type->Warhead,
						  pTechnoInvoker, false, false, pTechnoInvoker ? pTechnoInvoker->Owner : this->Owner);
			}
		}
	}
	else if (status == BounceClass::Status::Impact) {
		this->UnInit();
	}

	this->SetLocation(_coord);
	return (int)status;
}

DEFINE_FUNCTION_JUMP(CALL, 0x424D5A, FakeAnimClass::_Middle);
DEFINE_FUNCTION_JUMP(CALL, 0x424687, FakeAnimClass::_Middle);
DEFINE_FUNCTION_JUMP(LJMP, 0x424F00, FakeAnimClass::_Middle);

DEFINE_FUNCTION_JUMP(CALL, 0x422702, FakeAnimClass::_Start);
DEFINE_FUNCTION_JUMP(CALL, 0x4243A1, FakeAnimClass::_Start);
DEFINE_FUNCTION_JUMP(CALL, 0x424925, FakeAnimClass::_Start);
DEFINE_FUNCTION_JUMP(LJMP, 0x424CE0, FakeAnimClass::_Start);

DEFINE_FUNCTION_JUMP(VTABLE, 0x7E33B0, FakeAnimClass::_AI);
DEFINE_FUNCTION_JUMP(LJMP, 0x423AC0, FakeAnimClass::_AI);

DEFINE_FUNCTION_JUMP(VTABLE, 0x7E353C, FakeAnimClass::_BounceAI);
DEFINE_FUNCTION_JUMP(LJMP, 0x423930, FakeAnimClass::_BounceAI);

ASMJIT_PATCH(0x42264D, AnimClass_Init, 0x5)
{
	GET(AnimClass*, pThis, ESI);
	GET_BASE(CoordStruct*, pCoord, 0xC);

	AnimExtData::OnInit(pThis, pCoord);

	return 0x0;
}

#ifdef ENABLE_NEWHOOKS

ASMJIT_PATCH(0x4242BA, AnimClass_AI_SetCoord, 0x6)
{
	GET(AnimClass*, pThis, ESI);

	if (auto const pExt = AnimExtData::ExtMap.Find(pThis))
	{
		if (pExt->Something)
		{
			auto nCoord = pThis->GetCoords() + pExt->Something;
			pThis->SetLocation(nCoord);
		}
	}
	return 0x0;
}

ASMJIT_PATCH(0x422CC6, AnimClass_DrawIT_SpecialDraw, 0xA)
{
	GET(AnimClass* const, pThis, ESI);

	if (auto const pTypeExt = AnimTypeExtContainer::Instance.TryFind(pThis->Type))
	{
		R->AL(pTypeExt->SpecialDraw.Get());
		return 0x422CD0;
	}

	return 0x0;
}

#endif


////TODO : possibly one of the cause of cell blocked issues 
////     : because cell is stroring ownership of the anim which unaligned with the custom result 
////     : that we added for both CreateUnit and MakeInfantry
////     : cell.InfType are used on UnitClass/InfantryClass::Can_Enter_Cell checking so this is kind a weird 
////     : evaluation is needed for further investigation
//// FUNCTION: GAMEMD 0x00426270
//void AnimClass::Set_Occupy_Bit(Coord const& coord)
//{
//	int spot_index = CellClass::Spot_Index(coord);
//	CellClass& cell = Map[coord];
//	if (Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT <= coord.Z && cell.IsUnderBridge)
//	{
//		cell.BridgeFlag.Composite |= (1 << spot_index);
//		cell.BridgeInfType = ((AbstractClass*)this)->Owner();//plug anim owner instead of the created techno owner , bruh
//	}
//	else
//	{
//		cell.Flag.Composite |= (1 << spot_index);
//		cell.InfType = ((AbstractClass*)this)->Owner();//plug anim owner instead of the created techno owner , bruh
//	}
//}
//
//// FUNCTION: GAMEMD 0x00426300
//void AnimClass::Clear_Occupy_Bit(Coord const& coord)
//{
//	int spot_index = CellClass::Spot_Index(coord);
//	CellClass& cell = Map[coord];
//	int height = Map.Get_Height_GL(coord);
//
//	if (height + BRIDGE_LEPTON_HEIGHT <= coord.Z)
//	{
//		cell.BridgeFlag.Composite &= ~(1 << spot_index);
//		if (!(cell.BridgeFlag.Composite & 0x1C))
//		{
//			cell.BridgeInfType = HOUSE_NONE; // clear the ownership
//		}
//	}
//	else
//	{
//		cell.Flag.Composite &= ~(1 << spot_index);
//		if (!(cell.Flag.Composite & 0x1C))
//		{
//			cell.InfType = HOUSE_NONE; //clear the ownership
//		}
//	}
//}
//// FUNCTION: GAMEMD 0x0073F0A0
//MoveType UnitClass::Can_Enter_Cell(CellClass const* cellptr, FacingType dir, int cell_height, CellClass const* cellptr2,
//								   bool use_locomotor_enter_check) const
//{
//	bool bridge = cellptr->IsUnderBridge && (cell_height == -1 || abs(cell_height - cellptr->Height) > 1);
//	unsigned char flags = cellptr->Flag.Composite;
//	bool vehicle = cellptr->Flag.Occupy.Vehicle;
//	HousesType inftype = cellptr->InfType;
//	TubeClass* tunnel = cellptr->Get_Tunnel();
//
//	if (Class->MovementRestrictedTo != LAND_NONE)
//	{
//		if (cellptr->Land_Type() == LAND_TUNNEL)
//		{
//			IsometricTileTypeClass* itptr = IsometricTileTypes[cellptr->ITType];
//			if ((itptr->Width == 5 && itptr->Height == 3) || (itptr->Width == 4 && itptr->Height == 3))
//			{
//				if (cellptr->SubTile != 2)
//					return (MOVE_NO);
//			}
//			else if (((itptr->Width == 3 && itptr->Height == 4) || (itptr->Width == 3 && itptr->Height == 5)) &&
//					cellptr->SubTile != 6)
//			{
//				return (MOVE_NO);
//			}
//		}
//		if (cellptr->Land_Type() != Class->MovementRestrictedTo && cellptr->Land_Type() != LAND_TUNNEL)
//		{
//			if (cellptr->Overlay < OVERLAY_BRIDGEHEAD21 || cellptr->Overlay > OVERLAY_BRIDGEHEAD22 ||
//				cell_height == cellptr->Height)
//				return (MOVE_NO);
//		}
//	}
//	if (dir == FACING_COUNT)
//	{
//		if (tunnel != NULL)
//		{
//			Cell exit = tunnel->Exit;
//			if (exit != Cell(0, 0))
//				return (MOVE_OK);
//		}
//		return (MOVE_NO);
//	}
//	if (tunnel != NULL)
//	{
//		int dist = abs(dir - tunnel->EnterDir);
//		if (dist > 2 && dist < 6 && dir != FACING_NONE)
//			return (MOVE_NO);
//	}
//	FacingType opposite = Facing_Sub(dir, FACING_180);
//	TubeClass* backtunnel = cellptr->Adjacent_Cell(opposite).Get_Tunnel();
//	if (backtunnel != NULL)
//	{
//		int dist = abs(opposite - backtunnel->EnterDir);
//		if (dist > FACING_90 && dist < FACING_270 && dir != FACING_NONE)
//			return (MOVE_NO);
//	}
//	MoveType retval = Can_Reach(cellptr, dir, cell_height, bridge, cellptr2);
//	if (retval == MOVE_NO)
//		return (MOVE_NO);
//	if (cell_height != -1 && cellptr->IsUnderBridge && cell_height == cellptr->Height + BRIDGE_CELL_HEIGHT)
//	{
//		flags = cellptr->BridgeFlag.Composite;
//		vehicle = cellptr->BridgeFlag.Occupy.Vehicle;
//		inftype = cellptr->BridgeInfType;
//	}
//	if (!ScenarioInit && !Map.In_Local_Radar(cellptr) && !Is_Allowed_To_Leave_Map() && IsInPlayfield)
//		return (MOVE_NO);
//	retval = BASECLASS::Can_Enter_Cell(cellptr, dir, cell_height, cellptr2, use_locomotor_enter_check);
//	if (retval == MOVE_NO)
//		return (MOVE_NO);
//
//	if (cellptr->Overlay != OVERLAY_NONE)
//	{
//		OverlayTypeClass const* optr = OverlayTypes[cellptr->Overlay];
//		if (optr->IsCrate && !House->FUN_0050B730() && Session.Type == GAME_NORMAL)
//			return (MOVE_NO);
//		if (optr->IsWall)
//		{
//			if ((optr->IsCrushable && (Class->IsCrusher || Has_Ability(ABILITY_CRUSHER))) ||
//				(optr->IsWall && Class->MZone == MZONE_CRUSHER_ALL))
//			{
//				if (House->Is_Ally(cellptr->Owner))
//				{
//					if (retval < MOVE_FRIENDLY_DESTROYABLE)
//						retval = MOVE_FRIENDLY_DESTROYABLE;
//				}
//			}
//			else
//			{
//				if (Is_Weapon_Equipped())
//				{
//					WarheadTypeClass const* warhead = Get_Class_Weapon_Data(0)->Weapon->WarheadPtr;
//					if (warhead->IsWallDestroyer || (warhead->IsWoodDestroyer && optr->Armor == ARMOR_WOOD))
//					{
//						if (House->Is_Ally(cellptr->Owner))
//						{
//							if (retval < MOVE_FRIENDLY_DESTROYABLE)
//								retval = MOVE_FRIENDLY_DESTROYABLE;
//						}
//						else
//						{
//							if (retval < MOVE_DESTROYABLE)
//								retval = MOVE_DESTROYABLE;
//						}
//					}
//					else
//					{
//						return (MOVE_NO);
//					}
//				}
//				else
//				{
//					return (MOVE_NO);
//				}
//			}
//		}
//	}
//
//	bool crushable = false;
//	ObjectClass* obj = cellptr->Cell_Occupier(bridge);
//	while (obj != NULL)
//	{
//		if (static_cast<ObjectClass const*>(this) != obj)
//		{
//			if (ParasiteImUsing != NULL && ParasiteImUsing->Victim != NULL)
//			{
//				if (obj->Get_Cell() == ParasiteImUsing->Victim->Get_Cell())
//					return (MOVE_OK);
//			}
//			TechnoClass* contact = obj->Is_Techno() ? static_cast<TechnoClass*>(obj) : NULL;
//			if (ContainsLink(contact) && obj->RTTI == RTTI_BUILDING &&
//				!static_cast<BuildingClass*>(obj)->FUN_00458A00(cellptr))
//			{
//				obj = obj->Next;
//				continue;
//			}
//			if (Class->SmallVisceroid && obj->RTTI == RTTI_UNIT && static_cast<UnitClass*>(obj)->Class->SmallVisceroid)
//				return (MOVE_OK);
//			if (obj->RTTI == RTTI_BUILDING)
//			{
//				BuildingClass* building = static_cast<BuildingClass*>(obj);
//				if (Mission == MISSION_ENTER && obj == NavCom && building->Class->UnitAbsorb &&
//					!building->IsBeingWarpedOut())
//					return (MOVE_OK);
//				if (Mission == MISSION_EATEN && obj == NavCom && building->Class->Grinding &&
//					!building->IsBeingWarpedOut())
//					return (MOVE_OK);
//				if (building->Class->Grinding)
//				{
//					ObjectClass* occupier = Map[Cell(Center_Coord())].Cell_Occupier();
//					while (occupier != NULL)
//					{
//						if (occupier == building)
//							return (MOVE_OK);
//						occupier = occupier->Next;
//					}
//				}
//				if (building->Class->IsGate)
//				{
//					if (!building->Is_Gate_Open())
//					{
//						if (building->House->Is_Ally(House))
//						{
//							if (retval < MOVE_CLOSED_GATE)
//								retval = MOVE_CLOSED_GATE;
//						}
//						else
//						{
//							if (!Is_Weapon_Equipped())
//								return (MOVE_NO);
//							if (retval < MOVE_DESTROYABLE)
//								retval = MOVE_DESTROYABLE;
//						}
//					}
//					obj = obj->Next;
//					continue;
//				}
//				if ((building->Class->IsCanUnitRepair || building->Class->Bunker) &&
//					cellptr->Cell_Building() == building && !building->FUN_00458A00(cellptr))
//				{
//					obj = obj->Next;
//					continue;
//				}
//				if (building->Class->IsInvisibleInGame)
//				{
//					obj = obj->Next;
//					continue;
//				}
//				if (building->Class->IsLaserFence &&
//					(building->LaserFenceFrame == 12 || building->LaserFenceFrame == 8))
//				{
//					obj = obj->Next;
//					continue;
//				}
//				if (building->Class->IsFirestormWall)
//				{
//					if (building->House->FirestormDefenseActivated)
//						return (MOVE_NO);
//					obj = obj->Next;
//					continue;
//				}
//				if (building->Class->IsBibbed)
//				{
//					if (Map[Adjacent_Cell(cellptr->CellID, FACING_E)].Cell_Building() != building)
//					{
//						obj = obj->Next;
//						continue;
//					}
//				}
//			}
//			if (Mission == MISSION_ENTER && obj == NavCom && obj->RTTI == RTTI_UNIT)
//				return (MOVE_OK);
//			if (Mission == MISSION_GUARD_AREA && ArchiveTarget == obj)
//				return (MOVE_NO);
//			FootClass* foot;
//			if (obj->AbstractFlags & 4)
//			{
//				foot = static_cast<FootClass*>(obj);
//			}
//			else
//			{
//				foot = NULL;
//			}
//			bool is_moving =
//				foot != NULL && (foot->NavCom || foot->PrimaryFacing.Is_Rotating() || foot->Locomotion->Is_Moving());
//			if (House->Is_Ally(obj))
//			{
//				if (is_moving)
//				{
//					struct CollisionFacings
//					{
//						int Self;
//						int Other;
//					} facings;
//					facings.Self = PrimaryFacing.Current().As_Dir8();
//					DirType reverse = static_cast<FootClass*>(obj)->PrimaryFacing.Current().Right_180();
//					facings.Other = reverse.As_Dir8();
//					DirType direction = ::Direction(PositionCoord, obj->PositionCoord);
//					if (facings.Self == facings.Other &&
//						::Distance(Center_Coord(), obj->Center_Coord()) <= 2 * CELL_LEPTON - 1 &&
//						direction.As_Dir8() == facings.Self)
//						return (MOVE_NO);
//					if ((foot->IsOccupyingCell && foot->RTTI != RTTI_INFANTRY) ||
//						foot->Locomotion->Will_Jump_Tracks())
//					{
//						if (retval < MOVE_MOVING_BLOCK)
//							retval = MOVE_MOVING_BLOCK;
//					}
//				}
//				else
//				{
//					if (obj->RTTI == RTTI_BUILDING)
//						return (MOVE_NO);
//					if (retval < MOVE_TEMP)
//						retval = MOVE_TEMP;
//				}
//			}
//			else
//			{
//				TechnoClass const* techno = Dynamic_Cast<TechnoClass const*>((AbstractClass const*)obj);
//				if (techno != NULL && techno->Cloak == CLOAKED)
//				{
//					if (retval < MOVE_CLOAK)
//						retval = MOVE_CLOAK;
//				}
//				else
//				{
//					if ((Class->IsCrusher || Has_Ability(ABILITY_CRUSHER)) && obj->IsCrushable((TechnoClass*)this))
//					{
//						if (!House->Is_Ally(obj))
//							crushable = true;
//					}
//					else
//					{
//						if (Get_Class_Weapon_Data(0)->Weapon == NULL && !Class->IsTrain)
//							return (MOVE_NO);
//						switch (obj->Fetch_RTTI())
//						{
//						case RTTI_TERRAIN:
//						{
//							int which = What_Weapon_Should_I_Use(obj);
//							WeaponTypeClass const* weapon = Get_Class_Weapon_Data(which)->Weapon;
//							if (weapon == NULL || weapon->WarheadPtr == NULL || !weapon->WarheadPtr->IsWoodDestroyer)
//								return (MOVE_NO);
//						}
//						default:
//							if (retval < MOVE_DESTROYABLE)
//								retval = MOVE_DESTROYABLE;
//							break;
//						case RTTI_BUILDING:
//							if (static_cast<BuildingClass*>(obj)->Class->IsBridgeRepairHut)
//								return (MOVE_NO);
//							if (retval < MOVE_DESTROYABLE)
//								retval = MOVE_DESTROYABLE;
//							break;
//						}
//					}
//				}
//			}
//		}
//		else
//		{
//			vehicle = false;
//			flags &= ~0x20;
//		}
//		obj = obj->Next;
//	}
//	if (!bridge && Ground[cellptr->Land_Type()].Cost[Class->Speed] == 0)
//		return (MOVE_NO);
//	if (retval == MOVE_OK && !crushable && (flags & 0x3F))
//	{
//		if (vehicle)
//		{
//			retval = MOVE_MOVING_BLOCK;
//		}
//		else
//		{
//			if (inftype != HOUSE_NONE && House->Is_Ally(inftype))
//			{
//				retval = MOVE_MOVING_BLOCK;
//			}
//			else
//			{
//				if (!Class->IsCrusher && !Has_Ability(ABILITY_CRUSHER))
//				{
//					if (Class->IsTrain || (Get_Class_Weapon_Data(0)->Weapon != NULL &&
//						Get_Class_Weapon_Data(0)->Weapon->Bullet->IsAntiGround))
//					{
//						retval = MOVE_DESTROYABLE;
//					}
//					else
//					{
//						return (MOVE_NO);
//					}
//				}
//			}
//		}
//	}
//	if (retval == MOVE_OK && crushable && vehicle)
//	{
//		if (cellptr->Cell_Unit() == NULL || !cellptr->Cell_Unit()->IsCrushable((TechnoClass*)this))
//			return (MOVE_MOVING_BLOCK);
//	}
//	return (retval);
//}
//
//// FUNCTION: GAMEMD 0x0051BF90
//MoveType InfantryClass::Can_Enter_Cell(CellClass const* cellptr, FacingType dir, int cell_height, CellClass const* adj_cellptr, bool) const
//{
//	bool isbridge = cellptr->IsUnderBridge && (cell_height == -1 || abs(cell_height - cellptr->Height) > 1);
//	unsigned char flag = cellptr->Flag.Composite;
//	bool vehicleflag = cellptr->Flag.Occupy.Vehicle;
//	HousesType inftype = cellptr->InfType;
//
//	TubeClass* tube = cellptr->Get_Tunnel();
//
//	if (dir == FACING_COUNT)
//	{
//		if (tube != NULL && Cell(tube->Exit) != Cell(tube->Enter))
//		{
//			return(MOVE_OK);
//		}
//		return(MOVE_NO);
//	}
//
//	if (tube != NULL)
//	{
//		int a = abs(dir - tube->EnterDir);
//		if (a > 2 && a < 6 && dir != FACING_NONE)
//		{
//			return(MOVE_NO);
//		}
//	}
//
//	TubeClass* tube_adj = cellptr->Adjacent_Cell(Facing_Sub(dir, FACING_180)).Get_Tunnel();
//	if (tube_adj != NULL)
//	{
//		int a = abs(Facing_Sub(dir, FACING_180) - tube_adj->EnterDir);
//		if (a > 2 && a < 6 && dir != FACING_NONE)
//		{
//			return(MOVE_NO);
//		}
//	}
//
//	if (cell_height - cellptr->Height > 4)
//	{
//		return(MOVE_OK);
//	}
//
//	if (Can_Reach(cellptr, dir, cell_height, isbridge, adj_cellptr) == MOVE_NO)
//	{
//		return(MOVE_NO);
//	}
//
//	if (cell_height != -1 && cellptr->IsUnderBridge && cell_height == cellptr->Height + BRIDGE_CELL_HEIGHT)
//	{
//		flag = cellptr->BridgeFlag.Composite;
//		vehicleflag = cellptr->BridgeFlag.Occupy.Vehicle;
//		inftype = cellptr->BridgeInfType;
//	}
//
//	if (IsInPlayfield && !ScenarioInit && !Map.In_Local_Radar(cellptr) && !Is_Allowed_To_Leave_Map())
//	{
//		return(MOVE_NO);
//	}
//
//	MoveType retval = MOVE_OK;
//
//	if (cellptr->Overlay != OVERLAY_NONE)
//	{
//		OverlayTypeClass const& otype = *OverlayTypes[cellptr->Overlay];
//
//		if (otype.IsCrate && !House->FUN_0050B730())
//		{
//			return(MOVE_NO);
//		}
//
//		if (otype.IsWall)
//		{
//			if ((cellptr->OverlayData / 16) != otype.DamageLevels)
//			{
//				if (Is_Weapon_Equipped() && PrimaryWeapon->Is_Wall_Destroyer())
//				{
//					if (House->Is_Ally(cellptr->Owner))
//					{
//						retval = MOVE_FRIENDLY_DESTROYABLE;
//					}
//					else
//					{
//						retval = MOVE_DESTROYABLE;
//					}
//				}
//				else
//				{
//					return(MOVE_NO);
//				}
//			}
//		}
//	}
//
//	int trynum = 0;
//	ObjectClass* obj = cellptr->Cell_Occupier(isbridge);
//	while (obj != NULL)
//	{
//
//		if (obj != (ObjectClass*)this)
//		{
//
//			if (ParasiteImUsing != NULL && ParasiteImUsing->Victim != NULL)
//			{
//				if (obj->Get_Cell() == ParasiteImUsing->Victim->Get_Cell())
//				{
//					return(MOVE_OK);
//				}
//			}
//
//			if (SlaveOwner != NULL && SlaveOwner->SlaveManager != NULL && obj == SlaveOwner && SlaveOwner->SlaveManager->FUN_006B0880((TechnoClass*)this, (CellClass*)cellptr))
//			{
//				vehicleflag = false;
//				obj = obj->Next;
//				continue;
//			}
//
//			if (!obj->IsBeingWarpedOut() &&
//				(Get_Mission() == MISSION_ENTER || Get_Mission() == MISSION_CAPTURE || Get_Mission() == MISSION_EATEN ||
//					(Get_Mission() == MISSION_SABOTAGE && Class->IsBomber) ||
//					((Get_Mission() == MISSION_GUARD_AREA || Get_Mission() == MISSION_PATROL || Get_Mission() == MISSION_GUARD) && Class->IsEngineer)))
//			{
//				if (obj == NavCom || (&Map[(Coord const&)obj->PositionCoord] == NavCom || obj == TarCom))
//				{
//					if (!obj->IsIronCurtained())
//					{
//						float cost = Ground[cellptr->Land_Type()].Cost[Class->Speed];
//						bool blocked = !IsTethered && !isbridge;
//						if (blocked && cost == 0)
//						{
//							return(MOVE_NO);
//						}
//						return(MOVE_OK);
//					}
//					return(MOVE_NO);
//				}
//				BuildingClass* building = cellptr->Cell_Building();
//				if (building != NULL && obj != building)
//				{
//					if (building == NavCom)
//					{
//						obj = obj->Next;
//						continue;
//					}
//
//					if (&Map[building->Center_Coord()] == NavCom || building == TarCom)
//					{
//						obj = obj->Next;
//						continue;
//					}
//				}
//			}
//
//			if (Get_Mission() == MISSION_GUARD_AREA && ArchiveTarget == obj && ArchiveTarget->Fetch_RTTI() == RTTI_UNIT)
//			{
//				return(MOVE_NO);
//			}
//
//			if (Class->IsVehicleThief && obj->IsStrange() && NavCom == obj && !obj->Techno_Type_Class()->IsTrain)
//			{
//				return(MOVE_OK);
//			}
//
//			if (obj->Fetch_RTTI() == RTTI_BUILDING)
//			{
//				BuildingClass* building = (BuildingClass*)obj;
//				if (building->Class->IsInvisibleInGame)
//				{
//					obj = obj->Next;
//					continue;
//				}
//
//				if (building->Class->IsLaserFence && (building->LaserFenceFrame == 12 || building->LaserFenceFrame == 8))
//				{
//					obj = obj->Next;
//					continue;
//				}
//
//				if (building->Class->IsFirestormWall)
//				{
//					if (building->House->FirestormDefenseActivated)
//					{
//						return(MOVE_NO);
//					}
//					obj = obj->Next;
//					continue;
//				}
//
//				if (building->Class->IsGate)
//				{
//					if (!building->Is_Gate_Open())
//					{
//						if (building->House->Is_Ally(House))
//						{
//							if (retval < MOVE_CLOSED_GATE)
//							{
//								retval = MOVE_CLOSED_GATE;
//							}
//						}
//						else
//						{
//							if (!Is_Weapon_Equipped())
//							{
//								return(MOVE_NO);
//							}
//							if (retval < MOVE_DESTROYABLE)
//							{
//								retval = MOVE_DESTROYABLE;
//							}
//						}
//					}
//					obj = obj->Next;
//					continue;
//				}
//			}
//
//			if (Get_Mission() == MISSION_ENTER && obj == NavCom && IsTethered)
//			{
//				return(MOVE_OK);
//			}
//
//			if (House->Is_Ally(obj) || ScenarioInit)
//			{
//				switch ((RTTIType)obj->Fetch_RTTI())
//				{
//				case RTTI_UNIT:
//					if (((UnitClass*)obj)->Locomotion->Is_Moving() || ((UnitClass*)obj)->NavCom != NULL)
//					{
//						if (((UnitClass*)obj)->IsOccupyingCell || ((UnitClass*)obj)->Locomotion->Will_Jump_Tracks())
//						{
//							if (retval < MOVE_MOVING_BLOCK) retval = MOVE_MOVING_BLOCK;
//						}
//					}
//					else
//					{
//						if (retval < MOVE_TEMP) retval = MOVE_TEMP;
//					}
//					break;
//
//				case RTTI_AIRCRAFT:
//				case RTTI_BUILDING:
//					return(MOVE_NO);
//
//				case RTTI_INFANTRY:
//					if (!((InfantryClass*)obj)->Locomotion->Is_Moving())
//					{
//						trynum++;
//					}
//					break;
//
//				default:
//					break;
//				}
//
//			}
//			else
//			{
//				TechnoClass* tech = Dynamic_Cast<TechnoClass*>(obj);
//				if (tech == NULL || tech->Cloak != CLOAKED)
//				{
//
//					RTTIType rtti = obj->Fetch_RTTI();
//
//					if (Combat_Damage(-1) <= 0 && rtti != RTTI_TERRAIN) return(MOVE_NO);
//
//					switch (rtti)
//					{
//					case RTTI_TERRAIN:
//						break;
//
//					case RTTI_INFANTRY:
//						if (obj->IsDisguisedAs(House))
//						{
//							retval = MOVE_TEMP;
//						}
//						break;
//
//					case RTTI_BUILDING:
//						if (((BuildingClass*)obj)->Class->IsBridgeRepairHut)
//						{
//							return(MOVE_NO);
//						}
//						if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
//						break;
//
//					default:
//						if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
//						break;
//					}
//				}
//				else
//				{
//					if (retval < MOVE_CLOAK) retval = MOVE_CLOAK;
//				}
//			}
//		}
//
//		obj = obj->Next;
//	}
//
//	if (!IsTethered && !isbridge && Ground[cellptr->Land_Type()].Cost[Class->Speed] == 0)
//	{
//		return(MOVE_NO);
//	}
//
//	if (retval == MOVE_OK && vehicleflag)
//	{
//		return(MOVE_MOVING_BLOCK);
//	}
//
//	if (inftype != HOUSE_NONE)
//	{
//		if (House->Is_Ally(inftype))
//		{
//			if ((flag & 0x1C) == 0x1C)
//			{
//				if (retval < MOVE_MOVING_BLOCK)
//				{
//					if (trynum == 3)
//					{
//						retval = MOVE_TEMP;
//					}
//					else
//					{
//						retval = MOVE_MOVING_BLOCK;
//					}
//				}
//			}
//		}
//		else
//		{
//			if (Combat_Damage(-1) > 0)
//			{
//				if (retval < MOVE_DESTROYABLE)
//				{
//					retval = MOVE_DESTROYABLE;
//				}
//			}
//			else
//			{
//				return(MOVE_NO);
//			}
//		}
//	}
//
//	if (retval == MOVE_OK && (flag & 0x1C) == 0x1C)
//	{
//		return(MOVE_NO);
//	}
//
//	return(retval);
//}
