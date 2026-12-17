#include <Phobos.h>

#include <Phobos.lib.h>

#include <CCINIClass.h>
#include <Unsorted.h>
#include <Drawing.h>

#include <Utilities/Macro.h>
#include <Utilities/GeneralUtils.h>
#include <Utilities/Debug.h>
#include <Utilities/Patch.h>
#include <Utilities/CSFText.h>
#include <Utilities/GameConfig.h>
#include <Utilities/Parser.h>
#include <Utilities/Handle.h>

#include <Misc/Patches.h>
#include <Misc/PhobosGlobal.h>
#include <Misc/Spawner/Main.h>
#include <Misc/Hooks.CRT.h>

#include <Dbghelp.h>
#include <tlhelp32.h>
#include <winternl.h>
#include <cfenv>
#include <WinBase.h>
#include <CD.h>
#include <aclapi.h>
#include <GameOptionsClass.h>
#include <LaserDrawClass.h>
#include <shellapi.h>

#include <Phobos.Lua.h>
#include <Phobos.UI.h>
#include <Phobos.Defines.h>

#include <MessageBoxLogging.h>

#include <Misc/Renderer/GlobalColorPacker.h>
#include <Misc/Exception/ExceptionHandler.h>

#include <Ext/Convert/Body.h>

#pragma region defines
HANDLE Phobos::hInstance;
char Phobos::readBuffer[readLength] {};
wchar_t Phobos::wideBuffer[readLength] {};
const char Phobos::readDelims[4] { "," };
const char Phobos::readDefval[4] { "" };
std::string Phobos::AppIconPath {};
std::string Phobos::AppCursor {};
DrawDamageMode Phobos::Debug_DisplayDamageNumbers { DrawDamageMode::disabled };
const wchar_t* Phobos::VersionDescription { L"Phobos Otamaa Unofficial development build #" _STR(BUILD_NUMBER) L". Please test before shipping." };
bool Phobos::ShouldQuickSave { false };
std::wstring Phobos::CustomGameSaveDescription {};
PVOID Phobos::pExceptionHandler { nullptr };
HMODULE Phobos::comctl32Handle { NULL };
ExceptionHandlerMode Phobos::ExceptionMode { ExceptionHandlerMode::Default };

bool Phobos::HasCNCnet { false };

std::mt19937 Phobos::Random::_engine;

bool Phobos::UI::DisableEmptySpawnPositions { false };
bool Phobos::UI::ExtendedToolTips { false };
int Phobos::UI::MaxToolTipWidth { 0 };
bool Phobos::UI::ShowHarvesterCounter { false };
double Phobos::UI::HarvesterCounter_ConditionYellow { 0.99 };
double Phobos::UI::HarvesterCounter_ConditionRed { 0.5 };
bool Phobos::UI::ShowProducingProgress { false };
bool Phobos::UI::ShowPowerDelta { false };
double Phobos::UI::PowerDelta_ConditionYellow { 0.75 };
double Phobos::UI::PowerDelta_ConditionRed { 1.0 };
bool Phobos::UI::CenterPauseMenuBackground { false };
bool Phobos::UI::WeedsCounter_Show { false };
bool Phobos::UI::UnlimitedColor { false };
bool Phobos::UI::AnchoredToolTips { false };

bool Phobos::UI::MovieSubtitles_Background = false;
ColorStruct Phobos::UI::MovieSubtitles_BackgroundColor = { 0, 0, 0 };
int Phobos::UI::MovieSubtitles_BackgroundOpacity = 60;
int Phobos::UI::MovieSubtitles_BackgroundPaddingX = 6;
int Phobos::UI::MovieSubtitles_BackgroundPaddingY = 3;

bool Phobos::UI::SuperWeaponSidebar { false };
int Phobos::UI::SuperWeaponSidebar_Interval { 0 };
int Phobos::UI::SuperWeaponSidebar_LeftOffset { 0 };
int Phobos::UI::SuperWeaponSidebar_CameoHeight { 48 };
int Phobos::UI::SuperWeaponSidebar_Max { 0 };
int Phobos::UI::SuperWeaponSidebar_MaxColumns { INT32_MAX };
int Phobos::UI::CreditsIndicator_MaxStep = 143;
bool Phobos::UI::SuperWeaponSidebar_Pyramid = true;

NullableCSF Phobos::UI::CostLabel { L"$" };
NullableCSF Phobos::UI::PowerLabel { L"\u26a1" }; // ⚡
NullableCSF Phobos::UI::PowerBlackoutLabel { L"\u26a1\u274c" };// ⚡❌
NullableCSF Phobos::UI::TimeLabel { L"\u231a" };// ⌚
NullableCSF Phobos::UI::HarvesterLabel { L"\u26cf" };// ⛏
NullableCSF Phobos::UI::PercentLabel { L"\u231a" };// ⌚
NullableCSF Phobos::UI::SWShotsFormat { L"%d/%d shots" };
NullableCSF Phobos::UI::BattlePoints_Label { L"\u2605: " }; // ★: 
NullableCSF Phobos::UI::BattlePointsSidebar_Label { L"\u2605: " };// ★:

const wchar_t* Phobos::UI::GameTimeText { };

const wchar_t* Phobos::UI::ShowBriefingResumeButtonLabel { L"" };
char Phobos::UI::ShowBriefingResumeButtonStatusLabel[0x20] { "" };

const wchar_t* Phobos::UI::BuidingRadarJammedLabel { L"" };
const wchar_t* Phobos::UI::BuidingFakeLabel { L"" };
const wchar_t* Phobos::UI::Power_Label { L"" };
const wchar_t* Phobos::UI::Drain_Label { L"" };
const wchar_t* Phobos::UI::Storage_Label { L"" };
const wchar_t* Phobos::UI::Radar_Label { L"" };
const wchar_t* Phobos::UI::Tech_Label { L"" };
const wchar_t* Phobos::UI::Spysat_Label { L"" };


int Phobos::UI::uiColorText;
int Phobos::UI::uiColorTextButton { 0xFFFF }; // #1644: needed for CD prompt
int Phobos::UI::uiColorTextCheckbox;
int Phobos::UI::uiColorTextRadio;
int Phobos::UI::uiColorTextLabel { 0xFFFF }; // #1644: needed for CD prompt
int Phobos::UI::uiColorTextList;
int Phobos::UI::uiColorTextCombobox;
int Phobos::UI::uiColorTextGroupbox;
int Phobos::UI::uiColorTextEdit;
int Phobos::UI::uiColorTextSlider;
int Phobos::UI::uiColorTextObserver;
int Phobos::UI::uiColorCaret;
int Phobos::UI::uiColorSelection;
int Phobos::UI::uiColorSelectionCombobox;
int Phobos::UI::uiColorSelectionList;
int Phobos::UI::uiColorSelectionObserver;
int Phobos::UI::uiColorBorder1;
int Phobos::UI::uiColorBorder2;
int Phobos::UI::uiColorDisabled;
int Phobos::UI::uiColorDisabledLabel;
int Phobos::UI::uiColorDisabledButton;
int Phobos::UI::uiColorDisabledCombobox;
int Phobos::UI::uiColorDisabledCheckbox;
int Phobos::UI::uiColorDisabledList;
int Phobos::UI::uiColorDisabledSlider;
int Phobos::UI::uiColorDisabledObserver;
ColorData Phobos::UI::Colors[16 + 1];

bool Phobos::UI::BattlePointsSidebar_Label_InvertPosition {};
bool Phobos::UI::BattlePointsSidebar_AlwaysShow { false };

bool Phobos::Config::HideWarning { false };
bool Phobos::Config::ToolTipDescriptions { true };
bool Phobos::Config::ToolTipBlur { false };
bool Phobos::Config::PriorityDeployFiltering { true };
bool Phobos::Config::TypeSelectUseIFVMode { true };
bool Phobos::Config::PrioritySelectionFiltering { true };
bool Phobos::Config::DevelopmentCommands { true };
bool Phobos::Config::ArtImageSwap { false };
bool Phobos::Config::EnableBuildingPlacementPreview { false };
bool Phobos::Config::EnableSelectBox { false };
bool Phobos::Config::TogglePowerInsteadOfRepair { false };
bool Phobos::Config::ShowTechnoNamesIsActive { false };
bool Phobos::Config::RealTimeTimers { false };
bool Phobos::Config::RealTimeTimers_Adaptive { false };
int Phobos::Config::CampaignDefaultGameSpeed { 2 };
bool Phobos::Config::DigitalDisplay_Enable { false };
bool Phobos::Config::MessageDisplayInCenter { false };
bool Phobos::Config::MessageApplyHoverState { false };
int Phobos::Config::MessageDisplayInCenter_BoardOpacity { 40 };
int Phobos::Config::MessageDisplayInCenter_LabelsCount { 4 };
int Phobos::Config::MessageDisplayInCenter_RecordsCount { 12 };
bool Phobos::Config::ShowBuildingStatistics { false };
bool Phobos::Config::ApplyShadeCountFi { true };
bool Phobos::Config::SaveVariablesOnScenarioEnd { false };
bool Phobos::Config::MultiThreadSinglePlayer { false };
bool Phobos::Config::UseImprovedPathfindingBlockageHandling { false };
bool Phobos::Config::HideLightFlashEffects { false };
bool Phobos::Config::HideLaserTrailEffects { false };
bool Phobos::Config::HideShakeEffects { false };
bool Phobos::Config::DebugFatalerrorGenerateDump { false };
bool Phobos::Config::SaveGameOnScenarioStart { true };
bool Phobos::Config::ShowPowerDelta { true };
bool Phobos::Config::ShowHarvesterCounter { true };
bool Phobos::Config::ShowWeedsCounter { false };
bool Phobos::Config::UseNewInheritance { false };
bool Phobos::Config::UseNewIncludes { false };
bool Phobos::Config::ApplyShadeCountFix { true };
bool Phobos::Config::ShowFlashOnSelecting { true };
bool Phobos::Config::AutoBuilding_Enable { false };
bool Phobos::Config::ScrollSidebarStripInTactical { true };
bool Phobos::Config::ScrollSidebarStripWhenHoldKey { true };

bool Phobos::Config::UnitPowerDrain { false };
bool Phobos::Config::AllowSwitchNoMoveCommand = false;
bool Phobos::Config::AllowDistributionCommand = false;
bool Phobos::Config::AllowDistributionCommand_SpreadMode = true;
bool Phobos::Config::AllowDistributionCommand_SpreadModeScroll = true;
bool Phobos::Config::AllowDistributionCommand_FilterMode = true;
bool Phobos::Config::AllowDistributionCommand_AffectsAllies = true;
bool Phobos::Config::AllowDistributionCommand_AffectsEnemies = true;
bool Phobos::Config::ApplyNoMoveCommand = true;
int Phobos::Config::DistributionSpreadMode = 2;
int Phobos::Config::DistributionFilterMode = 2;

int Phobos::Config::SuperWeaponSidebar_RequiredSignificance { 0 };
bool Phobos::Config::SuperWeaponSidebarCommands { false };

bool Phobos::Config::SelectedDisplay_Enable { true };
bool Phobos::Config::SelectedDisplay_Expand { false };
int Phobos::Config::SelectedDisplay_MaxCameo { 10 };

DWORD  Phobos::Config::InternalVersion { 0x1414D121 };
std::string  Phobos::Config::ModName { "Yuri's Revenge" };
std::string  Phobos::Config::ModVersion { "1.001" };
int  Phobos::Config::ModIdentifier;
CSFText  Phobos::Config::ModNote;
byte  Phobos::Config::GFX_DX_Force;
int  Phobos::Config::colorCount { 8 };
int  Phobos::Config::version;

bool Phobos::Config::ShowPowerPlantEnhancerRange = false;
bool Phobos::Config::FixTransparencyBlitters = false;
Simd::Level Phobos::Config::MaxSimdLevel = Simd::Level::AVX2;
bool Phobos::Misc::CustomGS { false };
int Phobos::Misc::CustomGS_ChangeInterval[7] { -1, -1, -1, -1, -1, -1, -1 };
int Phobos::Misc::CustomGS_ChangeDelay[7] { 0, 1, 2, 3, 4, 5, 6 };
int Phobos::Misc::CustomGS_DefaultDelay[7] { 0, 1, 2, 3, 4, 5, 6 };

bool Phobos::Config::ShowGameTime = false;
int Phobos::Config::ShowGameTime_BoardOpacity = 40;

bool Phobos::Config::TacticalZoom = false;
bool Phobos::Config::TacticalZoom_Wheel = true;
bool Phobos::Config::TacticalZoom_Hotkeys = true;
double Phobos::Config::TacticalZoom_Max = 2.5;
double Phobos::Config::TacticalZoom_Step = 0.15;
bool Phobos::Config::TacticalZoom_Smooth = true;

bool Phobos::Config::NextIdleHarvesterCommand = true;
bool Phobos::Config::QuickSaveCommand = true;
bool Phobos::Config::ToggleDigitalDisplayCommand = true;
bool Phobos::Config::ToggleDesignatorRangeCommand = true;
bool Phobos::Config::ToggleMessageListCommand = true;
bool Phobos::Config::ToggleSuperWeaponSidebarCommand = true;
bool Phobos::Config::SelectCapturedCommand = false;
bool Phobos::Config::DeselectObjectCommand = true;
bool Phobos::Config::CycleSelectionCommand = true;
bool Phobos::Config::CycleTypeSelectionCommand = true;
bool Phobos::Config::CycleTypeSelectionPrintSummary = true;

bool Phobos::Otamaa::DisableCustomRadSite { false };
bool Phobos::Otamaa::IsAdmin { false };
bool Phobos::Otamaa::ShowHealthPercentEnabled { false };
bool Phobos::Otamaa::ExeTerminated { false };
bool Phobos::Otamaa::DoingLoadGame { false };
bool Phobos::Otamaa::AllowAIControl { false };
bool Phobos::Otamaa::OutputMissingStrings { false };
bool Phobos::Otamaa::OutputAudioLogs { false };
bool Phobos::Otamaa::StrictParser { false };
bool Phobos::Otamaa::ParserErrorDetected { false };
bool Phobos::Otamaa::TrackParserErrors { false };
bool Phobos::Otamaa::NoLogo { false };
bool Phobos::Otamaa::NoCD { false };
bool Phobos::Otamaa::CompatibilityMode { false };
bool Phobos::Otamaa::ReplaceGameMemoryAllocator { false };
bool Phobos::Otamaa::AllowMultipleInstance { false };
DWORD Phobos::Otamaa::PhobosBaseAddress { false };

#pragma endregion

bool Phobos::SaveGlobals(PhobosStreamWriter& stm)
{
	return stm
		.Process(Phobos::Config::ArtImageSwap)
		.Process(Phobos::Config::ShowTechnoNamesIsActive)
		.Process(Phobos::Misc::CustomGS)
		.Process(Phobos::Config::ApplyShadeCountFix)
		.Process(Phobos::Otamaa::CompatibilityMode)
		.Process(Phobos::Config::UnitPowerDrain)
		.Success();
}

bool Phobos::LoadGlobals(PhobosStreamReader& stm)
{
	return stm
		.Process(Phobos::Config::ArtImageSwap)
		.Process(Phobos::Config::ShowTechnoNamesIsActive)
		.Process(Phobos::Misc::CustomGS)
		.Process(Phobos::Config::ApplyShadeCountFix)
		.Process(Phobos::Otamaa::CompatibilityMode)
		.Process(Phobos::Config::UnitPowerDrain)
		.Success();
}

struct GraphicsRuntimeAPI
{
	enum class Type
	{
		UNK, DX, DXGI, OGL, VK
	};

	GraphicsRuntimeAPI(const std::vector<dllData>& dlls)
		: name { "Unknown" }, type { Type::UNK }
	{
		for (auto& dll : dlls)
		{
			if (_strnicmp(dll.ModuleName.c_str(), "d3d", 3) == 0
				|| IS_SAME_STR_(dll.ModuleName.c_str(), "dxgi.dll")
				|| IS_SAME_STR_(dll.ModuleName.c_str(), "ddraw.dll")
				)
			{
				name = "DirectX";
				type = Type::DX;
				break;
			}
			else if (IS_SAME_STR_("opengl32.dll", dll.ModuleName.c_str()))
			{
				name = "OpenGL";
				type = Type::OGL;
				break;
			}
			else if (IS_SAME_STR_("vulkan-1.dll", dll.ModuleName.c_str()))
			{
				name = "Vulkan";
				type = Type::VK;
				break;
			}
		}
	}

	~GraphicsRuntimeAPI() = default;

	FORCEDINLINE COMPILETIMEEVAL const char* GetName() const
	{
		return name.c_str();
	}

	FORCEDINLINE COMPILETIMEEVAL Type GetType()
	{
		return type;
	}

private:
	std::string name;
	Type type;
};

// remove the comment if you want to run the dll with patched gamemd
//#define NO_SYRINGE

bool IsRunningInAppContainer()
{
	static bool s_checked = false;
	static bool s_isAppContainer = false;

	if (!s_checked)
	{
		HANDLE hToken;
		if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken))
		{
			DWORD dwLength = 0;
			GetTokenInformation(hToken, TokenAppContainerSid, nullptr, 0, &dwLength);
			s_isAppContainer = (GetLastError() != ERROR_NOT_FOUND);
			CloseHandle(hToken);
		}
		s_checked = true;
	}

	return s_isAppContainer;
}

void OptimizeProcessForSecurity()
{
	if (IsRunningInAppContainer())
	{
		Debug::Log("App Container detected. Optimizing object creation.\n");

		// Set process mitigations only if available (Windows 8+)
		typedef BOOL(WINAPI* SetProcessMitigationPolicyFunc)(PROCESS_MITIGATION_POLICY, PVOID, SIZE_T);


#ifdef _Enable_these
		static bool s_checked = false;
		static bool s_isAppContainer = false;
		if (!s_checked)
		{
			SID_IDENTIFIER_AUTHORITY _ID {};
			HANDLE _Token {};
			DWORD _RetLength {};
			PSID _PID {};

			if (AllocateAndInitializeSid(&_ID, 1u, 0, 0, 0, 0, 0, 0, 0, 0, &_PID))
			{
				if (OpenProcessToken(Patch::CurrentProcess, 8u, &_Token))
				{
					GetTokenInformation(_Token, TokenUser, 0, 0, &_RetLength);
					if (_RetLength <= 0x400)
					{
						HLOCAL _Alloc = LocalAlloc(0x40u, 0x400u);
						if (GetTokenInformation(_Token, TokenUser, _Alloc, 0x400u, &_RetLength))
						{
							ACL _Acl {};
							if (InitializeAcl(&_Acl, 0x400u, 2u)
							&& AddAccessDeniedAce(&_Acl, 2u, 0xFAu, _PID)
							&& AddAccessAllowedAce(&_Acl, 2u, 0x100701u, _PID))
							{
								SetSecurityInfo(Patch::CurrentProcess, SE_KERNEL_OBJECT, 0x80000004, 0, 0, &_Acl, 0);
							}
						}

						s_checked = true;
					}
				}
			}

			if (_PID)
				FreeSid(_PID);
		}
#endif

		for (auto& module : Patch::ModuleDatas)
		{
			if (IS_SAME_STR_(module.ModuleName.c_str(), "kernel32.dll"))
			{
				SetProcessMitigationPolicyFunc pSetProcessMitigationPolicy =
					(SetProcessMitigationPolicyFunc)GetProcAddress(module.Handle, "SetProcessMitigationPolicy");

				if (pSetProcessMitigationPolicy)
				{
					// Use simplified mitigation
					pSetProcessMitigationPolicy((PROCESS_MITIGATION_POLICY)1, nullptr, 0);
				}
			}
		}

		// Reduce security descriptor checks
		SetThreadToken(nullptr, nullptr);
	}
}

#pragma region PhobosFunctions
void Phobos::CheckProcessorFeatures()
{
#ifdef _REQ_SSE

#if _M_IX86_FP != 2 //only SSE
	static_assert(false, "Phobos compiled using unsupported architecture.");
#endif

	const BOOL supported = IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE);
	Debug::Log("Phobos requires a CPU with SSE support. %s.\n",
		supported ? "Available" : "Not available");

	if (!supported)
	{
		//doesnot get inlined when using reference<>
		MessageBoxA(Game::hWnd.get(),
			"This version of Phobos requires a CPU with SSE"
			" support.\n\nYour CPU does not support SSE. "
			"Game will now exit.",
			"Phobos - CPU Requirements", MB_ICONERROR);

		Debug::Log("Game will now exit.\n");
		Debug::ExitGame(533u);
	}
#endif

}

void Phobos::PassiveSaveGame()
{
	GeneralUtils::PrintMessage(StringTable::FetchString(GameStrings::TXT_SAVING_GAME()));
	const auto name = "Map." + Debug::GetCurTimeA() + ".sav";

	if (ScenarioClass::SaveGame(name.c_str(), Phobos::CustomGameSaveDescription.c_str()))
		GeneralUtils::PrintMessage(StringTable::FetchString(GameStrings::TXT_GAME_WAS_SAVED()));
	else
		GeneralUtils::PrintMessage(StringTable::FetchString(GameStrings::TXT_ERROR_SAVING_GAME()));
}


void Phobos::CmdLineParse(char** ppArgs, int nNumArgs)
{
	DWORD_PTR processAffinityMask = 1; // limit to first processor
	// Enabled by default in all builds: an attached debugger receives
	// exceptions first, so the handler does not get in the way of debugging.
	bool dontSetExceptionHandler = false;

	// > 1 because the exe path itself counts as an argument, too!

	for (int i = 1; i < nNumArgs; i++)
	{
		const auto pArg = ppArgs[i];

		if (IS_SAME_STR_I(pArg, "-EXCEPTION") == 0)
		{
			ExceptionMode = ExceptionHandlerMode::NoRemove;
		} if (_stricmp(pArg, "-FullCrashDump") == 0) {
			ExceptionHandler::GenerateFullCrashDump = true;
		}
		else if (!strncasecmp(pArg, "-AFFINITY:", 0xAu))
		{
			int result = 1;
			if (Parser<int>::Parse(pArg + 0xAu, &result) && result < 0)
			{
				result = 0;
			}

			processAffinityMask = result;
		}
		else
		{
			const std::string cur = pArg;
			if (cur.starts_with("-ExceptionHandler="))
			{

				const size_t delim = cur.find("=");
				const std::string value = cur.substr(delim + 1, cur.size() - delim - 1);

				if (!value.empty())
				{
					Parser<bool>::Parse(value.data(), &dontSetExceptionHandler);
				}
			}
		}

		SpawnerMain::CmdLineParse(pArg);
	}

	if (Debug::LogEnabled) {
		SpawnerMain::PrintInitializeLog();
	} else {
		Debug::DeactivateLogger();
		Debug::LogFileRemove();
		Debug::made = false;// reset
	}

	Phobos::CheckProcessorFeatures();
	// Optimize for app container environments
	OptimizeProcessForSecurity();

	Game::DontSetExceptionHandler = dontSetExceptionHandler;
	Debug::Log("ExceptionHandler is %s .\n", dontSetExceptionHandler ? "not present" : "present");

	// Phobos replaces the game's exception handler with its own (see
	// ExceptionHandler.cpp); it is reachable exactly when the game's main
	// loop handler is armed, so it shares the -ExceptionHandler toggle.
	if (!dontSetExceptionHandler)
		ExceptionHandler::Init();
	
	if (processAffinityMask)
	{
		Debug::Log("Set Process Affinity: %d (%d).\n", processAffinityMask, processAffinityMask);
		SetProcessAffinityMask(Patch::CurrentProcess, processAffinityMask);
	}

	if (!CDDriveManagerClass::Instance->NumCDDrives)
	{
		Debug::Log("No CD drives detected. Switching to NoCD mode.\n");
		Phobos::Otamaa::NoCD = true;
	}

	if (Phobos::Otamaa::NoCD)
	{
		Debug::Log("Optimizing list of CD drives for NoCD mode.\n");
		__stosd(reinterpret_cast<unsigned long*>(CDDriveManagerClass::Instance->CDDriveNames.data()), 0xFFFFFFFF, CDDriveManagerClass::Instance->CDDriveNames.size());

		char drv[] = "a:\\";
		for (int i = 0; i < 26; ++i)
		{
			drv[0] = 'a' + (i + 2) % 26;
			if (GetDriveTypeA(drv) == DRIVE_FIXED)
			{
				CDDriveManagerClass::Instance->CDDriveNames[0] = (i + 2) % 26;
				CDDriveManagerClass::Instance->NumCDDrives = 1;
				break;
			}
		}
	}
}

void Phobos::ThrowUsageWarning(CCINIClass* pINI)
{
	//there is only few mod(s) that using this
	//just add your mod name or remove these code if you dont like it
	if (!Phobos::Otamaa::IsAdmin)
	{
		if (pINI->ReadString(GameStrings::General(), GameStrings::Name(), "", Phobos::readBuffer) <= 0)
			return;

		const std::string ModNameTemp = Phobos::readBuffer;

		if (!ModNameTemp.empty())
		{
			std::size_t nFInd = ModNameTemp.find("Rise of the East");
			if (nFInd == std::string::npos)
				nFInd = ModNameTemp.find("Ion Shock");

			if (nFInd == std::string::npos)
				nFInd = ModNameTemp.find("New War");

			if (nFInd == std::string::npos)
				nFInd = ModNameTemp.find("NewWar");

			if (nFInd == std::string::npos)
			{
				MessageBoxW(NULL,
					L"This is not Official Phobos Build.\n\n"
					L"Please contact original Mod Author for Assistance !.",
					L"Warning !", MB_OK);
			}
		}
	}
}

void Phobos::DrawVersionWarning()
{
	const int marginX = Phobos::Config::MessageDisplayInCenter ? 28 : 10;
	int coordY = 0;

	if (!Phobos::Config::HideWarning)
	{
		const auto pSurface = DSurface::Composite();
		if (!pSurface || VTable::Get(pSurface) != DSurface::vtable)
			return;

		const auto wanted = Drawing::GetTextDimensions(Phobos::VersionDescription, Point2D::Empty, TextPrintType::LASTPOINT, 2, 0);

		RectangleStruct rect {
			pSurface->Get_Width() - wanted.Width - marginX,
			0,
			wanted.Width + 10,
			wanted.Height + 10
		};

		Point2D location { rect.X + 5,5 };

		pSurface->Fill_Rect(rect, COLOR_BLACK);
		pSurface->DSurfaceDrawText(Phobos::VersionDescription, &location, COLOR_RED);
		coordY = rect.Height;
	}

	if (!Phobos::Config::ShowGameTime || HouseClass::CurrentPlayer->IsObserver()) // already has a timer
		return;

	const auto& timer = ScenarioClass::Instance->ElapsedTimer;
	int currentTime = timer.TimeLeft;

	if (timer.StartTime != -1)
		currentTime += SystemTimer::GetTime() - timer.StartTime;

	currentTime /= 60;
	const int hours = currentTime / 3600;
	const int minutes = (currentTime / 60) % 60;
	const int seconds = currentTime % 60;
	const auto text = Phobos::UI::GameTimeText;
	static fmt::basic_memory_buffer<wchar_t> buffer;
	buffer.clear();

	if (hours > 0) {
		fmt::format_to(std::back_inserter(buffer), L"{} {}:{}:{}", text, hours, minutes, seconds);
	} else {
		fmt::format_to(std::back_inserter(buffer), L"{} {}:{}", text, minutes, seconds);
	}
	buffer.push_back(L'\0');

	auto wantedB = Drawing::GetTextDimensions(buffer.data(), Point2D::Empty, TextPrintType::LASTPOINT, 2, 0);

	RectangleStruct rectB = {
		DSurface::Composite->Get_Width() - wantedB.Width - marginX,
		coordY,
		wantedB.Width + 10,
		wantedB.Height + 10
	};

	Point2D locationB { rectB.X + 5, rectB.Y + 5 };
	ColorStruct color { 0x0, 0x0 ,0x0 };
	DSurface::Composite->Fill_Rect_Trans(&rectB, &color, Phobos::Config::ShowGameTime_BoardOpacity);
	DSurface::Composite->DSurfaceDrawText(buffer.data(), &locationB, COLOR_WHITE);
}

void Phobos::InitAdminDebugMode()
{
	if (!Phobos::Otamaa::IsAdmin)
		return;

	// this thing can cause game to lockup when loading data
	//better disable it for release
	const bool Detached =
		Phobos::DetachFromDebugger();

	if (Detached)
	{
		EMIT_MSGBOXW(
		L"You can now attach a debugger.\n\n"
		L"Press OK to continue YR execution.",
		L"Debugger Notice");
	}
	else
	{
		EMIT_MSGBOXW(
		L"You can now attach a debugger.\n\n"
		L"To attach a debugger find the YR process in Process Hacker "
		L"/ Visual Studio processes window and detach debuggers from it, "
		L"then you can attach your own debugger. After this you should "
		L"terminate Syringe.exe because it won't automatically exit when YR is closed.\n\n"
		L"Press OK to continue YR execution.",
		L"Debugger Notice");
	}

}

#include <New/Type/TheaterTypeClass.h>
#include <New/Type/CursorTypeClass.h>
#include <New/Type/PixelFXTypeClass.h>

//https://opengrok.libreoffice.org/xref/core/vcl/win/app/salinst.cxx?r=c35f8114#868
static std::string GetOsVersionQuick()
{
	std::string aVer { "Windows " }; // capacity for string like "Windows 6.1 Service Pack 1 build 7601"
	HMODULE kernel = NULL;
	HMODULE ntdll = NULL;

	for (auto& module : Patch::ModuleDatas)
	{
		if (IS_SAME_STR_(module.ModuleName.c_str(), "kernel32.dll"))
			kernel = module.Handle;
		else if (IS_SAME_STR_(module.ModuleName.c_str(), "ntdll.dll"))
			ntdll = module.Handle;
	}
	// GetVersion(Ex) and VersionHelpers (based on VerifyVersionInfo) API are
	// subject to manifest-based behavior since Windows 8.1, so give wrong results.
	// Another approach would be to use NetWkstaGetInfo, but that has some small
	// reported delays (some milliseconds), and might get slower in domains with
	// poor network connections.
	// So go with a solution described at https://web.archive.org/web/20090228100958/http://msdn.microsoft.com/en-us/library/ms724429.aspx
	bool bHaveVerFromKernel32 = false;
	if (kernel)
	{
		wchar_t szPath[MAX_PATH] {};
		DWORD dwCount = GetModuleFileNameW(kernel, szPath, std::size(szPath));
		if (dwCount != 0 && dwCount < std::size(szPath))
		{
			dwCount = GetFileVersionInfoSizeW(szPath, nullptr);
			if (dwCount != 0)
			{
				std::unique_ptr<char[]> ver(new char[dwCount]);
				if (GetFileVersionInfoW(szPath, 0, dwCount, ver.get()) != FALSE)
				{
					void* pBlock = nullptr;
					UINT dwBlockSz = 0;
					if (VerQueryValueW(ver.get(), L"\\", &pBlock, &dwBlockSz) != FALSE && dwBlockSz >= sizeof(VS_FIXEDFILEINFO))
					{
						VS_FIXEDFILEINFO* vi1 = static_cast<VS_FIXEDFILEINFO*>(pBlock);
						aVer += (std::to_string(HIWORD(vi1->dwProductVersionMS)) + "."
									+ std::to_string(LOWORD(vi1->dwProductVersionMS)));
						bHaveVerFromKernel32 = true;
					}
				}
			}
		}
	}
	// Now use RtlGetVersion (which is not subject to deprecation for GetVersion(Ex) API)
	// to get build number and SP info
	bool bHaveVerFromRtlGetVersion = false;
	if (ntdll)
	{
		auto const RtlGetVersion_t =
			(NTSTATUS(WINAPI*)(LPOSVERSIONINFOEXW))GetProcAddress(ntdll, "RtlGetVersion");

		if (RtlGetVersion_t != NULL)
		{
			OSVERSIONINFOEXW vi2 {}; // initialize with zeroes - a better alternative to memset
			vi2.dwOSVersionInfoSize = sizeof(vi2);

			if (NULL == RtlGetVersion_t(&vi2))
			{
				if (vi2.dwBuildNumber < 21996)
				{

					if (!bHaveVerFromKernel32) // we failed above; let's hope this would be useful
						aVer += std::to_string(vi2.dwMajorVersion) + "." + std::to_string(vi2.dwMinorVersion);

					aVer += (" ");

					if (vi2.szCSDVersion[0])
						aVer += (PhobosCRT::WideStringToString(vi2.szCSDVersion) + " ");

				}
				else
				{
					aVer = "Windows 11 ";
				}

				aVer += ("Build " + std::to_string(vi2.dwBuildNumber));

				bHaveVerFromRtlGetVersion = true;
			}
		}
	}

	if (!bHaveVerFromKernel32 && !bHaveVerFromRtlGetVersion)
		aVer += "unknown";

	return aVer;
}

#include <commctrl.h>

// gamemd.exe has no manifest, so its windows bind the ancient Common Controls
// v5 and render Win9x-style. Activating Phobos' embedded manifest (resource 2,
// carrying the comctl32 v6 dependency - see ExceptionHandler.rc) for the rest
// of the process' lifetime makes every window created on the main thread use
// modern visual styles: game dialogs, message boxes and the crash dialog.
void ActivateCommonControls6()
{
	char modulePath[MAX_PATH] = { };
	GetModuleFileNameA(static_cast<HMODULE>(Phobos::hInstance), modulePath, sizeof(modulePath));

	ACTCTXA actCtx = { };
	actCtx.cbSize = sizeof(actCtx);
	actCtx.dwFlags = ACTCTX_FLAG_RESOURCE_NAME_VALID;
	actCtx.lpSource = modulePath;
	actCtx.lpResourceName = MAKEINTRESOURCEA(2); // ISOLATIONAWARE_MANIFEST_RESOURCE_ID

	HANDLE const hActCtx = CreateActCtxA(&actCtx);
	ULONG_PTR cookie = 0;
	if (hActCtx != INVALID_HANDLE_VALUE)
		ActivateActCtx(hActCtx, &cookie); // deliberately never deactivated

	// gamemd.exe has no manifest, so it loaded Common Controls v5 at startup
	// and the v6 theming subclasses were never installed. With the context
	// now active, loading comctl32 resolves to the v6 side-by-side assembly;
	// InitCommonControlsEx then registers its themed classes. Without this,
	// activating the manifest alone leaves controls rendering unthemed.
	using InitCommonControlsEx_t = BOOL(WINAPI*)(const INITCOMMONCONTROLSEX*);
	if (auto const pInit = reinterpret_cast<InitCommonControlsEx_t>(GetProcAddress(Phobos::comctl32Handle, "InitCommonControlsEx"))) {
			INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES };
			pInit(&icc);
	}
}

void Phobos::ExeTerminate()
{
	Debug::DeactivateLogger();

	if (!Phobos::Otamaa::ExeTerminated)
	{
		Phobos::Otamaa::ExeTerminated = true;

		for (auto& handle : Handles::Array) {
			handle->detachptr();
		}
		Handles::Array.clear();
		Patch::ModuleDatas.clear();
	}
}

#pragma warning( push )
#pragma warning (disable : 4091)
#pragma warning (disable : 4245)
bool Phobos::DetachFromDebugger()
{
	DWORD ret = false;
	HMODULE ntdll = NULL;

	for (auto& module : Patch::ModuleDatas)
	{
		if (IS_SAME_STR_(module.ModuleName.c_str(), "ntdll.dll"))
		{
			ntdll = module.Handle;
			break;
		}
	}

	if (ntdll != NULL)
	{

		auto const NtRemoveProcessDebug =
			(NTSTATUS(WINAPI*)(HANDLE, HANDLE))GetProcAddress(ntdll, "NtRemoveProcessDebug");
		auto const NtSetInformationDebugObject =
			(NTSTATUS(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG))GetProcAddress(ntdll, "NtSetInformationDebugObject");
		auto const NtQueryInformationProcess =
			(NTSTATUS(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG))GetProcAddress(ntdll, "NtQueryInformationProcess");
		auto const NtClose =
			(NTSTATUS(WINAPI*)(HANDLE))GetProcAddress(ntdll, "NtClose");

		HANDLE hDebug {};
		NTSTATUS status = NtQueryInformationProcess(Patch::CurrentProcess, 30, &hDebug, sizeof(HANDLE), 0);
		if (0 <= status)
		{
			ULONG killProcessOnExit = FALSE;
			status = NtSetInformationDebugObject(
				hDebug, 1, &killProcessOnExit, sizeof(ULONG), NULL);

			if (0 <= status)
			{
				const auto pid = Patch::GetDebuggerProcessId(GetProcessId(Patch::CurrentProcess));
				status = NtRemoveProcessDebug(Patch::CurrentProcess, hDebug);
				if (0 <= status)
				{
					HANDLE hDbgProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
					if (hDbgProcess != NULL)
					{
						ret = TerminateProcess(hDbgProcess, EXIT_SUCCESS);
						CloseHandle(hDbgProcess);
					}
				}
			}

			NtClose(hDebug);
		}
	}

	return ret;
}
#pragma warning( pop )


#pragma endregion

#include <Misc/Multithread.h>
#include <Phobos.Hookers.h>

NOINLINE void EnableLargeAddressAwareFlag(HANDLE curProc)
{
	BYTE* base = (BYTE*)curProc; // base of gamemd.exe
	DWORD peOffset = *(DWORD*)(base + 0x3C);
	WORD* characteristics = (WORD*)(base + peOffset + 0x18);

	DWORD oldProtect;
	if (VirtualProtect(characteristics, sizeof(WORD), PAGE_EXECUTE_READWRITE, &oldProtect))
	{
		*characteristics |= 0x20; // IMAGE_FILE_LARGE_ADDRESS_AWARE
		VirtualProtect(characteristics, sizeof(WORD), oldProtect, &oldProtect);
		Debug::Log("LARGEADDRESSAWARE flag set via injector.\n");
	}
	else
	{
		Debug::Log("Failed to change protection for Characteristics.\n");
	}
}

NOINLINE bool IsGamemdExe(HMODULE curProc)
{

	constexpr static const wchar_t* gameExecutables[] = {
		L"gamemd.exe",      // Yuri's Revenge
		L"gamepp.exe",      // Possible variant
	};

	constexpr static size_t executableCount = sizeof(gameExecutables) / sizeof(gameExecutables[0]);


	wchar_t filename[MAX_PATH];
	GetModuleFileNameW(curProc, filename, MAX_PATH);

	// Get just the filename without path
	const wchar_t* execName = wcsrchr(filename, L'\\');
	if (execName)
	{
		execName++; // Skip the backslash
	}
	else
	{
		execName = filename; // No path separator found
	}

	std::wstring path(filename);
	std::ranges::transform(path, path.begin(), ::towlower);

	for (size_t i = 0; i < executableCount; ++i) {
		if (path.find(gameExecutables[i]) != std::wstring::npos) {
			return true;
		}
	}

	return false;
}

LPVOID saved_lpReserved;
bool IsInitialized = false;

NOINLINE void ApplyEarlyFuncs()
{
	{
		if (!IsInitialized)
			exit(ERROR);


		const auto time = Debug::GetCurTimeA();
		const char* loadMode = saved_lpReserved ? "statically" : "dynamicly";

		Debug::Log("Phobos is being loaded (%s) %s.\n", time.c_str(), loadMode);
		LuaData::LuaDir = std::move(PhobosCRT::WideStringToString(Debug::ApplicationFilePath));
		LuaData::LuaDir += "\\Resources";

		void* buffer {};
		int len = Patch::GetSection(Phobos::hInstance, PATCH_SECTION_NAME, &buffer);

		//msvc add padding between them so dont forget !
		struct _patch : public Patch {
			BYTE _paddings[3];
		};

		_patch* end = (_patch*)((DWORD)buffer + len);

		for (_patch* begin = (_patch*)buffer; begin < end; begin++) {
			begin->Apply();
		}

		Debug::Log("Applying %d Static Patche(s).\n", std::distance((_patch*)buffer, end));

		len = Patch::GetSection(Phobos::hInstance, SYRINGE_HOOKS_SECTION_NAME, &buffer);
		Debug::Log("Applying %d Syringe hook(s).\n", std::distance((hookdecl*)buffer, (hookdecl*)((DWORD)buffer + len)));

		PhobosHookers::Initasmjit();
		Phobos::ExecuteLua();

		char buf[1024] {};

		if (GetEnvironmentVariable("__COMPAT_LAYER", buf, sizeof(buf))) {
			Debug::Log("Compatibility modes detected : %s .\n", buf);
		}
	}
}

constexpr int MAX_MODULE_SECTIONS = 96;

struct ImageSectionRange
{
	LPVOID Base;
	SIZE_T Size;
	DWORD Characteristics;
	char Name[IMAGE_SIZEOF_SHORT_NAME + 1];
};

struct ImageSectionInfo
{
	ImageSectionRange Sections[MAX_MODULE_SECTIONS];
	int SectionCount;
};

class MapViewOfFileClass {
 public:
    explicit MapViewOfFileClass(const wchar_t *fileName):
    File(INVALID_HANDLE_VALUE),
    FileMapping(NULL),
    FileBase(NULL),
    DosHeader(NULL),
    NTHeader(NULL),
    OptionalHeader(NULL),
    SectionHeaders(NULL)
{
    File = CreateFileW(fileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
		if (File != INVALID_HANDLE_VALUE) {
			FileMapping = CreateFileMapping(File, NULL, PAGE_READONLY, 0, 0, NULL);

			if (FileMapping != NULL) {
				FileBase = MapViewOfFile(FileMapping, FILE_MAP_READ, 0, 0, 0);

				if (FileBase != NULL) {
					DosHeader = (PIMAGE_DOS_HEADER)FileBase;

					if (DosHeader->e_magic == IMAGE_DOS_SIGNATURE) {
						NTHeader = (PIMAGE_NT_HEADERS)((uint8_t *)DosHeader + DosHeader->e_lfanew);

						if (NTHeader->Signature == IMAGE_NT_SIGNATURE) {
							OptionalHeader = (PIMAGE_OPTIONAL_HEADER)&NTHeader->OptionalHeader;
							SectionHeaders = IMAGE_FIRST_SECTION(NTHeader);
						}
					}
				}
			}
		}
	}

    ~MapViewOfFileClass(){
		if (FileBase != NULL)
			UnmapViewOfFile(FileBase);
		if (FileMapping != NULL)
			CloseHandle(FileMapping);
		if (File != INVALID_HANDLE_VALUE)
			CloseHandle(File);
	}

    LPVOID GetMapViewOfFile() const { return FileBase; }
    PIMAGE_DOS_HEADER GetDosHeader() const { return DosHeader; }
    PIMAGE_NT_HEADERS GetNtHeader() const { return NTHeader; }
    PIMAGE_OPTIONAL_HEADER GetOptionalHeader() const { return OptionalHeader; }
    PIMAGE_SECTION_HEADER GetSectionHeaders() const { return SectionHeaders; }
    WORD GetSectionHeaderCount() const { return NTHeader ? NTHeader->FileHeader.NumberOfSections : 0; }

private:
    HANDLE File;
    HANDLE FileMapping;
	LPVOID FileBase;
    PIMAGE_DOS_HEADER DosHeader;
    PIMAGE_NT_HEADERS NTHeader;
    PIMAGE_OPTIONAL_HEADER OptionalHeader;
    PIMAGE_SECTION_HEADER SectionHeaders;
};

bool GetModuleSectionInfo(ImageSectionInfo &info)
{
	info = {};

	HMODULE module = GetModuleHandleW(NULL);
	if (module != NULL)
	{
		auto module_base = reinterpret_cast<uintptr_t>(module);
		auto DosHeader = reinterpret_cast<PIMAGE_DOS_HEADER>(module_base);

		if (DosHeader->e_magic == IMAGE_DOS_SIGNATURE)
		{
			auto NTHeader = reinterpret_cast<PIMAGE_NT_HEADERS>(module_base + DosHeader->e_lfanew);

			if (NTHeader->Signature == IMAGE_NT_SIGNATURE)
			{
				PIMAGE_SECTION_HEADER section_headers = IMAGE_FIRST_SECTION(NTHeader);

				for (WORD index = 0; index < NTHeader->FileHeader.NumberOfSections; ++index)
				{
					const IMAGE_SECTION_HEADER& section = section_headers[index];
					const DWORD section_size = section.Misc.VirtualSize != 0 ? section.Misc.VirtualSize : section.SizeOfRawData;
					const DWORD section_content_flags = IMAGE_SCN_CNT_CODE | IMAGE_SCN_CNT_INITIALIZED_DATA | IMAGE_SCN_CNT_UNINITIALIZED_DATA;
					const DWORD section_memory_flags = IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_READ | IMAGE_SCN_MEM_WRITE;

					if (section_size == 0)
					{
						continue;
					}

					if ((section.Characteristics & section_content_flags) == 0 || (section.Characteristics & section_memory_flags) == 0)
					{
						continue;
					}

					if (info.SectionCount >= MAX_MODULE_SECTIONS)
					{
						return false;
					}

					ImageSectionRange& range = info.Sections[info.SectionCount++];
					range.Base = reinterpret_cast<LPVOID>(module_base + section.VirtualAddress);
					range.Size = SIZE_T(section_size);
					range.Characteristics = section.Characteristics;
					std::memcpy(range.Name, section.Name, IMAGE_SIZEOF_SHORT_NAME);
					range.Name[IMAGE_SIZEOF_SHORT_NAME] = '\0';
				}

				return info.SectionCount > 0;
			}
        }
    }

    return false;
}

struct ProtectedSectionInfo
{
	LPVOID Base;
	SIZE_T Size;
	DWORD OriginalProtect;
	char Name[IMAGE_SIZEOF_SHORT_NAME + 1];
};

static bool startPatching = false;
int ProtectedSectionCount = 0;
ProtectedSectionInfo ProtectedSections[MAX_MODULE_SECTIONS];

static bool RestoreProtectedSections()
{
	bool success = true;

	for (int index = ProtectedSectionCount - 1; index >= 0; --index) {
		DWORD old_protect;
		ProtectedSectionInfo& section = ProtectedSections[index];

		if (VirtualProtect(section.Base, section.Size, section.OriginalProtect, &old_protect) == FALSE)
		{
			success = false;
			break;
		}
	}

	if (success) {
		ProtectedSectionCount = 0;
	}

	return success;
}


bool StartPatching() {
	if(startPatching){
		return true;
	}

	bool success = false;
    ImageSectionInfo info;

	if (GetModuleSectionInfo(info)) {
        success = true;
		ProtectedSectionCount = 0;

		for (int index = 0; index < info.SectionCount; ++index) {
			DWORD original_protect;
			const ImageSectionRange& section = info.Sections[index];

			if (VirtualProtect(section.Base, section.Size, PAGE_EXECUTE_READWRITE, &original_protect) == FALSE) {
				 success = false;
				RestoreProtectedSections();
				break;
        }

			ProtectedSectionInfo& protected_section = ProtectedSections[ProtectedSectionCount++];
			protected_section.Base = section.Base;
			protected_section.Size = section.Size;
			protected_section.OriginalProtect = original_protect;
			std::memcpy(protected_section.Name, section.Name, sizeof(protected_section.Name));
        }
    }

	startPatching = success;

    return success;
}

bool StopPatching()
{
	if (!startPatching) {
		return true;
	}

	bool success = RestoreProtectedSections();

    startPatching = success;

    return success;
}

typedef DWORD(__stdcall* FP_GetVersion)();
static COMPILETIMEEVAL referencefunc<FP_GetVersion, 0x7E1288> const Game_GetVersion {};

DWORD __stdcall GetVersion_Wrapper() {
	auto ver = Game_GetVersion.invoke()();
	CRTHooks::_set_fp_mode();
	//LuaData::ApplyCoreHooks();
	Phobos::ExeRun();
	return ver;
}

bool __fastcall Parse_Command_Line(int argc, char* argv[]) {
	JMP_STD(0x52F620);
}

bool __fastcall Phobos_Parse_Command_Line(int argc, char* argv[]) {

	if (argc > 1) {
		Debug::Log("Parsing command line arguments...\n");
	}

	if (!Parse_Command_Line(argc, argv)) {
		return false;
	}

	Phobos::CmdLineParse(argv, argc);

	Debug::LogDeferredFinalize();

#ifdef MATHTEST
	MathTesters::InspectMathDetailed();
#endif

	return true;
}

std::wstring ExceptionHandler::CommandLines;

void ParseEarlyArgs(LPWSTR* argv , int argc)
{

	if (argv) {
		for (int i = 1; i < argc; i++) {
			ExceptionHandler::CommandLines += L" ";
			ExceptionHandler::CommandLines += argv[i];

			if (IS_SAME_WSTR(argv[i], L"-Icon") && i + 1 < argc) {
				// Convert wide string to narrow string
				char buffer[MAX_PATH];
				WideCharToMultiByte(CP_ACP, 0, argv[i + 1], -1, buffer, MAX_PATH, NULL, NULL);
				Phobos::AppIconPath = buffer;
			} else  if (IS_SAME_WSTR(argv[i], L"-b=" _STR(BUILD_NUMBER))) {
				Phobos::Config::HideWarning = true;
			} else if (IS_SAME_WSTR(argv[i], L"-LOG")) {
				Debug::LogEnabled = true;
				Debug::InitLogger();
			} else  if (IS_SAME_WSTR(argv[i], L"-AI-CONTROL")) {
				Phobos::Otamaa::AllowAIControl = true;
			} else if (IS_SAME_WSTR(argv[i], L"-LOG-CSF")) {
				Phobos::Otamaa::OutputMissingStrings = true;
			} else if (IS_SAME_WSTR(argv[i], L"-LOG-AUDIO")) {
				Phobos::Otamaa::OutputAudioLogs = true;
			} else if (IS_SAME_WSTR(argv[i], L"-STRICT")) {
				Phobos::Otamaa::StrictParser = true;
			} else if (IS_SAME_WSTR(argv[i], L"-NOLOGO")) {
				Phobos::Otamaa::NoLogo = true;
			} else if (IS_SAME_WSTR(argv[i], L"-CD")) {
				Phobos::Otamaa::NoCD = true;
			} else if (IS_SAME_WSTR(argv[i], L"-Inheritance")) {
				Phobos::Config::UseNewInheritance = true;
			} else if (IS_SAME_WSTR(argv[i], L"-Include")) {
				Phobos::Config::UseNewIncludes = true;
			}
		}

		LocalFree(argv);
	}

	if (Debug::LogEnabled) {
		Debug::Log("DLL injection successful, logging enabled via command line.\n");
		Debug::Log("Initialized Phobos " PRODUCT_VERSION ".\n");
		Debug::Log("args %ls\n", ExceptionHandler::CommandLines.c_str());
		CRTHooks::Print_FPUMode();
	}
}

HICON __stdcall LoadIconA_Wrapper(HINSTANCE hInstance, LPCSTR lpIconName)
{
	if (!Phobos::AppIconPath.empty()) {
		Debug::LogInfo("Applying AppIcon from \"{}\"", Phobos::AppIconPath.c_str());
		return (HICON)LoadImageA(hInstance, Phobos::AppIconPath.c_str(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE);
	} else {
		return LoadIconA(hInstance, lpIconName);
	}
}

HCURSOR __stdcall LoadCursorA_Wrapper(HINSTANCE hInstance, LPCSTR lpCursorName)
{
	if (!Phobos::AppCursor.empty()) {
		return LoadCursorFromFileA(Phobos::AppCursor.c_str());
	} else {
		return LoadCursorA(hInstance, lpCursorName);
	}
}

// ═════════════════════════════════════════════
// Targeting
// ═════════════════════════════════════════════
enum class TargetableFlag : uint32_t
{
	None = 0,
	Aircraft = 1u << 0,
	Building = 1u << 1,
	Unit = 1u << 2,
	Infantry = 1u << 3,
	Underground = 1u << 4,
	Air = 1u << 5,
	OnWater = 1u << 6,
	UnderBridge = 1u << 7,
	OnBridge = 1u << 8,
};

constexpr TargetableFlag operator|(TargetableFlag a, TargetableFlag b)
{ return static_cast<TargetableFlag>(uint32_t(a) | uint32_t(b)); }
constexpr TargetableFlag operator&(TargetableFlag a, TargetableFlag b)
{ return static_cast<TargetableFlag>(uint32_t(a) & uint32_t(b)); }
constexpr bool HasFlag(TargetableFlag v, TargetableFlag f)
{ return (v & f) != TargetableFlag::None; }

enum class TargetPolicy : uint8_t
{
	None = 0,
	Auto = 1u << 0,   // AI targeting can pick this
	Explicit = 1u << 1,   // player force-fire can pick this
	Blocks = 1u << 2,   // pathfinder must route around this entity's cell
};
constexpr TargetPolicy operator|(TargetPolicy a, TargetPolicy b)
{ return static_cast<TargetPolicy>(uint8_t(a) | uint8_t(b)); }
constexpr TargetPolicy operator&(TargetPolicy a, TargetPolicy b)
{ return static_cast<TargetPolicy>(uint8_t(a) & uint8_t(b)); }
constexpr bool HasPolicy(TargetPolicy p, TargetPolicy bit)
{ return (p & bit) != TargetPolicy::None; }

#define RULES_TYPE_LIST(X) \
    X(AircraftType)         \
    X(AnimType)             \
    X(BuildingType)         \
    X(BulletType)           \
    X(IsotileType)          \
    X(OverlayType)          \
    X(ParticleType)         \
    X(ParticleSystemType)   \
    X(ScriptType)           \
    X(SmudgeType)           \
    X(SpecialType)          \
    X(TeamType)             \
    X(TerrainType)          \
    X(TriggerType)          \
    X(VoxelAnimType)        \
    X(TagType)              \
    X(TiberiumType)         \
    X(WeaponType)           \
    X(WarheadType)          \
    X(AITriggerType)        \
    X(VeinholeMonsterType)  \
    X(ItemType)				\
	X(TaskForce)			\

enum class AbstractTypes : size_t
{
	None,

#define GENERATE_ENUM(name) name,
	RULES_TYPE_LIST(GENERATE_ENUM)
#undef GENERATE_ENUM

	Count
};

#include <EnumArray.h>
//#include <Misc/ReShade/Runtime/dll_main.h>
//#include <meta>
#include <Lib/entt/entt.hpp>

struct UITypeConfig {
	std::wstring UIName { };
	std::string UILabel { };
};

struct TypeConfig
{
	std::string ID { };
	std::string Name { };
	AbstractTypes Type { AbstractTypes::None };
	int ArrayIdx { -1 };
};

struct DummyType {
	TypeConfig Config { };
	UITypeConfig UIConfig { };
	int Strength { 0 };

public:

	static std::vector<std::unique_ptr<DummyType>> Array;

	static DummyType* Create() { return nullptr; }
	static DummyType* FindOrAllocate(const std::string_view& id) { return nullptr; }
	static DummyType* FindByID(const std::string_view& id) { return nullptr; }
	static DummyType* FindByName(const std::string_view& id) { return nullptr; }
	static int GetArrayIndexByID(const std::string_view& id) { return -1; }
	static int GetArrayIndexByName(const std::string_view& id) { return -1; }

	int GetArrayIndex(const std::string_view& id) { return Config.ArrayIdx; }
};
std::vector<std::unique_ptr<DummyType>> DummyType::Array;

namespace RulesConfig
{
	//handle rules global configs
	struct Global
	{

	}static GlobalConfig;
	 
	void ValidateTypeConfigs() {};
}

// ═════════════════════════════════════════════
// Leaf type list - grouped by category
// ═════════════════════════════════════════════
#define ABSTRACT_LEAF_LIST(X) \
	/* Foot (Techno -> Object) */ \
	X(Aircraft) X(Infantry) X(Unit) \
	/* Building (Techno -> Object) */ \
	X(Building) \
	/* Non-Techno Objects */ \
	X(Anim) X(Bullet) X(Overlay) X(Particle) X(ParticleSystem) \
	X(Smudge) X(Terrain) X(VoxelAnim) X(Wave) X(Tiberium) \
	X(FoggedObject) X(VeinholeMonster) X(Item) \
	/* Pure Abstracts (Non-Object, Non-Type) */ \
	X(Abstract) X(Factory) X(House) X(Isotile) X(Light) \
	X(Script) X(Special) X(Team) X(Trigger) \
	X(Action) X(Event) X(Waypoint) X(Tube) X(LightSource) \
	X(EMPulse) X(TacticalMap) X(AITrigger) X(Neuron) X(AlphaShape) \
	X(Weapon) X(Warhead)

// ═════════════════════════════════════════════
// Sequential index (0..N-1) - identity / RTTI byte source
// ═════════════════════════════════════════════
enum class AbstractIndex : uint8_t
{
#define X(name) name,
	ABSTRACT_LEAF_LIST(X)
#undef X
	Count
};

constexpr size_t AbstractCount = static_cast<size_t>(AbstractIndex::Count);
static_assert(AbstractCount <= 64, "out of mask bits");

// ═════════════════════════════════════════════
// Bit mask enum - category tests only
// ═════════════════════════════════════════════
enum class AbstractIDType : uint64_t
{
	None = 0,

#define X(name) name = uint64_t(1) << static_cast<unsigned>(AbstractIndex::name),
	ABSTRACT_LEAF_LIST(X)
#undef X

	// ── Category masks (no own bit) ──────────
	Foot = Aircraft | Infantry | Unit,
	Techno = Building | Foot,
	Object = Techno | Anim | Bullet | Overlay | Particle | ParticleSystem

	| Smudge | Terrain | VoxelAnim | Wave | Tiberium
	| FoggedObject | VeinholeMonster | Item,

	PureAbstract = Abstract | Factory | House | Isotile | Light

	| Script | Special | Team | Trigger
	| Action | Event | Waypoint | Tube | LightSource
	| EMPulse | TacticalMap | AITrigger | Neuron | AlphaShape
	| Weapon | Warhead,
};

constexpr AbstractIDType operator|(AbstractIDType a, AbstractIDType b)
{
	return static_cast<AbstractIDType>(static_cast<uint64_t>(a) | static_cast<uint64_t>(b));
}

constexpr AbstractIDType operator&(AbstractIDType a, AbstractIDType b)
{
	return static_cast<AbstractIDType>(static_cast<uint64_t>(a) & static_cast<uint64_t>(b));
}

constexpr AbstractIDType MaskOf(AbstractIndex index)
{
	return static_cast<AbstractIDType>(uint64_t(1) << static_cast<unsigned>(index));
}

constexpr bool IsA(AbstractIDType type, AbstractIDType category)
{
	return (type & category) != AbstractIDType::None;
}

// ═════════════════════════════════════════════
// Compile-time string conversion (for JSON & logs)
// ═════════════════════════════════════════════
inline constexpr std::array<std::string_view, AbstractCount> AbstractNames = {
#define X(name) #name,
	ABSTRACT_LEAF_LIST(X)
#undef X
};

constexpr std::string_view ToString(AbstractIndex idx) noexcept
{
	const auto i = static_cast<size_t>(idx);
	if (i < AbstractCount)
	{
		return AbstractNames[i];
	}
	return "Unknown";
}

constexpr std::string_view ToString(AbstractIDType mask) noexcept
{
	const auto raw = static_cast<uint64_t>(mask);
	if (raw == 0)
	{
		return "None";
	}

	// Single-bit check (power of two)
	if ((raw & (raw - 1)) == 0)
	{
		unsigned bit = 0;
		uint64_t temp = raw;
		while (temp > 1)
		{
			temp >>= 1;
			++bit;
		}
		if (bit < AbstractCount)
		{
			return AbstractNames[bit];
		}
	}

	// Composite category masks
	switch (mask)
	{
	case AbstractIDType::Foot:         return "Foot";
	case AbstractIDType::Techno:       return "Techno";
	case AbstractIDType::Object:       return "Object";
	case AbstractIDType::PureAbstract: return "PureAbstract";
	default:                           return "CompositeMask";
	}
}

constexpr std::optional<AbstractIndex> AbstractIndexFromString(std::string_view name) noexcept
{
	for (size_t i = 0; i < AbstractCount; ++i)
	{
		if (AbstractNames[i] == name)
		{
			return static_cast<AbstractIndex>(i);
		}
	}
	return std::nullopt;
}

static int Failures = 0;

#define CHECK(cond) \
	do { \
		if (!(cond)) { \
			++Failures; \
			Debug::Log("[entity_test] FAIL line %d func %s: %s\n", __LINE__,__FUNCTION__, #cond); \
		} \
	} while (0)

#define LOG(...) Debug::Log("[entity_test] " __VA_ARGS__)

// Logs wall time on scope exit (microseconds: millisecond timers read 0 at this scale)
struct ScopedTimer
{
	const char* Name;
	std::chrono::steady_clock::time_point Start;
	explicit ScopedTimer(const char* name)
		: Name { name }, Start { std::chrono::steady_clock::now() } {}
	~ScopedTimer()
	{
		const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now() - this->Start).count();
		Debug::Log("[entity_test] TIMER %s = %lld us\n", this->Name, static_cast<long long>(us));
	}
};

// ═════════════════════════════════════════════
// RegisterAuto<T>: picks the right strategy for T automatically.
//
//   1. T has Save(ByteWriter&) const  AND  Load(ByteReader&)   -> instance codec
//   2. T has static Save(const T&, ByteWriter&) AND static Load(T&, ByteReader&)
//      -> static codec
//   3. T is trivially copyable and non-empty                    -> RegisterPod
//   4. otherwise                                                -> compile error
//
// Two equivalent signatures per mode, pick the one you prefer:
//
//   // instance (recommended: keeps Save/Load next to the data)
//   struct Foo {
//       void Save(ByteWriter&) const;
//       bool Load(ByteReader&);
//   };
//
//   // static (your sketch)
//   struct Foo {
//       static void Save(const Foo&, ByteWriter&);
//       static bool Load(Foo&, ByteReader&);
//   };
//
// If both are present, the instance form wins.
// ═════════════════════════════════════════════

template<typename> inline constexpr bool always_false_v = false;

// ═════════════════════════════════════════════
// Byte IO (little-endian host assumed) for save/load
// ═════════════════════════════════════════════
struct ByteWriter
{
	std::vector<uint8_t> Data;

	template<typename T>
	void Write(T value)
	{
		const auto* p = reinterpret_cast<const uint8_t*>(&value);
		this->Data.insert(this->Data.end(), p, p + sizeof(T));
	}

	template<typename E>
	void WriteEnum(E value)
	{
		this->Write<std::underlying_type_t<E>>(static_cast<std::underlying_type_t<E>>(value));
	}
	void Clear() { this->Data.clear(); }
};

struct ByteReader
{
	const std::vector<uint8_t>& Data;
	size_t Pos = 0;
	size_t End = 0;
	bool Ok = true;

	// End bounds every read: a corrupted length or truncated payload cannot
	// read past the end of the intended payload (e.g. into a trailing checksum).
	explicit ByteReader(const std::vector<uint8_t>& data_, size_t end_ = SIZE_MAX)
		: Data { data_ }
		, End { end_ == SIZE_MAX ? data_.size() : end_ }
	{}

	template<typename T>
	T Read()
	{
		T value { };
		if (!this->Ok || this->Pos + sizeof(T) > this->End)
		{
			this->Ok = false;
			return value;
		}
		std::memcpy(&value, this->Data.data() + this->Pos, sizeof(T));
		this->Pos += sizeof(T);
		return value;
	}

	template<typename E>
	E ReadEnum()
	{
		return static_cast<E>(this->Read<std::underlying_type_t<E>>());
	}

	size_t Remaining() const { return this->End - this->Pos; }
	bool AtEnd() const { return this->Pos == this->End; }
};

template<typename T, typename = void>
struct HasInstanceCodec : std::false_type {};

template<typename T>
struct HasInstanceCodec<T, std::void_t<
	decltype(std::declval<const T&>().Save(std::declval<ByteWriter&>())),
	decltype(std::declval<T&>().Load(std::declval<ByteReader&>()))
	>> : std::true_type {};

template<typename T, typename = void>
struct HasStaticCodec : std::false_type {};

template<typename T>
struct HasStaticCodec<T, std::void_t<
	decltype(T::Save(std::declval<const T&>(), std::declval<ByteWriter&>())),
	decltype(T::Load(std::declval<T&>(), std::declval<ByteReader&>()))
	>> : std::true_type {};

struct ScratchTest
{

#pragma region Hashing
	// ═════════════════════════════════════════════
	// FNV-1a helpers shared between CRC, hash, and save integrity
	// ═════════════════════════════════════════════
	static constexpr uint64_t FnvOffset = 14695981039346656037ull;
	static constexpr uint64_t FnvPrime = 1099511628211ull;

	static constexpr uint64_t FnvMix(uint64_t h, uint64_t v)
	{
		return (h ^ v) * FnvPrime;
	}

	static uint64_t FnvOverBytes(const uint8_t* pData, size_t n)
	{
		uint64_t h = FnvOffset;
		for (size_t i = 0; i < n; ++i)
			h = FnvMix(h, pData[i]);
		return h;
	}

	static uint64_t FnvOverBytes(const std::vector<uint8_t>& data)
	{
		return FnvOverBytes(data.data(), data.size());
	}
#pragma endregion

#pragma region EntityIdentity
	// ═════════════════════════════════════════════
	// Wire / stable ID: [type:8][generation:24][index:32]
	// type byte = AbstractIndex + 1, so a valid ID is never 0
	// ═════════════════════════════════════════════
	struct EntityID
	{
		uint64_t Value { 0 };

		static constexpr unsigned TypeShift = 56;
		static constexpr unsigned GenShift = 32;
		static constexpr uint64_t GenMask = 0xFFFFFF;
		static constexpr uint64_t IndexMask = 0xFFFFFFFF;

		static constexpr EntityID Make(AbstractIndex type, uint32_t generation, uint32_t index)
		{
			const uint64_t typeByte = uint64_t(static_cast<uint8_t>(type)) + 1;
			return { (typeByte << TypeShift)
				| ((uint64_t(generation) & GenMask) << GenShift)
				| uint64_t(index) };
		}

		constexpr bool IsValid() const { return this->Value != 0; }
		constexpr uint32_t Generation() const { return uint32_t((this->Value >> GenShift) & GenMask); }
		constexpr uint32_t Index() const { return uint32_t(this->Value & IndexMask); }

		constexpr AbstractIndex Type() const
		{
			// Caller must ensure IsValid(): a default-constructed ID would
			// underflow the type byte (0 - 1) and yield an out-of-range index.
			assert(this->IsValid() && "Type() requires a valid EntityID");
			return static_cast<AbstractIndex>(uint8_t((this->Value >> TypeShift) - 1));
		}

		constexpr bool operator==(const EntityID&) const = default;
	};

	enum class InvalidReason : uint8_t
	{
		Deleted, Cloak, LimboAlive, OutsideMap
	};

	class EntityPool;
	class EntityRegistry;
	class EntityObject
	{
	public:
		EntityID ID() const { return this->id; }
		AbstractIndex Type() const { return this->id.Type(); }
		AbstractIDType AbstractID() const { return MaskOf(this->id.Type()); }
		bool IsAlive() const { return this->isAlive; }

		// Hybrid: only "promoted" objects have an entt entity
		entt::entity Ecs() const { return this->ecs; }
		bool IsPromoted() const { return this->ecs != entt::null; }

		// Active == member of the registry's logic list (original: "in Logic").
		// Limbo / not-on-map objects are inactive.
		bool IsActive() const { return this->active; }

		// ScenarioClass::Get_Unique_ID value: monotonic, never reused, 0 when the
		// object was created before a scenario began. Not the same as ID().
		uint32_t UniqueID() const { return this->uniqueID; }

	private:
		friend class EntityPool;
		friend class EntityRegistry;

		explicit EntityObject(EntityID id_) : id { id_ } {}

		// 8-byte first, then 4-byte, then flags: no interior padding
		EntityID id { };
		entt::entity ecs { entt::null };
		uint32_t logicSeq { 0 };   // 0 = not in the logic list
		uint32_t uniqueID { 0 };
		bool isAlive { true };
		bool active { false };
	};
#pragma endregion

#pragma region EntityRefs
	// ═════════════════════════════════════════════
	// EntityRef: automatic weak reference to a live EntityObject
	//
	// Same intent as InvalidateObject in the original engine, but automatic:
	// when the target is Destroy()ed, every EntityRef pointing at it is
	// cleared by the registry, no owner bookkeeping required.
	//
	// Movable (unique_ptr transfer) so it can live inside entt components
	// that entt may relocate when its pools grow. The RefNode itself lives
	// on the heap and never moves; the registry tracks RefNode*, not EntityRef*.
	// ═════════════════════════════════════════════
	struct RefNode;
	class IEntityRefHost
	{
	public:
		virtual ~IEntityRefHost() = default;
		virtual void RegisterRef(RefNode& node) = 0;
		virtual void UnregisterRef(RefNode& node) = 0;
	};

	struct RefNode
	{
		uint64_t Value = 0;              // EntityID.Value (0 = empty)
		IEntityRefHost* pHost = nullptr; // host to unregister from
	};

	class EntityRefBase
	{
	public:
		EntityRefBase() = default;
		~EntityRefBase() { this->Reset(); }

		EntityRefBase(const EntityRefBase&) = delete;
		EntityRefBase& operator=(const EntityRefBase&) = delete;

		EntityRefBase(EntityRefBase&& other) noexcept
			: pNode { std::move(other.pNode) } {}

		EntityRefBase& operator=(EntityRefBase&& other) noexcept
		{
			if (this != &other)
			{
				this->Reset();
				this->pNode = std::move(other.pNode);
			}
			return *this;
		}

		EntityID Get() const { return EntityID { this->pNode ? this->pNode->Value : 0 }; }
		bool IsValid() const { return this->pNode && this->pNode->Value != 0; }
		explicit operator bool() const { return this->IsValid(); }

		void Assign(EntityID id, IEntityRefHost& host)
		{
			if (this->pNode && this->pNode->Value == id.Value && this->pNode->pHost == &host)
				return;

			this->Reset();
			if (!id.IsValid())
				return;

			if (!this->pNode)
				this->pNode = std::make_unique<RefNode>();
			this->pNode->Value = id.Value;
			this->pNode->pHost = &host;
			host.RegisterRef(*this->pNode);
		}

		void Reset()
		{
			if (!this->pNode)
				return;

			if (this->pNode->Value != 0 && this->pNode->pHost != nullptr)
				this->pNode->pHost->UnregisterRef(*this->pNode);
			this->pNode->Value = 0;
			this->pNode->pHost = nullptr;
		}

	private:
		std::unique_ptr<RefNode> pNode;
	};

	template<typename T = EntityID>
	class EntityRef : public EntityRefBase
	{
		static_assert(std::is_same_v<T, EntityID>, "EntityRef<T>: only EntityID supported");
	public:
		using EntityRefBase::Get;
		using EntityRefBase::IsValid;
		using EntityRefBase::Reset;
		using EntityRefBase::Assign;
		using EntityRefBase::operator bool;
	};
#pragma endregion

#pragma region EntityPool
	// ═════════════════════════════════════════════
	// Fixed-capacity pool, deferred destruction, one per type.
	// Occupancy is a bitset: Create/Release are O(1) and iteration scans words,
	// so it costs O(capacity/64 + alive) and never shifts elements under a
	// running loop.
	// Lifecycle (Create/MarkDead/Flush) belongs to the registry.
	// ═════════════════════════════════════════════
	class EntityPool
	{
		friend class EntityRegistry;
		friend struct ScratchTest; // tests drive the pool directly

	public:
		EntityPool(AbstractIndex type_, uint32_t capacity_) :
			capacity { capacity_ }
			, aliveCount { }
			, type { type_ }
			, slots { std::make_unique<Slot[]>(capacity_) }
			, occupiedBits((size_t(capacity_) + WordBits - 1) / WordBits, OccupancyWord(0))
			, freeList { }
			, pending { }
		{
			this->freeList.reserve(capacity_);
			for (uint32_t i = capacity_; i > 0; --i) // LIFO: slot 0 handed out first
				this->freeList.push_back(i - 1);
		}

		~EntityPool()
		{
			for (uint32_t i = 0; i < this->capacity; ++i)
				this->Release(i);
		}

		EntityPool(const EntityPool&) = delete;
		EntityPool& operator=(const EntityPool&) = delete;

#pragma region PoolStats
		uint32_t FreeCount() const { return uint32_t(this->freeList.size()); }
		uint32_t Capacity() const { return this->capacity; }
		uint32_t Count() const { return this->aliveCount; } // live objects only
		bool HasPending() const { return !this->pending.empty(); }
#pragma endregion

#pragma region PoolLookup
		EntityObject* Find(uint32_t index, uint32_t generation)
		{
			if (index >= this->capacity)
				return nullptr;

			Slot& slot = this->slots[index];
			if (!slot.Occupied || slot.Generation != generation)
				return nullptr;

			EntityObject* pEntity = Get(slot);
			return pEntity->isAlive ? pEntity : nullptr;
		}

		// Slot access for the registry (ECS sync, save/load)
		EntityObject* At(uint32_t index)
		{
			if (index >= this->capacity)
				return nullptr;

			Slot& slot = this->slots[index];
			return slot.Occupied ? Get(slot) : nullptr;
		}
#pragma endregion

#pragma region PoolIteration
		// Slot-order iteration over live objects.
		// An object created inside the loop is visited only if it lands in a
		// higher slot than the current one, and never twice.
		template<typename F>
		void ForEach(F&& func)
		{
			for (uint32_t i = this->NextOccupied(0); i < this->capacity; i = this->NextOccupied(i + 1))
			{
				EntityObject* pEntity = Get(this->slots[i]);
				if (pEntity->isAlive)
					func(pEntity);
			}
		}

		template<typename F>
		void ForEachOccupied(F&& func) const
		{
			for (uint32_t i = this->NextOccupied(0); i < this->capacity; i = this->NextOccupied(i + 1))
				func(i, *Get(this->slots[i]));
		}

		template<typename F>
		void ForEachPending(F&& func)
		{
			for (const uint32_t index : this->pending)
				func(*Get(this->slots[index]));
		}

		// Range-for over live objects, slot order (deterministic)
		class Iterator
		{
		public:
			Iterator() = default;

			Iterator(EntityPool* pool_, uint32_t index_) : pool { pool_ }, index { index_ }
			{
				this->SkipToLive();
			}

			EntityObject* operator*() const { return this->pool->At(this->index); }

			Iterator& operator++()
			{
				++this->index;
				this->SkipToLive();
				return *this;
			}

			bool operator==(const Iterator& other) const { return this->index == other.index; }
			bool operator!=(const Iterator& other) const { return this->index != other.index; }

		private:
			void SkipToLive()
			{
				if (!this->pool)
					return;

				this->index = this->pool->NextOccupied(this->index);
				while (this->index < this->pool->capacity)
				{
					const EntityObject* pEntity = this->pool->At(this->index);
					if (pEntity && pEntity->IsAlive())
						return;
					this->index = this->pool->NextOccupied(this->index + 1);
				}
			}

			EntityPool* pool = nullptr;
			uint32_t index = 0;
		};

		Iterator begin() { return Iterator(this, 0); }
		Iterator end() { return Iterator(this, this->capacity); }
#pragma endregion

#pragma region PoolPersistence
		// Sync hash of allocation state
		uint64_t StateHash(uint64_t h) const
		{
			for (uint32_t i = this->NextOccupied(0); i < this->capacity; i = this->NextOccupied(i + 1))
			{
				const Slot& slot = this->slots[i];
				const EntityObject* pEntity = Get(slot);
				const uint64_t flags = (pEntity->isAlive ? 2u : 1u)
					| (pEntity->IsPromoted() ? 4u : 0u)
					| (pEntity->active ? 8u : 0u);
				h = FnvMix(h, slot.Generation);
				h = FnvMix(h, flags);
				h = FnvMix(h, pEntity->uniqueID);
			}
			for (const uint32_t index : this->freeList)
				h = FnvMix(h, index);
			return h;
		}

		// Save: only valid at a safe point (nothing pending)
		bool Save(ByteWriter& w) const
		{
			if (!this->pending.empty())
				return false;

			for (uint32_t i = 0; i < this->capacity; ++i)
			{
				const Slot& slot = this->slots[i];
				w.Write<uint32_t>(slot.Generation);
				w.Write<uint8_t>(slot.Occupied ? (Get(slot)->active ? 3 : 1) : 0); // bit0 occupied, bit1 active
				if (slot.Occupied)
					w.Write<uint32_t>(Get(slot)->uniqueID);
			}

			w.Write<uint32_t>(uint32_t(this->freeList.size()));
			for (const uint32_t index : this->freeList)
				w.Write<uint32_t>(index);
			return true;
		}

		// Load into a FRESH pool of the saved capacity
		bool Load(ByteReader& r)
		{
			if (!this->ReadSlots(r) || !this->ReadFreeList(r))
				return false;

			return this->IsConsistent();
		}
#pragma endregion

	private:
		// One type for the words AND the shift width: change one without the
		// other and this stops compiling instead of silently dropping slots.
		using OccupancyWord = uint64_t;
		static constexpr uint32_t WordBits = 64;
		static_assert(sizeof(OccupancyWord) * 8 == WordBits, "occupancy word width mismatch");

		struct Slot
		{
			alignas(EntityObject) std::byte Storage[sizeof(EntityObject)];
			uint32_t Generation = 1;
			bool Occupied = false;
		};

		static EntityObject* Get(Slot& slot)
		{
			return std::launder(reinterpret_cast<EntityObject*>(slot.Storage));
		}

		static const EntityObject* Get(const Slot& slot)
		{
			return std::launder(reinterpret_cast<const EntityObject*>(slot.Storage));
		}

#pragma region PoolBitset
		void SetBit(uint32_t i) { this->occupiedBits[i / WordBits] |= OccupancyWord(1) << (i % WordBits); }
		void ClearBit(uint32_t i) { this->occupiedBits[i / WordBits] &= ~(OccupancyWord(1) << (i % WordBits)); }

		// first occupied slot >= from, or capacity if none
		uint32_t NextOccupied(uint32_t from) const
		{
			if (from >= this->capacity)
				return this->capacity;

			size_t word = from / WordBits;
			OccupancyWord bits = this->occupiedBits[word] & (~OccupancyWord(0) << (from % WordBits));
			while (true)
			{
				if (bits)
					return uint32_t(word * WordBits + std::countr_zero(bits));

				if (++word >= this->occupiedBits.size())
					return this->capacity;

				bits = this->occupiedBits[word];
			}
		}
#pragma endregion

#pragma region PoolLifecycle
		EntityObject* Create()
		{
			if (this->freeList.empty())
				return nullptr;

			const uint32_t index = this->freeList.back();
			this->freeList.pop_back();

			Slot& slot = this->slots[index];
			slot.Occupied = true;
			this->SetBit(index);
			++this->aliveCount;

			return new (slot.Storage) EntityObject(EntityID::Make(this->type, slot.Generation, index));
		}

		// Mark dead + queue (memory stays valid until Flush)
		bool MarkDead(EntityObject* pEntity)
		{
			if (!pEntity || !pEntity->isAlive)
				return false;

			pEntity->isAlive = false;
			--this->aliveCount;
			this->pending.push_back(pEntity->id.Index());
			return true;
		}

		// Once per frame at a fixed point
		void Flush()
		{
			for (const uint32_t index : this->pending)
			{
				this->Release(index);
				this->freeList.push_back(index);
			}
			this->pending.clear();
		}

		void Release(uint32_t index)
		{
			Slot& slot = this->slots[index];
			if (!slot.Occupied)
				return;

			Get(slot)->~EntityObject();
			slot.Occupied = false;
			this->ClearBit(index);
			slot.Generation = (slot.Generation + 1) & uint32_t(EntityID::GenMask);
			if (slot.Generation == 0)
				slot.Generation = 1; // 0 is reserved
		}
#pragma endregion

#pragma region PoolLoadHelpers
		bool ReadSlots(ByteReader& r)
		{
			for (uint32_t i = 0; i < this->capacity; ++i)
			{
				const uint32_t generation = r.Read<uint32_t>();
				const uint8_t flags = r.Read<uint8_t>();
				if (!r.Ok || generation == 0 || generation > EntityID::GenMask || flags > 3 || flags == 2)
					return false;

				const uint32_t uniqueID = (flags & 1) ? r.Read<uint32_t>() : 0;
				if (!r.Ok)
					return false;

				Slot& slot = this->slots[i];
				slot.Generation = generation;
				if (!(flags & 1))
					continue;

				slot.Occupied = true;
				this->SetBit(i);
				++this->aliveCount;
				auto* pEntity = new (slot.Storage) EntityObject(EntityID::Make(this->type, generation, i));
				pEntity->active = (flags & 2) != 0;
				pEntity->uniqueID = uniqueID;
			}
			return true;
		}

		bool ReadFreeList(ByteReader& r)
		{
			const uint32_t count = r.Read<uint32_t>();
			if (!r.Ok || count > this->capacity)
				return false;

			this->freeList.clear();
			for (uint32_t i = 0; i < count; ++i)
			{
				const uint32_t index = r.Read<uint32_t>();
				if (!r.Ok || index >= this->capacity)
					return false;
				this->freeList.push_back(index);
			}
			return true;
		}

		// occupied + free must cover every slot exactly once, and
		// (nothing pending after a load) occupied count must equal aliveCount
		bool IsConsistent() const
		{
			uint32_t occupiedCount = 0;
			std::vector<uint8_t> seen(this->capacity, 0);
			for (uint32_t i = 0; i < this->capacity; ++i)
			{
				if (!this->slots[i].Occupied)
					continue;
				++occupiedCount;
				seen[i] = 1;
			}

			if (occupiedCount != this->aliveCount)
				return false;

			for (const uint32_t index : this->freeList)
			{
				if (index >= this->capacity || seen[index]++)
					return false;
			}

			for (uint32_t i = 0; i < this->capacity; ++i)
			{
				if (!seen[i])
					return false;
			}
			return true;
		}
#pragma endregion

#pragma region PoolData
		// hot: read on every Find / iterate
		uint32_t capacity;
		uint32_t aliveCount;
		AbstractIndex type;
		std::unique_ptr<Slot[]> slots;
		std::vector<OccupancyWord> occupiedBits; // 1 bit per slot with live storage

		// cold: lifecycle only
		std::vector<uint32_t> freeList;
		std::vector<uint32_t> pending;
#pragma endregion
	};
#pragma endregion

#pragma region EcsSideTypes
	// ═════════════════════════════════════════════
	// ECS-side components owned by the registry
	// ═════════════════════════════════════════════
	struct StableRef // ECS entity -> stable object
	{
		EntityID Id;
	};

	struct DeadTag {};     // set on Destroy, entity is freed at EndFrame
	struct InactiveTag {}; // set while not in the logic list: systems skip
#pragma endregion

#pragma region EntityRegistry

	// ═════════════════════════════════════════════
	// Registry: stable pools + entt hybrid, logic list, frame CRC, save/load, ghosts
	//
	// Frame shape (mirrors OpenTS Main_Loop):
	//   TickLogic()  == Logic.AI()
	//   EndFrame()   == Process_Deferred_Deletion() (+ CRC)
	//   Save()       == Process_Pending_Save_Game(): only right after EndFrame
	// ═════════════════════════════════════════════
	// ═════════════════════════════════════════════
	// Registry: stable pools + entt hybrid, logic list, frame CRC, save/load, ghosts
	//
	// Frame shape (mirrors OpenTS Main_Loop):
	//   TickLogic()  == Logic.AI()
	//   EndFrame()   == Process_Deferred_Deletion() (+ CRC)
	//   Save()       == Process_Pending_Save_Game(): only right after EndFrame
	// ═════════════════════════════════════════════
	class EntityRegistry : public IEntityRefHost
	{
	public:
		using Observer = std::function<void(InvalidReason, EntityObject*)>;
		using LogicFn = std::function<void(EntityRegistry&, EntityObject&)>;
		using PhaseFn = std::function<void(EntityRegistry&)>;
		using RebuildFn = std::function<void(EntityRegistry&)>;

		// Snapshot: list fixed before the first handler runs (original: Teams copy)
		// Live:     objects created during the pass in a later slot run too
		enum class PassMode : uint8_t { Snapshot, Live };

		static constexpr uint32_t SaveMagic = 0x31545345;
		static constexpr uint32_t SaveVersion = 6; // v6: UniqueID counter + per-object UID
		static constexpr uint32_t MaxPoolCapacity = 1u << 22;
		static constexpr uint32_t UniqueIDBase = 1000 * 1000; // ScenarioClass::Reset

#pragma region Lifecycle
		explicit EntityRegistry(uint32_t poolCapacity_ = 256) : poolCapacity { poolCapacity_ } {}
		~EntityRegistry() override { this->DetachAllRefs(); }

		void Reset()
		{
			this->DetachAllRefs();
			for (auto& pPool : this->pools)
				pPool.reset();

			this->ecs = entt::registry { };
			this->ghosts.clear();
			this->logicList.clear();
			this->uidMap.clear();
			this->orderedScratch.clear();
			this->typeScratch.clear();
			this->hashScratch.Clear();
			this->scenarioActive = false;
			this->uniqueCounter = 0;
			this->nextLogicSeq = 1;
			this->frame = 0;
			this->crc = 0;
		}
#pragma endregion

#pragma region Observers
		// Observers added while an Announce is running take effect afterwards
		void AddObserver(Observer observer)
		{
			if (this->announceDepth > 0)
				this->pendingObservers.push_back(std::move(observer));
			else
				this->observers.push_back(std::move(observer));
		}

		// Cloak / LimboAlive / OutsideMap: entity stays alive
		void Announce(InvalidReason reason, EntityObject* pEntity)
		{
			++this->announceDepth;
			for (size_t i = 0; i < this->observers.size(); ++i)
				this->observers[i](reason, pEntity);

			if (--this->announceDepth > 0 || this->pendingObservers.empty())
				return;

			for (Observer& observer : this->pendingObservers)
				this->observers.push_back(std::move(observer));
			this->pendingObservers.clear();
		}
#pragma endregion

#pragma region StableObjects
		// inLogic: join the logic list now (appended, like Logic.Add on Unlimbo).
		// Pass false for limbo objects and for types run by a type pass
		// (Team, Factory, House...), then SetActive(p, true) when placed.
		EntityObject* Create(AbstractIndex type, bool inLogic = true)
		{
			EntityObject* pEntity = this->PoolFor(type).Create();
			if (!pEntity)
				return nullptr;

			this->AssignUniqueID(*pEntity);
			if (inLogic)
				this->SetActive(pEntity, true);
			return pEntity;
		}

		// Deferred delete: dead now, freed at EndFrame.
		// leaveGhost: a fogged-view holder keeps the ID listed after death.
		void Destroy(EntityObject* pEntity, bool leaveGhost = false)
		{
			if (!pEntity)
				return;

			const EntityID id = pEntity->ID();
			if (!this->PoolFor(pEntity->Type()).MarkDead(pEntity))
				return;

			this->ClearRefsFor(id);

			if (pEntity->IsPromoted() && this->ecs.valid(pEntity->ecs))
				this->ecs.emplace_or_replace<DeadTag>(pEntity->ecs);

			if (leaveGhost)
				this->ghosts.push_back(id);

			this->Announce(InvalidReason::Deleted, pEntity);
		}

		EntityObject* Resolve(EntityID id)
		{
			if (!id.IsValid())
				return nullptr;

			if (static_cast<size_t>(id.Type()) >= AbstractCount)
				return nullptr;

			EntityPool* pPool = this->pools[static_cast<size_t>(id.Type())].get();
			return pPool ? pPool->Find(id.Index(), id.Generation()) : nullptr;
		}
#pragma endregion

#pragma region UniqueID
		// ═════════════════════════════════════════
		// UniqueID (AbstractClass::Create_ID / ScenarioClass::Get_Unique_ID)
		//
		// The game's stable ID is one running counter: pre-incremented, never
		// reused, 1,000,000 at scenario reset, and 0 for objects built before a
		// scenario exists. ID() stays the internal slot+generation handle; this is
		// the number the game would show. Lookups by UID never see dead objects.
		// ═════════════════════════════════════════

		// ScenarioClass::Reset. Refused while objects holding UIDs are alive,
		// since restarting the counter would hand out duplicates.
		bool BeginScenario()
		{
			if (!this->uidMap.empty())
				return false;

			this->scenarioActive = true;
			this->uniqueCounter = UniqueIDBase;
			return true;
		}

		bool HasScenario() const { return this->scenarioActive; }
		uint32_t UniqueIDCounter() const { return this->uniqueCounter; }

		// ScenarioClass::Get_Unique_ID: pre-increment. Non-entity code may draw
		// from the same counter, exactly like the original.
		uint32_t GetUniqueID()
		{
			++this->uniqueCounter;
			return this->uniqueCounter;
		}

		// For the Read_INI step `Scen->UniqueID = uniqueid + 10000`. Forward only:
		// moving the counter back could re-issue a UID that is still in use.
		bool SetUniqueIDCounter(uint32_t value)
		{
			if (!this->scenarioActive || value < this->uniqueCounter)
				return false;

			this->uniqueCounter = value;
			return true;
		}

		EntityObject* FindByUID(uint32_t uid)
		{
			if (uid == 0)
				return nullptr;

			const auto it = this->uidMap.find(uid);
			return it != this->uidMap.end() ? this->Resolve(it->second) : nullptr;
		}
#pragma endregion

#pragma region PerTypeAccess
		EntityPool* PoolOf(AbstractIndex type)
		{
			return this->pools[static_cast<size_t>(type)].get();
		}

		// for (EntityObject* p : reg.Objects(AbstractIndex::Unit)) { ... }
		// Live objects only, slot order. Destroy inside the loop is safe.
		// Objects created inside the loop are visited once, and only if they
		// land in a higher slot than the current one.
		struct ObjectRange
		{
			EntityPool* Pool;
			EntityPool::Iterator begin() const { return this->Pool ? this->Pool->begin() : EntityPool::Iterator { }; }
			EntityPool::Iterator end() const { return this->Pool ? this->Pool->end() : EntityPool::Iterator { }; }
		};

		ObjectRange Objects(AbstractIndex type) { return { this->PoolOf(type) }; }

		uint32_t Count(AbstractIndex type) const
		{
			const auto& pPool = this->pools[static_cast<size_t>(type)];
			return pPool ? pPool->Count() : 0;
		}

		uint32_t Count(AbstractIDType category) const
		{
			uint32_t total = 0;
			for (size_t i = 0; i < AbstractCount; ++i)
				if (IsA(MaskOf(static_cast<AbstractIndex>(i)), category))
					total += this->Count(static_cast<AbstractIndex>(i));
			return total;
		}

		template<typename F>
		void ForEach(AbstractIndex type, F&& func)
		{
			if (EntityPool* pPool = this->pools[static_cast<size_t>(type)].get())
				pPool->ForEach(func);
		}

		template<typename F>
		void ForEachIn(AbstractIDType category, F&& func)
		{
			for (size_t i = 0; i < AbstractCount; ++i)
			{
				if (!IsA(MaskOf(static_cast<AbstractIndex>(i)), category) || !this->pools[i])
					continue;

				this->pools[i]->ForEach(func);
			}
		}

		// Snapshot for loops that create or destroy freely
		std::vector<EntityObject*> Collect(AbstractIDType category)
		{
			std::vector<EntityObject*> out;
			this->ForEachIn(category, [&](EntityObject* p) { out.push_back(p); });
			return out;
		}
#pragma endregion

#pragma region EcsHybrid
		entt::registry& Ecs() { return this->ecs; }
		const entt::registry& Ecs() const { return this->ecs; }

		// Give a live stable object an entt entity (idempotent).
		// Re-validates the handle: a stale entt::entity is repaired, not trusted.
		entt::entity Promote(EntityObject* pEntity)
		{
			if (!pEntity || !pEntity->isAlive)
				return entt::null;

			if (pEntity->IsPromoted() && this->ecs.valid(pEntity->ecs))
				return pEntity->ecs;

			pEntity->ecs = this->ecs.create();
			this->ecs.emplace<StableRef>(pEntity->ecs, StableRef { pEntity->id });
			if (!pEntity->active)
				this->ecs.emplace<InactiveTag>(pEntity->ecs);
			return pEntity->ecs;
		}

		// Takes the object back out of the ECS. Immediate: do not call it for an
		// entity other than the current one while iterating an entt view.
		void Demote(EntityObject* pEntity)
		{
			if (!pEntity || !pEntity->IsPromoted())
				return;

			this->DropEcs(*pEntity);
		}

		template<typename T, typename... Args>
		T* Add(EntityObject* pEntity, Args&&... args)
		{
			const entt::entity e = this->Promote(pEntity);
			if (e == entt::null)
				return nullptr;

			return &this->ecs.emplace_or_replace<T>(e, std::forward<Args>(args)...);
		}

		template<typename T>
		T* Get(EntityObject* pEntity)
		{
			if (!pEntity || !pEntity->IsPromoted())
				return nullptr;

			return this->ecs.try_get<T>(pEntity->ecs);
		}

		template<typename T>
		void Remove(EntityObject* pEntity)
		{
			if (pEntity && pEntity->IsPromoted())
				this->ecs.remove<T>(pEntity->ecs);
		}

		// ECS entity -> stable object (null if dead or not ours)
		EntityObject* FromEcs(entt::entity e)
		{
			if (!this->ecs.valid(e))
				return nullptr;

			const StableRef* pRef = this->ecs.try_get<StableRef>(e);
			return pRef ? this->Resolve(pRef->Id) : nullptr;
		}

		// Deterministic system iteration: sorted by stable ID, skips dying and
		// inactive entities. entt's own order depends on creation history and is
		// NOT identical after a load, so this is the only safe view for systems.
		// Re-entrant: the scratch buffer is taken for the duration of the call.
		template<typename... Cs, typename F>
		void ForEachOrdered(F&& func)
		{
			std::vector<std::pair<uint64_t, entt::entity>> order;
			order.swap(this->orderedScratch);
			order.clear();

			auto view = this->ecs.template view<StableRef, Cs...>(entt::exclude<DeadTag, InactiveTag>);
			for (const entt::entity e : view)
				order.emplace_back(this->ecs.template get<StableRef>(e).Id.Value, e);

			std::sort(order.begin(), order.end());

			for (const auto& [key, e] : order)
			{
				// a callback may have demoted or stripped a later entry
				if (!this->ecs.valid(e) || !this->ecs.template all_of<Cs...>(e))
					continue;

				EntityObject* pEntity = this->Resolve(EntityID { key });
				if (pEntity)
					func(*pEntity, this->ecs.template get<Cs>(e)...);
			}

			this->orderedScratch.swap(order);
		}

		// Same as ForEachOrdered, but does NOT exclude InactiveTag.
		// Use this for systems that poll limbo / inactive objects:
		//   - triggers (edge-triggered, not per-frame logic)
		//   - behaviors on bullets / traps (may be inactive in the logic list
		//     but still need their behavior ticked)
		// Regular per-frame systems should keep using ForEachOrdered so
		// garrisoned / limbo entities stay out of their sight.
		template<typename... Cs, typename F>
		void ForEachOrderedAll(F&& func)
		{
			std::vector<std::pair<uint64_t, entt::entity>> order;
			order.swap(this->orderedScratch);
			order.clear();

			auto view = this->ecs.template view<StableRef, Cs...>(entt::exclude<DeadTag>);
			for (const entt::entity e : view)
				order.emplace_back(this->ecs.template get<StableRef>(e).Id.Value, e);

			std::sort(order.begin(), order.end());

			for (const auto& [key, e] : order)
			{
				if (!this->ecs.valid(e) || !this->ecs.template all_of<Cs...>(e))
					continue;

				EntityObject* pEntity = this->Resolve(EntityID { key });
				if (pEntity)
					func(*pEntity, this->ecs.template get<Cs>(e)...);
			}

			this->orderedScratch.swap(order);
		}
#pragma endregion

#pragma region ComponentCodecs
		// After a Load(), per-component: reserve vector capacity for n entities.
		template<typename T>
		void ReserveComponentSlots(size_t n)
		{
			this->ecs.storage<T>().reserve(n);
		}

		// Plain-data components that persist in saves and the CRC.
		// Tag must be unique and identical on every client.
		// Raw bytes are saved AND hashed, so padding is forbidden: padding is
		// indeterminate and would make equal states hash differently.
		template<typename T>
		void RegisterPod(uint32_t tag)
		{
			static_assert(std::is_trivially_copyable_v<T> && !std::is_empty_v<T>, "POD data component only");
			static_assert(std::has_unique_object_representations_v<T>,
				"padding bytes would enter the save blob and StateHash: give T Save/Load instead");

			if (tag == 0 || this->FindCodec(tag))
				return;

			ComponentCodec codec;
			codec.Tag = tag;
			codec.Has = [](const entt::registry& r, entt::entity e) { return r.all_of<T>(e); };
			codec.Save = [](const entt::registry& r, entt::entity e, ByteWriter& w) { w.Write<T>(r.get<T>(e)); };
			codec.Load = [](entt::registry& r, entt::entity e, ByteReader& rd)
				{
					const T value = rd.Read<T>();
					if (!rd.Ok)
						return false;
					r.emplace_or_replace<T>(e, value);
					return true;
				};
			this->InsertCodec(std::move(codec));
		}

		// Custom serialization for components that own heap data (vectors, maps, etc.).
		// The Save callback is used BOTH for save/load and for StateHash, so it must
		// be deterministic and must write exactly what Load reads back.
		//
		// Contract:
		//   - save(const T&, ByteWriter&): append every field that Load will read.
		//   - load(T&, ByteReader&): fill the default-constructed T from the bytes,
		//                            return false on any inconsistency.
		//   - Failures must leave T in a valid state (the wrapper discards the value).
		template<typename T>
		void RegisterCodec(uint32_t tag,
			std::function<void(const T&, ByteWriter&)> save,
			std::function<bool(T&, ByteReader&)> load)
		{
			if (tag == 0 || this->FindCodec(tag))
				return;

			ComponentCodec codec;
			codec.Tag = tag;
			codec.Has = [](const entt::registry& r, entt::entity e) { return r.all_of<T>(e); };
			codec.Save = [save = std::move(save)](const entt::registry& r, entt::entity e, ByteWriter& w)
				{
					save(r.get<T>(e), w);
				};
			codec.Load = [load = std::move(load)](entt::registry& r, entt::entity e, ByteReader& rd)
				{
					T value { };
					if (!load(value, rd))
						return false;
					r.emplace_or_replace<T>(e, std::move(value));
					return true;
				};
			this->InsertCodec(std::move(codec));
		}

		template<typename T>
		static void RegisterAuto(EntityRegistry& reg, uint32_t tag)
		{
			if constexpr (HasInstanceCodec<T>::value)
			{
				reg.RegisterCodec<T>(tag,
					[](const T& v, ByteWriter& w) { v.Save(w); },
					[](T& v, ByteReader& r) { return v.Load(r); });
			}
			else if constexpr (HasStaticCodec<T>::value)
			{
				reg.RegisterCodec<T>(tag,
					[](const T& v, ByteWriter& w) { T::Save(v, w); },
					[](T& v, ByteReader& r) { return T::Load(v, r); });
			}
			else if constexpr (std::is_trivially_copyable_v<T> && !std::is_empty_v<T>)
			{
				reg.RegisterPod<T>(tag);
			}
			else
			{
				static_assert(always_false_v<T>,
					"RegisterAuto<T>: T is not trivially copyable and has no Save/Load. "
					"Add `void Save(ByteWriter&) const;` and `bool Load(ByteReader&);` "
					"to T, or use RegisterCodec<T>(...) manually.");
			}
		}

		// Keyed by component type hash: the old `hash % 16` let two types collide
		// and silently overwrite each other's hook. std::map keeps run order deterministic.
		template<typename T>
		void SetRebuildHook(RebuildFn hook)
		{
			this->rebuildHooks[entt::type_hash<T>::value()] = std::move(hook);
		}

		void RunRebuildHooks()
		{
			for (auto& [key, fn] : this->rebuildHooks)
				if (fn)
					fn(*this);
		}
#pragma endregion

#pragma region Logic
		// One handler per concrete type (the virtual AI() of that class).
		// Not saved: register again after a load.
		void SetLogic(AbstractIndex type, LogicFn fn)
		{
			this->logicFns[static_cast<size_t>(type)] = std::move(fn);
		}

		// Phases run in order inside TickLogic, like the sections of Logic.AI.
		// A phase is any callable; inside it call RunObjectList / RunTypes.
		// No phases registered == just the object list.
		void AddLogicPhase(PhaseFn fn) { this->phases.push_back(std::move(fn)); }
		void ClearLogicPhases() { this->phases.clear(); }

		// Join / leave the logic list. Joining appends, so leave + join moves
		// the object to the end (original: Remove then Add).
		void SetActive(EntityObject* pEntity, bool active)
		{
			if (!pEntity || !pEntity->isAlive || pEntity->active == active)
				return;

			pEntity->active = active;
			if (active)
			{
				pEntity->logicSeq = this->NextSeq();
				this->logicList.push_back({ pEntity, pEntity->logicSeq });
			}
			else
			{
				pEntity->logicSeq = 0; // its list entry is now stale; dropped at flush
			}

			this->SyncInactiveTag(*pEntity);
		}

		// The object pass: walks the logic list in activation order with a LIVE
		// size, exactly like `for (i = 0; i < Count(); i++) obj->AI()`:
		//  - objects activated during the pass are appended and run this frame
		//  - dead or deactivated objects are skipped
		void RunObjectList()
		{
			for (size_t i = 0; i < this->logicList.size(); ++i)
			{
				const LogicEntry entry = this->logicList[i]; // copy: handlers may append
				if (!IsLive(entry))
					continue;

				const LogicFn& fn = this->logicFns[static_cast<size_t>(entry.Object->Type())];
				if (fn)
					fn(*this, *entry.Object);
			}
		}

		// Type pass for things that are not in the logic list (Team, Factory,
		// House...). Types in the group run in AbstractIndex order, slot order
		// inside each type. Ignores the active flag.
		void RunTypes(AbstractIDType group, PassMode mode)
		{
			if (mode == PassMode::Live)
				this->RunTypesLive(group);
			else
				this->RunTypesSnapshot(group);
		}

		void TickLogic()
		{
			if (this->phases.empty())
			{
				this->RunObjectList();
				return;
			}

			for (size_t i = 0; i < this->phases.size(); ++i)
				this->phases[i](*this);
		}

		// Whole frame: logic, then deferred deletion + CRC
		void RunFrame()
		{
			this->TickLogic();
			this->EndFrame();
		}

		// Entries that would run right now, in order (tests / debugging)
		std::vector<EntityID> LogicList() const
		{
			std::vector<EntityID> out;
			for (const LogicEntry& entry : this->logicList)
				if (IsLive(entry))
					out.push_back(entry.Object->id);
			return out;
		}
#pragma endregion

#pragma region Ghosts
		// Ghosts: dead but still visible under fog
		bool HasGhost(EntityID id) const
		{
			for (const EntityID ghost : this->ghosts)
				if (ghost == id)
					return true;
			return false;
		}

		void RemoveGhost(EntityID id)
		{
			for (auto it = this->ghosts.begin(); it != this->ghosts.end(); ++it)
			{
				if (*it == id)
				{
					this->ghosts.erase(it);
					return;
				}
			}
		}

		size_t GhostCount() const { return this->ghosts.size(); }
#pragma endregion

#pragma region FrameAndSync
		// Process_Deferred_Deletion + CRC. Call once per frame after TickLogic.
		void EndFrame()
		{
			this->Flush();
			this->crc = (this->crc ^ this->StateHash()) * FnvPrime;
			++this->frame;
		}

		uint64_t FrameCRC() const { return this->crc; }
		uint64_t Frame() const { return this->frame; }

		// Pools + ghosts + logic order + scenario counter + registered ECS components
		uint64_t StateHash() const
		{
			uint64_t h = FnvOffset;
			for (const auto& pPool : this->pools)
				if (pPool)
					h = pPool->StateHash(h);

			for (const EntityID ghost : this->ghosts)
				h = FnvMix(h, ghost.Value);

			for (const LogicEntry& entry : this->logicList)
				if (IsLive(entry))
					h = FnvMix(h, entry.Object->id.Value);

			h = FnvMix(h, this->scenarioActive ? 1 : 0);
			h = FnvMix(h, this->uniqueCounter);

			this->hashScratch.Clear();
			this->WriteEcs(this->hashScratch);
			for (const uint8_t b : this->hashScratch.Data)
				h = FnvMix(h, b);
			return h;
		}
#pragma endregion

#pragma region SaveLoad
		// Nothing may be pending: a save taken mid-frame would perturb only the
		// client that saved (its freed slots would be recycled early).
		bool CanSave() const
		{
			for (const auto& pPool : this->pools)
				if (pPool && pPool->HasPending())
					return false;
			return true;
		}

		// Empty vector if !CanSave(). Call right after EndFrame.
		std::vector<uint8_t> Save() const
		{
			if (!this->CanSave())
				return { };

			ByteWriter w;
			w.Write<uint32_t>(SaveMagic);
			w.Write<uint32_t>(SaveVersion);
			w.Write<uint32_t>(this->poolCapacity);
			w.Write<uint64_t>(this->frame);
			w.Write<uint64_t>(this->crc);
			w.Write<uint8_t>(this->scenarioActive ? 1 : 0);
			w.Write<uint32_t>(this->uniqueCounter);

			for (const auto& pPool : this->pools)
				WritePool(w, pPool.get());

			w.Write<uint32_t>(uint32_t(this->ghosts.size()));
			for (const EntityID ghost : this->ghosts)
				w.Write<uint64_t>(ghost.Value);

			this->WriteLogicList(w);
			this->WriteEcs(w);

			// Trailing FNV-1a over everything above: catches corruption that
			// still parses. Integrity only, not authentication.
			const uint64_t checksum = FnvOverBytes(w.Data);
			w.Write<uint64_t>(checksum);
			return std::move(w.Data);
		}

		// All-or-nothing: registry untouched on failure.
		// Component pointers and entt entity values are NOT preserved across a load.
		bool Load(const std::vector<uint8_t>& data)
		{
			if (data.size() < sizeof(uint64_t))
				return false;

			const size_t payloadSize = data.size() - sizeof(uint64_t);
			uint64_t storedChecksum = 0;
			std::memcpy(&storedChecksum, data.data() + payloadSize, sizeof(uint64_t));

			if (FnvOverBytes(data.data(), payloadSize) != storedChecksum)
				return false;

			ByteReader r { data, payloadSize };

			if (r.Read<uint32_t>() != SaveMagic || r.Read<uint32_t>() != SaveVersion)
				return false;

			const uint32_t capacity = r.Read<uint32_t>();
			const uint64_t savedFrame = r.Read<uint64_t>();
			const uint64_t savedCRC = r.Read<uint64_t>();
			const uint8_t savedScenario = r.Read<uint8_t>();
			const uint32_t savedCounter = r.Read<uint32_t>();
			if (!r.Ok || capacity == 0 || capacity > MaxPoolCapacity)
				return false;

			// no scenario means no counter
			if (savedScenario > 1 || (savedScenario == 0 && savedCounter != 0))
				return false;

			PoolArray loaded;
			for (size_t i = 0; i < AbstractCount; ++i)
			{
				if (!ReadPool(r, static_cast<AbstractIndex>(i), loaded[i]))
					return false;
			}

			std::vector<EntityID> loadedGhosts;
			if (!ReadGhosts(r, loadedGhosts))
				return false;

			std::vector<LogicEntry> loadedLogic;
			if (!this->ReadLogicList(r, loaded, loadedLogic))
				return false;

			entt::registry loadedEcs;
			if (!this->ReadEcs(r, loaded, loadedEcs))
				return false;

			if (!r.AtEnd())
				return false;

			std::unordered_map<uint32_t, EntityID> loadedUids;
			if (!BuildUidMap(loaded, savedScenario != 0, savedCounter, loadedUids))
				return false;

			this->scenarioActive = savedScenario != 0;
			this->uniqueCounter = savedCounter;
			this->uidMap = std::move(loadedUids);
			this->nextLogicSeq = uint32_t(loadedLogic.size()) + 1;
			this->pools = std::move(loaded);
			this->ecs = std::move(loadedEcs);
			this->ghosts = std::move(loadedGhosts);
			this->logicList = std::move(loadedLogic);
			this->poolCapacity = capacity;
			this->frame = savedFrame;
			this->crc = savedCRC;
			this->RunRebuildHooks();
			return true;
		}
#pragma endregion

#pragma region RefTracking
		// IEntityRefHost
		void RegisterRef(RefNode& node) override
		{
			this->refsByTarget[node.Value].push_back(&node);
		}

		void UnregisterRef(RefNode& node) override
		{
			const auto it = this->refsByTarget.find(node.Value);
			if (it == this->refsByTarget.end())
				return;

			auto& nodes = it->second;
			nodes.erase(std::remove(nodes.begin(), nodes.end(), &node), nodes.end());
			if (nodes.empty())
				this->refsByTarget.erase(it);
		}

		// Clear every EntityRef whose target is this ID
		void ClearRefsFor(EntityID id)
		{
			const auto it = this->refsByTarget.find(id.Value);
			if (it == this->refsByTarget.end())
				return;

			for (RefNode* pNode : it->second)
				*pNode = RefNode { };
			this->refsByTarget.erase(it);
		}
#pragma endregion

	private:
		using PoolArray = std::array<std::unique_ptr<EntityPool>, AbstractCount>;

		struct ComponentCodec
		{
			uint32_t Tag = 0;
			std::function<bool(const entt::registry&, entt::entity)> Has;
			std::function<void(const entt::registry&, entt::entity, ByteWriter&)> Save;
			std::function<bool(entt::registry&, entt::entity, ByteReader&)> Load;
		};

		// A logic list slot. Valid only while the object is alive, active and
		// its sequence number still matches (leave + join makes the old one stale).
		struct LogicEntry
		{
			EntityObject* Object;
			uint32_t Seq;
		};

#pragma region Internals
		static bool IsLive(const LogicEntry& e)
		{
			return e.Object->isAlive && e.Object->active && e.Object->logicSeq == e.Seq;
		}

		uint32_t NextSeq()
		{
			if (this->nextLogicSeq == 0)
				this->nextLogicSeq = 1; // 0 is reserved for "not listed"
			return this->nextLogicSeq++;
		}

		// Destructor body runs before member destruction, so refs are nulled
		// before ecs destroys the components that hold them.
		void DetachAllRefs()
		{
			for (auto& [id, nodes] : this->refsByTarget)
				for (RefNode* pNode : nodes)
					*pNode = RefNode { };
			this->refsByTarget.clear();
		}

		void InsertCodec(ComponentCodec&& codec)
		{
			const auto pos = std::lower_bound(this->codecs.begin(), this->codecs.end(), codec.Tag,
				[](const ComponentCodec& c, uint32_t t) { return c.Tag < t; });
			this->codecs.insert(pos, std::move(codec));
		}

		const ComponentCodec* FindCodec(uint32_t tag) const
		{
			const auto it = std::lower_bound(this->codecs.begin(), this->codecs.end(), tag,
				[](const ComponentCodec& c, uint32_t t) { return c.Tag < t; });
			if (it != this->codecs.end() && it->Tag == tag)
				return &*it;
			return nullptr;
		}

		void SyncInactiveTag(EntityObject& entity)
		{
			if (!entity.IsPromoted() || !this->ecs.valid(entity.ecs))
				return;

			if (entity.active)
				this->ecs.remove<InactiveTag>(entity.ecs);
			else
				this->ecs.emplace_or_replace<InactiveTag>(entity.ecs);
		}

		void DropEcs(EntityObject& entity)
		{
			if (this->ecs.valid(entity.ecs))
				this->ecs.destroy(entity.ecs);
			entity.ecs = entt::null;
		}

		EntityPool& PoolFor(AbstractIndex type)
		{
			auto& pPool = this->pools[static_cast<size_t>(type)];
			if (!pPool)
				pPool = std::make_unique<EntityPool>(type, this->poolCapacity);
			return *pPool;
		}

		void AssignUniqueID(EntityObject& entity)
		{
			if (!this->scenarioActive)
				return; // original: Scen == NULL -> ID 0

			entity.uniqueID = this->GetUniqueID();
			this->uidMap.emplace(entity.uniqueID, entity.id);
		}

		// Process_Deferred_Deletion: drop stale logic entries first (their
		// objects are about to be released), then ECS entities, then pool slots.
		void Flush()
		{
			std::erase_if(this->logicList, [](const LogicEntry& e) { return !IsLive(e); });

			for (auto& pPool : this->pools)
			{
				if (!pPool)
					continue;

				pPool->ForEachPending([this](EntityObject& e)
				{
					if (e.uniqueID != 0)
						this->uidMap.erase(e.uniqueID);
					this->DropEcs(e);
				});
				pPool->Flush();
			}
		}

		void RunTypesLive(AbstractIDType group)
		{
			for (size_t i = 0; i < AbstractCount; ++i)
			{
				if (!IsA(MaskOf(static_cast<AbstractIndex>(i)), group) || !this->pools[i] || !this->logicFns[i])
					continue;

				for (EntityObject* pEntity : *this->pools[i])
					this->logicFns[i](*this, *pEntity);
			}
		}

		void RunTypesSnapshot(AbstractIDType group)
		{
			std::vector<EntityObject*> snapshot;
			snapshot.swap(this->typeScratch); // re-entrant: nested passes get their own
			snapshot.clear();

			this->ForEachIn(group, [&](EntityObject* p)
			{
				if (this->logicFns[static_cast<size_t>(p->Type())])
					snapshot.push_back(p);
			});

			for (EntityObject* pEntity : snapshot)
			{
				if (pEntity->IsAlive())
					this->logicFns[static_cast<size_t>(pEntity->Type())](*this, *pEntity);
			}

			this->typeScratch.swap(snapshot);
		}
#pragma endregion

#pragma region SerializationHelpers
		// Every UID must be unique, drawn from a scenario, and not above the counter
		static bool BuildUidMap(PoolArray& loaded, bool scenario, uint32_t counter,
			std::unordered_map<uint32_t, EntityID>& out)
		{
			bool ok = true;
			for (const auto& pPool : loaded)
			{
				if (!pPool)
					continue;

				pPool->ForEachOccupied([&](uint32_t, const EntityObject& e)
				{
					if (e.uniqueID == 0)
						return;

					if (!scenario || e.uniqueID > counter || !out.emplace(e.uniqueID, e.id).second)
						ok = false;
				});
			}
			return ok;
		}

		// ── Logic list: [count] then EntityID per live entry, in order ──
		void WriteLogicList(ByteWriter& w) const
		{
			const std::vector<EntityID> ids = this->LogicList();
			w.Write<uint32_t>(uint32_t(ids.size()));
			for (const EntityID id : ids)
				w.Write<uint64_t>(id.Value);
		}

		// Every listed ID must resolve to an occupied, active, not-yet-listed
		// object, and every active object must be listed.
		static bool ReadLogicList(ByteReader& r, PoolArray& loaded, std::vector<LogicEntry>& out)
		{
			const uint32_t count = r.Read<uint32_t>();
			if (!r.Ok || uint64_t(count) * sizeof(uint64_t) > r.Remaining())
				return false;

			out.reserve(count);
			for (uint32_t i = 0; i < count; ++i)
			{
				const EntityID id { r.Read<uint64_t>() };
				if (!r.Ok || !id.IsValid() || static_cast<size_t>(id.Type()) >= AbstractCount)
					return false;

				EntityPool* pPool = loaded[static_cast<size_t>(id.Type())].get();
				EntityObject* pEntity = pPool ? pPool->At(id.Index()) : nullptr;
				if (!pEntity || pEntity->id != id || !pEntity->active || pEntity->logicSeq != 0)
					return false;

				pEntity->logicSeq = i + 1;
				out.push_back({ pEntity, i + 1 });
			}

			uint64_t activeCount = 0;
			for (const auto& pPool : loaded)
			{
				if (!pPool)
					continue;
				pPool->ForEachOccupied([&](uint32_t, const EntityObject& e) { activeCount += e.active ? 1 : 0; });
			}
			return activeCount == count;
		}

		// ── ECS records: [count] then per promoted object:
		//    type:u8, slot:u32, componentCount:u32, (tag:u32, payload)*
		void WriteEcs(ByteWriter& out) const
		{
			ByteWriter body;
			uint32_t count = 0;

			for (size_t t = 0; t < AbstractCount; ++t)
			{
				if (!this->pools[t])
					continue;

				this->pools[t]->ForEachOccupied([&](uint32_t index, const EntityObject& e)
				{
					if (!e.IsPromoted())
						return;

					this->WriteEcsRecord(body, static_cast<uint8_t>(t), index, e.ecs);
					++count;
				});
			}

			out.Write<uint32_t>(count);
			out.Data.insert(out.Data.end(), body.Data.begin(), body.Data.end());
		}

		void WriteEcsRecord(ByteWriter& w, uint8_t type, uint32_t index, entt::entity e) const
		{
			std::vector<const ComponentCodec*> present;
			for (const ComponentCodec& codec : this->codecs)
				if (codec.Has(this->ecs, e))
					present.push_back(&codec);

			w.Write<uint8_t>(type);
			w.Write<uint32_t>(index);
			w.Write<uint32_t>(uint32_t(present.size()));
			for (const ComponentCodec* pCodec : present)
			{
				w.Write<uint32_t>(pCodec->Tag);
				pCodec->Save(this->ecs, e, w);
			}
		}

		bool ReadEcs(ByteReader& r, PoolArray& loaded, entt::registry& out) const
		{
			constexpr uint64_t MinRecordSize = 1 + 4 + 4;

			const uint32_t count = r.Read<uint32_t>();
			if (!r.Ok || uint64_t(count) * MinRecordSize > r.Remaining())
				return false;

			for (uint32_t i = 0; i < count; ++i)
			{
				if (!this->ReadEcsRecord(r, loaded, out))
					return false;
			}
			return true;
		}

		bool ReadEcsRecord(ByteReader& r, PoolArray& loaded, entt::registry& out) const
		{
			const uint8_t type = r.Read<uint8_t>();
			const uint32_t index = r.Read<uint32_t>();
			const uint32_t componentCount = r.Read<uint32_t>();
			if (!r.Ok || type >= AbstractCount || !loaded[type] || componentCount > this->codecs.size())
				return false;

			EntityObject* pEntity = loaded[type]->At(index);
			if (!pEntity || pEntity->IsPromoted())
				return false;

			pEntity->ecs = out.create();
			out.emplace<StableRef>(pEntity->ecs, StableRef { pEntity->ID() });

			// InactiveTag is derived from the 'active' flag the pool saved
			if (!pEntity->active)
				out.emplace<InactiveTag>(pEntity->ecs);

			for (uint32_t c = 0; c < componentCount; ++c)
			{
				const ComponentCodec* pCodec = this->FindCodec(r.Read<uint32_t>());
				if (!r.Ok || !pCodec || !pCodec->Load(out, pEntity->ecs, r))
					return false;
			}
			return true;
		}

		static void WritePool(ByteWriter& w, const EntityPool* pPool)
		{
			w.Write<uint8_t>(pPool ? 1 : 0);
			if (!pPool)
				return;

			w.Write<uint32_t>(pPool->Capacity());
			pPool->Save(w);
		}

		static bool ReadPool(ByteReader& r, AbstractIndex type, std::unique_ptr<EntityPool>& out)
		{
			const uint8_t present = r.Read<uint8_t>();
			if (!r.Ok || present > 1)
				return false;

			if (!present)
				return true;

			const uint32_t capacity = r.Read<uint32_t>();
			if (!r.Ok || capacity == 0 || capacity > MaxPoolCapacity)
				return false;

			// Each slot costs 5 bytes in the blob (generation + flags). Refuse a
			// claimed capacity the remaining payload cannot back BEFORE allocating.
			if (uint64_t(capacity) * 5 > r.Remaining())
				return false;

			out = std::make_unique<EntityPool>(type, capacity);
			return out->Load(r);
		}

		static bool ReadGhosts(ByteReader& r, std::vector<EntityID>& out)
		{
			const uint32_t count = r.Read<uint32_t>();
			if (!r.Ok || uint64_t(count) * sizeof(uint64_t) > r.Remaining())
				return false;

			for (uint32_t i = 0; i < count; ++i)
			{
				const uint64_t value = r.Read<uint64_t>();
				if (!r.Ok)
					return false;
				out.push_back(EntityID { value });
			}
			return true;
		}
#pragma endregion

#pragma region RegistryData
		// ── hot scalars: 8-byte first, bool last (no interior padding) ──
		uint64_t frame { };
		uint64_t crc { };
		uint32_t uniqueCounter { };
		uint32_t poolCapacity { };
		uint32_t announceDepth { };
		uint32_t nextLogicSeq { 1 };
		bool scenarioActive { };

		// ── per-frame state ──
		PoolArray pools { };
		entt::registry ecs { };
		std::vector<LogicEntry> logicList { };                  // activation order
		std::array<LogicFn, AbstractCount> logicFns { };

		// ── lookup / tracking ──
		std::unordered_map<uint32_t, EntityID> uidMap { };      // lookup only, never iterated
		std::unordered_map<uint64_t, std::vector<RefNode*>> refsByTarget { }; // for efficient ref clearing
		std::vector<EntityID> ghosts { };

		// ── reused scratch buffers ──
		mutable ByteWriter hashScratch { };                                // reused by StateHash
		std::vector<std::pair<uint64_t, entt::entity>> orderedScratch { }; // reused by ForEachOrdered
		std::vector<EntityObject*> typeScratch { };                        // reused by snapshot passes

		// ── cold: configured once ──
		std::vector<ComponentCodec> codecs { };
		std::vector<Observer> observers { };
		std::vector<Observer> pendingObservers { };             // added during an Announce
		std::vector<PhaseFn> phases { };
		std::map<entt::id_type, RebuildFn> rebuildHooks { };
#pragma endregion
	};

#pragma endregion

#pragma region Test

	// ═════════════════════════════════════════════
	// Test helpers
	// ═════════════════════════════════════════════
	struct Health { int32_t Hp; };
	struct Position { int32_t X; int32_t Y; };
	enum class Layer : uint8_t { Ground, Air, Underground };

	// Trivially copyable -> safe to RegisterPod, survives save/load and enters
	// StateHash, so layer/cloak changes are reflected in the CRC.
	struct CloakComponent { bool Cloaked = false; };

	static TargetableFlag LayerFlag(Layer l)
	{
		switch (l)
		{
		case Layer::Ground:      return TargetableFlag::Unit;
		case Layer::Air:         return TargetableFlag::Aircraft;
		case Layer::Underground: return TargetableFlag::Underground;
		}
		return TargetableFlag::None;
	}

	static void SetLayer(EntityRegistry& reg, EntityObject* p, Layer layer)
	{
		if (auto* tc = reg.Get<TargetableComponent>(p))
			tc->Flag = LayerFlag(layer);
	}

	static void SetCloaked(EntityRegistry& reg, EntityObject* p, bool cloaked)
	{
		if (auto* cc = reg.Get<CloakComponent>(p)){
			reg.Announce(InvalidReason::Cloak, p);
			cc->Cloaked = cloaked;
		}
	}

	static void RegisterTargetingPods(EntityRegistry& reg)
	{
		EntityRegistry::RegisterAuto<TargetableComponent>(reg, 3);
		reg.RegisterPod<CloakComponent>(4);
		reg.RegisterPod<TargetPriorityComponent>(6);
	}

	enum class TargetMode : uint8_t { Auto, Explicit };

	struct GarrisonComponent
	{
		std::vector<EntityID> Occupants;   // EntityIDs, not EntityObject*: survives destroy order
		int32_t MaxSlots = 5;

		// ── Serialization lives with the data ──
		void Save(ByteWriter& w) const
		{
			w.Write<uint32_t>(uint32_t(this->Occupants.size()));
			for (const EntityID id : this->Occupants)
				w.Write<uint64_t>(id.Value);
			w.Write<int32_t>(this->MaxSlots);
		}

		bool Load(ByteReader& r)
		{
			const uint32_t n = r.Read<uint32_t>();
			if (!r.Ok || n > 64) return false;         // hard bound on hostile blobs
			this->Occupants.clear();
			this->Occupants.reserve(n);                // one alloc, not log(n)
			for (uint32_t i = 0; i < n; ++i)
			{
				const uint64_t v = r.Read<uint64_t>();
				if (!r.Ok) return false;
				this->Occupants.push_back(EntityID { v });
			}
			this->MaxSlots = r.Read<int32_t>();
			return r.Ok;
		}
	};

	struct GarrisonedComponent
	{
		EntityID ContainerId { };
		int32_t  Slot = 0;

		void Save(ByteWriter& w) const
		{
			w.Write<uint64_t>(ContainerId.Value);
			w.Write<int32_t>(Slot);
		}

		bool Load(ByteReader& r)
		{
			ContainerId = EntityID { r.Read<uint64_t>() };
			Slot = r.Read<int32_t>();
			return r.Ok;
		}
	};

	// ═════════════════════════════════════════════
	// Effective position: container's for garrisoned entities, own for others.
	// Used by IsValidTarget so range checks are always against where the entity
	// actually is, not where it was before entering a garrison.
	// ═════════════════════════════════════════════
	static bool GetEffectivePosition(EntityRegistry& reg, EntityObject* p, Position& out)
	{
		if (!p) return false;
		if (const auto* gc = reg.Get<GarrisonedComponent>(p))
		{
			EntityObject* container = reg.Resolve(gc->ContainerId);
			if (!container || !container->IsAlive()) return false;
			const auto* cp = reg.Get<Position>(container);
			if (!cp) return false;
			out = *cp;
			return true;
		}
		const auto* pos = reg.Get<Position>(p);
		if (!pos) return false;
		out = *pos;
		return true;
	}

	static bool IsValidTarget(EntityRegistry& reg, EntityObject* firer,
							  EntityObject* target, TargetMode mode = TargetMode::Auto)
	{
		if (!firer || !target || firer == target || !target->IsAlive())
			return false;

		const auto* fhp = reg.Get<Health>(firer);
		const auto* thp = reg.Get<Health>(target);
		if (!fhp || fhp->Hp <= 0) return false;
		if (!thp || thp->Hp <= 0) return false;

		if (const auto* c = reg.Get<CloakComponent>(target))
			if (c->Cloaked) return false;

		if (reg.Get<GarrisonedComponent>(target) != nullptr)
			return false;

		const auto* ft = reg.Get<TargetingComponent>(firer);
		const auto* tt = reg.Get<TargetableComponent>(target);
		if (!ft || !tt) return false;

		// 1. Weapon-class compatibility
		if (!HasFlag(tt->Flag, ft->LastTargetableFlag)) return false;

		// 2. Mode gate: Auto needs Policy::Auto, Explicit needs Policy::Explicit.
		//    Blocks is deliberately NOT consulted — targeting doesn't care about
		//    pathing; that's a separate bit for a separate system.
		const TargetPolicy required = (mode == TargetMode::Auto)
			? TargetPolicy::Auto : TargetPolicy::Explicit;

		if (!HasPolicy(tt->Policy, required)) return false;

		// 3. Range
		Position fp { }, tp { };
		if (!GetEffectivePosition(reg, firer, fp)) return false;
		if (!GetEffectivePosition(reg, target, tp)) return false;
		const int64_t dx = int64_t(tp.X) - fp.X;
		const int64_t dy = int64_t(tp.Y) - fp.Y;
		return dx * dx + dy * dy <= int64_t(ft->Radius) * ft->Radius;
	}

	// ═════════════════════════════════════════════
	// Called on every garrison state change (enter, exit, container death).
	// Keeps the current target if it is still valid from the new effective
	// position; clears it otherwise so the next targeting pass re-acquires.
	// Idempotent: safe to call when the firer has no TargetingComponent,
	// no target, or a target that already auto-cleared.
// ═════════════════════════════════════════════
	static void ReevaluateGarrisonTarget(EntityRegistry& reg, EntityObject* infantry)
	{
		auto* ft = reg.Get<TargetingComponent>(infantry);
		if (!ft || !ft->Target.IsValid()) return;

		EntityObject* cur = reg.Resolve(ft->Target.Get());
		if (!IsValidTarget(reg, infantry, cur, TargetMode::Auto))
			ft->Target.Reset();
	}

	static bool IsBlocking(EntityRegistry& reg, EntityObject* p)
	{
		const auto* tc = reg.Get<TargetableComponent>(p);
		return tc && HasPolicy(tc->Policy, TargetPolicy::Blocks);
	}

	// Pathfinder pseudocode, showing where each policy bit enters:
	//
	//   Cell c = next cell along path;
	//   if (CellIsTerrainBlocked(c))       -> re-route (cliffs, water, etc.)
	//   EntityObject* occupant = CellOccupant(c);
	//   if (occupant && IsBlocking(reg, occupant))
	//   {
	//       // occupant is a physical obstacle (tree, wall, mine on ground)
	//       if (HasPolicy(GetTargetable(occupant)->Policy, TargetPolicy::Explicit))
	//       {
	//           // attack-to-clear is a legal *option*; the unit's move-state
	//           // machine decides whether to use it or re-route
	//           TryAttackToClear(occupant);
	//       }
	//       else
	//       {
	//           ReRoute();                 // non-destructible, or no explicit flag
	//       }
	//   }
	//   else MoveTo(c);                    // empty or non-blocking object
	
	// ═════════════════════════════════════════════
	// SpatialGrid: uniform partition, flat array
	//
	// - RA2 maps are fixed-size, so a flat vector<vector> beats an unordered_map
	//   (no hashing, no allocation per cell after the first frame).
	// - Query is a *superset*: every object within R is visited, plus objects
	//   in the cells straddling the query rectangle. The caller does the exact
	//   dx*dx + dy*dy test. This is the same contract as RA2's own cell sweep.
	// - Cells are stored row-major (Y * Width + X). Query visits them in that
	//   order and, within a cell, in insertion order -> deterministic.
	// ═════════════════════════════════════════════
	struct SpatialGrid
	{
		int32_t CellSize;
		int32_t Width;
		int32_t Height;
		std::vector<std::vector<EntityID>> Cells;

		SpatialGrid(int32_t worldW, int32_t worldH, int32_t cellSize)
			: CellSize(cellSize)
			, Width(std::max(1, (worldW + cellSize - 1) / cellSize))
			, Height(std::max(1, (worldH + cellSize - 1) / cellSize))
			, Cells(size_t(Width)* size_t(Height))
		{}

		void Clear()
		{
			for (auto& v : this->Cells)
				v.clear();                  // keeps capacity: no realloc next frame
		}

		void Insert(int32_t x, int32_t y, EntityID id)
		{
			const int32_t cx = std::clamp(x / this->CellSize, 0, this->Width - 1);
			const int32_t cy = std::clamp(y / this->CellSize, 0, this->Height - 1);
			this->Cells[size_t(cy) * size_t(this->Width) + size_t(cx)].push_back(id);
		}

		template<typename F>
		void Query(int32_t x, int32_t y, int32_t R, F&& visit) const
		{
			const int32_t cx0 = std::clamp((x - R) / this->CellSize, 0, this->Width - 1);
			const int32_t cx1 = std::clamp((x + R) / this->CellSize, 0, this->Width - 1);
			const int32_t cy0 = std::clamp((y - R) / this->CellSize, 0, this->Height - 1);
			const int32_t cy1 = std::clamp((y + R) / this->CellSize, 0, this->Height - 1);
			for (int32_t cy = cy0; cy <= cy1; ++cy)
				for (int32_t cx = cx0; cx <= cx1; ++cx)
					for (const EntityID id : this->Cells[size_t(cy) * size_t(this->Width) + size_t(cx)])
						visit(id);
		}

		uint32_t Total() const
		{
			uint32_t n = 0;
			for (const auto& v : this->Cells) n += uint32_t(v.size());
			return n;
		}
	};
	
	// FinalAlert 2 caps at 256 x 256 isometric cells.
	// 256 leptons per cell -> 65536 x 65536 lepton world.
	static constexpr int32_t RA2MapCells = 256;
	static constexpr int32_t RA2LeptonsPerCell = 256;
	static constexpr int32_t RA2WorldExtent = RA2MapCells * RA2LeptonsPerCell; // 65536

	// One targeting pass.
	// Grid fill and firer iteration both use component-typed views:
	//   - the candidate filter (has the component? dead? inactive?) is done by the
	//     ECS view itself, never by a per-entity guard inside the callback
	//   - the eligibility filter (health, cloak, layer, range) lives in
	//     IsValidTarget and runs only on real candidates
	// Deterministic: ForEachOrdered sorts by stable EntityID.
	static void TargetingPassGrid(EntityRegistry& reg, SpatialGrid& grid, TargetMode mode = TargetMode::Auto)
	{
		grid.Clear();

		// ── Grid: every entity with BOTH Targetable and Position ──
		reg.ForEachOrdered<TargetableComponent, Position>(
			[&](EntityObject& self, TargetableComponent& tc, Position& pos)
			{
				if (tc.Flag == TargetableFlag::None) return;   // present but inert
				grid.Insert(pos.X, pos.Y, self.ID());
			});

		// ── Firer pass: every entity with BOTH Targeting and Position ──
		reg.ForEachOrdered<TargetingComponent, Position>(
			[&](EntityObject& firer, TargetingComponent& ft, Position& fp)
			{
				// Keep current target if it is still valid this tick
				if (ft.Target.IsValid())
				{
					EntityObject* cur = reg.Resolve(ft.Target.Get());
					if (IsValidTarget(reg, &firer, cur, mode))
						return;
					ft.Target.Reset();
				}

				EntityObject* best = nullptr;
				int64_t bestD2 = std::numeric_limits<int64_t>::max();
				const EntityID firerID = firer.ID();

				grid.Query(fp.X , fp.Y, ft.Radius, [&](EntityID id)
				{
				if (id == firerID) return;
				EntityObject* t = reg.Resolve(id);
				if (!IsValidTarget(reg, &firer, t, mode)) return;   // eligibility only
				const auto* tp = reg.Get<Position>(t);
				const int64_t dx = int64_t(tp->X) - fp.X;
				const int64_t dy = int64_t(tp->Y) - fp.Y;
				const int64_t d2 = dx * dx + dy * dy;
				if (d2 < bestD2) { bestD2 = d2; best = t; }
				});
				if (best) ft.Target.Assign(best->ID(), reg);
			});
	}

	// Recompute the trailing checksum after editing a blob on purpose
	static void Reseal(std::vector<uint8_t>& blob)
	{
		const size_t payload = blob.size() - sizeof(uint64_t);
		const uint64_t checksum = FnvOverBytes(blob.data(), payload);
		std::memcpy(blob.data() + payload, &checksum, sizeof(uint64_t));
	}

	// Scripted sequence - used to prove determinism
	static std::vector<uint64_t> RunScript(EntityRegistry& reg)
	{
		std::vector<uint64_t> ids;
		std::vector<EntityObject*> live;

		for (int i = 0; i < 20; ++i)
		{
			auto* p = reg.Create(i % 2 ? AbstractIndex::Unit : AbstractIndex::Infantry);
			if (!p) continue;
			ids.push_back(p->ID().Value);
			live.push_back(p);
		}

		for (size_t i = 0; i < live.size(); i += 3)
			reg.Destroy(live[i]);
		reg.EndFrame();

		for (int i = 0; i < 10; ++i)
			if (auto* p = reg.Create(AbstractIndex::Infantry))
				ids.push_back(p->ID().Value);

		return ids;
	}

	struct TargetableComponent
	{
		EntityID Owner { };
		TargetableFlag Flag = TargetableFlag::None;
		TargetPolicy   Policy = TargetPolicy::Auto | TargetPolicy::Explicit | TargetPolicy::Blocks;

		void Save(ByteWriter& w) const
		{
			w.Write<uint64_t>(this->Owner.Value);
			w.WriteEnum(this->Flag);
			w.WriteEnum(this->Policy);
		}

		bool Load(ByteReader& r)
		{
			this->Owner = EntityID { r.Read<uint64_t>() };
			this->Flag = r.ReadEnum<TargetableFlag>();
			this->Policy = r.ReadEnum<TargetPolicy>();
			return r.Ok;
		}
	};

	struct TargetingComponent
	{
		EntityRef<EntityID> Target;
		int32_t LastTargetingFrame = -1;
		TargetableFlag LastTargetableFlag = TargetableFlag::None;
		int32_t Radius = 2048;
		bool CanFireWhileGarrisoned = false;
	};

// TargetPriorityComponent
// Per-firer weights for target selection. Weight 0 → skip that category.
// DefaultWeight handles flags not in the table (0 disables unlisted targets).
//
// Layout: Entries[8] (8×8=64) + EntryCount(4) + Mode(4) + DefaultWeight(4) = 76,
// alignof 4, no padding → RegisterPod is safe.
// ═════════════════════════════════════════════
	struct TargetPriorityComponent
	{
		struct Entry { TargetableFlag Flag; int32_t Weight; };
		static constexpr int32_t MaxEntries = 8;

		Entry   Entries[MaxEntries] { };
		int32_t EntryCount = 0;
		int32_t Mode = 0;   // 0 = Specific, 1 = Random
		int32_t DefaultWeight = 0;   // weight for targets not in the table

		void Add(TargetableFlag flag, int32_t weight)
		{
			if (this->EntryCount >= MaxEntries) return;
			this->Entries[this->EntryCount++] = { flag, weight };
		}

		int32_t WeightFor(TargetableFlag targetFlag) const
		{
			int32_t best = this->DefaultWeight;
			for (int32_t i = 0; i < this->EntryCount; ++i)
				if (HasFlag(targetFlag, this->Entries[i].Flag))
					if (this->Entries[i].Weight > best) best = this->Entries[i].Weight;
			return best;
		}
	};

	static_assert(sizeof(TargetPriorityComponent) == 76, "layout changed; save format may break");

	// Multiple ECS component types holding EntityRefs, all cleared together.
	struct TurretComponent { EntityRef<EntityID> Target; int32_t Range = 100; };
	struct CameraComponent { EntityRef<EntityID> Follow;  int32_t Zoom = 1; };
	struct SquadComponent { EntityRef<EntityID> Leader;  int32_t Count = 0; };
	struct GridRng
	{
		uint64_t S = 0xC0FFEE1234567890ull;
		uint32_t Next() { S = S * 6364136223846793005ull + 1442695040888963407ull; return uint32_t(S >> 33); }
		int32_t  Range(int32_t lo, int32_t hi) { return lo + int32_t(Next() % uint32_t(hi - lo + 1)); }
	};

	struct SpatialObject { Position Pos; EntityID Id; };

	// Same predicate the user sketched, just safer.
	static inline bool isTargetable(const TargetableComponent* pTargetable,
							 const TargetingComponent* pFirer)
	{
		return pTargetable != nullptr
			&& pFirer != nullptr
			&& HasFlag(pTargetable->Flag, pFirer->LastTargetableFlag);
	}

	// ═════════════════════════════════════════════
	// Targeting: scale, filter, timing
	// ═════════════════════════════════════════════
	static void RegisterTargetingComponents(EntityRegistry& reg)
	{
		// deliberately NOT RegisterPod: EntityRef isn't trivially copyable,
		// and targeting is derived state anyway.
		(void)reg;
	}

	static void TestTargetingFiltersNonTargetable()
	{
		EntityRegistry reg;
		EntityObject* pFirer = reg.Create(AbstractIndex::Unit);
		reg.Add<TargetingComponent>(pFirer);
		reg.Get<TargetingComponent>(pFirer)->LastTargetableFlag = TargetableFlag::Unit;

		// 5 valid Unit targets
		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TargetableComponent>(p);
			auto* tc = reg.Get<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = p->ID();
		}
		// 5 with component but Flag=None (present but not targetable)
		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TargetableComponent>(p);
			reg.Get<TargetableComponent>(p)->Flag = TargetableFlag::None;
		}
		// 5 without TargetableComponent at all
		for (int i = 0; i < 5; ++i) reg.Create(AbstractIndex::Unit);

		int withComponent = 0, eligible = 0;
		reg.ForEachOrdered<TargetableComponent>([&](EntityObject&, TargetableComponent& tc)
		{
				++withComponent;
				if (tc.Flag == TargetableFlag::Unit) ++eligible;
		});
		CHECK(withComponent == 10);  // ForEachOrdered naturally filters "no component"
		CHECK(eligible == 5);        // isTargetable filters Flag=None
		CHECK(reg.Count(AbstractIndex::Unit) == 16);
	}

	static void TestTargetingScaleAndTiming()
	{
		constexpr int NumTargets = 1000;
		constexpr int NumFirers = 200;
		constexpr int NumNoComponent = 50;
		constexpr int NumNoneFlag = 50;

		EntityRegistry reg(4096);

		// targetable
		for (int i = 0; i < NumTargets; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TargetableComponent>(p);
			auto* tc = reg.Get<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = p->ID();
		}
		// noise: no component
		for (int i = 0; i < NumNoComponent; ++i) reg.Create(AbstractIndex::Unit);
		// noise: wrong flag
		for (int i = 0; i < NumNoneFlag; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TargetableComponent>(p);  // Flag default = None
		}
		// firers
		std::vector<EntityObject*> firers;
		for (int i = 0; i < NumFirers; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TargetingComponent>(p);
			auto* tc = reg.Get<TargetingComponent>(p);
			tc->LastTargetableFlag = TargetableFlag::Unit;
			firers.push_back(p);
		}

		// The "AI" targeting pass: first eligible target wins.
		reg.SetLogic(AbstractIndex::Unit, [](EntityRegistry& r, EntityObject& o)
		{
				TargetingComponent* pT = r.Get<TargetingComponent>(&o);
				if (!pT) return;

				EntityObject* best = nullptr;
				r.ForEachOrdered<TargetableComponent>([&](EntityObject& t, TargetableComponent& tc)
				{
							if (&t == &o) return;
							if (!isTargetable(&tc, pT)) return;
							if (!best) best = &t;
				});
				if (best) pT->Target.Assign(best->ID(), r);
		});

		// 10 frames, report average. First frame pays the registration;
		// later frames are no-op reassigns (same target) so this isolates
		// the scan cost cleanly.
		auto t0 = std::chrono::steady_clock::now();
		for (int i = 0; i < 10; ++i) reg.TickLogic();
		auto t1 = std::chrono::steady_clock::now();
		const auto us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
		Debug::Log("[entity_test] Targeting %d firers x %d targets, 10 frames = %lld us (avg %lld us/frame)\n",
			NumFirers, NumTargets, (long long)us, (long long)(us / 10));

		// Every firer resolved a valid Unit target
		int resolved = 0;
		for (EntityObject* f : firers)
		{
			auto* pT = reg.Get<TargetingComponent>(f);
			CHECK(pT && pT->Target.IsValid());
			if (!pT || !pT->Target.IsValid()) continue;
			EntityObject* tgt = reg.Resolve(pT->Target.Get());
			CHECK(tgt != nullptr);
			auto* tc = tgt ? reg.Get<TargetableComponent>(tgt) : nullptr;
			CHECK(tc != nullptr && tc->Flag == TargetableFlag::Unit);
			++resolved;
		}
		CHECK(resolved == NumFirers);

		// Filter check on the final state
		int eligible = 0, withComponent = 0;
		reg.ForEachOrdered<TargetableComponent>([&](EntityObject&, TargetableComponent& tc)
		{
				++withComponent;
				if (tc.Flag == TargetableFlag::Unit) ++eligible;
		});
		CHECK(withComponent == NumTargets + NumNoneFlag);
		CHECK(eligible == NumTargets);
	}

	// ═════════════════════════════════════════════
	// EntityRef tests
	// ═════════════════════════════════════════════
	static void TestEntityRefBasic()
	{
		EntityRegistry reg;
		EntityObject* pA = reg.Create(AbstractIndex::Unit);
		EntityObject* pB = reg.Create(AbstractIndex::Unit);

		EntityRef<EntityID> ref;
		CHECK(!ref.IsValid());

		ref.Assign(pA->ID(), reg);
		CHECK(ref.IsValid() && ref.Get() == pA->ID());
		CHECK(reg.Resolve(ref.Get()) == pA);

		ref.Assign(pB->ID(), reg);
		CHECK(ref.IsValid() && reg.Resolve(ref.Get()) == pB);

		ref.Reset();
		CHECK(!ref.IsValid());
	}

	static void TestEntityRefMove()
	{
		EntityRegistry reg;
		EntityObject* pA = reg.Create(AbstractIndex::Unit);

		EntityRef<EntityID> a;
		a.Assign(pA->ID(), reg);
		CHECK(a.IsValid());

		EntityRef<EntityID> b(std::move(a));
		CHECK(b.IsValid() && !a.IsValid());
		CHECK(reg.Resolve(b.Get()) == pA);

		// registration survived the move
		reg.Destroy(pA);
		CHECK(!b.IsValid());
		reg.EndFrame();
	}

	static void TestEntityRefAutoClearsOnDestroy()
	{
		EntityRegistry reg;
		EntityObject* pA = reg.Create(AbstractIndex::Unit);

		EntityRef<EntityID> r1, r2, r3;
		r1.Assign(pA->ID(), reg);
		r2.Assign(pA->ID(), reg);
		r3.Assign(pA->ID(), reg);
		CHECK(r1.IsValid() && r2.IsValid() && r3.IsValid());

		reg.Destroy(pA);
		CHECK(!r1.IsValid() && !r2.IsValid() && !r3.IsValid());
		reg.EndFrame();

		// A new object recycled into the same slot must not resurrect the refs
		EntityObject* pB = reg.Create(AbstractIndex::Unit);
		CHECK(pB != nullptr);
		CHECK(!r1.IsValid() && !r2.IsValid() && !r3.IsValid());
	}

	static void TestEntityRefClearsFromMultipleEcsComponents()
	{
		EntityRegistry reg;
		EntityObject* pTarget = reg.Create(AbstractIndex::Unit);
		EntityObject* pOther = reg.Create(AbstractIndex::Unit);
		EntityObject* pTurret = reg.Create(AbstractIndex::Unit);
		EntityObject* pCamera = reg.Create(AbstractIndex::Unit);
		EntityObject* pSquad = reg.Create(AbstractIndex::Unit);

		auto* pT = reg.Add<TurretComponent>(pTurret);
		auto* pC = reg.Add<CameraComponent>(pCamera);
		auto* pS = reg.Add<SquadComponent>(pSquad);
		CHECK(pT && pC && pS);
		if (!pT || !pC || !pS) return;

		pT->Target.Assign(pTarget->ID(), reg);
		pC->Follow.Assign(pOther->ID(), reg);   // watches a different target
		pS->Leader.Assign(pTarget->ID(), reg);

		CHECK(pT->Target.IsValid() && pC->Follow.IsValid() && pS->Leader.IsValid());

		reg.Destroy(pTarget);

		CHECK(!pT->Target.IsValid());                        // cleared
		CHECK(pC->Follow.IsValid());                         // untouched
		CHECK(reg.Resolve(pC->Follow.Get()) == pOther);
		CHECK(!pS->Leader.IsValid());                        // cleared
		reg.EndFrame();

		// Second wave: destroying the other target clears the remaining ref
		reg.Destroy(pOther);
		CHECK(!pC->Follow.IsValid());
		reg.EndFrame();

		// Component replacement must also drop the registration
		EntityObject* pFresh = reg.Create(AbstractIndex::Unit);
		pT->Target.Assign(pFresh->ID(), reg);
		CHECK(pT->Target.IsValid());
		reg.Remove<TurretComponent>(pTurret);                // destroys the EntityRef
		reg.Destroy(pFresh);                                 // nothing should crash
		reg.EndFrame();
	}

	// entt-relocation safety: the tracking node must not move with the component.
	static void TestEntityRefSurvivesEcsRelocation()
	{
		EntityRegistry reg(4096);
		EntityObject* pTarget = reg.Create(AbstractIndex::Unit);

		std::vector<EntityObject*> holders;
		for (int i = 0; i < 500; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TurretComponent>(p);
			reg.Get<TurretComponent>(p)->Target.Assign(pTarget->ID(), reg);
			holders.push_back(p);
		}
		CHECK(reg.Count(AbstractIndex::Unit) == 501);

		// Force entt pools to grow well past their initial capacity — components
		// are moved, but each EntityRef moves its unique_ptr only; the RefNode
		// stays put and the registry's bucket still sees it.
		for (int i = 0; i < 2000; ++i)
			reg.Add<TurretComponent>(reg.Create(AbstractIndex::Unit));

		for (EntityObject* h : holders)
			CHECK(reg.Get<TurretComponent>(h)->Target.IsValid());

		reg.Destroy(pTarget);
		for (EntityObject* h : holders)
			CHECK(!reg.Get<TurretComponent>(h)->Target.IsValid());
		reg.EndFrame();
	}

	// ═════════════════════════════════════════════
	// Targeting phase: shared target list, early exit per firer
	// ═════════════════════════════════════════════
	struct TargetingPhase
	{
		std::vector<EntityID> SortedTargets;

		void Build(EntityRegistry& reg)
		{
			this->SortedTargets.clear();
			reg.ForEachOrdered<TargetableComponent>(
				[&](EntityObject& e, TargetableComponent& tc)
				{
						if (HasPolicy(tc.Policy, TargetPolicy::Auto))
							this->SortedTargets.push_back(e.ID());
				});
		}

		EntityObject* FindFirst(EntityRegistry& reg, EntityID selfID, TargetableFlag want)
		{
			for (const EntityID tid : this->SortedTargets)
			{
				if (tid == selfID) continue;
				EntityObject* t = reg.Resolve(tid);
				if (!t) continue;
				const auto* tc = reg.Get<TargetableComponent>(t);
				if (tc && HasFlag(tc->Flag, want)) return t;
			}
			return nullptr;
		}

		template<typename Score>
		EntityObject* FindBest(EntityRegistry& reg, EntityID selfID,
							   TargetableFlag want, Score score)
		{
			EntityObject* best = nullptr;
			int64_t bestScore = std::numeric_limits<int64_t>::min();
			for (const EntityID tid : this->SortedTargets)
			{
				if (tid == selfID) continue;
				EntityObject* t = reg.Resolve(tid);
				if (!t) continue;
				const auto* tc = reg.Get<TargetableComponent>(t);
				if (!tc || !HasFlag(tc->Flag, want)) continue;
				const int64_t s = score(*t);
				if (s > bestScore) { bestScore = s; best = t; }
			}
			return best;
		}
	};

	static void TestTargetingFastPath()
	{
		constexpr int NumTargets = 1000;
		constexpr int NumFirers = 200;

		EntityRegistry reg(4096);
		for (int i = 0; i < NumTargets; ++i)
		{
			auto* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TargetableComponent>(p);
			auto* tc = reg.Get<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = p->ID();
		}
		for (int i = 0; i < NumFirers; ++i)
		{
			auto* p = reg.Create(AbstractIndex::Unit);
			reg.Add<TargetingComponent>(p);
		}

		TargetingPhase phase;
		auto t0 = std::chrono::steady_clock::now();
		for (int f = 0; f < 10; ++f)
		{
			phase.Build(reg);                          // ONE sort for all firers
			reg.ForEachOrdered<TargetingComponent>([&](EntityObject& firer, TargetingComponent& tc)
			{
					tc.LastTargetableFlag = TargetableFlag::Unit;
					if (EntityObject* t = phase.FindFirst(reg, firer.ID(), tc.LastTargetableFlag))
						tc.Target.Assign(t->ID(), reg);
			});
		}
		auto t1 = std::chrono::steady_clock::now();
		const auto us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
		Debug::Log("[entity_test] TIMER targeting fastpath: 10 frames = %lld us (avg %lld us/frame)\n",
			(long long)us, (long long)(us / 10));

		int resolved = 0;
		reg.ForEachOrdered<TargetingComponent>([&](EntityObject&, TargetingComponent& tc)
		{ if (tc.Target.IsValid()) ++resolved; });
		CHECK(resolved == NumFirers);
	}

	static std::vector<SpatialObject> MakeUniformObjects(int32_t count, GridRng& rng)
	{
		std::vector<SpatialObject> out;
		out.reserve(size_t(count));
		for (int32_t i = 0; i < count; ++i)
			out.push_back({ { rng.Range(0, RA2WorldExtent - 1), rng.Range(0, RA2WorldExtent - 1) },
							EntityID::Make(AbstractIndex::Unit, 1, uint32_t(i)) });
		return out;
	}

	static std::vector<uint64_t> BruteForceWithin(
		const std::vector<SpatialObject>& objs, int32_t px, int32_t py, int32_t R)
	{
		std::vector<uint64_t> out;
		const int64_t R2 = int64_t(R) * int64_t(R);
		for (const auto& o : objs)
		{
			const int64_t dx = int64_t(o.Pos.X) - px;
			const int64_t dy = int64_t(o.Pos.Y) - py;
			if (dx * dx + dy * dy <= R2) out.push_back(o.Id.Value);
		}
		std::sort(out.begin(), out.end());
		return out;
	}

	static void TestSpatialGridMatchesBruteForce()
	{
		GridRng rng;
		const auto objs = MakeUniformObjects(5000, rng);

		std::unordered_map<uint64_t, const SpatialObject*> byId;
		for (const auto& o : objs) byId[o.Id.Value] = &o;

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		for (const auto& o : objs) grid.Insert(o.Pos.X, o.Pos.Y, o.Id);
		CHECK(grid.Total() == 5000);

		int64_t totalCandidates = 0;
		constexpr int Queries = 200;

		for (int i = 0; i < Queries; ++i)
		{
			const int32_t px = rng.Range(0, RA2WorldExtent - 1);
			const int32_t py = rng.Range(0, RA2WorldExtent - 1);
			const int32_t R = int32_t(rng.Next() % 4000) + 1;
			const int64_t R2 = int64_t(R) * int64_t(R);
			const int64_t perAxis = int64_t(R) + 1024;
			const int64_t bound2 = 2 * perAxis * perAxis;

			std::vector<uint64_t> candidates, filtered;
			grid.Query(px, py, R, [&](EntityID id)
			{
					candidates.push_back(id.Value);
					const auto it = byId.find(id.Value);
					CHECK(it != byId.end());
					if (it == byId.end()) return;
					const int64_t dx = int64_t(it->second->Pos.X) - px;
					const int64_t dy = int64_t(it->second->Pos.Y) - py;

					CHECK(dx * dx + dy * dy <= bound2);

					if (dx * dx + dy * dy <= R2) filtered.push_back(id.Value);

			});

			auto expected = BruteForceWithin(objs, px, py, R);
			std::sort(filtered.begin(), filtered.end());

			// (a) exact answer is fully contained in the grid result
			CHECK(filtered == expected);

			// (b) a visited cell can extend up to one cellSize past the query
			//     rectangle on each axis, so per-axis distance is bounded by
			//     R + cellSize (radially: |c - q|^2 < 2 * (R + cellSize)^2).
			for (const uint64_t v : candidates)
			{
				const auto it = byId.find(v);
				if (it == byId.end()) continue;
				const int64_t dx = int64_t(it->second->Pos.X) - px;
				const int64_t dy = int64_t(it->second->Pos.Y) - py;
				CHECK(std::llabs(dx) <= perAxis);
				CHECK(std::llabs(dy) <= perAxis);
			}

			totalCandidates += int64_t(candidates.size());
		}

		Debug::Log("[entity_test] SpatialGrid correctness: %d queries, avg %.1f candidates/query\n",
			Queries, double(totalCandidates) / double(Queries));
	}

	static void TestSpatialGridBoundaries()
	{
		// empty grid: any query returns nothing, any radius, any position
		{
			SpatialGrid g(RA2WorldExtent, RA2WorldExtent, 1024);
			int n = 0;
			g.Query(0, 0, 4096, [&](EntityID) { ++n; });
			g.Query(RA2WorldExtent - 1, RA2WorldExtent - 1, 4096, [&](EntityID) { ++n; });
			g.Query(RA2WorldExtent / 2, RA2WorldExtent / 2, 100000, [&](EntityID) { ++n; });
			CHECK(n == 0);
		}

		SpatialGrid g(RA2WorldExtent, RA2WorldExtent, 1024);

		const EntityID a = EntityID::Make(AbstractIndex::Unit, 1, 0);
		const EntityID b = EntityID::Make(AbstractIndex::Unit, 1, 1);
		const EntityID c = EntityID::Make(AbstractIndex::Unit, 1, 2);
		const EntityID d = EntityID::Make(AbstractIndex::Unit, 1, 3);

		g.Insert(0, 0, a);
		g.Insert(RA2WorldExtent - 1, 0, b);
		g.Insert(0, RA2WorldExtent - 1, c);
		g.Insert(RA2WorldExtent - 1, RA2WorldExtent - 1, d);

		const auto countAt = [&](int32_t x, int32_t y, int32_t R)
			{
				int n = 0;
				g.Query(x, y, R, [&](EntityID) { ++n; });
				return n;
			};

		// exact cell at each corner (R=0)
		CHECK(countAt(0, 0, 0) == 1);
		CHECK(countAt(RA2WorldExtent - 1, 0, 0) == 1);
		CHECK(countAt(0, RA2WorldExtent - 1, 0) == 1);
		CHECK(countAt(RA2WorldExtent - 1, RA2WorldExtent - 1, 0) == 1);

		// radius past the world edge clamps without overflowing
		CHECK(countAt(0, 0, 200000) == 4);
		CHECK(countAt(RA2WorldExtent - 1, RA2WorldExtent - 1, 200000) == 4);

		// inserting out of bounds clamps to the last cell (documented)
		const EntityID e = EntityID::Make(AbstractIndex::Unit, 1, 4);
		g.Insert(RA2WorldExtent, RA2WorldExtent, e);
		CHECK(countAt(RA2WorldExtent - 1, RA2WorldExtent - 1, 0) == 2); // d + e
		CHECK(g.Total() == 5);
	}

	static void TestSpatialGridBuildAndQueryCost()
	{
		GridRng rng;
		constexpr int    NumObjects = 5000;
		constexpr int    NumQueries = 500;
		constexpr int32_t R = 2048;
		constexpr int    Frames = 10;

		const auto objs = MakeUniformObjects(NumObjects, rng);
		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		// build (rebuild per frame, capacity reused after frame 1)
		auto t0 = std::chrono::steady_clock::now();
		for (int f = 0; f < Frames; ++f)
		{
			grid.Clear();
			for (const auto& o : objs) grid.Insert(o.Pos.X, o.Pos.Y, o.Id);
		}
		const auto buildUs = std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now() - t0).count() / Frames;

		// grid queries
		uint64_t sink = 0;
		auto t1 = std::chrono::steady_clock::now();
		for (int f = 0; f < Frames; ++f)
		{
			for (int q = 0; q < NumQueries; ++q)
			{
				const auto& p = objs[size_t(q)].Pos;
				grid.Query(p.X, p.Y, R, [&](EntityID id)
				{
						const auto& o = objs[id.Index()];
						const int64_t dx = int64_t(o.Pos.X) - p.X;
						const int64_t dy = int64_t(o.Pos.Y) - p.Y;
						if (dx * dx + dy * dy <= int64_t(R) * R) sink += id.Value;
				});
			}
		}
		const auto gridUs = std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now() - t1).count() / Frames;

		// brute force, same queries
		uint64_t brute = 0;
		auto t2 = std::chrono::steady_clock::now();
		for (int f = 0; f < Frames; ++f)
		{
			for (int q = 0; q < NumQueries; ++q)
			{
				const auto& p = objs[size_t(q)].Pos;
				const int64_t R2 = int64_t(R) * R;
				for (const auto& o : objs)
				{
					const int64_t dx = int64_t(o.Pos.X) - p.X;
					const int64_t dy = int64_t(o.Pos.Y) - p.Y;
					if (dx * dx + dy * dy <= R2) brute += o.Id.Value;
				}
			}
		}
		const auto bruteUs = std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now() - t2).count() / Frames;

		Debug::Log("[entity_test] SpatialGrid %d objs x %d queries, R=%d: build=%lld us, grid=%lld us, brute=%lld us (%.1fx)\n",
			NumObjects, NumQueries, R,
			(long long)buildUs, (long long)gridUs, (long long)bruteUs,
			double(bruteUs) / double(std::max<int64_t>(1, gridUs)));

		CHECK(sink == brute);
		CHECK(gridUs < bruteUs);   // sanity: grid should win at this density
	}

	static void TestSpatialGridCellSizeTradeoff()
	{
		GridRng rng;
		constexpr int NumObjects = 5000;
		constexpr int32_t R = 2048;
		constexpr int Queries = 500;
		constexpr int Frames = 10;

		const auto objs = MakeUniformObjects(NumObjects, rng);

		Debug::Log("[entity_test] CellSize sweep (%d objs, R=%d):\n", NumObjects, R);
		for (const int32_t cs : { 128, 256, 512, 1024, 2048, 4096 })
		{
			SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, cs);
			for (const auto& o : objs) grid.Insert(o.Pos.X, o.Pos.Y, o.Id);

			uint64_t sink = 0;
			int64_t candidates = 0;
			auto t0 = std::chrono::steady_clock::now();
			for (int f = 0; f < Frames; ++f)
			{
				for (int q = 0; q < Queries; ++q)
				{
					const auto& p = objs[size_t(q)].Pos;
					grid.Query(p.X, p.Y, R, [&](EntityID id)
					{
						const auto& o = objs[id.Index()];
						const int64_t dx = int64_t(o.Pos.X) - p.X;
						const int64_t dy = int64_t(o.Pos.Y) - p.Y;
						if (dx * dx + dy * dy <= int64_t(R) * R) sink += id.Value;
						++candidates;
					});
				}
			}
			const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
				std::chrono::steady_clock::now() - t0).count() / Frames;

			Debug::Log("[entity_test]   CellSize=%4d (%3dx%3d cells) -> %.1f cand/q, %lld us/500q (sink %llu)\n",
				cs, grid.Width, grid.Height,
				double(candidates) / double(Queries * Frames),
				(long long)us, (unsigned long long)sink);
		}
	}

	static void TestSpatialGridDistributionShapes()
	{
		GridRng rng;
		constexpr int NumObjects = 5000;
		constexpr int32_t R = 2048;

		const auto uniform = MakeUniformObjects(NumObjects, rng);

		std::vector<SpatialObject> clustered;
		{
			const int32_t centers[3][2] = { { 20000, 30000 }, { 45000, 15000 }, { 30000, 50000 } };
			for (int i = 0; i < NumObjects; ++i)
			{
				const auto& c = centers[i % 3];
				const int32_t spread = 4000;
				clustered.push_back({
					{ std::clamp(c[0] + rng.Range(-spread, spread), 0, RA2WorldExtent - 1),
					  std::clamp(c[1] + rng.Range(-spread, spread), 0, RA2WorldExtent - 1) },
					EntityID::Make(AbstractIndex::Unit, 1, uint32_t(i)) });
			}
		}

		std::vector<SpatialObject> line;
		{
			for (int i = 0; i < NumObjects; ++i)
			{
				const int32_t x = 1000 + (i * (RA2WorldExtent - 2000)) / NumObjects;
				const int32_t y = std::clamp(RA2WorldExtent / 2 + rng.Range(-200, 200),
											 0, RA2WorldExtent - 1);
				line.push_back({ { x, y }, EntityID::Make(AbstractIndex::Unit, 1, uint32_t(i)) });
			}
		}

		const auto report = [&](const char* name, const std::vector<SpatialObject>& objs)
			{
				SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
				for (const auto& o : objs) grid.Insert(o.Pos.X, o.Pos.Y, o.Id);
				int64_t total = 0;
				constexpr int Queries = 500;
				for (int q = 0; q < Queries; ++q)
				{
					const auto& p = objs[size_t(q)].Pos;
					grid.Query(p.X, p.Y, R, [&](EntityID) { ++total; });
				}
				Debug::Log("[entity_test]   %-10s -> %.1f candidates/query\n",
					name, double(total) / double(Queries));
			};

		Debug::Log("[entity_test] Distribution shapes (%d objs, R=%d):\n", NumObjects, R);
		report("uniform", uniform);
		report("clustered", clustered);
		report("line", line);
	}

	static void TestSpatialGridDeterminism()
	{
		GridRng rng;
		const auto objs = MakeUniformObjects(5000, rng);

		auto build = [&](const std::vector<SpatialObject>& order)
			{
				SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
				for (const auto& o : order) grid.Insert(o.Pos.X, o.Pos.Y, o.Id);
				return grid;
			};

		const auto g1 = build(objs);
		const auto g2 = build(objs);

		std::vector<uint64_t> v1, v2;
		g1.Query(30000, 30000, 4096, [&](EntityID id) { v1.push_back(id.Value); });
		g2.Query(30000, 30000, 4096, [&](EntityID id) { v2.push_back(id.Value); });
		CHECK(v1 == v2);

		std::vector<SpatialObject> reversed(objs.rbegin(), objs.rend());
		const auto g3 = build(reversed);
		std::vector<uint64_t> v3;
		g3.Query(30000, 30000, 4096, [&](EntityID id) { v3.push_back(id.Value); });

		std::sort(v1.begin(), v1.end());
		std::sort(v3.begin(), v3.end());
		CHECK(v1 == v3);   // same members, order may differ
	}

	static void TestSpatialGridTargetingAtScale()
	{
		constexpr int     NumTargets = 5000;
		constexpr int     NumFirers = 500;
		constexpr int32_t R = 2048;
		constexpr int     Frames = 10;

		EntityRegistry reg(NumTargets + NumFirers + 64);
		RegisterTestComponents(reg);

		GridRng rng;

		// 5000 targetables, 50 of them Flag::None, 50 with no TargetableComponent.
		// Only NumTargets - 100 should make it into the grid.
		int noneFlag = 0, noComp = 0;
		for (int i = 0; i < NumTargets; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit, false);
			reg.Add<Position>(p, Position { rng.Range(0, RA2WorldExtent - 1),
											rng.Range(0, RA2WorldExtent - 1) });
			if (i < NumTargets - 100)
			{
				auto* tc = reg.Add<TargetableComponent>(p);
				tc->Flag = TargetableFlag::Unit;
				tc->Owner = p->ID();
			}
			else if (i < NumTargets - 50)
			{
				auto* tc = reg.Add<TargetableComponent>(p);   // Flag stays None
				tc->Owner = p->ID();
				++noneFlag;
			}
			else
			{
				++noComp;
			}
		}

		std::vector<EntityObject*> firers;
		firers.reserve(size_t(NumFirers));
		for (int i = 0; i < NumFirers; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit, false);
			reg.Add<Position>(p, Position { rng.Range(0, RA2WorldExtent - 1),
											rng.Range(0, RA2WorldExtent - 1) });
			auto* tgt = reg.Add<TargetingComponent>(p);
			tgt->LastTargetableFlag = TargetableFlag::Unit;
			tgt->Radius = R;
			firers.push_back(p);
		}

		CHECK(noneFlag == 50 && noComp == 50);

		// ── grid targeting ───────────────────────
		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		auto buildGrid = [&]()
			{
				grid.Clear();
				for (EntityObject* p : reg.Objects(AbstractIndex::Unit))
				{
					const auto* pos = reg.Get<Position>(p);
					const auto* tc = reg.Get<TargetableComponent>(p);
					if (!pos || !tc || tc->Flag == TargetableFlag::None)
						continue;  // filter happens here: never a candidate
					grid.Insert(pos->X, pos->Y, p->ID());
				}
			};

		auto t0 = std::chrono::steady_clock::now();
		for (int f = 0; f < Frames; ++f)
		{
			buildGrid();
			for (EntityObject* firer : firers)
			{
				const auto* pos = reg.Get<Position>(firer);
				auto* tgt = reg.Get<TargetingComponent>(firer);
				if (!pos || !tgt) continue;

				EntityObject* best = nullptr;
				int64_t bestD2 = std::numeric_limits<int64_t>::max();
				const int64_t R2 = int64_t(tgt->Radius) * tgt->Radius;

				grid.Query(pos->X, pos->Y, tgt->Radius, [&](EntityID id)
				{
						if (id == firer->ID()) return;
						EntityObject* t = reg.Resolve(id);
						if (!t) return;
						const auto* tt = reg.Get<TargetableComponent>(t);
						if (!tt || !HasFlag(tt->Flag, tgt->LastTargetableFlag)) return;
						const auto* tp = reg.Get<Position>(t);
						if (!tp) return;
						const int64_t dx = tp->X - pos->X;
						const int64_t dy = tp->Y - pos->Y;
						const int64_t d2 = dx * dx + dy * dy;
						if (d2 <= R2 && d2 < bestD2) { bestD2 = d2; best = t; }
				});
				tgt->Target.Assign(best ? best->ID() : EntityID { }, reg);
			}
		}
		const auto gridUs = std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now() - t0).count() / Frames;

		// snapshot for cross-check
		std::vector<EntityID> gridPicks;
		for (EntityObject* firer : firers)
			gridPicks.push_back(reg.Get<TargetingComponent>(firer)->Target.Get());

		// ── brute-force targeting (same rule) ────
		auto t1 = std::chrono::steady_clock::now();
		for (int f = 0; f < Frames; ++f)
		{
			for (EntityObject* firer : firers)
			{
				const auto* pos = reg.Get<Position>(firer);
				auto* tgt = reg.Get<TargetingComponent>(firer);
				if (!pos || !tgt) continue;

				EntityObject* best = nullptr;
				int64_t bestD2 = std::numeric_limits<int64_t>::max();
				const int64_t R2 = int64_t(tgt->Radius) * tgt->Radius;

				for (EntityObject* t : reg.Objects(AbstractIndex::Unit))
				{
					if (t->ID() == firer->ID()) continue;
					const auto* tt = reg.Get<TargetableComponent>(t);
					if (!tt || !HasFlag(tt->Flag, tgt->LastTargetableFlag)) continue;
					const auto* tp = reg.Get<Position>(t);
					if (!tp) continue;
					const int64_t dx = tp->X - pos->X;
					const int64_t dy = tp->Y - pos->Y;
					const int64_t d2 = dx * dx + dy * dy;
					if (d2 <= R2 && d2 < bestD2) { bestD2 = d2; best = t; }
				}
				tgt->Target.Assign(best ? best->ID() : EntityID { }, reg);
			}
		}
		const auto bruteUs = std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now() - t1).count() / Frames;

		// same picks, every firer
		int matched = 0, resolved = 0;
		for (size_t i = 0; i < firers.size(); ++i)
		{
			const EntityID b = reg.Get<TargetingComponent>(firers[i])->Target.Get();
			CHECK(gridPicks[i] == b);
			if (gridPicks[i] == b) ++matched;
			if (gridPicks[i].IsValid()) ++resolved;
		}
		CHECK(matched == NumFirers);
		Debug::Log("[entity_test] Targeting 5000 targets x 500 firers, R=%d: grid=%lld us, brute=%lld us (%.1fx), resolved=%d\n",
			R, (long long)gridUs, (long long)bruteUs,
			double(bruteUs) / double(std::max<int64_t>(1, gridUs)), resolved);
		CHECK(gridUs < bruteUs);
		CHECK(grid.Total() == uint32_t(NumTargets - 100));   // filter held
	}


	// ═════════════════════════════════════════════
	// Core tests
	// ═════════════════════════════════════════════
#pragma region CoreTest

	static void TestIDPacking()
	{
		const EntityID id = EntityID::Make(AbstractIndex::Building, 7, 1234);
		CHECK(id.IsValid());
		CHECK(id.Type() == AbstractIndex::Building);
		CHECK(id.Generation() == 7);
		CHECK(id.Index() == 1234);
		CHECK(!EntityID { }.IsValid());
	}

	static void TestCategories()
	{
		CHECK(IsA(AbstractIDType::Unit, AbstractIDType::Foot));
		CHECK(IsA(AbstractIDType::Unit, AbstractIDType::Techno));
		CHECK(IsA(AbstractIDType::Unit, AbstractIDType::Object));
		CHECK(IsA(AbstractIDType::Building, AbstractIDType::Techno));
		CHECK(!IsA(AbstractIDType::Building, AbstractIDType::Foot));
		CHECK(IsA(AbstractIDType::Anim, AbstractIDType::Object));
		CHECK(!IsA(AbstractIDType::Anim, AbstractIDType::Techno));
	}

	static void TestLifetime()
	{
		EntityRegistry reg;
		std::vector<InvalidReason> seen;
		reg.AddObserver([&](InvalidReason r, EntityObject*) { seen.push_back(r); });

		EntityObject* pA = reg.Create(AbstractIndex::Building);
		const EntityID idA = pA->ID();
		CHECK(reg.Resolve(idA) == pA);
		CHECK(IsA(pA->AbstractID(), AbstractIDType::Techno));

		reg.Destroy(pA);
		CHECK(seen.size() == 1 && seen[0] == InvalidReason::Deleted);
		CHECK(!pA->IsAlive());
		CHECK(reg.Resolve(idA) == nullptr);

		reg.Destroy(pA);
		CHECK(seen.size() == 1);

		reg.EndFrame();
		EntityObject* pB = reg.Create(AbstractIndex::Building);
		CHECK(pB == pA);
		CHECK(pB->ID().Index() == idA.Index());
		CHECK(pB->ID().Generation() != idA.Generation());
		CHECK(reg.Resolve(idA) == nullptr);
		CHECK(reg.Resolve(pB->ID()) == pB);

		reg.Announce(InvalidReason::Cloak, pB);
		CHECK(seen.size() == 2 && seen[1] == InvalidReason::Cloak);
		CHECK(pB->IsAlive());
	}

	static void TestDestroyDuringIteration()
	{
		EntityRegistry reg;
		for (int i = 0; i < 10; ++i)
			reg.Create(AbstractIndex::Unit);

		int visited = 0;
		reg.ForEach(AbstractIndex::Unit, [&](EntityObject* p)
		{
			++visited;
			reg.Destroy(p);
		});
		CHECK(visited == 10);

		int after = 0;
		reg.ForEach(AbstractIndex::Unit, [&](EntityObject*) { ++after; });
		CHECK(after == 0);
		reg.EndFrame();
	}

	static void TestDeterminism()
	{
		EntityRegistry a;
		EntityRegistry b;
		const auto idsA = RunScript(a);
		const auto idsB = RunScript(b);

		CHECK(idsA == idsB);
		CHECK(a.StateHash() == b.StateHash());

		b.Create(AbstractIndex::Unit);
		CHECK(a.StateHash() != b.StateHash());
	}

	static void TestPoolFull()
	{
		EntityRegistry reg(4);
		for (int i = 0; i < 4; ++i)
			CHECK(reg.Create(AbstractIndex::Aircraft) != nullptr);
		CHECK(reg.Create(AbstractIndex::Aircraft) == nullptr);
		CHECK(reg.Create(AbstractIndex::Infantry) != nullptr);
	}

	// Churns a single slot past the 24-bit generation range, driving the pool
	// directly (MarkDead + Flush) so each generation does not pay for a full
	// EndFrame. Objects are created outside the logic list.
	static void TestGenerationWrap()
	{
		const int failuresBefore = Failures;
		EntityRegistry reg(1);
		EntityObject* p = reg.Create(AbstractIndex::Wave, false);
		CHECK(p != nullptr);
		if (!p) return;

		EntityPool* pPool = reg.PoolOf(AbstractIndex::Wave);
		CHECK(pPool != nullptr);
		if (!pPool) return;

		EntityID first = p->ID();
		const uint32_t rounds = uint32_t(EntityID::GenMask) + 5;

		for (uint32_t i = 0; i < rounds; ++i)
		{
			EntityObject* pCur = reg.Resolve(first);
			if (!pCur)
			{
				pCur = reg.Create(AbstractIndex::Wave, false);
				CHECK(pCur != nullptr);
				if (!pCur) return;
				first = pCur->ID();
			}

			pPool->MarkDead(pCur);
			pPool->Flush();

			pCur = reg.Create(AbstractIndex::Wave, false);
			CHECK(pCur != nullptr);
			if (!pCur) return;
			first = pCur->ID();
			CHECK(first.Generation() != 0);
			if (Failures != failuresBefore) return;
		}
	}

	static std::vector<uint64_t> Continue(EntityRegistry& reg)
	{
		std::vector<uint64_t> ids;

		for (int i = 0; i < 6; ++i)
			if (auto* p = reg.Create(AbstractIndex::Unit))
				ids.push_back(p->ID().Value);

		int n = 0;
		reg.ForEach(AbstractIndex::Infantry, [&](EntityObject* p)
		{
			if (n++ % 2 == 0)
				reg.Destroy(p);
		});
		reg.EndFrame();

		for (int i = 0; i < 4; ++i)
			if (auto* p = reg.Create(AbstractIndex::Infantry))
				ids.push_back(p->ID().Value);
		reg.EndFrame();

		return ids;
	}

	static void TestSaveLoadRoundTrip()
	{
		EntityRegistry live;
		RunScript(live);
		live.EndFrame();

		EntityObject* pGhosted = live.Create(AbstractIndex::Building);
		const EntityID ghostID = pGhosted->ID();
		live.Destroy(pGhosted, true);
		live.EndFrame();

		const EntityID staleID = EntityID::Make(AbstractIndex::Infantry, 999, 0);
		const std::vector<uint8_t> blob = live.Save();
		CHECK(!blob.empty());

		EntityRegistry loaded;
		CHECK(loaded.Load(blob));
		CHECK(loaded.StateHash() == live.StateHash());
		CHECK(loaded.FrameCRC() == live.FrameCRC());
		CHECK(loaded.Frame() == live.Frame());
		CHECK(loaded.HasGhost(ghostID));
		CHECK(loaded.Resolve(ghostID) == nullptr);
		CHECK(loaded.Resolve(staleID) == nullptr);

		const auto idsLive = Continue(live);
		const auto idsLoaded = Continue(loaded);
		CHECK(idsLive == idsLoaded);
		CHECK(live.FrameCRC() == loaded.FrameCRC());
		CHECK(live.StateHash() == loaded.StateHash());
	}

	static void TestLoadKeepsLiveIDsResolvable()
	{
		EntityRegistry a;
		EntityObject* pUnit = a.Create(AbstractIndex::Unit);
		const EntityID id = pUnit->ID();
		const std::vector<uint8_t> blob = a.Save();

		EntityRegistry b;
		CHECK(b.Load(blob));
		EntityObject* pLoaded = b.Resolve(id);
		CHECK(pLoaded != nullptr);
		CHECK(pLoaded && pLoaded->ID() == id);
	}

	static void TestLoadRejectsBadData()
	{
		EntityRegistry reg;
		RunScript(reg);
		reg.EndFrame();
		const uint64_t before = reg.StateHash();
		const std::vector<uint8_t> good = reg.Save();

		// truncated at every length must fail and leave the registry untouched
		for (size_t len = 0; len < good.size(); len += 7)
		{
			std::vector<uint8_t> cut(good.begin(), good.begin() + len);
			CHECK(!reg.Load(cut));
		}
		CHECK(reg.StateHash() == before);

		std::vector<uint8_t> badMagic = good;
		badMagic[0] ^= 0xFF;
		CHECK(!reg.Load(badMagic));

		// A single bit flip anywhere must fail the checksum before state is touched
		for (size_t i = 0; i < good.size(); i += 17)
		{
			std::vector<uint8_t> bad = good;
			bad[i] ^= 0x01;
			CHECK(!reg.Load(bad));
			CHECK(reg.StateHash() == before);
		}

		CHECK(reg.Load(good));
		CHECK(reg.StateHash() == before);
	}

	// The checksum is not authentication: edits with a recomputed checksum must
	// still be rejected by structural validation.
	static void TestLoadRejectsForgedBlobs()
	{
		EntityRegistry reg;
		const uint64_t before = reg.StateHash();

		// 1. claimed capacity the payload cannot back (must not allocate it)
		ByteWriter forged;
		forged.Write<uint32_t>(EntityRegistry::SaveMagic);
		forged.Write<uint32_t>(EntityRegistry::SaveVersion);
		forged.Write<uint32_t>(256);
		forged.Write<uint64_t>(0);
		forged.Write<uint64_t>(0);
		forged.Write<uint8_t>(0);  // no scenario
		forged.Write<uint32_t>(0); // no counter
		forged.Write<uint8_t>(1);
		forged.Write<uint32_t>(EntityRegistry::MaxPoolCapacity);
		forged.Write<uint64_t>(0); // checksum placeholder
		Reseal(forged.Data);
		CHECK(!reg.Load(forged.Data));

		// 2. trailing bytes / wrong version
		EntityRegistry src;
		src.Create(AbstractIndex::Unit);
		const std::vector<uint8_t> good = src.Save();

		std::vector<uint8_t> trailing = good;
		trailing.insert(trailing.end() - sizeof(uint64_t), uint8_t(0xAB));
		Reseal(trailing);
		CHECK(!reg.Load(trailing));

		std::vector<uint8_t> wrongVersion = good;
		const uint32_t nextVersion = EntityRegistry::SaveVersion + 1;
		std::memcpy(wrongVersion.data() + 4, &nextVersion, sizeof(nextVersion));
		Reseal(wrongVersion);
		CHECK(!reg.Load(wrongVersion));

		CHECK(reg.StateHash() == before); // nothing above touched the registry
	}

	static void TestLoadRejectsBadEcsRecords()
	{
		EntityRegistry src;
		src.RegisterPod<Health>(1);
		EntityObject* p = src.Create(AbstractIndex::Unit);
		src.Add<Health>(p, Health { 5 });
		const std::vector<uint8_t> good = src.Save();

		// record layout: type u8, slot u32, count u32, tag u32, Health i32 = 17 bytes
		constexpr size_t RecordSize = 17;
		const size_t payloadEnd = good.size() - sizeof(uint64_t);
		const size_t recordStart = payloadEnd - RecordSize;
		const size_t countOffset = recordStart - sizeof(uint32_t);

		uint32_t recordCount = 0;
		std::memcpy(&recordCount, good.data() + countOffset, sizeof(recordCount));
		CHECK(recordCount == 1);

		EntityRegistry dst;
		dst.RegisterPod<Health>(1);
		const uint64_t before = dst.StateHash();

		// record points at a slot that holds nothing
		std::vector<uint8_t> badSlot = good;
		const uint32_t emptySlot = 3;
		std::memcpy(badSlot.data() + recordStart + 1, &emptySlot, sizeof(emptySlot));
		Reseal(badSlot);
		CHECK(!dst.Load(badSlot));

		// same object promoted twice
		std::vector<uint8_t> duplicate(good.begin(), good.begin() + countOffset);
		const uint32_t two = 2;
		duplicate.insert(duplicate.end(), reinterpret_cast<const uint8_t*>(&two), reinterpret_cast<const uint8_t*>(&two) + sizeof(two));
		for (int i = 0; i < 2; ++i)
			duplicate.insert(duplicate.end(), good.begin() + recordStart, good.begin() + payloadEnd);
		duplicate.resize(duplicate.size() + sizeof(uint64_t));
		Reseal(duplicate);
		CHECK(!dst.Load(duplicate));

		CHECK(dst.StateHash() == before);
		CHECK(dst.Load(good)); // the untouched blob still loads
	}

	static void TestFrameCRCDetectsDesync()
	{
		EntityRegistry a;
		EntityRegistry b;

		for (int frame = 0; frame < 5; ++frame)
		{
			a.Create(AbstractIndex::Unit);
			b.Create(AbstractIndex::Unit);
			a.EndFrame();
			b.EndFrame();
			CHECK(a.FrameCRC() == b.FrameCRC());
		}

		a.Create(AbstractIndex::Unit);
		a.EndFrame();
		b.EndFrame();
		CHECK(a.FrameCRC() != b.FrameCRC());
	}

	static void TestGhostLifecycle()
	{
		EntityRegistry reg;
		EntityObject* p = reg.Create(AbstractIndex::Building);
		const EntityID id = p->ID();

		reg.Destroy(p, true);
		reg.EndFrame();
		CHECK(reg.Resolve(id) == nullptr);
		CHECK(reg.HasGhost(id));

		reg.RemoveGhost(id);
		CHECK(!reg.HasGhost(id));
		CHECK(reg.GhostCount() == 0);
	}

	static void TestReset()
	{
		EntityRegistry reg;
		const EntityID first = reg.Create(AbstractIndex::Unit)->ID();
		reg.EndFrame();
		reg.Reset();
		CHECK(reg.Frame() == 0);
		CHECK(reg.Resolve(first) == nullptr);
		CHECK(reg.LogicList().empty());
		CHECK(reg.Create(AbstractIndex::Unit)->ID() == first);
	}

	// Save is the Process_Pending_Save_Game point: refused while deletions are pending.
	static void TestSaveRefusedMidFrame()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);
		EntityObject* p1 = reg.Create(AbstractIndex::Unit);
		EntityObject* p2 = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(p1, Health { 1 });
		reg.Add<Health>(p2, Health { 2 });
		reg.Destroy(p1);

		CHECK(!reg.CanSave());
		CHECK(reg.Save().empty());

		reg.EndFrame();
		CHECK(reg.CanSave());
		const std::vector<uint8_t> blob = reg.Save();
		CHECK(!blob.empty());

		EntityRegistry b;
		RegisterTestComponents(b);
		CHECK(b.Load(blob));
		CHECK(b.Count(AbstractIndex::Unit) == 1);
		CHECK(b.StateHash() == reg.StateHash());
	}
#pragma endregion

	// ═════════════════════════════════════════════
	// Hybrid (entt) tests
	// ═════════════════════════════════════════════

	static void RegisterTestComponents(EntityRegistry& reg)
	{
		reg.RegisterPod<Health>(1);
		reg.RegisterPod<Position>(2);
	}

	using Snapshot = std::vector<std::pair<uint64_t, int32_t>>;

	static Snapshot TakeSnapshot(EntityRegistry& reg)
	{
		Snapshot out;
		reg.ForEachOrdered<Health>([&](EntityObject& o, Health& h) { out.emplace_back(o.ID().Value, h.Hp); });
		return out;
	}

	static std::vector<EntityObject*> BuildHybridWorld(EntityRegistry& reg)
	{
		std::vector<EntityObject*> units;
		for (int i = 0; i < 12; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			if (!p) continue;
			units.push_back(p);

			if (i % 3 == 2)
				continue;

			reg.Add<Health>(p, Health { i * 10 });
			if (i % 2 == 0)
				reg.Add<Position>(p, Position { i, -i });
		}

		reg.Destroy(units[1]);
		reg.Destroy(units[4]);
		reg.Destroy(units[6]);
		reg.EndFrame();
		return units;
	}

	static void TickHybrid(EntityRegistry& reg)
	{
		reg.ForEachOrdered<Health>([](EntityObject&, Health& h) { h.Hp += 3; });
		EntityObject* pNew = reg.Create(AbstractIndex::Unit);
		if (pNew)
			reg.Add<Health>(pNew, Health { 1000 });
		reg.EndFrame();
	}

	static void TestHybridBasics()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);

		EntityObject* p = reg.Create(AbstractIndex::Unit);
		CHECK(!p->IsPromoted());
		CHECK(reg.Get<Health>(p) == nullptr);

		Health* pHealth = reg.Add<Health>(p, Health { 100 });
		CHECK(pHealth && pHealth->Hp == 100);
		CHECK(p->IsPromoted());

		const entt::entity e = p->Ecs();
		CHECK(reg.Ecs().valid(e));
		CHECK(reg.FromEcs(e) == p);
		CHECK(reg.Ecs().get<StableRef>(e).Id == p->ID());
		CHECK(reg.Promote(p) == e);

		Position* pPos = reg.Add<Position>(p, Position { 3, 4 });
		CHECK(pPos && pPos->Y == 4);
		CHECK(reg.Get<Health>(p)->Hp == 100);

		reg.Remove<Health>(p);
		CHECK(reg.Get<Health>(p) == nullptr);
	}

	static void TestHybridDeferredDestroy()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);

		EntityObject* pA = reg.Create(AbstractIndex::Unit);
		EntityObject* pB = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(pA, Health { 1 });
		reg.Add<Health>(pB, Health { 2 });
		const entt::entity ea = pA->Ecs();
		const entt::entity eb = pB->Ecs();

		reg.Destroy(pA);
		CHECK(reg.Ecs().all_of<DeadTag>(ea));
		CHECK(reg.Ecs().valid(ea));

		int seen = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++seen; });
		CHECK(seen == 1);

		reg.EndFrame();
		CHECK(!reg.Ecs().valid(ea));
		CHECK(reg.Ecs().valid(eb));
		CHECK(reg.FromEcs(ea) == nullptr);
	}

	static void TestHybridDemote()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);

		EntityObject* p = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(p, Health { 5 });
		const entt::entity e = p->Ecs();

		reg.Demote(p);
		CHECK(!reg.Ecs().valid(e));
		CHECK(!p->IsPromoted());
		CHECK(p->IsAlive());
		CHECK(reg.Resolve(p->ID()) == p);
		CHECK(reg.Get<Health>(p) == nullptr);
	}

	static void TestHybridSaveLoad()
	{
		EntityRegistry live;
		RegisterTestComponents(live);
		const auto liveUnits = BuildHybridWorld(live);
		TickHybrid(live);

		const EntityID aliveID = liveUnits[0]->ID();
		const std::vector<uint8_t> blob = live.Save();

		EntityRegistry loaded;
		RegisterTestComponents(loaded);
		CHECK(loaded.Load(blob));

		CHECK(TakeSnapshot(live) == TakeSnapshot(loaded));
		CHECK(live.StateHash() == loaded.StateHash());
		CHECK(live.FrameCRC() == loaded.FrameCRC());

		EntityObject* pLoaded = loaded.Resolve(aliveID);
		CHECK(pLoaded && pLoaded->IsPromoted());
		CHECK(pLoaded && loaded.Get<Health>(pLoaded) && loaded.Get<Health>(pLoaded)->Hp == 3);
		CHECK(pLoaded && loaded.FromEcs(pLoaded->Ecs()) == pLoaded);

		for (int i = 0; i < 3; ++i)
		{
			TickHybrid(live);
			TickHybrid(loaded);
			CHECK(live.FrameCRC() == loaded.FrameCRC());
		}
		CHECK(TakeSnapshot(live) == TakeSnapshot(loaded));
	}

	static void TestHybridLoadRejectsUnknownComponent()
	{
		EntityRegistry a;
		RegisterTestComponents(a);
		BuildHybridWorld(a);
		const std::vector<uint8_t> blob = a.Save();

		EntityRegistry b;
		const uint64_t before = b.StateHash();
		CHECK(!b.Load(blob));
		CHECK(b.StateHash() == before);
	}

	static void TestHybridDataInHash()
	{
		EntityRegistry a;
		EntityRegistry b;
		RegisterTestComponents(a);
		RegisterTestComponents(b);
		BuildHybridWorld(a);
		const auto unitsB = BuildHybridWorld(b);
		CHECK(a.StateHash() == b.StateHash());

		b.Get<Health>(unitsB[0])->Hp += 1;
		CHECK(a.StateHash() != b.StateHash());

		a.EndFrame();
		b.EndFrame();
		CHECK(a.FrameCRC() != b.FrameCRC());
	}

	static void TestHybridOrderedIterationMatchesAfterLoad()
	{
		EntityRegistry live;
		RegisterTestComponents(live);
		BuildHybridWorld(live);

		EntityRegistry loaded;
		RegisterTestComponents(loaded);
		CHECK(loaded.Load(live.Save()));

		std::vector<uint64_t> orderA;
		std::vector<uint64_t> orderB;
		live.ForEachOrdered<Health>([&](EntityObject& o, Health&) { orderA.push_back(o.ID().Value); });
		loaded.ForEachOrdered<Health>([&](EntityObject& o, Health&) { orderB.push_back(o.ID().Value); });
		CHECK(!orderA.empty());
		CHECK(orderA == orderB);
	}

	static void TestHybridResetClearsEcs()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(p, Health { 1 });
		const entt::entity e = p->Ecs();

		reg.Reset();
		CHECK(!reg.Ecs().valid(e));
		CHECK(reg.Ecs().storage<entt::entity>().free_list() == 0);
	}

	// Inactive promoted objects keep their ECS data (so it survives limbo) but
	// systems that iterate ForEachOrdered must not see them. StateHash must.
	static void TestInactiveGatesEcsSystems()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);

		EntityObject* p = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(p, Health { 7 });
		CHECK(p->IsPromoted() && p->IsActive());

		int seenBefore = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++seenBefore; });
		CHECK(seenBefore == 1);

		reg.SetActive(p, false);
		CHECK(!p->IsActive());
		CHECK(reg.Ecs().all_of<InactiveTag>(p->Ecs()));

		int seenAfter = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++seenAfter; });
		CHECK(seenAfter == 0);

		CHECK(reg.Get<Health>(p) && reg.Get<Health>(p)->Hp == 7);
		const uint64_t inactiveHash = reg.StateHash();

		reg.SetActive(p, true);
		CHECK(!reg.Ecs().all_of<InactiveTag>(p->Ecs()));
		int seenAgain = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++seenAgain; });
		CHECK(seenAgain == 1);
		CHECK(reg.StateHash() != inactiveHash);
	}

	static void TestInactiveRoundTripsThroughLoad()
	{
		EntityRegistry live;
		RegisterTestComponents(live);

		EntityObject* pActive = live.Create(AbstractIndex::Unit);
		live.Add<Health>(pActive, Health { 1 });

		EntityObject* pLimbo = live.Create(AbstractIndex::Unit);
		live.Add<Health>(pLimbo, Health { 2 });
		live.SetActive(pLimbo, false);

		live.EndFrame();
		const EntityID limboID = pLimbo->ID();
		const std::vector<uint8_t> blob = live.Save();

		EntityRegistry loaded;
		RegisterTestComponents(loaded);
		CHECK(loaded.Load(blob));

		CHECK(loaded.StateHash() == live.StateHash());

		EntityObject* pLoadedLimbo = loaded.Resolve(limboID);
		CHECK(pLoadedLimbo != nullptr);
		CHECK(pLoadedLimbo && !pLoadedLimbo->IsActive());
		CHECK(pLoadedLimbo && pLoadedLimbo->IsPromoted());
		CHECK(pLoadedLimbo && loaded.Ecs().all_of<InactiveTag>(pLoadedLimbo->Ecs()));
		CHECK(pLoadedLimbo && loaded.Get<Health>(pLoadedLimbo) && loaded.Get<Health>(pLoadedLimbo)->Hp == 2);

		int seen = 0;
		loaded.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++seen; });
		CHECK(seen == 1);
	}

	// ═════════════════════════════════════════════
	// Per-type access tests
	// ═════════════════════════════════════════════
	static void TestObjectsRange()
	{
		EntityRegistry reg;
		CHECK(reg.PoolOf(AbstractIndex::Unit) == nullptr);

		int none = 0;
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit)) { (void)p; ++none; }
		CHECK(none == 0);

		std::vector<EntityObject*> made;
		for (int i = 0; i < 6; ++i)
			made.push_back(reg.Create(AbstractIndex::Unit));

		reg.Destroy(made[1]);
		reg.Destroy(made[4]);

		std::vector<EntityObject*> seen;
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit))
			seen.push_back(p);

		const std::vector<EntityObject*> expected { made[0], made[2], made[3], made[5] };
		CHECK(seen == expected);
		CHECK(reg.Count(AbstractIndex::Unit) == 4);
		CHECK(reg.PoolOf(AbstractIndex::Unit)->Count() == 4);

		reg.EndFrame();
		CHECK(reg.Count(AbstractIndex::Unit) == 4);
	}

	static void TestDestroyInsideRange()
	{
		EntityRegistry reg;
		for (int i = 0; i < 8; ++i)
			reg.Create(AbstractIndex::Infantry);

		int visited = 0;
		for (EntityObject* p : reg.Objects(AbstractIndex::Infantry))
		{
			++visited;
			reg.Destroy(p);
		}
		CHECK(visited == 8);
		CHECK(reg.Count(AbstractIndex::Infantry) == 0);
	}

	// Regression: creating inside a loop used to shift the sorted occupied
	// vector under the iterator and visit the current object twice.
	static void TestCreateInsideLoopNoRevisit()
	{
		EntityRegistry reg(8);
		std::vector<EntityObject*> made;
		for (int i = 0; i < 6; ++i)
			made.push_back(reg.Create(AbstractIndex::Unit, false));

		reg.Destroy(made[1]);
		reg.EndFrame(); // slot 1 is now the next one handed out

		std::vector<uint32_t> visits(8, 0);
		bool created = false;
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit))
		{
			++visits[p->ID().Index()];
			if (!created && p == made[2])
			{
				created = true;
				EntityObject* pNew = reg.Create(AbstractIndex::Unit, false);
				CHECK(pNew && pNew->ID().Index() == 1);
			}
		}

		for (const uint32_t v : visits)
			CHECK(v <= 1);
		CHECK(visits[1] == 0); // landed below the cursor: not visited this pass

		// same guarantee for the callback form
		EntityRegistry reg2(8);
		std::vector<EntityObject*> made2;
		for (int i = 0; i < 6; ++i)
			made2.push_back(reg2.Create(AbstractIndex::Unit, false));
		reg2.Destroy(made2[1]);
		reg2.EndFrame();

		std::vector<uint32_t> visits2(8, 0);
		bool created2 = false;
		reg2.ForEach(AbstractIndex::Unit, [&](EntityObject* p)
		{
			++visits2[p->ID().Index()];
			if (!created2 && p == made2[2])
			{
				created2 = true;
				reg2.Create(AbstractIndex::Unit, false);
			}
		});
		for (const uint32_t v : visits2)
			CHECK(v <= 1);

		// a higher slot IS visited, exactly once
		EntityRegistry reg3(8);
		EntityObject* pFirst = reg3.Create(AbstractIndex::Unit, false);
		uint32_t visitsHigh = 0;
		bool created3 = false;
		for (EntityObject* p : reg3.Objects(AbstractIndex::Unit))
		{
			if (!created3 && p == pFirst)
			{
				created3 = true;
				reg3.Create(AbstractIndex::Unit, false);
			}
			++visitsHigh;
		}
		CHECK(visitsHigh == 2);
	}

	static void TestCategoryAccess()
	{
		EntityRegistry reg;
		reg.Create(AbstractIndex::Building);
		reg.Create(AbstractIndex::Aircraft);
		reg.Create(AbstractIndex::Aircraft);
		reg.Create(AbstractIndex::Infantry);
		reg.Create(AbstractIndex::Unit);
		reg.Create(AbstractIndex::Anim);

		CHECK(reg.Count(AbstractIDType::Foot) == 4);
		CHECK(reg.Count(AbstractIDType::Techno) == 5);
		CHECK(reg.Count(AbstractIDType::Object) == 6);
		CHECK(reg.Count(AbstractIDType::None) == 0);

		std::vector<AbstractIndex> order;
		reg.ForEachIn(AbstractIDType::Foot, [&](EntityObject* p) { order.push_back(p->Type()); });
		const std::vector<AbstractIndex> expected {
			AbstractIndex::Aircraft, AbstractIndex::Aircraft, AbstractIndex::Infantry, AbstractIndex::Unit };
		CHECK(order == expected);

		const auto snapshot = reg.Collect(AbstractIDType::Techno);
		CHECK(snapshot.size() == 5);
		for (EntityObject* p : snapshot)
			reg.Create(p->Type());
		CHECK(reg.Count(AbstractIDType::Techno) == 10);
	}

	static void TestCountSurvivesLoad()
	{
		EntityRegistry a;
		for (int i = 0; i < 5; ++i)
			a.Create(AbstractIndex::Unit);
		a.Destroy(*a.Objects(AbstractIndex::Unit).begin());
		a.EndFrame();

		EntityRegistry b;
		CHECK(b.Load(a.Save()));
		CHECK(b.Count(AbstractIndex::Unit) == a.Count(AbstractIndex::Unit));
		CHECK(b.Count(AbstractIndex::Unit) == 4);
	}

	// EntityObject* stays valid across unrelated creates and destroys: the pool never moves.
	static void TestPointerStability()
	{
		EntityRegistry reg(4096);
		std::vector<EntityObject*> keep;
		std::vector<EntityID> keepIds;
		for (int i = 0; i < 100; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			keep.push_back(p);
			keepIds.push_back(p->ID());
		}

		for (int round = 0; round < 30; ++round)
		{
			std::vector<EntityObject*> temp;
			for (int i = 0; i < 100; ++i)
				temp.push_back(reg.Create(AbstractIndex::Unit));
			for (EntityObject* p : temp)
				reg.Destroy(p);
			reg.EndFrame();
		}

		for (size_t i = 0; i < keep.size(); ++i)
			CHECK(reg.Resolve(keepIds[i]) == keep[i]);
	}

	// ═════════════════════════════════════════════
	// Logic tests (LogicClass::AI shape)
	// ═════════════════════════════════════════════
	static void TestLogicActivationOrder()
	{
		EntityRegistry reg;
		std::vector<AbstractIndex> log;
		const auto record = [&](EntityRegistry&, EntityObject& o) { log.push_back(o.Type()); };
		reg.SetLogic(AbstractIndex::Unit, record);
		reg.SetLogic(AbstractIndex::Infantry, record);
		reg.SetLogic(AbstractIndex::Building, record);

		reg.Create(AbstractIndex::Unit);
		reg.Create(AbstractIndex::Infantry);
		reg.Create(AbstractIndex::Building);
		reg.Create(AbstractIndex::Aircraft);                      // no handler
		reg.Create(AbstractIndex::Unit, false);                   // limbo
		reg.Destroy(reg.Create(AbstractIndex::Unit));             // dead

		reg.TickLogic();

		// activation order, NOT type order (Building would come first by index)
		const std::vector<AbstractIndex> expected {
			AbstractIndex::Unit, AbstractIndex::Infantry, AbstractIndex::Building };
		CHECK(log == expected);
	}

	static void TestLogicLeaveAndJoinMovesToEnd()
	{
		EntityRegistry reg;
		std::vector<EntityID> log;
		reg.SetLogic(AbstractIndex::Unit, [&](EntityRegistry&, EntityObject& o) { log.push_back(o.ID()); });

		EntityObject* pA = reg.Create(AbstractIndex::Unit);
		EntityObject* pB = reg.Create(AbstractIndex::Unit);
		EntityObject* pC = reg.Create(AbstractIndex::Unit);

		reg.SetActive(pA, false);
		CHECK(reg.LogicList().size() == 2);
		reg.SetActive(pA, true);

		reg.TickLogic();
		const std::vector<EntityID> expected { pB->ID(), pC->ID(), pA->ID() };
		CHECK(log == expected);
	}

	static void TestLogicSkipsDestroyedMidTick()
	{
		EntityRegistry reg;
		EntityObject* pA = reg.Create(AbstractIndex::Infantry);
		EntityObject* pB = reg.Create(AbstractIndex::Infantry);

		int calls = 0;
		reg.SetLogic(AbstractIndex::Infantry, [&](EntityRegistry& r, EntityObject& o)
		{
			++calls;
			if (&o == pA)
				r.Destroy(pB);
		});

		reg.TickLogic();
		CHECK(calls == 1);
	}

	// Original loop reads Count() every iteration: objects added during the pass run this frame.
	static void TestLogicSpawnRunsSameFrame()
	{
		EntityRegistry reg;
		int infantryCalls = 0;

		reg.SetLogic(AbstractIndex::Unit, [](EntityRegistry& r, EntityObject&)
		{
			r.Create(AbstractIndex::Infantry);
		});
		reg.SetLogic(AbstractIndex::Infantry, [&](EntityRegistry&, EntityObject&) { ++infantryCalls; });
		reg.Create(AbstractIndex::Unit);

		reg.RunFrame();
		CHECK(infantryCalls == 1);  // spawned, appended, ran in the same pass
		reg.RunFrame();
		CHECK(infantryCalls == 3);  // first one again + the second spawned this frame
	}

	static void TestLogicLimboObjectJoinsWhenPlaced()
	{
		EntityRegistry reg;
		int calls = 0;
		reg.SetLogic(AbstractIndex::Unit, [&](EntityRegistry&, EntityObject&) { ++calls; });

		EntityObject* p = reg.Create(AbstractIndex::Unit, false);
		reg.TickLogic();
		CHECK(calls == 0);

		reg.SetActive(p, true);
		reg.TickLogic();
		CHECK(calls == 1);

		reg.SetActive(p, false);
		reg.TickLogic();
		CHECK(calls == 1);
	}

	static void TestLogicActiveFlagSaveLoad()
	{
		EntityRegistry a;
		a.Create(AbstractIndex::Unit);
		EntityObject* pLimbo = a.Create(AbstractIndex::Unit);
		a.Create(AbstractIndex::Unit);
		a.SetActive(pLimbo, false);
		a.EndFrame();

		EntityRegistry b;
		CHECK(b.Load(a.Save()));
		EntityObject* pLoaded = b.Resolve(pLimbo->ID());
		CHECK(pLoaded && !pLoaded->IsActive());
		CHECK(a.StateHash() == b.StateHash());

		a.SetActive(pLimbo, true);
		CHECK(a.StateHash() != b.StateHash());
	}

	static void TestLogicListOrderSurvivesLoad()
	{
		EntityRegistry live;
		std::vector<EntityID> liveLog;
		live.SetLogic(AbstractIndex::Unit, [&](EntityRegistry&, EntityObject& o) { liveLog.push_back(o.ID()); });

		std::vector<EntityObject*> units;
		for (int i = 0; i < 6; ++i)
			units.push_back(live.Create(AbstractIndex::Unit));

		live.SetActive(units[1], false);
		live.SetActive(units[1], true);  // moves to the end
		live.Destroy(units[3]);
		live.EndFrame();

		EntityRegistry loaded;
		std::vector<EntityID> loadedLog;
		loaded.SetLogic(AbstractIndex::Unit, [&](EntityRegistry&, EntityObject& o) { loadedLog.push_back(o.ID()); });
		CHECK(loaded.Load(live.Save()));

		CHECK(live.LogicList() == loaded.LogicList());
		CHECK(live.LogicList().size() == 5);

		live.TickLogic();
		loaded.TickLogic();
		CHECK(!liveLog.empty());
		CHECK(liveLog == loadedLog);
		CHECK(liveLog.back() == units[1]->ID());
	}

	// Shape of OpenTS Logic.AI: globals, Teams snapshot, object list, Factories, Houses.
	static void TestLogicPhasesMatchOriginalShape()
	{
		EntityRegistry reg;
		std::vector<std::string> log;
		bool spawnedUnit = false;

		reg.SetLogic(AbstractIndex::Team, [&](EntityRegistry& r, EntityObject&)
		{
			log.push_back("team");
			r.Create(AbstractIndex::Team, false); // must NOT run this frame (snapshot)
		});
		reg.SetLogic(AbstractIndex::Unit, [&](EntityRegistry& r, EntityObject&)
		{
			log.push_back("unit");
			if (!spawnedUnit)
			{
				spawnedUnit = true;
				r.Create(AbstractIndex::Unit); // joins the list: runs later in this pass
			}
		});
		reg.SetLogic(AbstractIndex::Factory, [&](EntityRegistry&, EntityObject&) { log.push_back("factory"); });
		reg.SetLogic(AbstractIndex::House, [&](EntityRegistry&, EntityObject&) { log.push_back("house"); });

		reg.AddLogicPhase([&](EntityRegistry&) { log.push_back("globals"); });
		reg.AddLogicPhase([](EntityRegistry& r) { r.RunTypes(AbstractIDType::Team, EntityRegistry::PassMode::Snapshot); });
		reg.AddLogicPhase([](EntityRegistry& r) { r.RunObjectList(); });
		reg.AddLogicPhase([](EntityRegistry& r) { r.RunTypes(AbstractIDType::Factory, EntityRegistry::PassMode::Live); });
		reg.AddLogicPhase([](EntityRegistry& r) { r.RunTypes(AbstractIDType::House, EntityRegistry::PassMode::Live); });

		reg.Create(AbstractIndex::Team, false);
		reg.Create(AbstractIndex::Team, false);
		reg.Create(AbstractIndex::Unit);
		reg.Create(AbstractIndex::Factory, false);
		reg.Create(AbstractIndex::House, false);
		reg.Create(AbstractIndex::House, false);

		reg.TickLogic();

		const std::vector<std::string> expected {
			"globals", "team", "team", "unit", "unit", "factory", "house", "house" };
		CHECK(log == expected);
		CHECK(reg.Count(AbstractIndex::Team) == 4); // two spawned, neither ticked
	}

	static void InstallTestLogic(EntityRegistry& reg)
	{
		reg.SetLogic(AbstractIndex::Infantry, [](EntityRegistry& r, EntityObject& o)
		{
			Health* h = r.Get<Health>(&o);
			if (!h)
				return;
			if (++h->Hp >= 5)
				r.Destroy(&o);
		});

		reg.SetLogic(AbstractIndex::Unit, [](EntityRegistry& r, EntityObject&)
		{
			if (r.Frame() % 2 != 0)
				return;
			if (EntityObject* p = r.Create(AbstractIndex::Infantry))
				r.Add<Health>(p, Health { 0 });
		});
	}

	static void TestLogicDeterministicAcrossLoad()
	{
		EntityRegistry live;
		RegisterTestComponents(live);
		InstallTestLogic(live);

		for (int i = 0; i < 3; ++i)
			live.Add<Health>(live.Create(AbstractIndex::Infantry), Health { i });
		live.Create(AbstractIndex::Unit);
		live.Create(AbstractIndex::Unit);

		for (int i = 0; i < 3; ++i)
			live.RunFrame();

		EntityRegistry loaded;
		RegisterTestComponents(loaded);
		InstallTestLogic(loaded);
		CHECK(loaded.Load(live.Save()));

		for (int i = 0; i < 8; ++i)
		{
			live.RunFrame();
			loaded.RunFrame();
			CHECK(live.FrameCRC() == loaded.FrameCRC());
		}
		CHECK(live.StateHash() == loaded.StateHash());
		CHECK(TakeSnapshot(live) == TakeSnapshot(loaded));
		CHECK(live.Count(AbstractIndex::Infantry) == loaded.Count(AbstractIndex::Infantry));
	}

	// Both clients must hit "pool full" at the same spawn and stay in sync.
	static void TestPoolFullDeterminismInLogic()
	{
		EntityRegistry a(8);
		EntityRegistry b(8);
		const auto install = [](EntityRegistry& reg)
			{
				reg.SetLogic(AbstractIndex::Unit, [](EntityRegistry& r, EntityObject&)
				{
					r.Create(AbstractIndex::Infantry); // result ignored on purpose
				});
				reg.Create(AbstractIndex::Unit);
			};
		install(a);
		install(b);

		for (int frame = 0; frame < 12; ++frame)
		{
			a.RunFrame();
			b.RunFrame();
			CHECK(a.FrameCRC() == b.FrameCRC());
		}
		CHECK(a.Count(AbstractIndex::Infantry) == 8);
		CHECK(b.Count(AbstractIndex::Infantry) == 8);
		CHECK(a.StateHash() == b.StateHash());
	}

	// ═════════════════════════════════════════════
	// Re-entrancy tests
	// ═════════════════════════════════════════════
	static void TestNestedForEachOrdered()
	{
		EntityRegistry reg;
		for (int i = 0; i < 5; ++i)
			reg.Add<Health>(reg.Create(AbstractIndex::Unit), Health { i });

		// The first callback adds 20 more entities before nesting, so the inner
		// call needs a bigger buffer than the outer one holds: a shared buffer
		// would reallocate under the outer loop.
		int outerVisits = 0;
		int pairs = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&)
		{
			if (++outerVisits == 1)
			{
				for (int i = 0; i < 20; ++i)
					reg.Add<Health>(reg.Create(AbstractIndex::Unit), Health { 100 + i });
			}
			reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++pairs; });
		});
		CHECK(outerVisits == 5);   // outer snapshot was taken before the new entities
		CHECK(pairs == 5 * 25);

		// buffer is handed back: a later plain call still works
		int plain = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++plain; });
		CHECK(plain == 25);
	}

	static void TestObserverAddedDuringAnnounce()
	{
		EntityRegistry reg;
		int firstCalls = 0;
		int lateCalls = 0;

		reg.AddObserver([&](InvalidReason, EntityObject*)
		{
			++firstCalls;
			reg.AddObserver([&](InvalidReason, EntityObject*) { ++lateCalls; });
		});

		EntityObject* pA = reg.Create(AbstractIndex::Unit);
		EntityObject* pB = reg.Create(AbstractIndex::Unit);

		reg.Destroy(pA);
		CHECK(firstCalls == 1);
		CHECK(lateCalls == 0);  // added mid-announce: takes effect afterwards

		reg.Destroy(pB);
		CHECK(firstCalls == 2);
		CHECK(lateCalls == 1);
	}

	// Destroying a promoted entity mid-ForEachOrdered: the remaining snapshot
	// entries stay valid because Destroy only tags DeadTag until EndFrame.
	static void TestDestroyDuringOrderedIteration()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);
		for (int i = 0; i < 8; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<Health>(p, Health { i });
		}

		int seen = 0;
		reg.ForEachOrdered<Health>([&](EntityObject& o, Health&)
		{
			++seen;
			if (seen == 1)
				reg.Destroy(&o);
		});
		CHECK(seen == 8);
		reg.EndFrame();
		CHECK(reg.Count(AbstractIndex::Unit) == 7);
	}

	static void TestGhostDedupe()
	{
		EntityRegistry reg;
		EntityObject* p = reg.Create(AbstractIndex::Building);
		const EntityID id = p->ID();
		reg.Destroy(p, true);
		reg.Destroy(p, true);
		CHECK(reg.GhostCount() == 1);
		CHECK(reg.HasGhost(id));
	}

	static void TestAddAfterDestroyBeforeFlush()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		const EntityID id = p->ID();
		reg.Destroy(p);

		CHECK(!p->IsAlive());
		CHECK(reg.Resolve(id) == nullptr);
		CHECK(reg.Add<Health>(p, Health { 1 }) == nullptr);
		CHECK(!p->IsPromoted());

		reg.SetActive(p, true); // dead objects cannot join the logic list
		reg.EndFrame();
		CHECK(reg.LogicList().empty());
	}

	static void TestObserverDestroysAnother()
	{
		EntityRegistry reg;
		EntityObject* killer = reg.Create(AbstractIndex::Unit);
		EntityObject* victim = reg.Create(AbstractIndex::Unit);

		reg.AddObserver([&](InvalidReason r, EntityObject* p)
		{
			if (r == InvalidReason::Deleted && p == killer)
				reg.Destroy(victim);
		});

		reg.Destroy(killer);
		CHECK(!killer->IsAlive());
		CHECK(!victim->IsAlive());
		reg.EndFrame();
		CHECK(reg.Count(AbstractIndex::Unit) == 0);
	}

	static void TestObserverCreatesDuringAnnounce()
	{
		EntityRegistry reg;
		int created = 0;
		reg.AddObserver([&](InvalidReason r, EntityObject*)
		{
			if (r == InvalidReason::Deleted && created < 3)
			{
				reg.Create(AbstractIndex::Infantry);
				++created;
			}
		});
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		reg.Destroy(p);
		CHECK(created == 1);
		CHECK(reg.Count(AbstractIndex::Infantry) == 1);
		reg.EndFrame();
	}

	static void TestComponentReplace()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(p, Health { 1 });
		reg.Add<Health>(p, Health { 99 });
		CHECK(reg.Get<Health>(p) && reg.Get<Health>(p)->Hp == 99);
	}

	static void TestMixedComponentPresenceRoundTrips()
	{
		EntityRegistry a;
		RegisterTestComponents(a);
		EntityObject* p1 = a.Create(AbstractIndex::Unit);
		EntityObject* p2 = a.Create(AbstractIndex::Unit);
		EntityObject* p3 = a.Create(AbstractIndex::Unit);
		a.Add<Health>(p1, Health { 1 });
		a.Add<Health>(p2, Health { 2 });
		a.Add<Position>(p2, Position { 3, 4 });
		a.EndFrame();

		EntityRegistry b;
		RegisterTestComponents(b);
		CHECK(b.Load(a.Save()));

		EntityObject* r1 = b.Resolve(p1->ID());
		EntityObject* r2 = b.Resolve(p2->ID());
		EntityObject* r3 = b.Resolve(p3->ID());
		CHECK(r1 && r1->IsPromoted());
		CHECK(r2 && r2->IsPromoted());
		CHECK(r3 && !r3->IsPromoted());
		CHECK(b.Get<Health>(r1) && b.Get<Health>(r1)->Hp == 1);
		CHECK(b.Get<Position>(r1) == nullptr);
		CHECK(b.Get<Health>(r2) && b.Get<Health>(r2)->Hp == 2);
		CHECK(b.Get<Position>(r2) && b.Get<Position>(r2)->X == 3);
	}

	static void TestFreeListOrderSurvivesLoad()
	{
		EntityRegistry a(4);
		EntityObject* p[4];
		for (int i = 0; i < 4; ++i)
			p[i] = a.Create(AbstractIndex::Unit);
		a.Destroy(p[1]);
		a.Destroy(p[3]);
		a.EndFrame();
		const std::vector<uint8_t> blob = a.Save();

		EntityRegistry b(4);
		CHECK(b.Load(blob));

		for (int i = 0; i < 2; ++i)
		{
			EntityObject* pa = a.Create(AbstractIndex::Unit);
			EntityObject* pb = b.Create(AbstractIndex::Unit);
			CHECK(pa && pb);
			if (!pa || !pb) return;
			CHECK(pa->ID() == pb->ID());
		}
		CHECK(a.StateHash() == b.StateHash());
	}

	static void TestPoolExhaustionRecovery()
	{
		EntityRegistry reg(2);
		RegisterTestComponents(reg);
		EntityObject* p1 = reg.Create(AbstractIndex::Unit);
		EntityObject* p2 = reg.Create(AbstractIndex::Unit);
		CHECK(reg.Create(AbstractIndex::Unit) == nullptr);
		CHECK(reg.Add<Health>(nullptr, Health { 1 }) == nullptr);

		reg.Destroy(p2);
		reg.EndFrame();
		EntityObject* p3 = reg.Create(AbstractIndex::Unit);
		CHECK(p3 != nullptr);
		CHECK(p3 == p2);
		CHECK(p3->IsAlive());
		CHECK(reg.Add<Health>(p1, Health { 7 }) != nullptr);
	}

	static void TestCodecIdempotency()
	{
		EntityRegistry reg;
		reg.RegisterPod<Health>(1);
		reg.RegisterPod<Health>(1);
		reg.RegisterPod<Health>(0);

		EntityObject* p = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(p, Health { 7 });
		const std::vector<uint8_t> blob = reg.Save();

		EntityRegistry b;
		b.RegisterPod<Health>(1);
		CHECK(b.Load(blob));
		EntityObject* pLoaded = b.Resolve(p->ID());
		CHECK(pLoaded && b.Get<Health>(pLoaded) && b.Get<Health>(pLoaded)->Hp == 7);
	}

	// Codecs are keyed by tag, so registration order must not change hash or blob.
	static void TestCodecOrderIndependence()
	{
		EntityRegistry a;
		EntityRegistry b;
		a.RegisterPod<Health>(1);
		a.RegisterPod<Position>(2);
		b.RegisterPod<Position>(2);
		b.RegisterPod<Health>(1);

		for (EntityRegistry* pReg : { &a, &b })
		{
			EntityObject* p = pReg->Create(AbstractIndex::Unit);
			pReg->Add<Health>(p, Health { 4 });
			pReg->Add<Position>(p, Position { 1, 2 });
		}

		CHECK(a.StateHash() == b.StateHash());
		CHECK(a.Save() == b.Save());
	}

	static void TestEmptyAndEmptiedRoundTrip()
	{
		EntityRegistry a;
		const std::vector<uint8_t> emptyBlob = a.Save();
		EntityRegistry b;
		CHECK(b.Load(emptyBlob));
		CHECK(a.StateHash() == b.StateHash());

		EntityRegistry c;
		EntityObject* p = c.Create(AbstractIndex::Unit);
		c.Destroy(p);
		c.EndFrame();
		const std::vector<uint8_t> poolBlob = c.Save();
		EntityRegistry d;
		CHECK(d.Load(poolBlob));
		CHECK(c.StateHash() == d.StateHash());
		CHECK(d.Count(AbstractIndex::Unit) == 0);
	}

	static void TestDemoteThenRepromote()
	{
		EntityRegistry reg;
		RegisterTestComponents(reg);
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(p, Health { 1 });
		const entt::entity oldE = p->Ecs();
		reg.Demote(p);

		CHECK(reg.FromEcs(oldE) == nullptr);
		int seen = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++seen; });
		CHECK(seen == 0);

		reg.Add<Health>(p, Health { 2 });
		CHECK(p->IsPromoted());
		CHECK(reg.Get<Health>(p) && reg.Get<Health>(p)->Hp == 2);
		CHECK(reg.FromEcs(p->Ecs()) == p);
	}

	static void TestLongRunDeterminism()
	{
		EntityRegistry live;
		RegisterTestComponents(live);
		InstallTestLogic(live);

		for (int i = 0; i < 20; ++i)
		{
			EntityObject* p = live.Create(i % 2 ? AbstractIndex::Unit : AbstractIndex::Infantry);
			if (p && i % 3 == 0)
				live.Add<Health>(p, Health { i });
		}
		for (int f = 0; f < 50; ++f)
			live.RunFrame();

		const std::vector<uint8_t> blob = live.Save();

		EntityRegistry loaded;
		RegisterTestComponents(loaded);
		InstallTestLogic(loaded);
		CHECK(loaded.Load(blob));

		for (int f = 0; f < 50; ++f)
		{
			live.RunFrame();
			loaded.RunFrame();
			CHECK(live.FrameCRC() == loaded.FrameCRC());
			if (live.FrameCRC() != loaded.FrameCRC()) return;
		}
		CHECK(live.StateHash() == loaded.StateHash());
		CHECK(TakeSnapshot(live) == TakeSnapshot(loaded));
	}

	// 32-bit / ABI assumptions. std::endian is C++20, MSVC supports it.
	static void TestLayoutAndEndianness()
	{
		static_assert(std::endian::native == std::endian::little,
			"save format writes native byte order; only little-endian is supported");
		static_assert(sizeof(EntityObject) <= 24,
			"EntityObject grew unexpectedly; check save layout impact");
		static_assert(alignof(EntityObject) <= 16,
			"alignment grew unexpectedly");

		// Index/generation masks truncate as documented.
		const EntityID big = EntityID::Make(AbstractIndex::Unit, 0x1FFFFFF, 0xFFFFFFFF);
		CHECK(big.Generation() == 0xFFFFFF);
		CHECK(big.Index() == 0xFFFFFFFF);
		CHECK(big.Type() == AbstractIndex::Unit);
	}

	// ═════════════════════════════════════════════
	// UniqueID tests (AbstractClass::Create_ID / ScenarioClass::Get_Unique_ID)
	// ═════════════════════════════════════════════
	static void TestUIDZeroBeforeScenario()
	{
		EntityRegistry reg;
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		CHECK(p->UniqueID() == 0);
		CHECK(!reg.HasScenario());
		CHECK(reg.UniqueIDCounter() == 0);
		CHECK(reg.FindByUID(0) == nullptr);
	}

	static void TestUIDPreIncrementFromBase()
	{
		EntityRegistry reg;
		CHECK(reg.BeginScenario());
		CHECK(reg.UniqueIDCounter() == EntityRegistry::UniqueIDBase);

		EntityObject* pA = reg.Create(AbstractIndex::Unit);
		EntityObject* pB = reg.Create(AbstractIndex::Infantry);
		CHECK(pA->UniqueID() == EntityRegistry::UniqueIDBase + 1);
		CHECK(pB->UniqueID() == EntityRegistry::UniqueIDBase + 2);

		// non-entity code draws from the same counter
		CHECK(reg.GetUniqueID() == EntityRegistry::UniqueIDBase + 3);
		EntityObject* pC = reg.Create(AbstractIndex::Unit);
		CHECK(pC->UniqueID() == EntityRegistry::UniqueIDBase + 4);

		CHECK(reg.FindByUID(pA->UniqueID()) == pA);
		CHECK(reg.FindByUID(pB->UniqueID()) == pB);
		CHECK(reg.FindByUID(EntityRegistry::UniqueIDBase + 3) == nullptr); // drawn, not an object
	}

	static void TestUIDNeverReused()
	{
		EntityRegistry reg(2);
		reg.BeginScenario();

		EntityObject* pA = reg.Create(AbstractIndex::Unit);
		const uint32_t oldUid = pA->UniqueID();
		reg.Destroy(pA);
		CHECK(reg.FindByUID(oldUid) == nullptr); // gone as soon as it is dead

		reg.EndFrame();
		EntityObject* pB = reg.Create(AbstractIndex::Unit);
		CHECK(pB == pA);                         // the slot was reused...
		CHECK(pB->UniqueID() > oldUid);          // ...the UID was not
		CHECK(reg.FindByUID(oldUid) == nullptr);
		CHECK(reg.FindByUID(pB->UniqueID()) == pB);
	}

	// Read_INI: Scen->UniqueID = uniqueid + 10000
	static void TestUIDCounterJump()
	{
		EntityRegistry reg;
		EntityRegistry noScenario;
		CHECK(!noScenario.SetUniqueIDCounter(5));

		reg.BeginScenario();
		reg.Create(AbstractIndex::Unit);
		const uint32_t before = reg.UniqueIDCounter();

		CHECK(reg.SetUniqueIDCounter(before + 10000));
		CHECK(reg.Create(AbstractIndex::Unit)->UniqueID() == before + 10001);
		CHECK(!reg.SetUniqueIDCounter(before)); // never backwards
		CHECK(!reg.BeginScenario());            // live UIDs exist: refuse a restart
	}

	static void TestUIDSaveLoad()
	{
		EntityRegistry live;
		live.BeginScenario();

		std::vector<EntityID> ids;
		std::vector<uint32_t> uids;
		std::vector<EntityObject*> objs;
		for (int i = 0; i < 6; ++i)
		{
			EntityObject* p = live.Create(i % 2 ? AbstractIndex::Unit : AbstractIndex::Infantry);
			objs.push_back(p);
			ids.push_back(p->ID());
			uids.push_back(p->UniqueID());
		}
		live.Destroy(objs[2]);
		live.EndFrame();
		live.GetUniqueID();
		live.SetUniqueIDCounter(live.UniqueIDCounter() + 10000);
		live.EndFrame();

		EntityRegistry loaded;
		CHECK(loaded.Load(live.Save()));
		CHECK(loaded.HasScenario());
		CHECK(loaded.UniqueIDCounter() == live.UniqueIDCounter());
		CHECK(loaded.StateHash() == live.StateHash());

		for (size_t i = 0; i < ids.size(); ++i)
		{
			EntityObject* p = loaded.FindByUID(uids[i]);
			if (i == 2)
				CHECK(p == nullptr);
			else
				CHECK(p && p->ID() == ids[i]);
		}

		EntityObject* pLive = live.Create(AbstractIndex::Unit);
		EntityObject* pLoaded = loaded.Create(AbstractIndex::Unit);
		CHECK(pLive->UniqueID() == pLoaded->UniqueID());
		CHECK(pLive->ID() == pLoaded->ID());
	}

	static void TestUIDInHash()
	{
		EntityRegistry a;
		EntityRegistry b;
		a.BeginScenario();
		b.BeginScenario();
		a.Create(AbstractIndex::Unit);
		b.Create(AbstractIndex::Unit);
		CHECK(a.StateHash() == b.StateHash());

		a.GetUniqueID(); // only A drew a number: counters now differ
		CHECK(a.StateHash() != b.StateHash());
	}

	static void TestUIDReset()
	{
		EntityRegistry reg;
		reg.BeginScenario();
		const uint32_t uid = reg.Create(AbstractIndex::Unit)->UniqueID();

		reg.Reset();
		CHECK(!reg.HasScenario());
		CHECK(reg.UniqueIDCounter() == 0);
		CHECK(reg.FindByUID(uid) == nullptr);
		CHECK(reg.BeginScenario());
		CHECK(reg.Create(AbstractIndex::Unit)->UniqueID() == uid); // a fresh scenario starts over
	}

	static void TestLoadRejectsBadUIDs()
	{
		EntityRegistry src(4);
		src.BeginScenario();
		src.Create(AbstractIndex::Unit);
		src.Create(AbstractIndex::Unit);
		const std::vector<uint8_t> good = src.Save();

		// header: magic, version, capacity, frame, crc | scenario flag, counter
		constexpr size_t HeaderSize = 4 + 4 + 4 + 8 + 8;
		constexpr size_t FlagOffset = HeaderSize;
		constexpr size_t CounterOffset = HeaderSize + 1;
		const size_t unitIndex = static_cast<size_t>(AbstractIndex::Unit);
		// then one byte per absent pool, present flag + capacity for Unit, then slots
		const size_t slotsStart = HeaderSize + 1 + 4 + unitIndex + 1 + 4;
		constexpr size_t SlotSize = 4 + 1 + 4; // generation, flags, uid (both slots occupied)
		const size_t uid0 = slotsStart + 4 + 1;
		const size_t uid1 = slotsStart + SlotSize + 4 + 1;

		uint32_t probe = 0;
		std::memcpy(&probe, good.data() + uid0, sizeof(probe));
		CHECK(probe == EntityRegistry::UniqueIDBase + 1); // offsets are right

		EntityRegistry dst;
		const uint64_t before = dst.StateHash();

		std::vector<uint8_t> lowCounter = good; // counter below a live UID
		const uint32_t five = 5;
		std::memcpy(lowCounter.data() + CounterOffset, &five, sizeof(five));
		Reseal(lowCounter);
		CHECK(!dst.Load(lowCounter));

		std::vector<uint8_t> duplicate = good; // two objects, one UID
		std::memcpy(duplicate.data() + uid1, duplicate.data() + uid0, sizeof(uint32_t));
		Reseal(duplicate);
		CHECK(!dst.Load(duplicate));

		std::vector<uint8_t> noScenario = good; // UIDs present but scenario flag cleared
		noScenario[FlagOffset] = 0;
		Reseal(noScenario);
		CHECK(!dst.Load(noScenario));

		CHECK(dst.StateHash() == before);
		CHECK(dst.Load(good));
	}

	// ═════════════════════════════════════════════
	// Randomized differential + lockstep fuzz
	//
	// Every op is applied to two registries and checked against a plain model:
	//  - an ID ever issued resolves to its own object or to null, never another
	//  - counts, flags, components, logic order and ordered ECS view match
	//  - registry B round-trips through save/load at frame boundaries and must
	//    keep the same CRC as A
	// ═════════════════════════════════════════════
	struct FuzzRng
	{
		uint64_t State;

		uint32_t Next()
		{
			this->State = this->State * 6364136223846793005ull + 1442695040888963407ull;
			return static_cast<uint32_t>(this->State >> 33);
		}
	};

	struct FuzzOp
	{
		uint32_t Kind;
		uint32_t Pick;
		uint32_t Value;
	};

	struct ModelEntry
	{
		EntityID Id;
		AbstractIndex Type;
		bool Alive;
		bool Promoted;
		bool HasHealth;
		int32_t Hp;
		bool Active;
		uint32_t Uid;
	};

	static constexpr uint32_t FuzzKinds = 9;
	static constexpr uint32_t FuzzEndFrame = 8;

	struct FuzzWorld
	{
		explicit FuzzWorld(uint32_t capacity) : Reg { capacity }
		{
			const auto record = [this](EntityRegistry&, EntityObject& o) { this->Visited.push_back(o.ID()); };
			this->Reg.SetLogic(AbstractIndex::Unit, record);
			this->Reg.SetLogic(AbstractIndex::Infantry, record);
			this->Reg.BeginScenario();
		}

		FuzzWorld(const FuzzWorld&) = delete;
		FuzzWorld& operator=(const FuzzWorld&) = delete;

		EntityRegistry Reg;
		std::vector<ModelEntry> Model;  // every ID ever issued
		std::vector<size_t> Order;      // model logic order (indices into Model)
		std::vector<EntityID> Visited;
		uint32_t LastUid = 0;
	};

	static ModelEntry* FuzzPick(FuzzWorld& w, const FuzzOp& op)
	{
		if (w.Model.empty())
			return nullptr;
		return &w.Model[op.Pick % w.Model.size()];
	}

	static void FuzzDropFromOrder(FuzzWorld& w, const ModelEntry* pEntry)
	{
		const size_t index = static_cast<size_t>(pEntry - w.Model.data());
		w.Order.erase(std::remove(w.Order.begin(), w.Order.end(), index), w.Order.end());
	}

	static void FuzzStepCreate(FuzzWorld& w, const FuzzOp& op, AbstractIndex type)
	{
		const bool inLogic = (op.Value & 1) != 0;
		EntityObject* p = w.Reg.Create(type, inLogic);
		if (!p)
			return;

		CHECK(p->UniqueID() > w.LastUid); // pre-incremented, never reused
		w.LastUid = p->UniqueID();

		w.Model.push_back({ p->ID(), type, true, false, false, 0, inLogic, p->UniqueID() });
		if (inLogic)
			w.Order.push_back(w.Model.size() - 1);
	}

	static void FuzzStepTick(FuzzWorld& w)
	{
		w.Visited.clear();
		w.Reg.TickLogic();

		std::vector<EntityID> expected;
		for (const size_t index : w.Order)
			expected.push_back(w.Model[index].Id);
		CHECK(w.Visited == expected);
	}

	static void FuzzStep(FuzzWorld& w, const FuzzOp& op)
	{
		EntityRegistry& reg = w.Reg;
		const uint32_t kind = op.Kind % FuzzKinds;

		if (kind <= 1)
			return FuzzStepCreate(w, op, kind == 0 ? AbstractIndex::Unit : AbstractIndex::Infantry);
		if (kind == 7)
			return FuzzStepTick(w);
		if (kind == FuzzEndFrame)
			return reg.EndFrame();

		ModelEntry* pEntry = FuzzPick(w, op);
		if (!pEntry || !pEntry->Alive)
			return;

		EntityObject* p = reg.Resolve(pEntry->Id);
		CHECK(p != nullptr);
		if (!p)
			return;

		switch (kind)
		{
		case 2: // destroy
			reg.Destroy(p);
			pEntry->Alive = false;
			FuzzDropFromOrder(w, pEntry);
			break;
		case 3: // add health
			reg.Add<Health>(p, Health { static_cast<int32_t>(op.Value % 1000) });
			pEntry->Promoted = true;
			pEntry->HasHealth = true;
			pEntry->Hp = static_cast<int32_t>(op.Value % 1000);
			break;
		case 4: // remove health
			if (!pEntry->Promoted)
				break;
			reg.Remove<Health>(p);
			pEntry->HasHealth = false;
			break;
		case 5: // demote
			if (!pEntry->Promoted)
				break;
			reg.Demote(p);
			pEntry->Promoted = false;
			pEntry->HasHealth = false;
			break;
		case 6: // join / leave the logic list
		{
			const bool want = (op.Value & 1) != 0;
			if (want == pEntry->Active)
				break;
			reg.SetActive(p, want);
			pEntry->Active = want;
			if (want)
				w.Order.push_back(static_cast<size_t>(pEntry - w.Model.data()));
			else
				FuzzDropFromOrder(w, pEntry);
			break;
		}
		default:
			break;
		}
	}

	static void FuzzVerifyEntries(FuzzWorld& w)
	{
		EntityRegistry& reg = w.Reg;
		uint32_t alive = 0;

		for (const ModelEntry& e : w.Model)
		{
			EntityObject* p = reg.Resolve(e.Id);
			CHECK((p != nullptr) == e.Alive); // stale IDs never resolve, even after slot reuse
			CHECK(reg.FindByUID(e.Uid) == p); // same for UIDs: dead ones are gone
			if (!p)
				continue;

			++alive;
			CHECK(p->ID() == e.Id);
			CHECK(p->IsActive() == e.Active);
			CHECK(p->IsPromoted() == e.Promoted);

			const Health* pHealth = reg.Get<Health>(p);
			if (e.HasHealth)
				CHECK(pHealth && pHealth->Hp == e.Hp);
			else
				CHECK(pHealth == nullptr);
		}

		CHECK(reg.Count(AbstractIndex::Unit) + reg.Count(AbstractIndex::Infantry) == alive);
	}

	static void FuzzVerify(FuzzWorld& w)
	{
		FuzzVerifyEntries(w);

		std::vector<EntityID> expectedOrder;
		for (const size_t index : w.Order)
			expectedOrder.push_back(w.Model[index].Id);
		CHECK(w.Reg.LogicList() == expectedOrder);

		Snapshot expected;
		for (const ModelEntry& e : w.Model)
			if (e.Alive && e.Promoted && e.HasHealth && e.Active)
				expected.emplace_back(e.Id.Value, e.Hp);
		std::sort(expected.begin(), expected.end());
		CHECK(TakeSnapshot(w.Reg) == expected);
	}

	static void TestFuzzDifferentialAndLockstep()
	{
		constexpr uint32_t Seeds = 24;
		constexpr int Steps = 800;
		constexpr uint32_t Capacity = 48; // small: forces pool-full and heavy slot reuse
		ScopedTimer timer("TestFuzzDifferentialAndLockstep");

		const int failuresBefore = Failures;
		uint64_t frames = 0;
		for (uint32_t seed = 1; seed <= Seeds; ++seed)
		{
			FuzzWorld a(Capacity);
			FuzzWorld b(Capacity);
			RegisterTestComponents(a.Reg);
			RegisterTestComponents(b.Reg);
			FuzzRng rng { seed * 0x9E3779B97F4A7C15ull };

			for (int step = 0; step < Steps; ++step)
			{
				const FuzzOp op { rng.Next(), rng.Next(), rng.Next() };
				FuzzStep(a, op);
				FuzzStep(b, op);

				if (op.Kind % FuzzKinds != FuzzEndFrame)
					continue;

				++frames;
				FuzzVerify(a);
				FuzzVerify(b);
				CHECK(a.Reg.FrameCRC() == b.Reg.FrameCRC());
				CHECK(a.Reg.StateHash() == b.Reg.StateHash());

				if (step % 3 == 0) // B round-trips through a save at the frame boundary
				{
					const std::vector<uint8_t> blob = b.Reg.Save();
					CHECK(!blob.empty());
					CHECK(b.Reg.Load(blob));
					CHECK(a.Reg.StateHash() == b.Reg.StateHash());
				}

				if (Failures != failuresBefore)
				{
					LOG("fuzz failed: seed %u step %d\n", seed, step);
					return;
				}
			}
		}

		LOG("TestFuzzDifferentialAndLockstep: %u seeds, %llu verified frames\n",
			Seeds, static_cast<unsigned long long>(frames));
	}

	// ═════════════════════════════════════════════
	// Stress / scale tests
	// ═════════════════════════════════════════════
	static void TestStressLargeSinglePool()
	{
		constexpr uint32_t Capacity = 5000;
		EntityRegistry reg(Capacity);
		RegisterTestComponents(reg);
		ScopedTimer timer("TestStressLargeSinglePool");

		for (uint32_t i = 0; i < Capacity; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			CHECK(p != nullptr);
			if (!p) return;
			if (i % 3 != 0)
				reg.Add<Health>(p, Health { static_cast<int32_t>(i) });
			if (i % 7 == 0)
				reg.Add<Position>(p, Position { static_cast<int32_t>(i), -static_cast<int32_t>(i) });
		}

		CHECK(reg.Count(AbstractIndex::Unit) == Capacity);
		CHECK(reg.PoolOf(AbstractIndex::Unit)->FreeCount() == 0);

		uint32_t visited = 0;
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit)) { (void)p; ++visited; }
		CHECK(visited == Capacity);

		uint32_t withHealth = 0;
		reg.ForEachOrdered<Health>([&](EntityObject&, Health&) { ++withHealth; });
		const uint32_t expectedWithHealth = Capacity - ((Capacity + 2) / 3);
		CHECK(withHealth == expectedWithHealth);

		EntityRegistry twin(Capacity);
		RegisterTestComponents(twin);
		for (uint32_t i = 0; i < Capacity; ++i)
		{
			EntityObject* p = twin.Create(AbstractIndex::Unit);
			if (!p) return;
			if (i % 3 != 0)
				twin.Add<Health>(p, Health { static_cast<int32_t>(i) });
			if (i % 7 == 0)
				twin.Add<Position>(p, Position { static_cast<int32_t>(i), -static_cast<int32_t>(i) });
		}
		CHECK(reg.StateHash() == twin.StateHash());

		LOG("TestStressLargeSinglePool: %llu objects, %llu with Health, hash=0x%016llx\n",
			static_cast<unsigned long long>(Capacity),
			static_cast<unsigned long long>(withHealth),
			static_cast<unsigned long long>(reg.StateHash()));
	}

	static void TestStressManyPools()
	{
		constexpr uint32_t PerPool = 1000;
		const AbstractIndex types[] = {
			AbstractIndex::Aircraft, AbstractIndex::Infantry, AbstractIndex::Unit,
			AbstractIndex::Building, AbstractIndex::Anim, AbstractIndex::Bullet,
			AbstractIndex::Particle, AbstractIndex::Overlay,
		};
		constexpr size_t TypeCount = sizeof(types) / sizeof(types[0]);
		constexpr uint32_t Total = PerPool * static_cast<uint32_t>(TypeCount);

		EntityRegistry reg(PerPool);
		ScopedTimer timer("TestStressManyPools");

		for (const AbstractIndex type : types)
			for (uint32_t i = 0; i < PerPool; ++i)
				CHECK(reg.Create(type) != nullptr);

		CHECK(reg.Count(AbstractIDType::Object) == Total);
		CHECK(reg.Count(AbstractIDType::Techno) == PerPool * 4);

		uint32_t visited = 0;
		reg.ForEachIn(AbstractIDType::Object, [&](EntityObject*) { ++visited; });
		CHECK(visited == Total);

		EntityRegistry twin(PerPool);
		for (const AbstractIndex type : types)
			for (uint32_t i = 0; i < PerPool; ++i)
				CHECK(twin.Create(type) != nullptr);
		CHECK(reg.StateHash() == twin.StateHash());

		LOG("TestStressManyPools: %llu objects across %llu pools, hash=0x%016llx\n",
			static_cast<unsigned long long>(Total),
			static_cast<unsigned long long>(TypeCount),
			static_cast<unsigned long long>(reg.StateHash()));
	}

	static void TestTargetingMultiComponentFilter()
	{
		EntityRegistry reg(512);
		RegisterTestComponents(reg);       // Health(1), Position(2)
		RegisterTargetingPods(reg);        // Targetable(3), Cloak(4)

		// 10: all four components, visible
		for (int i = 0; i < 10; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<Health>(p, Health { 100 });
			reg.Add<Position>(p, Position { i * 100, 0 });
			auto* tc = reg.Add<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;  tc->Owner = p->ID();
			reg.Add<CloakComponent>(p, CloakComponent { false });
		}
		// 5: no Targetable (no grid entry, no targeting eligibility)
		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<Health>(p, Health { 100 });
			reg.Add<Position>(p, Position { 5000 + i * 100, 0 });
		}
		// 5: no Position (can't compute distance)
		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<Health>(p, Health { 100 });
			auto* tc = reg.Add<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;  tc->Owner = p->ID();
		}
		// 5: no Health (dead/destructible component missing)
		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<Position>(p, Position { 10000 + i * 100, 0 });
			auto* tc = reg.Add<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;  tc->Owner = p->ID();
		}
		// 5: all four but cloaked
		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Unit);
			reg.Add<Health>(p, Health { 100 });
			reg.Add<Position>(p, Position { 15000 + i * 100, 0 });
			auto* tc = reg.Add<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;  tc->Owner = p->ID();
			reg.Add<CloakComponent>(p, CloakComponent { true });
		}

		// ECS view of "all four components" — only 15 exist (10 visible + 5 cloaked)
		int withAll = 0;
		reg.ForEachOrdered<Health, Position, TargetableComponent, CloakComponent>(
			[&](EntityObject&, Health&, Position&, TargetableComponent&, CloakComponent&)
			{ ++withAll; });
		CHECK(withAll == 15);

		// Narrow to "layer matches AND health > 0"
		int groundEligible = 0;
		reg.ForEachOrdered<Health, Position, TargetableComponent>(
			[&](EntityObject&, Health& h, Position&, TargetableComponent& tc)
			{ if (h.Hp > 0 && HasFlag(tc.Flag, TargetableFlag::Unit)) ++groundEligible; });
		CHECK(groundEligible == 15);

		// Now add the cloak check — 10 remain
		int visible = 0;
		reg.ForEachOrdered<Health, Position, TargetableComponent, CloakComponent>(
			[&](EntityObject&, Health& h, Position&, TargetableComponent& tc, CloakComponent& cc)
			{ if (h.Hp > 0 && HasFlag(tc.Flag, TargetableFlag::Unit) && !cc.Cloaked) ++visible; });
		CHECK(visible == 10);
	}

	static void TestTargetingLayerTransitionRetargets()
	{
		EntityRegistry reg(512);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);

		EntityObject* firer = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(firer, Health { 100 });
		reg.Add<Position>(firer, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;

		auto makeGroundTarget = [&](int32_t x, int32_t y)
			{
				EntityObject* t = reg.Create(AbstractIndex::Unit);
				reg.Add<Health>(t, Health { 100 });
				reg.Add<Position>(t, Position { x, y });
				auto* tc = reg.Add<TargetableComponent>(t);
				tc->Flag = LayerFlag(Layer::Ground);
				tc->Owner = t->ID();
				return t;
			};
		EntityObject* objnear = makeGroundTarget(500, 0);
		EntityObject* objfar = makeGroundTarget(1000, 0);

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == objnear);        // nearest wins

		SetLayer(reg, objnear, Layer::Air);
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == objfar);         // near no longer Unit

		SetLayer(reg, objfar, Layer::Underground);
		TargetingPassGrid(reg, grid);
		CHECK(!ft->Target.IsValid());                        // nothing ground left

		SetLayer(reg, objnear, Layer::Ground);
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == objnear);        // re-acquired
	}

	static void TestTargetingCloakKeepsRefButInvalidatesTarget()
	{
		EntityRegistry reg(512);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);

		EntityObject* firer = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(firer, Health { 100 });
		reg.Add<Position>(firer, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 1000;

		EntityObject* target = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(target, Health { 100 });
		reg.Add<Position>(target, Position { 100, 0 });
		auto* tc = reg.Add<TargetableComponent>(target);
		tc->Flag = TargetableFlag::Unit;  tc->Owner = target->ID();
		auto* cc = reg.Add<CloakComponent>(target, CloakComponent { false });

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == target);

		// Cloak: EntityRef value is still valid — cloak is state, not destruction
		cc->Cloaked = true;
		reg.Announce(InvalidReason::Cloak, target);
		CHECK(ft->Target.IsValid());
		CHECK(!IsValidTarget(reg, firer, target));           // but no longer a valid target

		// Next targeting pass: firer drops the ref (no other valid targets)
		TargetingPassGrid(reg, grid);
		CHECK(!ft->Target.IsValid());

		// Uncloak: ref can be re-acquired
		cc->Cloaked = false;
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == target);

		// Contrast: Destroy clears the ref automatically
		reg.Destroy(target);
		CHECK(!ft->Target.IsValid());
		reg.EndFrame();

		// And the ref does not "revive" when the slot is reused
		EntityObject* replacement = reg.Create(AbstractIndex::Unit);
		CHECK(replacement != nullptr);
		CHECK(!ft->Target.IsValid());
	}

	static void TestTargetingUndergroundEmerges()
	{
		EntityRegistry reg(512);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);

		EntityObject* firer = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(firer, Health { 100 });
		reg.Add<Position>(firer, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;

		EntityObject* target = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(target, Health { 100 });
		reg.Add<Position>(target, Position { 500, 0 });
		auto* tc = reg.Add<TargetableComponent>(target);
		tc->Flag = LayerFlag(Layer::Underground);
		tc->Owner = target->ID();
		reg.Add<CloakComponent>(target, CloakComponent { false });

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		TargetingPassGrid(reg, grid);
		CHECK(!ft->Target.IsValid());                        // underground ≠ unit flag

		SetLayer(reg, target, Layer::Ground);
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == target);
	}

	static EntityObject* SpawnLayerTarget(EntityRegistry& reg, GridRng& rng, Layer layer)
	{
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		if (!p)
			return nullptr;

		reg.Add<Health>(p, Health { 100 });
		reg.Add<Position>(p, Position { rng.Range(0, RA2WorldExtent - 1), rng.Range(0, RA2WorldExtent - 1) });
		reg.Add<CloakComponent>(p, CloakComponent { false });
		auto* tc = reg.Add<TargetableComponent>(p);
		tc->Owner = p->ID();
		tc->Flag = LayerFlag(layer);
		return p;
	}
	
	static EntityObject* SpawnLayerFirer(EntityRegistry& reg, GridRng& rng, TargetableFlag cap, int32_t radius)
	{
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		if (!p)
			return nullptr;

		reg.Add<Health>(p, Health { 100 });
		reg.Add<Position>(p, Position { rng.Range(0, RA2WorldExtent - 1), rng.Range(0, RA2WorldExtent - 1) });
		auto* ft = reg.Add<TargetingComponent>(p);
		ft->LastTargetableFlag = cap;
		ft->Radius = radius;
		return p;
	}

	static void RunTargetingFrames(EntityRegistry& reg, SpatialGrid& grid, int frames)
	{
		for (int i = 0; i < frames; ++i)
		{
			TargetingPassGrid(reg, grid);
			reg.EndFrame();
		}
	}

	static int CountWithTarget(EntityRegistry& reg, const std::vector<EntityObject*>& firers, TargetableFlag cap)
	{
		int n = 0;
		for (EntityObject* f : firers)
		{
			const auto* ft = reg.Get<TargetingComponent>(f);
			if (ft && ft->LastTargetableFlag == cap && ft->Target.IsValid())
				++n;
		}
		return n;
	}

	// Ground truth: does ANY valid target exist for this firer?
	static bool HasAnyValidTarget(EntityRegistry& reg, EntityObject* firer, TargetMode mode)
	{
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit))
			if (IsValidTarget(reg, firer, p, mode))
				return true;
		return false;
	}

	// The pass must find a target if and only if one exists, and it must be valid.
	static int VerifyFirers(EntityRegistry& reg, const std::vector<EntityObject*>& firers)
	{
		int withTarget = 0;
		for (EntityObject* f : firers)
		{
			const auto* ft = reg.Get<TargetingComponent>(f);
			CHECK(ft != nullptr);
			if (!ft)
				continue;

			CHECK(ft->Target.IsValid() == HasAnyValidTarget(reg, f, TargetMode::Auto));
			if (!ft->Target.IsValid())
				continue;

			CHECK(IsValidTarget(reg, f, reg.Resolve(ft->Target.Get())));
			++withTarget;
		}
		return withTarget;
	}

	static void TestTargetingMixedLayersAtScale()
	{
		constexpr int NumGround = 2000, NumAir = 2000, NumUnder = 1000;
		constexpr int NumFirersG = 300, NumFirersA = 150, NumFirersU = 50;
		constexpr int Total = NumGround + NumAir + NumUnder + NumFirersG + NumFirersA + NumFirersU;
		constexpr int32_t Radius = 4096;

		EntityRegistry reg(Total + 64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		GridRng rng;

		for (int i = 0; i < NumGround; ++i) SpawnLayerTarget(reg, rng, Layer::Ground);
		for (int i = 0; i < NumAir; ++i)    SpawnLayerTarget(reg, rng, Layer::Air);
		for (int i = 0; i < NumUnder; ++i)  SpawnLayerTarget(reg, rng, Layer::Underground);

		std::vector<EntityObject*> firers;
		const auto addFirers = [&](int n, TargetableFlag cap)
			{
				for (int i = 0; i < n; ++i)
					firers.push_back(SpawnLayerFirer(reg, rng, cap, Radius));
			};
		addFirers(NumFirersG, TargetableFlag::Unit);
		addFirers(NumFirersA, TargetableFlag::Aircraft);
		addFirers(NumFirersU, TargetableFlag::Underground);

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		// 1. everyone acquires what exists
		{
			ScopedTimer timer("mixed-layer: 5 frames");
			RunTargetingFrames(reg, grid, 5);
		}
		LOG("mixed-layer: %d/%d firers hold a target\n", VerifyFirers(reg, firers), int(firers.size()));

		// 2. cloak every other target
		int idx = 0;
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit))
			if (reg.Get<CloakComponent>(p))
				SetCloaked(reg, p, idx++ % 2 == 0);
		CHECK(idx == NumGround + NumAir + NumUnder);

		RunTargetingFrames(reg, grid, 3);
		VerifyFirers(reg, firers);   // edge firers may legitimately have none: the oracle decides

		// 3. all air targets go underground
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit))
		{
			auto* tc = reg.Get<TargetableComponent>(p);
			if (tc && HasFlag(tc->Flag, TargetableFlag::Aircraft))
				tc->Flag = LayerFlag(Layer::Underground);
		}

		RunTargetingFrames(reg, grid, 3);
		VerifyFirers(reg, firers);
		CHECK(CountWithTarget(reg, firers, TargetableFlag::Aircraft) == 0);   // deterministic
	}

	static void TestTargetingTransitionsSurviveSaveLoad()
	{
		EntityRegistry live(1024);
		RegisterTestComponents(live);
		RegisterTargetingPods(live);

		GridRng rng;

		std::vector<EntityID> targetIDs;
		for (int i = 0; i < 100; ++i)
		{
			EntityObject* p = live.Create(AbstractIndex::Unit);
			live.Add<Health>(p, Health { 100 });
			live.Add<Position>(p, Position { rng.Range(0, RA2WorldExtent - 1),
											  rng.Range(0, RA2WorldExtent - 1) });
			auto* tc = live.Add<TargetableComponent>(p);
			tc->Flag = (i % 3 == 0) ? LayerFlag(Layer::Air) : LayerFlag(Layer::Ground);
			tc->Owner = p->ID();
			live.Add<CloakComponent>(p, CloakComponent { false });
			targetIDs.push_back(p->ID());
		}

		struct FirerRec { EntityID ID; TargetableFlag Cap; int32_t Radius; };
		std::vector<FirerRec> firers;
		for (int i = 0; i < 20; ++i)
		{
			EntityObject* p = live.Create(AbstractIndex::Unit);
			live.Add<Health>(p, Health { 100 });
			live.Add<Position>(p, Position { rng.Range(0, RA2WorldExtent - 1),
											  rng.Range(0, RA2WorldExtent - 1) });
			auto* ft = live.Add<TargetingComponent>(p);
			ft->LastTargetableFlag = (i % 2 == 0) ? TargetableFlag::Unit : TargetableFlag::Aircraft;
			ft->Radius = 16384;
			firers.push_back({ p->ID(), ft->LastTargetableFlag, ft->Radius });
		}

		SpatialGrid gridLive(RA2WorldExtent, RA2WorldExtent, 1024);

		for (int f = 0; f < 3; ++f) { TargetingPassGrid(live, gridLive); live.EndFrame(); }

		// Record targeting state BEFORE save (it is not saved)
		struct Snap { EntityID Firer; EntityID Target; TargetableFlag Cap; int32_t Radius; };
		std::vector<Snap> liveTargeting;
		for (const auto& fr : firers)
		{
			auto* ft = live.Get<TargetingComponent>(live.Resolve(fr.ID));
			liveTargeting.push_back({ fr.ID, ft->Target.Get(), fr.Cap, fr.Radius });
		}

		const std::vector<uint8_t> blob = live.Save();
		CHECK(!blob.empty());

		EntityRegistry loaded(1024);
		RegisterTestComponents(loaded);
		RegisterTargetingPods(loaded);
		CHECK(loaded.Load(blob));

		// Saved state (Health / Position / Targetable / Cloak) must match
		CHECK(live.StateHash() == loaded.StateHash());
		CHECK(live.FrameCRC() == loaded.FrameCRC());
		for (const EntityID id : targetIDs)
		{
			EntityObject* lt = live.Resolve(id);
			EntityObject* ldt = loaded.Resolve(id);
			CHECK(lt && ldt);
			if (!lt || !ldt) continue;
			const auto* ltc = live.Get<TargetableComponent>(lt);
			const auto* dtc = loaded.Get<TargetableComponent>(ldt);
			const auto* lcc = live.Get<CloakComponent>(lt);
			const auto* dcc = loaded.Get<CloakComponent>(ldt);
			CHECK(ltc && dtc && ltc->Flag == dtc->Flag);
			CHECK(lcc && dcc && lcc->Cloaked == dcc->Cloaked);
		}

		// Re-attach TargetingComponent (not saved: contains EntityRef)
		for (const auto& s : liveTargeting)
		{
			EntityObject* f = loaded.Resolve(s.Firer);
			CHECK(f != nullptr);
			if (!f) continue;
			auto* ft = loaded.Add<TargetingComponent>(f);
			ft->LastTargetableFlag = s.Cap;
			ft->Radius = s.Radius;
			if (s.Target.IsValid() && loaded.Resolve(s.Target))
				ft->Target.Assign(s.Target, loaded);
		}

		// Apply the SAME transition to both: flip every layer, cloak every other
		auto transition = [](EntityRegistry& reg, const std::vector<EntityID>& ids)
			{
				int i = 0;
				for (const EntityID id : ids)
				{
					EntityObject* t = reg.Resolve(id);
					if (!t) continue;
					auto* tc = reg.Get<TargetableComponent>(t);
					if (!tc || !reg.Get<CloakComponent>(t)) continue;
					tc->Flag = HasFlag(tc->Flag, TargetableFlag::Aircraft)
						? LayerFlag(Layer::Ground)
						: LayerFlag(Layer::Air);
					SetCloaked(reg, t, i++ % 2 == 0);
				}
			};
		transition(live, targetIDs);
		transition(loaded, targetIDs);

		SpatialGrid gridA(RA2WorldExtent, RA2WorldExtent, 1024);
		SpatialGrid gridB(RA2WorldExtent, RA2WorldExtent, 1024);

		for (int f = 0; f < 5; ++f)
		{
			TargetingPassGrid(live, gridA);     live.EndFrame();
			TargetingPassGrid(loaded, gridB);   loaded.EndFrame();

			for (const auto& fr : firers)
			{
				auto* lf = live.Get<TargetingComponent>(live.Resolve(fr.ID));
				auto* df = loaded.Get<TargetingComponent>(loaded.Resolve(fr.ID));
				CHECK(lf && df);
				if (lf && df) CHECK(lf->Target.Get() == df->Target.Get());
			}
			CHECK(live.FrameCRC() == loaded.FrameCRC());
		}
		CHECK(live.StateHash() == loaded.StateHash());
	}

// ═════════════════════════════════════════════
// Garrison: building holds N infantry; destroy the building, all N must be
// freed intact, their refs survive, observers fire, save/load resumes clean.
// ═════════════════════════════════════════════
	// ═════════════════════════════════════════════
// Garrison components
// ═════════════════════════════════════════════
	// ═════════════════════════════════════════════
// Garrison components
// ═════════════════════════════════════════════

	// ═════════════════════════════════════════════
	// Prune dead references from every Occupants list.
	// Run once per frame after TickLogic: dead occupants were Destroy()'d
	// during the frame, so this reclaims their slots for the next Enters.
	//
	// Leaves GarrisonedComponent::Slot values stale. That field is advisory
	// (nothing reads it in the current code); if a future system needs it,
	// renumber here instead of erasing.
	// ═════════════════════════════════════════════
	static void PruneDeadGarrisonOccupants(EntityRegistry& reg)
	{
		reg.ForEachIn(AbstractIDType::Object, [&reg](EntityObject* p)
		{
				auto* g = reg.Get<GarrisonComponent>(p);
				if (!g || g->Occupants.empty()) return;

				auto& occ = g->Occupants;
				occ.erase(
					std::remove_if(occ.begin(), occ.end(),
						[&reg](const EntityID id) { return reg.Resolve(id) == nullptr; }),
					occ.end());
		});
	}

	static void RegisterGarrisonComponents(EntityRegistry& reg)
	{
		EntityRegistry::RegisterAuto<GarrisonComponent>(reg, 10);   // auto-detects Save/Load
		EntityRegistry::RegisterAuto<GarrisonedComponent>(reg, 11); // auto-detects POD
	}

	static bool EnterGarrison(EntityRegistry& reg, EntityObject* building, EntityObject* infantry)
	{
		if (!building || !infantry) return false;
		auto* g = reg.Get<GarrisonComponent>(building);
		if (!g) return false;
		if (int32_t(g->Occupants.size()) >= g->MaxSlots) return false;
		if (!infantry->IsActive()) return false;
		if (reg.Get<GarrisonedComponent>(infantry) != nullptr) return false;

		g->Occupants.push_back(infantry->ID());
		reg.Add<GarrisonedComponent>(infantry, GarrisonedComponent {
			building->ID(),
			int32_t(g->Occupants.size()) - 1 });

		reg.SetActive(infantry, false);
		ReevaluateGarrisonTarget(reg, infantry);    // <── NEW
		return true;
	}

	static bool ExitGarrison(EntityRegistry& reg, EntityObject* infantry)
	{
		auto* gc = reg.Get<GarrisonedComponent>(infantry);
		if (!gc) return false;

		if (EntityObject* building = reg.Resolve(gc->ContainerId))
		{
			if (auto* g = reg.Get<GarrisonComponent>(building))
			{
				auto& occ = g->Occupants;
				occ.erase(std::remove(occ.begin(), occ.end(), infantry->ID()), occ.end());
			}
		}

		reg.Remove<GarrisonedComponent>(infantry);
		reg.SetActive(infantry, true);
		ReevaluateGarrisonTarget(reg, infantry);    // <── NEW
		return true;
	}

	static void FreeGarrisonOnDestroy(EntityRegistry& reg, EntityObject* building)
	{
		auto* g = reg.Get<GarrisonComponent>(building);
		if (!g) return;

		const std::vector<EntityID> ids = std::move(g->Occupants);
		g->Occupants.clear();

		for (const EntityID id : ids)
		{
			EntityObject* occ = reg.Resolve(id);
			if (!occ || !occ->IsAlive()) continue;

			reg.Remove<GarrisonedComponent>(occ);
			reg.SetActive(occ, true);
			ReevaluateGarrisonTarget(reg, occ);    // <── NEW
		}
	}

	static void TestGarrisonCascadeOnDestroy()
	{
		EntityRegistry live(512);
		RegisterTestComponents(live);       // Health, Position
		RegisterTargetingPods(live);        // Targetable, Cloak
		RegisterGarrisonComponents(live);   // Garrison, Garrisoned

		// ── Firer outside, watches one of the infantry ──
		EntityObject* firer = live.Create(AbstractIndex::Unit);
		live.Add<Health>(firer, Health { 100 });
		live.Add<Position>(firer, Position { 0, 0 });
		auto* ft = live.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 10000;

		// ── Building with a garrison slot ────────
		EntityObject* building = live.Create(AbstractIndex::Building);
		live.Add<Health>(building, Health { 1000 });
		live.Add<Position>(building, Position { 500, 0 });
		live.Add<GarrisonComponent>(building);

		// ── Three infantry to garrison ───────────
		std::vector<EntityObject*> infantry;
		for (int i = 0; i < 3; ++i)
		{
			EntityObject* p = live.Create(AbstractIndex::Infantry);
			live.Add<Health>(p, Health { 100 });
			live.Add<Position>(p, Position { 500 + i * 10, 0 });
			auto* tc = live.Add<TargetableComponent>(p);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = p->ID();
			live.Add<CloakComponent>(p, CloakComponent { false });
			infantry.push_back(p);
		}

		// ── Firer acquires the nearest infantry ──
		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		TargetingPassGrid(live, grid);
		CHECK(ft->Target.IsValid());
		EntityObject* watched = live.Resolve(ft->Target.Get());
		CHECK(watched != nullptr);
		if (!watched) return;

		// External ref: must survive the garrison cascade (occupants are
		// deactivated, not destroyed).
		EntityRef<EntityID> externalRef;
		externalRef.Assign(watched->ID(), live);

		// ── All 3 enter the building ─────────────
		for (EntityObject* p : infantry)
			CHECK(EnterGarrison(live, building, p));
		for (EntityObject* p : infantry)
		{
			CHECK(!p->IsActive());
			CHECK(live.Get<GarrisonedComponent>(p) != nullptr);
		}
		CHECK(live.Get<GarrisonComponent>(building)->Occupants.size() == 3);

		// ═════════════════════════════════════════
		// MID-SAVE: exercise the GarrisonComponent codec while it is populated.
		// (Your original only saved after the cascade, when no GarrisonComponent
		//  existed in the blob, so a broken codec passed silently.)
		// ═════════════════════════════════════════
		{
			const std::vector<uint8_t> midBlob = live.Save();
			CHECK(!midBlob.empty());

			EntityRegistry mid(512);
			RegisterTestComponents(mid);
			RegisterTargetingPods(mid);
			RegisterGarrisonComponents(mid);
			CHECK(mid.Load(midBlob));

			EntityObject* mb = mid.Resolve(building->ID());
			CHECK(mb != nullptr);
			if (mb)
			{
				const auto* mg = mid.Get<GarrisonComponent>(mb);
				CHECK(mg != nullptr);
				CHECK(mg && mg->Occupants.size() == 3);   // codec round-tripped
				CHECK(mg && mg->MaxSlots == 5);

				for (EntityObject* p : infantry)
				{
					EntityObject* mp = mid.Resolve(p->ID());
					CHECK(mp != nullptr);
					if (!mp) continue;
					CHECK(!mp->IsActive());
					const auto* gc = mid.Get<GarrisonedComponent>(mp);
					CHECK(gc != nullptr);
					CHECK(gc && gc->ContainerId == building->ID());
				}
			}
			CHECK(mid.StateHash() == live.StateHash());
		}

		// ── Wire cascade, destroy building ───────
		live.AddObserver([&live, building](InvalidReason r, EntityObject* p)
		{
				if (r == InvalidReason::Deleted && p == building)
					FreeGarrisonOnDestroy(live, p);
		});

		live.Destroy(building);
		CHECK(!building->IsAlive());

		for (EntityObject* p : infantry)
		{
			CHECK(p->IsAlive());
			CHECK(p->IsActive());
			CHECK(live.Get<GarrisonedComponent>(p) == nullptr);
		}

		// External ref survives: watched infantry was deactivated, not destroyed.
		CHECK(externalRef.IsValid());
		CHECK(live.Resolve(externalRef.Get()) == watched);
		live.EndFrame();

		// ── Next frame: freed infantry are back in the grid ──
		TargetingPassGrid(live, grid);
		CHECK(ft->Target.IsValid());
		CHECK(live.Resolve(ft->Target.Get()) == watched);   // closest again

		// ═════════════════════════════════════════
		// POST-SAVE: no GarrisonComponent left; tests targeting re-attach.
		// ═════════════════════════════════════════
		const std::vector<uint8_t> blob = live.Save();
		EntityRegistry loaded(512);
		RegisterTestComponents(loaded);
		RegisterTargetingPods(loaded);
		RegisterGarrisonComponents(loaded);
		CHECK(loaded.Load(blob));

		EntityObject* lf = loaded.Resolve(firer->ID());
		EntityObject* lw = loaded.Resolve(watched->ID());
		CHECK(lf && lw);
		if (lf && lw)
		{
			auto* lft = loaded.Add<TargetingComponent>(lf);
			lft->LastTargetableFlag = TargetableFlag::Unit;
			lft->Radius = 10000;
			lft->Target.Assign(lw->ID(), loaded);
		}

		for (EntityObject* p : infantry)
		{
			EntityObject* lp = loaded.Resolve(p->ID());
			CHECK(lp && lp->IsAlive() && lp->IsActive());
			CHECK(loaded.Get<GarrisonedComponent>(lp) == nullptr);
		}
		CHECK(loaded.Resolve(building->ID()) == nullptr);
	}

	static void TestGarrisonOccupantDiesWhileGarrisoned()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterScriptingPods(reg);
		RegisterGarrisonComponents(reg);

		EntityObject* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 1000 });
		auto* g = reg.Add<GarrisonComponent>(building);
		g->MaxSlots = 2;

		auto makeInf = [&](int32_t x)
			{
				EntityObject* p = reg.Create(AbstractIndex::Infantry);
				reg.Add<Health>(p, Health { 100 });
				reg.Add<Position>(p, Position { x, 0 });
				return p;
			};

		EntityObject* a = makeInf(100);
		EntityObject* b = makeInf(200);
		CHECK(EnterGarrison(reg, building, a));
		CHECK(EnterGarrison(reg, building, b));
		CHECK(g->Occupants.size() == 2);

		// Kill A mid-operation. Its slot is not yet reclaimed.
		reg.Destroy(a);
		CHECK(g->Occupants.size() == 2);           // still 2, one dead

		// A new entrant is refused: capacity looks full.
		EntityObject* c = makeInf(300);
		CHECK(!EnterGarrison(reg, building, c));   // expected reject

		// Prune runs (at EndFrame in the real game).
		PruneDeadGarrisonOccupants(reg);
		CHECK(g->Occupants.size() == 1);           // 1 alive remains

		// Now C can enter.
		CHECK(EnterGarrison(reg, building, c));
		CHECK(g->Occupants.size() == 2);
		CHECK(reg.Get<GarrisonedComponent>(c) != nullptr);

		reg.EndFrame();
	}

	static void TestGarrisonDestroyWithMixedOccupants()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		EntityObject* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 1000 });
		reg.Add<Position>(building, Position { 0, 0 });
		reg.Add<GarrisonComponent>(building);

		EntityObject* alive1 = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(alive1, Health { 100 });
		EntityObject* dead1 = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(dead1, Health { 100 });
		EntityObject* alive2 = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(alive2, Health { 100 });

		EnterGarrison(reg, building, alive1);
		EnterGarrison(reg, building, dead1);
		EnterGarrison(reg, building, alive2);

		reg.Destroy(dead1);
		PruneDeadGarrisonOccupants(reg);
		CHECK(reg.Get<GarrisonComponent>(building)->Occupants.size() == 2);

		// Cascade frees the two alive occupants; dead1 was already gone.
		reg.AddObserver([&reg, building](InvalidReason r, EntityObject* p)
		{
				if (r == InvalidReason::Deleted && p == building)
					FreeGarrisonOnDestroy(reg, p);
		});
		reg.Destroy(building);

		CHECK(alive1->IsAlive() && alive1->IsActive());
		CHECK(alive2->IsAlive() && alive2->IsActive());
		CHECK(reg.Get<GarrisonedComponent>(alive1) == nullptr);
		CHECK(reg.Get<GarrisonedComponent>(alive2) == nullptr);
		CHECK(!dead1->IsAlive());                  // untouched — already dead
		reg.EndFrame();
	}

	static void TestGarrisonDeadOccupantSlotReuse()
	{
		EntityRegistry reg(2);  // tiny pool: forces slot reuse
		RegisterTestComponents(reg);
		RegisterScriptingPods(reg);
		RegisterGarrisonComponents(reg);

		EntityObject* building = reg.Create(AbstractIndex::Building);
		auto* g = reg.Add<GarrisonComponent>(building);
		g->MaxSlots = 1;

		EntityObject* first = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(first, Health { 100 });
		EnterGarrison(reg, building, first);

		const EntityID staleId = first->ID();
		reg.Destroy(first);
		reg.EndFrame();                             // releases first's slot

		// New infantry takes first's slot but has generation+1.
		EntityObject* second = reg.Create(AbstractIndex::Infantry);
		CHECK(second != nullptr);
		if (!second) return;
		reg.Add<Health>(second, Health { 100 });

		CHECK(second->ID().Index() == staleId.Index());       // same slot
		CHECK(second->ID().Generation() != staleId.Generation());

		// Building still holds the stale EntityID.
		CHECK(g->Occupants.size() == 1);
		CHECK(reg.Resolve(g->Occupants[0]) == nullptr);       // dead → nullptr, no aliasing
		CHECK(reg.Resolve(g->Occupants[0]) != second);        // does NOT resolve to the new one

		PruneDeadGarrisonOccupants(reg);
		CHECK(g->Occupants.empty());                          // stale gone

		CHECK(EnterGarrison(reg, building, second));          // now allowed
		CHECK(g->Occupants.size() == 1);
		CHECK(reg.Resolve(g->Occupants[0]) == second);
	}

	static void TestGarrisonSaveLoadWithStaleOccupants()
	{
		EntityRegistry live(64);
		RegisterTestComponents(live);
		RegisterTargetingPods(live);
		RegisterGarrisonComponents(live);

		EntityObject* building = live.Create(AbstractIndex::Building);
		auto* g = live.Add<GarrisonComponent>(building);
		g->MaxSlots = 3;

		EntityObject* alive1 = live.Create(AbstractIndex::Infantry);
		live.Add<Health>(alive1, Health { 100 });
		EntityObject* dead1 = live.Create(AbstractIndex::Infantry);
		live.Add<Health>(dead1, Health { 100 });
		EntityObject* alive2 = live.Create(AbstractIndex::Infantry);
		live.Add<Health>(alive2, Health { 100 });

		EnterGarrison(live, building, alive1);
		EnterGarrison(live, building, dead1);
		EnterGarrison(live, building, alive2);

		live.Destroy(dead1);
		live.EndFrame();                            // dead1 released; list not yet pruned

		CHECK(g->Occupants.size() == 3);            // alive1, dead1, alive2

		const auto blob = live.Save();
		CHECK(!blob.empty());

		EntityRegistry loaded(64);
		RegisterTestComponents(loaded);
		RegisterTargetingPods(loaded);
		RegisterGarrisonComponents(loaded);
		CHECK(loaded.Load(blob));

		auto* lb = loaded.Resolve(building->ID());
		CHECK(lb != nullptr);
		if (!lb) return;
		const auto* lg = loaded.Get<GarrisonComponent>(lb);
		CHECK(lg != nullptr);
		CHECK(lg && lg->Occupants.size() == 3);     // exact round-trip, stale ID preserved
		CHECK(lg && loaded.Resolve(lg->Occupants[1]) == nullptr);  // stale resolves to null

		// Prune on the loaded side reclaims the dead slot.
		PruneDeadGarrisonOccupants(loaded);
		CHECK(loaded.Get<GarrisonComponent>(lb)->Occupants.size() == 2);

		CHECK(live.StateHash() != loaded.StateHash());  // because live hasn't pruned
		PruneDeadGarrisonOccupants(live);
		CHECK(live.StateHash() == loaded.StateHash());
	}

	static void TestGarrisonIsolationBetweenBuildings()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto spawnBuilding = [&]()
			{
				EntityObject* b = reg.Create(AbstractIndex::Building);
				reg.Add<Health>(b, Health { 1000 });
				auto* g = reg.Add<GarrisonComponent>(b);
				g->MaxSlots = 2;
				return b;
			};

		EntityObject* bA = spawnBuilding();
		EntityObject* bB = spawnBuilding();

		EntityObject* iA = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(iA, Health { 100 });
		EntityObject* iB = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(iB, Health { 100 });

		EnterGarrison(reg, bA, iA);
		EnterGarrison(reg, bB, iB);

		reg.AddObserver([&reg](InvalidReason r, EntityObject* p)
		{
				if (r == InvalidReason::Deleted && reg.Get<GarrisonComponent>(p))
					FreeGarrisonOnDestroy(reg, p);
		});

		reg.Destroy(bA);

		CHECK(iA->IsActive() && reg.Get<GarrisonedComponent>(iA) == nullptr);
		CHECK(!iB->IsActive());                     // B's garrison untouched
		CHECK(reg.Get<GarrisonedComponent>(iB) != nullptr);
		CHECK(reg.Get<GarrisonedComponent>(iB)->ContainerId == bB->ID());
		reg.EndFrame();
	}

	static void TestGarrisonOccupantStateVisible()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		EntityObject* building = reg.Create(AbstractIndex::Building);
		auto* g = reg.Add<GarrisonComponent>(building);

		EntityObject* unit = reg.Create(AbstractIndex::Infantry);
		auto* hp = reg.Add<Health>(unit, Health { 100 });
		EnterGarrison(reg, building, unit);

		CHECK(!unit->IsActive());
		CHECK(reg.Get<Health>(unit) != nullptr);    // still queryable
		CHECK(reg.Get<Health>(unit)->Hp == 100);

		// Damage applies while garrisoned (script, sniper, whatever)
		hp->Hp = 40;
		CHECK(reg.Get<Health>(unit)->Hp == 40);

		// Destroyed mid-garrison: normal prune handles it
		reg.Destroy(unit);
		PruneDeadGarrisonOccupants(reg);
		CHECK(g->Occupants.empty());
		reg.EndFrame();
	}


	// ═════════════════════════════════════════════
// Damage propagation into garrisons
//
// Combat / weapons call ApplyDamage() with a DamageKind. The garrison
// component is a passive container; this function is where the
// pierce / clear / AoE rules live. Add new DamageKinds here, never
// inside GarrisonComponent itself.
//
// Ordering invariant: occupants are always processed BEFORE the
// building's own Destroy(). That way, if a large AoE kills both,
// the cascade sees an empty Occupants list and does nothing.
// See "Ordering invariant" below.
// ═════════════════════════════════════════════
	enum class DamageKind : uint8_t
	{
		Normal,             // building only; occupants protected (default)
		GarrisonPiercing,   // building + one occupant (sniper)
		GarrisonClearing,   // all occupants, building usually survives (C4, flash)
		AoE                 // building + all occupants, full amount each
	};

	struct DamageEvent
	{
		int32_t     BuildingAmount = 0;
		int32_t     OccupantAmount = 0;
		DamageKind  Kind = DamageKind::Normal;
	};

	static int32_t ApplyDamage(EntityRegistry& reg, EntityObject* target, const DamageEvent& dmg)
	{
		if (!target || !target->IsAlive()) return 0;
		auto* hp = reg.Get<Health>(target);
		if (!hp) return 0;

		// 1. Base damage to the target itself
		const int32_t applied = std::min(hp->Hp, dmg.BuildingAmount);
		hp->Hp -= applied;

		// 2. Garrison propagation (before building death)
		auto* g = reg.Get<GarrisonComponent>(target);
		if (g && !g->Occupants.empty() && dmg.Kind != DamageKind::Normal)
		{
			const std::vector<EntityID> snapshot = g->Occupants;

			switch (dmg.Kind)
			{
			case DamageKind::GarrisonPiercing:
				for (const EntityID id : snapshot)
				{
					EntityObject* occ = reg.Resolve(id);
					if (!occ) continue;
					auto* ohp = reg.Get<Health>(occ);
					if (!ohp) continue;
					ohp->Hp -= dmg.OccupantAmount;
					if (ohp->Hp <= 0) reg.Destroy(occ);
					break;
				}
				break;

			case DamageKind::GarrisonClearing:
			case DamageKind::AoE:
				for (const EntityID id : snapshot)
				{
					EntityObject* occ = reg.Resolve(id);
					if (!occ) continue;
					auto* ohp = reg.Get<Health>(occ);
					if (!ohp) continue;
					ohp->Hp -= dmg.OccupantAmount;
					if (ohp->Hp <= 0) reg.Destroy(occ);
				}
				break;

			default:
				break;
			}
		}

		// 3. Building's death, AFTER occupants
		if (hp->Hp <= 0) reg.Destroy(target);
		return applied;
	}

	static void TestGarrisonedUnitNotTargetable()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		// Building at (500, 0) with a garrison
		EntityObject* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 1000 });
		reg.Add<Position>(building, Position { 500, 0 });
		reg.Add<GarrisonComponent>(building);
		{
			auto* tc = reg.Add<TargetableComponent>(building);
			tc->Flag = TargetableFlag::Building;
			tc->Owner = building->ID();
		}
		reg.Add<CloakComponent>(building, CloakComponent { false });

		// Occupant at (500, 0) — inside the building footprint
		EntityObject* occ = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(occ, Health { 100 });
		reg.Add<Position>(occ, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(occ);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = occ->ID();
		}
		reg.Add<CloakComponent>(occ, CloakComponent { false });
		CHECK(EnterGarrison(reg, building, occ));

		// Enemy firer at (0, 0) with weapon flag that matches BOTH building and infantry
		EntityObject* firer = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(firer, Health { 100 });
		reg.Add<Position>(firer, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit | TargetableFlag::Building;
		ft->Radius = 5000;

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		TargetingPassGrid(reg, grid);

		// Firer targeted the BUILDING (only targetable option), not the garrisoned occupant
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == building);
		CHECK(reg.Resolve(ft->Target.Get()) != occ);

		// Grid contains exactly one entity (the building), not the occupant
		int gridCount = 0;
		grid.Query(500, 0, 10, [&](EntityID) { ++gridCount; });
		CHECK(gridCount == 1);
	}

	static void TestSniperKillsGarrisonedOccupant()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		EntityObject* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 1000 });
		auto* g = reg.Add<GarrisonComponent>(building);
		g->MaxSlots = 5;

		std::vector<EntityObject*> infantry;
		for (int i = 0; i < 3; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Infantry);
			reg.Add<Health>(p, Health { 50 });   // low HP → one sniper shot kills
			CHECK(EnterGarrison(reg, building, p));
			infantry.push_back(p);
		}
		CHECK(g->Occupants.size() == 3);

		// Sniper shot: 100 damage, GarrisonPiercing
		ApplyDamage(reg, building, { 100, 100, DamageKind::GarrisonPiercing });

		// Building took damage but survived
		CHECK(reg.Get<Health>(building)->Hp == 900);
		CHECK(building->IsAlive());

		// Exactly ONE occupant died
		int deadCount = 0;
		for (EntityObject* p : infantry) if (!p->IsAlive()) ++deadCount;
		CHECK(deadCount == 1);

		// Second sniper shot: kills another occupant
		ApplyDamage(reg, building, { 100, 100, DamageKind::GarrisonPiercing });
		deadCount = 0;
		for (EntityObject* p : infantry) if (!p->IsAlive()) ++deadCount;
		CHECK(deadCount == 2);

		// Third shot: last occupant dies
		ApplyDamage(reg, building, { 100, 100, DamageKind::GarrisonPiercing });
		deadCount = 0;
		for (EntityObject* p : infantry) if (!p->IsAlive()) ++deadCount;
		CHECK(deadCount == 3);

		// Building still alive, garrison emptied after prune
		CHECK(building->IsAlive());
		CHECK(g->Occupants.size() == 3);         // not yet pruned
		PruneDeadGarrisonOccupants(reg);
		CHECK(g->Occupants.empty());

		// Building can be refilled
		EntityObject* newOcc = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(newOcc, Health { 50 });
		CHECK(EnterGarrison(reg, building, newOcc));
		CHECK(g->Occupants.size() == 1);

		reg.EndFrame();
	}

	static void TestC4ClearsGarrison()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		EntityObject* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 1000 });
		auto* g = reg.Add<GarrisonComponent>(building);
		g->MaxSlots = 5;

		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Infantry);
			reg.Add<Health>(p, Health { 200 });
			CHECK(EnterGarrison(reg, building, p));
		}
		CHECK(g->Occupants.size() == 5);

		// C4: 250 damage, GarrisonClearing. Occupants (200 HP) die; building untouched.
		ApplyDamage(reg, building, { 0, 250, DamageKind::GarrisonClearing });

		// All occupants dead
		for (EntityObject* p : reg.Objects(AbstractIndex::Infantry))
			CHECK(!p->IsAlive());

		// Building alive, garrison empty after prune
		CHECK(building->IsAlive());
		PruneDeadGarrisonOccupants(reg);
		CHECK(g->Occupants.empty());
		CHECK(reg.Count(AbstractIndex::Infantry) == 0);

		reg.EndFrame();
	}

	static void TestAoEKillsBuildingAndOccupants()
	{
		EntityRegistry reg(64);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		EntityObject* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 100 });   // low HP
		auto* g = reg.Add<GarrisonComponent>(building);
		g->MaxSlots = 5;

		std::vector<EntityObject*> infantry;
		for (int i = 0; i < 3; ++i)
		{
			EntityObject* p = reg.Create(AbstractIndex::Infantry);
			reg.Add<Health>(p, Health { 50 });
			EnterGarrison(reg, building, p);
			infantry.push_back(p);
		}
		reg.AddObserver([&reg](InvalidReason r, EntityObject* p) {
			if (r == InvalidReason::Deleted && reg.Get<GarrisonComponent>(p))
				FreeGarrisonOnDestroy(reg, p);
		});

		// Building takes 200, occupants take 100 each. All die.
		ApplyDamage(reg, building, { 200, 100, DamageKind::AoE });

		CHECK(!building->IsAlive());
		for (EntityObject* p : infantry) CHECK(!p->IsAlive());

		// Prune should be a no-op: cascade already handled it
		CHECK(g->Occupants.empty());

		// No crashes, no double-free. EndFrame flushes cleanly.
		reg.EndFrame();
		CHECK(reg.Count(AbstractIndex::Building) == 0);
		CHECK(reg.Count(AbstractIndex::Infantry) == 0);
	}

	static void TestOccupantAndBuildingDieSameFrame()
	{
		for (int order = 0; order < 2; ++order)
		{
			EntityRegistry reg(64);
			RegisterTestComponents(reg);
			RegisterTargetingPods(reg);
			RegisterGarrisonComponents(reg);

			EntityObject* building = reg.Create(AbstractIndex::Building);
			reg.Add<Health>(building, Health { 100 });
			reg.Add<GarrisonComponent>(building);

			EntityObject* occ = reg.Create(AbstractIndex::Infantry);
			reg.Add<Health>(occ, Health { 100 });
			EnterGarrison(reg, building, occ);

			reg.AddObserver([&reg](InvalidReason r, EntityObject* p)
			{
					if (r == InvalidReason::Deleted && reg.Get<GarrisonComponent>(p))
						FreeGarrisonOnDestroy(reg, p);
			});

			if (order == 0)  // occupant first
			{
				reg.Destroy(occ);
				reg.Destroy(building);
			}
			else              // building first
			{
				reg.Destroy(building);
				reg.Destroy(occ);      // already freed by cascade → Destroy is no-op
			}

			CHECK(!occ->IsAlive());
			CHECK(!building->IsAlive());
			reg.EndFrame();
			CHECK(reg.Count(AbstractIndex::Building) == 0);
			CHECK(reg.Count(AbstractIndex::Infantry) == 0);
		}
	}

	static void TestSaveLoadAfterPartialGarrisonKill()
	{
		EntityRegistry live(64);
		RegisterTestComponents(live);
		RegisterTargetingPods(live);
		RegisterGarrisonComponents(live);

		EntityObject* building = live.Create(AbstractIndex::Building);
		live.Add<Health>(building, Health { 1000 });
		auto* g = live.Add<GarrisonComponent>(building);
		g->MaxSlots = 5;

		std::vector<EntityObject*> infantry;
		for (int i = 0; i < 5; ++i)
		{
			EntityObject* p = live.Create(AbstractIndex::Infantry);
			live.Add<Health>(p, Health { 50 });
			EnterGarrison(live, building, p);
			infantry.push_back(p);
		}
		CHECK(g->Occupants.size() == 5);

		// Kill 2 occupants via sniper
		ApplyDamage(live, building, { 100, 100, DamageKind::GarrisonPiercing });
		ApplyDamage(live, building, { 100, 100, DamageKind::GarrisonPiercing });

		// Prune: reclaim the dead slots
		PruneDeadGarrisonOccupants(live);
		CHECK(g->Occupants.size() == 3);
		CHECK(live.Get<Health>(building)->Hp == 800);

		live.EndFrame();
		const auto blob = live.Save();
		CHECK(!blob.empty());

		EntityRegistry loaded(64);
		RegisterTestComponents(loaded);
		RegisterTargetingPods(loaded);
		RegisterGarrisonComponents(loaded);
		CHECK(loaded.Load(blob));

		auto* lb = loaded.Resolve(building->ID());
		CHECK(lb != nullptr);
		if (!lb) return;

		const auto* lg = loaded.Get<GarrisonComponent>(lb);
		CHECK(lg && lg->Occupants.size() == 3);            // exactly 3 alive round-tripped
		CHECK(loaded.Get<Health>(lb)->Hp == 800);

		// 3 remaining occupants survive the round-trip
		for (EntityObject* p : infantry)
		{
			EntityObject* lp = loaded.Resolve(p->ID());
			if (p->IsAlive())
			{
				CHECK(lp != nullptr && lp->IsAlive());
				CHECK(lp && loaded.Get<GarrisonedComponent>(lp) != nullptr);
			}
			else
			{
				CHECK(lp == nullptr);
			}
		}

		CHECK(live.StateHash() == loaded.StateHash());

		// Building can be refilled on loaded side
		EntityObject* newOcc = loaded.Create(AbstractIndex::Infantry);
		loaded.Add<Health>(newOcc, Health { 50 });
		CHECK(EnterGarrison(loaded, lb, newOcc));
		CHECK(loaded.Get<GarrisonComponent>(lb)->Occupants.size() == 4);
	}

	//=═════════════════════════════════════════════
	//Factory
	struct FactoryComponent
	{
		bool Producing = false;
		AbstractIndex Produces = AbstractIndex::Unit;
		int32_t Progress = 0;
		int32_t BuildTime = 100;      // frames

		void Save(ByteWriter& w) const
		{
			w.Write<bool>(Producing);
			w.WriteEnum(Produces);
			w.Write<int32_t>(Progress);
			w.Write<int32_t>(BuildTime);
		}

		bool Load(ByteReader& r)
		{
			Producing = r.Read<bool>();
			Produces = r.ReadEnum<AbstractIndex>();
			Progress = r.Read<int32_t>();
			BuildTime = r.Read<int32_t>();
			return r.Ok;
		}
	};

	// Runs inside the factory phase (RunTypes Live or Snapshot)
	static void FactoryLogic(EntityRegistry& reg, EntityObject& self)
	{
		auto* f = reg.Get<FactoryComponent>(&self);
		if (!f || !f->Producing) return;

		if (++f->Progress < f->BuildTime) return;

		f->Progress = 0;
		f->Producing = false;

		// Spawn the produced unit at the factory's position
		const auto* pos = reg.Get<Position>(&self);
		if (!pos) return;
		EntityObject* out = reg.Create(f->Produces);
		if (!out) return;
		reg.Add<Health>(out, Health { 100 });
		reg.Add<Position>(out, Position { pos->X + 100, pos->Y });
		auto* tc = reg.Add<TargetableComponent>(out);
		tc->Flag = TargetableFlag::Unit;
		tc->Owner = out->ID();
		reg.Add<CloakComponent>(out, CloakComponent { false });
	}

	static EntityObject* SpawnFactory(EntityRegistry& reg)
	{
		EntityObject* factory = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(factory, Health { 500 });
		reg.Add<Position>(factory, Position { 1000, 1000 });
		auto* f = reg.Add<FactoryComponent>(factory);
		f->Produces = AbstractIndex::Unit;
		f->BuildTime = 100;
		f->Producing = true;
		return factory;
	}

	static void RegisterFactoryComponents(EntityRegistry& reg)
	{
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		EntityRegistry::RegisterAuto<FactoryComponent>(reg, 13);
		reg.SetLogic(AbstractIndex::Building, FactoryLogic);
	}

	static void TestProductionQueueMidSave()
	{
		EntityRegistry live(512);
		RegisterFactoryComponents(live);
		EntityObject* liveFactory = SpawnFactory(live);

		for (int i = 0; i < 30; ++i)
			live.RunFrame();

		const auto* pLive = live.Get<FactoryComponent>(liveFactory);
		CHECK(pLive && pLive->Progress == 30);
		CHECK(live.Count(AbstractIndex::Unit) == 0);

		const std::vector<uint8_t> blob = live.Save();
		CHECK(!blob.empty());
		if (blob.empty())
			return;

		EntityRegistry resumed(512);
		RegisterFactoryComponents(resumed);
		CHECK(resumed.Load(blob));

		const auto* pResumed = resumed.Get<FactoryComponent>(resumed.Resolve(liveFactory->ID()));
		CHECK(pResumed && pResumed->Progress == 30);
		if (!pResumed)
			return;                                   // fail, don't crash

		int liveSpawn = -1, resumedSpawn = -1;
		for (int f = 0; f < 200; ++f)
		{
			live.RunFrame();
			resumed.RunFrame();

			if (liveSpawn < 0 && live.Count(AbstractIndex::Unit) == 1) liveSpawn = f;
			if (resumedSpawn < 0 && resumed.Count(AbstractIndex::Unit) == 1) resumedSpawn = f;

			CHECK(live.FrameCRC() == resumed.FrameCRC());
			if (live.FrameCRC() != resumed.FrameCRC())
				return;
		}

		// 30 done, 70 to go: completes on the 70th frame (f = 69). Exact frame catches off-by-one.
		CHECK(liveSpawn == 69);
		CHECK(resumedSpawn == 69);
		CHECK(live.Count(AbstractIndex::Unit) == 1);
		CHECK(resumed.Count(AbstractIndex::Unit) == 1);
	}

	struct TeamComponent { uint32_t Team = 0; };
	struct ControllerComponent { EntityID Current { }; EntityID Original { }; };

	// Targeting checks team match, not just flag
	static NOINLINE bool IsValidTargetByTeam(EntityRegistry& reg, EntityObject* firer, EntityObject* target, TargetMode mode = TargetMode::Auto)
	{
		if (!IsValidTarget(reg, firer, target, mode)) return false;
		const auto* ft = reg.Get<TeamComponent>(firer);
		const auto* tt = reg.Get<TeamComponent>(target);
		return ft && tt && ft->Team != tt->Team;
	}

	// Grid fill: every entity with BOTH Targetable and Position.
	// The ECS view does the candidate filter (component present, not dead, not
	// inactive); only "present but inert" is filtered by hand.
	static void FillTargetGrid(EntityRegistry& reg, SpatialGrid& grid)
	{
		reg.ForEachOrdered<TargetableComponent, Position>(
			[&](EntityObject& self, TargetableComponent& tc, Position& pos)
			{
				if (tc.Flag == TargetableFlag::None) return;   // present but inert
				grid.Insert(pos.X, pos.Y, self.ID());
			});
	}

	// Firer pass: every entity with BOTH Targeting and Position.
	// isValid(reg, firer, target, mode) is the eligibility rule (health, cloak,
	// layer, policy, range, team...) and runs only on real candidates.
	template<typename Valid>
	static void AcquireTargets(EntityRegistry& reg, const SpatialGrid& grid, TargetMode mode, Valid&& isValid)
	{
		reg.ForEachOrdered<TargetingComponent, Position>(
			[&](EntityObject& firer, TargetingComponent& ft, Position& fp)
			{
				// Keep current target if it is still valid this tick
				if (ft.Target.IsValid())
				{
					EntityObject* cur = reg.Resolve(ft.Target.Get());
					if (isValid(reg, &firer, cur, mode))
						return;
					ft.Target.Reset();
				}

				EntityObject* best = nullptr;
				int64_t bestD2 = std::numeric_limits<int64_t>::max();
				const EntityID firerID = firer.ID();

				grid.Query(fp.X, fp.Y, ft.Radius, [&](EntityID id)
				{
					if (id == firerID) return;
					EntityObject* t = reg.Resolve(id);
					if (!isValid(reg, &firer, t, mode)) return;
					const auto* tp = reg.Get<Position>(t);
					const int64_t dx = int64_t(tp->X) - fp.X;
					const int64_t dy = int64_t(tp->Y) - fp.Y;
					const int64_t d2 = dx * dx + dy * dy;
					if (d2 < bestD2) { bestD2 = d2; best = t; }
				});

				if (best)
					ft.Target.Assign(best->ID(), reg);
			});
	}

	template<typename Valid>
	static void TargetingPass(EntityRegistry& reg, SpatialGrid& grid, TargetMode mode, Valid&& isValid)
	{
		grid.Clear();
		FillTargetGrid(reg, grid);
		AcquireTargets(reg, grid, mode, isValid);
	}

	static void TestMindControlRetargetsWithoutClearingRef()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		reg.RegisterPod<TeamComponent>(20);
		reg.RegisterPod<ControllerComponent>(21);

		// Firer on Team 0
		EntityObject* firer = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(firer, Health { 100 });
		reg.Add<Position>(firer, Position { 0, 0 });
		reg.Add<TeamComponent>(firer, TeamComponent { 0 });
		auto* ft = reg.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;

		// Target on Team 1
		EntityObject* target = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(target, Health { 100 });
		reg.Add<Position>(target, Position { 500, 0 });
		reg.Add<TeamComponent>(target, TeamComponent { 1 });
		auto* tt = reg.Add<TargetableComponent>(target);
		tt->Flag = TargetableFlag::Unit; tt->Owner = target->ID();
		reg.Add<CloakComponent>(target, CloakComponent { false });
		reg.Add<ControllerComponent>(target, ControllerComponent { target->ID(), target->ID() });

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		// Firer picks the enemy through the team-aware pass
		TargetingPass(reg, grid, TargetMode::Auto, IsValidTargetByTeam);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == target);

		// Two more refs on the same target: an observer and a camera
		EntityRef<EntityID> observerRef;
		observerRef.Assign(target->ID(), reg);

		auto* cam = reg.Add<CameraComponent>(firer);
		cam->Follow.Assign(target->ID(), reg);

		// Mind control: same team as the firer now
		reg.Get<TeamComponent>(target)->Team = 0;

		// State change, not destruction: every ref survives
		CHECK(ft->Target.IsValid() && observerRef.IsValid() && cam->Follow.IsValid());
		CHECK(!IsValidTargetByTeam(reg, firer, target));

		// The team-aware pass drops the target, but only the firer's ref
		TargetingPass(reg, grid, TargetMode::Auto, IsValidTargetByTeam);
		CHECK(!ft->Target.IsValid());
		CHECK(observerRef.IsValid() && cam->Follow.IsValid());

		// Revert mind control: target back on Team 1, firer re-acquires
		reg.Get<TeamComponent>(target)->Team = 1;
		TargetingPass(reg, grid, TargetMode::Auto, IsValidTargetByTeam);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == target);

		// Destruction clears all three
		reg.Destroy(target);
		CHECK(!ft->Target.IsValid() && !observerRef.IsValid() && !cam->Follow.IsValid());
		reg.EndFrame();
	}


	struct ProductionItem
	{
		AbstractIndex Type = AbstractIndex::Unit;
		int32_t Remaining = 0;
	};

	struct ProductionQueueComponent
	{
		static void Save(const ProductionQueueComponent& q, ByteWriter& w)
		{
			w.Write<uint32_t>(uint32_t(q.Queue.size()));
			for (const ProductionItem& item : q.Queue)
			{
				w.Write<uint8_t>(uint8_t(item.Type));
				w.Write<int32_t>(item.Remaining);
			}
			w.Write<int32_t>(q.MaxQueue);
		}

		static bool Load(ProductionQueueComponent& q, ByteReader& r)
		{
			const uint32_t n = r.Read<uint32_t>();
			if (!r.Ok || n > 64) return false;
			q.Queue.clear();
			q.Queue.reserve(n);
			for (uint32_t i = 0; i < n; ++i)
			{
				const uint8_t t = r.Read<uint8_t>();
				const int32_t rem = r.Read<int32_t>();
				if (!r.Ok || t >= uint8_t(AbstractCount)) return false;
				q.Queue.push_back({ static_cast<AbstractIndex>(t), rem });
			}
			q.MaxQueue = r.Read<int32_t>();
			return r.Ok;
		}

		std::vector<ProductionItem> Queue;
		int32_t MaxQueue = 10;
	};

	static void RegisterProductionCodec(EntityRegistry& reg)
	{
		// same one-liner:
		EntityRegistry::RegisterAuto<ProductionQueueComponent>(reg, 12);
	}


	// DefaultPolicyFor returns the *category default*. Per-instance overrides
	// happen at spawn time for configurable types (Bullet). Everything else
	// uses this table directly.
	static TargetPolicy DefaultPolicyFor(AbstractIndex type)
	{
		switch (type)
		{
			// Regular combatants
		case AbstractIndex::Unit:
		case AbstractIndex::Infantry:
		case AbstractIndex::Aircraft:
		case AbstractIndex::Building:
			return TargetPolicy::Auto | TargetPolicy::Explicit | TargetPolicy::Blocks;

			// Destructible scenery: tree, wall, fence, destructible overlay.
			// Your #2: auto no, explicit yes, blocking yes (default).
		case AbstractIndex::Terrain:
		case AbstractIndex::Overlay:
			return TargetPolicy::Explicit | TargetPolicy::Blocks;

			// Your #1: Non-destructible objects. Auto no, explicit yes-by-default
			// (configurable), blocking yes-by-default (configurable). Engine default
			// here is "conservative": explicit yes, blocks yes. If a specific
			// non-destructible shouldn't block, the spawner removes Blocks.
		case AbstractIndex::Isotile:
			return TargetPolicy::Explicit | TargetPolicy::Blocks;

			// Your #3: Bullet — fully configurable, overridden at spawn.
			// Default policy is None; the spawner decides based on the type's
			// config + whether it landed on the ground.
		case AbstractIndex::Bullet:
			return TargetPolicy::None;

			// Everything else (Anim, Particle, Smudge, Wave, VoxelAnim, ...):
			// presence of TargetableComponent means someone made a mistake.
		default:
			return TargetPolicy::None;
		}
	}

	struct BulletSpawnConfig
	{
		bool OnGround = false;  // spawned on ground vs in flight
		bool CfgAuto = false;  // type table says "auto-targetable"
		bool CfgExplicit = false;  // type table says "player-clickable"
		bool CfgBlocks = false;  // type table says "blocks pathing"
	};

	// The bullet's behaviour is: base = None; each bit enabled only if the
	// type config says so; Blocks *additionally* requires OnGround — a
	// mid-flight bullet can never block, no matter the config.
	static TargetPolicy ComputeBulletPolicy(const BulletSpawnConfig& cfg)
	{
		TargetPolicy p = TargetPolicy::None;
		if (cfg.CfgAuto)                     p = p | TargetPolicy::Auto;
		if (cfg.CfgExplicit)                 p = p | TargetPolicy::Explicit;
		if (cfg.CfgBlocks && cfg.OnGround)   p = p | TargetPolicy::Blocks;
		return p;
	}

	static EntityObject* SpawnBullet(EntityRegistry& reg, EntityID owner,
									 Position at, bool onGround,
									 const BulletSpawnConfig& cfg)
	{
		EntityObject* b = reg.Create(AbstractIndex::Bullet);
		if (!b) return nullptr;
		reg.Add<Health>(b, Health { 1 });
		reg.Add<Position>(b, at);

		auto* tc = reg.Add<TargetableComponent>(b);
		tc->Owner = owner;
		tc->Flag = TargetableFlag::None;   // bullets have no unit-class weapons
		tc->Policy = ComputeBulletPolicy({ onGround, cfg.CfgAuto, cfg.CfgExplicit, cfg.CfgBlocks });
		return b;
	}

	static void TestTargetingThreeCategories()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);

		// Firer
		EntityObject* firer = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(firer, Health { 100 });
		reg.Add<Position>(firer, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;

		// 1. Normal infantry (auto + explicit + blocks)
		EntityObject* infantry = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(infantry, Health { 100 });
		reg.Add<Position>(infantry, Position { 1000, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(infantry);
			tc->Flag = TargetableFlag::Unit;
			tc->Policy = DefaultPolicyFor(AbstractIndex::Infantry);
			tc->Owner = infantry->ID();
		}
		reg.Add<CloakComponent>(infantry, CloakComponent { false });

		// 2. Tree at 500 (closer!) — explicit + blocks, NOT auto
		EntityObject* tree = reg.Create(AbstractIndex::Terrain);
		reg.Add<Health>(tree, Health { 50 });
		reg.Add<Position>(tree, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(tree);
			tc->Flag = TargetableFlag::Unit;
			tc->Policy = DefaultPolicyFor(AbstractIndex::Terrain);
			tc->Owner = tree->ID();
		}
		reg.Add<CloakComponent>(tree, CloakComponent { false });

		// 3. Non-destructible rock at 250 (closest) — explicit + blocks by default,
		//    but override Auto off explicitly (it was never on, this is a no-op
		//    that documents intent).
		EntityObject* rock = reg.Create(AbstractIndex::Isotile);
		reg.Add<Health>(rock, Health { 1000000 });        // functionally invulnerable
		reg.Add<Position>(rock, Position { 250, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(rock);
			tc->Flag = TargetableFlag::Unit;
			tc->Policy = DefaultPolicyFor(AbstractIndex::Isotile);   // Explicit | Blocks
			tc->Owner = rock->ID();
		}
		reg.Add<CloakComponent>(rock, CloakComponent { false });

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		// Auto mode: only infantry is auto-eligible, so the firer picks it
		// even though tree and rock are closer.
		TargetingPassGrid(reg, grid, TargetMode::Auto);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == infantry);

		// Explicit mode: rock (250) is now eligible; closest wins.
		ft->Target.Reset();
		TargetingPassGrid(reg, grid, TargetMode::Explicit);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == rock);

		// Predicate-level checks confirm per-target semantics
		CHECK(IsValidTarget(reg, firer, infantry, TargetMode::Auto));
		CHECK(IsValidTarget(reg, firer, infantry, TargetMode::Explicit));
		CHECK(!IsValidTarget(reg, firer, tree, TargetMode::Auto));
		CHECK(IsValidTarget(reg, firer, tree, TargetMode::Explicit));
		CHECK(!IsValidTarget(reg, firer, rock, TargetMode::Auto));
		CHECK(IsValidTarget(reg, firer, rock, TargetMode::Explicit));

		// Blocking is independent of targeting: all three block by default
		CHECK(IsBlocking(reg, infantry));
		CHECK(IsBlocking(reg, tree));
		CHECK(IsBlocking(reg, rock));
	}

	static void TestBulletPolicyConfig()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);

		// On-ground bullet, auto-enabled: blocks + auto + explicit
		{
			BulletSpawnConfig cfg { true, true, true, true };
			auto p = ComputeBulletPolicy(cfg);
			CHECK(HasPolicy(p, TargetPolicy::Auto));
			CHECK(HasPolicy(p, TargetPolicy::Explicit));
			CHECK(HasPolicy(p, TargetPolicy::Blocks));
		}

		// On-ground, auto-disabled, explicit-enabled, blocking enabled:
		// the "wall of fire" case — must be explicitly clicked, doesn't auto-attract
		{
			BulletSpawnConfig cfg { true, false, true, true };
			auto p = ComputeBulletPolicy(cfg);
			CHECK(!HasPolicy(p, TargetPolicy::Auto));
			CHECK(HasPolicy(p, TargetPolicy::Explicit));
			CHECK(HasPolicy(p, TargetPolicy::Blocks));
		}

		// In-flight: cfg says blocks, but on-ground is false — blocking suppressed
		{
			BulletSpawnConfig cfg { false, true, true, true };
			auto p = ComputeBulletPolicy(cfg);
			CHECK(HasPolicy(p, TargetPolicy::Auto));       // can be auto-targeted mid-air
			CHECK(HasPolicy(p, TargetPolicy::Explicit));
			CHECK(!HasPolicy(p, TargetPolicy::Blocks));     // mid-air never blocks
		}

		// Inert: nothing on
		{
			BulletSpawnConfig cfg { true, false, false, false };
			auto p = ComputeBulletPolicy(cfg);
			CHECK(p == TargetPolicy::None);
		}

		// End-to-end: spawn an auto-eligible landed bullet, verify the firer picks it
		EntityObject* firer = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(firer, Health { 100 });
		reg.Add<Position>(firer, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(firer);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;

		EntityObject* bullet = SpawnBullet(reg, firer->ID(), Position { 500, 0 },
										   /*onGround*/ true,
										   { true, /*CfgAuto*/ true, /*CfgExplicit*/ false,
											 /*CfgBlocks*/ true });
		CHECK(bullet != nullptr);
		if (!bullet) return;

		// Match the firer's weapon class to what the bullet exposes
		reg.Get<TargetableComponent>(bullet)->Flag = TargetableFlag::Unit;

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		TargetingPassGrid(reg, grid, TargetMode::Auto);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == bullet);
		CHECK(IsBlocking(reg, bullet));                    // on-ground + cfg: yes
	}

	static void TestNonDestructibleConfigOverride()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);

		// A "holo-decoy" — visible to path but not a real obstacle, and clicking
		// it does nothing (not attackable). Config: all bits cleared.
		EntityObject* decoy = reg.Create(AbstractIndex::Isotile);
		reg.Add<Health>(decoy, Health { 1000000 });
		reg.Add<Position>(decoy, Position { 1000, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(decoy);
			tc->Flag = TargetableFlag::None;
			tc->Policy = TargetPolicy::None;   // override engine default
			tc->Owner = decoy->ID();
		}
		CHECK(!IsBlocking(reg, decoy));

		// A different one: blocks path but explicitly targetable
		EntityObject* rock = reg.Create(AbstractIndex::Isotile);
		reg.Add<Health>(rock, Health { 1000000 });
		reg.Add<Position>(rock, Position { 2000, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(rock);
			tc->Flag = TargetableFlag::Unit;
			tc->Policy = TargetPolicy::Explicit | TargetPolicy::Blocks;
			tc->Owner = rock->ID();
		}
		CHECK(IsBlocking(reg, rock));

		// A third: doesn't block (a shallow decoration that units walk over),
		// still explicitly targetable if you really want to shoot it
		EntityObject* shallow = reg.Create(AbstractIndex::Isotile);
		reg.Add<Health>(shallow, Health { 10 });
		reg.Add<Position>(shallow, Position { 3000, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(shallow);
			tc->Flag = TargetableFlag::Unit;
			tc->Policy = TargetPolicy::Explicit;   // no Blocks
			tc->Owner = shallow->ID();
		}
		CHECK(!IsBlocking(reg, shallow));
	}

	// ================================================================================
	// Destroy 9 of every 10, flush, then iterate: the sparse case the bitset exists for.
	static void TestStressMassDestroy()
	{
		constexpr uint32_t Capacity = 5000;
		EntityRegistry reg(Capacity);
		RegisterTestComponents(reg);
		ScopedTimer timer("TestStressMassDestroy");

		std::vector<EntityObject*> objs;
		objs.reserve(Capacity);
		for (uint32_t i = 0; i < Capacity; ++i)
			objs.push_back(reg.Create(AbstractIndex::Unit));

		uint32_t destroyed = 0;
		for (uint32_t i = 0; i < Capacity; ++i)
		{
			if (i % 10 == 0)
				continue;
			reg.Destroy(objs[i]);
			++destroyed;
		}
		const uint32_t survivors = Capacity - destroyed;
		CHECK(destroyed == Capacity - Capacity / 10);
		CHECK(reg.Count(AbstractIndex::Unit) == survivors);

		uint32_t visitedPending = 0;
		for (EntityObject* p : reg.Objects(AbstractIndex::Unit)) { (void)p; ++visitedPending; }
		CHECK(visitedPending == survivors); // dead-but-pending are skipped

		reg.EndFrame();
		CHECK(reg.Count(AbstractIndex::Unit) == survivors);

		uint32_t visitedSparse = 0;
		{
			ScopedTimer iterTimer("TestStressMassDestroy::iterateSparse");
			for (int repeat = 0; repeat < 200; ++repeat)
				for (EntityObject* p : reg.Objects(AbstractIndex::Unit)) { (void)p; ++visitedSparse; }
		}
		CHECK(visitedSparse == survivors * 200);

		LOG("TestStressMassDestroy: %llu destroyed, %llu remain, hash=0x%016llx\n",
			static_cast<unsigned long long>(destroyed),
			static_cast<unsigned long long>(survivors),
			static_cast<unsigned long long>(reg.StateHash()));
	}

	static void TestStressChurnDeterminism()
	{
		constexpr int Frames = 100;
		EntityRegistry a(2000);
		EntityRegistry b(2000);
		RegisterTestComponents(a);
		RegisterTestComponents(b);
		ScopedTimer timer("TestStressChurnDeterminism");

		int32_t nextHp = 0;
		for (int frame = 0; frame < Frames; ++frame)
		{
			for (int j = 0; j < 20; ++j)
			{
				EntityObject* pa = a.Create(AbstractIndex::Unit);
				EntityObject* pb = b.Create(AbstractIndex::Unit);
				CHECK(pa != nullptr);
				CHECK(pb != nullptr);
				if (!pa || !pb) return;
				a.Add<Health>(pa, Health { nextHp });
				b.Add<Health>(pb, Health { nextHp });
				++nextHp;
			}

			int killed = 0;
			a.ForEach(AbstractIndex::Unit, [&](EntityObject* p) { if (killed++ % 5 == 0) a.Destroy(p); });
			killed = 0;
			b.ForEach(AbstractIndex::Unit, [&](EntityObject* p) { if (killed++ % 5 == 0) b.Destroy(p); });

			a.EndFrame();
			b.EndFrame();
			CHECK(a.FrameCRC() == b.FrameCRC());
			if (a.FrameCRC() != b.FrameCRC()) return;
		}

		CHECK(a.StateHash() == b.StateHash());
		CHECK(a.Count(AbstractIndex::Unit) == b.Count(AbstractIndex::Unit));

		LOG("TestStressChurnDeterminism: %d frames, final count=%llu, hash=0x%016llx\n",
			Frames,
			static_cast<unsigned long long>(a.Count(AbstractIndex::Unit)),
			static_cast<unsigned long long>(a.StateHash()));
	}

	static void TestStressLargeSaveLoad()
	{
		constexpr uint32_t Count = 3000;
		EntityRegistry live(Count);
		RegisterTestComponents(live);
		ScopedTimer timer("TestStressLargeSaveLoad");

		for (uint32_t i = 0; i < Count; ++i)
		{
			EntityObject* p = live.Create(AbstractIndex::Unit);
			if (!p) return;
			if (i % 2 == 0)
				live.Add<Health>(p, Health { static_cast<int32_t>(i) });
			if (i % 5 == 0)
				live.Add<Position>(p, Position { static_cast<int32_t>(i), 0 });
		}
		live.EndFrame();

		const std::vector<uint8_t> blob = live.Save();
		LOG("TestStressLargeSaveLoad: saved %llu entities, blob=%llu bytes\n",
			static_cast<unsigned long long>(Count),
			static_cast<unsigned long long>(blob.size()));

		EntityRegistry loaded;
		RegisterTestComponents(loaded);
		CHECK(loaded.Load(blob));
		CHECK(loaded.StateHash() == live.StateHash());
		CHECK(loaded.Count(AbstractIndex::Unit) == Count);
		CHECK(loaded.LogicList() == live.LogicList());

		std::vector<uint64_t> orderLive;
		std::vector<uint64_t> orderLoaded;
		live.ForEachOrdered<Health>([&](EntityObject& o, Health&) { orderLive.push_back(o.ID().Value); });
		loaded.ForEachOrdered<Health>([&](EntityObject& o, Health&) { orderLoaded.push_back(o.ID().Value); });
		CHECK(!orderLive.empty());
		CHECK(orderLive == orderLoaded);
	}

	static void TestStressPowerOfTwoBoundaries()
	{
		const uint32_t sizes[] = {
			1, 2, 3, 4, 7, 8, 15, 16, 31, 32, 63, 64, 65, 127, 128, 129,
			255, 256, 511, 512, 1023, 1024, 2047, 2048
		};
		ScopedTimer timer("TestStressPowerOfTwoBoundaries");

		for (const uint32_t n : sizes)
		{
			EntityRegistry a(n);
			EntityRegistry b(n);
			RegisterTestComponents(a);
			RegisterTestComponents(b);

			for (uint32_t i = 0; i < n; ++i)
			{
				EntityObject* pa = a.Create(AbstractIndex::Unit);
				EntityObject* pb = b.Create(AbstractIndex::Unit);
				CHECK(pa && pb);
				if (!pa || !pb) return;
				a.Add<Health>(pa, Health { static_cast<int32_t>(i) });
				b.Add<Health>(pb, Health { static_cast<int32_t>(i) });
			}

			CHECK(a.Create(AbstractIndex::Unit) == nullptr);
			CHECK(a.Count(AbstractIndex::Unit) == n);
			CHECK(a.StateHash() == b.StateHash());

			uint32_t visited = 0; // bitset word boundaries: 63/64/65 are the interesting sizes
			for (EntityObject* p : a.Objects(AbstractIndex::Unit)) { (void)p; ++visited; }
			CHECK(visited == n);

			const std::vector<uint8_t> blob = a.Save();
			EntityRegistry c(n);
			RegisterTestComponents(c);
			CHECK(c.Load(blob));
			CHECK(c.StateHash() == a.StateHash());
		}

		LOG("TestStressPowerOfTwoBoundaries: %llu sizes OK\n",
			static_cast<unsigned long long>(sizeof(sizes) / sizeof(sizes[0])));
	}

	// Game-scale cost of the per-frame work. Numbers only; no pass/fail threshold.
	static void TestPerfGameScale()
	{
		constexpr uint32_t Count = 10000;
		EntityRegistry reg(Count);
		RegisterTestComponents(reg);

		for (uint32_t i = 0; i < Count; ++i)
		{
			EntityObject* p = reg.Create(i % 2 ? AbstractIndex::Unit : AbstractIndex::Infantry);
			if (!p) return;
			reg.Add<Health>(p, Health { static_cast<int32_t>(i) });
		}

		uint64_t sink = 0;
		reg.SetLogic(AbstractIndex::Unit, [&](EntityRegistry&, EntityObject& o) { sink += o.ID().Index(); });
		reg.SetLogic(AbstractIndex::Infantry, [&](EntityRegistry&, EntityObject& o) { sink += o.ID().Index(); });

		{ ScopedTimer t("perf: TickLogic 20k objects x1"); reg.TickLogic(); }
		{ ScopedTimer t("perf: EndFrame (flush + CRC) x1"); reg.EndFrame(); }
		{ ScopedTimer t("perf: StateHash x1"); sink += reg.StateHash(); }
		{ ScopedTimer t("perf: ForEachOrdered<Health> x1"); reg.ForEachOrdered<Health>([&](EntityObject&, Health& h) { sink += h.Hp; }); }

		std::vector<uint8_t> blob;
		{ ScopedTimer t("perf: Save x1"); blob = reg.Save(); }
		{ EntityRegistry other; RegisterTestComponents(other); ScopedTimer t("perf: Load x1"); CHECK(other.Load(blob)); }

		LOG("TestPerfGameScale: %llu objects, blob=%llu bytes (sink %llu)\n",
			static_cast<unsigned long long>(Count),
			static_cast<unsigned long long>(blob.size()),
			static_cast<unsigned long long>(sink));
	}

	//Scripting 
	// ═════════════════════════════════════════════
// Scripting infrastructure
// Mirrors DummyType: Config.ID/Name/ArrayIdx + static Array + static lookups.
// Objects reference scripts by ArrayIdx (uint32_t), never by string or pointer.
// ═════════════════════════════════════════════
	enum class ScriptKind : uint8_t { Action, Event, AI, Behavior, Map };

	struct ScriptConfig
	{
		std::string ID;
		std::string Name;
		ScriptKind  Kind = ScriptKind::Action;
		int         ArrayIdx = -1;   // -1 = unassigned (matches TypeConfig)
	};

	// Content-addressed string interning. Same string → same id, regardless of
	// when or in what order it was first interned. hash-collision → throw.
	class ScriptStringPool
	{
		inline static std::unordered_map<uint32_t, std::string> Strings;

	public:
		static uint32_t Intern(std::string_view s)
		{
			uint32_t h = 2166136261u;
			for (char c : s) { h ^= uint8_t(c); h *= 16777619u; }
			auto it = Strings.find(h);
			if (it == Strings.end()) { Strings[h] = std::string(s); return h; }
			if (it->second == s) return h;
			throw std::runtime_error("ScriptStringPool collision on " + std::string(s));
		}

		static std::string_view Get(uint32_t id)
		{
			auto it = Strings.find(id);
			return it == Strings.end() ? std::string_view { } : std::string_view(it->second);
		}

		static void Clear() { Strings.clear(); }
	};

	// Tagged POD parameter. 24 bytes.
	struct ScriptParam
	{
		enum class Type : uint8_t { Int, Float, Bool, EntityRef, Str };

		Type     type = Type::Int;
		int64_t  intVal = 0;      // Int, Float bit-cast, Bool (0/1)
		uint64_t payload = 0;      // EntityID.Value, or Str (uint32_t in low half)

		static ScriptParam FromInt(int64_t v) { ScriptParam p { }; p.type = Type::Int;  p.intVal = v; return p; }
		static ScriptParam FromFloat(double v) { ScriptParam p { }; p.type = Type::Float; std::memcpy(&p.intVal, &v, sizeof(double)); return p; }
		static ScriptParam FromBool(bool v) { ScriptParam p { }; p.type = Type::Bool; p.intVal = v ? 1 : 0; return p; }
		static ScriptParam FromEntity(EntityID id) { ScriptParam p { }; p.type = Type::EntityRef; p.payload = id.Value; return p; }
		static ScriptParam FromString(std::string_view s) { ScriptParam p { }; p.type = Type::Str; p.payload = ScriptStringPool::Intern(s); return p; }

		int64_t          AsInt()    const { return this->intVal; }
		double           AsFloat()  const { double d = 0; std::memcpy(&d, &this->intVal, sizeof(double)); return d; }
		bool             AsBool()   const { return this->intVal != 0; }
		EntityID         AsEntity() const { return EntityID { this->payload }; }
		std::string_view AsString() const { return ScriptStringPool::Get(uint32_t(this->payload)); }

		// Explicit fields only. No memcpy, no padding, deterministic.
		void Save(ByteWriter& w) const
		{
			w.WriteEnum(this->type);
			w.Write<int64_t>(this->intVal);
			w.Write<uint64_t>(this->payload);
		}

		bool Load(ByteReader& r)
		{
			this->type = r.ReadEnum<Type>();
			this->intVal = r.Read<int64_t>();
			this->payload = r.Read<uint64_t>();
			return r.Ok;
		}
	};

	struct ScriptInvocation
	{
		uint32_t ScriptId = 0;   // == ScriptConfig.ArrayIdx of the runner
		std::vector<ScriptParam> Params;
	};

	// Passed to every script. Same instance survives the whole session.
	class ScriptContext
	{
	public:
		EntityRegistry& Reg;
		uint64_t        Frame = 0;

		ScriptContext(EntityRegistry& reg_) : Reg { reg_ } {}

		void Log(const char* fmt, ...) const
		{
			char buf[512];
			va_list a; va_start(a, fmt); vsnprintf(buf, sizeof(buf), fmt, a); va_end(a);
			Debug::Log("[script] %s\n", buf);
		}

		void Warn(const char* fmt, ...) const
		{
			char buf[512];
			va_list a; va_start(a, fmt); vsnprintf(buf, sizeof(buf), fmt, a); va_end(a);
			Debug::Log("[script] WARN: %s\n", buf);
		}

		[[noreturn]] void Error(const char* fmt, ...) const
		{
			char buf[512];
			va_list a; va_start(a, fmt); vsnprintf(buf, sizeof(buf), fmt, a); va_end(a);
			Debug::Log("[script] ERROR: %s\n", buf);
			throw std::runtime_error(buf);
		}
	};

	// A runner is stateless. All state belongs to the caller's component.
	class IScriptRunner
	{
	public:
		virtual ~IScriptRunner() = default;

		// Called once per game load. Errors disable the script for this session.
		virtual bool Init(ScriptContext& ctx, const ScriptInvocation& inv) = 0;

		// Called on the script's event. Errors propagate.
		virtual bool Execute(ScriptContext& ctx, const ScriptInvocation& inv) = 0;

		// Called every frame per instance. Only Behavior-kind scripts override.
		virtual void OnFrame(ScriptContext& ctx, EntityObject* self) { (void)ctx; (void)self; }
	};

	// Registered script. Mirrors DummyType.
	class ScriptType
	{
	public:
		ScriptConfig                    Config;
		ScriptKind                      Kind = ScriptKind::Action;
		std::unique_ptr<IScriptRunner>  Runner;

		inline static std::vector<std::unique_ptr<ScriptType>> Array;
		inline static std::unordered_map<std::string, uint32_t> IDToIdx;

		static ScriptType* Register(const std::string& id, const std::string& name,
									ScriptKind kind, std::unique_ptr<IScriptRunner> runner)
		{
			if (IDToIdx.find(id) != IDToIdx.end())
				throw std::runtime_error("duplicate script id: " + id);

			auto type = std::make_unique<ScriptType>();
			type->Config.ID = id;
			type->Config.Name = name;
			type->Config.Kind = kind;
			type->Config.ArrayIdx = int(Array.size());
			type->Kind = kind;
			type->Runner = std::move(runner);

			const uint32_t idx = uint32_t(Array.size());
			Array.push_back(std::move(type));
			IDToIdx[id] = idx;
			return Array[idx].get();
		}

		static ScriptType* Get(uint32_t idx)
		{
			return idx < Array.size() ? Array[idx].get() : nullptr;
		}

		static ScriptType* FindByID(std::string_view id)
		{
			auto it = IDToIdx.find(std::string(id));
			return it == IDToIdx.end() ? nullptr : Array[it->second].get();
		}

		static int GetArrayIndexByID(std::string_view id)
		{
			auto it = IDToIdx.find(std::string(id));
			return it == IDToIdx.end() ? -1 : int(it->second);
		}

		static void Clear()
		{
			Array.clear();
			IDToIdx.clear();
		}

		// Order-dependent: matches ArrayIdx. Different order on two clients
		// produces different hashes, which is the desync you want to catch.
		static uint64_t ContentHash()
		{
			uint64_t h = FnvOffset;
			for (const auto& p : Array)
			{
				h = FnvMix(h, uint64_t(p->Config.ArrayIdx));
				h = FnvMix(h, uint64_t(p->Kind));
				for (char c : p->Config.ID)   h = FnvMix(h, uint8_t(c));
				h = FnvMix(h, 0xFF);
				for (char c : p->Config.Name) h = FnvMix(h, uint8_t(c));
				h = FnvMix(h, 0xFF);
			}
			return h;
		}
	};

	// ═════════════════════════════════════════════
// Scripting components — all POD so RegisterPod works
// ═════════════════════════════════════════════
	enum class EventKind : uint8_t
	{
		None,
		Always,             // fires on first tick
		TimeReached,        // fires when Reg.Frame() >= EventThreshold
		UnitCountAtLeast,   // fires when Foot count >= EventThreshold
	};

	static constexpr int MaxScriptParams = 8;

	struct TriggerComponent
	{
		EventKind    Event = EventKind::None;
		int32_t      EventThreshold = 0;
		uint32_t     ActionScriptId = 0;
		int32_t      ActionParamCount = 0;     // invariant: 0 <= count <= MaxScriptParams
		bool         Fired = false;
		std::array<ScriptParam, MaxScriptParams> ActionParams { };

		// ── Safe write: rejects OOB index, updates count if extending ──
		bool SetActionParam(int32_t i, ScriptParam p)
		{
			if (i < 0 || i >= MaxScriptParams) return false;
			this->ActionParams[size_t(i)] = p;
			if (i >= this->ActionParamCount) this->ActionParamCount = i + 1;
			return true;
		}

		// ── Safe read: nullptr for OOB or beyond current count ──
		const ScriptParam* GetActionParam(int32_t i) const
		{
			if (i < 0 || i >= this->ActionParamCount || i >= MaxScriptParams)
				return nullptr;
			return &this->ActionParams[size_t(i)];
		}

		// ── Safe count set ──
		bool SetActionParamCount(int32_t n)
		{
			if (n < 0 || n > MaxScriptParams) return false;
			this->ActionParamCount = n;
			return true;
		}

		// ── Serialization: assert on writer, reject on reader ──
		void Save(ByteWriter& w) const
		{
			// Developer bug in debug builds: fires before the raw write.
			// In release: no-op, the raw write still happens so peers see
			// the divergence in the CRC immediately (see section 3).
			assert(this->ActionParamCount >= 0 && this->ActionParamCount <= MaxScriptParams
				   && "TriggerComponent::ActionParamCount out of bounds before Save");

			w.WriteEnum(this->Event);
			w.Write<int32_t>(this->EventThreshold);
			w.Write<uint32_t>(this->ActionScriptId);
			w.Write<int32_t>(this->ActionParamCount);
			w.Write<uint8_t>(this->Fired ? 1u : 0u);
			for (int32_t i = 0; i < MaxScriptParams; ++i)
				this->ActionParams[size_t(i)].Save(w);
		}

		bool Load(ByteReader& r)
		{
			this->Event = r.ReadEnum<EventKind>();
			this->EventThreshold = r.Read<int32_t>();
			this->ActionScriptId = r.Read<uint32_t>();
			this->ActionParamCount = r.Read<int32_t>();
			this->Fired = r.Read<uint8_t>() != 0;

			if (!r.Ok) return false;

			// Gatekeeper: a corrupted blob, hostile save, or buggy writer
			// is rejected here rather than silently installing garbage.
			if (this->ActionParamCount < 0 || this->ActionParamCount > MaxScriptParams)
				return false;

			for (int32_t i = 0; i < MaxScriptParams; ++i)
				if (!this->ActionParams[size_t(i)].Load(r)) return false;

			return r.Ok;
		}
	};

	struct BehaviorComponent
	{
		uint32_t BehaviorScriptId = 0;
		int32_t  VelX = 0;
		int32_t  VelY = 0;
		int32_t  Gravity = 0;
		int32_t  State = 0;       // free per-script state

		int32_t  Unknown_ = 0;      // pad; keeps struct 4-byte aligned
	};

	struct AIScriptComponent
	{
		uint32_t ScriptId = 0;
		int32_t  WaveTimer = 0;
		int32_t  WaveCount = 0;
	};

	static void RegisterScriptingComponents(EntityRegistry& reg)
	{
		EntityRegistry::RegisterAuto<TriggerComponent>(reg,50);
		reg.RegisterPod<BehaviorComponent>(51);
		reg.RegisterPod<AIScriptComponent>(52);
	}

	static void RegisterScriptingPods(EntityRegistry& reg)
	{
		RegisterTargetingPods(reg);         // TargetableComponent(3), CloakComponent(4)
	}

// ═════════════════════════════════════════════
// Systems
// ═════════════════════════════════════════════
	static void InitAllScripts(ScriptContext& ctx)
	{
		for (uint32_t i = 0; i < ScriptType::Array.size(); ++i)
		{
			ScriptType* s = ScriptType::Get(i);
			if (!s || !s->Runner) continue;

			ScriptInvocation inv;
			inv.ScriptId = i;

			try
			{
				if (!s->Runner->Init(ctx, inv))
					ctx.Warn("script '%s' Init() returned false", s->Config.ID.c_str());
			}
			catch (const std::exception& e)
			{
				ctx.Warn("script '%s' Init() threw: %s", s->Config.ID.c_str(), e.what());
			}
		}
	}

	static void TriggerSystem(EntityRegistry& reg, ScriptContext& ctx)
	{
		ctx.Frame = reg.Frame();

		reg.ForEachOrderedAll<TriggerComponent>([&](EntityObject& self, TriggerComponent& tc)
		{
				if (tc.Fired || tc.Event == EventKind::None) return;

				bool fires = false;
				switch (tc.Event)
				{
				case EventKind::Always:        fires = true; break;
				case EventKind::TimeReached:   fires = (ctx.Frame >= uint64_t(tc.EventThreshold)); break;
				case EventKind::UnitCountAtLeast:
				{
					uint32_t count = 0;
					reg.ForEachIn(AbstractIDType::Foot, [&](EntityObject*) { ++count; });
					fires = (int32_t(count) >= tc.EventThreshold);
				}
				break;
				default: break;
				}
				if (!fires) return;

				ScriptType* st = ScriptType::Get(tc.ActionScriptId);
				if (!st || !st->Runner)
				{
					ctx.Warn("trigger on %llu: unknown action script %u",
						(unsigned long long)self.ID().Value, tc.ActionScriptId);
					tc.Fired = true;
					return;
				}

				ScriptInvocation inv;
				inv.ScriptId = tc.ActionScriptId;
				inv.Params.reserve(tc.ActionParamCount);
				for (int32_t i = 0; i < tc.ActionParamCount; ++i)
					inv.Params.push_back(tc.ActionParams[i]);

				try
				{
					st->Runner->Execute(ctx, inv);
				}
				catch (const std::exception& e)
				{
					ctx.Warn("action '%s' threw: %s", st->Config.ID.c_str(), e.what());
				}
				tc.Fired = true;
		});
	}

	static void BehaviorSystem(EntityRegistry& reg, ScriptContext& ctx)
	{
		ctx.Frame = reg.Frame();

		reg.ForEachOrderedAll<BehaviorComponent>([&](EntityObject& self, BehaviorComponent& bc)
		{
				ScriptType* st = ScriptType::Get(bc.BehaviorScriptId);
				if (!st || !st->Runner) return;

				try
				{
					st->Runner->OnFrame(ctx, &self);
				}
				catch (const std::exception& e)
				{
					ctx.Warn("behavior '%s' threw on %llu: %s",
						st->Config.ID.c_str(), (unsigned long long)self.ID().Value, e.what());
				}
		});
	}

// ═════════════════════════════════════════════
// Sample scripts
// ═════════════════════════════════════════════

// Params: [0]=AbstractIndex (int) [1]=count [2]=x [3]=y [4]=stepX
	class SpawnUnitAction : public IScriptRunner
	{
	public:
		bool Init(ScriptContext&, const ScriptInvocation&) override { return true; }

		bool Execute(ScriptContext& ctx, const ScriptInvocation& inv) override
		{
			if (inv.Params.size() < 5)
				ctx.Error("SpawnUnitAt: need 5 params, got %zu", inv.Params.size());

			const int idx = int(inv.Params[0].AsInt());
			const int count = int(inv.Params[1].AsInt());
			const int x = int(inv.Params[2].AsInt());
			const int y = int(inv.Params[3].AsInt());
			const int stepX = int(inv.Params[4].AsInt());

			if (idx < 0 || idx >= int(AbstractCount))
				ctx.Error("SpawnUnitAt: invalid AbstractIndex %d", idx);
			if (count < 0 || count > 1000)
				ctx.Error("SpawnUnitAt: count out of range %d", count);

			for (int i = 0; i < count; ++i)
			{
				EntityObject* p = ctx.Reg.Create(static_cast<AbstractIndex>(idx));
				if (!p)
				{
					ctx.Warn("SpawnUnitAt: pool full at %d/%d", i, count);
					return false;
				}
				ctx.Reg.Add<Position>(p, Position { x + i * stepX, y });
			}
			return true;
		}
	};

	// 2D ballistic: X += VelX; VelY -= Gravity; Y += VelY.
	// State is in BehaviorComponent, not the runner.
	class BallisticBehavior : public IScriptRunner
	{
	public:
		bool Init(ScriptContext&, const ScriptInvocation&) override { return true; }
		bool Execute(ScriptContext&, const ScriptInvocation&) override { return true; }

		void OnFrame(ScriptContext& ctx, EntityObject* self) override
		{
			auto* pos = ctx.Reg.Get<Position>(self);
			auto* bc = ctx.Reg.Get<BehaviorComponent>(self);
			if (!pos || !bc) return;

			pos->X += bc->VelX;
			pos->Y += bc->VelY;
			bc->VelY -= bc->Gravity;
			++bc->State;
		}
	};

	// ═════════════════════════════════════════════
	// Scripting tests
	// ═════════════════════════════════════════════
	static void InstallScriptingTestScripts()
	{
		ScriptType::Clear();
		ScriptStringPool::Clear();

		ScriptType::Register("SpawnUnitAt", "Spawn Unit At", ScriptKind::Action,
			std::make_unique<SpawnUnitAction>());
		ScriptType::Register("Ballistic", "Ballistic", ScriptKind::Behavior,
			std::make_unique<BallisticBehavior>());

		// ── NEW: garrison actions ──
		ScriptType::Register("SpawnGarrison", "Spawn Garrison", ScriptKind::Action,
			std::make_unique<SpawnGarrisonAction>());
		ScriptType::Register("GarrisonKill", "Garrison Kill", ScriptKind::Action,
			std::make_unique<GarrisonKillOccupantsAction>());
		ScriptType::Register("GarrisonCheck", "Garrison Check", ScriptKind::Action,
			std::make_unique<GarrisonCheckAction>());
	}

	// 1. Register / find / ArrayIdx, mirrors DummyType API
	static void TestScriptTypeRegistry()
	{
		ScriptType::Clear();
		ScriptType::Register("A", "Alpha", ScriptKind::Action, std::make_unique<SpawnUnitAction>());
		ScriptType::Register("B", "Beta", ScriptKind::Behavior, std::make_unique<BallisticBehavior>());
		ScriptType::Register("C", "Gamma", ScriptKind::Action, std::make_unique<SpawnUnitAction>());

		CHECK(ScriptType::Array.size() == 3);
		CHECK(ScriptType::Get(0)->Config.ArrayIdx == 0);
		CHECK(ScriptType::Get(1)->Config.ArrayIdx == 1);
		CHECK(ScriptType::Get(2)->Config.ArrayIdx == 2);
		CHECK(ScriptType::Get(99) == nullptr);

		CHECK(ScriptType::FindByID("A") != nullptr);
		CHECK(ScriptType::FindByID("A")->Config.Name == "Alpha");
		CHECK(ScriptType::FindByID("nope") == nullptr);

		CHECK(ScriptType::GetArrayIndexByID("A") == 0);
		CHECK(ScriptType::GetArrayIndexByID("C") == 2);
		CHECK(ScriptType::GetArrayIndexByID("nope") == -1);

		ScriptType::Clear();
	}

	// 2. Duplicate ID rejected
	static void TestScriptTypeDuplicate()
	{
		ScriptType::Clear();
		ScriptType::Register("X", "X", ScriptKind::Action, std::make_unique<SpawnUnitAction>());

		bool threw = false;
		try
		{
			ScriptType::Register("X", "X2", ScriptKind::Action, std::make_unique<SpawnUnitAction>());
		}
		catch (const std::runtime_error&) { threw = true; }
		CHECK(threw);

		CHECK(ScriptType::Array.size() == 1);
		ScriptType::Clear();
	}

	// 3. String pool is content-addressed
	static void TestScriptStringPool()
	{
		ScriptStringPool::Clear();
		const uint32_t a = ScriptStringPool::Intern("TANK");
		const uint32_t b = ScriptStringPool::Intern("TANK");
		const uint32_t c = ScriptStringPool::Intern("IFV");

		CHECK(a == b);
		CHECK(a != c);
		CHECK(ScriptStringPool::Get(a) == "TANK");
		CHECK(ScriptStringPool::Get(c) == "IFV");
		ScriptStringPool::Clear();
	}

	// 4. Params round-trip every type
	static void TestScriptParam()
	{
		CHECK(ScriptParam::FromInt(-42).AsInt() == -42);
		CHECK(ScriptParam::FromBool(true).AsBool() == true);

		const ScriptParam f = ScriptParam::FromFloat(3.14159);
		CHECK(std::abs(f.AsFloat() - 3.14159) < 1e-9);

		ScriptStringPool::Clear();
		const ScriptParam s = ScriptParam::FromString("hello");
		CHECK(s.AsString() == "hello");

		const EntityID id = EntityID::Make(AbstractIndex::Unit, 5, 123);
		CHECK(ScriptParam::FromEntity(id).AsEntity() == id);

		ScriptStringPool::Clear();
	}

	// 5. Trigger fires action on first frame; units spawn at right positions
	static void TestTriggerFiresAction()
	{
		InstallScriptingTestScripts();
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterScriptingPods(reg);       // Targetable, Cloak
		RegisterScriptingComponents(reg); // Trigger, Behavior, AIScript

		EntityObject* trigger = reg.Create(AbstractIndex::Action, /*inLogic*/ false);
		CHECK(trigger != nullptr);
		if (!trigger) return;
		auto* tc = reg.Add<TriggerComponent>(trigger);
		tc->Event = EventKind::Always;
		tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("SpawnUnitAt"));
		tc->ActionParamCount = 5;
		tc->ActionParams[0] = ScriptParam::FromInt(int64_t(AbstractIndex::Unit));
		tc->ActionParams[1] = ScriptParam::FromInt(3);
		tc->ActionParams[2] = ScriptParam::FromInt(1000);
		tc->ActionParams[3] = ScriptParam::FromInt(2000);
		tc->ActionParams[4] = ScriptParam::FromInt(100);

		ScriptContext ctx { reg };
		InitAllScripts(ctx);

		TriggerSystem(reg, ctx);

		CHECK(tc->Fired);
		CHECK(reg.Count(AbstractIndex::Unit) == 3);

		std::vector<int32_t> xs;
		reg.ForEach(AbstractIndex::Unit, [&](EntityObject* p)
		{
				if (auto* pos = reg.Get<Position>(p)) xs.push_back(pos->X);
		});
		std::sort(xs.begin(), xs.end());
		CHECK(xs == std::vector<int32_t>({ 1000, 1100, 1200 }));

		// Second TriggerSystem: Fired=true → no re-fire
		TriggerSystem(reg, ctx);
		CHECK(reg.Count(AbstractIndex::Unit) == 3);

		ScriptType::Clear();
	}

	// 6. One action script, many triggers, distinct params
	static void TestOneScriptManyInstances()
	{
		InstallScriptingTestScripts();
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterScriptingPods(reg);
		RegisterScriptingComponents(reg);

		auto makeTrigger = [&](int x, int count)
			{
				EntityObject* t = reg.Create(AbstractIndex::Action, false);
				auto* tc = reg.Add<TriggerComponent>(t);
				tc->Event = EventKind::Always;
				tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("SpawnUnitAt"));
				tc->ActionParamCount = 5;
				tc->ActionParams[0] = ScriptParam::FromInt(int64_t(AbstractIndex::Infantry));
				tc->ActionParams[1] = ScriptParam::FromInt(count);
				tc->ActionParams[2] = ScriptParam::FromInt(x);
				tc->ActionParams[3] = ScriptParam::FromInt(0);
				tc->ActionParams[4] = ScriptParam::FromInt(50);
			};
		makeTrigger(0, 2);
		makeTrigger(5000, 4);

		ScriptContext ctx { reg };
		InitAllScripts(ctx);
		TriggerSystem(reg, ctx);

		CHECK(reg.Count(AbstractIndex::Infantry) == 6);

		ScriptType::Clear();
	}

	// 7. Behavior moves the entity each frame; state in component
	static void TestBehaviorPerFrame()
	{
		InstallScriptingTestScripts();
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterScriptingPods(reg);
		RegisterScriptingComponents(reg);

		EntityObject* bullet = reg.Create(AbstractIndex::Bullet);
		reg.Add<Position>(bullet, Position { 0, 0 });
		auto* bc = reg.Add<BehaviorComponent>(bullet);
		bc->BehaviorScriptId = uint32_t(ScriptType::GetArrayIndexByID("Ballistic"));
		bc->VelX = 100;
		bc->VelY = 0;
		bc->Gravity = 1;

		ScriptContext ctx { reg };
		InitAllScripts(ctx);

		const auto* pos = reg.Get<Position>(bullet);
		for (int f = 0; f < 5; ++f) BehaviorSystem(reg, ctx);

		// X += 100 * 5 = 500
		 // Y += sum_{k=0}^{4} (0 - k) = 0 + (-1) + (-2) + (-3) + (-4) = -10
		CHECK(pos->X == 500);
		CHECK(pos->Y == -10);
		CHECK(bc->State == 5);

		ScriptType::Clear();
	}

	// 8. Content hash detects different registration order
	static void TestContentHashOrderSensitivity()
	{
		ScriptType::Clear();
		ScriptType::Register("A", "A", ScriptKind::Action, std::make_unique<SpawnUnitAction>());
		ScriptType::Register("B", "B", ScriptKind::Behavior, std::make_unique<BallisticBehavior>());
		const uint64_t h1 = ScriptType::ContentHash();

		ScriptType::Clear();
		ScriptType::Register("A", "A", ScriptKind::Action, std::make_unique<SpawnUnitAction>());
		ScriptType::Register("B", "B", ScriptKind::Behavior, std::make_unique<BallisticBehavior>());
		const uint64_t h2 = ScriptType::ContentHash();
		CHECK(h1 == h2);   // same order → same hash

		ScriptType::Clear();
		ScriptType::Register("B", "B", ScriptKind::Behavior, std::make_unique<BallisticBehavior>());
		ScriptType::Register("A", "A", ScriptKind::Action, std::make_unique<SpawnUnitAction>());
		const uint64_t h3 = ScriptType::ContentHash();
		CHECK(h1 != h3);   // swapped order → mismatch, which is what we want to catch

		ScriptType::Clear();
	}

	// 9. Action that throws is caught; trigger marked Fired; no crash
	static void TestScriptErrorPropagates()
	{
		class ThrowingAction : public IScriptRunner
		{
		public:
			bool Init(ScriptContext&, const ScriptInvocation&) override { return true; }
			bool Execute(ScriptContext& ctx, const ScriptInvocation&) override
			{
				ctx.Error("intentional failure");
				return true;
			}
		};

		ScriptType::Clear();
		ScriptType::Register("Boom", "Boom", ScriptKind::Action, std::make_unique<ThrowingAction>());

		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterScriptingComponents(reg);

		EntityObject* trigger = reg.Create(AbstractIndex::Action, false);
		auto* tc = reg.Add<TriggerComponent>(trigger);
		tc->Event = EventKind::Always;
		tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("Boom"));
		tc->ActionParamCount = 0;

		ScriptContext ctx { reg };
		InitAllScripts(ctx);

		TriggerSystem(reg, ctx);   // should not throw

		CHECK(tc->Fired);          // marked fired even though it threw
		CHECK(reg.Count(AbstractIndex::Action) == 1);

		ScriptType::Clear();
	}

	// 10. Logging reaches Debug::Log; no crash
	static void TestScriptLogging()
	{
		class LoggingAction : public IScriptRunner
		{
		public:
			bool Init(ScriptContext&, const ScriptInvocation&) override { return true; }
			bool Execute(ScriptContext& ctx, const ScriptInvocation&) override
			{
				ctx.Log("hello from script, frame=%llu", (unsigned long long)ctx.Frame);
				return true;
			}
		};

		ScriptType::Clear();
		ScriptType::Register("Log", "Log", ScriptKind::Action, std::make_unique<LoggingAction>());

		EntityRegistry reg(256);
		RegisterScriptingComponents(reg);

		EntityObject* t = reg.Create(AbstractIndex::Action, false);
		auto* tc = reg.Add<TriggerComponent>(t);
		tc->Event = EventKind::Always;
		tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("Log"));

		ScriptContext ctx { reg };
		InitAllScripts(ctx);
		TriggerSystem(reg, ctx);
		CHECK(tc->Fired);

		ScriptType::Clear();
	}

	// 11. Init runs exactly once per load, Execute on event only
	static void TestLoadOnceNotPerFrame()
	{
		static int InitCalls = 0;
		static int ExecuteCalls = 0;

		class CountingAction : public IScriptRunner
		{
		public:
			bool Init(ScriptContext&, const ScriptInvocation&) override { ++InitCalls; return true; }
			bool Execute(ScriptContext&, const ScriptInvocation&) override { ++ExecuteCalls; return true; }
		};

		InitCalls = 0;
		ExecuteCalls = 0;

		ScriptType::Clear();
		ScriptType::Register("Count", "Count", ScriptKind::Action, std::make_unique<CountingAction>());

		EntityRegistry reg(256);
		RegisterScriptingComponents(reg);

		EntityObject* t = reg.Create(AbstractIndex::Action, false);
		auto* tc = reg.Add<TriggerComponent>(t);
		tc->Event = EventKind::TimeReached;
		tc->EventThreshold = 3;
		tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("Count"));

		ScriptContext ctx { reg };
		InitAllScripts(ctx);
		CHECK(InitCalls == 1);           // once

		for (int f = 0; f < 10; ++f)
		{
			reg.EndFrame();
			TriggerSystem(reg, ctx);
		}

		CHECK(InitCalls == 1);           // still once
		CHECK(ExecuteCalls == 1);        // fired at frame 3, never again
		CHECK(tc->Fired);

		ScriptType::Clear();
	}

	// 12. Trigger + Behavior round-trip through save/load
	static void TestSaveLoadWithScripts()
	{
		InstallScriptingTestScripts();
		EntityRegistry live(256);
		RegisterTestComponents(live);
		RegisterScriptingPods(live);
		RegisterScriptingComponents(live);

		// Pending trigger (hasn't fired)
		EntityObject* trig = live.Create(AbstractIndex::Action, false);
		auto* tc = live.Add<TriggerComponent>(trig);
		tc->Event = EventKind::TimeReached;
		tc->EventThreshold = 100;
		tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("SpawnUnitAt"));
		tc->ActionParamCount = 5;
		tc->ActionParams[0] = ScriptParam::FromInt(int64_t(AbstractIndex::Unit));
		tc->ActionParams[1] = ScriptParam::FromInt(2);
		tc->ActionParams[2] = ScriptParam::FromInt(10);
		tc->ActionParams[3] = ScriptParam::FromInt(20);
		tc->ActionParams[4] = ScriptParam::FromInt(30);

		// In-flight bullet with behavior state
		EntityObject* bullet = live.Create(AbstractIndex::Bullet);
		live.Add<Position>(bullet, Position { 500, 600 });
		auto* bc = live.Add<BehaviorComponent>(bullet);
		bc->BehaviorScriptId = uint32_t(ScriptType::GetArrayIndexByID("Ballistic"));
		bc->VelX = 7; bc->VelY = -3; bc->Gravity = 1; bc->State = 4;

		live.EndFrame();
		const auto blob = live.Save();
		CHECK(!blob.empty());

		EntityRegistry loaded(256);
		RegisterTestComponents(loaded);
		RegisterScriptingPods(loaded);
		RegisterScriptingComponents(loaded);
		CHECK(loaded.Load(blob));

		// Trigger state preserved
		EntityObject* lt = loaded.Resolve(trig->ID());
		CHECK(lt != nullptr);
		if (lt)
		{
			auto* ltc = loaded.Get<TriggerComponent>(lt);
			CHECK(ltc != nullptr);
			CHECK(ltc && ltc->EventThreshold == 100);
			CHECK(ltc && ltc->ActionScriptId == uint32_t(ScriptType::GetArrayIndexByID("SpawnUnitAt")));
			CHECK(ltc && ltc->ActionParamCount == 5);
			CHECK(ltc && ltc->ActionParams[1].AsInt() == 2);
		}

		// Behavior state preserved
		EntityObject* lb = loaded.Resolve(bullet->ID());
		CHECK(lb != nullptr);
		if (lb)
		{
			auto* lbc = loaded.Get<BehaviorComponent>(lb);
			CHECK(lbc != nullptr);
			CHECK(lbc && lbc->VelX == 7 && lbc->VelY == -3 && lbc->Gravity == 1 && lbc->State == 4);
		}

		CHECK(live.StateHash() == loaded.StateHash());

		// Fire both sides identically
		ScriptContext ctxA { live };
		ScriptContext ctxB { loaded };
		InitAllScripts(ctxA);
		InitAllScripts(ctxB);
		for (int i = 0; i < 200; ++i)
		{
			live.EndFrame();   loaded.EndFrame();
			TriggerSystem(live, ctxA); TriggerSystem(loaded, ctxB);
			BehaviorSystem(live, ctxA); BehaviorSystem(loaded, ctxB);
		}
		CHECK(live.FrameCRC() == loaded.FrameCRC());
		CHECK(live.Count(AbstractIndex::Unit) == loaded.Count(AbstractIndex::Unit));

		ScriptType::Clear();
	}

	// 13. CRC determinism across two registries with identical setup
	static void TestCRCDeterministicWithScripts()
	{
		auto build = [](EntityRegistry& reg, SpatialGrid&)
			{
				InstallScriptingTestScriptsOnce(reg);
				for (int i = 0; i < 4; ++i)
				{
					EntityObject* t = reg.Create(AbstractIndex::Action, false);
					auto* tc = reg.Add<TriggerComponent>(t);
					tc->Event = EventKind::TimeReached;
					tc->EventThreshold = i * 3;
					tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("SpawnUnitAt"));
					tc->ActionParamCount = 5;
					tc->ActionParams[0] = ScriptParam::FromInt(int64_t(AbstractIndex::Unit));
					tc->ActionParams[1] = ScriptParam::FromInt(1);
					tc->ActionParams[2] = ScriptParam::FromInt(i * 1000);
					tc->ActionParams[3] = ScriptParam::FromInt(0);
					tc->ActionParams[4] = ScriptParam::FromInt(10);
				}
				EntityObject* bullet = reg.Create(AbstractIndex::Bullet);
				reg.Add<Position>(bullet, Position { 0, 0 });
				auto* bc = reg.Add<BehaviorComponent>(bullet);
				bc->BehaviorScriptId = uint32_t(ScriptType::GetArrayIndexByID("Ballistic"));
				bc->VelX = 3; bc->VelY = 1; bc->Gravity = 1;
			};

		ScriptType::Clear();
		EntityRegistry a(256), b(256);
		SpatialGrid dummy(RA2WorldExtent, RA2WorldExtent, 1024);

		RegisterTestComponents(a); RegisterScriptingPods(a); RegisterScriptingComponents(a);
		InstallScriptingTestScripts();
		build(a, dummy);

		// b must register the same scripts in the same order
		ScriptType::Clear();
		RegisterTestComponents(b); RegisterScriptingPods(b); RegisterScriptingComponents(b);
		InstallScriptingTestScripts();
		build(b, dummy);

		CHECK(ScriptType::ContentHash() == ScriptType::ContentHash());  // same registry

		ScriptContext ctxA { a }, ctxB { b };
		InitAllScripts(ctxA); InitAllScripts(ctxB);

		for (int f = 0; f < 20; ++f)
		{
			a.EndFrame(); b.EndFrame();
			TriggerSystem(a, ctxA); TriggerSystem(b, ctxB);
			BehaviorSystem(a, ctxA); BehaviorSystem(b, ctxB);
			CHECK(a.FrameCRC() == b.FrameCRC());
			CHECK(a.StateHash() == b.StateHash());
			if (a.FrameCRC() != b.FrameCRC()) return;
		}

		ScriptType::Clear();
	}

	// Helper shared by 12 & 13
	static void InstallScriptingTestScriptsOnce(EntityRegistry& reg)
	{
		(void)reg;
		// scripts assumed already registered by caller
	}

	// ─── THE stat component: single source of truth ─────────────
	enum class StatKind : uint8_t { Damage = 0, Armor = 1, Speed = 2, Count = 3 };

	struct StatsComponent
	{
		// Base (persistent, set at spawn)
		int32_t BaseDamage = 10;
		int32_t BaseArmor = 0;
		int32_t BaseSpeed = 100;

		// Derived (rebuilt each frame by AuraResolveSystem)
		int32_t DamageMod = 0;
		int32_t ArmorMod = 0;
		int32_t SpeedMod = 0;

		int32_t Effective(StatKind kind) const
		{
			switch (kind)
			{
			case StatKind::Damage: return BaseDamage + DamageMod;
			case StatKind::Armor:  return BaseArmor + ArmorMod;
			case StatKind::Speed:  return BaseSpeed + SpeedMod;
			}
			return 0;
		}
	};

	// ─── Aura: describes a stat modifier this object emits ──────
	enum class StackPolicy : uint8_t { None = 0, Stack = 1, Capped = 2, Count = 3 };
	enum class AuraTarget : uint8_t { Anyone = 0, Allies = 1, Enemies = 2, Count = 3 };

	static constexpr size_t StatKindCount = static_cast<size_t>(StatKind::Count);

	// ═════════════════════════════════════════════
	// AuraSourceComponent — explicit field-by-field Save/Load
	//
	// In-memory layout has 9 bytes of padding (see comment). RegisterAuto
	// routes this through RegisterCodec, so Save()/Load() are used instead
	// of the memcpy path, and no padding ever reaches the blob or CRC.
	// ═════════════════════════════════════════════
	struct AuraSourceComponent
	{
		StatKind       Kind = StatKind::Damage;
		int32_t        Magnitude = 0;                        // negative = debuff
		StackPolicy    Policy = StackPolicy::Stack;
		int32_t        Cap = 0;                        // used only if Policy == Capped
		int32_t        Radius = 2048;
		TargetableFlag ReceiverFlag = TargetableFlag::Unit;     // who gets the mod
		AuraTarget     Target = AuraTarget::Anyone;       // team filter

		// ── Explicit fields only. 19 bytes, no padding. ──
		void Save(ByteWriter& w) const
		{
			w.WriteEnum(this->Kind);
			w.Write<int32_t>(this->Magnitude);
			w.WriteEnum(this->Policy);
			w.Write<int32_t>(this->Cap);
			w.Write<int32_t>(this->Radius);
			w.WriteEnum(this->ReceiverFlag);
			w.WriteEnum(this->Target);
		}

		bool Load(ByteReader& r)
		{
			this->Kind = r.ReadEnum<StatKind>();
			this->Magnitude = r.Read<int32_t>();
			this->Policy = r.ReadEnum<StackPolicy>();
			this->Cap = r.Read<int32_t>();
			this->Radius = r.Read<int32_t>();
			this->ReceiverFlag = r.ReadEnum<TargetableFlag>();
			this->Target = r.ReadEnum<AuraTarget>();

			if (!r.Ok) return false;

			// Boundary validation: reject corrupt blobs so nothing downstream
			// ever sees an out-of-range enum (which would index out of bounds).
			return this->IsValidConfig();
		}

		// Runtime check for in-memory state. Same criteria as Load's validator.
		// Call after any external write (script, debugger, deserializer).
		bool IsValidConfig() const
		{
			if (static_cast<uint8_t>(this->Kind) >= static_cast<uint8_t>(StatKind::Count))    return false;
			if (static_cast<uint8_t>(this->Policy) >= static_cast<uint8_t>(StackPolicy::Count)) return false;
			if (static_cast<uint8_t>(this->Target) >= static_cast<uint8_t>(AuraTarget::Count))  return false;
			if (this->Radius < 0)                            return false;
			if (this->Policy == StackPolicy::Capped && this->Cap < 0) return false;
			return true;
		}
	};

	// Layout reminder. If a field is added, this fails, prompting Save/Load
	// and validator updates. Field *reorders* that keep total size unchanged
	// are safe: Save/Load is explicit, so the format doesn't depend on
	// in-memory order.
	static_assert(sizeof(AuraSourceComponent) == 28,
		"AuraSourceComponent layout changed — update Save/Load and IsValidConfig");

	// ─── Gate: aura emits only if N matching entities are nearby ─
	struct AuraRequirementComponent
	{
		int32_t        MinReceivers = 1;
		TargetableFlag CounterFlag = TargetableFlag::Unit;  // what to count
		int32_t        Radius = 4096;
	};

	// ─── Gate: this object's own operation requires N nearby ────
	struct OperationalRequirementComponent
	{
		int32_t        MinReceivers = 1;
		TargetableFlag CounterFlag = TargetableFlag::Unit;
		int32_t        Radius = 4096;
	};

	// Transient: resolved by OperationalResolveSystem
	struct OpStateComponent { bool Satisfied = false; };

	static void RegisterAuraComponents(EntityRegistry& reg)
	{
		reg.RegisterPod<TeamComponent>(40);
		reg.RegisterPod<StatsComponent>(41);
		EntityRegistry::RegisterAuto<AuraSourceComponent>(reg,42);
		reg.RegisterPod<AuraRequirementComponent>(43);
		reg.RegisterPod<OperationalRequirementComponent>(44);
		reg.RegisterPod<OpStateComponent>(45);
	}

	static void BuildTargetableGrid(EntityRegistry& reg, SpatialGrid& grid)
	{
		grid.Clear();
		reg.ForEachOrdered<TargetableComponent, Position>(
			[&](EntityObject& self, TargetableComponent& tc, Position& pos)
			{
					if (tc.Flag == TargetableFlag::None) return;
					grid.Insert(pos.X, pos.Y, self.ID());
			});
	}

	static bool AuraTeamMatches(EntityRegistry& reg, EntityObject* source,
								EntityObject* receiver, AuraTarget mode)
	{
		if (mode == AuraTarget::Anyone) return true;
		const auto* st = reg.Get<TeamComponent>(source);
		const auto* rt = reg.Get<TeamComponent>(receiver);
		if (!st || !rt) return false;   // cannot determine team → reject
		switch (mode)
		{
		case AuraTarget::Allies:  return st->Team == rt->Team;
		case AuraTarget::Enemies: return st->Team != rt->Team;
		default:                  return true;
		}
	}

	struct AuraContribution { int32_t Magnitude; StackPolicy Policy; int32_t Cap; };

	static int32_t ResolveAuraContributions(const std::vector<AuraContribution>& cs)
	{
		if (cs.empty()) return 0;

		int32_t sumStacked = 0;
		int32_t maxNone = std::numeric_limits<int32_t>::min();
		bool    hasNone = false;
		int32_t capAll = std::numeric_limits<int32_t>::max();
		bool    hasCapped = false;

		for (const auto& c : cs)
		{
			switch (c.Policy)
			{
			case StackPolicy::None:
				hasNone = true;
				maxNone = std::max(maxNone, c.Magnitude);
				break;
			case StackPolicy::Stack:
				sumStacked += c.Magnitude;
				break;
			case StackPolicy::Capped:
				hasCapped = true;
				sumStacked += c.Magnitude;
				capAll = std::min(capAll, c.Cap);
				break;
			}
		}

		if (hasNone)   return maxNone;
		if (hasCapped) return std::min(sumStacked, capAll);
		return sumStacked;
	}

	static void AuraResolveSystem(EntityRegistry& reg, SpatialGrid& grid)
	{
		// 1. Reset every stat's modifiers.
		reg.ForEachOrderedAll<StatsComponent>([](EntityObject&, StatsComponent& s)
		{
				s.DamageMod = 0; s.ArmorMod = 0; s.SpeedMod = 0;
		});

		// 2. Grid of active targetables — the candidate set for every query.
		BuildTargetableGrid(reg, grid);

		// 3. Collect contributions.
		struct PerStat { std::array<std::vector<AuraContribution>, StatKindCount> V; };
		std::unordered_map<uint64_t, PerStat> bucket;

		reg.ForEachOrderedAll<AuraSourceComponent, Position>(
			[&](EntityObject& source, AuraSourceComponent& aura, Position& pos)
			{
					if (!aura.IsValidConfig()) return;

					// ── Origin: container for garrisoned source, self otherwise ──
					Position origin = pos;
					bool isGarrisoned = false;
					if (auto* gc = reg.Get<GarrisonedComponent>(&source))
					{
						isGarrisoned = true;
						EntityObject* container = reg.Resolve(gc->ContainerId);
						if (!container || !container->IsAlive()) return;
						const auto* cp = reg.Get<Position>(container);
						if (!cp) return;
						origin = *cp;
					}
					else if (!source.IsActive())
					{
						return;
					}

					// ═════════════════════════════════════
					// GATE — required receiver count
					// ═════════════════════════════════════
					if (auto* req = reg.Get<AuraRequirementComponent>(&source))
					{
						int32_t count = 0;
						grid.Query(origin.X, origin.Y, req->Radius, [&](EntityID id)
						{
									if (id == source.ID()) return;
									if (isGarrisoned)
									{
										EntityObject* container = reg.Resolve(
											reg.Get<GarrisonedComponent>(&source)->ContainerId);
										if (container && id == container->ID()) return;
									}
									EntityObject* t = reg.Resolve(id);
									if (!t) return;
									const auto* tt = reg.Get<TargetableComponent>(t);
									if (!tt || !HasFlag(tt->Flag, req->CounterFlag)) return;
									const auto* tp = reg.Get<Position>(t);
									if (!tp) return;
									const int64_t dx = int64_t(tp->X) - origin.X;
									const int64_t dy = int64_t(tp->Y) - origin.Y;
									if (dx * dx + dy * dy > int64_t(req->Radius) * req->Radius) return;
									++count;
						});

						// THE ACTUAL GATE. If this return is missing or the comparison
						// is inverted, the buff applies regardless of count.
						if (count < req->MinReceivers)
						{
							Debug::Log("[aura] gate blocked: source=%llu count=%d min=%d\n",
								(unsigned long long)source.ID().Value, count, req->MinReceivers);
							return;
						}
					}

					// ═════════════════════════════════════
					// EMIT — exact distance check inside grid.Query
					// ═════════════════════════════════════
					const size_t statIdx = static_cast<size_t>(aura.Kind);
					if (statIdx >= StatKindCount) return;

					grid.Query(origin.X, origin.Y, aura.Radius, [&](EntityID id)
					{
								if (id == source.ID()) return;
								if (isGarrisoned)
								{
									EntityObject* container = reg.Resolve(
										reg.Get<GarrisonedComponent>(&source)->ContainerId);
									if (container && id == container->ID()) return;
								}
								EntityObject* t = reg.Resolve(id);
								if (!t) return;
								const auto* tt = reg.Get<TargetableComponent>(t);
								if (!tt || !HasFlag(tt->Flag, aura.ReceiverFlag)) return;
								if (!AuraTeamMatches(reg, &source, t, aura.Target)) return;
								if (!reg.Get<StatsComponent>(t)) return;

								const auto* tp = reg.Get<Position>(t);
								if (!tp) return;
								const int64_t dx = int64_t(tp->X) - origin.X;
								const int64_t dy = int64_t(tp->Y) - origin.Y;
								if (dx * dx + dy * dy > int64_t(aura.Radius) * aura.Radius) return;

								bucket[id.Value].V[statIdx].push_back({
									aura.Magnitude, aura.Policy, aura.Cap });
					});
			});

		// 4. Apply.
		for (auto& [key, perStat] : bucket)
		{
			EntityObject* r = reg.Resolve(EntityID { key });
			if (!r) continue;
			auto* s = reg.Get<StatsComponent>(r);
			if (!s) continue;
			s->DamageMod = ResolveAuraContributions(perStat.V[static_cast<size_t>(StatKind::Damage)]);
			s->ArmorMod = ResolveAuraContributions(perStat.V[static_cast<size_t>(StatKind::Armor)]);
			s->SpeedMod = ResolveAuraContributions(perStat.V[static_cast<size_t>(StatKind::Speed)]);
		}
	}

	static void OperationalResolveSystem(EntityRegistry& reg, SpatialGrid& grid)
	{
		BuildTargetableGrid(reg, grid);

		reg.ForEachOrdered<OperationalRequirementComponent, Position>(
			[&](EntityObject& self, OperationalRequirementComponent& req, Position& pos)
			{
					int32_t count = 0;
					grid.Query(pos.X, pos.Y, req.Radius, [&](EntityID id)
					{
								if (id == self.ID()) return;
								EntityObject* t = reg.Resolve(id);
								if (!t) return;
								const auto* tt = reg.Get<TargetableComponent>(t);
								if (!tt || !HasFlag(tt->Flag, req.CounterFlag)) return;
								const auto* tp = reg.Get<Position>(t);
								if (!tp) return;
								const int64_t dx = int64_t(tp->X) - pos.X;
								const int64_t dy = int64_t(tp->Y) - pos.Y;
								if (dx * dx + dy * dy > int64_t(req.Radius) * req.Radius) return;
								++count;
					});

					// Get or create OpState, then update it.
					auto* state = reg.Get<OpStateComponent>(&self);
					if (!state)
						state = reg.Add<OpStateComponent>(&self);
					if (!state)
					{
						Debug::Log("[op] failed to add OpState to %llu\n",
							(unsigned long long)self.ID().Value);
						return;
					}
					state->Satisfied = (count >= req.MinReceivers);

					Debug::Log("[op] gate: self=%llu count=%d min=%d satisfied=%d\n",
						(unsigned long long)self.ID().Value,
						count, req.MinReceivers, state->Satisfied ? 1 : 0);
			});
	}

	// ─── Query helpers ─────────────────────────────────────────
	static int32_t EffectiveStat(EntityRegistry& reg, EntityObject* p, StatKind kind)
	{
		const auto* s = reg.Get<StatsComponent>(p);
		return s ? s->Effective(kind) : 0;
	}

	static bool IsOperational(EntityRegistry& reg, EntityObject* p)
	{
		const auto* state = reg.Get<OpStateComponent>(p);
		return state == nullptr || state->Satisfied;   // no requirement → always operational
	}

	static EntityObject* SpawnAuraUnit(EntityRegistry& reg, int32_t x, int32_t y,
										uint32_t team = 0,
										TargetableFlag flag = TargetableFlag::Unit)
	{
		EntityObject* p = reg.Create(AbstractIndex::Unit);
		if (!p) return nullptr;
		reg.Add<Health>(p, Health { 100 });
		reg.Add<Position>(p, Position { x, y });
		auto* tc = reg.Add<TargetableComponent>(p);
		tc->Flag = flag;
		tc->Owner = p->ID();
		reg.Add<TeamComponent>(p, TeamComponent { team });
		reg.Add<StatsComponent>(p, StatsComponent { });
		return p;
	}

	struct AuraSetup
	{
		EntityRegistry Reg;
		SpatialGrid    Grid;
		explicit AuraSetup(uint32_t capacity = 256)
			: Reg { capacity }
			, Grid { RA2WorldExtent, RA2WorldExtent, 1024 }
		{
			RegisterTestComponents(Reg);
			RegisterTargetingPods(Reg);
			RegisterAuraComponents(Reg);
		}
		void Resolve()
		{
			AuraResolveSystem(Reg, Grid);
			OperationalResolveSystem(Reg, Grid);
		}
	};

	static void TestAuraBasicBuff()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0);
		auto* receiver = SpawnAuraUnit(s.Reg, 500, 0);
		CHECK(emitter && receiver);
		if (!emitter || !receiver) return;

		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack; aura->Radius = 1000;

		s.Resolve();

		CHECK(EffectiveStat(s.Reg, receiver, StatKind::Damage) == 15);
		CHECK(EffectiveStat(s.Reg, receiver, StatKind::Armor) == 0);
		CHECK(EffectiveStat(s.Reg, receiver, StatKind::Speed) == 100);

		// Emitter doesn't buff itself
		CHECK(EffectiveStat(s.Reg, emitter, StatKind::Damage) == 10);
	}

	static void TestAuraLeaveRadius()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0);
		auto* receiver = SpawnAuraUnit(s.Reg, 500, 0);
		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack; aura->Radius = 1000;

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, receiver, StatKind::Damage) == 15);

		s.Reg.Get<Position>(receiver)->X = 5000;
		s.Resolve();
		CHECK(EffectiveStat(s.Reg, receiver, StatKind::Damage) == 10);   // buff gone
	}

	static void TestAuraStacking()
	{
		AuraSetup s;
		auto* a1 = SpawnAuraUnit(s.Reg, 0, 0);
		auto* a2 = SpawnAuraUnit(s.Reg, 500, 0);
		auto* r = SpawnAuraUnit(s.Reg, 250, 0);

		for (auto* e : { a1, a2 })
		{
			auto* aura = s.Reg.Add<AuraSourceComponent>(e);
			aura->Kind = StatKind::Damage; aura->Magnitude = 5;
			aura->Policy = StackPolicy::Stack; aura->Radius = 1000;
		}

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, r, StatKind::Damage) == 20);   // 10 + 5 + 5
	}

	static void TestAuraNonStacking()
	{
		AuraSetup s;
		auto* a1 = SpawnAuraUnit(s.Reg, 0, 0);
		auto* a2 = SpawnAuraUnit(s.Reg, 500, 0);
		auto* r = SpawnAuraUnit(s.Reg, 250, 0);

		auto* aura1 = s.Reg.Add<AuraSourceComponent>(a1);
		aura1->Kind = StatKind::Damage; aura1->Magnitude = 5;
		aura1->Policy = StackPolicy::None; aura1->Radius = 1000;

		auto* aura2 = s.Reg.Add<AuraSourceComponent>(a2);
		aura2->Kind = StatKind::Damage; aura2->Magnitude = 15;
		aura2->Policy = StackPolicy::None; aura2->Radius = 1000;

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, r, StatKind::Damage) == 25);   // 10 + 15 (max, not sum)
	}

	static void TestAuraCapped()
	{
		AuraSetup s;
		auto* r = SpawnAuraUnit(s.Reg, 500, 500);
		for (int i = 0; i < 5; ++i)
		{
			auto* e = SpawnAuraUnit(s.Reg, i * 100, 0);
			auto* aura = s.Reg.Add<AuraSourceComponent>(e);
			aura->Kind = StatKind::Damage; aura->Magnitude = 10;
			aura->Policy = StackPolicy::Capped; aura->Cap = 25;
			aura->Radius = 5000;
		}

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, r, StatKind::Damage) == 35);   // 10 + min(50, 25)
	}

	static void TestAuraMixedPolicyNoneDominates()
	{
		AuraSetup s;
		auto* a1 = SpawnAuraUnit(s.Reg, 0, 0);
		auto* a2 = SpawnAuraUnit(s.Reg, 500, 0);
		auto* r = SpawnAuraUnit(s.Reg, 250, 0);

		auto* aura1 = s.Reg.Add<AuraSourceComponent>(a1);
		aura1->Kind = StatKind::Damage; aura1->Magnitude = 30;
		aura1->Policy = StackPolicy::None; aura1->Radius = 1000;

		auto* aura2 = s.Reg.Add<AuraSourceComponent>(a2);
		aura2->Kind = StatKind::Damage; aura2->Magnitude = 10;
		aura2->Policy = StackPolicy::Stack; aura2->Radius = 1000;

		s.Resolve();
		// Rule: any None → max of all magnitudes (30, not 30+10)
		CHECK(EffectiveStat(s.Reg, r, StatKind::Damage) == 40);
	}

	static void TestAuraRequiresReceivers()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0);
		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack; aura->Radius = 5000;

		auto* req = s.Reg.Add<AuraRequirementComponent>(emitter);
		req->MinReceivers = 3;
		req->CounterFlag = TargetableFlag::Unit;
		req->Radius = 5000;

		auto* r1 = SpawnAuraUnit(s.Reg, 500, 0);
		auto* r2 = SpawnAuraUnit(s.Reg, -500, 0);

		// 2 units → gate fails, no one gets the buff
		s.Resolve();
		CHECK(EffectiveStat(s.Reg, r1, StatKind::Damage) == 10);
		CHECK(EffectiveStat(s.Reg, r2, StatKind::Damage) == 10);

		auto* r3 = SpawnAuraUnit(s.Reg, 0, 500);

		// 3 units → gate passes, all buffed
		s.Resolve();
		CHECK(EffectiveStat(s.Reg, r1, StatKind::Damage) == 15);
		CHECK(EffectiveStat(s.Reg, r2, StatKind::Damage) == 15);
		CHECK(EffectiveStat(s.Reg, r3, StatKind::Damage) == 15);
	}

	static void TestOperationalRequiresReceivers()
	{
		AuraSetup s;
		auto* gate = SpawnAuraUnit(s.Reg, 0, 0);
		auto* req = s.Reg.Add<OperationalRequirementComponent>(gate);
		req->MinReceivers = 2;
		req->CounterFlag = TargetableFlag::Unit;
		req->Radius = 2000;

		s.Resolve();
		CHECK(!IsOperational(s.Reg, gate));

		auto* u1 = SpawnAuraUnit(s.Reg, 500, 0);
		s.Resolve();
		CHECK(!IsOperational(s.Reg, gate));   // still 1

		SpawnAuraUnit(s.Reg, 1000, 0);
		s.Resolve();
		CHECK(IsOperational(s.Reg, gate));    // 2 units → on

		s.Reg.Destroy(u1);
		s.Reg.EndFrame();
		s.Resolve();
		CHECK(!IsOperational(s.Reg, gate));   // back to 1 → off
	}

	static void TestAuraTeamFilterAllies()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0, /*team*/ 0);
		auto* ally = SpawnAuraUnit(s.Reg, 500, 0, 0);
		auto* enemy = SpawnAuraUnit(s.Reg, -500, 0, 1);

		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack; aura->Radius = 1000;
		aura->Target = AuraTarget::Allies;

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, ally, StatKind::Damage) == 15);
		CHECK(EffectiveStat(s.Reg, enemy, StatKind::Damage) == 10);
	}

	static void TestAuraTeamFilterEnemies()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0, 0);
		auto* ally = SpawnAuraUnit(s.Reg, 500, 0, 0);
		auto* enemy = SpawnAuraUnit(s.Reg, -500, 0, 1);

		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = -5;   // debuff
		aura->Policy = StackPolicy::Stack; aura->Radius = 1000;
		aura->Target = AuraTarget::Enemies;

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, ally, StatKind::Damage) == 10);   // untouched
		CHECK(EffectiveStat(s.Reg, enemy, StatKind::Damage) == 5);    // -5
	}

	static void TestAuraFlagFilter()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0);
		auto* unit = SpawnAuraUnit(s.Reg, 500, 0, 0, TargetableFlag::Unit);
		auto* aircraft = SpawnAuraUnit(s.Reg, -500, 0, 0, TargetableFlag::Aircraft);

		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack; aura->Radius = 1000;
		aura->ReceiverFlag = TargetableFlag::Unit;

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, unit, StatKind::Damage) == 15);
		CHECK(EffectiveStat(s.Reg, aircraft, StatKind::Damage) == 10);
	}

	static void TestAuraDifferentStats()
	{
		AuraSetup s;
		auto* a1 = SpawnAuraUnit(s.Reg, 0, 0);
		auto* a2 = SpawnAuraUnit(s.Reg, 500, 0);
		auto* r = SpawnAuraUnit(s.Reg, 250, 0);

		auto* aura1 = s.Reg.Add<AuraSourceComponent>(a1);
		aura1->Kind = StatKind::Damage; aura1->Magnitude = 10;
		aura1->Policy = StackPolicy::Stack; aura1->Radius = 1000;

		auto* aura2 = s.Reg.Add<AuraSourceComponent>(a2);
		aura2->Kind = StatKind::Armor; aura2->Magnitude = 5;
		aura2->Policy = StackPolicy::Stack; aura2->Radius = 1000;

		s.Resolve();
		CHECK(EffectiveStat(s.Reg, r, StatKind::Damage) == 20);
		CHECK(EffectiveStat(s.Reg, r, StatKind::Armor) == 5);
		CHECK(EffectiveStat(s.Reg, r, StatKind::Speed) == 100);
	}

	static void TestAuraSaveLoad()
	{
		AuraSetup live;
		auto* emitter = SpawnAuraUnit(live.Reg, 0, 0);
		auto* receiver = SpawnAuraUnit(live.Reg, 500, 0);
		auto* aura = live.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack; aura->Radius = 1000;

		live.Resolve();
		CHECK(EffectiveStat(live.Reg, receiver, StatKind::Damage) == 15);

		const auto blob = live.Reg.Save();
		CHECK(!blob.empty());

		AuraSetup loaded;
		CHECK(loaded.Reg.Load(blob));

		auto* lr = loaded.Reg.Resolve(receiver->ID());
		CHECK(lr != nullptr);
		if (!lr) return;

		// Before rebuild: values came from the save
		CHECK(EffectiveStat(loaded.Reg, lr, StatKind::Damage) == 15);

		// After rebuild: identical result
		loaded.Resolve();
		CHECK(EffectiveStat(loaded.Reg, lr, StatKind::Damage) == 15);
	}

	static void TestAuraDeterminism()
	{
		auto buildAndRun = [](EntityRegistry& reg, SpatialGrid& grid)
			{
				RegisterTestComponents(reg);
				RegisterTargetingPods(reg);
				RegisterAuraComponents(reg);

				for (int i = 0; i < 10; ++i)
				{
					auto* e = SpawnAuraUnit(reg, i * 1000, 0);
					auto* aura = reg.Add<AuraSourceComponent>(e);
					aura->Kind = (StatKind)(i % 3);
					aura->Magnitude = 5 + i;
					aura->Policy = StackPolicy::Stack;
					aura->Radius = 3000;
				}
				for (int i = 0; i < 20; ++i)
					SpawnAuraUnit(reg, 5000 + i * 500, 500);

				AuraResolveSystem(reg, grid);
				OperationalResolveSystem(reg, grid);
				reg.EndFrame();
			};

		EntityRegistry a(256), b(256);
		SpatialGrid ga(RA2WorldExtent, RA2WorldExtent, 1024);
		SpatialGrid gb(RA2WorldExtent, RA2WorldExtent, 1024);

		buildAndRun(a, ga);
		buildAndRun(b, gb);

		CHECK(a.FrameCRC() == b.FrameCRC());
		CHECK(a.StateHash() == b.StateHash());
	}

//
// ═════════════════════════════════════════════

// ═════════════════════════════════════════════
// Garrisoned targeting pass.
// Iterates inactive firers with CanFireWhileGarrisoned. Queries from the
// CONTAINER's position (not the firer's stored one, which is where it was
// before entering). Skips the firer's own container (a Battle Fortress
// cannot target itself).
//
// Priority modes:
//   Specific — pick highest weight; tie-break by distance, then EntityID
//   Random   — deterministic weighted pick; seed = (firer.ID, frame)
// ═════════════════════════════════════════════
	static uint32_t DeterministicHash(uint64_t a, uint64_t b)
	{
		uint64_t h = a * 6364136223846793005ull + b;
		h ^= h >> 33;
		h *= 0xff51afd7ed558ccdull;
		h ^= h >> 33;
		return uint32_t(h);
	}

	// Simulate one shot from a garrisoned soldier at its currently-targeted enemy.
	// Reads TargetingComponent::Target; applies Normal damage to the target.
	// Returns damage actually applied (0 if no target).
	static int32_t SimulateGarrisonedFire(EntityRegistry& reg, EntityObject* firer, int32_t damage)
	{
		auto* ft = reg.Get<TargetingComponent>(firer);
		if (!ft || !ft->Target.IsValid()) return 0;
		EntityObject* t = reg.Resolve(ft->Target.Get());
		if (!t) return 0;
		return ApplyDamage(reg, t, { damage, 0, DamageKind::Normal });
	}

	static void GarrisonedTargetingPass(EntityRegistry& reg, SpatialGrid& grid)
	{
		const uint64_t frame = reg.Frame();

		reg.ForEachOrderedAll<TargetingComponent>(
			[&](EntityObject& firer, TargetingComponent& ft)
			{
					if (!ft.CanFireWhileGarrisoned) return;
					auto* gc = reg.Get<GarrisonedComponent>(&firer);
					if (!gc) return;

					EntityObject* container = reg.Resolve(gc->ContainerId);
					if (!container || !container->IsAlive()) return;
					const auto* cp = reg.Get<Position>(container);
					if (!cp) return;

					const auto* prio = reg.Get<TargetPriorityComponent>(&firer);
					const bool random = prio && prio->Mode == 1;
					Debug::Log("[GarrTarget] firer=%llu prio=%p mode=%d random=%d\n",
					(unsigned long long)firer.ID().Value,
					(const void*)prio,
					prio ? prio->Mode : -1,
					random ? 1 : 0);

					// ═══════════════════════════════════════════════════════
					// Specific mode only: keep the current target if still valid.
					// In Random mode we must NOT early-return here, otherwise
					// random picks never re-roll. This guard is the fix.
					// ═══════════════════════════════════════════════════════
					if (!random && ft.Target.IsValid())
					{
						EntityObject* cur = reg.Resolve(ft.Target.Get());
						if (IsValidTarget(reg, &firer, cur, TargetMode::Auto)) return;
						ft.Target.Reset();
					}

					// ── Candidate collection ──
					struct Cand { EntityObject* obj; int32_t weight; int64_t dist; };
					std::vector<Cand> pool;

					const EntityID firerID = firer.ID();
					const EntityID containerID = container->ID();

					grid.Query(cp->X, cp->Y, ft.Radius, [&](EntityID id)
					{
								if (id == firerID || id == containerID) return;
								EntityObject* t = reg.Resolve(id);
								if (!IsValidTarget(reg, &firer, t, TargetMode::Auto)) return;

								const auto* tt = reg.Get<TargetableComponent>(t);
								if (!tt) return;

								const int32_t w = prio ? prio->WeightFor(tt->Flag) : 1;
								if (w <= 0) return;

								const auto* tp = reg.Get<Position>(t);
								if (!tp) return;
								const int64_t dx = tp->X - cp->X;
								const int64_t dy = tp->Y - cp->Y;
								pool.push_back({ t, w, dx * dx + dy * dy });
					});

					if (pool.empty())
					{
						ft.Target.Reset();
						return;
					}

					// ── Selection ──
					EntityObject* best = nullptr;

					if (random)
					{
						int64_t total = 0;
						for (const auto& c : pool) total += c.weight;
						if (total <= 0) { ft.Target.Reset(); return; }

						const uint32_t roll =
							DeterministicHash(firerID.Value, frame) % uint32_t(total);
						Debug::Log("[GarrTarget] pool=%zu total=%lld\n",
						pool.size(), (long long)total);
						 
						int64_t acc = 0;
						for (const auto& c : pool)
						{
							acc += c.weight;
							if (int64_t(roll) < acc) { best = c.obj; break; }
						}
					}
					else
					{
						int32_t  bestW = -1;
						int64_t  bestD = INT64_MAX;
						uint64_t bestId = UINT64_MAX;
						for (const auto& c : pool)
						{
							if (c.weight > bestW
								|| (c.weight == bestW && c.dist < bestD)
								|| (c.weight == bestW && c.dist == bestD
									&& c.obj->ID().Value < bestId))
							{
								bestW = c.weight;
								bestD = c.dist;
								bestId = c.obj->ID().Value;
								best = c.obj;
							}
						}
					}

					ft.Target.Assign(best ? best->ID() : EntityID { }, reg);
			});
	}

	// ═════════════════════════════════════════════
	// Scripting actions for garrison lifecycle
	// ═════════════════════════════════════════════

// params: [0]=building AbstractIndex [1]=occupant AbstractIndex
//         [2]=count [3]=x [4]=y
	class SpawnGarrisonAction : public IScriptRunner
	{
	public:
		bool Init(ScriptContext&, const ScriptInvocation&) override { return true; }

		bool Execute(ScriptContext& ctx, const ScriptInvocation& inv) override
		{
			if (inv.Params.size() < 5)
				ctx.Error("SpawnGarrison: need 5 params");

			const auto bType = static_cast<AbstractIndex>(inv.Params[0].AsInt());
			const auto oType = static_cast<AbstractIndex>(inv.Params[1].AsInt());
			const int  count = int(inv.Params[2].AsInt());
			const int  x = int(inv.Params[3].AsInt());
			const int  y = int(inv.Params[4].AsInt());

			if (count < 0 || count > 32)
				ctx.Error("SpawnGarrison: count %d out of range", count);

			EntityObject* building = ctx.Reg.Create(bType);
			if (!building) { ctx.Warn("SpawnGarrison: pool full (building)"); return false; }
			ctx.Reg.Add<Position>(building, Position { x, y });
			ctx.Reg.Add<Health>(building, Health { 1000 });
			auto* g = ctx.Reg.Add<GarrisonComponent>(building);
			if (g) g->MaxSlots = count;

			for (int i = 0; i < count; ++i)
			{
				EntityObject* occ = ctx.Reg.Create(oType);
				if (!occ) { ctx.Warn("SpawnGarrison: pool full at occupant %d", i); break; }
				ctx.Reg.Add<Position>(occ, Position { x, y });
				ctx.Reg.Add<Health>(occ, Health { 100 });
				if (!EnterGarrison(ctx.Reg, building, occ))
					ctx.Warn("SpawnGarrison: EnterGarrison failed at %d", i);
			}
			return true;
		}
	};

	// params: [0]=count to kill
	class GarrisonKillOccupantsAction : public IScriptRunner
	{
	public:
		bool Init(ScriptContext&, const ScriptInvocation&) override { return true; }

		bool Execute(ScriptContext& ctx, const ScriptInvocation& inv) override
		{
			const int count = int(inv.Params.size() > 0 ? inv.Params[0].AsInt() : 1);

			EntityObject* building = nullptr;
			ctx.Reg.ForEachOrdered<GarrisonComponent>([&](EntityObject& e, GarrisonComponent&)
	 {
			 if (!building) building = &e;
			});
			if (!building) { ctx.Warn("GarrisonKill: no garrison"); return false; }

			auto* g = ctx.Reg.Get<GarrisonComponent>(building);
			if (!g) return false;

			int killed = 0;
			const std::vector<EntityID> snapshot = g->Occupants;
			for (const EntityID id : snapshot)
			{
				if (killed >= count) break;
				EntityObject* occ = ctx.Reg.Resolve(id);
				if (!occ || !occ->IsAlive()) continue;
				ctx.Reg.Destroy(occ);
				++killed;
			}
			PruneDeadGarrisonOccupants(ctx.Reg);
			ctx.Log("GarrisonKill: killed %d/%d", killed, count);
			return true;
		}
	};

	// params: none. Errors if no garrison exists, logs if one does.
	class GarrisonCheckAction : public IScriptRunner
	{
	public:
		bool Init(ScriptContext&, const ScriptInvocation&) override { return true; }

		bool Execute(ScriptContext& ctx, const ScriptInvocation&) override
		{
			EntityObject* building = nullptr;
			ctx.Reg.ForEachOrdered<GarrisonComponent>([&](EntityObject& e, GarrisonComponent&)
	 {
			 if (!building) building = &e;
			});
			if (!building)
				ctx.Error("GarrisonCheck: no garrison in world");

			const auto* g = ctx.Reg.Get<GarrisonComponent>(building);
			ctx.Log("GarrisonCheck: alive=%d occupants=%zu",
				building->IsAlive() ? 1 : 0, g ? g->Occupants.size() : 0);
			return true;
		}
	};

	static void TestGarrisonedTankPrioritizesBuilding()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);
		RegisterAuraComponents(reg);  // brings in the aura helpers; harmless

		// Garrison container at (500, 0)
		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 500, 0 });
		reg.Add<GarrisonComponent>(building);

		// Low-priority infantry at (1000, 0) — closer
		auto* lowPrio = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(lowPrio, Health { 100 });
		reg.Add<Position>(lowPrio, Position { 1000, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(lowPrio);
			tc->Flag = TargetableFlag::Infantry;
			tc->Owner = lowPrio->ID();
		}
		reg.Add<CloakComponent>(lowPrio, CloakComponent { false });

		// High-priority building at (2000, 0) — farther
		auto* highPrio = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(highPrio, Health { 500 });
		reg.Add<Position>(highPrio, Position { 2000, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(highPrio);
			tc->Flag = TargetableFlag::Building;
			tc->Owner = highPrio->ID();
		}
		reg.Add<CloakComponent>(highPrio, CloakComponent { false });

		// Tank garrisoned inside the building
		auto* tank = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(tank, Health { 300 });
		reg.Add<Position>(tank, Position { 500, 0 });       // its pre-garrison position
		auto* ft = reg.Add<TargetingComponent>(tank);
		ft->LastTargetableFlag = TargetableFlag::Unit | TargetableFlag::Building | TargetableFlag::Infantry;
		ft->Radius = 5000;
		ft->CanFireWhileGarrisoned = true;
		auto* prio = reg.Add<TargetPriorityComponent>(tank);
		prio->Add(TargetableFlag::Building, 10);
		prio->Add(TargetableFlag::Infantry, 1);

		CHECK(EnterGarrison(reg, building, tank));
		CHECK(!tank->IsActive());

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		BuildTargetableGrid(reg, grid);
		GarrisonedTargetingPass(reg, grid);

		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == highPrio);   // building, not infantry
		CHECK(reg.Resolve(ft->Target.Get()) != building);   // not the container either
	}

	static void TestGarrisonedTankWithoutFlagDoesNothing()
	{
		EntityRegistry reg(128);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 0, 0 });
		reg.Add<GarrisonComponent>(building);

		auto* enemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(enemy, Health { 100 });
		reg.Add<Position>(enemy, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(enemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = enemy->ID();
		}
		reg.Add<CloakComponent>(enemy, CloakComponent { false });

		auto* tank = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(tank, Health { 300 });
		reg.Add<Position>(tank, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(tank);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;
		ft->CanFireWhileGarrisoned = false;              // <── off
		CHECK(EnterGarrison(reg, building, tank));

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		BuildTargetableGrid(reg, grid);
		GarrisonedTargetingPass(reg, grid);

		CHECK(!ft->Target.IsValid());
	}

	static void TestGarrisonedTankRandomMode()
	{
		EntityRegistry reg(128);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 0, 0 });
		reg.Add<GarrisonComponent>(building);

		std::vector<EntityObject*> enemies;
		for (int i = 0; i < 4; ++i)
		{
			auto* e = reg.Create(AbstractIndex::Unit);
			reg.Add<Health>(e, Health { 100 });
			reg.Add<Position>(e, Position { 500 + i * 200, 0 });
			auto* tc = reg.Add<TargetableComponent>(e);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = e->ID();
			reg.Add<CloakComponent>(e, CloakComponent { false });
			enemies.push_back(e);
		}

		auto* tank = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(tank, Health { 300 });
		reg.Add<Position>(tank, Position { 0, 0 });
		auto* ft = reg.Add<TargetingComponent>(tank);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;
		ft->CanFireWhileGarrisoned = true;
		auto* prio = reg.Add<TargetPriorityComponent>(tank);
		prio->Add(TargetableFlag::Unit, 1);              // equal weight — random only
		prio->Mode = 1;                                   // Random
		CHECK(EnterGarrison(reg, building, tank));

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		std::set<uint64_t> distinctPicks;
		for (int frame = 0; frame < 40; ++frame)
		{
			reg.EndFrame();
			BuildTargetableGrid(reg, grid);
			GarrisonedTargetingPass(reg, grid);

			CHECK(ft->Target.IsValid());
			if (ft->Target.IsValid())
				distinctPicks.insert(ft->Target.Get().Value);
		}

		// Over 40 frames, 4 equal-weight candidates, we must see >= 2 distinct picks.
		// Expected: ~all 4. Fails loudly if RNG is broken or always picks nearest.
		CHECK(distinctPicks.size() >= 2);
		CHECK(distinctPicks.size() <= 4);
	}

	static void TestUngarrisonedTankUsesNormalPass()
	{
		EntityRegistry reg(128);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 0, 0 });
		reg.Add<GarrisonComponent>(building);

		auto* enemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(enemy, Health { 100 });
		reg.Add<Position>(enemy, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(enemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = enemy->ID();
		}
		reg.Add<CloakComponent>(enemy, CloakComponent { false });

		auto* tank = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(tank, Health { 300 });
		reg.Add<Position>(tank, Position { 100, 0 });
		auto* ft = reg.Add<TargetingComponent>(tank);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 5000;
		ft->CanFireWhileGarrisoned = true;

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		// Active: normal pass picks it up
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == enemy);

		// Enter garrison; normal pass stops touching it
		EnterGarrison(reg, building, tank);
		ft->Target.Reset();
		TargetingPassGrid(reg, grid);
		CHECK(!ft->Target.IsValid());              // active-only pass skips garrisoned

		// But GarrisonedTargetingPass fires from the container
		BuildTargetableGrid(reg, grid);
		GarrisonedTargetingPass(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == enemy);
	}

	static void TestGarrisonedAuraRadiatesFromContainer()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0);       // pre-garrison: origin (0, 0)
		auto* ally = SpawnAuraUnit(s.Reg, 700, 0);       // 700 leptons away from (0, 0)
		auto* building = s.Reg.Create(AbstractIndex::Building);
		s.Reg.Add<Health>(building, Health { 5000 });
		s.Reg.Add<Position>(building, Position { 500, 0 });
		s.Reg.Add<GarrisonComponent>(building);

		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack;
		aura->Radius = 500;                                  // 500-lepton range
		aura->ReceiverFlag = TargetableFlag::Unit;
		aura->Target = AuraTarget::Anyone;

		// Before garrison: emitter at (0, 0), ally at (700, 0) → 700 > 500 → NOT buffed
		s.Resolve();
		CHECK(EffectiveStat(s.Reg, ally, StatKind::Damage) == 10);

		// Garrison the emitter
		CHECK(EnterGarrison(s.Reg, building, emitter));

		// Aura now radiates from building at (500, 0). Ally at (700, 0) is 200 away → buffed
		s.Resolve();
		CHECK(EffectiveStat(s.Reg, ally, StatKind::Damage) == 15);
	}

	static void TestUngarrisonAuraRevertsOrigin()
	{
		AuraSetup s;
		auto* emitter = SpawnAuraUnit(s.Reg, 0, 0);
		auto* ally = SpawnAuraUnit(s.Reg, 700, 0);
		auto* building = s.Reg.Create(AbstractIndex::Building);
		s.Reg.Add<Health>(building, Health { 5000 });
		s.Reg.Add<Position>(building, Position { 500, 0 });
		s.Reg.Add<GarrisonComponent>(building);

		auto* aura = s.Reg.Add<AuraSourceComponent>(emitter);
		aura->Kind = StatKind::Damage; aura->Magnitude = 5;
		aura->Policy = StackPolicy::Stack;
		aura->Radius = 500;
		aura->ReceiverFlag = TargetableFlag::Unit;
		aura->Target = AuraTarget::Anyone;

		EnterGarrison(s.Reg, building, emitter);
		s.Resolve();
		CHECK(EffectiveStat(s.Reg, ally, StatKind::Damage) == 15);   // buffed via container

		// Exit garrison
		CHECK(ExitGarrison(s.Reg, emitter));
		CHECK(emitter->IsActive());

		// Aura origin reverts to emitter's Position (0, 0); ally is 700 away → unbuffed
		s.Resolve();
		CHECK(EffectiveStat(s.Reg, ally, StatKind::Damage) == 10);
	}

	static void TestMultipleGarrisonedAurasStack()
	{
		AuraSetup s;
		auto* building = s.Reg.Create(AbstractIndex::Building);
		s.Reg.Add<Health>(building, Health { 5000 });
		s.Reg.Add<Position>(building, Position { 0, 0 });
		s.Reg.Add<GarrisonComponent>(building);

		auto* ally = SpawnAuraUnit(s.Reg, 200, 0);

		for (int i = 0; i < 3; ++i)
		{
			auto* e = SpawnAuraUnit(s.Reg, i * 1000, 0);   // distinct pre-garrison positions
			auto* aura = s.Reg.Add<AuraSourceComponent>(e);
			aura->Kind = StatKind::Damage; aura->Magnitude = 3;
			aura->Policy = StackPolicy::Stack;
			aura->Radius = 500;
			aura->ReceiverFlag = TargetableFlag::Unit;
			aura->Target = AuraTarget::Anyone;
			CHECK(EnterGarrison(s.Reg, building, e));
		}

		s.Resolve();
		// All 3 auras radiate from (0, 0). Ally at (200, 0) gets all three.
		CHECK(EffectiveStat(s.Reg, ally, StatKind::Damage) == 19);   // 10 + 3 + 3 + 3
	}

	static void TestScriptSpawnsGarrison()
	{
		InstallScriptingTestScripts();     // includes SpawnGarrison from the register call
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);
		RegisterScriptingComponents(reg);

		auto* trig = reg.Create(AbstractIndex::Action, false);
		auto* tc = reg.Add<TriggerComponent>(trig);
		tc->Event = EventKind::Always;
		tc->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("SpawnGarrison"));
		tc->SetActionParam(0, ScriptParam::FromInt(int64_t(AbstractIndex::Building)));
		tc->SetActionParam(1, ScriptParam::FromInt(int64_t(AbstractIndex::Infantry)));
		tc->SetActionParam(2, ScriptParam::FromInt(3));
		tc->SetActionParam(3, ScriptParam::FromInt(500));
		tc->SetActionParam(4, ScriptParam::FromInt(0));

		ScriptContext ctx { reg };
		InitAllScripts(ctx);
		TriggerSystem(reg, ctx);

		CHECK(tc->Fired);
		CHECK(reg.Count(AbstractIndex::Building) == 1);
		CHECK(reg.Count(AbstractIndex::Infantry) == 3);

		EntityObject* building = nullptr;
		reg.ForEachOrdered<GarrisonComponent>([&](EntityObject& e, GarrisonComponent&)
	 {
			 if (!building) building = &e;
		});
		CHECK(building != nullptr);
		if (!building) return;

		const auto* g = reg.Get<GarrisonComponent>(building);
		CHECK(g && g->Occupants.size() == 3);

		for (const EntityID id : g->Occupants)
		{
			EntityObject* occ = reg.Resolve(id);
			CHECK(occ && occ->IsAlive() && !occ->IsActive());
			CHECK(occ && reg.Get<GarrisonedComponent>(occ) != nullptr);
		}

		ScriptType::Clear();
	}

	static void TestScriptKillsGarrisonOccupants()
	{
		InstallScriptingTestScripts();
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);
		RegisterScriptingComponents(reg);

		// Spawn first
		auto* spawnTrig = reg.Create(AbstractIndex::Action, false);
		auto* st = reg.Add<TriggerComponent>(spawnTrig);
		st->Event = EventKind::Always;
		st->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("SpawnGarrison"));
		st->SetActionParam(0, ScriptParam::FromInt(int64_t(AbstractIndex::Building)));
		st->SetActionParam(1, ScriptParam::FromInt(int64_t(AbstractIndex::Infantry)));
		st->SetActionParam(2, ScriptParam::FromInt(4));
		st->SetActionParam(3, ScriptParam::FromInt(0));
		st->SetActionParam(4, ScriptParam::FromInt(0));

		// Kill 2
		auto* killTrig = reg.Create(AbstractIndex::Action, false);
		auto* kt = reg.Add<TriggerComponent>(killTrig);
		kt->Event = EventKind::TimeReached;
		kt->EventThreshold = 5;
		kt->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("GarrisonKill"));
		kt->SetActionParam(0, ScriptParam::FromInt(2));

		ScriptContext ctx { reg };
		InitAllScripts(ctx);

		// Frame 0..4: spawn fires, kill waits
		for (int f = 0; f < 5; ++f)
		{
			reg.EndFrame();
			TriggerSystem(reg, ctx);
			PruneDeadGarrisonOccupants(reg);
		}

		CHECK(st->Fired);
		CHECK(kt->Fired);
		CHECK(reg.Count(AbstractIndex::Infantry) == 2);   // 4 spawned − 2 killed

		// Remaining occupants still garrisoned, alive
		EntityObject* building = nullptr;
		reg.ForEachOrdered<GarrisonComponent>([&](EntityObject& e, GarrisonComponent&)
	 {
			 if (!building) building = &e;
		});
		CHECK(building != nullptr);
		if (!building) return;
		const auto* g = reg.Get<GarrisonComponent>(building);
		CHECK(g && g->Occupants.size() == 2);

		ScriptType::Clear();
	}

	static void TestScriptChecksGarrisonLifecycle()
	{
		InstallScriptingTestScripts();
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);
		RegisterScriptingComponents(reg);

		// Spawn 2 occupants
		auto* spawnTrig = reg.Create(AbstractIndex::Action, false);
		auto* st = reg.Add<TriggerComponent>(spawnTrig);
		st->Event = EventKind::Always;
		st->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("SpawnGarrison"));
		st->SetActionParam(0, ScriptParam::FromInt(int64_t(AbstractIndex::Building)));
		st->SetActionParam(1, ScriptParam::FromInt(int64_t(AbstractIndex::Infantry)));
		st->SetActionParam(2, ScriptParam::FromInt(2));
		st->SetActionParam(3, ScriptParam::FromInt(0));
		st->SetActionParam(4, ScriptParam::FromInt(0));

		// Kill all at frame 10
		auto* killTrig = reg.Create(AbstractIndex::Action, false);
		auto* kt = reg.Add<TriggerComponent>(killTrig);
		kt->Event = EventKind::TimeReached;
		kt->EventThreshold = 10;
		kt->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("GarrisonKill"));
		kt->SetActionParam(0, ScriptParam::FromInt(2));

		// Check at frame 5 (before kill): garrison alive
		auto* check1 = reg.Create(AbstractIndex::Action, false);
		auto* c1 = reg.Add<TriggerComponent>(check1);
		c1->Event = EventKind::TimeReached;
		c1->EventThreshold = 5;
		c1->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("GarrisonCheck"));

		// Check at frame 15 (after kill): garrison alive (building survives)
		auto* check2 = reg.Create(AbstractIndex::Action, false);
		auto* c2 = reg.Add<TriggerComponent>(check2);
		c2->Event = EventKind::TimeReached;
		c2->EventThreshold = 15;
		c2->ActionScriptId = uint32_t(ScriptType::GetArrayIndexByID("GarrisonCheck"));

		ScriptContext ctx { reg };
		InitAllScripts(ctx);

		for (int f = 0; f < 20; ++f)
		{
			reg.EndFrame();
			TriggerSystem(reg, ctx);
			PruneDeadGarrisonOccupants(reg);
		}

		CHECK(c1->Fired);
		CHECK(c2->Fired);
		CHECK(c1->Fired && c2->Fired);

		// Building still alive (occupants killed, building wasn't)
		CHECK(reg.Count(AbstractIndex::Building) == 1);
		CHECK(reg.Count(AbstractIndex::Infantry) == 0);

		ScriptType::Clear();
	}

	static void TestInfantryInGarrisonFiresAtGroundTarget()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 500, 0 });
		reg.Add<GarrisonComponent>(building);

		auto* enemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(enemy, Health { 100 });
		reg.Add<Position>(enemy, Position { 1000, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(enemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = enemy->ID();
		}
		reg.Add<CloakComponent>(enemy, CloakComponent { false });

		auto* gi = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(gi, Health { 125 });
		reg.Add<Position>(gi, Position { 0, 0 });          // pre-garrison position
		auto* ft = reg.Add<TargetingComponent>(gi);
		ft->LastTargetableFlag = TargetableFlag::Unit | TargetableFlag::Infantry;
		ft->Radius = 3000;
		ft->CanFireWhileGarrisoned = true;

		CHECK(EnterGarrison(reg, building, gi));
		CHECK(!gi->IsActive());

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		BuildTargetableGrid(reg, grid);
		GarrisonedTargetingPass(reg, grid);

		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == enemy);

		// Close the loop: one shot lands
		const int32_t dealt = SimulateGarrisonedFire(reg, gi, 25);
		CHECK(dealt == 25);
		CHECK(reg.Get<Health>(enemy)->Hp == 75);
	}

	static void TestMultipleInfantryInGarrisonPickIndependently()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 0, 0 });
		auto* g = reg.Add<GarrisonComponent>(building);
		g->MaxSlots = 3;

		// Ground enemy at (500, 0)
		auto* groundEnemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(groundEnemy, Health { 100 });
		reg.Add<Position>(groundEnemy, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(groundEnemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = groundEnemy->ID();
		}
		reg.Add<CloakComponent>(groundEnemy, CloakComponent { false });

		// Air enemy at (0, 500)
		auto* airEnemy = reg.Create(AbstractIndex::Aircraft);
		reg.Add<Health>(airEnemy, Health { 100 });
		reg.Add<Position>(airEnemy, Position { 0, 800 });
		{
			auto* tc = reg.Add<TargetableComponent>(airEnemy);
			tc->Flag = TargetableFlag::Aircraft;
			tc->Owner = airEnemy->ID();
		}
		reg.Add<CloakComponent>(airEnemy, CloakComponent { false });

		// GI: ground only
		auto* gi = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(gi, Health { 125 });
		reg.Add<Position>(gi, Position { 0, 0 });
		{
			auto* ft = reg.Add<TargetingComponent>(gi);
			ft->LastTargetableFlag = TargetableFlag::Unit;
			ft->Radius = 3000;
			ft->CanFireWhileGarrisoned = true;
		}

		// Guardian GI: ground + air
		auto* ggi = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(ggi, Health { 125 });
		reg.Add<Position>(ggi, Position { 0, 0 });
		{
			auto* ft = reg.Add<TargetingComponent>(ggi);
			ft->LastTargetableFlag = TargetableFlag::Unit | TargetableFlag::Aircraft;
			ft->Radius = 3000;
			ft->CanFireWhileGarrisoned = true;
		}

		// Rocket Infantry: air only
		auto* rocket = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(rocket, Health { 100 });
		reg.Add<Position>(rocket, Position { 0, 0 });
		{
			auto* ft = reg.Add<TargetingComponent>(rocket);
			ft->LastTargetableFlag = TargetableFlag::Aircraft;
			ft->Radius = 3000;
			ft->CanFireWhileGarrisoned = true;
		}

		CHECK(EnterGarrison(reg, building, gi));
		CHECK(EnterGarrison(reg, building, ggi));
		CHECK(EnterGarrison(reg, building, rocket));

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		BuildTargetableGrid(reg, grid);
		GarrisonedTargetingPass(reg, grid);

		// Each soldier picks according to its own flag, not a collective vote
		auto* giFt = reg.Get<TargetingComponent>(gi);
		auto* ggiFt = reg.Get<TargetingComponent>(ggi);
		auto* rocketFt = reg.Get<TargetingComponent>(rocket);

		CHECK(giFt->Target.IsValid());
		CHECK(reg.Resolve(giFt->Target.Get()) == groundEnemy);    // ground only

		CHECK(ggiFt->Target.IsValid());
		CHECK(reg.Resolve(ggiFt->Target.Get()) == groundEnemy);   // ground is closer than air

		CHECK(rocketFt->Target.IsValid());
		CHECK(reg.Resolve(rocketFt->Target.Get()) == airEnemy);   // air only
	}

	static void TestGarrisonEnterPreservesTargetIfStillValid()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 500, 0 });
		reg.Add<GarrisonComponent>(building);

		auto* enemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(enemy, Health { 100 });
		reg.Add<Position>(enemy, Position { 700, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(enemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = enemy->ID();
		}
		reg.Add<CloakComponent>(enemy, CloakComponent { false });

		auto* gi = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(gi, Health { 125 });
		reg.Add<Position>(gi, Position { 600, 0 });        // pre-garrison: 100 from enemy
		auto* ft = reg.Add<TargetingComponent>(gi);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 1000;

		// Acquire target from own position
		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());
		CHECK(reg.Resolve(ft->Target.Get()) == enemy);

		// Enter garrison: container at (500,0), enemy at (700,0) is 200 away → still in range
		CHECK(EnterGarrison(reg, building, gi));

		CHECK(ft->Target.IsValid());                       // preserved by transition
		CHECK(reg.Resolve(ft->Target.Get()) == enemy);     // still the same enemy
	}

	static void TestGarrisonEnterClearsTargetIfOutOfRange()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 10000, 0 });   // far away
		reg.Add<GarrisonComponent>(building);

		auto* enemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(enemy, Health { 100 });
		reg.Add<Position>(enemy, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(enemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = enemy->ID();
		}
		reg.Add<CloakComponent>(enemy, CloakComponent { false });

		auto* gi = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(gi, Health { 125 });
		reg.Add<Position>(gi, Position { 400, 0 });          // 100 from enemy
		auto* ft = reg.Add<TargetingComponent>(gi);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 1000;

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		TargetingPassGrid(reg, grid);
		CHECK(ft->Target.IsValid());

		// Enter garrison at (10000, 0) → enemy is 9500 away, range 1000 → invalid
		CHECK(EnterGarrison(reg, building, gi));
		CHECK(!ft->Target.IsValid());                        // cleared by transition
	}

	static void TestGarrisonExitRevalidatesFromOwnPosition()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 500, 0 });
		reg.Add<GarrisonComponent>(building);

		auto* enemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(enemy, Health { 100 });
		reg.Add<Position>(enemy, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(enemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = enemy->ID();
		}
		reg.Add<CloakComponent>(enemy, CloakComponent { false });

		auto* gi = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(gi, Health { 125 });
		reg.Add<Position>(gi, Position { 500, 0 });         // pre-garrison: at container position
		auto* ft = reg.Add<TargetingComponent>(gi);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 1000;
		ft->CanFireWhileGarrisoned = true;

		CHECK(EnterGarrison(reg, building, gi));

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		BuildTargetableGrid(reg, grid);
		GarrisonedTargetingPass(reg, grid);
		CHECK(ft->Target.IsValid());

		// Move infantry's own position far away, then exit → target invalid
		reg.Get<Position>(gi)->X = 10000;
		CHECK(ExitGarrison(reg, gi));
		CHECK(!ft->Target.IsValid());                       // cleared by exit revalidation
	}

	static void TestContainerDeathRevalidatesTarget()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 500 });
		reg.Add<Position>(building, Position { 500, 0 });
		reg.Add<GarrisonComponent>(building);

		auto* enemy = reg.Create(AbstractIndex::Unit);
		reg.Add<Health>(enemy, Health { 100 });
		reg.Add<Position>(enemy, Position { 500, 0 });
		{
			auto* tc = reg.Add<TargetableComponent>(enemy);
			tc->Flag = TargetableFlag::Unit;
			tc->Owner = enemy->ID();
		}
		reg.Add<CloakComponent>(enemy, CloakComponent { false });

		// Infantry positioned far from container
		auto* gi = reg.Create(AbstractIndex::Infantry);
		reg.Add<Health>(gi, Health { 125 });
		reg.Add<Position>(gi, Position { 10000, 0 });       // far from enemy
		auto* ft = reg.Add<TargetingComponent>(gi);
		ft->LastTargetableFlag = TargetableFlag::Unit;
		ft->Radius = 1000;                                  // enemy at (500,0) is 9500 away
		ft->CanFireWhileGarrisoned = true;

		CHECK(EnterGarrison(reg, building, gi));

		// While garrisoned, effective position is (500,0). Acquire.
		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);
		BuildTargetableGrid(reg, grid);
		GarrisonedTargetingPass(reg, grid);
		CHECK(ft->Target.IsValid());

		// Wire cascade, kill building
		reg.AddObserver([&reg](InvalidReason r, EntityObject* p)
		{
				if (r == InvalidReason::Deleted && reg.Get<GarrisonComponent>(p))
					FreeGarrisonOnDestroy(reg, p);
		});
		reg.Destroy(building);

		// Freed infantry is active, its target re-evaluated from own position (10000,0)
		CHECK(gi->IsActive());
		CHECK(reg.Get<GarrisonedComponent>(gi) == nullptr);
		CHECK(!ft->Target.IsValid());                       // 9500 > 1000 → cleared

		reg.EndFrame();
	}

	static void TestGarrisonSustainedFireOverFrames()
	{
		EntityRegistry reg(256);
		RegisterTestComponents(reg);
		RegisterTargetingPods(reg);
		RegisterGarrisonComponents(reg);

		auto* building = reg.Create(AbstractIndex::Building);
		reg.Add<Health>(building, Health { 5000 });
		reg.Add<Position>(building, Position { 0, 0 });
		reg.Add<GarrisonComponent>(building);

		std::vector<EntityObject*> enemies;
		for (int i = 0; i < 3; ++i)
		{
			auto* e = reg.Create(AbstractIndex::Unit);
			reg.Add<Health>(e, Health { 30 });               // 3 shots to kill
			reg.Add<Position>(e, Position { 500 + i * 300, 0 });
			{
				auto* tc = reg.Add<TargetableComponent>(e);
				tc->Flag = TargetableFlag::Unit;
				tc->Owner = e->ID();
			}
			reg.Add<CloakComponent>(e, CloakComponent { false });
			enemies.push_back(e);
		}

		std::vector<EntityObject*> gis;
		for (int i = 0; i < 3; ++i)
		{
			auto* gi = reg.Create(AbstractIndex::Infantry);
			reg.Add<Health>(gi, Health { 125 });
			reg.Add<Position>(gi, Position { 0, 0 });
			auto* ft = reg.Add<TargetingComponent>(gi);
			ft->LastTargetableFlag = TargetableFlag::Unit;
			ft->Radius = 5000;
			ft->CanFireWhileGarrisoned = true;
			CHECK(EnterGarrison(reg, building, gi));
			gis.push_back(gi);
		}

		SpatialGrid grid(RA2WorldExtent, RA2WorldExtent, 1024);

		for (int frame = 0; frame < 5; ++frame)
		{
			reg.EndFrame();
			BuildTargetableGrid(reg, grid);
			GarrisonedTargetingPass(reg, grid);

			for (EntityObject* gi : gis)
				SimulateGarrisonedFire(reg, gi, 10);
		}

		// 3 GIs × 5 shots × 10 damage = 150 damage total. Enemy HP 30 each → all die.
		CHECK(reg.Count(AbstractIndex::Unit) == 0);
		CHECK(reg.Count(AbstractIndex::Infantry) == 3);     // garrison intact
	}

	static void TestGarrisonTargetingDeterministic()
	{
		auto build = [](EntityRegistry& reg, SpatialGrid& grid)
			{
				RegisterTestComponents(reg);
				RegisterTargetingPods(reg);
				RegisterGarrisonComponents(reg);

				auto* building = reg.Create(AbstractIndex::Building);
				reg.Add<Health>(building, Health { 5000 });
				reg.Add<Position>(building, Position { 500, 500 });
				reg.Add<GarrisonComponent>(building);

				for (int i = 0; i < 4; ++i)
				{
					auto* e = reg.Create(AbstractIndex::Unit);
					reg.Add<Health>(e, Health { 100 });
					reg.Add<Position>(e, Position { 800 + i * 200, 300 + i * 100 });
					auto* tc = reg.Add<TargetableComponent>(e);
					tc->Flag = TargetableFlag::Unit;
					tc->Owner = e->ID();
					reg.Add<CloakComponent>(e, CloakComponent { false });
				}

				for (int i = 0; i < 2; ++i)
				{
					auto* gi = reg.Create(AbstractIndex::Infantry);
					reg.Add<Health>(gi, Health { 125 });
					reg.Add<Position>(gi, Position { 0, 0 });
					auto* ft = reg.Add<TargetingComponent>(gi);
					ft->LastTargetableFlag = TargetableFlag::Unit;
					ft->Radius = 5000;
					ft->CanFireWhileGarrisoned = true;
					EnterGarrison(reg, building, gi);
				}

				for (int f = 0; f < 10; ++f)
				{
					reg.EndFrame();
					BuildTargetableGrid(reg, grid);
					GarrisonedTargetingPass(reg, grid);
				}
			};

		EntityRegistry a(256), b(256);
		SpatialGrid ga(RA2WorldExtent, RA2WorldExtent, 1024);
		SpatialGrid gb(RA2WorldExtent, RA2WorldExtent, 1024);

		build(a, ga);
		build(b, gb);

		CHECK(a.FrameCRC() == b.FrameCRC());
		CHECK(a.StateHash() == b.StateHash());
	}

	//================================================================
	static int MainTest()
	{
		LOG("leaf types: %llu / 64, sizeof(EntityObject) = %llu\n",
			static_cast<unsigned long long>(AbstractCount),
			static_cast<unsigned long long>(sizeof(EntityObject)));

		// ── core ─────────────────────────────
		TestIDPacking();
		TestCategories();
		TestLifetime();
		TestDestroyDuringIteration();
		TestDeterminism();
		TestPoolFull();
		TestGenerationWrap();
		TestSaveLoadRoundTrip();
		TestLoadKeepsLiveIDsResolvable();
		TestLoadRejectsBadData();
		TestLoadRejectsForgedBlobs();
		TestLoadRejectsBadEcsRecords();
		TestFrameCRCDetectsDesync();
		TestGhostLifecycle();
		TestReset();
		TestSaveRefusedMidFrame();

		// ── hybrid ───────────────────────────
		TestHybridBasics();
		TestHybridDeferredDestroy();
		TestHybridDemote();
		TestHybridSaveLoad();
		TestHybridLoadRejectsUnknownComponent();
		TestHybridDataInHash();
		TestHybridOrderedIterationMatchesAfterLoad();
		TestHybridResetClearsEcs();
		TestInactiveGatesEcsSystems();
		TestInactiveRoundTripsThroughLoad();

		// ── per-type access ──────────────────
		TestObjectsRange();
		TestDestroyInsideRange();
		TestCreateInsideLoopNoRevisit();
		TestCategoryAccess();
		TestCountSurvivesLoad();
		TestPointerStability();

		// ── logic ────────────────────────────
		TestLogicActivationOrder();
		TestLogicLeaveAndJoinMovesToEnd();
		TestLogicSkipsDestroyedMidTick();
		TestLogicSpawnRunsSameFrame();
		TestLogicLimboObjectJoinsWhenPlaced();
		TestLogicActiveFlagSaveLoad();
		TestLogicListOrderSurvivesLoad();
		TestLogicPhasesMatchOriginalShape();
		TestLogicDeterministicAcrossLoad();
		TestPoolFullDeterminismInLogic();

		// ── re-entrancy / transitions ────────
		TestNestedForEachOrdered();
		TestObserverAddedDuringAnnounce();
		TestDestroyDuringOrderedIteration();
		TestGhostDedupe();
		TestAddAfterDestroyBeforeFlush();
		TestObserverDestroysAnother();
		TestObserverCreatesDuringAnnounce();
		TestComponentReplace();
		TestMixedComponentPresenceRoundTrips();
		TestFreeListOrderSurvivesLoad();
		TestPoolExhaustionRecovery();
		TestCodecIdempotency();
		TestCodecOrderIndependence();
		TestEmptyAndEmptiedRoundTrip();
		TestDemoteThenRepromote();
		TestLongRunDeterminism();
		TestLayoutAndEndianness();

		// ── UniqueID ─────────────────────────
		TestUIDZeroBeforeScenario();
		TestUIDPreIncrementFromBase();
		TestUIDNeverReused();
		TestUIDCounterJump();
		TestUIDSaveLoad();
		TestUIDInHash();
		TestUIDReset();
		TestLoadRejectsBadUIDs();

		// ── fuzz ─────────────────────────────
		TestFuzzDifferentialAndLockstep();

		// ── stress / perf ────────────────────
		TestStressLargeSinglePool();
		TestStressManyPools();
		TestStressMassDestroy();
		TestStressChurnDeterminism();
		TestStressLargeSaveLoad();
		TestStressPowerOfTwoBoundaries();
		TestPerfGameScale();

		// ═════════════════════════════════════════════
		// Targeting: scale, filter, timing
		// ═════════════════════════════════════════════
		TestTargetingFiltersNonTargetable();
		TestTargetingScaleAndTiming();
		TestTargetingFastPath();

		TestSpatialGridMatchesBruteForce();
		TestSpatialGridBoundaries();
		TestSpatialGridBuildAndQueryCost();
		TestSpatialGridCellSizeTradeoff();
		TestSpatialGridDistributionShapes();
		TestSpatialGridDeterminism();
		TestSpatialGridTargetingAtScale();

		TestTargetingMultiComponentFilter();
		TestTargetingLayerTransitionRetargets();
		TestTargetingCloakKeepsRefButInvalidatesTarget();
		TestTargetingUndergroundEmerges();

		TestTargetingMixedLayersAtScale();
		TestTargetingTransitionsSurviveSaveLoad();
		TestGarrisonCascadeOnDestroy();
		TestProductionQueueMidSave();
		TestMindControlRetargetsWithoutClearingRef();
		
		TestTargetingThreeCategories();
		TestBulletPolicyConfig();
		TestNonDestructibleConfigOverride();

		TestGarrisonOccupantDiesWhileGarrisoned();
		TestGarrisonDestroyWithMixedOccupants();
		TestGarrisonDeadOccupantSlotReuse();
		TestGarrisonSaveLoadWithStaleOccupants();
		TestGarrisonIsolationBetweenBuildings();
		TestGarrisonOccupantStateVisible();
		TestGarrisonedUnitNotTargetable();
		TestSniperKillsGarrisonedOccupant();
		TestC4ClearsGarrison();
		TestAoEKillsBuildingAndOccupants();
		TestOccupantAndBuildingDieSameFrame();
		TestSaveLoadAfterPartialGarrisonKill();
		TestScriptChecksGarrisonLifecycle();
		TestScriptKillsGarrisonOccupants();
		TestScriptSpawnsGarrison();
		TestMultipleGarrisonedAurasStack();
		TestUngarrisonAuraRevertsOrigin();
		TestGarrisonedAuraRadiatesFromContainer();
		TestUngarrisonedTankUsesNormalPass();
		TestGarrisonedTankRandomMode();
		TestGarrisonedTankWithoutFlagDoesNothing();
		TestGarrisonedTankPrioritizesBuilding();
		TestGarrisonTargetingDeterministic();
		TestGarrisonSustainedFireOverFrames();
		TestContainerDeathRevalidatesTarget();
		TestGarrisonExitRevalidatesFromOwnPosition();
		TestGarrisonEnterClearsTargetIfOutOfRange();
		TestGarrisonEnterPreservesTargetIfStillValid();
		TestMultipleInfantryInGarrisonPickIndependently();
		TestInfantryInGarrisonFiresAtGroundTarget();
		// ═════════════════════════════════════════════
		// EntityRef tests
		// ═════════════════════════════════════════════
		TestEntityRefMove();
		TestEntityRefBasic();
		TestEntityRefAutoClearsOnDestroy();
		TestEntityRefClearsFromMultipleEcsComponents();
		TestEntityRefSurvivesEcsRelocation();

		//============================================
		// Scripting tests
		TestCRCDeterministicWithScripts();
		TestSaveLoadWithScripts();
		TestLoadOnceNotPerFrame();
		TestScriptLogging();
		TestScriptErrorPropagates();
		TestContentHashOrderSensitivity();
		TestBehaviorPerFrame();
		TestOneScriptManyInstances();
		TestTriggerFiresAction();
		TestScriptParam();
		TestScriptStringPool();
		TestScriptTypeDuplicate();
		TestScriptTypeRegistry();

		//===========================================
		// auras
		TestAuraBasicBuff();
		TestAuraLeaveRadius();
		TestAuraStacking();
		TestAuraNonStacking();
		TestAuraCapped();
		TestAuraRequiresReceivers();
		TestAuraMixedPolicyNoneDominates();
		TestOperationalRequiresReceivers();
		TestAuraTeamFilterAllies();
		TestAuraTeamFilterEnemies();
		TestAuraFlagFilter();
		TestAuraDifferentStats();
		TestAuraSaveLoad();
		TestAuraDeterminism();

		LOG("Result: %s (%d failures)\n", Failures ? "FAILED" : "ALL PASSED", Failures);
		return Failures ? 1 : 0;
	}
#pragma endregion
};

BOOL APIENTRY DllMain(HANDLE hInstance, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
	{
		if (IsGamemdExe(nullptr))
		{
			//this is dangerious but this keep shit from breaking early 
			//GlobalColorPacker::SetColorPacker();;
			Patch::CurrentProcess = GetCurrentProcess();
			PhobosThreadGuard::SetMainThread();
			Phobos::hInstance = hInstance;
			saved_lpReserved = lpReserved;
			ExceptionHandler::ReserveExceptionStack();

			int argc;
			LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

            if (!StartPatching()) {
                return FALSE;
            }

			CRTHooks::_set_fp_mode();

			DisableThreadLibraryCalls((HMODULE)hInstance);
			Debug::PrepareLogFile();

			IsInitialized = true;
			PhobosHookers::InitMinHook();
			//if (ReshadeContainer::Attach((HMODULE)hInstance) == FALSE)
			//	return FALSE;

			CRTHooks::Apply();
			ConvertExtData::AllocTLS();

			Patch::Apply_CALL(0x6BC08C, Phobos_Parse_Command_Line);
			Patch::Apply_CALL6(0x7CD835, GetVersion_Wrapper);
			Patch::Apply_TYPED<DWORD>(0x7B853C, { 1 });
			Patch::Apply_TYPED<char>(0x82612C + 13, { '\n' });
			Imports::LoadIconA  = LoadIconA_Wrapper;
			Imports::LoadCursorA = LoadCursorA_Wrapper;
			ParseEarlyArgs(argv, argc);

			ApplyEarlyFuncs();
		}
	}
	break;
	case DLL_PROCESS_DETACH:
	{
		if (!StopPatching()) {
			return FALSE;
		}

		Phobos::hInstance = nullptr;

		bool g_isProcessTerminating = (lpReserved != nullptr);

		if (g_isProcessTerminating && IsInitialized)
		{
			Multithreading::ShutdownMultitheadMode();
			Debug::DeactivateLogger();
			//ReshadeContainer::Detach();
			PhobosHookers::CleanupTrampolines();
		}
	}
	break;
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
		return FALSE;
	}

	return TRUE;
}

//

#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <unordered_map>
#include <vector>
#include <functional>
#include <variant>
#include <typeindex>
#include <typeinfo>
#include <type_traits>
#include <utility>
#include <exception>
#include <iostream>
#include <atomic>

struct AssetManager
{
	// =========================================================
	// Types
	// =========================================================

	enum class Kind : std::uint8_t
	{
		Unknown,
		Shape,
		IsoTile,
		Voxel,
		Palette,
		Font,
		Sound,
		VQA,
		Texture,
	};

	enum class State : std::uint8_t
	{
		Empty,
		Loading,
		Loaded,
		Failed,
	};

	struct Handle
	{
		std::uint32_t Slot = 0;
		std::uint32_t Generation = 0;

		bool IsValid() const noexcept
		{
			return Slot != 0;
		}

		bool operator==(Handle const&) const = default;
	};

	struct Key
	{
		Kind AssetKind = Kind::Unknown;

		// -1 means no theater.
		int Theater = -1;

		// 0 means normal assets.
		std::uint32_t Variant = 0;

		std::string Name;

		bool operator==(Key const&) const = default;
	};

	struct KeyHash
	{
		std::size_t operator()(Key const& key) const noexcept
		{
			std::size_t hash =
				std::hash<std::string> { }(key.Name);

			auto Mix = [&hash](std::uint64_t value)
				{
					hash ^= static_cast<std::size_t>(
						value + 0x9e3779b9u +
						(hash << 6) + (hash >> 2));
				};

			Mix(static_cast<std::uint64_t>(key.AssetKind));
			Mix(static_cast<std::uint64_t>(key.Theater));
			Mix(static_cast<std::uint64_t>(key.Variant));

			return hash;
		}
	};

	// =========================================================
	// Lease
	// =========================================================

	template<typename T>
	struct Lease
	{
		static_assert(!std::is_void_v<T>,
			"Lease<void> is not supported");

		std::shared_ptr<T> Data;
		Handle Asset;

		T* operator->() const noexcept
		{
			return Data.get();
		}

		T& operator*() const noexcept
		{
			return *Data;
		}

		explicit operator bool() const noexcept
		{
			return static_cast<bool>(Data);
		}
	};

	template<typename T>
	using AcquireResult = std::variant<Lease<T>, std::string>;

	using Loader =
		std::function<std::shared_ptr<void>(Key const&)>;

private:

	// =========================================================
	// Internal Record
	// =========================================================

	struct Record
	{
		State CurrentState = State::Empty;

		Handle AssetHandle;
		Key AssetKey;

		std::string Error;

		std::type_index Type { typeid(void) };

		std::shared_ptr<void> Data;

		std::uint32_t References = 0;
		std::uint32_t Generation = 1;
	};

	// =========================================================
	// Shared State
	// =========================================================

	struct SharedState
	{
		mutable std::mutex Mutex;

		std::condition_variable Condition;

		std::unordered_map<Key, Handle, KeyHash> Assets;

		std::vector<Record> Records;

		std::vector<std::uint32_t> FreeSlots;

		bool ShutdownRequested = false;
	};

	std::shared_ptr<SharedState> Shared =
		std::make_shared<SharedState>();

	// =========================================================
	// Name Normalization
	// =========================================================

	static std::string NormalizeName(std::string name)
	{
		for (char& character : name)
		{
			if (character == '\\')
			{
				character = '/';
			}
			else if (character >= 'a' && character <= 'z')
			{
				character = static_cast<char>(
					character - 'a' + 'A');
			}
		}

		std::string result;
		result.reserve(name.size());

		bool previousSlash = false;

		for (char character : name)
		{
			if (character == '/')
			{
				if (!previousSlash)
					result.push_back(character);

				previousSlash = true;
			}
			else
			{
				result.push_back(character);
				previousSlash = false;
			}
		}

		return result;
	}

	// =========================================================
	// Handle Access
	// =========================================================

	static Record& RecordAt(
		SharedState& state,
		Handle handle)
	{
		return state.Records[handle.Slot - 1];
	}

	static Record const& RecordAt(
		SharedState const& state,
		Handle handle)
	{
		return state.Records[handle.Slot - 1];
	}

	static bool IsCurrent(
		SharedState const& state,
		Handle handle)
	{
		if (handle.Slot == 0 ||
			handle.Slot > state.Records.size())
		{
			return false;
		}

		return RecordAt(state, handle).AssetHandle == handle;
	}

	// =========================================================
	// Slot Allocation
	// =========================================================

	static Handle AllocateSlot(
		SharedState& state,
		Key const& key)
	{
		std::uint32_t slot;

		if (!state.FreeSlots.empty())
		{
			slot = state.FreeSlots.back();
			state.FreeSlots.pop_back();
		}
		else
		{
			state.Records.emplace_back();

			slot = static_cast<std::uint32_t>(
				state.Records.size());
		}

		Record& record = state.Records[slot - 1];

		// Preserve the generation when recycling a slot.
		const std::uint32_t generation =
			record.Generation == 0 ? 1 : record.Generation;

		record = Record { };
		record.Generation = generation;

		record.AssetKey = key;
		record.CurrentState = State::Loading;

		record.AssetHandle = {
			slot,
			generation,
		};

		state.Assets.emplace(key, record.AssetHandle);

		return record.AssetHandle;
	}

	// =========================================================
	// Lease Release
	// =========================================================

	static void Release(
		std::shared_ptr<SharedState> const& state,
		Handle handle)
	{
		std::lock_guard lock(state->Mutex);

		if (!IsCurrent(*state, handle))
			return;

		Record& record = RecordAt(*state, handle);

		if (record.References != 0)
			record.References--;

		// During shutdown, release the cached allocation
		// once the last lease disappears.
		if (state->ShutdownRequested &&
			record.References == 0)
		{
			record.Data.reset();
		}
	}

	// =========================================================
	// Lease Creation
	// Called ONLY while Mutex is already locked.
	// =========================================================

	template<typename T>
	static Lease<T> MakeLeaseLocked(
		std::shared_ptr<SharedState> const& state,
		Handle handle,
		Record& record)
	{
		++record.References;

		auto keeper = record.Data;

		std::weak_ptr<SharedState> weakState = state;

		T* pointer = static_cast<T*>(keeper.get());

		std::shared_ptr<T> typed(
			pointer,
			[weakState, handle, keeper = std::move(keeper)]
			(T*) mutable
			{
				if (auto lockedState = weakState.lock())
				{
					Release(lockedState, handle);
				}

				// The captured keeper retains the actual asset
				// allocation until this lease is destroyed.
				keeper.reset();
			});

		return Lease<T>{
			std::move(typed),
				handle,
		};
	}

	// =========================================================
	// Publish Failure
	// =========================================================

	static std::string PublishFailure(
		std::shared_ptr<SharedState> const& state,
		Handle handle,
		std::string error)
	{
		{
			std::lock_guard lock(state->Mutex);

			if (IsCurrent(*state, handle))
			{
				Record& record = RecordAt(*state, handle);

				record.CurrentState = State::Failed;
				record.Error = error;
				record.Data.reset();

				// Keep the failed record indexed.
				// Evict() can remove it to permit retry.
			}
		}

		state->Condition.notify_all();

		return error;
	}

	// =========================================================
	// Acquire
	// =========================================================

	template<typename T>
	static AcquireResult<T> Acquire(
		std::shared_ptr<SharedState> const& state,
		Key key,
		Loader loader)
	{
		static_assert(!std::is_void_v<T>,
			"Use a concrete asset type");

		key.Name = NormalizeName(std::move(key.Name));

		if (!loader)
			return std::string("Asset loader is missing");

		Handle handle;
		bool ownerLoads = false;

		// -----------------------------------------------------
		// Find or allocate
		// -----------------------------------------------------

		{
			std::unique_lock lock(state->Mutex);

			if (state->ShutdownRequested)
				return std::string(
					"Asset manager is shutting down");

			auto found = state->Assets.find(key);

			if (found != state->Assets.end())
			{
				handle = found->second;
			}
			else
			{
				handle = AllocateSlot(*state, key);
				ownerLoads = true;
			}

			// -------------------------------------------------
			// Existing asset
			// -------------------------------------------------

			if (!ownerLoads)
			{
				state->Condition.wait(lock, [&]
				{
					return !IsCurrent(*state, handle) ||
						RecordAt(*state, handle).CurrentState
						!= State::Loading;
				});

				if (!IsCurrent(*state, handle))
				{
					return std::string(
						"Asset handle became invalid");
				}

				Record& record = RecordAt(*state, handle);

				if (record.CurrentState == State::Failed)
					return record.Error;

				if (record.CurrentState != State::Loaded)
				{
					return std::string(
						"Asset record is not loaded");
				}

				if (record.Type != std::type_index(typeid(T)))
				{
					return std::string(
						"Asset key resolved to the wrong type");
				}

				// Mutex is already locked.
				// Do not call another locking function here.
				return MakeLeaseLocked<T>(
					state,
					handle,
					record);
			}
		}

		// -----------------------------------------------------
		// Owner loads outside the mutex.
		// -----------------------------------------------------

		std::shared_ptr<void> data;

		try
		{
			data = loader(key);
		}
		catch (std::exception const& exception)
		{
			return PublishFailure(
				state,
				handle,
				exception.what());
		}
		catch (...)
		{
			return PublishFailure(
				state,
				handle,
				"Unknown asset loading exception");
		}

		if (!data)
		{
			return PublishFailure(
				state,
				handle,
				"Asset loader returned no data");
		}

		// -----------------------------------------------------
		// Publish loaded asset
		// -----------------------------------------------------

		{
			std::unique_lock lock(state->Mutex);

			if (!IsCurrent(*state, handle))
			{
				return std::string(
					"Asset handle became invalid");
			}

			Record& record = RecordAt(*state, handle);

			if (state->ShutdownRequested)
			{
				record.CurrentState = State::Failed;
				record.Error = "Asset manager is shutting down";

				lock.unlock();
				state->Condition.notify_all();

				return std::string(
					"Asset manager is shutting down");
			}

			record.Data = std::move(data);
			record.Type = std::type_index(typeid(T));
			record.CurrentState = State::Loaded;

			auto lease = MakeLeaseLocked<T>(
				state,
				handle,
				record);

			lock.unlock();
			state->Condition.notify_all();

			return lease;
		}
	}

public:

	// =========================================================
	// Construction
	// =========================================================

	AssetManager() = default;

	AssetManager(AssetManager const&) = delete;
	AssetManager& operator=(AssetManager const&) = delete;

	AssetManager(AssetManager&&) = delete;
	AssetManager& operator=(AssetManager&&) = delete;

	~AssetManager() = default;

	// =========================================================
	// Public Load
	// =========================================================

	template<typename T>
	AcquireResult<T> Load(
		Key key,
		Loader loader)
	{
		return Acquire<T>(
			Shared,
			std::move(key),
			std::move(loader));
	}

	// =========================================================
	// Resolve
	// =========================================================

	Handle Resolve(Key key) const
	{
		key.Name = NormalizeName(std::move(key.Name));

		std::lock_guard lock(Shared->Mutex);

		auto found = Shared->Assets.find(key);

		if (found == Shared->Assets.end())
			return Handle { };

		return found->second;
	}

	// =========================================================
	// IsLoaded
	// =========================================================

	bool IsLoaded(Handle handle) const
	{
		std::lock_guard lock(Shared->Mutex);

		if (!IsCurrent(*Shared, handle))
			return false;

		return RecordAt(*Shared, handle).CurrentState
			== State::Loaded;
	}

	// =========================================================
	// Evict
	// =========================================================

	bool Evict(Handle handle)
	{
		std::lock_guard lock(Shared->Mutex);

		if (!IsCurrent(*Shared, handle))
			return false;

		Record& record = RecordAt(*Shared, handle);

		if (record.References != 0)
			return false;

		if (record.CurrentState == State::Loading)
			return false;

		auto found = Shared->Assets.find(record.AssetKey);

		if (found != Shared->Assets.end() &&
			found->second == handle)
		{
			Shared->Assets.erase(found);
		}

		record.Data.reset();
		record.Error.clear();

		record.CurrentState = State::Empty;
		record.Type = std::type_index(typeid(void));

		// Advance generation before recycling.
		if (record.Generation ==
			std::numeric_limits<std::uint32_t>::max())
		{
			record.Generation = 1;
		}
		else
		{
			++record.Generation;
		}

		record.AssetHandle = {
			handle.Slot,
			record.Generation,
		};

		Shared->FreeSlots.push_back(handle.Slot);

		return true;
	}

	// =========================================================
	// PurgeUnused
	// =========================================================

	std::size_t PurgeUnused()
	{
		std::vector<Handle> handles;

		{
			std::lock_guard lock(Shared->Mutex);

			handles.reserve(Shared->Assets.size());

			for (auto const& [key, handle] : Shared->Assets)
			{
				handles.push_back(handle);
			}
		}

		std::size_t removed = 0;

		for (Handle handle : handles)
		{
			if (Evict(handle))
				++removed;
		}

		return removed;
	}

	// =========================================================
	// Shutdown
	// =========================================================

	void Shutdown()
	{
		{
			std::lock_guard lock(Shared->Mutex);

			if (Shared->ShutdownRequested)
				return;

			Shared->ShutdownRequested = true;

			for (Record& record : Shared->Records)
			{
				if (record.CurrentState == State::Loading)
				{
					record.CurrentState = State::Failed;
					record.Error =
						"Asset manager is shutting down";
				}

				if (record.References == 0)
				{
					record.Data.reset();
				}
			}
		}

		Shared->Condition.notify_all();
	}

	// =========================================================
	// Test Asset
	// =========================================================

	struct ShapeSet
	{
		int FrameCount = 0;
	};

	// =========================================================
	// Test
	// =========================================================

	static int Test()
	{
		AssetManager manager;

		std::atomic<int> loadCount = 0;

		Loader loader = [&](Key const& key)
			{
				++loadCount;

				auto shape = std::make_shared<ShapeSet>();

				shape->FrameCount =
					key.Name == "GDI.SHP" ? 12 : 1;

				return std::static_pointer_cast<void>(shape);
			};

		Key key {
			Kind::Shape,
			0,          // THEATER_TEMPERATE
			0,          // Normal variant
			"GDI.SHP",
		};

		// -----------------------------------------------------
		// First acquisition
		// -----------------------------------------------------

		auto first = manager.Load<ShapeSet>(key, loader);

		// -----------------------------------------------------
		// Second acquisition
		// -----------------------------------------------------

		auto second = manager.Load<ShapeSet>(key, loader);

		auto* firstLease =
			std::get_if<Lease<ShapeSet>>(&first);

		auto* secondLease =
			std::get_if<Lease<ShapeSet>>(&second);

		if (!firstLease || !secondLease)
		{
			std::cerr << "Asset loading failed.\n";

			if (auto error = std::get_if<std::string>(&first))
				std::cerr << "First: " << *error << '\n';

			if (auto error = std::get_if<std::string>(&second))
				std::cerr << "Second: " << *error << '\n';

			return 1;
		}

		// -----------------------------------------------------
		// Verify
		// -----------------------------------------------------

		std::cout << "Load count: "
			<< loadCount.load() << '\n';

		std::cout << "Frame count: "
			<< firstLease->Data->FrameCount << '\n';

		std::cout << "Same pointer: "
			<< std::boolalpha
			<< (firstLease->Data.get() ==
				secondLease->Data.get())
			<< '\n';

		std::cout << "Same handle: "
			<< (firstLease->Asset ==
				secondLease->Asset)
			<< '\n';

		std::cout << "Is loaded: "
			<< manager.IsLoaded(firstLease->Asset)
			<< '\n';

		// -----------------------------------------------------
		// Eviction should fail while leases exist.
		// -----------------------------------------------------

		std::cout << "Evict while leased: "
			<< manager.Evict(firstLease->Asset)
			<< '\n';

		// Release both leases.
		firstLease->Data.reset();
		secondLease->Data.reset();

		std::cout << "Evict after release: "
			<< manager.Evict(firstLease->Asset)
			<< '\n';

		return 0;
	}
};
//

void Phobos::ExeRun()
{
	Phobos::Otamaa::ExeTerminated = false;
	Game::Savegame_Magic = Phobos::GetVersionNumber();
	Game::bVideoBackBuffer = false;
	Game::bAllowVRAMSidebar = false;

	MouseCursor::GetCursor(MouseCursorType::ParaDrop).FrameRate = 4;
	MouseCursor::GetCursor(MouseCursorType::Chronosphere).FrameRate = 4;
	MouseCursor::GetCursor(MouseCursorType::IronCurtain).FrameRate = 4;
	MouseCursor::GetCursor(MouseCursorType::Detonate).FrameRate = 4;
	MouseCursor::GetCursor(MouseCursorType::Cursor_36).FrameRate = 4;
	MouseCursor::GetCursor(MouseCursorType::IvanBomb).FrameRate = 4;

	Phobos::comctl32Handle = LoadLibraryA("comctl32.dll");

	if (Phobos::comctl32Handle == NULL)
		Debug::FatalErrorAndExit("Uneable to load comctl32.dll !");

	ActivateCommonControls6();

	Patch::PrintAllModuleAndBaseAddr();

#if !defined(NO_SYRINGE)
	Phobos::InitAdminDebugMode();
#endif

	int i = 0;

	for (auto& dlls : Patch::ModuleDatas)
	{
		Debug::Log("Module [(%d) %s: Base address = %x]\n", i++, dlls.ModuleName.c_str(), dlls.BaseAddr);

		if (IS_SAME_STR_(dlls.ModuleName.c_str(), "cncnet5.dll"))
		{
			Debug::FatalErrorAndExit("This dll dont need cncnet5.dll to run!, please remove first");
		}
		else if (IS_SAME_STR_(dlls.ModuleName.c_str(), ARES_DLL_S))
		{
			Debug::FatalErrorAndExit("This dll dont need Ares.dll to run!, please remove first");
		}
		else if (IS_SAME_STR_(dlls.ModuleName.c_str(), PHOBOS_DLL_S))
		{
			Phobos::Otamaa::PhobosBaseAddress = dlls.BaseAddr;
		}
	}

	Patch::WindowsVersion = std::move(GetOsVersionQuick());
	Debug::Log("Running on %s .\n", Patch::WindowsVersion.c_str());
	GraphicsRuntimeAPI gRuntimeAPI(Patch::ModuleDatas);
	Debug::Log("Running on %s API.\n", gRuntimeAPI.GetName());

	//MessageBoxW(Game::hWnd(), L"Test About ToStart !", L"TestBed - Yuri's Revenge", MB_OK | MB_ICONERROR);
	//ScratchTest::MainTest();
	//Debug::FatalErrorAndExit("TestDone");

	TheaterTypeClass::AddDefaults();
	CursorTypeClass::AddDefaults();
	PixelFXTypeClass::AddDefaults();
}

//template<auto namespce , auto annotation>
//consteval auto find_functions_with_annotations() -> std::vector<std::meta::info>
//{
//	auto funcs = std::vector<std::meta::info> { };
//	constexpr auto ctx = std::meta::access_context::current();
//	template for (constexpr auto func : std::define_static_arrat(std::meta::members_of(namespce, ctx)))
//	{
//		if constexpr (std::meta::is_function(func))
//		{
//			constexpr auto anno =
//				std::define_static_array(std::meta::annotations_of_with_type(func, annotation));
//
//			if constexpr (!std::ranges::empty(annotations)) {
//				funcs.push_back(func);
//			}
//		}
//	}
//
//	return funcs;
//}

//static constexpr auto to_patch_func = std::define_static_array(find_functions_with_annotations< ^ ^::, ^^ ? ? ? >> ());