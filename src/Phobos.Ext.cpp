#include <Phobos.Ext.h>

#include <Phobos.h>

#include <Utilities/SavegameDef.h>

#include <AbstractClass.h>

#include <Ext/Aircraft/Body.h>
#include <Ext/AITriggerType/Body.h>
#include <Ext/AnimType/Body.h>
#include <Ext/Anim/Body.h>
#include <Ext/Building/Body.h>
#include <Ext/BuildingType/Body.h>
#include <Ext/Bullet/Body.h>
#include <Ext/BulletType/Body.h>
#include <Ext/DiskLaser/Body.h>
#include <Ext/Ebolt/Body.h>
#include <Ext/House/Body.h>
#include <Ext/HouseType/Body.h>
#include <Ext/IsometricTileType/Body.h>
#include <Ext/RadSite/Body.h>
#include <Ext/Rules/Body.h>
#include <Ext/Scenario/Body.h>
#include <Ext/Script/Body.h>
#include <Ext/Sidebar/Body.h>
#include <Ext/Side/Body.h>
#include <Ext/SWType/Body.h>
#include <Ext/SWType/NewSuperWeaponType/SWStateMachine.h>
#include <Ext/TAction/Body.h>
#include <Ext/Team/Body.h>
#include <Ext/Techno/Body.h>
#include <Ext/TechnoType/Body.h>
#include <Ext/TerrainType/Body.h>
#include <Ext/Tiberium/Body.h>
#include <Ext/Trigger/Body.h>
#include <Ext/TriggerType/Body.h>
#include <Ext/VoxelAnim/Body.h>
#include <Ext/VoxelAnimType/Body.h>
#include <Ext/WarheadType/Body.h>
#include <Ext/WeaponType/Body.h>
#include <Ext/ParticleSystem/Body.h>
#include <Ext/ParticleSystemType/Body.h>
#include <Ext/Mouse/Body.h>
#include <Ext/IonBlast/Body.h>
#include <Ext/INI/Body.h>
#include <Ext/Observer/ObserverUI.h>

//#include <Misc/TriggerMPOwner.h>

#include <New/Type/RadTypeClass.h>
#include <New/Type/LaserTrailTypeClass.h>
#include <New/Type/PaletteManager.h>
#include <New/Type/ArmorTypeClass.h>
#include <New/Type/ColorTypeClass.h>
#include <New/Type/HoverTypeClass.h>
#include <New/Type/TheaterTypeClass.h>
#include <New/Type/CursorTypeClass.h>
#include <New/Type/BannerTypeClass.h>
#include <New/Type/TunnelTypeClass.h>
#include <New/Type/DigitalDisplayTypeClass.h>
#include <New/Type/GenericPrerequisite.h>
#include <New/Type/CrateTypeClass.h>
#include <New/Type/ImmunityTypeClass.h>
#include <New/Type/RocketTypeClass.h>
#include <New/Type/ShieldTypeClass.h>
#include <New/Type/TechTreeTypeClass.h>
#include <New/Type/ThemeTypeClass.h>
#include <New/Type/HealthBarTypeClass.h>
#include <New/Type/BarTypeClass.h>
#include <New/Type/InsigniaTypeClass.h>
#include <New/Type/SelectBoxTypeClass.h>
#include <New/Type/PixelFXTypeClass.h>
//#include <New/Type/AttachmentTypeClass.h>

#include <New/ChoiceBox/Entities/Derived/ScreenChoiceBoxClass.h>
#include <New/ChoiceBox/Entities/Derived/WaypointChoiceBoxClass.h>

#include <New/ChoiceBox/Types/ChoiceBoxTypeClass.h>

#include <New/TextBox/Entities/Derived/TechnoTextBoxClass.h>
#include <New/TextBox/Entities/Derived/WaypointTextBoxClass.h>

#include <New/TextBox/Types/TextBoxTypeClass.h>

#include <Ext/Bomb/Body.h>
#include <Ext/CaptureManager/Body.h>
#include <Ext/Infantry/Body.h>
#include <Ext/InfantryType/Body.h>
#include <Ext/SHPReference/Body.h>
#include <Ext/Cell/Body.h>
#include <Ext/Parasite/Body.h>
#include <Ext/Particle/Body.h>
#include <Ext/ParticleType/Body.h>
#include <Ext/Super/Body.h>
#include <Ext/ScriptType/Body.h>
#include <Ext/SpawnManager/Body.h>
#include <Ext/TaskForce/Body.h>
#include <Ext/TeamType/Body.h>
#include <Ext/TEvent/Body.h>
#include <Ext/Wave/Body.h>
#include <Ext/Temporal/Body.h>
#include <Ext/Terrain/Body.h>
#include <Ext/SmudgeType/Body.h>
#include <Ext/OverlayType/Body.h>
#include <Ext/LaserDraw/Body.h>

#include <New/Entity/BannerClass.h>

#include <New/Entity/HugeBar.h>
#include <New/Entity/FoggedObject.h>
#include <New/Entity/FlyingStrings.h>
#include <New/SelectedButton/SelectedInfoClass.h>

#include <Ext/Tactical/Body.h>


#include <Commands/Commands.h>
#include <Misc/PhobosGlobal.h>

#include <utility>
#include <LoadOptionsClass.h>
#include <BeaconManagerClass.h>
#include <Phobos.Lua.h>
std::unordered_map<FootClass*, std::pair<int, int>> PhobosExt::Global::PathfindFail;

void Phobos::SaveGameDataAfter()
{
	Debug::LogInfo("[Phobos] Finished saving the game");
	SavegameGlobal::ClearSharedRegistry();
}

void Phobos::LoadGameDataAfter()
{
	SwizzleManagerClass::Instance->Reset();
	ScenarioClass::InitScenariostuff();
	TabClass::Instance->Init_IO();
	TabClass::Instance->Activate(1);
	SidebarClass::Instance->InitGUI();
	TiberiumClass::sub_722D00();
	TiberiumClass::sub_0x722240();
	RadarClass::Instance->Map_AI();
	Game::UserInputLocked = 1;
	Game::TacticalActive = 1;
	ScenarioClass::ToggleDisplayMode(1);
	Game::Reset_SomeShapes_Post_Movie();

	if (auto pPlayerSide = SideClass::Array->get_or_default(ScenarioClass::Instance->PlayerSideIndex)) {
		if (auto pSideMouse = SideExtContainer::Instance.Find(pPlayerSide)->MouseShape) {
			GameDelete<true, true>(std::exchange(MouseClass::ShapeData(), pSideMouse));
		}
	}

	BeaconManagerClass::Instance->LoadArt();
	Debug::LogInfo("[Phobos] Finished loading the game");

}

void PhobosExt::InvalidatePointers(AbstractClass* const pInvalid, bool const removed, AbstractType  type)
{

	LuaAPI::OnInvalidatePointer(pInvalid, removed);

	if(type == AbstractType::Trigger) {
		TActionExtContainer::Instance.InvalidatePointer(pInvalid, removed);
	}
	
	if(pInvalid->AbstractFlags & AbstractFlags::Techno) {
		PhobosGlobal::PointerGotInvalid(pInvalid, removed);
		HugeBar::InvalidatePointer(pInvalid, removed);
		if(removed){
			if(auto pType = TechnoTypeExtContainer::Instance.TryFind(((TechnoClass*)pInvalid)->GetTechnoType())) {
				pType->LinkedTechnoInstances.erase((TechnoClass*)pInvalid);
			}
		}

	} else if (pInvalid->AbstractFlags & AbstractFlags::Foot) {
		PhobosExt::Global::PathfindFail.erase((FootClass*)pInvalid);
	}

	SWStateMachine::PointerGotInvalid(pInvalid, removed, type);

	if(type == AbstractType::Super) {
		AnnounceInvalidPointer(SWTypeExtData::TempSuper, pInvalid);
		AnnounceInvalidPointer(SWTypeExtData::LauchData, pInvalid);
	}

	ScenarioExtData::Instance()->InvalidatePointer(pInvalid, removed);

	if (removed) {
		if(pInvalid->AbstractFlags & AbstractFlags::Techno) {
			ScenarioExtData::Instance()->UndergroundTracker.erase((TechnoClass*)pInvalid);
			ScenarioExtData::Instance()->FallingDownTracker.erase((TechnoClass*)pInvalid);

			HouseExtContainer::Instance.AutoDeathObjects.erase_all_if([pInvalid](std::pair<TechnoClass*, KillMethod>& item) {
				return item.first == pInvalid;
			});

			HouseExtContainer::Instance.LimboTechno.remove((TechnoClass*)pInvalid);
		}

		if (type == AnimClass::AbsID) {

			ShieldClass::Array.for_each([pInvalid](ShieldClass* pShield) {
				if (pShield->IdleAnim.get() == pInvalid) {
					pShield->IdleAnim.release();
				}
			});

			LightningStorm::CloudsPresent->erase((AnimClass*)pInvalid);
			LightningStorm::CloudsManifesting->erase((AnimClass*)pInvalid);;
			LightningStorm::BoltsPresent->erase((AnimClass*)pInvalid);
		}

		LaserDrawClassExtData::PointerExpired(pInvalid, removed);
		TechnoTextBoxClass::PointerGotInvalid(pInvalid, removed);
		ObserverUIClass::Instance.CleanInvalidPointer(pInvalid);
	}
}

void WhoHaveTheAINW() {
	for (auto mix = MixFileClass::MIXes->First(); mix; mix = mix->Next()) {
		if(mix->IsValid()){
			for (int i = 0; i < mix->Count; ++i) {
				const auto& h = mix->Headers[i];
				if(h.ID == 0xb0bba08a){
					Debug::LogInfo("ARTNW.INI AtMIX: {} | Count={} | DataStart={:#x} | DataSize={:#x} ===",
							mix->Filename, mix->Count, mix->DataStart, mix->DataSize);
					
					const bool outOfBounds = (h.Offset + h.Size) > static_cast<DWORD>(mix->DataSize);
					Debug::LogInfo("  [{:04d}] CRC={:#010x} Offset={:#010x} Size={:#010x}{}",
						i, h.ID, h.Offset, h.Size,
						outOfBounds ? " *** OUT OF BOUNDS ***" : "");
				
					CCFileClass test(mix->Filename);
					Debug::LogInfo("  [AICheck] Owner file IsAvailable={} IsOpen={}",
						test.IsAvaible(false), test.IsOpen());
				}
			}
		}
	}
}

void PhobosExt::EnsureSeeded(unsigned long seed)
{
	auto _seed = (DWORD)Game::Seed();
	Debug::Log("Init Phobos Randomizer seed %x.\n", _seed);
	Phobos::Random::SetRandomSeed(Game::Seed());
}

#include <New/Interfaces/AdvancedDriveLocomotionClass.h>
#include <New/Interfaces/LevitateLocomotionClass.h>
#include <New/Interfaces/CustomRocketLocomotionClass.h>
#include <New/Interfaces/ShiftLocomotionClass.h>
#include <New/Interfaces/TSJumpJetLocomotionClass.h>

unsigned Phobos::GetVersionNumber() {
	unsigned version = Phobos::Config::InternalVersion + PHOBOSSAVEGAME_ID;

	version += sizeof(TaskForceExtData);

	version += sizeof(AnimExtData);
	version += sizeof(AnimTypeExtData);

	version += sizeof(AITriggerTypeExtData);

	version += sizeof(BuildingExtData);
	version += sizeof(BuildingTypeExtData);

	version += sizeof(BulletExtData);
	version += sizeof(BulletTypeExtData);

	version += sizeof(CellExtData);

	version += sizeof(DiskLaserExtData);

	version += sizeof(EboltExtData);

	version += sizeof(HouseExtData);
	version += sizeof(HouseTypeExtData);

	version += sizeof(InfantryExtData);
	version += sizeof(InfantryTypeExtData);

	version += sizeof(ParasiteExtData);
	version += sizeof(CaptureExtData);

	version += sizeof(ParticleExtData);
	version += sizeof(ParticleTypeExtData);

	version += sizeof(ParticleSystemExtData);
	version += sizeof(ParticleSystemTypeExtData);

	version += sizeof(RadSiteExtData);
	version += sizeof(FakeRulesClass);
	version += sizeof(ScenarioExtData);
	version += sizeof(SidebarExtData);

	version += sizeof(TeamTypeExtData);
	version += sizeof(TeamExtData);
	version += sizeof(ScriptTypeExtData);

	version += sizeof(SmudgeTypeExtData);

	version += sizeof(SuperExtData);
	version += sizeof(SWTypeExtData);

	version += sizeof(TechnoExtData);
	version += sizeof(TechnoTypeExtData);

	version += sizeof(VoxelAnimExtData);
	version += sizeof(VoxelAnimTypeExtData);

	version += sizeof(WeaponTypeExtData);
	version += sizeof(WarheadTypeExtData);
	version += sizeof(WaveExtData);

	version += sizeof(LaserTrailClass);
	version += sizeof(LauchSWData);

	version += sizeof(TActionExtData);

	version += sizeof(TriggerExtData);

	version += sizeof(ShieldClass);

	version += sizeof(AdvancedDriveLocomotionClass);
	//version += sizeof(CustomRocketLocomotionClass);
	//version += sizeof(LevitateLocomotionClass);
	version += sizeof(ShiftLocomotionClass);
	//version += sizeof(TSJumpJetLocomotionClass);
	version += sizeof(GenericPrerequisite);
	version += sizeof(Prereqs);
	version += sizeof(HugeBar);

	version += sizeof(BannerClass);
	version += sizeof(BannerManagerClass);

	version += sizeof(FlyingStrings);
	version += sizeof(FlyingStrings::ItemSize);

	version += sizeof(IonBlastClass);

	version += sizeof(ScreenChoiceBoxClass);
	version += sizeof(WaypointChoiceBoxClass);
	version += sizeof(TechnoTextBoxClass);
	version += sizeof(WaypointTextBoxClass);

#define AddTypeOf(cccc) version += sizeof(cccc##TypeClass);
		AddTypeOf(Armor)
		AddTypeOf(Banner)
		AddTypeOf(Bar)
		AddTypeOf(Color)
		AddTypeOf(Crate)
		AddTypeOf(Cursor)
		AddTypeOf(PixelFX)
		AddTypeOf(DigitalDisplay)
		AddTypeOf(HealthBar)
		AddTypeOf(Hover)
		AddTypeOf(Immunity)
		AddTypeOf(Insignia)
		AddTypeOf(LaserTrail)
		AddTypeOf(Rad)
		AddTypeOf(Rocket)
		AddTypeOf(SelectBox)
		AddTypeOf(Shield)
		AddTypeOf(TechTree)
		AddTypeOf(Theater)
		AddTypeOf(Theme)
		AddTypeOf(Tunnel)
		AddTypeOf(ChoiceBox)
		AddTypeOf(TextBox)

#undef AddTypeOf

	return version;
}

#include <Ext/AircraftType/Body.h>

#include <Ext/Unit/Body.h>
#include <Ext/UnitType/Body.h>

#include <New/Type/ActionTypeClass.h>

#define CLEAR_CONTAIER_CLASS_AND_TYPE(CC) 	CC##ExtContainer::Instance.Clear(); CC##TypeExtContainer::Instance.Clear()
#define CLEAR_CONTAIER_CLASS(CC) 	CC::Instance.Clear()
#define CLEAR_CLASS(CC) 	CC::Clear()
#define CLEAR_TYPE_CLASS(CC) 	CC##TypeClass::Clear()
#define CLEAR_CLASS_NONSTATIC(CC) 	CC.Clear()

// Clear static data from respective classes
// this function is executed after all game classes already cleared

void Phobos::ClearAll()
{
	LuaAPI::OnScenarioClear();

	for (auto& hand : Handles::Array) {
		hand->detachptr();
	}

	PhobosExt::Global::PathfindFail.clear();

	CLEAR_CONTAIER_CLASS_AND_TYPE(Aircraft);
	CLEAR_CONTAIER_CLASS_AND_TYPE(Anim);
	CLEAR_CONTAIER_CLASS_AND_TYPE(Building);
	CLEAR_CONTAIER_CLASS_AND_TYPE(Bullet);
	CLEAR_CONTAIER_CLASS_AND_TYPE(House);
	CLEAR_CONTAIER_CLASS_AND_TYPE(Infantry);
	CLEAR_CONTAIER_CLASS_AND_TYPE(Particle);
	CLEAR_CONTAIER_CLASS_AND_TYPE(ParticleSystem);
	CLEAR_CONTAIER_CLASS_AND_TYPE(Terrain);
	CLEAR_CONTAIER_CLASS_AND_TYPE(VoxelAnim);
	CLEAR_CONTAIER_CLASS_AND_TYPE(Unit);
	CLEAR_CONTAIER_CLASS(AITriggerTypeExtContainer);
	CLEAR_CONTAIER_CLASS(SuperExtContainer);
	CLEAR_CONTAIER_CLASS(SWTypeExtContainer);
	CLEAR_CONTAIER_CLASS(TeamExtContainer);
	CLEAR_CONTAIER_CLASS(BombExtContainer);
	CLEAR_CONTAIER_CLASS(CellExtContainer);
	CLEAR_CONTAIER_CLASS(IsometricTileTypeExtContainer);
	CLEAR_CONTAIER_CLASS(OverlayTypeExtContainer);
	CLEAR_CONTAIER_CLASS(RadSiteExtContainer);
	CLEAR_CONTAIER_CLASS(ScriptExtContainer);
	CLEAR_CONTAIER_CLASS(ScriptTypeExtContainer);
	CLEAR_CONTAIER_CLASS(SideExtContainer);
	CLEAR_CONTAIER_CLASS(SmudgeTypeExtContainer);
	CLEAR_CONTAIER_CLASS(TemporalExtContainer);
	CLEAR_CONTAIER_CLASS(TiberiumExtContainer);
	CLEAR_CONTAIER_CLASS(TEventExtContainer);
	CLEAR_CONTAIER_CLASS(TriggerExtContainer);
	CLEAR_CONTAIER_CLASS(WarheadTypeExtContainer);
	CLEAR_CONTAIER_CLASS(WeaponTypeExtContainer);
	CLEAR_CONTAIER_CLASS(WaveExtContainer);
	CLEAR_CONTAIER_CLASS(TActionExtContainer);
	CLEAR_CONTAIER_CLASS(TeamTypeExtContainer);
	CLEAR_CONTAIER_CLASS(TaskForceExtContainer);

	CLEAR_CLASS(EboltExtData);
	CLEAR_CLASS(HugeBar);

	Handles::Array.clear();
	PrismForwarding::Array.clear();
	ShieldClass::Array.clear();

	CLEAR_CLASS_NONSTATIC(FlyingStrings::Instance);
	CLEAR_CLASS_NONSTATIC(BannerManagerClass::Instance);

	CLEAR_TYPE_CLASS(PhobosAttachEffect);
	CLEAR_TYPE_CLASS(Armor);
	CLEAR_TYPE_CLASS(Action);
	CLEAR_TYPE_CLASS(Banner);
	CLEAR_TYPE_CLASS(Bar);
	CLEAR_TYPE_CLASS(Color);
	CLEAR_TYPE_CLASS(Cursor);
	CLEAR_TYPE_CLASS(PixelFX);
	CLEAR_TYPE_CLASS(DigitalDisplay);
	CLEAR_CLASS(GenericPrerequisite);
	CLEAR_TYPE_CLASS(HealthBar);
	CLEAR_TYPE_CLASS(Hover);
	CLEAR_TYPE_CLASS(Immunity);
	CLEAR_TYPE_CLASS(Insignia);
	CLEAR_TYPE_CLASS(LaserTrail);
	CLEAR_TYPE_CLASS(Rad);
	CLEAR_TYPE_CLASS(Rocket);
	CLEAR_TYPE_CLASS(SelectBox);
	CLEAR_TYPE_CLASS(Shield);
	CLEAR_TYPE_CLASS(Tunnel);

	CLEAR_CLASS(FakeIonBlastClass);
	CLEAR_CLASS(PhobosGlobal);

	MouseClassExt::ClearCameos();
	MouseClassExt::ClearMappedAction();

	//reset the IteratorValue counter for the parser
	FakeCCINIClass::Reset();

	LaserDrawClassExtData::Clear();
	FoggedObject::Clear();

	MapChoiceBoxClass::Clear();
	MapTextBoxClass::Clear();

	CLEAR_TYPE_CLASS(TextBox);
	CLEAR_TYPE_CLASS(ChoiceBox);
}

#pragma endregion