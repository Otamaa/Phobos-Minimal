/**
*  yrpp-spawner
*
*  Copyright(C) 2022-present CnCNet
*
*  This program is free software: you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation, either version 3 of the License, or
*  (at your option) any later version.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
*  GNU General Public License for more details.
*
*  You should have received a copy of the GNU General Public License
*  along with this program.If not, see <http://www.gnu.org/licenses/>.
*/

#include "Main.h"
#include <Phobos.h>

#include <Helpers/Macro.h>
#include <HouseClass.h>

#include <Utilities/Debug.h>

#include <Ext/Event/Body.h>

bool IsQuitRequest(const MSG& msg) noexcept
{
	switch (msg.message)
	{
	case WM_CLOSE:
	case WM_DESTROY:
		return true;

	case WM_SYSCOMMAND:
		// BUGFIX: the low 4 bits of a WM_SYSCOMMAND wParam are reserved by the system
		//         and may be non-zero when the command originates from an accelerator
		//         or a mouse action. The original compared wParam == 0xF060 exactly,
		//         which silently misses those cases.
		return (msg.wParam & 0xFFF0u) == SC_CLOSE;

	default:
		return false;
	}
}

constexpr LPARAM KeyContextCodeFlag = 1L << 29;

bool IsFullscreenToggle(const MSG& msg) noexcept
{
	return msg.message == WM_SYSKEYDOWN
		&& msg.wParam == VK_RETURN
		&& (msg.lParam & KeyContextCodeFlag) != 0;
}

enum class QuickExitState {
	None,
	MultiplayerExitRequested,
	WaitingForMultiplayerExit,
	ReadyToExit,
	ReturningThroughWinMain
};

constexpr int CampaignScoreDialog = 259;
constexpr int MultiplayerScoreDialog = 264;

static QuickExitState ExitState = QuickExitState::None;

void FORCEDINLINE MarkReadyToExit()
{
	ExitState = QuickExitState::ReadyToExit;
	Game::IsActive = false;
}

void RageQuitGame() {

	if (SpawnerMain::GetMainConfigs()->QuickExit && ExitState != QuickExitState::None) {
		if (Game::IsActive() && HouseClass::CurrentPlayer() && !Game::ScoreStuffLoad()) {
		
			ExitState = QuickExitState::MultiplayerExitRequested;
			return;
		} else {
			MarkReadyToExit();
		}
	}
}

// ---------------------------------------------------------------------------
// EXTENSION: drop every queued draw list before the toggle reaches the window
//            procedure, so no stale vertex/index data survives the device reset.
//
// SUSPECT: Alt+Enter is not the only path to a lost device. Alt+Tab in exclusive
//          fullscreen, WM_DISPLAYCHANGE, and driver-initiated resets all invalidate
//          the same buffers without producing this message. This clear belongs on
//          the device-lost / reset callback, not on a keystroke. Keeping it here
//          only mirrors the reference fork; treat it as a stopgap.
// ---------------------------------------------------------------------------
ASMJIT_PATCH(0x5D4E3B, Windows_Message_Handler_Dispatch, 0x5)
{
	enum { Continue = 0x5D4E4D };

	LEA_STACK(MSG* const, pMsg, 0x10);

	if(IsQuitRequest(*pMsg)){
		RageQuitGame();
	}
	
	//resolution change clear the reshade resources
	// if (IsFullscreenToggle(*pMsg)
	// 	&& Phobos::Render::IsReShadeEnabled()
	// 	&& Phobos::Render::IsEnhancedLaserEnabled()) {
	// 	Phobos::Render::ClearAllDrawLists();
	// }

	TranslateMessage(pMsg);
	DispatchMessageA(pMsg);

	return Continue;
}

ASMJIT_PATCH(0x77786B, MainWindowProc_HandleRageQuit, 0x5)
{
	RageQuitGame();
	return 0;
}

// Cancel scenario startup after the intro or briefing movie has cleaned u
ASMJIT_PATCH(0x683CF7, StartScenario_CancelAfterMovieOnQuickExit, 0x6)
{
	enum { ContinueStartup = 0x0, CancelStartup = 0x683D2A };

	return ExitState == QuickExitState::ReadyToExit
		? CancelStartup
		: ContinueStartup;
}ASMJIT_PATCH_AGAIN(0x683DBB, StartScenario_CancelAfterMovieOnQuickExit, 0x5)

// Leave the campaign session after closing the score dialog or canceling scenario startup.
ASMJIT_PATCH(0x685965, DoWin_EndCampaignOnQuickExit, 0x6)
{
	enum { ContinueCampaign = 0x0, EndSession = 0x685B2D };

	return ExitState == QuickExitState::ReadyToExit
		? EndSession
		: ContinueCampaign;
}ASMJIT_PATCH_AGAIN(0x685C5D, DoWin_EndCampaignOnQuickExit, 0x5)

// A close request can arrive during scenario setup, before the local house has an index.
ASMJIT_PATCH(0x55DDA0, MainLoop_AfterRender_QueueQuickExit, 0x5)
{
	if (ExitState != QuickExitState::MultiplayerExitRequested || Unsorted::ScenarioInit())
		return 0;

	const auto pPlayer = HouseClass::CurrentPlayer();
	if (!pPlayer || pPlayer->ArrayIndex < 0)
	{
		MarkReadyToExit();
		return 0;
	}

	EventExt::CreateEvent(HouseClass::CurrentPlayer->ArrayIndex, EventType::DESTRUCT);
	EventExt::CreateEvent(HouseClass::CurrentPlayer->ArrayIndex, EventType::EXIT);
	ExitState = QuickExitState::WaitingForMultiplayerExit;
	return 0;
}

ASMJIT_PATCH(0x623125, OwnerDrawLoop_HandleRageQuit, 0x5)
{
	enum { Continue = 0x0, CloseDialog = 0x623157 };

	return ExitState != QuickExitState::None
		? CloseDialog
		: Continue;
}

#include <OwnerDraw.h>

// Score dialogs pump the callback loop and close when their result is set.
ASMJIT_PATCH(0x60D417, ScoreDialog_CloseOnQuickExit, 0x6)
{
	if (ExitState != QuickExitState::ReadyToExit)
		return 0;

	GET(HWND, hDialog, ESI);
	const auto pDialog = OwnerDraw::Dialogs->try_get(hDialog);
	if (pDialog && (pDialog->DialogID == CampaignScoreDialog || pDialog->DialogID == MultiplayerScoreDialog))
	{
		enum { ContinueResult = 1 };
		REF_STACK(int, result, STACK_OFFSET(0x8, -0x4));
		result = ContinueResult;
	}

	return 0;
}

// Skip the closing animation so End_Dialog can destroy the campaign score window immediately.
ASMJIT_PATCH(0x60810C, OwnerDraw_SkipCampaignScoreCloseAnimation, 0x6)
{
	if (ExitState != QuickExitState::ReadyToExit)
		return 0;

	enum { SkipAnimation = 0x6080CB };
	GET(HWND, hDialog, EBP);
	const auto pDialog = OwnerDraw::Dialogs->try_get(hDialog);
	if (pDialog && pDialog->DialogID == CampaignScoreDialog)
		return SkipAnimation;

	return 0;
}


// Leave the fullscreen playback loops through their normal cleanup paths.
ASMJIT_PATCH(0x432CB8, BinkMoviePlayer_Play_StopOnQuickExit, 0x6)
{
	enum { ContinuePlayback = 0x0, StopPlayback = 0x432E27 };

	return ExitState == QuickExitState::ReadyToExit
		? StopPlayback
		: ContinuePlayback;
}

ASMJIT_PATCH(0x759A7C, VQAClass_PlayVQA_StopOnQuickExit, 0x5)
{
	enum { ContinuePlayback = 0x0, StopPlayback = 0x759BA3 };

	return ExitState == QuickExitState::ReadyToExit
		? StopPlayback
		: ContinuePlayback;
}

ASMJIT_PATCH(0x6BE091, WinMain_AfterGameLoop_HandleQuickExit, 0x6)
{
	enum { ContinueShutdown = 0x0, ReturnFromWinMain = 0x6BE163 };

	if (!SpawnerMain::GetMainConfigs()->QuickExit)
		return ContinueShutdown;

	ExitState = QuickExitState::ReturningThroughWinMain;

	// Return through the game entry point so shutdown hooks can archive the debug log.
	R->EAX(0);
	return ReturnFromWinMain;
}

ASMJIT_PATCH(0x7CBDDC, CRTExit_SkipCleanupAfterQuickExit, 0x8)
{
	if (ExitState != QuickExitState::ReturningThroughWinMain)
		return 0;

	GET_STACK(UINT, exitCode, STACK_OFFSET(0x0, 0x4));
	ExitProcess(exitCode);
}

ASMJIT_PATCH(0x686570, DoAbort_HandleQuickExit, 0x5)
{
	enum { ContinueAbort = 0x0, ReturnFromAbort = 0x6866F7 };

	if (!SpawnerMain::GetMainConfigs()->QuickExit)
		return ContinueAbort;

	// The multiplayer exit events have already had a chance to run.
	MarkReadyToExit();
	return ReturnFromAbort;
}

ASMJIT_PATCH(0x48CEAA, MainGame_SkipUIReloadOnQuickExit, 0x5)
{
	enum { ContinueShutdown = 0x48CEAF, ReturnFromMainGame = 0x48CFC6 };

	if (ExitState == QuickExitState::ReadyToExit)
		return ReturnFromMainGame;

	// Execute the displaced relative call from its original target.
	Game::ReloadUIResources();
	return ContinueShutdown;
}

ASMJIT_PATCH(0x48CEAF, MainGame_ReturnAfterQuickExit, 0x5)
{
	enum { ContinueShutdown = 0x0, ReturnFromMainGame = 0x48CFC6 };

	return ExitState == QuickExitState::ReadyToExit
		? ReturnFromMainGame
		: ContinueShutdown;
}

ASMJIT_PATCH(0x48CDD8, MainGame_HandleQuickExitAfterInitialGameSelection, 0x8)
{
	enum { StartGame = 0x48CDE0, ReleaseMouse = 0x48CFB7, ReturnFromMainGame = 0x48CFC6 };

	if (ExitState == QuickExitState::ReadyToExit)
		return ReturnFromMainGame;

	GET(unsigned char, gameSelected, EAX);
	if (!gameSelected && ExitState == QuickExitState::MultiplayerExitRequested)
	{
		MarkReadyToExit();
		return ReturnFromMainGame;
	}

	return gameSelected
		? StartGame
		: ReleaseMouse;
}

ASMJIT_PATCH(0x48CFAF, MainGame_HandleQuickExitAfterNextGameSelection, 0x8)
{
	enum { StartGame = 0x48CDE5, ReleaseMouse = 0x48CFB7, ReturnFromMainGame = 0x48CFC6 };

	if (ExitState == QuickExitState::ReadyToExit)
		return ReturnFromMainGame;

	GET(unsigned char, gameSelected, EAX);
	if (!gameSelected && ExitState == QuickExitState::MultiplayerExitRequested)
	{
		MarkReadyToExit();
		return ReturnFromMainGame;
	}

	return gameSelected
		? StartGame
		: ReleaseMouse;
}