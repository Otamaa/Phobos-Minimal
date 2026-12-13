#include "Body.h"
#include "Trajectories/PhobosTrajectory.h"

#include <Ext/Aircraft/Body.h>
#include <Ext/BulletType/Body.h>
#include <Ext/WarheadType/Body.h>
#include <Ext/Building/Body.h>
#include <Ext/SWType/Body.h>
#include <Ext/SWType/NewSuperWeaponType/NuclearMissile.h>
#include <Ext/House/Body.h>
#include <Ext/Anim/Body.h>
#include <Ext/Rules/Body.h>
#include <Ext/Super/Body.h>
#include <Ext/WeaponType/Body.h>

#include <Utilities/Macro.h>
#include <Utilities/Patch.h>

#include <RadarEventClass.h>
#include <Ion.h>		
enum class BouncePhaseResult { ContinueVanilla, KeepFlying, ForceDetonate };
enum class ImpactType : int { None, Normal, Edge };

// missile_maths @ 0x5B20F0
//
// External symbols referenced (cross-reference with IDA):
//   stru_ABEF10  → CoordStruct empty sentinel
//   dword_ABEF44 → bridge Z addend       (UNRESOLVED — see VERIFY below)
//   dword_ABEF50 → leptons per cruise lvl (UNRESOLVED — see VERIFY below)
//   MouseClass Map @ 0x87F7E8 → global Map instance

int __fastcall missile_maths(
	CoordStruct* pCoordTo,
	VelocityClass* pVeloc,
	CoordStruct* pCoordFrom,
	DirStruct* pInputDir,
	bool           inair,
	bool           airburst,
	bool           veryhigh,
	bool           level)
{
	// ── BRANCH A: ballistic-only (pCoordFrom == empty sentinel) ───────
	// ORIG: cmp against stru_ABEF10.{X,Y,Z} @ 0x5B2106-0x5B2134
	if (!pCoordFrom->IsValid())   // ORIG: stru_ABEF10
	{
		DirStruct currentPitch = pVeloc->GetDirectionFromXY();
		DirStruct newPitch = currentPitch;
		DirStruct pitchTarget { 0x2000 };    // ORIG: literal 0x2000 @ 0x5B2182
		newPitch.Func_5B29C0(pitchTarget, *pInputDir);

		const double totalSpeed = pVeloc->Length();
		const double currentPitchRad = currentPitch.GetRad();

		if (currentPitchRad != 0.0)          // ORIG: fcomp FLOAT_0_0 @ 0x5B21FF
		{
			const double c = Math::cos(currentPitchRad);
			pVeloc->X /= c;
			pVeloc->Y /= c;
		}

		const double newPitchRad = newPitch.GetRad();
		const double cosNew = Math::cos(newPitchRad);
		const double sinNew = Math::sin(newPitchRad);

		pVeloc->X *= cosNew;
		pVeloc->Y *= cosNew;
		pVeloc->Z = sinNew * totalSpeed;

		pCoordTo->operator+=(pVeloc->ToCoord());

		return static_cast<int>(pVeloc->Length());
	}

	// ── BRANCH B: homing toward pCoordFrom ─────────────────────────────
	pCoordTo->operator+=(pVeloc->ToCoord());

	const int distance3D = static_cast<int>((pCoordTo->operator-(*pCoordFrom)).Length());
	const Point2D pTo2D { pCoordTo->X,   pCoordTo->Y };
	const Point2D pFrom2D { pCoordFrom->X, pCoordFrom->Y };
	const int distance2D = static_cast<int>((pTo2D - pFrom2D).Length());

	CoordStruct deltaToTarget = pCoordFrom ->operator-(*pCoordTo);

	VelocityClass vToTarget = VelocityClass::CoordToVel(deltaToTarget);

	// ── Yaw correction ────────────────────────────────────────────────
	DirStruct currentHeading { -pVeloc->Y,    pVeloc->X };
	DirStruct targetHeading { -vToTarget.Y, vToTarget.X };

	DirStruct newHeading = currentHeading;
	newHeading.Func_5B29C0(targetHeading, *pInputDir);

	pVeloc->SetXIfZeroXY();

	const double horizontalSpeed = pVeloc->LengthXY();
	const double newHeadingRad = newHeading.GetRad();

	pVeloc->X = Math::cos(newHeadingRad) * horizontalSpeed;
	pVeloc->Y = -Math::sin(newHeadingRad) * horizontalSpeed;

	DirStruct newPitch = pVeloc->GetDirectionFromXY();

	// ── Lookahead skip test ───────────────────────────────────────────
	// ORIG @ 0x5B2604-0x5B2638:
	//   inair                                            (bool_1)
	//   OR (!airburst && a3.X <= (veryhigh?6:3)<<8)      (bool_2, bool_4)
	//   OR (((*pInputDir>>7)+1)>>1) <= 1                 — Pattern 9
	const int  closeThreshold = (veryhigh ? 6 : 3) << 8;          // ORIG: literals 6/3 @ 0x5B2619, shl 8 @ 0x5B261C
	const bool tinyTurnRate = pInputDir->GetFacing<256>() <= 1; // ORIG: shr 7, +1, shr 1, cmp 1 @ 0x5B2629-0x5B2635
	const bool skipLookahead = inair
		|| (!airburst && distance2D <= closeThreshold)
		|| tinyTurnRate;

	if (skipLookahead)
	{
		if (!level)
		{
			DirStruct halfStep = *pInputDir;
			halfStep += DirStruct { 0x100 }; // ORIG: literal 0x100 @ 0x5B28B6 (minimum turn floor)
			halfStep /= 2;

			DirStruct pitchToTarget = vToTarget.GetDirectionFromXY();
			newPitch.Func_5B29C0(pitchToTarget, halfStep);
		}
	}
	else
	{
		// ── Cruise lookahead ──────────────────────────────────────────
		// ORIG @ 0x5B267B-0x5B2690: 6 * vx, 6 * vy, 6 * vz via lea+shl
		const CoordStruct futurePos {
			pCoordTo->X + 6 * static_cast<int>(pVeloc->X),     // ORIG: literal 6 (lookahead ticks)
			pCoordTo->Y + 6 * static_cast<int>(pVeloc->Y),
			pCoordTo->Z + 6 * static_cast<int>(pVeloc->Z)
		};

		// ORIG: MouseClass Map @ 0x87F7E8, MapClass__Get_Z_Pos call @ 0x5B26DC
		int terrainZ = MapClass::Instance->GetCellFloorHeight(futurePos);

		// ORIG: MapClass::operator[] @ 0x5B26ED, test ch,1 on +0x140 byte
		CellClass* pCell = MapClass::Instance->GetCellAt(futurePos);
		if (pCell->ContainsBridgeHead())
		{
			// ─────────────────────────────────────────────────────────
			// !!! UNRESOLVED ENGINE GLOBAL #1 !!!
			// ORIG: dword_ABEF44 @ 0x5B26FD
			//   add edi, dword_ABEF44
			// Bridge Z addend. I named it BridgeHeight as a placeholder.
			// VERIFY: replace with the real symbol from your tree, or
			// import via #include & extern decl.
			// ─────────────────────────────────────────────────────────
			terrainZ += CellClass::BridgeHeight; // ORIG: dword_ABEF44
		}

		// ORIG @ 0x5B2703-0x5B272D: cdq/sar 8 = signed div by 256
		int cruiseLevel = distance3D / 256;
		if (airburst || veryhigh)  cruiseLevel = 10;  // ORIG: literal 10 @ 0x5B272D
		else if (cruiseLevel >= 5) cruiseLevel = 5;   // ORIG: literal 5  @ 0x5B2721, 0x5B2726

		if (!level)
		{
			// ─────────────────────────────────────────────────────────
			// !!! UNRESOLVED ENGINE GLOBAL #2 !!!
			// ORIG: dword_ABEF50 @ 0x5B273D, 0x5B2762, 0x5B27F1
			//   imul eax, dword_ABEF50          ← used as multiplier
			//   mov  edi, dword_ABEF50          ← then /2 for half-band
			// Leptons per cruise level. Used in THREE places below.
			// I named it LEPTONS_PER_LEVEL as a placeholder. Likely
			// candidates: Game::CellHeightInLeptons (=96 in vanilla),
			// RulesClass::Instance->MissileCruiseStep, or similar.
			// VERIFY: replace with the real symbol.
			// ─────────────────────────────────────────────────────────
			const int LEPTONS_PER_LEVEL = Unsorted::LevelHeight; // ORIG: dword_ABEF50

			const int currentZ = pCoordTo->Z;
			// ORIG: imul eax,dword_ABEF50 @ 0x5B273D
			const int aboveCruiseBy = currentZ
				- LEPTONS_PER_LEVEL * cruiseLevel
				- terrainZ;

			// Z dead-zone snap.  ORIG: cmp ecx,0FFFFFFECh / cmp 14h @ 0x5B274D-0x5B275A
			if (aboveCruiseBy < -20)        // ORIG: -20 (0xFFFFFFEC)
				pCoordTo->Z = currentZ + 18; // ORIG: +0x12 @ 0x5B2752
			else if (aboveCruiseBy > 20)     // ORIG: +20 (0x14)
				pCoordTo->Z = currentZ - 18; // ORIG: -0x12 (0xFFFFFFEE) @ 0x5B275C

			DirStruct halfStep = *pInputDir;
			halfStep /= 2;

			// ORIG @ 0x5B2762-0x5B276F: edi=dword_ABEF50; eax=edi; cdq;
			//   sub eax,edx; sar eax,1; neg eax → -(dword_ABEF50/2 rounded)
			// Then cmp v73,eax (jge → upper branch)
			if (aboveCruiseBy < -LEPTONS_PER_LEVEL / 2) // ORIG: dword_ABEF50/-2 @ 0x5B2762-0x5B276F
			{
				DirStruct pitchUp { 0x2000 };           // ORIG: literal 0x2000 @ 0x5B2778
				newPitch.Func_5B29C0(pitchUp, halfStep);
			}
			// ORIG @ 0x5B27F1-0x5B27F8: same dword_ABEF50/2 but positive
			else if (aboveCruiseBy > LEPTONS_PER_LEVEL / 2) // ORIG: dword_ABEF50/2 @ 0x5B27F1
			{
				DirStruct pitchDown { 0x4800 };         // ORIG: literal 0x4800 @ 0x5B27FF
				newPitch.Func_5B29C0(pitchDown, halfStep);
			}
			else
			{
				DirStruct pitchLevel { 0x4000 };        // ORIG: literal 0x4000 @ 0x5B2875
				newPitch.Func_5B29C0(pitchLevel, halfStep);
			}
		}
	}

	// ORIG: VelocityStruct_5B2A30 @ 0x5B28EC
	pVeloc->SetPitch(&newPitch);

	// ORIG @ 0x5B28F8-0x5B290F: airburst → Z=0, else sar 2 (signed /4)
	if (airburst)
		deltaToTarget.Z = 0;
	else
		deltaToTarget.Z /= 4;

	// ORIG: CoordStruct__Distance @ 0x5B2917
	return static_cast<int>(deltaToTarget.Length());
}

#include <CellClass.h>
#include <MapClass.h>
#include <RulesClass.h>
#include <FootClass.h>
#include <BuildingClass.h>
#include <HouseClass.h>
#include <AnimClass.h>
#include <AnimTypeClass.h>
#include <ScenarioClass.h>
#include <TacticalClass.h>
#include <Matrix3D.h>
#include <Unsorted.h>
#include <Notifications.h>

//#pragma optimize("", off )


#define CXYZ(c) (c).X, (c).Y, (c).Z

// ============================================================================
//  FakeBulletClass::_AI  -- split into assessable lambdas
//
//  Flow:
//     1. Trajectory pre-pass          (Phobos only)
//     2. Common prelude               (intercept, owner, laser trails, anims)
//     3. Motion step                  Homing | Vertical | Ballistic
//        + CollisionChecks            (Vertical and Ballistic only)
//     4. Detonate / ResolveImpact     (shared tail)
//
//  Steps never resolve the impact themselves. They only mutate StepState.
//  The dispatcher at the bottom decides what happens next.
// ============================================================================
void FakeBulletClass::_AI()
{
	this->ObjectClass::Update();

	if (!this->IsAlive)
		return;

	auto pExt = this->_GetExtData();
	auto pTypeExt = this->_GetTypeExtData();

	// ========================================================================
	//  Local types
	// ========================================================================
	enum class MotionKind { Homing, Vertical, Ballistic };

	struct StepState
	{
		CoordStruct coord;
		VelocityClass vel;                       // working velocity (ballistic / collision)
		ImpactType impact = ImpactType::None;
		const char* tag = "none";                // debug: who produced the final state
		bool forced = false;
		bool collided = false;                   // target-cell / footprint hit
		bool detonateNow = false;                // trajectory asked for Detonate, skip ResolveImpact
		bool finished = false;                   // bullet already handled, stop the update
	};

	struct BallisticContact
	{
		int groundZ = 0;
		int groundBias = 0;
		bool fellThrough = false;
		bool risenThrough = false;
		bool hitBuilding = false;
		bool belowGround = false;

		bool HasContact() const
		{
			return belowGround || fellThrough || risenThrough || hitBuilding;
		}
	};

	// ========================================================================
	//  Debug helper: dump every coordinate flavour of the current target
	//  NOTE: add it to the capture list of any lambda that calls it.
	// ========================================================================
	[[maybe_unused]] auto DebugLogTargetCoords = [this](const char* tag)
		{
			if (!this->Target)
			{
				Debug::LogInfo("[B{:X} f{}]  {} target=null TargetCoords=({},{},{})", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), tag, CXYZ(this->TargetCoords));
				return;
			}

			const CoordStruct getCoords = this->Target->GetCoords();
			const CoordStruct center = this->Target->GetCenterCoords();
			CoordStruct moving = getCoords;
			if (auto pObj = flag_cast_to<ObjectClass*>(this->Target))
				moving = pObj->GetTargetCoords();

			Debug::LogInfo("[B{:X} f{}]  {} target={:X} what={} TargetCoords=({},{},{}) GetCoords=({},{},{}) Center=({},{},{}) TargetCoordsFn=({},{},{})",
				reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
				tag, reinterpret_cast<std::uintptr_t>(this->Target),
				static_cast<int>(this->Target->WhatAmI()),
				CXYZ(this->TargetCoords), CXYZ(getCoords), CXYZ(center), CXYZ(moving));
		};

	// ========================================================================
	//  Small shared helper
	// ========================================================================
	auto FlagImpact = [](StepState& s)
		{
			s.impact = ImpactType::Normal;
			s.forced = true;
		};

	// ########################################################################
	//  TAIL
	// ########################################################################

	// ------------------------------------------------------------------------
	//  Detonate parts
	// ------------------------------------------------------------------------

	// Hook 0x467E59 — NukeBall
	auto ApplyNukeBall = [this, pExt]()
		{
			auto pWarheadExt = WarheadTypeExtContainer::Instance.Find(this->WH);
			bool allowFlash = true;

			if (pExt->NukeSW && !this->WH->NukeMaker)
			{
				SW_NuclearMissile::CurrentNukeType = pExt->NukeSW;

				if (this->GetHeight() < 0)
					this->SetHeight(0);

				auto pSWTypeExt = SWTypeExtContainer::Instance.Find(pExt->NukeSW);

				if (pSWTypeExt->SW_RadarEvent)
				{
					auto coords = this->GetMapCoords();
					RadarEventClass::Create(RadarEventType::SuperweaponActivated, coords);
				}

				if (pSWTypeExt->Lighting_Enabled.isset())
					allowFlash = pSWTypeExt->Lighting_Enabled.Fetch();
			}

			const auto duration = pWarheadExt->NukeFlashDuration.Get();
			if (!allowFlash || duration <= 0)
				return;

			NukeFlash::Status = NukeFlashStatus::FadeIn;
			ScenarioClass::Instance->AmbientTimer.Start(1);

			NukeFlash::StartTime = Unsorted::CurrentFrame.get();
			NukeFlash::Duration = duration;

			SWTypeExtData::ChangeLighting(pExt->NukeSW ? pExt->NukeSW : nullptr);
			MapClass::Instance->RedrawSidebar(1);
		};

	// true => bullet is parked on the PreImpact anim, explode later
	auto TryParkOnPreImpactAnim = [this, pExt](const CoordStruct& coord) -> bool
		{
			auto pWarheadExt = WarheadTypeExtContainer::Instance.Find(this->WH);
			auto pPreImpact = pWarheadExt->PreImpactAnim.Get();

			if (!pPreImpact)
				return false;

			//Debug::LogInfo("[B{:X} f{}]  DETONATE PreImpactAnim present -> bullet will park at Location=({},{},{})",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	CXYZ(this->Location));

			CoordStruct animCoord = this->Location;
			int zadjust = -15;

			AnimClass* pNewAnim = GameCreate<AnimClass>(
				pPreImpact, &animCoord,
				/*timedelay*/ 0, /*loop*/ 1,
				/*animflags*/ AnimFlag::AnimFlag_2000
							| AnimFlag::AnimFlag_400
							| AnimFlag::AnimFlag_200,
				/*zadjust*/ zadjust, /*reverse*/ 0);

			// anim creation failed -> fall through to normal explode
			if (!pNewAnim)
				return false;

			AnimExtData::SetAnimOwnerHouseKind(pNewAnim, pExt->Owner, nullptr, false);
			this->NextAnim = pNewAnim;
			this->SpawnNextAnim = true;
			PointerExpiredNotification::NotifyInvalidAnim->Array.push_back(this);
			this->LastMapCoords = CellClass::Coord2Cell(coord);
			return true;
		};

	// ------------------------------------------------------------------------
	//  Detonate  (0x467E53)  ==  Bullet_Explodes(forced); Delete_Me();
	// ------------------------------------------------------------------------
	auto Detonate = [this, pExt, ApplyNukeBall, TryParkOnPreImpactAnim]
	([[maybe_unused]] const char* tag, bool forced, const CoordStruct& coord)
		{
			//Debug::LogInfo("[B{:X} f{}]  DETONATE via={} forced={} coord=({},{},{}) Location=({},{},{}) height={} speed={:.2f} distTraveled={:.2f} range={}",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	tag, forced, CXYZ(coord), CXYZ(this->Location), this->GetHeight(),
			//	this->Velocity.Length(), pExt->DistanceTraveled, this->Range);
			//DebugLogTargetCoords("DETONATE target");

			// Hook 0x467E53 — PreDetonation_Trajectories
			if (auto& pTraj = pExt->Trajectory)
				pTraj->OnAIPreDetonate();

			ApplyNukeBall();

			if (TryParkOnPreImpactAnim(coord))
				return;

			this->Explode(forced);
			this->UnInit();
			this->LastMapCoords = CellClass::Coord2Cell(coord);
		};

	// ------------------------------------------------------------------------
	//  ResolveImpact parts
	// ------------------------------------------------------------------------

	// Hook 0x467B94 — Ranged (distance / range budget)
	auto ApplyRangedLimit = [this, pExt](StepState& s)
		{
			if (!this->Type->Ranged)
				return;

			CoordStruct crdOld = this->GetCoords();

			int maxRange = this->Range;
			bool useAresBehavior = true;

			if (this->WeaponType)
			{
				auto pWeaponExt = WeaponTypeExtContainer::Instance.Find(this->WeaponType);

				useAresBehavior = pWeaponExt->ProjectileRange_UseAresBehaviour;

				if (!useAresBehavior && maxRange > 0 && this->Owner &&
					pWeaponExt->ProjectileRange_ApplyModifiers
					.Get(FakeRulesClass::Instance->ProjectileRange_ApplyModifiers))
				{
					maxRange = WeaponTypeExtData::GetRangeWithModifiers(this->WeaponType, this->Owner, maxRange);
				}
			}

			auto distance = s.coord.DistanceFrom(crdOld);
			[[maybe_unused]] const bool forcedBefore = s.forced;

			if (!useAresBehavior)
			{
				pExt->DistanceTraveled += distance;
				s.forced |= pExt->DistanceTraveled >= (double)maxRange;
			}
			else
			{
				this->Range -= static_cast<int>(distance);
				if (this->Range <= 0)
					s.forced = true;
			}

			//Debug::LogInfo("[B{:X} f{}]  TAIL ranged: aresMode={} maxRange={} step={:.2f} distTraveled={:.2f} Range={} forced {}->{}",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	useAresBehavior, maxRange, distance, pExt->DistanceTraveled, this->Range, forcedBefore, s.forced);
		};

	// Hook 0x467B94 — Firestorm. true => bullet removed, stop the update
	auto HitsFirestormWall = [this, pExt](StepState& s) -> bool
		{
			if (!HouseExtContainer::Instance.IsAnyFirestormActive || this->Type->IgnoresFirestorm)
				return false;

			auto pBld = MapClass::Instance->GetCellAt(s.coord)->GetBuilding();
			if (!pBld)
				return false;

			HouseClass* pOwner = this->Owner
				? this->Owner->Owner
				: pExt->Owner;

			if (WarheadTypeExtContainer::Instance
				.Find(FakeRulesClass::Instance()->FirestormWarhead.Get(
					RulesClass::Instance->C4Warhead))
				->CanAffectHouse(pBld->Owner, pOwner))
			{
				pOwner = nullptr;
			}

			if (!BuildingExtData::IsActiveFirestormWall(pBld, pOwner))
				return false;

			//Debug::LogInfo("[B{:X} f{}]  TAIL firestorm wall hit -> removed", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
			BuildingExtData::ImmolateVictim(pBld, this, false);
			BulletExtData::HandleBulletRemove(this,
				ScenarioClass::Instance->Random.RandomBool(), true);

			this->LastMapCoords = CellClass::Coord2Cell(s.coord);
			return true;
		};

	// decomp: if (!forced) { forced = Is_Forced_To_Explode(cur); } if (forced && height < 0) height = 0;
	auto ApplyForcedExplosionCheck = [this, pExt](StepState& s)
		{
			bool obstacleHandled = false;

			if (auto& pTraj = pExt->Trajectory)
			{
				if (pTraj->OnHandleObstacleCheck())
					obstacleHandled = true;
			}

			if (obstacleHandled)
				return;

			if (!s.forced)
			{
				CoordStruct probe = this->Location;
				s.forced = this->_Is_Forced_To_Explode(probe);
				//Debug::LogInfo("[B{:X} f{}]  TAIL IsForceToExplode -> {} probe=({},{},{}) Location=({},{},{})",
				//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
				//	s.forced, CXYZ(probe), CXYZ(this->Location));
				this->SetLocation(probe);
			}

			if (s.forced && this->GetHeight() < 0)
			{
				//Debug::LogInfo("[B{:X} f{}]  TAIL height<0 -> SetHeight(0)", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				this->SetHeight(0);
			}
		};

	// Hook 0x467C2E — FuseCheck / Hook 0x467C1C — UnknownTimer
	auto ComputeFuse = [this, pExt](StepState& s) -> Fuse
		{
			const bool fuseRan = (!pExt->Trajectory || !pExt->Trajectory->ShouldSkipRangedCheck())
				&& (this->Type->ROT > 0 || this->Type->Ranged || this->Type->Inviso);

			Fuse fuse = Fuse::DontIgnite;

			if (fuseRan)
			{
				//if (this->Target)
				//{
				//	Debug::LogInfo("[B{:X} f{}]  FUSE pre: coord->Center={:.1f} coord->GetCoords={:.1f} Arm={} ",
				//		reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
				//		s.coord.DistanceFrom(this->Target->GetCenterCoords()),
				//		s.coord.DistanceFrom(this->Target->GetCoords()),
				//		this->Type->Arm);
				//}

				fuse = static_cast<Fuse>(BulletExtData::FuseCheckup(this, &s.coord));
			}

			//Debug::LogInfo("[B{:X} f{}]  FUSE ran={} result={} (0=DontIgnite 1=Ignite 2=DistFactor) coord=({},{},{})",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	fuseRan, static_cast<int>(fuse), CXYZ(s.coord));

			if (this->Owner
				&& this->Owner->GetTechnoType()->JumpJet
				&& (fuse == Fuse::Ignite_DistaceFactor))
			{
				//Debug::LogInfo("[B{:X} f{}]  FUSE jumpjet override 2->1", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				fuse = Fuse::Ignite;
			}

			return fuse;
		};

	// Hook 0x467CCA — TargetSnapChecks
	auto SnapToTarget = [this, pExt](StepState& s, Fuse fuse)
		{
			if (!this->Target || !(fuse == Fuse::Ignite || s.collided))
			{
				//Debug::LogInfo("[B{:X} f{}]  SNAP skipped: Target={} fuse={} collided={}",
				//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
				//	this->Target != nullptr, static_cast<int>(fuse), s.collided);
				return;
			}

			bool snapAllowed = !this->Type->Airburst;

			if (this->Type->Inviso)
			{
				snapAllowed = !this->Type->Inaccurate;
			}
			else if (pExt->Trajectory)
			{
				snapAllowed = PhobosTrajectory::CanSnap(pExt->Trajectory);
			}

			//Debug::LogInfo("[B{:X} f{}]  SNAP check: snapAllowed={} Inaccurate={} Airburst={}",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	snapAllowed, this->Type->Inaccurate, this->Type->Airburst);

			if (!snapAllowed || this->Type->Inaccurate)
				return;

			const CoordStruct targetCoord = this->Target->GetCenterCoords();
			const CoordStruct delta {
				s.coord.X - targetCoord.X,
				s.coord.Y - targetCoord.Y,
				(targetCoord.Z + s.coord.Z) / 2 - targetCoord.Z
			};

			const int dist = static_cast<int>(delta.Length());
			const int distThreshold = s.collided ? (dist / 3) : dist;
			const double speedMag = this->Velocity.Length();
			const double snapRadius = (speedMag * 2.0 >= 128.0)
				? speedMag * 2.0
				: 128.0;

			const bool doSnap = (fuse == Fuse::Ignite || distThreshold <= snapRadius);

			//Debug::LogInfo("[B{:X} f{}]  SNAP calc: targetCoord(+Center)=({},{},{}) delta=({},{},{}) dist={} thr={} radius={:.1f} -> doSnap={}",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	CXYZ(targetCoord), CXYZ(delta), dist, distThreshold, snapRadius, doSnap);

			if (!doSnap)
				return;

			CoordStruct center = this->Target->GetCoords();
			//Debug::LogInfo("[B{:X} f{}]  SNAP applying SetLocation(GetCoords)=({},{},{}) (Location was ({},{},{}))",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	CXYZ(center), CXYZ(this->Location));
			this->SetLocation(center);
		};

	// ------------------------------------------------------------------------
	//  ResolveImpact  (0x467B7A .. 0x467FBA)  ==  switch (impact) { EDGE / NONE / NORMAL }
	// ------------------------------------------------------------------------
	auto ResolveImpact = [this, ApplyRangedLimit, HitsFirestormWall, ApplyForcedExplosionCheck,
		ComputeFuse, SnapToTarget, Detonate](StepState& s)
		{
			//Debug::LogInfo("[B{:X} f{}]  TAIL enter tag={} coord=({},{},{}) Location=({},{},{}) forced={} impact={} collided={}",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	s.tag, CXYZ(s.coord), CXYZ(this->Location), s.forced, static_cast<int>(s.impact), s.collided);

			this->Mark(MarkType::Change);

			if (s.impact == ImpactType::Edge)
			{
				//Debug::LogInfo("[B{:X} f{}]  TAIL impact==Edge -> silent UnInit (left map)", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				this->UnInit();
				this->LastMapCoords = CellClass::Coord2Cell(s.coord);
				return;
			}

			ApplyRangedLimit(s);

			this->SetLocation(s.coord);

			if (HitsFirestormWall(s))
				return;

			ApplyForcedExplosionCheck(s);

			const Fuse fuse = ComputeFuse(s);

			if (!s.forced && (this->Type->Dropping || fuse == Fuse::DontIgnite))
			{
				//Debug::LogInfo("[B{:X} f{}]  END: still flying (Dropping={} fuse={}) coord=({},{},{})",
				//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
				//	this->Type->Dropping, static_cast<int>(fuse), CXYZ(s.coord));

				if (!this->Type->Inviso && this->Type->Degenerates && this->Health > 5)
					--this->Health;

				this->LastMapCoords = CellClass::Coord2Cell(s.coord);
				return;
			}

			//Debug::LogInfo("[B{:X} f{}]  TAIL proceeding to detonation: forced={} fuse={} collided={}",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	s.forced, static_cast<int>(fuse), s.collided);

			SnapToTarget(s, fuse);

			//Debug::LogInfo("[B{:X} f{}]  TAIL final Location=({},{},{})", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), CXYZ(this->Location));
			Detonate(s.tag, s.forced, s.coord);
		};

	// ########################################################################
	//  PRE-PASS (Phobos)
	// ########################################################################

	// true => skip vanilla flight, detonate now
	auto TrajectoryRequestsDetonation = [this, pExt]()
		{
			bool detonate = false;

			if (pExt->Trajectory)
			{
				detonate = pExt->Trajectory->OnAI();
			}

			return detonate && !this->SpawnNextAnim;
		};

	// ########################################################################
	//  COMMON PRELUDE
	// ########################################################################

	// Targeted -> Locked promotion + interception. true => bullet removed
	auto UpdateInterceptState = [this, pExt]() -> bool
		{
			if (pExt->InterceptedStatus & InterceptedStatus::Targeted)
			{
				if (auto pTargetBullet = cast_to<BulletClass*>(this->Target))
				{
					auto pTgtTypeExt = BulletTypeExtContainer::Instance.Find(pTargetBullet->Type);
					auto pTgtExt = BulletExtContainer::Instance.Find(pTargetBullet);
					if (!pTgtTypeExt->Armor.isset())
						pTgtExt->InterceptedStatus |= InterceptedStatus::Locked;
				}
			}

			if (!(pExt->InterceptedStatus & InterceptedStatus::Intercepted))
				return false;

			if (auto pTargetBullet = cast_to<BulletClass*>(this->Target))
				BulletExtContainer::Instance.Find(pTargetBullet)->InterceptedStatus
				&= ~InterceptedStatus::Locked;

			if (BulletExtData::HandleBulletRemove(this, pExt->DetonateOnInterception, true))
			{
				//Debug::LogInfo("[B{:X} f{}]  END: removed by interception", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				return true;
			}

			return false;
		};

	auto UpdateParachuteFallRate = [this, pExt, pTypeExt]()
		{
			if (!this->HasParachute)
				return;

			int fallRate = pExt->ParabombFallRate - pTypeExt->Parachuted_FallRate;
			int maxFallRate = pTypeExt->Parachuted_MaxFallRate.Get(RulesClass::Instance->ParachuteMaxFallRate);

			if (fallRate < maxFallRate)
				fallRate = maxFallRate;

			pExt->ParabombFallRate = fallRate;
			this->FallRate = fallRate;
		};

	// Hook 0x466705 — BulletClass_AI. returns ownerChanged
	auto UpdateOwnerAndBright = [this, pExt]() -> bool
		{
			auto pBulletCurOwner = this->GetOwningHouse();
			bool ownerChanged = false;

			if (this->Owner && pBulletCurOwner && pBulletCurOwner != pExt->Owner)
			{
				ownerChanged = true;
				pExt->Owner = pBulletCurOwner;
			}

			if (this->WeaponType && this->WH && !pExt->BrightCheckDone)
			{
				this->Bright = this->WeaponType->Bright || this->WH->Bright;
				pExt->BrightCheckDone = true;
			}

			return ownerChanged;
		};

	// true => bullet removed
	auto PreExplodeRangeRemovesBullet = [this, pTypeExt]() -> bool
		{
			if (!pTypeExt->PreExplodeRange.isset())
				return false;

			const auto thisCoord = this->GetCoords();
			const auto targetCoord = this->GetBulletTargetCoords();

			//Debug::LogInfo("[B{:X} f{}]  PreExplodeRange dist={:.1f} limit={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), thisCoord.DistanceFrom(targetCoord),
			//	pTypeExt->PreExplodeRange.Fetch() * 256);

			if (Math::abs(thisCoord.DistanceFrom(targetCoord))
			> pTypeExt->PreExplodeRange.Fetch() * 256)
				return false;

			if (!BulletExtData::HandleBulletRemove(this, true, true))
				return false;

			//Debug::LogInfo("[B{:X} f{}]  END: PreExplodeRange removal", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
			return true;
		};

	// Non-trajectory LaserTrails path
	auto UpdateLaserTrails = [this, pExt](bool ownerChanged)
		{
			if (pExt->LaserTrails.empty())
				return;

			const CoordStruct& location = this->Location;
			const VelocityClass& velocity = this->Velocity;

			CoordStruct drawnCoords {
				static_cast<int>(location.X + velocity.X),
				static_cast<int>(location.Y + velocity.Y),
				static_cast<int>(location.Z + velocity.Z)
			};

			for (auto& trail : pExt->LaserTrails)
			{
				if (!trail->LastLocation.isset())
					trail->LastLocation = location;

				if (trail->Type->IsHouseColor.Get() && ownerChanged && pExt->Owner)
					trail->CurrentColor = pExt->Owner->LaserColor;

				trail->Update(drawnCoords);
			}
		};

	// decomp: if (SpawnNextAnim) { ... }  true => handled, stop the update
	auto HandlePendingImpactAnim = [this]() -> bool
		{
			if (!this->SpawnNextAnim)
				return false;

			if (this->NextAnim)
			{
				auto pWHExt = WarheadTypeExtContainer::Instance.Find(this->WH);

				if (pWHExt->PreImpact_Moves.Get())
				{
					auto coords = this->NextAnim->GetCoords();
					this->Location = coords;
					this->Target = MapClass::Instance->TryGetCellAt(coords);
				}
				//Debug::LogInfo("[B{:X} f{}]  END: parked on PreImpact anim, Location=({},{},{})", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), CXYZ(this->Location));
				return true;  // bullet sleeps another tick
			}

			//Debug::LogInfo("[B{:X} f{}]  pending anim finished -> Explode(false) at Location=({},{},{})", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), CXYZ(this->Location));
			PointerExpiredNotification::NotifyInvalidAnim->Array.erase(this);
			this->SpawnNextAnim = false;
			this->Explode(false);
			this->UnInit();
			return true;
		};

	auto AdvanceFrameAnim = [this]()
		{
			if (!this->Type->AnimLow && !this->Type->AnimHigh)
				return;

			if (--this->AnimRateCounter != 0)
				return;

			this->AnimRateCounter = this->Type->AnimRate;
			if (++this->AnimFrame > this->Type->AnimHigh)
				this->AnimFrame = this->Type->AnimLow;
		};

	// Hook 0x466834 — BulletClass_AI_TrailerAnim
	auto SpawnTrailerAnim = [this, pExt]()
		{
			if (!this->Type->Trailer)
				return;

			const int delay = this->Type->ScaledSpawnDelay ?
				this->Type->ScaledSpawnDelay : this->Type->SpawnDelay;

			if (delay <= 0 || (Unsorted::CurrentFrame.get() % delay) != 0)
				return;

			auto pAnim = GameCreate<AnimClass>(
				this->Type->Trailer,
				this->Location,
				/*timedelay*/ 1,
				/*loop*/ 1,
				/*animflags*/ AnimFlag::AnimFlag_600,
				/*zadjust*/ 0,
				/*reverse*/ false);

			AnimExtData::SetAnimOwnerHouseKind(
				pAnim,
				this->Owner ? this->Owner->GetOwningHouse()
							  : (pExt->Owner ? pExt->Owner : nullptr),
				this->Target ? this->Target->GetOwningHouse() : nullptr,
				this->Owner,
				false,
				false);
		};

	// ########################################################################
	//  MOTION: HOMING (ROT > 0)
	// ########################################################################

	// ---------- (a) course-lock gate + (b) acceleration + (c) speed adjust ----
	auto UpdateCourseLockAndSpeed = [this]()
		{
			double currentSpeed = this->Velocity.Magnitude();
			const double maxSpeed = static_cast<double>(this->Speed);
			[[maybe_unused]] const bool lockBefore = this->CourseLock;

			// (a)
			if (this->Type->CourseLockDuration > 0)
			{
				if (this->CourseLockCounter < this->Type->CourseLockDuration)
				{
					if (++this->CourseLockCounter >= this->Type->CourseLockDuration)
						this->CourseLock = false;
				}
			}//NOTE : vanilla are using integer directly with the maxSpeed,
			//but the compiled result of the original code is using double,
			//so we should use double here to avoid any potential issues.
			else if (this->Speed >= 40 || maxSpeed <= currentSpeed + 0.5)
			{
				this->CourseLock = false;
			}

			//Debug::LogInfo("[B{:X} f{}]  ROT(a) courseLock {}->{} lockDur={} lockCounter={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	lockBefore, this->CourseLock, this->Type->CourseLockDuration, this->CourseLockCounter);

			// (b)
			int acceleration = this->Type->Acceleration;
			if (this->CourseLock && this->Type->CourseLockDuration == 0)
				acceleration = (Unsorted::CurrentFrame() % 2 == 0) ? 1 : 0;

			// (c)
			[[maybe_unused]] const double speedBefore = currentSpeed;
			//NOTE : vanilla are using integer operation for speed,
			// but we using double here , double check for potential issues.
			if (currentSpeed < maxSpeed)
			{
				currentSpeed += acceleration;
				if (currentSpeed >= maxSpeed)
					currentSpeed = maxSpeed;

				this->Velocity.SetSpeed(currentSpeed);
			}
			else if (currentSpeed > maxSpeed)
			{
				currentSpeed -= static_cast<double>(acceleration / 2);
				if (currentSpeed <= 0.0)
					currentSpeed = 0.0;

				this->Velocity.SetSpeed(currentSpeed);
			}

			//Debug::LogInfo("[B{:X} f{}]  ROT(c) accel={} speed {:.2f}->{:.2f} max={:.1f} |Vel|now={:.2f}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	acceleration, speedBefore, currentSpeed, maxSpeed, this->Velocity.Length());
		};

	auto GetHomingAimCoord = [this, pTypeExt]() -> CoordStruct
		{
			if (pTypeExt->MissileKeepTargetCoord.Get(FakeRulesClass::Instance()->MissileKeepTargetCoord))
			{
				if (!this->Target)
					return this->TargetCoords;
			}

			if (auto pObject = flag_cast_to<ObjectClass*>(this->Target))
				return pObject->GetTargetCoords();

			return this->Target ? this->Target->GetCenterCoords() : CoordStruct::Empty;
		};

	// ---------- (d) turn amount (Hook 0x466BAF — MissileROTVar) ---------------
	auto ComputeHomingTurn = [this, pTypeExt](const CoordStruct& targetCoord) -> DirStruct
		{
			const int    nFrame = (Unsorted::CurrentFrame.get() + this->Fetch_ID()) % 15;
			const double nMissileROTVar = pTypeExt->MissileROTVar.Get(RulesClass::Instance->MissileROTVar);

			int rotAmount = static_cast<int>(
				(Math::sin(static_cast<double>(nFrame)
					* Math::ONE_FIFTEENTH
					* Math::GAME_TWOPI) * nMissileROTVar
					+ nMissileROTVar + 1.0)
				* static_cast<double>(this->Type->ROT));

			const CoordStruct pCenter = this->GetCoords();
			const CoordStruct homingOffset = pCenter - targetCoord;
			const int homingDist = static_cast<int>(homingOffset.Length());

			if (homingDist < 256)
				rotAmount = static_cast<int>(rotAmount * 1.5);

			DirStruct dir { };
			if (!this->CourseLock)
				dir.Raw = static_cast<unsigned short>((rotAmount & 0xFF) << 8);

			//Debug::LogInfo("[B{:X} f{}]  ROT(d) nFrame={} rotVar={:.3f} rot={} (x1.5 if <256) center=({},{},{}) homingDist={} dirRaw={}",
			//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	nFrame, nMissileROTVar, rotAmount, CXYZ(pCenter), homingDist, dir.Raw);

			return dir;
		};

	// ---------- (e) altitude safety overrides ---------------------------------
	auto ApplyHomingAltitudeOverrides = [this, pTypeExt, FlagImpact]
	(StepState& s, int newHeight, bool aimIsNone, const CoordStruct& targetCoord)
		{
			const double speedAfter = this->Velocity.Length();
			const int curHeight = this->GetHeight();

			const bool motionWithinHalfSpeed = (speedAfter * 0.5 >= newHeight);
			const bool isGrounded = (curHeight <= 0);

			//Debug::LogInfo("[B{:X} f{}]  ROT(e) speedAfter={:.2f} half={:.2f} newHeight={} motionWithinHalfSpeed={} curHeight={} isGrounded={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	speedAfter, speedAfter * 0.5, newHeight, motionWithinHalfSpeed, curHeight, isGrounded);

			if (motionWithinHalfSpeed || isGrounded)
			{
				FlagImpact(s);

				//Debug::LogInfo("[B{:X} f{}]  ROT(e) IMPACT FLAGGED by {}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), motionWithinHalfSpeed ? "motionWithinHalfSpeed" : "isGrounded");

				if (curHeight > 0 && !this->Type->Airburst && !aimIsNone)
					s.coord = targetCoord;
			}

			// Hook 0x466E9F — MissileSafetyAltitude (type-ext override)
			if (!aimIsNone)
				return;

			if (curHeight >= pTypeExt->GetMissileSaveAltitude(RulesClass::Instance()))
			{
				//Debug::LogInfo("[B{:X} f{}]  ROT(e) IMPACT FLAGGED by safety altitude", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				FlagImpact(s);
			}
		};

	// ---------- (f) smoothed "no progress" trigger. true => stall impact ------
	auto HomingStallTriggered = [this, FlagImpact]
	(StepState& s, const CoordStruct& oldCoord, const CoordStruct& targetCoord) -> bool
		{
			if (this->CourseLock)
				return false;

			const int distPre = static_cast<int>((oldCoord - targetCoord).Length());
			const int distPost = static_cast<int>((s.coord - targetCoord).Length());
			const int distDelta = distPre - distPost;

			if (this->TrendSampleCount < 60)
			{
				this->TrendSampleCount++;
				this->SmoothedDistanceDelta += distDelta;
				return false;
			}

			this->SmoothedDistanceDelta = this->SmoothedDistanceDelta
				* Math::ProximityFuseDecayFactor + distDelta;

			//Debug::LogInfo("[B{:X} f{}]  ROT(f) distPre={} distPost={} delta={} smoothed={:.2f}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	distPre, distPost, distDelta, this->SmoothedDistanceDelta);

			if (this->SmoothedDistanceDelta < 0.0 || this->SmoothedDistanceDelta >= 60.0)
				return false;

			if (this->Type->Airburst || this->Type->VeryHigh)
				return false;

			//Debug::LogInfo("[B{:X} f{}]  ROT(f) STALL TRIGGER", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
			FlagImpact(s);
			return true;
		};

	// ---------- (g) wall-top Z crossing ---------------------------------------
	auto ApplyHomingBridgeCrossing = [this]
	(StepState& s, const CoordStruct& oldCoord, CellClass* pCellAfter)
		{
			if (s.impact != ImpactType::None)
				return;

			if (!pCellAfter->ContainsBridgeHead()
				&& !MapClass::Instance->GetCellAt(oldCoord)->ContainsBridgeHead())
				return;

			const int wallTop = MapClass::Instance->GetCellFloorHeight(s.coord) + CellClass::BridgeHeight;

			//Debug::LogInfo("[B{:X} f{}]  ROT(g) bridge cell: wallTop={} z {}->{}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), wallTop, oldCoord.Z, s.coord.Z);

			const bool crossed = (s.coord.Z > wallTop && oldCoord.Z < wallTop)
				|| (s.coord.Z < wallTop && oldCoord.Z > wallTop);

			if (!crossed)
				return;

			//Debug::LogInfo("[B{:X} f{}]  ROT(g) IMPACT FLAGGED by wall-top crossing", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
			s.impact = ImpactType::Normal;
			s.coord.Z = wallTop;
			s.forced = true;
		};

	// ---------- StepHoming ----------------------------------------------------
	auto StepHoming = [this, pExt, UpdateCourseLockAndSpeed, GetHomingAimCoord, ComputeHomingTurn,
		ApplyHomingAltitudeOverrides, HomingStallTriggered, ApplyHomingBridgeCrossing](StepState& s)
		{
			s.tag = "ROT-end";

			// Hook 0x4668BD — Inviso interceptors detonate immediately
			if (this->Type->Inviso && pExt->InterceptorTechnoType)
			{
				//Debug::LogInfo("[B{:X} f{}]  END: inviso interceptor detonation", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				this->Explode(s.forced);
				this->UnInit();
				this->LastMapCoords = CellClass::Coord2Cell(s.coord);
				s.finished = true;
				return;
			}

			UpdateCourseLockAndSpeed();

			CoordStruct targetCoord = GetHomingAimCoord();
			const bool aimIsNone = (targetCoord == CoordStruct::Empty);

			//Debug::LogInfo("[B{:X} f{}]  ROT(d) aim=({},{},{}) aimIsNone={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	CXYZ(targetCoord), aimIsNone);

			DirStruct dir = ComputeHomingTurn(targetCoord);

			const CoordStruct oldCoord = s.coord;
			const bool targetIsAircraft = cast_to<AircraftClass*>(this->Target) != nullptr;

			const int newHeight = missile_maths(&s.coord, &this->Velocity, &targetCoord, &dir,
				targetIsAircraft,
				this->Type->Airburst,
				this->Type->VeryHigh,
				this->Type->Level);

			//Debug::LogInfo("[B{:X} f{}]  ROT(d) missile_maths ret={} coord ({},{},{})->({},{},{}) Vel=({:.3f},{:.3f},{:.3f}) aimAfter=({},{},{})", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	newHeight, CXYZ(oldCoord), CXYZ(s.coord),
			//	this->Velocity.X, this->Velocity.Y, this->Velocity.Z, CXYZ(targetCoord));

			auto pCellAfter = MapClass::Instance->GetCellAt(s.coord);

			ApplyHomingAltitudeOverrides(s, newHeight, aimIsNone, targetCoord);

			if (HomingStallTriggered(s, oldCoord, targetCoord))
			{
				s.tag = "ROT-stall";
				return;
			}

			ApplyHomingBridgeCrossing(s, oldCoord, pCellAfter);
		};

	// ########################################################################
	//  MOTION: VERTICAL
	// ########################################################################
	auto VerticalCrossedBridgeDeck = [](const CoordStruct& now, const CoordStruct& pre) -> bool
		{
			auto pCellNew = MapClass::Instance->GetCellAt(now);
			auto pCellPre = MapClass::Instance->GetCellAt(pre);

			if (!pCellNew->ContainsBridgeHead() && !pCellPre->ContainsBridgeHead())
				return false;

			const int wallTop = MapClass::Instance->GetCellFloorHeight(now) + CellClass::BridgeHeight;

			const bool crossed = (now.Z < wallTop)
				? (pre.Z >= wallTop)
				: (pre.Z < wallTop);

			//Debug::LogInfo("VERT bridge wallTop={} crossed={}", wallTop, crossed);
			return crossed;
		};

	auto StepVertical = [this, FlagImpact, VerticalCrossedBridgeDeck](StepState& s)
		{
			const double speed = s.vel.Length();

			if (static_cast<int>(speed) < this->Speed)
			{
				const double newSpeed = static_cast<double>(static_cast<int>(speed) + this->Type->Acceleration);

				this->Velocity.SetXIfZeroXYZ();
				const double curMag = this->Velocity.Length();

				this->Velocity *= (newSpeed / curMag);
				//Debug::LogInfo("[B{:X} f{}]  VERT accel: newSpeed={:.1f}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), newSpeed);
			}

			const CoordStruct pre = s.coord;
			s.coord.operator+=(this->Velocity.ToCoord());

			//Debug::LogInfo("[B{:X} f{}]  VERT coord ({},{},{})->({},{},{}) detAlt={} height={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	CXYZ(pre), CXYZ(s.coord), this->Type->DetonationAltitude, this->GetHeight());

			if (s.coord.Z > this->Type->DetonationAltitude)
			{
				//Debug::LogInfo("[B{:X} f{}]  VERT IMPACT: above detonation altitude", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				FlagImpact(s);
				return;
			}

			if (this->GetHeight() < 0)
			{
				//Debug::LogInfo("[B{:X} f{}]  VERT IMPACT: height<0", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				FlagImpact(s);
				return;
			}

			if (VerticalCrossedBridgeDeck(s.coord, pre))
				FlagImpact(s);
		};

	// ########################################################################
	//  MOTION: BALLISTIC
	// ########################################################################
	auto IsBlockedByBuilding = [](BulletClass* pBullet, CellClass* pHitCell)
		{
			BuildingClass* pBuilding = pHitCell->GetBuilding();
			if (!pBuilding)
				return pHitCell->ConnectsToOverlay(-1, -1); // wall check

			TechnoClass* pPayback = pBullet->Owner;
			bool hit = true;

			if (static_cast<TechnoClass*>(pBuilding) == pPayback
				|| (pBuilding->Type->LaserFence && pBuilding->LaserFenceFrame >= 8))
				hit = false;

			if (pBuilding->IsStrange())
				hit = false;

			if (pPayback && pPayback->Owner->IsAlliedWith(pBuilding))
				hit = false;

			return hit;
		};

	auto ReflectVelocityOffRamp = [](CoordStruct& impactCoord, VelocityClass& vel, double elasticity)
		{
			Matrix3D tmpRamp { };
			const Matrix3D ramp = *Game::GetRampMtx(&tmpRamp, TacticalClass::Instance->GetRamp(&impactCoord));
			const Matrix3D inv = ramp.InvertRigid();

			Vector3D<float> in {
				static_cast<float>(vel.X),
				static_cast<float>(-vel.Y),
				static_cast<float>(vel.Z)
			};

			Vector3D<float> rotated = inv.RotateVector(in);

			const float e = static_cast<float>(elasticity);
			rotated.X *= e;
			rotated.Y *= e;
			rotated.Z *= e;
			rotated.Z = -rotated.Z;

			Vector3D<float> out = ramp.RotateVector(rotated);

			vel.X = static_cast<double>(out.X);
			vel.Y = static_cast<double>(-out.Y);
			vel.Z = static_cast<double>(out.Z);
		};

	// Hook 0x46745C — Position_Trajectories (Phobos)
	auto ApplyTrajectoryPosition = [this, pExt](Vector3D<double>& pos, const VelocityClass& newVel)
		{
			if (!pExt->Trajectory)
				return;

			VelocityClass positionAsVelocity { pos.X, pos.Y, pos.Z };

			pExt->Trajectory->OnAIVelocity(&this->Velocity, &positionAsVelocity);

			pos.X = positionAsVelocity.X;
			pos.Y = positionAsVelocity.Y;
			pos.Z = positionAsVelocity.Z;

			if (pExt->LaserTrails.empty())
				return;

			CoordStruct futureCoords = (newVel + positionAsVelocity).ToCoord();

			for (auto& trail : pExt->LaserTrails)
			{
				if (!trail->LastLocation.isset())
					trail->LastLocation = this->Location;
				trail->Update(futureCoords);
			}
		};

	auto ProbeBallisticContact = [this, IsBlockedByBuilding]
	(const Vector3D<double>& pos, const CoordStruct& newCoord, const CoordStruct& prevCoord) -> BallisticContact
		{
			BallisticContact c;
			c.groundZ = MapClass::Instance->GetCellFloorHeight(newCoord);
			c.groundBias = c.groundZ + CellClass::BridgeHeight;
			CellClass* pCell = MapClass::Instance->GetCellAt(newCoord);

			if (pCell->ContainsBridgeHead() || MapClass::Instance->GetCellAt(prevCoord)->ContainsBridgeHead())
			{
				if (newCoord.Z < c.groundBias)
					c.fellThrough = prevCoord.Z >= c.groundBias;
				else
					c.risenThrough = prevCoord.Z < c.groundBias;
			}

			if (!c.fellThrough && !c.risenThrough)
			{
				const double dGround = static_cast<double>(c.groundZ);
				if (pos.Z >= dGround && pos.Z - 150.0 < dGround)
					c.hitBuilding = IsBlockedByBuilding(this, pCell);
			}

			c.belowGround = pos.Z < static_cast<double>(c.groundZ);

			//Debug::LogInfo("[B{:X} f{}]  BALL new pos=({:.1f},{:.1f},{:.1f}) newCoord=({},{},{}) groundZ={} bias={} fell={} risen={} hitBuilding={} belowGround={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	pos.X, pos.Y, pos.Z, CXYZ(newCoord), c.groundZ, c.groundBias,
			//	c.fellThrough, c.risenThrough, c.hitBuilding, c.belowGround);

			return c;
		};

	auto RespondToBallisticContact = [this, FlagImpact, ReflectVelocityOffRamp]
	(StepState& s, Vector3D<double>& pos, const BallisticContact& c, CoordStruct& newCoord)
		{
			bool isImpact = true;

			if (this->Owner)
			{
				if (c.fellThrough)
					pos.Z = static_cast<double>(c.groundBias);
				else if (c.risenThrough)
					pos.Z = static_cast<double>(c.groundBias - 20);
				else
					isImpact = false;
			}
			else
			{
				if (c.fellThrough)
					pos.Z = static_cast<double>(c.groundBias);
				else if (c.risenThrough)
					pos.Z = static_cast<double>(c.groundBias - 20);
				else if (static_cast<double>(c.groundZ - 100) < pos.Z)
					pos.Z = static_cast<double>(c.groundZ);

				ReflectVelocityOffRamp(newCoord, s.vel, this->Type->Elasticity);
			}

			//Debug::LogInfo("[B{:X} f{}]  BALL collision: hasOwner={} isImpact={} finalPosZ={:.1f}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), this->Owner != nullptr, isImpact, pos.Z);

			if (isImpact)
				FlagImpact(s);

			s.coord = VelocityClass::Vec3DToVel(pos).ToCoord();
		};

	auto StepBallistic = [this, pTypeExt, ApplyTrajectoryPosition, ProbeBallisticContact, RespondToBallisticContact]
	(StepState& s)
		{
			VelocityClass& newVel = s.vel;

			if (newVel.Length() < 8.0)
				s.impact = ImpactType::Normal;

			Vector3D<double> pos {
				static_cast<double>(s.coord.X),
				static_cast<double>(s.coord.Y),
				static_cast<double>(s.coord.Z)
			};

			// Hook 0x4671B9 — ApplyGravity
			const double gravity = pTypeExt->GetAdjustedGravity();
			newVel.Z -= gravity;

			//Debug::LogInfo("[B{:X} f{}]  BALL start pos=({:.1f},{:.1f},{:.1f}) vel=({:.3f},{:.3f},{:.3f}) gravity={:.3f} (Rules={} Floater={})", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	pos.X, pos.Y, pos.Z, newVel.X, newVel.Y, newVel.Z, gravity,
			//	RulesClass::Instance->Gravity, this->Type->Floater);

			const CoordStruct prevCoord = s.coord;

			ApplyTrajectoryPosition(pos, newVel);

			pos += (*reinterpret_cast<Vector3D<double>*>(&newVel));

			CoordStruct newCoord = VelocityClass::Vec3DToVel(pos).ToCoord();
			const BallisticContact contact = ProbeBallisticContact(pos, newCoord, prevCoord);

			if (!contact.HasContact())
			{
				s.coord = VelocityClass::Vec3DToVel(pos).ToCoord();
				return;
			}

			RespondToBallisticContact(s, pos, contact, newCoord);
		};

	// ########################################################################
	//  COLLISION CHECKS (Vertical + Ballistic only)  (0x4677D3)
	//  target cell -> building footprint -> techno on cell -> in-map
	// ########################################################################

	// out-of-map -> Edge, otherwise store velocity and check slow + low
	auto CommitFlightOrLeaveMap = [this, FlagImpact](StepState& s)
		{
			if (!MapClass::Instance->IsValid(s.coord))
			{
				//Debug::LogInfo("[B{:X} f{}]  CBC(b) coord outside map -> impact=Edge", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				s.impact = ImpactType::Edge;
				s.forced = true;
				s.coord = this->Location;
				s.tag = "CBC-out-of-map";
				return;
			}

			// Hook 0x467AB2 — Parabomb
			if (!this->Type->Vertical && !this->HasParachute)
				this->Velocity = s.vel;

			//Debug::LogInfo("[B{:X} f{}]  CBC(b) stored Vel=({:.3f},{:.3f},{:.3f}) |Vel|={:.2f} height={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	this->Velocity.X, this->Velocity.Y, this->Velocity.Z,
			//	this->Velocity.Length(), this->GetHeight());

			if (this->Velocity.Length() < 10.0 && this->GetHeight() < 10)
			{
				//Debug::LogInfo("[B{:X} f{}]  CBC(b) IMPACT FLAGGED: slow + low", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
				FlagImpact(s);
			}

			s.tag = "CBC-finish";
		};

	// (a) trajectory target check + target cell + building footprint. true => resolved
	auto CollideWithTarget = [this, pExt, FlagImpact](StepState& s) -> bool
		{
			// Hook 0x4677D3 — TargetCoordCheck_Trajectories
			bool skipBuildingCheck = false;

			if (auto& pTraj = pExt->Trajectory)
			{
				switch (pTraj->OnAITargetCoordCheck(s.coord))
				{
				case TrajectoryCheckReturnType::SkipGameCheck: //0x4678F8
				{
					skipBuildingCheck = true;
					break;
				}
				case TrajectoryCheckReturnType::SatisfyGameCheck: //0x467879
				{
					FlagImpact(s);
					s.collided = true;
					s.tag = "CBC-traj-satisfy";
					return true;
				}
				case TrajectoryCheckReturnType::Detonate: //0x467E53
				{
					s.detonateNow = true;
					s.tag = "CBC-traj-detonate";
					return true;
				}
				default:
					break;
				}
			}

			if (skipBuildingCheck)
				return false;

			const CellStruct cellNow = CellClass::Coord2Cell(s.coord);
			const CellStruct cellTarget = CellClass::Coord2Cell(this->TargetCoords);

			const bool targetCellMatch = (cellNow.X == cellTarget.X)
				&& (cellNow.Y == cellTarget.Y)
				&& !this->Type->Vertical
				&& this->GetHeight() < 2 * Unsorted::LevelHeight;

			//Debug::LogInfo("[B{:X} f{}]  CBC(a) cellNow=({},{}) cellTarget=({},{}) height={} cap={} match={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
			//	cellNow.X, cellNow.Y, cellTarget.X, cellTarget.Y,
			//	this->GetHeight(), 2 * Unsorted::LevelHeight, targetCellMatch);

			if (targetCellMatch)
			{
				FlagImpact(s);
				s.collided = true;
				s.tag = "CBC-target-cell";
				return true;
			}

			auto pBldNow = MapClass::Instance->GetCellAt(cellNow)->GetBuilding();
			auto pBldTarget = MapClass::Instance->GetCellAt(cellTarget)->GetBuilding();

			const bool buildingFootprintHit = pBldNow
				&& !this->Type->Vertical
				&& pBldNow == pBldTarget
				&& this->GetHeight() < 2 * Unsorted::LevelHeight;

			if (!buildingFootprintHit)
				return false;

			FlagImpact(s);
			s.collided = true;
			s.tag = "CBC-building-footprint";
			return true;
		};

	// (b) trajectory techno check + techno on cell. true => resolved
	auto CollideWithTechno = [this, pExt, FlagImpact, CommitFlightOrLeaveMap](StepState& s) -> bool
		{
			auto pCellAtCoord = MapClass::Instance->GetCellAt(s.coord);
			auto pTechnoOnCell = pCellAtCoord->FindTechnoNearestTo(Point2D::Empty, false, nullptr);

			//Debug::LogInfo("[B{:X} f{}]  CBC(b) technoOnCell={:X}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), reinterpret_cast<std::uintptr_t>(pTechnoOnCell));

			// Hook 0x467927 — trajectory techno check
			if (auto& pTraj = pExt->Trajectory)
			{
				switch (pTraj->OnAITechnoCheck(pTechnoOnCell))
				{
				case TrajectoryCheckReturnType::SkipGameCheck: //0x467A2B
				{
					CommitFlightOrLeaveMap(s);
					return true;
				}
				case TrajectoryCheckReturnType::SatisfyGameCheck://0x4679EB
				{
					FlagImpact(s);
					if (!this->Type->Inaccurate)
						s.coord = pTechnoOnCell->Location;
					s.tag = "CBC-traj-techno-satisfy";
					return true;
				}
				case TrajectoryCheckReturnType::Detonate://0x467E53
				{
					s.detonateNow = true;
					s.tag = "CBC-traj-techno-detonate";
					return true;
				}
				default:
					break;
				}
			}

			const auto pPayback = this->Owner;
			const bool isPayback = pTechnoOnCell && pPayback && (pTechnoOnCell == pPayback);
			const bool isAlly = pTechnoOnCell && pPayback && pPayback->Owner->IsAlliedWith(pTechnoOnCell);
			const bool isNearby = pTechnoOnCell
				&& (s.coord - pTechnoOnCell->Location).Length() < 128.0;

			//Debug::LogInfo("[B{:X} f{}]  CBC(b) payback={} ally={} nearby={}", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(), isPayback, isAlly, isNearby);

			if (isPayback || isAlly || !isNearby)
				return false;

			FlagImpact(s);

			if (!this->Type->Inaccurate)
				s.coord = pTechnoOnCell->Location;

			s.tag = "CBC-techno-hit";
			return true;
		};

	auto CollisionChecks = [CollideWithTarget, CollideWithTechno, CommitFlightOrLeaveMap](StepState& s)
		{
			if (CollideWithTarget(s))
				return;

			if (CollideWithTechno(s))
				return;

			CommitFlightOrLeaveMap(s);
		};

	auto GetMotionKind = [this]() -> MotionKind
		{
			if (this->Type->ROT > 0)
				return MotionKind::Homing;

			if (this->Type->Vertical)
				return MotionKind::Vertical;

			return MotionKind::Ballistic;
		};

	// ########################################################################
	//  MAIN FLOW
	// ########################################################################

	// ---------- Phobos trajectory pre-pass --------------------------------------
	if (TrajectoryRequestsDetonation())
	{
		//Debug::LogInfo("[B{:X} f{}]  END: early trajectory detonation", reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame());
		Detonate("early-trajectory", false, this->Location);
		return;
	}

	// ---------- Common prelude ----------------------------------------------------
	if (UpdateInterceptState())
		return;

	UpdateParachuteFallRate();

	const bool ownerChanged = UpdateOwnerAndBright();

	if (PreExplodeRangeRemovesBullet())
		return;

	UpdateLaserTrails(ownerChanged);

	if (HandlePendingImpactAnim())
		return;

	StepState s { this->Location, this->Velocity };

	if (this->Type->Dropping && !this->IsFallingDown)
		s.forced = true;

	AdvanceFrameAnim();
	SpawnTrailerAnim();

	//Debug::LogInfo("[B{:X} f{}]  FRAME Location=({},{},{}) Vel=({:.3f},{:.3f},{:.3f}) |Vel|={:.2f} Speed={} height={} ROT={} Vertical={} Ranged={} Inviso={} Airburst={} VeryHigh={} Level={} CourseLock={} Dropping={}",
	//	reinterpret_cast<std::uintptr_t>(this), Unsorted::CurrentFrame(),
	//	CXYZ(this->Location), this->Velocity.X, this->Velocity.Y, this->Velocity.Z,
	//	this->Velocity.Length(), this->Speed, this->GetHeight(),
	//	this->Type->ROT, this->Type->Vertical, this->Type->Ranged, this->Type->Inviso,
	//	this->Type->Airburst, this->Type->VeryHigh, this->Type->Level,
	//	this->CourseLock, this->Type->Dropping);
	//DebugLogTargetCoords("FRAME");

	// ---------- Motion step ---------------------------------------------------------
	switch (GetMotionKind())
	{
	case MotionKind::Homing:
		StepHoming(s);
		break;

	case MotionKind::Vertical:
		StepVertical(s);
		CollisionChecks(s);
		break;

	case MotionKind::Ballistic:
		StepBallistic(s);
		CollisionChecks(s);
		break;
	}

	// ---------- Tail ------------------------------------------------------------------
	if (s.finished)
		return;

	if (s.detonateNow)
	{
		Detonate(s.tag, s.forced, s.coord);
		return;
	}

	ResolveImpact(s);
}
#undef CXYZ

//#pragma optimize("", on )

DEFINE_FUNCTION_JUMP(VTABLE, 0x7E4740, FakeBulletClass::_AI);
DEFINE_FUNCTION_JUMP(LJMP, 0x4666E0, FakeBulletClass::_AI);

DEFINE_FUNCTION_JUMP(LJMP, 0x468BB0, FakeBulletClass::_Is_Forced_To_Explode);
DEFINE_FUNCTION_JUMP(LJMP, 0x468D80, FakeBulletClass::_Explodes);