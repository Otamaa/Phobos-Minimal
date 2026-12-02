#pragma region Ares Copyrights
/*
 *Copyright (c) 2008+, All Ares Contributors
 *All rights reserved.
 *
 *Redistribution and use in source and binary forms, with or without
 *modification, are permitted provided that the following conditions are met:
 *1. Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 *2. Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in the
 *   documentation and/or other materials provided with the distribution.
 *3. All advertising materials mentioning features or use of this software
 *   must display the following acknowledgement:
 *   This product includes software developed by the Ares Contributors.
 *4. Neither the name of Ares nor the
 *   names of its contributors may be used to endorse or promote products
 *   derived from this software without specific prior written permission.
 *
 *THIS SOFTWARE IS PROVIDED BY ITS CONTRIBUTORS ''AS IS'' AND ANY
 *EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 *WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 *DISCLAIMED. IN NO EVENT SHALL THE ARES CONTRIBUTORS BE LIABLE FOR ANY
 *DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 *(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 *LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 *ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 *SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#pragma endregion

#pragma once
#include <Helpers\EnumFlags.h>
#include <GeneralDefinitions.h>

enum class AEFlag : size_t
{
	Cloakable = 0,
	ForceDecloak,
	DisableWeapons,
	DisableSelfHeal,
	HasRangeModifier,
	HasTint,
	HasOnFireDiscardables,
	HasOnDamageDiscardables,
	HasExtraWarheads,
	HasFeedbackWeapon,
	HasOwnerChangeDiscardables,
	ReflectDamage,
	Untrackable,
	DisableRadar,
	DisableSpySat,
	Unkillable,

	Count // Always stays last!
};

enum class AutoDeathFlag : int
{
	AlreadyDead = -1,
	Deactivated = 0,
	Kill = 1
};
enum class ProductionTypes : BYTE
{
	Unit = 0,
	Aircraft = 1,
	Infantry = 2,
	count
};

enum class ScenarioVariableScope : BYTE
{
	Local = 0,
	Global = 1
};

enum class TimerDisplayMode : int
{
	Standard = 0,      // Default MM:SS or HH:MM:SS format
	Percentage = 1,    // Display as percentage (case 1 in original)
	Digit = 2,          // Display as plain digits (cases 2, 3, 4 in original)
	LocalVariable = 3,
	GlobalVariable = 4,
};

enum class TechnoStatus : int
{
	Sleep = 0,
	Attack = 1,
	Move = 2,
	QMove = 3,
	Retreat = 4,
	Guard = 5,
	Sticky = 6,
	Enter = 7,
	Capture = 8,
	Eaten = 9,
	Harvest = 10,
	AreaGuard = 11,
	Return = 12,
	Stop = 13,
	Ambush = 14,
	Hunt = 15,
	Unload = 16,
	Sabotage = 17,
	Construction = 18,
	Selling = 19,
	Repair = 20,
	Rescue = 21,
	Missile = 22,
	Harmless = 23,
	Open = 24,
	Patrol = 25,
	Paradrop = 26,
	AttackMove = 27,
	Wait = 28,
	Produce = 29,
	Deactive = 30,
	Locomotor = 31,
	FollowGuard = 32,
	Unknown = 33,
	None = 34,
};

enum class BibDir : char
{
	North = 0,
	East = 2,
	South = 4,
	West = 6,
};

enum class PowerStatus
{
	None = 0,
	Full = 1,   // not low power
	Low = 2, // low power
};

enum PowerEventMode
{
	Output = 0,
	Drain = 1,
	Surplus = 2
};

enum class EdgeType : BYTE
{
	Owner = 0,
	Closest = 1,
	Random = 2
};

enum class DynamicTeamDelayType : int {
	StartingPoint = 0,
	PlayerCount = 1,
	Allies = 2,
	Enemies = 3,
	AliveCount = 4,
	AliveAllies = 5,
	AliveEnemies = 6
};

enum class PeriodicWeaponTargetingMode : unsigned char {
	Closest = 0,
	All = 1,
	Custom = 2
};

enum class DrawDamageMode : BYTE
{
	disabled, damageOnly, withWH, count
};

enum class FPSCounterMode : BYTE
{
	disabled, Full, FPSOnly, FPSandAVG, FPSandLat, Lat, count
};

enum class SWCategory : BYTE
{
	SW_None = 0,
	SW_Designator = 1 << 0,
	SW_Attractor = 1 << 1,
	SW_Inhibitor = 1 << 2,
	SW_Suppressor = 1 << 3
};

MAKE_ENUM_FLAGS(SWCategory);

enum class AffectedSurvivor : BYTE
{
	None = 0,
	VehicleThief = 1 << 0,
	Crew = 1 << 1,
	Passengers = 1 << 2,

	All = VehicleThief | Crew | Passengers
};
MAKE_ENUM_FLAGS(AffectedSurvivor);

enum class PositionFollow : BYTE
{
	None = 0,
	Firer = 1 << 1 ,
	Target = 1 << 2 ,

	All = Firer | Target
};
MAKE_ENUM_FLAGS(PositionFollow);

enum class StackingMode : BYTE
{
	Override = 0,
	SetIfZero = 1,
	Min = 2,
	Max = 3,
	Add = 4,
	Subtract = 5,
	Multiply = 6,
	Divide = 7
};

enum class SWTargetFlags : BYTE
{
	DisallowEmpty,
	AllowEmpty,
	CheckHousePower
};

enum class CloakHandling : BYTE
{
	RandomizeCloaked = 0,
	AgnosticToCloak = 1,
	IgnoreCloaked = 2,
	RequireCloaked = 3
};

enum class ParabolaFireMode : BYTE
{
	Speed = 0,
	Height = 1,
	Angle = 2,
	SpeedAndHeight = 3,
	HeightAndAngle = 4,
	SpeedAndAngle = 5
};

enum class AresHijackActionResult : BYTE
{
	None = 0,
	Hijack = 1,
	Drive = 2
};

enum class Persistable : size_t
{
	None = 0,
	unk_0x100 = 256,
	unk_0x101 = 257
};

enum class SubterraneanHarvStatus : BYTE
{
	None = 0,
	Created = 1,
	OutOfFactory = 2
};

enum class CommandBarTypes  : int
{
	none = -1,
	Team01,
	Team02,
	Team03,
	TypeSelect,
	Deploy,
	AttackMove,
	Guard,
	Beacon,
	Stop,
	PlanningMode,
	Cheer,
	DistributionMode,

	end = DistributionMode,
	begin = Team01
};

enum class ExtendedThreatType : int
{
	none = 0u,
	Underground = 0x20000u
};
MAKE_ENUM_FLAGS(ExtendedThreatType);

enum class HealthCondition : BYTE
{
	ConditionGreen = 0,
	ConditionYellow = 1,
	ConditionRed = 2
};

enum class PassiveAcquireModes : BYTE
{
	Normal = 0,
	Aggressive = 1,
	Ceasefire = 2,
};

enum class DisplayShowType : BYTE
{
	None = 0x0,
	CursorHover = 1 << 0,
	Selected = 1 << 1,
	Idle = 1 << 2,

	Select = CursorHover | Selected,
	All = CursorHover | Selected | Idle
};

MAKE_ENUM_FLAGS(DisplayShowType);

enum class AffectedTechno : uint8_t
{
	None = 0,

	Infantry = 1 << 0,
	Unit = 1 << 1,
	Building = 1 << 2,
	Aircraft = 1 << 3,
};

MAKE_ENUM_FLAGS(AffectedTechno);

enum class AttachmentYSortPosition : BYTE
{
	Default = 0,
	UnderParent = 1,
	OverParent = 2
};

enum class AttachedAnimPosition : BYTE
{
	Default = 0,
	Center = 1,
	Ground = 2
};
MAKE_ENUM_FLAGS(AttachedAnimPosition);

enum class LaserTrailDrawType : BYTE
{
	Laser = 0,
	EBolt = 1,
	RadBeam = 2
};

enum class InterpolationMode : BYTE
{
	None = 0,
	Linear = 1
};

// use to put check on `NullableIdx`
// TODO : put this on other `Idx` based stuffs ,..
enum class EnumCheckMode : BYTE
{
	originalbehaviour, ignore, disable
};

enum class LandTypeFlags : unsigned short
{
	None = 0,
	Clear = 1 << (char)LandType::Clear,
	Road = 1 << (char)LandType::Road,
	Water = 1 << (char)LandType::Water,
	Rock = 1 << (char)LandType::Rock,
	Wall = 1 << (char)LandType::Wall,
	Tiberium = 1 << (char)LandType::Tiberium,
	Beach = 1 << (char)LandType::Beach,
	Rough = 1 << (char)LandType::Rough,
	Ice = 1 << (char)LandType::Ice,
	Railroad = 1 << (char)LandType::Railroad,
	Tunnel = 1 << (char)LandType::Tunnel,
	Weeds = 1 << (char)LandType::Weeds,

	All = 0xFFFF,
	Default = Water | Rock | Ice | Beach
};

MAKE_ENUM_FLAGS(LandTypeFlags);
FORCEDINLINE bool IsLandTypeInFlags(LandTypeFlags flags, LandType type)
{
	return (bool)((LandTypeFlags)(1 << (char)type) & flags);
}

enum class DiscardCondition : int
{
	None            = 0,
	Entry           = 1 << 0,
	Move            = 1 << 1,
	Stationary      = 1 << 2,
	Drain           = 1 << 3,
	InRange         = 1 << 4,
	OutOfRange      = 1 << 5,
	InvokerDeleted  = 1 << 6,
	Firing          = 1 << 7,
	Selling         = 1 << 8,
	Undeploying     = 1 << 9,
	Harvesting      = 1 << 10,
	InvokerDie      = 1 << 11,
	Ammo            = 1 << 12,
	Health          = 1 << 13,
	LandType        = 1 << 14,
	Mission			= 1 << 15,
	Sequence		= 1 << 16,
	ReceivedDamage  = 1 << 17,
	OwnerChange		= 1 << 18,
	count
};
MAKE_ENUM_FLAGS(DiscardCondition);

enum class ExpireWeaponCondition : BYTE
{
	None = 0,

	Expire = 1 << 0, // 0x01
	Remove = 1 << 1, // 0x02
	Death = 1 << 2, // 0x04

	Discard = Expire | Death,

	All = Expire | Remove | Death
};
MAKE_ENUM_FLAGS(ExpireWeaponCondition);

enum class EntityType : int
{
	None,

	count
};

enum class NewSuperType : int
{
	Invalid = -1,

	Nuke = 0,
	IronCurtain = 1,
	LightningStorm = 2,
	ChronoSphere = 3,
	ChronoWarp = 4,
	ParaDrop = 5,
	AmerParaDrop = 6,
	PsychicDominator = 7,
	SpyPlane = 8,
	GeneticMutator = 9,
	ForceShield = 10,
	PsychicReveal = 11,

	SonarPulse = 12,
	UnitDelivery = 13,
	GenericWarhead = 14,
	Firestorm = 15,
	HunterSeeker = 16,
	DropPod = 17,
	EMPulse = 18,
	Battery = 19,
	EMPField = 20,
	IonCannon = 21,
	MeteorShower = 22,
	LaserStrike = 23,

	count
};

enum class DamageDisplayType : BYTE {
	Regular = 0,
	Shield = 1,
	Intercept = 2
};

enum class NewCrateType : int {
	Money, Super, Weapon, Units

	, count
};

enum class TrajectoryCheckReturnType : int
{
	ExecuteGameCheck = 0,
	SkipGameCheck = 1,
	SatisfyGameCheck = 2,
	Detonate = 3,

	count
};

enum class NewFactoryState : int
{
	NoFactory = 0, // there is no factory building for this
	NotFound = 1, //
	Unpowered = 2, //
	Available_Alternative = 3, // Ares 3.0
	Available_Primary = 4 // Ares 3.0
};

enum class RequirementStatus : int
{
	Unbuildable = 0, // cannot be build at all
	Forbidden = 1, // forbidden by special conditions (e.g. reqhouses) that's not likely to change in this session
	Incomplete = 2, // missing something (approp factory)
	Complete = 3, // OK
	Overridden = 4, // magic condition met, bypass prereq check
	//Complete_Display = 5,
	//Incomplete_Display = 6,
};

enum class AresScripts : int
{
	AuxilarryPower = 65,
	KillDrivers = 66,
	TakeVehicles = 67,
	ConvertType = 68,
	SonarReveal = 69,
	DisableWeapons = 70,

	count
};

enum class BountyValueOption : BYTE {
	Value , ValuePercentOfConst , ValuePercentOfSoylent , Cost , Soylent
};

enum class ShowTimerType : BYTE {
	Hour , Minute , Second
};

enum class SpotlightAttachment : BYTE {
	Body, Turret, Barrel
};

enum class SuperWeaponTarget : BYTE
{
	None = 0,

	Land = 1 << 0,
	Water = 1 << 1,
	Empty = 1 << 2,
	Infantry = 1 << 3,
	Unit = 1 << 4,
	Building = 1 << 5,

	AllCells = Land | Water,
	AllTechnos = Infantry | Unit | Building,
	AllContents = Empty | AllTechnos,

	All = Land | Water | Empty | Infantry | Unit | Building
};
MAKE_ENUM_FLAGS(SuperWeaponTarget);

enum class TargetingConstraints : uint16_t
{
	None = 0,
	OffensiveCellClear = 1 << 0,
	DefensifeCellClear = 1 << 1,
	Enemy = 1 << 2,
	LighningStormInactive = 1 << 3,
	DominatorInactive = 1 << 4,
	Attacked = 1 << 5,
	LowPower = 1 << 6,
	OffensiveCellSet = 1 << 7,
	DefensiveCellSet = 1 << 8,
};
MAKE_ENUM_FLAGS(TargetingConstraints);

enum class TargetingPreference : char
{
	None = 0 , Offensive , Defensive
};

//TODO HelpText
enum class AresNewTriggerAction : int
{
	AuxiliaryPower = 146,
	KillDriversOf = 147,
	SetEVAVoice = 148,
	SetGroup = 149,
};

enum class AresTriggerEvents : int
{
	UnderEMP = 62,
	UnderEMP_ByHouse = 63 ,
	RemoveEMP = 64 ,
	RemoveEMP_ByHouse = 65 ,
	EnemyInSpotlightNow = 66,
	DriverKiller = 67 ,
	DriverKilled_ByHouse = 68 ,
	VehicleTaken = 69 ,
	VehicleTaken_ByHouse = 70 ,
	Abducted = 71 ,
	Abducted_ByHouse = 72 ,
	AbductSomething = 73,
	AbductSomething_OfHouse = 74,
	SuperActivated = 75 ,
	SuperDeactivated = 76 ,
	SuperNearWaypoint = 77 ,
	ReverseEngineered = 78 ,
	ReverseEngineerAnything = 79 ,
	ReverseEngineerType = 80 ,
	HouseOwnTechnoType = 81 ,
	HouseDoesntOwnTechnoType = 82 ,
	AttackedOrDestroyedByAnybody = 83 ,
	AttackedOrDestroyedByHouse = 84 ,
	DestroyedByHouse = 85 ,
	TechnoTypeDoesntExistMoreThan = 86 ,
	AllKeepAlivesDestroyed = 87,
	AllKeppAlivesBuildingDestroyed = 88 ,
};

enum class NewMouseCursorType : size_t
{
	Tote = 0,
	EngineerDamage,
	TogglePower,
	NoTogglePower,
	InfantryHeal,
	UnitRepair,
	TakeVehicle,
	Sabotage,
	RepairTrench,
	count,
};

enum class IronCurtainFlag : int
{
	Default = -1,
	Kill = 0,
	Invulnerable = 1,
	Ignore = 2,
	Random = 3,
};

enum class AreaFireReturnFlag : char
{
	Continue = 0,
	ContinueAndReturn,
	DoNotFire ,
	SkipSetTarget,
};

enum class PhobosAbilityType : int
{
	None = -1,

	Interceptor = 0,
	ChronoDelayDamageImmune = 1,
	CritImmune = 2,
	PsionicsImmune = 3,
	CullingImmune = 4,
	EmpImmune = 5,
	RadImmune = 6,
	Protected_Driver = 7,
	Unwarpable = 8,
	PoisonImmune = 9,
	PsionicsWeaponImmune = 10,
	BerzerkImmune = 11,
	AbductorImmune = 12,
	Assaulter = 13,
	ParasiteImmune = 14 ,
	BountyHunter = 15,
	WebbyImmune = 16,
	Untrackable = 17,
	Reload = 18,
	EmptyReload = 19,
	Range = 20,
	CritChance = 21,

	count
};

enum class PendingReloadVeterancy : unsigned char
{
	None,
	Reload,
	EmptyReload
};

enum class ChronoSparkleDisplayPosition : BYTE
{
	None = 0,
	Building = 1 << 0, // 0x01
	Occupants = 1 << 1, // 0x02
	OccupantSlots = 1 << 2, // 0x04

	All = Building | Occupants | OccupantSlots // 0x07
};

MAKE_ENUM_FLAGS(ChronoSparkleDisplayPosition);

enum class TargetZoneScanType : BYTE {
	Same, Any, InRange
};

enum class DamageDelayTargetFlag : BYTE {
	Cell , AttachedObject , Invoker
};

enum class FullMapDetonateResult : int
{
	TargetNotDamageable,
	TargetNotEligible,
	TargetHouseNotEligible,
	TargetRestricted,
	TargetValid
};

enum class TransactValueType : int
{
	Experience = 0,
	// Other....
};

enum class AttachedAnimFlag : int {
	None = 0,
	Hides = 1 << 0,
	Temporal = 1 << 1,
	Paused = 1 << 2,

	PausedTemporal = Paused | Temporal
};

MAKE_ENUM_FLAGS(AttachedAnimFlag);

enum class AirAttackStatusIDB : int
{
	AIR_ATT_VALIDATE_AZ = 0x0,
	AIR_ATT_PICK_ATTACK_LOCATION = 0x1,
	AIR_ATT_TAKE_OFF = 0x2,
	AIR_ATT_FLY_TO_POSITION = 0x3,
	AIR_ATT_FIRE_AT_TARGET0 = 0x4,
	AIR_ATT_FIRE_AT_TARGET1 = 0x5,
	AIR_ATT_FIRE_AT_TARGET2 = 0x6,
	AIR_ATT_FIRE_AT_TARGET3 = 0x7,
	AIR_ATT_FIRE_AT_TARGET4 = 0x8,
	AIR_ATT_FIRE_AT_TARGET5 = 0x9,
	AIR_ATT_RETURN_TO_BASE = 0xA,
};

enum class SuperWeaponAITargetingMode : BYTE
{
	None = 0,
	Nuke = 1,
	LightningStorm = 2,
	PsychicDominator = 3,
	ParaDrop = 4,
	GeneticMutator = 5,
	ForceShield = 6,
	NoTarget = 7,
	Offensive = 8,
	Stealth = 9,
	Self = 10,
	Base = 11,
	MultiMissile = 12,
	HunterSeeker = 13,
	EnemyBase = 14,
	IronCurtain = 15,
	Attack = 16,
	LowPower = 17,
	LowPowerAttack = 18,
	DropPod = 19,
	LightningRandom = 20 ,
	LaunchSite = 21 ,
	FindAuxTechno = 22 ,
	IonCannon = 23
};

enum class AffectedTarget : BYTE {
	None = 0x0,
	Land = 0x1,
	Water = 0x2,
	NoContent = 0x4,
	Infantry = 0x8,
	Unit = 0x10,
	Building = 0x20,
	Aircraft = 0x40,

	All = 0xFF,
	AllCells = Land | Water,
	AllTechnos = Infantry | Unit | Building | Aircraft,
	AllContents = NoContent | AllTechnos
};

MAKE_ENUM_FLAGS(AffectedTarget);

enum class AffectedHouse : BYTE {
	None = 0,
	Owner = 1 << 0,
	Allies = 1 << 1,
	Enemies = 1 << 2,
	Neutral = 1 << 3,

	Team = Owner | Allies,
	NotAllies = Owner | Enemies,
	NotOwner = Allies | Enemies,
	All = Owner | Allies | Enemies | Neutral,
};

MAKE_ENUM_FLAGS(AffectedHouse);

enum class AffectPlayerType : BYTE
{
	None = 0x0 ,
	Computer = 1 << 0,
	Player = 1 << 1,
	Observer = 1 << 2
};
MAKE_ENUM_FLAGS(AffectPlayerType);

enum class OwnerHouseKind : BYTE {
	Default = 0,
	Invoker = 1,
	Killer = 2,
	Victim = 3,
	Civilian = 4,
	Special = 5,
	Neutral = 6,
	Random = 7
};

// this flag is used to disable certain features that already handled when superweapon Lauched at SWTypeExt !
enum class SuperWeaponFlags : unsigned short {
	None = 0x0,
	NoAnim = 1 << 0,
	NoSound = 1 << 1,
	NoPower = 1 << 2,
	NoEvent = 1 << 3,
	NoEVA = 1 << 4,
	NoMoney = 1 << 5,
	NoCleanup = 1 << 6,
	NoMessage = 1 << 7,
	PreClick = 1 << 8,
	PostClick = 1 << 9
};

MAKE_ENUM_FLAGS(SuperWeaponFlags);

enum class AreaFireTarget : BYTE
{
	Base = 0,
	Self = 1,
	Random = 2
};

enum class PhobosAction : BYTE {
	None = 0,
	Hijack = 1,
	Drive = 2
};

enum class SelfHealGainType : BYTE
{
	None = 0,
	Infantry = 1,
	Units = 2
};

enum class TextAlign : int
{
	None = 0xFFF,
	Left = 0x000,
	Center = 0x100,
	Right = 0x200,
};

enum class HorizontalPosition : BYTE
{
	Left = 0,
	Center = 1,
	Right = 2
};

enum class VerticalPosition : BYTE
{
	Top = 0,
	Center = 1,
	Bottom = 2
};

enum class FeedBackType : BYTE
{
	WeaponFire = 0 ,
	HealthLevel = 1,
	ReceiveDamage = 2
};

enum class InterceptedStatus : BYTE
{
	None = 0x0,
	Targeted = 1 << 0,
	Intercepted = 1 << 1,
	Locked = 1 << 2
};

MAKE_ENUM_FLAGS(InterceptedStatus);

//hexagon
enum class BuildingSelectBracketPosition : BYTE {
	Top , LeftTop , LeftBottom , Bottom, RightBottom , RightTop
};

enum class DisplayInfoType : BYTE
{
	Health = 0,
	Shield = 1,
	Ammo = 2,
	MindControl = 3,
	Spawns = 4,
	Passengers = 5,
	Tiberium = 6,
	Experience = 7,
	Occupants = 8,
	GattlingStage = 9,
	IronCurtain = 10,
	DisableWeapon = 11,
	CloakDisable = 12,
	GattlingCount = 13,
	ROF = 14,
	Reload = 15,
	SpawnTimer = 16,
	GattlingTimer = 17,
	ProduceCash = 18,
	PassengerKill = 19,
	AutoDeath = 20,
	SuperWeapon = 21,
	TemporalLife = 22,
	FactoryProcess= 23,
	SelfHealCombatDelay = 24,
	EmptyReload = 25
};

enum class SlaveReturnTo : BYTE {
	Killer , Master , Suicide , Neutral , Civilian , Special , Random
};

enum class KillMethod : int
{
	None = -1 ,
	Explode = 0,     //default death option
	Vanish = 1,
	Sell = 2,     // buildings only
	Convert = 3, // units only
	Random = 4
};

enum class BannerNumberType : BYTE
{
	None = 0,
	Variable = 1,
	Prefixed = 2,
	Suffixed = 3,
};

enum class AffectedVeterancy : BYTE
{
	None = 0x0,
	Rookie = 1 << 0,
	Veteran = 1 << 1,
	Elite = 1 << 2,
	All = Rookie | Veteran | Elite,
};

MAKE_ENUM_FLAGS(AffectedVeterancy)

#pragma region Otamaa

enum class AircraftFireMode : int
{
	FireAt = 0,
	Strafe2 = 1,
	Strafe3 = 2,
	Strafe4	= 3,
	Strafe5 = 4
};

#pragma endregion
