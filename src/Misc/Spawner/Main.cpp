#include "Main.h"

#include <Phobos.h>

#include <Utilities/Debug.h>
#include <Utilities/Patch.h>
#include <Utilities/GameConfig.h>

#include <LoadOptionsClass.h>
#include <UDPInterfaceClass.h>
#include <IPXManagerClass.h>

#include <Misc/Multithread.h>

#include <Ext/Event/Body.h>

#include <Ext/House/Body.h>
#include <Ext/INI/Body.h>

#include "DumpTypeDataArrayToFile.h"
#include "NetHack.h"
#include "ProtocolZero.h"
#include "FrameGate.h"

#include <GameOptionsClass.h>
#include <WWMessageBox.h>
#include <BeaconManagerClass.h>

ASMJIT_PATCH(0x683B97, StartScenarion_WhyCrash, 0x5)
{
	const auto opt = GameModeOptionsClass::Instance->ScenarioIndex;
	
	//Otamaa : not sure if this ScenarioIndex set properly ?
	// because the MPMission vector was also not allocated 
	// so something wrong here
	if (opt != -1) {
		DynamicVectorClass<MultiMission*>* pMult = SessionClass::MPlayerScenarios.operator->();
		if(pMult->IsAllocated){
			const auto pItem = pMult->Items[opt];
			R->ESI(pItem);
			return 0x683BAA;
		}
	}

	return 0x683BCE;
}

#pragma region defines
std::list<MixFileClass*> SpawnerMain::LoadedMixFiles;
SpawnerMain::GameConfigs SpawnerMain::GameConfigs::m_Ptr {};
SpawnerMain::Configs SpawnerMain::Configs::m_Ptr {};

bool SpawnerMain::Configs::Enabled; // false
bool SpawnerMain::Configs::Active; //false
bool SpawnerMain::Configs::DoSave;
int SpawnerMain::Configs::NextAutoSaveFrame { -1 };
int SpawnerMain::Configs::NextAutoSaveNumber;

SpawnerMain::GameConfigs::GameConfigs()
	: MPModeIndex { 1 }
	, Bases { true }
	, Credits { 10000 }
	, BridgeDestroy { true }
	, Crates { false }
	, ShortGame { false }
	, SuperWeapons { true }
	, BuildOffAlly { false }
	, GameSpeed { 0 }
	, MultiEngineer { false }
	, UnitCount { 0 }
	, AIPlayers { 0 }
	, AIDifficulty { 1 }
	, AlliesAllowed { false }
	, HarvesterTruce { false }
	, FogOfWar { false }
	, MCVRedeploy { true }
	, UIGameMode { L"" }
	, SpecialHouseIsAlly { true }

	// SaveGame
	, LoadSaveGame { false }
	, SavedGameDir { "Saved Games" }
	, SaveGameName { "" }
	, CustomMissionID { 0 }

	, AutoSaveCount { -1 }
	, AutoSaveInterval { 7200 }
	, NextAutoSaveNumber { 0 }
	, ShowMPSaveGameButton { true }
	, DisableSaveLoad { false }

	// Scenario Options
	, Seed { 0 }
	, TechLevel { 10 }
	, IsCampaign { false }
	, Tournament { 0 }
	, WOLGameID { 0xDEADBEEF }
	, ScenarioName { "spawnmap.ini" }
	, MapID { "" }
	, MapHash { "" }
	, UIMapName { L"" }
	, ReadMissionSection { false }

	// Network Options
	, Protocol { 2 }
	, FrameSendRate { 4 }
	, ReconnectTimeout { 2400 }
	, ConnTimeout { 3600 }
	, MaxAhead { -1 }
	, PreCalcMaxAhead { 0 }
	, MaxLatencyLevel { 0xFF }
	, FrameAwareGate { true }
	, ForceMultiplayer { false }
	, Host { false }

	// Tunnel Options
	, TunnelId { 0 }
	, TunnelIp { "0.0.0.0" }
	, TunnelPort { 0 }
	, ListenPort { 1234 }

	// Players Options
	, Players {
		PlayerConfig(),
		PlayerConfig(),
		PlayerConfig(),
		PlayerConfig(),

		PlayerConfig(),
		PlayerConfig(),
		PlayerConfig(),
		PlayerConfig()
	}

	// Houses Options
	, Houses {
		HouseConfig(),
		HouseConfig(),
		HouseConfig(),
		HouseConfig(),

		HouseConfig(),
		HouseConfig(),
		HouseConfig(),
		HouseConfig()
	}

	// Extended Options
	, QuickMatch { false }
	, DisableGameSpeed { false }
	, SpawnerHackMPNodes { false }
	, SkipScoreScreen { Configs::m_Ptr.SkipScoreScreen }
	, WriteStatistics { false }
	, GenerateStatistics { true }
	, AINamesByDifficulty { false }
	, ContinueWithoutHumans { false }
	, DefeatedBecomesObserver { false }
	, Observer_ShowAIOnSidebar { true }
	, Observer_ShowMultiplayPassive { false }
	, DisableChat { false }
	// Custom Mixes
	, PreloadMixes {}
	, PostloadMixes {}
{
}

#pragma endregion

static FORCEDINLINE void ReadListFromSection(CCINIClass* pINI, const char* pSection, std::list<std::string>& strings)
{
	if (!pINI->GetSection(pSection))
		return;

	for (int i = 0; i < pINI->GetKeyCount(pSection); ++i)
	{
		char buffer[0x80];

		if (pINI->ReadString(pSection, pINI->GetKeyName(pSection, i), Phobos::readDefval, buffer) > 0) {
			strings.emplace_back(buffer);
		}
	}
}

#define SPAWNER_PRODUCT_NAME "YR-Spawner"
#define SPAWNER_FILE_DESCRIPTION "CnCNet5: Spawner"

void SpawnerMain::CmdLineParse(char* pArg)
{
	if (0 == strcasecmp(pArg, "-SPAWN"))
	{
		Phobos::Otamaa::NoCD = true;
		SpawnerMain::Configs::Enabled = true;
	}
	else if (0 == strcasecmp(pArg, "-DumpTypes"))
	{
		SpawnerMain::Configs::m_Ptr.DumpTypes = true;
	}
}

void SpawnerMain::PrintInitializeLog() {
	Debug::LogInfo("Initialized " SPAWNER_PRODUCT_NAME "");
}

void SpawnerMain::ReadRA2MDConfig()
{
	auto pINI = CCINIClass::INI_RA2MD.ptr();

	if (pINI->GetSection(GameStrings::Options())) {
		auto pMainConfigs = SpawnerMain::GetMainConfigs();
		pMainConfigs->MPDebug = pINI->ReadBool(GameStrings::Options(), "MPDEBUG", pMainConfigs->MPDebug);
		pMainConfigs->SingleProcAffinity = pINI->ReadBool(GameStrings::Options(), "SingleProcAffinity", pMainConfigs->SingleProcAffinity);
		pMainConfigs->DisableEdgeScrolling = pINI->ReadBool(GameStrings::Options(), "DisableEdgeScrolling", pMainConfigs->DisableEdgeScrolling);
		pMainConfigs->QuickExit = pINI->ReadBool(GameStrings::Options(), "QuickExit", pMainConfigs->QuickExit);
		pMainConfigs->SkipScoreScreen = pINI->ReadBool(GameStrings::Options(), "SkipScoreScreen", pMainConfigs->SkipScoreScreen);
		pMainConfigs->DDrawHandlesClose = pINI->ReadBool(GameStrings::Options(), "DDrawHandlesClose", pMainConfigs->DDrawHandlesClose);
		pMainConfigs->SpeedControl = pINI->ReadBool(GameStrings::Options(), "SpeedControl", pMainConfigs->SpeedControl);
		pMainConfigs->AllowTaunts = pINI->ReadBool(GameStrings::Options(), "AllowTaunts", pMainConfigs->AllowTaunts);
		pMainConfigs->AllowChat = pINI->ReadBool(GameStrings::Options(), "AllowChat", pMainConfigs->AllowChat);
	}

	if (pINI->GetSection(GameStrings::Video())) {
		auto pMainConfigs = SpawnerMain::GetMainConfigs();
		pMainConfigs->WindowedMode = pINI->ReadBool(GameStrings::Video(), "Video.Windowed", pMainConfigs->WindowedMode);
		pMainConfigs->NoWindowFrame = pINI->ReadBool(GameStrings::Video(), "NoWindowFrame", pMainConfigs->NoWindowFrame);
		pMainConfigs->DDrawTargetFPS = pINI->ReadInteger(GameStrings::Video(), "DDrawTargetFPS", pMainConfigs->DDrawTargetFPS);
	}

	const char* pDebugSection = "Debug";
	if (pINI->GetSection(pDebugSection)) {
		auto pMainConfigs = SpawnerMain::GetMainConfigs();
		pMainConfigs->ForceMultiplayer = pINI->ReadBool(pDebugSection, "ForceMultiplayer", pMainConfigs->ForceMultiplayer);
		pMainConfigs->MPDebug = pINI->ReadBool(pDebugSection, "MPDebug", pMainConfigs->MPDebug);
		pMainConfigs->MPDebugShow = pINI->ReadBool(pDebugSection, "MPDebug.Show", pMainConfigs->MPDebugShow);
		pMainConfigs->WriteStatistics = pINI->ReadBool(pDebugSection, "WriteStatistics", pMainConfigs->WriteStatistics);
	}
}

void SpawnerMain::ApplyStaticOptions()
{
	auto pMainConfigs = SpawnerMain::GetMainConfigs();

	if (pMainConfigs->MPDebug)
	{
		Game::EnableMPDebug = true;
		Game::DrawMPDebugStats = pMainConfigs->MPDebugShow;
		Game::EnableMPSyncDebug = true;

		// Fixes text layout in the MPDebug panel
		//Patch::Apply_TYPED<DWORD>(0x542A19, { 312 });
		//Patch::Apply_TYPED<DWORD>(0x542AA6, { 322 });
		//Patch::Apply_TYPED<DWORD>(0x542B08, { 332 });
		//Patch::Apply_TYPED<DWORD>(0x542B72, { 342 });
		//Patch::Apply_TYPED<DWORD>(0x542BD4, { 352 });
		//Patch::Apply_TYPED<DWORD>(0x542C94, { 362 });
		//Patch::Apply_TYPED<DWORD>(0x542CF7, { 372 });
		//Patch::Apply_TYPED<DWORD>(0x542D5E, { 382 });
		//Patch::Apply_TYPED<DWORD>(0x542DC2, { 392 });
	}

	if (pMainConfigs->SingleProcAffinity) {
		DWORD_PTR const processAffinityMask = 1;
		SetProcessAffinityMask(Patch::CurrentProcess, processAffinityMask);
	}

	if (pMainConfigs->WindowedMode)
	{
		GameOptionsClass::WindowedMode = true;

		if (pMainConfigs->NoWindowFrame) {
			Patch::Apply_RAW(0x777CC0, // CreateMainWindow
			{
				0x68, 0x00, 0x00, 0x0A, 0x86 // push    0x860A0000; vs 0x02CA0000
			});
		}
	}

	if (pMainConfigs->SpeedControl)
	{
		Game::SpeedControl = true;
	}

	if(SessionClass::Instance->GameMode == GameMode::LAN)
		Game::LANTaunts = pMainConfigs->AllowTaunts;
	else if(SessionClass::Instance->GameMode == GameMode::Internet)
		Game::WOLTaunts =  pMainConfigs->AllowTaunts;

	// Set 3rd party ddraw.dll options
	for (auto& dllData : Patch::ModuleDatas) {
		if (IS_SAME_STR_I(dllData.ModuleName.c_str(), "ddraw.dll")) {
			if (bool* gameHandlesClose = (bool*)GetProcAddress(dllData.Handle, "GameHandlesClose"))
				*gameHandlesClose = !pMainConfigs->DDrawHandlesClose;

			LPDWORD TargetFPS = (LPDWORD)GetProcAddress(dllData.Handle, "TargetFPS");
			if (TargetFPS && pMainConfigs->DDrawTargetFPS != -1)
				*TargetFPS = pMainConfigs->DDrawTargetFPS;

			break;
		}
	}
}

COMPILETIMEEVAL const char* PlayerSectionArray[8] = {
	"Settings",
	"Other1",
	"Other2",
	"Other3",
	"Other4",
	"Other5",
	"Other6",
	"Other7"
};

COMPILETIMEEVAL const char* MultiTagArray[8] = {
	"Multi1",
	"Multi2",
	"Multi3",
	"Multi4",
	"Multi5",
	"Multi6",
	"Multi7",
	"Multi8"
};

COMPILETIMEEVAL const char* AlliancesSectionArray[8] = {
	"Multi1_Alliances",
	"Multi2_Alliances",
	"Multi3_Alliances",
	"Multi4_Alliances",
	"Multi5_Alliances",
	"Multi6_Alliances",
	"Multi7_Alliances",
	"Multi8_Alliances"
};

COMPILETIMEEVAL const char* AlliancesTagArray[8] = {
	"HouseAllyOne",
	"HouseAllyTwo",
	"HouseAllyThree",
	"HouseAllyFour",
	"HouseAllyFive",
	"HouseAllySix",
	"HouseAllySeven",
	"HouseAllyEight"
};

int  FakeCCINIClass::GetStringOld(const char* section, const char* entry, const char* defvalue, char* buffer, size_t length)
{
	EPILOG_THISCALL;
	// It's 5 bytes corrupted by the ares hook
	_asm { sub  esp, 0xC };
	_asm { xor eax, eax };

	_asm { mov edx, 0x528A10 + 5 };
	_asm { jmp edx }
	/*
		// --- Early-out guards (original order preserved) ---
		if (!buffer)    return 0;
		if (length < 2) return 0;
		if (!section)   return 0;
		if (!entry)     return 0;

		// Helper lambda: write defvalue (or "") into buffer and return length.
		// Replaces LABEL_36 block.
		auto finalise = [&]() -> int
			{
				if (!defvalue)
				{
					buffer[0] = '\0';
					return 0;
				}
				CRT::strncpy(buffer, defvalue, length);
				buffer[length - 1] = '\0';
				CRT::strtrim(buffer);
				return static_cast<int>(strlen(buffer));
			};

		// --- Section lookup ---
		INISection* sectionPtr = nullptr;

		if (section == this->CurrentSectionName)
		{
			// Cache hit — skip CRC + index search.
			sectionPtr = this->CurrentSection;
		}
		else
		{
			uint32_t sectionHash = SafeChecksummer {}(section, strlen(section));

			if (!this->SectionIndex.IsPresent(sectionHash))
			{
				this->CurrentSectionName = nullptr;
				this->CurrentSection = nullptr;
				return finalise();
			}

			// FetchIndex returns nullptr (TValue{}) on miss; IsPresent already guarded above.
			sectionPtr = this->SectionIndex.FetchIndex(sectionHash);

			if (!sectionPtr)
			{
				this->CurrentSectionName = nullptr;
				this->CurrentSection = nullptr;
				return finalise();
			}

			this->CurrentSection = sectionPtr;
			this->CurrentSectionName = section;
		}

		if (!sectionPtr)
			return finalise();

		uint32_t entryHash = SafeChecksummer {}(entry, strlen(entry));

		auto& entryIndex = sectionPtr->EntryIndex;

		if (!entryIndex.IsPresent(entryHash))
			return finalise();

		INIEntry* entryPtr = entryIndex.FetchIndex(entryHash);
		if (!entryPtr)
			return finalise();

		const char* value = entryPtr->Value;
		if (!value)
			return finalise();

		CRT::strncpy(buffer, value, length);
		buffer[length - 1] = '\0';
		CRT::strtrim(buffer);
		return static_cast<int>(strlen(buffer));
	*/
}

bool FakeCCINIClass::WriteStringOld(const char* section, const char* entry, const char* string)
{
	if (!section || !entry)
		return false;

	// -----------------------------------------------------------------------
	// 1. Find or create the target section
	// -----------------------------------------------------------------------
	const int sectionCrc = SafeChecksummer()(section, std::strlen(section));

	INISection* pSection = nullptr;

	if (this->SectionIndex.IsPresent(sectionCrc))
	{
		pSection = this->SectionIndex.Archive->Data;
	}
	else
	{
		pSection = GameCreate<INISection>();

		if (!pSection)
			return false;

		pSection->Name = _strdup(section);
		pSection->Comments = nullptr;

		this->Sections.AddTail(pSection);

		const int newSectionCrc = SafeChecksummer()(pSection->Name, std::strlen(pSection->Name));

		this->SectionIndex.AddIndex(newSectionCrc, pSection);
	}

	// -----------------------------------------------------------------------
	// 2. Find existing entry — save comment fields, erase from index + list
	// -----------------------------------------------------------------------
	INIComment* savedComments = nullptr;
	char* savedCommentString = nullptr;
	int         savedPreIndent = 0;
	int         savedPostIndent = 0;
	int         savedCommentCursor = 0;

	if (pSection->EntryIndex.IsPresent(SafeChecksummer()(entry, std::strlen(entry)))) {

		INIEntry* existing = pSection->EntryIndex.Archive->Data;

		// Lift comment fields off the old entry before destroying it
		savedComments = existing->Comments;
		savedCommentString = existing->CommentString;
		savedPreIndent = existing->PreIndentCursor;
		savedPostIndent = existing->PostIndentCursor;
		savedCommentCursor = existing->CommentCursor;

		existing->Comments = nullptr;
		existing->CommentString = nullptr;

		// Remove from EntryIndex
		pSection->EntryIndex.RemoveIndex(SafeChecksummer()(existing->Key, std::strlen(existing->Key)));
		GameDelete<true, false>(existing);
	}

	// -----------------------------------------------------------------------
	// 3. Erase-only: null/empty string means just remove the entry
	// -----------------------------------------------------------------------
	if (!string || !std::strlen(string))
		return true;

	// -----------------------------------------------------------------------
	// 4. Allocate and link the new entry
	// -----------------------------------------------------------------------
	auto cleanup = [&]() -> bool
		{
			std::free(savedCommentString);
			Free_Comment_List(savedComments);
			return false;
		};

	INIEntry* newEntry = GameCreate<INIEntry>(
		_strdup(entry),
		_strdup(string),
		savedComments,
		savedCommentString,
		savedCommentCursor,
		savedPreIndent,
		savedPostIndent);

	if (!newEntry)
		return cleanup();

	pSection->Entries.AddTail(newEntry);
	pSection->EntryIndex.AddIndex(SafeChecksummer()(newEntry->Key, std::strlen(newEntry->Key)), newEntry);
	return true;
}
#include <string>

void SpawnerMain::GameConfigs::LoadFromINIFile(CCINIClass* pINI)
{
	if (!pINI)
		return;

	//if(pINI->GetSection(GameStrings::Settings()))
	{

		{ // Game Mode Options
			MPModeIndex = pINI->ReadInteger(GameStrings::Settings(), GameStrings::GameMode(), MPModeIndex);
			Bases = pINI->ReadBool(GameStrings::Settings(), GameStrings::Bases(), Bases);
			Credits = pINI->ReadInteger(GameStrings::Settings(), GameStrings::Credits(), Credits);
			BridgeDestroy = pINI->ReadBool(GameStrings::Settings(), "BridgeDestroy", BridgeDestroy);
			Crates = pINI->ReadBool(GameStrings::Settings(), GameStrings::Crates(), Crates);
			ShortGame = pINI->ReadBool(GameStrings::Settings(), GameStrings::ShortGame(), ShortGame);
			// cncnet/spawner using `Superweapons` is this typo or intention ? , idk
			// please report if there is a problem @Otamaa
			SuperWeapons = pINI->ReadBool(GameStrings::Settings(), GameStrings::SuperWeapons(), SuperWeapons);
			SuperWeapons = pINI->ReadBool(GameStrings::Settings(), "Superweapons", SuperWeapons);
			BuildOffAlly = pINI->ReadBool(GameStrings::Settings(), GameStrings::BuildOffAlly(), BuildOffAlly);
			GameSpeed = pINI->ReadInteger(GameStrings::Settings(), GameStrings::GameSpeed(), GameSpeed);
			MultiEngineer = pINI->ReadBool(GameStrings::Settings(), GameStrings::MultiEngineer(), MultiEngineer);
			UnitCount = pINI->ReadInteger(GameStrings::Settings(), GameStrings::UnitCount(), UnitCount);
			AIPlayers = pINI->ReadInteger(GameStrings::Settings(), GameStrings::AIPlayers(), AIPlayers);
			AIDifficulty = pINI->ReadInteger(GameStrings::Settings(), GameStrings::AIDifficulty(), AIDifficulty);
			AlliesAllowed = pINI->ReadBool(GameStrings::Settings(), GameStrings::AlliesAllowed(), AlliesAllowed);
			HarvesterTruce = pINI->ReadBool(GameStrings::Settings(), GameStrings::HarvesterTruce(), HarvesterTruce);
			FogOfWar = pINI->ReadBool(GameStrings::Settings(), GameStrings::FogOfWar(), FogOfWar);
			MCVRedeploy = pINI->ReadBool(GameStrings::Settings(), GameStrings::MCVRedeploy(), MCVRedeploy);

			if (((FakeCCINIClass*)pINI)->GetStringOld(GameStrings::Settings(), "UIGameMode", Phobos::readDefval, Phobos::readBuffer, Phobos::readLength) > 0)
				PhobosCRT::StringToWideString(this->UIGameMode, sizeof(this->UIGameMode) / sizeof(wchar_t) , Phobos::readBuffer);
			}

		{ // SaveGame Options
			LoadSaveGame = pINI->ReadBool(GameStrings::Settings(), "LoadSaveGame", LoadSaveGame);
			/* SavedGameDir */
			pINI->ReadString(GameStrings::Settings(), "SavedGameDir", SavedGameDir, SavedGameDir, sizeof(SavedGameDir));
			/* SaveGameName */
			pINI->ReadString(GameStrings::Settings(), "SaveGameName", SaveGameName, SaveGameName, sizeof(SaveGameName));

			AutoSaveCount = pINI->ReadInteger(GameStrings::Settings(), "AutoSaveCount", AutoSaveCount);
			AutoSaveInterval = pINI->ReadInteger(GameStrings::Settings(), "AutoSaveInterval", AutoSaveInterval);
			NextAutoSaveNumber = pINI->ReadInteger(GameStrings::Settings(), "NextAutoSaveNumber", NextAutoSaveNumber);

			CustomMissionID = pINI->ReadInteger(GameStrings::Settings(), "CampaignID", CustomMissionID);
			ShowMPSaveGameButton = pINI->ReadBool(GameStrings::Settings(), "ShowMPSaveGameButton", ShowMPSaveGameButton);
			DisableSaveLoad = pINI->ReadBool(GameStrings::Settings(), "DisableSaveLoad", DisableSaveLoad);
		}

		{ // Scenario Options
			Seed = pINI->ReadInteger(GameStrings::Settings(), "Seed", Seed);
			TechLevel = pINI->ReadInteger(GameStrings::Settings(), GameStrings::TechLevel(), TechLevel);
			IsCampaign = pINI->ReadBool(GameStrings::Settings(), "IsSinglePlayer", IsCampaign);
			Tournament = pINI->ReadInteger(GameStrings::Settings(), "Tournament", Tournament);
			WOLGameID = pINI->ReadInteger(GameStrings::Settings(), "GameID", WOLGameID);
			/* ScenarioName*/
			pINI->ReadString(GameStrings::Settings(), GameStrings::Scenario(), ScenarioName, ScenarioName, sizeof(ScenarioName));
			/* MapID          */ 
			pINI->ReadString(GameStrings::Settings(), "MapID", "", MapID, sizeof(MapID));

			/* MapHash*/
			pINI->ReadString(GameStrings::Settings(), "MapHash", MapHash, MapHash, sizeof(MapHash));
			ReadMissionSection = pINI->ReadBool(GameStrings::Settings(), "ReadMissionSection", ReadMissionSection);

			if (((FakeCCINIClass*)pINI)->GetStringOld(GameStrings::Settings(), "UIMapName", "", Phobos::readBuffer, Phobos::readLength) > 0)
				PhobosCRT::StringToWideString(this->UIMapName, sizeof(this->UIMapName) / sizeof(wchar_t) , Phobos::readBuffer);
			}

		{ // Network Options
			Protocol = pINI->ReadInteger(GameStrings::Settings(), "Protocol", Protocol);
			FrameSendRate = pINI->ReadInteger(GameStrings::Settings(), "FrameSendRate", FrameSendRate);
			ReconnectTimeout = pINI->ReadInteger(GameStrings::Settings(), "ReconnectTimeout", ReconnectTimeout);
			ConnTimeout = pINI->ReadInteger(GameStrings::Settings(), "ConnTimeout", ConnTimeout);
			MaxAhead = pINI->ReadInteger(GameStrings::Settings(), "MaxAhead", MaxAhead);
			PreCalcMaxAhead = pINI->ReadInteger(GameStrings::Settings(), "PreCalcMaxAhead", PreCalcMaxAhead);
			MaxLatencyLevel = (byte)pINI->ReadInteger(GameStrings::Settings(), "MaxLatencyLevel", (int)MaxLatencyLevel);
			FrameAwareGate = pINI->ReadBool(GameStrings::Settings(), "FrameAwareGate", FrameAwareGate);
			ForceMultiplayer = pINI->ReadBool(GameStrings::Settings(), "ForceMultiplayer", ForceMultiplayer);
			Host             = pINI->ReadBool(GameStrings::Settings(), "Host", Host);

		}

		{ // Tunnel Options
			// Otama : ?????????
			TunnelId = pINI->ReadInteger(GameStrings::Settings(), "Port", TunnelId);
			ListenPort = pINI->ReadInteger(GameStrings::Settings(), "Port", ListenPort);
		}

		// Extended Options
		SpawnerHackMPNodes = pINI->ReadBool(GameStrings::Settings(), "UseMPAIBaseNodes", SpawnerHackMPNodes);
		DisableGameSpeed = pINI->ReadBool(GameStrings::Settings(), "DisableGameSpeed", DisableGameSpeed);
		QuickMatch = pINI->ReadBool(GameStrings::Settings(), "QuickMatch", QuickMatch);
		SkipScoreScreen = pINI->ReadBool(GameStrings::Settings(), "SkipScoreScreen", SkipScoreScreen);
		WriteStatistics = pINI->ReadBool(GameStrings::Settings(), "WriteStatistics", WriteStatistics);
		GenerateStatistics = pINI->ReadBool(GameStrings::Settings(), "GenerateStatistics", GenerateStatistics);
		AINamesByDifficulty = pINI->ReadBool(GameStrings::Settings(), "AINamesByDifficulty", AINamesByDifficulty);
		ContinueWithoutHumans = pINI->ReadBool(GameStrings::Settings(), "ContinueWithoutHumans", ContinueWithoutHumans);
		DefeatedBecomesObserver = pINI->ReadBool(GameStrings::Settings(), "DefeatedBecomesObserver", DefeatedBecomesObserver);
		Observer_ShowAIOnSidebar = pINI->ReadBool(GameStrings::Settings(), "Observer.ShowAIOnSidebar", Observer_ShowAIOnSidebar);
		Observer_ShowMultiplayPassive = pINI->ReadBool(GameStrings::Settings(), "Observer.ShowMultiplayPassiveOnSidebar",  Phobos::Otamaa::IsAdmin  ? true : Observer_ShowMultiplayPassive);
		DisableChat = pINI->ReadBool(GameStrings::Settings(), "DisableChat", DisableChat);
	}

	//if (pINI->GetSection(GameStrings::Tunnel())) 
	{
		pINI->ReadString(GameStrings::Tunnel(), "Ip", TunnelIp, TunnelIp, sizeof(TunnelIp));
		TunnelPort = pINI->ReadInteger(GameStrings::Tunnel(), "Port", TunnelPort);
	}

			// Players Options
	for (char i = 0; i < (char)std::size(Players); ++i) {
		(&Players[i])->LoadFromINIFile(pINI, i);
		(&Houses[i])->LoadFromINIFile(pINI, i);
	}

	// Custom Mixes
	ReadListFromSection(pINI, "PreloadMixes", PreloadMixes);
	ReadListFromSection(pINI, "PostloadMixes", PostloadMixes);
}

bool SpawnerMain::GameConfigs::GetMapNameFromMapID(char* pBuffer, std::size_t bufferSize) const
{
	if (!pBuffer || bufferSize == 0)
		return false;

	std::string_view mapID { this->MapID };
	const auto separator = mapID.find_last_of("/\\");
	if (separator != std::string_view::npos)
		mapID.remove_prefix(separator + 1);

	const auto mapName = mapID.substr(0, mapID.find_last_of('.'));
	if (mapName.empty() || mapName.size() >= bufferSize)
	{
		pBuffer[0] = '\0';
		return false;
	}

	mapName.copy(pBuffer, mapName.size());
	pBuffer[mapName.size()] = '\0';
	return true;
}

void SpawnerMain::GameConfigs::PlayerConfig::LoadFromINIFile(CCINIClass* pINI, int index)
{
	if (!pINI || index >= 8)
		return;

	const char* pSection = PlayerSectionArray[index];
	const char* pMultiTag = MultiTagArray[index];

	if (pINI->GetSection(pSection))
	{
		this->IsHuman = true;
		this->Difficulty = -1;

		if (((FakeCCINIClass*)pINI)->GetStringOld(pSection, "Name", Phobos::readDefval, Phobos::readBuffer, Phobos::readLength)){
			PhobosCRT::StringToWideString(this->Name, sizeof(this->Name) / sizeof(wchar_t) , Phobos::readBuffer);
		}

		this->Color = pINI->ReadInteger(pSection, GameStrings::Color(), this->Color);
		this->Country = pINI->ReadInteger(pSection, "Side", this->Country);
		this->IsObserver = pINI->ReadBool(pSection, "IsSpectator", this->IsObserver);

		pINI->ReadString(pSection, "Ip", this->Ip, this->Ip, sizeof(this->Ip));
		this->Port = pINI->ReadInteger(pSection, "Port", this->Port);
	}
	else if (!IsHuman)
	{
		this->Color = pINI->ReadInteger("HouseColors", pMultiTag, this->Color);
		this->Country = pINI->ReadInteger("HouseCountries", pMultiTag, this->Country);
		this->Difficulty = pINI->ReadInteger("HouseHandicaps", pMultiTag, this->Difficulty);
	}

	Debug::LogInfo("Reading Config for[{}  - {}] Color [{}]", pSection, pMultiTag, this->Color);
}

void SpawnerMain::GameConfigs::HouseConfig::LoadFromINIFile(CCINIClass* pINI, int index)
{
	if (!pINI || index >= 8)
		return;

	const char* pAlliancesSection = AlliancesSectionArray[index];
	const char* pMultiTag = MultiTagArray[index];

	this->IsObserver = pINI->ReadBool("IsSpectator", pMultiTag, this->IsObserver);
	this->SpawnLocations = pINI->ReadInteger("SpawnLocations", pMultiTag, SpawnLocations);

	if (pINI->GetSection(pAlliancesSection))
	{
		for (int i = 0; i < 8; i++)
			this->Alliances[i] = pINI->ReadInteger(pAlliancesSection, AlliancesTagArray[i], this->Alliances[i]);
	}
}

void SpawnerMain::GameConfigs::Init() {

	if (!SpawnerMain::Configs::Enabled)
		return;

	//SpawnerMain::GameConfigs::m_Ptr = std::make_unique<SpawnerMain::GameConfigs>();

	GameConfig file { SpawnerMain::SpawnerFileName };
	file.OpenINIAction([&file](CCINIClass* pFile) {
		Debug::LogInfo("SpawnerMain::GameConfigs::Init Reading file {}", file.filename());
		SpawnerMain::GameConfigs::m_Ptr.LoadFromINIFile(pFile);
	});

	Patch::Apply_CALL(0x48CDD3, SpawnerMain::GameConfigs::StartGame); // Main_Game
	Patch::Apply_CALL(0x48CFAA, SpawnerMain::GameConfigs::StartGame); // Main_Game
	
	{
		// Let observers use a camera start without reserving it for their house.
		Patch::Apply_LJMP(0x5D69BF, 0x5D69D1); // MPGameModeClass::AssignStartingPositionsToHouse

		// Skip negative starting points before using them as waypoint indices.
		Patch::Apply_RAW(0x5D6C18, { // MPGameModeClass::StartingPositionsToHouseBaseCells
			0x83, 0xFE, 0x00, // cmp esi, 0
			0x7C, 0x19        // jl 0x5D6C36
		});
	}

	{ // HousesStuff
		Patch::Apply_CALL(0x68745E, SpawnerMain::GameConfigs::AssignHouses); // Read_Scenario_INI
		Patch::Apply_CALL(0x68ACFF, SpawnerMain::GameConfigs::AssignHouses); // ScenarioClass::Read_INI

		Patch::Apply_LJMP(0x5D74A0, 0x5D7570); // MPGameModeClass_AllyTeams
		Patch::Apply_LJMP(0x5C3220, 0x5D7570);   // MPCooperative_AllyTeams
		Patch::Apply_LJMP(0x501721, 0x501736); // HouseClass_ComputerParanoid
		//Patch::Apply_LJMP(0x686A9E, 0x686AC6);
		// // ReadScenario_InitSomeThings -
		// Moved to a hook to allow conditional toggling of Special house's alliances.
	}

	// Skip negative starting points before using them as waypoint indices.
	Patch::Apply_RAW(0x5D6C18, { // MPGameModeClass::StartingPositionsToHouseBaseCells
		0x83, 0xFE, 0x00, // cmp esi, 0
		0x7C, 0x19        // jl 0x5D6C36
	});

	{ // NetHack
		Patch::Apply_CALL(0x7B3D75, NetHack::SendTo);   // UDPInterfaceClass::Message_Handler
		Patch::Apply_CALL(0x7B3EEC, NetHack::RecvFrom); // UDPInterfaceClass::Message_Handler
	}

	{ // Skip Intro, EA_WWLOGO and LoadScreen
		Patch::Apply_LJMP(0x52CB50, 0x52CB6E); // InitIntro_Skip
	}

	{ // Cooperative
		// PrepareGameResult needs campaign progress in co-op and is a no-op in the other modes.
		Patch::Apply_LJMP(0x55D0DF, 0x55D0E8); // AuxLoop_Cooperative_EndgameCrashFix

		// Bypass IsCooperative so LAN or Internet co-op show the multiplayer score screen.
		Patch::Apply_LJMP(0x685858, 0x68586C); // Do_Win
		Patch::Apply_LJMP(0x685FA2, 0x685FB6); // Do_Lose
	}

	// Set ConnTimeout
	Patch::Apply_TYPED<int>(0x6843C7, { SpawnerMain::GameConfigs::m_Ptr.ConnTimeout }); //  Scenario_Load_Wait

	// Show GameMode in DiplomacyDialog in Skirmish
	Patch::Apply_LJMP(0x658117, 0x658126); // RadarClass_DiplomacyDialog

	// Leaves bottom bar closed for losing players during last game frames
	Patch::Apply_LJMP(0x6D1639, 0x6D1640); // TabClass_6D1610

	// Allow surrendering to observe even when only one human is still playing
	Patch::Apply_LJMP(0x4F1993, 0x4F19C4); // AbortMissionDialog_Init_SkipHumanCount

	// Skip load *.PKT, *.YRO and *.YRM map files
	//Patch::Apply_LJMP(0x699AE0, 0x69A1B2); // SessionClass::Read_Scenario_Descriptions
}

#include <Utilities/FPStateGuard.h>
#include <VeinholeMonsterClass.h>
#include <Ext/Bomb/Body.h>

ASMJIT_PATCH(0x4A4420, SetVideoMode_RepairFPState, 0x9)
{
	FPStateGuard::ScopedRepair guard("SetDisplayMode");
	return 0;
}

void __fastcall _BombListClass_AI(FakeBombListClass* pThis)
{
	pThis->__AI();
	UpdateAllVeinholes();
	FPStateGuard::ScopedRepair guard("LogicFrameBegin");
}
DEFINE_FUNCTION_JUMP(CALL, 0x55B4E6, _BombListClass_AI)

bool __fastcall SpawnerMain::GameConfigs::StartGame() {

	if (SpawnerMain::Configs::Active)
		return 0;

	FPStateGuard::ScopedRepair guard("Spawner::StartGame");
	
	SpawnerMain::Configs::Active = true;
	Game::IsActive() = true;

	Game::InitUIStuff();

	char* pScenarioName = m_Ptr.ScenarioName;

	if (strstr(pScenarioName, "RA2->"))
		pScenarioName += sizeof("RA2->") - 1;

	if (strstr(pScenarioName, "PlayMovies->"))
	{
		pScenarioName += sizeof("PlayMovies->") - 1;
		char* context = nullptr;
		char* movieName = strtok_s(pScenarioName, Phobos::readDelims, &context);
		for (; movieName; movieName = strtok_s(nullptr, Phobos::readDelims, &context))
			Game::PlayMovie(movieName);

		return false;
	}

	SpawnerMain::GameConfigs::LoadSidesStuff();

	bool result = StartScenario(pScenarioName);

	if (SpawnerMain::GetMainConfigs()->DumpTypes)
		DumpTypeDataArrayToFile::Dump();

	WWMouseClass::PrepareScreen();

	return result;
}

void SpawnerMain::GameConfigs::AssignHouses() {
	ScenarioClass::AssignHouses();

	const int count = MinImpl(HouseClass::Array->Count, (int)std::size(SpawnerMain::GameConfigs::m_Ptr.Houses));
	for (int indexOfHouseArray = 0; indexOfHouseArray < count; indexOfHouseArray++)
	{
		const auto pHouse = HouseClass::Array->operator[](indexOfHouseArray);

		if (pHouse->Type->MultiplayPassive)
			continue;

		const auto pHousesConfig = &SpawnerMain::GameConfigs::m_Ptr.Houses[indexOfHouseArray];
		const int nSpawnLocations = pHousesConfig->SpawnLocations;
		const bool isObserver =pHouse->IsHumanPlayer && pHousesConfig->IsObserver;

		// Set Alliances
		for (char i = 0; i < (char)std::size(pHousesConfig->Alliances); ++i)
		{
			const int alliesIndex = pHousesConfig->Alliances[i];
			if (alliesIndex != -1)
				pHouse->Allies.Add(alliesIndex);
		}

		// Set AI UIName
		if (SpawnerMain::GameConfigs::m_Ptr.AINamesByDifficulty && !pHouse->IsHumanPlayer)
		{
			const auto pAIConfig = &SpawnerMain::GameConfigs::m_Ptr.Players[indexOfHouseArray];

			switch (pAIConfig->Difficulty)
			{
			case 0:
				wcscpy_s(pHouse->UIName, StringTable::FetchString(GameStrings::GUI_AIHard()));
				break;

			case 1:
				wcscpy_s(pHouse->UIName, StringTable::FetchString(GameStrings::GUI_AINormal()));
				break;

			case 2:
				wcscpy_s(pHouse->UIName, StringTable::FetchString(GameStrings::GUI_AIEasy()));
				break;
			default:
				break;
			}
		}

		// Set SpawnLocations
		if (!isObserver)
		{
			pHouse->StartingPoint = (nSpawnLocations < 0)
			? -2 : std::clamp(nSpawnLocations, 0, 7);
		}
		else
		{
			if (pHouse->MakeObserver())
				TabClass::Instance->ThumbActive = false;

			{ // Remove SpawnLocations for Observer
				ScenarioClass* pScenarioClass = ScenarioClass::Instance();
				for (char i = 0; i < (char)std::size(pScenarioClass->HouseIndices); ++i)
				{
					if (pHouse->ArrayIndex == pScenarioClass->HouseIndices[i])
						pScenarioClass->HouseIndices[i] = -1;
				}

				pHouse->StartingPoint = -1;
			}
		}

		// Set Bonus Money
		if (pHousesConfig->CreditsFactor != 1.0)
			pHouse->Balance = (int)(pHouse->Balance * pHousesConfig->CreditsFactor);

		// Set Handicap Difficulty
		if (pHousesConfig->HandicapDifficulty != -1)
			pHouse->AssignHandicap(pHousesConfig->HandicapDifficulty);
	}
}

bool SpawnerMain::GameConfigs::Reconcile_Players() {
	int i {};
	bool found {};
	int house {};
	HouseClass* pHouse = nullptr;

	// Just use this as Playernodes.
	auto& players = SessionClass::Instance->StartSpots;

	if (players.Count == 0)
		return true;

	for (i = 0; i < players.Count; i++)
	{
		found = false;

		for (house = 0; house < players.Count; house++)
		{
			pHouse = HouseClass::Array->Items[house];
			if (!pHouse)
				continue;

			//for (wchar_t c : players.Items[i]->Name)
			//	Debug::LogAndMessage("%c", (char)c);

			//Debug::LogAndMessage("\n");

			//for (wchar_t c : pHouse->UIName)
			//	Debug::LogAndMessage("%c", (char)c);

			//Debug::LogAndMessage("\n");

			if (!wcscmp(players.Items[i]->Name, pHouse->UIName))
			{
				found = true;
				break;
			}
		}

		if (!found) {
			Debug::Log("Reconcile_Players: player %d ('%ls') could not be matched to a saved house.\n",
					i, players.Items[i]->Name);

			return false;
		}
	}

	for (house = 0; house < players.Count; house++)
	{
		pHouse = HouseClass::Array->Items[house];

		if (!pHouse)
			continue;

		if (!pHouse->IsHumanPlayer)
			continue;

		found = false;
		for (i = 0; i < players.Count; i++)
		{
			if (!wcscmp(players.Items[i]->Name, pHouse->UIName))
			{
				found = true;
				players.Items[i]->HouseIndex = house;
				break;
			}
		}

		if (!found)
		{
			/**
			 *  Turn the player's house over to the computer's AI
			 */
			pHouse->IsHumanPlayer = false;
			pHouse->Production = true;
			pHouse->StaticData.IQLevel = RulesClass::Instance->IQData.MaxLevels;

			static fmt::basic_memory_buffer<wchar_t> buffer;
			buffer.clear();
			fmt::format_to(std::back_inserter(buffer), L"{} (AI)", pHouse->UIName);
			buffer.push_back(L'\0');
			std::wcscpy(pHouse->UIName, buffer.data());
			SessionClass::Instance->MPlayerCount--;
		}
	}

	if (SessionClass::Instance->MPlayerCount != players.Count) {
		Debug::Log("Reconcile_Players: player count mismatch (saved houses: %d, connected players: %d).\n",
			SessionClass::Instance->MPlayerCount, players.Count);
		return false;
	}

	return true;
}

void SpawnerMain::GameConfigs::RespondToSaveGame(EventClass* event) {
	SpawnerMain::Configs::DoSave = true;
}

static void Print_Saving_Game_Message2() {
	const int message_delay = (int)(RulesClass::Instance->MessageDelay * 900);
	auto str = StringTable::TryFetchStringOrReturnDefaultIfMissing("TXT_AUTOSAVE_MESSAGE", L"Saving game...");
	MessageListClass::Instance->AddMessage(nullptr, 0, str, 4, TextPrintType::Point6Grad | TextPrintType::UseGradPal | TextPrintType::FullShadow, message_delay, false);
	// Force a redraw so that our message gets printed.
	if (Game::SpecialDialog() == 0) {
		MapClass::Instance->MarkNeedsRedraw(2);
		MapClass::Instance->Render();
	}
}

void SpawnerMain::GameConfigs::After_Main_Loop() {

	if (IsDisableSaveLoadEnabled())
	{
		SpawnerMain::Configs::DoSave = false;
		return;
	}


	auto pConfig = &GameConfigs::m_Ptr;

	const bool doSaveCampaign = SessionClass::IsSingleplayer() && pConfig->AutoSaveCount > 0 && pConfig->AutoSaveInterval > 0;
	const bool doSaveMP = SpawnerMain::Configs::Active && SessionClass::Instance->GameMode == GameMode::LAN && pConfig->AutoSaveInterval > 0;
	const bool isAutoSaving = (doSaveCampaign || doSaveMP) && Unsorted::CurrentFrame() == SpawnerMain::Configs::NextAutoSaveFrame;

	// Schedule to make a save if it's time to autosave.
	// The save might be triggered manually, so we have to OR it.
	SpawnerMain::Configs::DoSave |= isAutoSaving;

	if (SpawnerMain::Configs::DoSave)
	{
		auto PrintMessage = [](const wchar_t* pMessage)
		{
			MessageListClass::Instance->PrintMessage(
				pMessage,
				RulesClass::Instance->MessageDelay,
				HouseClass::CurrentPlayer->ColorSchemeIndex,
				/* bSilent: */ true
			);

			// Force a redraw so that our message gets printed.
			if (Game::SpecialDialog() == 0)
			{
				MapClass::Instance->MarkNeedsRedraw(2);
				MapClass::Instance->Render();
			}
		};

		auto SaveGame = [PrintMessage](const char* fName, const wchar_t* description)
		{
			if (ScenarioClass::SaveGame(fName, description))
				PrintMessage(StringTable::FetchString(GameStrings::TXT_GAME_WAS_SAVED()));
			else
				PrintMessage(StringTable::FetchString(GameStrings::TXT_ERROR_SAVING_GAME()));
		};

		// Send the message.
		PrintMessage(StringTable::FetchString(GameStrings::TXT_SAVING_GAME()));
		std::wstring saveGameDescription;
		if (SessionClass::IsCampaign())
			saveGameDescription = ScenarioClass::Instance->UINameLoaded;
		else
			saveGameDescription = ScenarioClass::Instance->Name;
		saveGameDescription += L" - ";

		// This whole situation is a mess, but basically there's a myriad of ways to save
		// scattered across Phobos (quicksave hotkey and save trigger action) and spawner
		// (autosave), all in different conditions (multi- or singleplayer).

		// Previously everything only supported singleplayer, so Phobos didn't have to
		// account for multiplayer. Now we have to support both singleplayer and multiplayer,
		// but only spawner can do proper multiplayer saves on-demand, *and* also without
		// spawner there is no point in doing multiplayer saves at all.

		// What I came up with is: for synced situations (trigger action) we save on Phobos
		// side only if save event code (0x4C7A14) is patched (heuristic, any better ideas
		// are welcome), and for unsynced situations (quicksave) we also check for that patch
		// and emit the event that uses it.

		// If anyone wants to untangle that mess in a nice way - be my guest.
		// - Kerbiter

		// Singleplayer autosave.
		if (SessionClass::Instance->IsSingleplayer())
		{
			// ASSUMPTION: There will be no save events emitted in singleplayer
			// situations, and the only other way for the spawner to save is
			// through the autosave, which is what we are doing here.

			// If you want to fixup this - again, be my guest.
			// - Kerbiter

			assert(isAutoSaving);

			static char saveFileName[32];
			static wchar_t saveDescription[128];

			saveGameDescription += StringTable::TryFetchStringOrReturnDefaultIfMissing("TXT_AUTOSAVE_SUFFIX", L"Autosave (slot %d)");
			sprintf_s(saveFileName, "AUTOSAVE%d.SAV", SpawnerMain::Configs::NextAutoSaveNumber + 1);
			swprintf_s(saveDescription, saveGameDescription.c_str(), SpawnerMain::Configs::NextAutoSaveNumber + 1);

			SaveGame(saveFileName, saveDescription);

			SpawnerMain::Configs::NextAutoSaveNumber = (SpawnerMain::Configs::NextAutoSaveNumber + 1) % pConfig->AutoSaveCount;
			SpawnerMain::Configs::NextAutoSaveFrame = Unsorted::CurrentFrame() + pConfig->AutoSaveInterval;
		}
		else if (SessionClass::Instance->GameMode == GameMode::LAN)
		{
			// CnCNet client follows the legacy approach of fixed save name and copies it
			// over to it's own directory. The description isn't read now, but we write it
			// regardless as it shouldn't impact anything. The suffix for it is unavailable
			// though as it would require a custom event (seems overkill for such).
			saveGameDescription += StringTable::FetchString(GameStrings::TXT_MULTIPLAYER_GAME());
			SaveGame(GameStrings::SAVEGAME_NET(), saveGameDescription.c_str());

			SpawnerMain::Configs::NextAutoSaveFrame = Unsorted::CurrentFrame() + pConfig->AutoSaveInterval;
		}

		SpawnerMain::Configs::DoSave = false;
	}
}

bool SpawnerMain::GameConfigs::StartScenario(const char* pScenarioName) {
	if (pScenarioName[0] == 0 && !SpawnerMain::GameConfigs::m_Ptr.LoadSaveGame)
	{
		Debug::LogInfo("[Spawner] Failed Read Scenario [{}]", pScenarioName);

		WWMessageBox::Instance->Process(
			StringTable::FetchString(GameStrings::TXT_UNABLE_READ_SCENARIO()),
			StringTable::FetchString(GameStrings::TXT_OK()),
			0);

		return false;
	}

	const auto pSession = SessionClass::Instance.ptr();
	const auto pGameModeOptions = GameModeOptionsClass::Instance.ptr();

	strcpy_s(Game::ScenarioName.ptr(), 0x200, pScenarioName);
	pSession->ReadScenarioDescriptions();

	{ // Set MPGameMode
		pSession->MPGameMode = MPGameModeClass::Get(SpawnerMain::GameConfigs::m_Ptr.MPModeIndex);
		if (!pSession->MPGameMode)
			pSession->MPGameMode = MPGameModeClass::Get(1);
	}

	{ // Set Options
		pGameModeOptions->MPModeIndex = SpawnerMain::GameConfigs::m_Ptr.MPModeIndex;
		// pGameModeOptions->ScenarioIndex
		pGameModeOptions->Bases = SpawnerMain::GameConfigs::m_Ptr.Bases;
		pGameModeOptions->Money = SpawnerMain::GameConfigs::m_Ptr.Credits;
		pGameModeOptions->BridgeDestruction = SpawnerMain::GameConfigs::m_Ptr.BridgeDestroy;
		pGameModeOptions->Crates = SpawnerMain::GameConfigs::m_Ptr.Crates;
		pGameModeOptions->ShortGame = SpawnerMain::GameConfigs::m_Ptr.ShortGame;
		pGameModeOptions->SWAllowed = SpawnerMain::GameConfigs::m_Ptr.SuperWeapons;
		pGameModeOptions->BuildOffAlly = SpawnerMain::GameConfigs::m_Ptr.BuildOffAlly;
		pGameModeOptions->GameSpeed = SpawnerMain::GameConfigs::m_Ptr.GameSpeed;
		pGameModeOptions->MultiEngineer = SpawnerMain::GameConfigs::m_Ptr.MultiEngineer;
		pGameModeOptions->UnitCount = SpawnerMain::GameConfigs::m_Ptr.UnitCount;
		pGameModeOptions->AIPlayers = SpawnerMain::GameConfigs::m_Ptr.AIPlayers;
		pGameModeOptions->AIDifficulty = SpawnerMain::GameConfigs::m_Ptr.AIDifficulty;
		// pGameModeOptions->AISlots
		pGameModeOptions->AlliesAllowed = SpawnerMain::GameConfigs::m_Ptr.AlliesAllowed;
		pGameModeOptions->HarvesterTruce = SpawnerMain::GameConfigs::m_Ptr.HarvesterTruce;
		// pGameModeOptions->CaptureTheFlag
		pGameModeOptions->FogOfWar = SpawnerMain::GameConfigs::m_Ptr.FogOfWar;
		pGameModeOptions->MCVRedeploy = SpawnerMain::GameConfigs::m_Ptr.MCVRedeploy;
		wcscpy(pGameModeOptions->MapDescription, SpawnerMain::GameConfigs::m_Ptr.UIMapName);

		Game::Seed = SpawnerMain::GameConfigs::m_Ptr.Seed;
		Game::TechLevel = SpawnerMain::GameConfigs::m_Ptr.TechLevel;
		Game::PlayerColor = SpawnerMain::GameConfigs::m_Ptr.Players[0].Color;
		GameOptionsClass::Instance->GameSpeed = SpawnerMain::GameConfigs::m_Ptr.GameSpeed;
		SpawnerMain::Configs::NextAutoSaveNumber = SpawnerMain::GameConfigs::m_Ptr.NextAutoSaveNumber;
	}

	{ // Added AI Players
		const auto pAISlots = &pGameModeOptions->AISlots;
		for (char slotIndex = 0; slotIndex < (char)std::size(pAISlots->Allies); ++slotIndex)
		{
			const auto pPlayerConfig = &SpawnerMain::GameConfigs::m_Ptr.Players[slotIndex];
			if (pPlayerConfig->IsHuman)
				continue;

			pAISlots->Difficulties[slotIndex] = pPlayerConfig->Difficulty;
			pAISlots->Countries[slotIndex] = pPlayerConfig->Country;
			pAISlots->Colors[slotIndex] = pPlayerConfig->Color;
			pAISlots->Allies[slotIndex] = -1;
		}
	}

	{ // Added Human Players
		NetHack::RequirePortMatch = false;
		const char maxPlayers = SpawnerMain::GameConfigs::m_Ptr.IsCampaign ? 1 : (char)std::size(SpawnerMain::GameConfigs::m_Ptr.Players);
		for (char playerIndex = 0; playerIndex < maxPlayers; playerIndex++)
		{
			const auto pPlayer = &SpawnerMain::GameConfigs::m_Ptr.Players[playerIndex];
			if (!pPlayer->IsHuman)
				continue;

			const auto pNode = GameCreate<NodeNameType>();
			NodeNameType::Array->push_back(pNode);

			wcscpy_s(pNode->Name, pPlayer->Name);
			pNode->Country = pPlayer->Country;
			pNode->Color = pPlayer->Color;
			pNode->Time = -1;

			if (pPlayer->IsObserver && !SpawnerMain::GameConfigs::m_Ptr.IsCampaign)
			{
				if (pNode->Country < 0)
					pNode->Country = -3;

				pNode->SpectatorFlag = 0xFFFFFFFF;

				if (playerIndex == 0)
					Game::ObserverMode = true;
			}

			if (playerIndex > 0)
			{
				const auto playerPort = static_cast<u_short>(pPlayer->Port);
				const auto listenPort = static_cast<u_short>(SpawnerMain::GameConfigs::m_Ptr.ListenPort);

				pNode->Address.sin_addr.s_addr = playerIndex;
				ListAddress::Array[playerIndex - 1].Ip = inet_addr(pPlayer->Ip);
				ListAddress::Array[playerIndex - 1].Port = htons(playerPort);

				// Accumulate this flag across all players in the loop.
				// Do not overwrite it on each iteration.
				if (playerPort != listenPort)
					NetHack::RequirePortMatch = true;
			}
		}

		Game::PlayerCount = NodeNameType::Array->Count;
	}


	const bool forceMultiplayer = SpawnerMain::GetMainConfigs()->ForceMultiplayer || SpawnerMain::GameConfigs::m_Ptr.ForceMultiplayer;
	const bool deferForceMultiplayer = SpawnerMain::GameConfigs::m_Ptr.LoadSaveGame && Game::PlayerCount() <= 1 && forceMultiplayer;

	{ // Set SessionType
		if (SpawnerMain::GameConfigs::m_Ptr.IsCampaign)
			pSession->GameMode = GameMode::Campaign;
		else if (Game::PlayerCount() > 1|| (forceMultiplayer && !deferForceMultiplayer))
			pSession->GameMode = GameMode::Internet; // HACK: will be set to LAN later
		else
			pSession->GameMode = GameMode::Skirmish;
	}

	Game::InitRandom();

	// StartScenario
	if (SessionClass::IsCampaign())
	{
		pGameModeOptions->Crates = true;

		if (SpawnerMain::GameConfigs::m_Ptr.LoadSaveGame)
			return LoadSavedGame(SpawnerMain::GameConfigs::m_Ptr.SaveGameName);

		// Rename MISSIONMD.INI to this
		// because Ares has LoadScreenText.Color and Phobos has Starkku's PR #1145
		// 2025-05-28: Moved to a hook in Spawner.Hook.cpp - Starkku
		// if (Spawner::Config->ReadMissionSection) // before parsing
		//	 Patch::Apply_RAW(0x839724, "Spawn.ini");

		bool result = ScenarioClass::StartScenario(pScenarioName, 1, 0);

		if (SpawnerMain::GameConfigs::m_Ptr.CustomMissionID != 0) // after parsing
			ScenarioClass::Instance->EndOfGame = true;

		return result;
	}
	else if (SessionClass::IsSkirmish() && !deferForceMultiplayer)
	{
		return SpawnerMain::GameConfigs::m_Ptr.LoadSaveGame ? SpawnerMain::GameConfigs::LoadSavedGame(SpawnerMain::GameConfigs::m_Ptr.SaveGameName)
			: ScenarioClass::StartScenario(pScenarioName, 0, -1);
	}
	else
	{
		SpawnerMain::GameConfigs::InitNetwork();
		const bool result = SpawnerMain::GameConfigs::m_Ptr.LoadSaveGame ? SpawnerMain::GameConfigs::LoadSavedGame(SpawnerMain::GameConfigs::m_Ptr.SaveGameName)
			: ScenarioClass::StartScenario(pScenarioName, 0, -1);

		if (!result)
			return false;

		pSession->GameMode = GameMode::LAN;

		if (deferForceMultiplayer)
		{
			// A Skirmish save already identifies the local house; player names may differ.
			if (pSession->StartSpots.Count != 1 || !HouseClass::CurrentPlayer()) {
				Debug::Log("Cannot apply ForceMultiplayer: expected one player and a loaded local house.\n");
				return false;
			}

			const auto pPlayer = pSession->StartSpots.Items[0];
			const auto pHouse = HouseClass::CurrentPlayer();
			pPlayer->HouseIndex = pHouse->ArrayIndex;
			wcscpy_s(pHouse->UIName, pPlayer->Name);

			// SessionClass stores the host name in a wchar_t[21] buffer.
			constexpr size_t MasterPlayerNameCapacity = 21;
			wcscpy_s(pSession->MasterPlayerName(), MasterPlayerNameCapacity, pPlayer->Name);
		}
		else if (SpawnerMain::GameConfigs::m_Ptr.LoadSaveGame && !SpawnerMain::GameConfigs::Reconcile_Players())
			return false;

		if (!pSession->CreateConnections())
			return false;

		// Let the other players know who the game host is, so the master is known
		// on every machine (host migration, the desync dialog's host icon, etc.).
		if (SpawnerMain::GameConfigs::m_Ptr.Host)
			Announce_Master();
	
		if (!SpawnerMain::GetMainConfigs()->AllowChat || SpawnerMain::GameConfigs::m_Ptr.DisableChat) {
			Game::ChatMask[0] = false;
			Game::ChatMask[1] = false;
			Game::ChatMask[2] = false;
			Game::ChatMask[3] = false;
			Game::ChatMask[4] = false;
			Game::ChatMask[5] = false;
			Game::ChatMask[6] = false;
			Game::ChatMask[7] = false;
		}

		return true;
	}
}

//#pragma optimize("", on )

bool SpawnerMain::GameConfigs::LoadSavedGame(const char* saveGameName) {

	// for some reason beacons are only inited on scenario init, which doesn't happen on load
	//BeaconManagerClass::Instance->LoadArt();

	if (!saveGameName[0] || !LoadOptionsClass::DoLoadMission(saveGameName))
	{
		Debug::LogInfo("[Spawner] Failed Load Game [{}]", saveGameName);

		WWMessageBox::Instance->Process(
			StringTable::FetchString(GameStrings::TXT_ERROR_LOADING_GAME()),
			StringTable::FetchString(GameStrings::TXT_OK()),
			0);

		return false;
	}

	return true;
}

void SpawnerMain::GameConfigs::InitNetwork() {
	Tunnel::Id = htons((u_short)SpawnerMain::GameConfigs::m_Ptr.TunnelId);
	Tunnel::Ip = inet_addr(SpawnerMain::GameConfigs::m_Ptr.TunnelIp);
	Tunnel::Port = htons((u_short)SpawnerMain::GameConfigs::m_Ptr.TunnelPort);

	// Tunnel packets identify players by their tunnel IDs in the port field.
	if (Tunnel::Port)
		NetHack::RequirePortMatch = true;

	UDPInterfaceClass::UDPListenPort = Tunnel::Port ? 0 : (u_short)SpawnerMain::GameConfigs::m_Ptr.ListenPort;

	UDPInterfaceClass::Instance = GameCreate<UDPInterfaceClass>();
	UDPInterfaceClass::Instance->Init();
	UDPInterfaceClass::Instance->OpenSocket();
	UDPInterfaceClass::Instance->StartListening();
	UDPInterfaceClass::Instance->DiscardInBuffers();
	UDPInterfaceClass::Instance->DiscardOutBuffers();
	IPXManagerClass::Instance->SetTiming(60, -1, 600, 1);

	Game::Network::PlanetWestwoodStartTime = time(NULL);
	Game::Network::GameStockKeepingUnit = 0x2901;

	EventExt::ProtocolZero::Init();
	EventExt::ProtocolZero::Enable = (SpawnerMain::GameConfigs::m_Ptr.Protocol == 0);
	FrameGate::Enabled = SpawnerMain::GameConfigs::m_Ptr.FrameAwareGate;
	
	FrameGate::Reset();

	if (EventExt::ProtocolZero::Enable)
	{
		Game::Network::FrameSendRate = 2;
		Game::Network::PreCalcMaxAhead = SpawnerMain::GameConfigs::m_Ptr.PreCalcMaxAhead;

		EventExt::ProtocolZero::NextSendFrame = -1;
		EventExt::ProtocolZero::WorstMaxAhead = LatencyLevel::GetMaxAhead(LatencyLevelEnum::LATENCY_LEVEL_6);

		EventExt::ProtocolZero::MaxLatencyLevel = std::clamp(
			SpawnerMain::GameConfigs::m_Ptr.MaxLatencyLevel,
			(byte)LatencyLevelEnum::LATENCY_LEVEL_1,
			(byte)LatencyLevelEnum::LATENCY_LEVEL_MAX
		);
	}
	else
	{
		Game::Network::FrameSendRate = SpawnerMain::GameConfigs::m_Ptr.FrameSendRate;
	}

	Game::Network::MaxAhead = SpawnerMain::GameConfigs::m_Ptr.MaxAhead == -1
		? Game::Network::FrameSendRate() * 6
		: SpawnerMain::GameConfigs::m_Ptr.MaxAhead;

	Game::Network::MaxMaxAhead = 0;
	Game::Network::ProtocolVersion = 2;
	Game::Network::LatencyFudge = 0;
	Game::Network::RequestedFPS = 60;
	Game::Network::Tournament = SpawnerMain::GameConfigs::m_Ptr.Tournament;
	Game::Network::WOLGameID = SpawnerMain::GameConfigs::m_Ptr.WOLGameID;
	Game::Network::ReconnectTimeout = SpawnerMain::GameConfigs::m_Ptr.ReconnectTimeout;

	if (SpawnerMain::GameConfigs::m_Ptr.QuickMatch)
	{
		Game::EnableMPDebug     = false;
		Game::DrawMPDebugStats  = false;
		Game::EnableMPSyncDebug = false;
	}

	Game::Network::Init();
}

void SpawnerMain::GameConfigs::LoadSidesStuff()
{
	RulesClass* pRules = RulesClass::Instance();
	CCINIClass* pINI = CCINIClass::INI_Rules();

	//read early
	pRules->Read_Countries(pINI);
	pRules->Read_Sides(pINI);

	//load some avaible assets 
	for (auto const& pItem : *HouseTypeClass::Array)
		pItem->LoadFromINI(pINI);
}

// Display UIGameMode if is set
// Otherwise use mode name from MPModesMD.ini
ASMJIT_PATCH(0x65812E, RadarClass_DiplomacyDialog_UIGameMode, 0x6) {
	enum { Show = 0x65813E, DontShow = 0x65814D };

	if (SpawnerMain::Configs::Enabled && SpawnerMain::GameConfigs::m_Ptr.UIGameMode[0])
	{
		R->EBX(R->EAX());
		R->EAX(SpawnerMain::GameConfigs::m_Ptr.UIGameMode);
		return Show;
	}

	if (!SessionClass::Instance->MPGameMode)
		return DontShow;

	return 0;
}


// ASMJIT_PATCH(0x689669, ScenarioClass_Load_Suffix_Spawner, 0x6) {
// 	if (SpawnerMain::Configs::Enabled)
// 		SpawnerMain::GameConfigs::m_Ptr.UIGameMode[0] = 0;
//
// 	return 0;
// }

#pragma region MPlayerDefeated
namespace MPlayerDefeated
{
	HouseClass* pThis = nullptr;
}

ASMJIT_PATCH(0x4FC0B6, HouseClass_MPlayerDefeated_SaveArgument, 0x5) {
	MPlayerDefeated::pThis = (SpawnerMain::Configs::Enabled && !SessionClass::IsCampaign())
		? R->ECX<HouseClass*>()
		: nullptr;

	return 0;
}

// Skip match-end logic if MPlayerDefeated called for observer
ASMJIT_PATCH(0x4FC262, HouseClass_MPlayerDefeated_SkipObserver, 0x6) {
	enum { ProcEpilogue = 0x4FC6BC };

	if (!MPlayerDefeated::pThis)
		return 0;

	return MPlayerDefeated::pThis->IsInitiallyObserver()
		? ProcEpilogue
		: 0;
}ASMJIT_PATCH_AGAIN(0x4FC332, HouseClass_MPlayerDefeated_SkipObserver, 0x5)


ASMJIT_PATCH(0x4FC551, HouseClass_MPlayerDefeated_NoEnemies, 0x5) {
	enum { ProcEpilogue = 0x4FC6BC };

	if (!MPlayerDefeated::pThis)
		return 0;

	for (const auto pHouse : *HouseClass::Array)
	{
		if (pHouse->Defeated || pHouse == MPlayerDefeated::pThis || pHouse->Type->MultiplayPassive)
			continue;

		if ((pHouse->IsHumanPlayer || SpawnerMain::GameConfigs::m_Ptr.ContinueWithoutHumans)
			&& HouseExtData::IsMutualAllies(pHouse , MPlayerDefeated::pThis))
		{
			Debug::LogInfo("[Spawner] MPlayer_Defeated() - Defeated player has a living ally");
			if (SpawnerMain::GameConfigs::m_Ptr.DefeatedBecomesObserver)
				MPlayerDefeated::pThis->MakeObserver();

			return ProcEpilogue;
		}
	}

	return 0;
}

ASMJIT_PATCH(0x4FC57C, HouseClass_MPlayerDefeated_CheckAliveAndHumans, 0x7) {
	enum { ProcEpilogue = 0x4FC6BC, FinishMatch = 0x4FC591 };

	if (!MPlayerDefeated::pThis)
		return 0;

	GET_STACK(int, numHumans, STACK_OFFSET(0xC0, -0xA8));
	GET_STACK(int, numAlive, STACK_OFFSET(0xC0, -0xAC));

	bool continueWithoutHumans = SpawnerMain::GameConfigs::m_Ptr.ContinueWithoutHumans
			|| MPlayerDefeated::pThis->IsInitiallyObserver();

	if (!continueWithoutHumans && !MPlayerDefeated::pThis->IsHumanPlayer) {
		bool isHasAliveHumanPlayers = false;
		for (auto& pHouse : *HouseClass::Array) {
			if (pHouse->IsHumanPlayer && !pHouse->Defeated) {
				isHasAliveHumanPlayers = true;
				break;
			}
		}

		if (!isHasAliveHumanPlayers)
			continueWithoutHumans = true;
	}

	if (numAlive > 1 && (numHumans != 0 || continueWithoutHumans))
	{
		if (SpawnerMain::GameConfigs::m_Ptr.DefeatedBecomesObserver)
			MPlayerDefeated::pThis->MakeObserver();

		return ProcEpilogue;
	}

	return FinishMatch;
}

#pragma endregion MPlayerDefeated

static bool MainLoop_replaceA()
{
	// Main loop.
	bool result = Game::MainLoop();
	if (!result){
		SpawnerMain::GameConfigs::After_Main_Loop();
	}
	return result;
}

static bool MainLoop_replaceB()
{
	// Main loop.
	bool result = Game::MainLoop();

	if (result)
	{
		// Run the MainLoop (sadly not enough space to hook after it),
		// then decide if we should exit multithread mode.
		if (Phobos::Config::MultiThreadSinglePlayer)
			Multithreading::ExitMultithreadMode();
	}
	else
	{
		SpawnerMain::GameConfigs::After_Main_Loop();
	}
	return result;
}

DEFINE_FUNCTION_JUMP(CALL, 0x624271, MainLoop_replaceA);
DEFINE_FUNCTION_JUMP(CALL, 0x623D72, MainLoop_replaceA);
DEFINE_FUNCTION_JUMP(CALL, 0x62314E, MainLoop_replaceA);
DEFINE_FUNCTION_JUMP(CALL, 0x60D407, MainLoop_replaceA);
DEFINE_FUNCTION_JUMP(CALL, 0x608206, MainLoop_replaceA);
DEFINE_FUNCTION_JUMP(CALL, 0x48CE8A, MainLoop_replaceB);

ASMJIT_PATCH(0x52DAEF, Game_Start_ResetGlobal, 0x5)
{
	SpawnerMain::Configs::DoSave = false;
	SpawnerMain::Configs::NextAutoSaveFrame = -1;
	SpawnerMain::Configs::NextAutoSaveNumber = 0;
	return 0;
}

ASMJIT_PATCH(0x686B20, INIClass_ReadScenario_AutoSave, 0x6)
{
	/**
	 *  Schedule the next autosave.
	 */
	SpawnerMain::Configs::NextAutoSaveFrame = Unsorted::CurrentFrame();
	SpawnerMain::Configs::NextAutoSaveFrame += SpawnerMain::GameConfigs::m_Ptr.AutoSaveInterval;
	return 0;
}

ASMJIT_PATCH(0x4C7A14, EventClass_RespondToEvent_SaveGame, 0x5)
{
	SpawnerMain::Configs::DoSave = true;
	return 0x4C7B42;
}

#include <Ext/BuildingType/Body.h>
#include <Ext/Building/Body.h>
#include <Ext/Infantry/Body.h>
#include <Ext/InfantryType/Body.h>

// Allow RA2 units to use allied service depots without relaxing TechnoClass's general owner check.
// Restore Select only for repair buildings, then let UnitClass check docking and choose Enter/Repair.
ASMJIT_PATCH(0x73FD67, UnitClass_WhatAction_AllowAlliedServiceDepot, 0x5)
{
	GET(Action, action, EAX);
	GET(UnitClass*, pThis, ESI);
	GET(ObjectClass*, pTargetObject, EDI);

	if (action != Action::None)
		return 0;

	if (const auto pBuilding = cast_to <BuildingClass*>(pTargetObject))
	{
		if (!pBuilding->Type->UnitRepair || !((FakeBuildingClass*)pBuilding)->_GetTypeExtData()->AllowAlliesRepair)
			return 0;

		const auto pUnitOwner = pThis->Owner;
		const auto pBuildingOwner = pBuilding->Owner;
		const bool isPlayerControlled = pUnitOwner && pUnitOwner->ControlledByCurrentPlayer();
		const bool isAlliedBuilding = pUnitOwner && pBuildingOwner && pUnitOwner != pBuildingOwner && pBuildingOwner->IsAlliedWith(pThis);
		if (!isPlayerControlled || !isAlliedBuilding)
			return 0;

		// Preserve the base function's remaining selection restrictions after the owner check.
		const bool isPlayerOwnedLoaner = pThis->IsALoaner && pThis->IsOwnedByCurrentPlayer;
		const bool canSelectBuilding = pBuilding->CanBeSelected() && !pBuilding->IsSelected && !pBuilding->IsBeingWarpedOut();
		if (!isPlayerOwnedLoaner && canSelectBuilding)
			R->EAX(Action::Select);
	}

	return 0;
}


// Allow Dogs & Flak Troopers to get a speed boost
// Skip Crawls check on InfantryType
// https://github.com/CnCNet/yr-patches/issues/15
// ASMJIT_PATCH(0x51D77A, InfantryClass_DoAction_AllowReceiveSpeedBoost, 5) {
// 	enum { Allow = 0x51D793, DisAllow = 0x51DADA };
//
// 	GET(FakeInfantryClass*, pThis, ESI);
// 	GET(DoType, sequence, EDI);
//
// 	if (pThis->_GetTypeExtData()->AllowReceiveSpeedBoost)
// 		return Allow;
//
// 	return sequence == DoType::Down && !pThis->Crawling ? DisAllow : Allow;
// }

ASMJIT_PATCH(0x686A9E, ReadScenario_InitSomeThings_SpecialHouseIsAlly, 0x6)
{
	return !SpawnerMain::GetGameConfigs()->SpecialHouseIsAlly ?
		0x686AC6 : 0u;
}

// Set cncnet.fnt instead of game.fnt
//DEFINE_PATCH(/* GameStrings::GAME_FNT */ 0x818B98, "cncnet.fnt");

ASMJIT_PATCH(0x686D46, ReadNextScenarioINI_Mission_ININame, 0x5)
{
	LEA_STACK(CCFileClass*, pFile, STACK_OFFSET(0x174, -0xF0));

	if (SpawnerMain::GameConfigs::m_Ptr.ReadMissionSection)
	{
		pFile->SetFileName(SpawnerMain::SpawnerFileName);
		return 0x686D57;
	}

	return 0;
}

ASMJIT_PATCH(0x65F57F, BriefingDialog_Mission_ININame, 0x6)
{
	LEA_STACK(CCFileClass*, pFile, STACK_OFFSET(0x1D4, -0x16C));

	if (SpawnerMain::GameConfigs::m_Ptr.ReadMissionSection)
	{
		pFile->SetFileName(SpawnerMain::SpawnerFileName);
		return 0x65F58F;
	}

	return 0;
}

// Loading a multiplayer save starts at full progress, so SessionClass's progress callback sends
// every update as a guaranteed message, then waits up to four seconds each time for the global send
// queue to drain to five. Whoever starts loading first sends before the others are listening, and
// the others stop acknowledging global messages once they reach the frame sync, so the first player
// stalls on every callback - 10 to 20 seconds - while everyone else waits. The messages only drive
// the loading bars and stay queued; the frame sync is what holds the start, so skip the wait.
ASMJIT_PATCH(0x69B01A, SessionClass_Callback_NoProgressWaitOnLoad, 0x5)
{
	enum { SkipWait = 0x69B148 };

	return SpawnerMain::GameConfigs::m_Ptr.LoadSaveGame
		? SkipWait
		: 0;
}

#include <CoopCampaignTypeClass.h>
#include <CoopCampaignClass.h>

// Fall back to the original map name when the co-op lookup cannot find spawnmap.ini.
ASMJIT_PATCH(0x55334C, LoadProgressMgr_Draw_FindCooperativeDescription, 0x7)
{
	enum { Continue = 0x0, SkipCooperativeDescription = 0x5533C5 };
	LEA_STACK(CoopCampaignTypeClass**, ppCampaign, STACK_OFFSET(0x18, 0x0));

	if (*ppCampaign)
		return Continue;

	char scenarioName[sizeof(SpawnerMain::GameConfigs::m_Ptr.MapID)] = "";
	if (!SpawnerMain::GameConfigs::m_Ptr.GetMapNameFromMapID(scenarioName, sizeof(scenarioName)))
		return SkipCooperativeDescription;

	if (!CoopCampaignClass::Instance->FindScenarioExact(scenarioName, ppCampaign) || !*ppCampaign)
		return SkipCooperativeDescription;

	return Continue;
}

// Offer Retry or Leave before Phobos can add a Load Game option.
ASMJIT_PATCH(0x686089, DoLose_DisableSaveLoadRetryDialog, 0x7)
{
	if (!SpawnerMain::IsDisableSaveLoadEnabled())
		return 0;

	enum { Restart = 0x6860F6, Leave = 0x6860EE };

	const auto result = WWMessageBox::Instance->Process(
		StringTable::TryFetchStringOrReturnDefault(GameStrings::TXT_TO_REPLAY()),
		StringTable::TryFetchStringOrReturnDefault("GUI:Restart"),
		StringTable::TryFetchStringOrReturnDefault("GUI:Leave")
	);

	return result == WWMessageBox::Result::OK
		? Restart
		: Leave;
}


#pragma region Cooperative

namespace
{
	constexpr int SkirmishGameOptionsDialog = 181;
	constexpr int MultiplayerGameOptionsDialog = 3002;
	constexpr int BriefingLabel = 0x7F00;
	constexpr RECT BriefingBounds { 61, 45, 362, 310 }; // Dialog units from resource 268.

	bool IsSpawnerCooperativeMatch()
	{
		auto pGameMode = SessionClass::Instance->MPGameMode;
		return !SessionClass::IsCampaign() && pGameMode && pGameMode->IsCooperative();
	}

	bool GetCooperativeMissionSection(const SpawnerMain::GameConfigs& config, char* pBuffer, std::size_t bufferSize)
	{
		// MISSIONMD.INI uses uppercase map filenames for the stock co-op sections.
		constexpr char Extension[] = ".MAP";
		constexpr auto ExtensionLength = sizeof(Extension) - 1;
		if (bufferSize <= ExtensionLength || !config.GetMapNameFromMapID(pBuffer, bufferSize - ExtensionLength))
			return false;

		return strcat_s(pBuffer, bufferSize, Extension) == 0 && _strupr_s(pBuffer, bufferSize) == 0;
	}

	const wchar_t* LoadCooperativeBriefing()
	{
		const auto pConfig = SpawnerMain::GetGameConfigs();
		auto pINI = CCINIClass::LoadINIFile(pConfig->ReadMissionSection
			? SpawnerMain::SpawnerFileName
			: GameStrings::MISSIONMD_INI()
		);

		char briefingKey[0x100] = "";
		char missionSection[sizeof(pConfig->MapID)];
		const bool hasMapBriefing = !pConfig->ReadMissionSection
			&& GetCooperativeMissionSection(*pConfig, missionSection, sizeof(missionSection))
			&& pINI->ReadString(missionSection, GameStrings::Briefing(), "", briefingKey, sizeof(briefingKey)) > 0;

		if (!hasMapBriefing)
			pINI->ReadString(ScenarioClass::Instance->FileName, GameStrings::Briefing(), "", briefingKey, sizeof(briefingKey));

		CCINIClass::UnloadINIFile(pINI);
		return StringTable::TryFetchStringOrReturnDefault(briefingKey);
	}

	struct CooperativeStartRanges
	{
		int PlayerStarts;
		int TotalStarts;
		int FreePlayerStarts = 0;
		int FreeEnemyStarts = 0;
	};

	bool IsActiveHumanPlayer(const HouseClass* pPlayer)
	{
		return pPlayer && pPlayer->IsHumanPlayer && pPlayer->StartingPoint != -1;
	}

	bool IsActiveAIHouse(const HouseClass* pHouse)
	{
		return pHouse && !pHouse->IsHumanPlayer && !pHouse->Type->MultiplayPassive;
	}

	HouseClass* GetHouseAtFixedStart(const ScenarioClass* pScenario, int start)
	{
		const auto pHouse = HouseClass::Array->get_or_default(pScenario->HouseIndices[start]);
		return pHouse && pHouse->StartingPoint == start && !pHouse->Type->MultiplayPassive
			? pHouse
			: nullptr;
	}

	void ApplyFixedCooperativeStartAlliances(int waypointCount)
	{
		const auto pScenario = ScenarioClass::Instance();
		const int playerStarts = pScenario->NumCoopHumanStartSpots;
		const int maxStartingPoints = std::ssize(pScenario->HouseIndices);
		const int totalStarts = std::min(waypointCount, maxStartingPoints);
		if (playerStarts < 0 || playerStarts > totalStarts)
			return;

		for (int first = 0; first < totalStarts; ++first)
		{
			const auto pFirst = GetHouseAtFixedStart(pScenario, first);
			if (!pFirst)
				continue;

			for (int second = first + 1; second < totalStarts; ++second)
			{
				const auto pSecond = GetHouseAtFixedStart(pScenario, second);
				if (!pSecond)
					continue;

				if ((first < playerStarts) == (second < playerStarts))
				{
					pFirst->Allies.Add(pSecond);
					pSecond->Allies.Add(pFirst);
				}
				else
				{
					pFirst->Allies.Remove(pSecond);
					pSecond->Allies.Remove(pFirst);
				}
			}
		}
	}

	bool HaveOppositeCooperativeStarts(const HouseClass* pFirst, const HouseClass* pSecond)
	{
		const auto pScenario = ScenarioClass::Instance();
		const auto& houseIndices = pScenario->HouseIndices;
		const auto first = std::find(std::begin(houseIndices), std::end(houseIndices), pFirst->ArrayIndex);
		const auto second = std::find(std::begin(houseIndices), std::end(houseIndices), pSecond->ArrayIndex);
		if (first == std::end(houseIndices) || second == std::end(houseIndices))
			return false;

		const int playerStarts = pScenario->NumCoopHumanStartSpots;
		return (first - std::begin(houseIndices) < playerStarts)
			!= (second - std::begin(houseIndices) < playerStarts);
	}

	bool HasActiveHumanPlayer()
	{
		for (const auto pPlayer : *HouseClass::Array())
		{
			if (IsActiveHumanPlayer(pPlayer))
				return true;
		}

		return false;
	}

	bool HasActiveHumanAlly(const HouseClass* pHouse)
	{
		for (const auto pPlayer : *HouseClass::Array())
		{
			if (IsActiveHumanPlayer(pPlayer) && pHouse->IsMutualAlly(pPlayer))
				return true;
		}

		return false;
	}

	bool HasOpponentInEnemyRange(const HouseClass* pHouse, const CooperativeStartRanges& ranges)
	{
		const auto pScenario = ScenarioClass::Instance();
		for (int i = ranges.PlayerStarts; i < ranges.TotalStarts; ++i)
		{
			const auto pOwner = HouseClass::Array->get_or_default(pScenario->HouseIndices[i]);
			if (IsActiveAIHouse(pOwner) && !pHouse->IsMutualAlly(pOwner))
				return true;
		}

		return false;
	}

	struct AIStartTeam
	{
		const HouseClass* Representative;
		int Unassigned = 0;
		bool HasPlayerStart = false;
		bool HasEnemyStart = false;

		bool FitsPlayerRange(int freeStarts) const
		{
			return !HasEnemyStart && Unassigned <= freeStarts;
		}

		bool FitsEnemyRange(int freeStarts) const
		{
			return !HasPlayerStart && Unassigned <= freeStarts;
		}
	};

	bool CanPlaceAITeams(std::span<const AIStartTeam> teams, int freePlayerStarts, int freeEnemyStarts)
	{
		if (teams.empty())
			return true;

		const auto& team = teams.front();
		const auto remaining = teams.subspan(1);

		// Its assigned starts are already reflected in the free counts.
		if (!team.Unassigned)
			return CanPlaceAITeams(remaining, freePlayerStarts, freeEnemyStarts);

		const bool canPlaceTeamInEnemyRange = team.FitsEnemyRange(freeEnemyStarts) && CanPlaceAITeams(remaining, freePlayerStarts, freeEnemyStarts - team.Unassigned);
		if (canPlaceTeamInEnemyRange)
			return true;

		const bool canPlaceTeamInPlayerRange = team.FitsPlayerRange(freePlayerStarts) && CanPlaceAITeams(remaining, freePlayerStarts - team.Unassigned, freeEnemyStarts);
		if (canPlaceTeamInPlayerRange)
			return true;

		return false;
	}

	// Reserve room for every team before assigning another house.
	std::optional<bool> TryChooseStartRangeForAITeams(const HouseClass* pHouse, const ScenarioClass* pScenario, const CooperativeStartRanges& ranges)
	{
		AIStartTeam allies { pHouse };
		std::vector<AIStartTeam> otherTeams;
		int totalUnassigned = 0;

		for (const auto pMember : *HouseClass::Array())
		{
			if (!IsActiveAIHouse(pMember))
				continue;

			auto* pTeam = &allies;
			if (!pHouse->IsMutualAlly(pMember))
			{
				auto team = std::find_if(otherTeams.begin(), otherTeams.end(),
				[pMember](const AIStartTeam& team)
					{
						return pMember->IsMutualAlly(team.Representative);
					}
				);

				if (team == otherTeams.end())
					pTeam = &otherTeams.emplace_back(AIStartTeam { pMember });
				else
					pTeam = &*team;
			}

			// Use the existing per-house rules for overlapping alliances.
			for (const auto pOther : *HouseClass::Array())
			{
				if (IsActiveAIHouse(pOther)
					&& pMember->IsMutualAlly(pOther) != pTeam->Representative->IsMutualAlly(pOther))
					return std::nullopt;
			}

			bool hasPlayerStart = false;
			bool hasEnemyStart = false;
			for (int i = 0; i < ranges.TotalStarts; ++i)
			{
				if (pScenario->HouseIndices[i] != pMember->ArrayIndex)
					continue;

				if (i < ranges.PlayerStarts)
					hasPlayerStart = true;
				else
					hasEnemyStart = true;
			}

			const bool isUnassigned = !hasPlayerStart && !hasEnemyStart;
			pTeam->HasPlayerStart |= hasPlayerStart;
			pTeam->HasEnemyStart |= hasEnemyStart;
			pTeam->Unassigned += isUnassigned;
			totalUnassigned += isUnassigned;
		}

		const int freePlayerStarts = ranges.FreePlayerStarts;
		const int freeEnemyStarts = ranges.FreeEnemyStarts;
		if (otherTeams.empty() || totalUnassigned > freePlayerStarts + freeEnemyStarts)
			return std::nullopt;

		const bool alliesFitEnemyRange = allies.FitsEnemyRange(freeEnemyStarts);
		const bool alliesFitPlayerRange = allies.FitsPlayerRange(freePlayerStarts);

		// In a two-team match, keep the teams on opposite sides whenever possible.
		if (otherTeams.size() == 1)
		{
			const auto& opponents = otherTeams.front();
			if (alliesFitEnemyRange && opponents.FitsPlayerRange(freePlayerStarts))
				return false;
			if (alliesFitPlayerRange && opponents.FitsEnemyRange(freeEnemyStarts))
				return true;
		}

		const bool canUseEnemyRange = alliesFitEnemyRange
			&& CanPlaceAITeams(otherTeams, freePlayerStarts, freeEnemyStarts - allies.Unassigned);
		const bool canUsePlayerRange = alliesFitPlayerRange
			&& CanPlaceAITeams(otherTeams, freePlayerStarts - allies.Unassigned, freeEnemyStarts);

		if (canUseEnemyRange && canUsePlayerRange)
			return HasOpponentInEnemyRange(pHouse, ranges);
		if (canUseEnemyRange || canUsePlayerRange)
			return canUsePlayerRange;

		return std::nullopt;
	}

	// A team's assigned starts anchor its remaining members to the same range.
	bool ShouldUsePlayerStartRangeForAITeam(const HouseClass* pHouse, const CooperativeStartRanges& ranges)
	{
		const auto pScenario = ScenarioClass::Instance();
		const auto usePlayerStarts = TryChooseStartRangeForAITeams(pHouse, pScenario, ranges);
		if (usePlayerStarts.has_value())
			return *usePlayerStarts;

		int alliedPlayerStarts = 0;
		int alliedEnemyStarts = 0;
		for (int i = 0; i < ranges.TotalStarts; ++i)
		{
			const int ownerIndex = pScenario->HouseIndices[i];
			const auto pOwner = HouseClass::Array->get_or_default(ownerIndex);
			if (!IsActiveAIHouse(pOwner) || !pHouse->IsMutualAlly(pOwner))
				continue;

			if (i < ranges.PlayerStarts)
				++alliedPlayerStarts;
			else
				++alliedEnemyStarts;
		}

		if (alliedPlayerStarts || alliedEnemyStarts)
			return alliedPlayerStarts > alliedEnemyStarts;

		if (HasOpponentInEnemyRange(pHouse, ranges))
			return true;

		// With no team assigned to either side yet, fit the whole team into the enemy range if possible.
		int teamSize = 0;
		for (const auto pOther : *HouseClass::Array())
		{
			if (IsActiveAIHouse(pOther) && pHouse->IsMutualAlly(pOther))
				++teamSize;
		}

		return teamSize > ranges.FreeEnemyStarts && teamSize <= ranges.FreePlayerStarts;
	}

	bool ShouldUsePlayerStartRange(int houseIndex, const CooperativeStartRanges& ranges)
	{
		const auto pHouse = HouseClass::Array->Items[houseIndex];
		if (pHouse->IsHumanPlayer || HasActiveHumanAlly(pHouse))
			return true;

		if (HasActiveHumanPlayer())
			return false;

		return ShouldUsePlayerStartRangeForAITeam(pHouse, ranges);
	}

	bool SelectPlayerStartRange(int houseIndex, int waypointCount, const BYTE* pOccupied)
	{
		const auto pScenario = ScenarioClass::Instance.get();
		const int playerStarts = pScenario->NumCoopHumanStartSpots;
		const int maxStartingPoints = std::ssize(pScenario->HouseIndices);
		if (playerStarts < 0 || playerStarts > waypointCount || waypointCount > maxStartingPoints)
		{
			Debug::FatalErrorAndExit("Invalid co-op start ranges: %d player starts for %d available waypoints.\n",
				playerStarts, waypointCount);

			return false;
		}

		// Use all waypoints built by the game, including any it added.
		CooperativeStartRanges ranges { playerStarts, waypointCount };
		for (int i = 0; i < ranges.TotalStarts; ++i)
		{
			if (pOccupied[i])
				continue;

			if (i < ranges.PlayerStarts)
				++ranges.FreePlayerStarts;
			else
				++ranges.FreeEnemyStarts;
		}

		// The original search assumes there is a free waypoint in the selected range.
		if (ranges.FreePlayerStarts && ranges.FreeEnemyStarts)
			return ShouldUsePlayerStartRange(houseIndex, ranges);

		if (ranges.FreePlayerStarts || ranges.FreeEnemyStarts)
			return ranges.FreePlayerStarts != 0;

		Debug::FatalErrorAndExit("No free co-op starting waypoint for house %d.\n", houseIndex);
		return false;
	}
}

// Choose the original human or AI search in the waypoint-index path.
ASMJIT_PATCH(0x5C2D23, MPCooperative_AssignStartingPositionIndex_SelectRange, 0x5)
{
	enum { SearchHumanStarts = 0x5C2D55, SearchAIStarts = 0x5C2D90 };
	GET_STACK(int, houseIndex, STACK_OFFSET(0x10, 0x4));
	GET_STACK(const DynamicVectorClass<CellStruct>*, pWaypoints, STACK_OFFSET(0x10, 0x8));
	GET(const BYTE*, pOccupied, EDI);

	return SelectPlayerStartRange(houseIndex, pWaypoints->Count, pOccupied)
		? SearchHumanStarts
		: SearchAIStarts;
}

// Choose the original human or AI search in the starting-cell path.
ASMJIT_PATCH(0x5C2E02, MPCooperative_AssignStartingPositionCell_SelectRange, 0x5)
{
	enum { SearchHumanStarts = 0x5C2E39, SearchAIStarts = 0x5C2E9D };
	GET_STACK(int, houseIndex, STACK_OFFSET(0xC, 0x8));
	GET(const DynamicVectorClass<CellStruct>*, pWaypoints, EDX);
	GET(const BYTE*, pOccupied, ESI);

	return SelectPlayerStartRange(houseIndex, pWaypoints->Count, pOccupied)
		? SearchHumanStarts
		: SearchAIStarts;
}

// Apply the fixed teams before the game looks for starts for the remaining houses.
ASMJIT_PATCH(0x5C2F04, MPCooperative_AssignBaseCells_AllyFixedStarts, 0x6)
{
	LEA_STACK(const DynamicVectorClass<CellStruct>*, pWaypoints, STACK_OFFSET(0x2C, -0x18));
	ApplyFixedCooperativeStartAlliances(pWaypoints->Count);
	return 0;
}

// Keep AI teammates and opposing AI apart during the stock alliance pass.
ASMJIT_PATCH(0x5C343C, MPCooperative_AllyTeams_SkipOpposingAI, 0x6)
{
	enum { Continue = 0x0, NextHouse = 0x5C34A0 };
	GET(const HouseClass*, pFirst, EDI);
	GET(const HouseClass*, pSecond, ESI);
	return HaveOppositeCooperativeStarts(pFirst, pSecond)
		? NextHouse
		: Continue;
}

// Keep fixed teams after the game adds its usual co-op alliances.
ASMJIT_PATCH(0x5C34D7, MPCooperative_AllyTeams_KeepFixedStarts, 0x5)
{
	ApplyFixedCooperativeStartAlliances(std::ssize(ScenarioClass::Instance->HouseIndices));
	return 0;
}

// Skip observers so they do not take a starting position in co-op.
ASMJIT_PATCH(0x5C2F53, MPCooperative_AssignBaseCells_SkipObserver, 0x6)
{
	enum { Continue = 0x0, NextHouse = 0x5C3078 };
	GET(const HouseClass*, pHouse, EDI);

	// StartingPoint is set to -1 for observers before starts are assigned.
	return pHouse->IsHumanPlayer && pHouse->StartingPoint == -1
		? NextHouse
		: Continue;
}


// Make the sidebar button match its Diplomacy tooltip and the Tab shortcut.
ASMJIT_PATCH(0x653905, RadarClass_AI_CooperativeDiplomacyButton, 0x5)
{
	enum { Continue = 0, ShowDiplomacy = 0x65393A };

	return IsSpawnerCooperativeMatch()
		? ShowDiplomacy
		: Continue;
}

// Use the stock alliance indicators, but lock the checkbox in co-op.
ASMJIT_PATCH(0x657ECF, RadarClass_Diplomacy_ShowLockedCooperativeAlliance, 0x6)
{
	if (!IsSpawnerCooperativeMatch() || HouseClass::IsCurrentPlayerObserver())
		return 0;

	enum { InitializeAllianceCheckbox = 0x657EFB };
	GET(HWND, hAllianceCheckbox, EBP);
	Imports::EnableWindow.invoke()(hAllianceCheckbox, FALSE);

	return InitializeAllianceCheckbox;
}

// Reject alliance commands from the locked diplomacy controls.
ASMJIT_PATCH(0x65821E, RadarClass_Diplomacy_BlockCooperativeAllianceCommand, 0x7)
{
	enum { Continue = 0, IgnoreCommand = 0x658319 };
	return IsSpawnerCooperativeMatch()
		? IgnoreCommand
		: Continue;
}

// Create the same static label as dialog 268 before StandardWndProc registers the controls.
ASMJIT_PATCH(0x4F11DC, GameOptionsDialog_AddCooperativeBriefingLabel, 0x5)
{
	if (!IsSpawnerCooperativeMatch())
		return 0;

	GET(UINT, message, EBX);
	GET(HWND, hDialog, ESI);
	GET(const WORD*, initData, EBP);

	auto bounds = BriefingBounds;
	const int optionsDialog = SessionClass::IsSkirmish() ? SkirmishGameOptionsDialog : MultiplayerGameOptionsDialog;
	const bool isOptionsDialogInit = message == WM_INITDIALOG && initData && *initData == optionsDialog;

	if (isOptionsDialogInit && !Imports::GetDlgItem.invoke()(hDialog, BriefingLabel) && MapDialogRect(hDialog, &bounds))
	{
		// OwnerDraw centers these controls at 800x600 and above.
		// Apply the negative centering offset ourselves when the viewport is smaller.
		const auto& window = DSurface::WindowBounds();
		constexpr int LayoutWidth = 800;
		constexpr int LayoutHeight = 600;
		const int offsetX = (MinImpl(window.Width, LayoutWidth) - LayoutWidth) >> 1;
		const int offsetY = (MinImpl(window.Height, LayoutHeight) - LayoutHeight) >> 1;
		OffsetRect(&bounds, offsetX, offsetY);

		const auto hInstance = reinterpret_cast<HINSTANCE>(Imports::GetWindowLongA.invoke()(hDialog, GWL_HINSTANCE));
		Imports::CreateWindowExA.invoke()(0, "STATIC", GameStrings::GUI_BLANK(), WS_CHILD | WS_VISIBLE | 0x20,
			bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top,
			hDialog, reinterpret_cast<HMENU>(BriefingLabel), hInstance, nullptr);
	}

	return 0;
}

#include <OwnerDraw.h>

// Set the text after the game's dialog initialization has installed its control handlers.
ASMJIT_PATCH(0x4F11FA, GameOptionsDialog_SetCooperativeBriefingText, 0x6)
{
	if (!IsSpawnerCooperativeMatch())
		return 0;

	GET(UINT, messageOffset, EBX);
	GET(HWND, hDialog, ESI);

	if (messageOffset != WW_INITDIALOG - WM_HSCROLL)
		return 0;

	if (const auto hBriefing = Imports::GetDlgItem.invoke()(hDialog, BriefingLabel))
	{
		const auto pBriefing = LoadCooperativeBriefing();
		Imports::SendMessageA.invoke()(hBriefing, WW_SETTEXTW, 0, reinterpret_cast<LPARAM>(pBriefing));
	}

	return 0;
}
#pragma endregion Cooperative
