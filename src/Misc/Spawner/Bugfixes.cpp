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

#include <Utilities/Macro.h>
#include <Phobos.h>
#include <Ext/Techno/Body.h>
#include <Ext/Session/Body.h>

#include <EBolt.h>

#pragma region GetTechnoType

// Avoid secondary jump
DEFINE_JUMP(VTABLE, 0x7E2328, 0x41C200) // AircraftClass_GetTechnoType -> AircraftClass_GetType
DEFINE_JUMP(VTABLE, 0x7E3F40, 0x459EE0) // BuildingClass_GetTechnoType -> BuildingClass_GetType
DEFINE_JUMP(VTABLE, 0x7EB0DC, 0x51FAF0) // InfantryClass_GetTechnoType -> InfantryClass_GetType
DEFINE_JUMP(VTABLE, 0x7F5CF4, 0x741490) // UnitClass_GetTechnoType -> UnitClass_GetType

#pragma endregion

// Open campaign briefing when pressing Tab
ASMJIT_PATCH(0x55E08F, KeyboardProcess_PressTab, 0x5)
{
	Game::SpecialDialog = SessionClass::IsCampaign() ? 9 : 8;
	return 0x55E099;
}

// Prevents accidental exit when pressing the spacebar while waiting
// Remove focus from the Leave Game button in the player waiting window
ASMJIT_PATCH(0x648CCC, WaitForPlayers_RemoveFocusFromLeaveGameBtn, 0x6)
{
	Imports::SetArchiveTarget.invoke()(0);
	return 0;
}

// DECLARE_PATCH(WaitForPlayers_RemoveFocusFromLeaveGameBtn){
// 	reinterpret_cast<Imports::FP_SetFocus>(0x7E13CC)(0);
// 	_asm { mov ecx, 0x00887640 };
// 	_asm { mov edx, [ecx]};
// 	_asm { call dword ptr[edx + 0x1C]};
// 	JMP_REG(ecx , 0x648CD2);
// }
// DEFINE_FUNCTION_JUMP(LJMP, 0x648CCC ,WaitForPlayers_RemoveFocusFromLeaveGameBtn)

// A patch to prevent framerate drops when a player spams the 'type select' key
// Skip call GScreenClass::FlagToRedraw(1)
DEFINE_JUMP(LJMP, 0x732CED, 0x732CF9); // End_Type_Select_Command

// DECLARE_PATCH(WaitForPlayers_OnlineOptimizations)
// {
// 	reinterpret_cast<Imports::FP_Sleep>(0x7E11F0)(3);
//     JMP(0x6488B0);
// }
// DEFINE_FUNCTION_JUMP(LJMP, 0x649851,WaitForPlayers_OnlineOptimizations)

ASMJIT_PATCH(0x649851, WaitForPlayers_OnlineOptimizations, 0x5)
{
	Imports::Sleep.invoke()(3);// Sleep yields the remaining CPU cycle time to any other processes
	return 0x6488B0;
}

// Otamaa : these block of code seems not really nessesary
//			all the function output were abandoned anyway
// Fix crash at 6F9DB6
 //DEFINE_PATCH_TYPED(BYTE, 0x5F5893
 //	, 0x83, 0xFB, 0x01 // cmp ebx 1
 //	, 0x74, 0x54 // je 0x5F58EC
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //	, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
 //);

 //ObjectClass_Mark
 DEFINE_JUMP(LJMP, 0x5F5896 , 0x5F58E1);
//  ASMJIT_PATCH(0x5F5893, ObjectClass_Mark_Unessesarycalls, 0x5) {
//  	return R->EBX<int>() == 1 ? 0x5F58EC : 0x5F58E7;
//  }

// Fix crash at 727B48
ASMJIT_PATCH(0x727B44, TriggerTypeClass_ComputeCRC_FixCrash, 0x6)
{
	GET(HouseTypeClass*, pHouseType, EAX);
	return pHouseType ? 0 : 0x727B55;
}

// Fix crash at 6F49DE
ASMJIT_PATCH(0x6F49D8, TechnoClass_Revealed_FixCrash, 0x6)
{
	GET(HouseClass*, pHouse, EAX);
	return pHouse ? 0 : 0x6F4A31;
}

// Extend IsoMapPack5 decoding size limit
// (Large map support)

// When big sized maps with high details cross about 9750 + few lines in
// IsoMapPack5 section, game doesn't decode those and fills those (typically
// bottom-left corner of the map) with height level 0 clear tiles.
// This patch raises the buffer usage limit to about 3 times the original.
// From 640 (0x280), 400 (0x190) and value of 512000 (= 640 * 400 * 2)
// To 1024 (0x400), 768 (0x300) and 1572864 (= 1024 * 768 * 2).

// Author: E1 Elite

DEFINE_PATCH_TYPED(DWORD, 0x4AD344, 0x300); // 0x190
DEFINE_PATCH_TYPED(DWORD, 0x4AD349, 0x400); // 0x280
DEFINE_PATCH_TYPED(DWORD, 0x4AD357, (0x300 * 0x400 * 2));

ASMJIT_PATCH(0x454174, BuildingClass_Load_SwizzleLighsource, 0xA)
{
	GET(BuildingClass*, pThis, EDI);

	SwizzleManagerClass::Instance->Swizzle((void**)&pThis->LightSource);

	return 0x45417E;
}

//ASMJIT_PATCH(0x50C8F4, HouseClass_Flag_To_Chear_Disable ,0x5)
//{
//	if ((SessionClass::Instance->GameMode == GameMode::LAN && !Game::LANTaunts())
//		|| (SessionClass::Instance->GameMode == GameMode::Internet && !Game::WOLTaunts())){
//		return 0x50C910;
//	}
//
//	return 0x0;
//}


#include <DisplayClass.h>
#include <TacticalClass.h>
#include <Ext/Tactical/Body.h>

DEFINE_FUNCTION_JUMP(LJMP, 0x6D8640, FakeTacticalClass::__ClampTacticalPos)

//Start_Mouse_Thread
DEFINE_PATCH_ADDR_OFFSET(DWORD , 0x7B8536, 6, 1);

#pragma region InfBlockTreeFix
#include <Ext/Cell/Body.h>

ASMJIT_PATCH(0x52182A, InfantryClass_MarkAllOccupationBits_SetOwnerIdx, 0x6)
{
	GET(CellClass*, pCell, ESI);

	//avoid invalid cell
	if(auto pExt = CellExtContainer::Instance.TryFind(pCell))
		pExt->InfantryCount++;

	return 0;
}

ASMJIT_PATCH(0x5218C2, InfantryClass_UnmarkAllOccupationBits_ResetOwnerIdx, 0x6)
{
	enum { Reset = 0x5218CC, NoReset = 0x5218D3 };

	GET(CellClass*, pCell, ESI);
	GET(DWORD, newFlag, ECX);

	pCell->OccupationFlags = newFlag;
	bool noInfantry = false;

	if (auto pExt = CellExtContainer::Instance.TryFind(pCell)){
		noInfantry = pExt->InfantryCount-- == 0;
	}

	// Vanilla check only the flag to decide if the InfantryOwnerIndex should be reset.
	// But the tree take one of the flag bit. So if a infantry walk through a cell with a tree, the InfantryOwnerIndex won't be reset.
	return (newFlag & 0x1C) == 0 || noInfantry ? Reset : NoReset;
}

#pragma endregion
/*
#include <Locomotor/TeleportLocomotionClass.h>

*/
#include <Ext/WeaponType/Body.h>

ASMJIT_PATCH(0x6F755A, TechnoClass_IsCloseEnough_CylinderRangefinding, 0x7)
{
	GET_BASE(WeaponTypeClass* const, pWeaponType, 0x10);
	GET(CoordStruct* const, pCoord, ESI);
	GET(TechnoClass* const, pThis, EDI);
	const bool cylinder = WeaponTypeExtContainer::Instance.Find(pWeaponType)->CylinderRangefinding.Get(FakeRulesClass::Instance()->CylinderRangefinding);
	R->EAX(pCoord->X);
	return (cylinder || pThis->WhatAmI() == AbstractType::Aircraft) ? 0x6F75B2 : 0x6F7568;
}

ASMJIT_PATCH(0x71153C, TechnoTypeClass_DefaultToGuardArea_GlobalDefault, 0x6)
{
	GET(TechnoTypeClass*, pThis, ESI);

	if (FakeRulesClass::Instance()->DefaultToGuardArea.isset())
		pThis->DefaultToGuardArea = FakeRulesClass::Instance()->DefaultToGuardArea.Fetch();
	else
		pThis->DefaultToGuardArea = false;

	pThis->LeptonMindControlOffset = FakeRulesClass::Instance->LeptonMindControlOffset;
	pThis->MindControlRingOffset = FakeRulesClass::Instance->MindControlRingOffset;

	return 0x711542;
}

// ============================================================
// Aircraft shadow desync fix
// ============================================================
// AircraftClass::Draw_It temporarily calls Set_Height(0) before drawing the
// shadow, which triggers MapClass::Place_Down and Pick_Up, which call
// RecalcAttributes. This only runs for players who can see the aircraft,
// causing LandType to diverge based on fog-of-war state.
// Fix: no-op all three Set_Height calls during shadow drawing.
// 0x5F4300 = ObjectClass::Record_The_Kill_House (empty body, safe NOP target).
DEFINE_JUMP(CALL6, 0x4147D5, 0x5F4300); // Set_Height bridge path
DEFINE_JUMP(CALL6, 0x4147F3, 0x5F4300); // Set_Height non-bridge path
DEFINE_JUMP(CALL6, 0x4148AB, 0x5F4300); // Set_Height restore

// ============================================================
// Crate removal RecalcAttributes
// ============================================================

// Single-player crate removal path.
ASMJIT_PATCH(0x4A1BEF, CrateClass_Get_Crate_RecalcAttributes, 0x6)
{
	GET(CellClass*, pCell, EBX);
	pCell->RecalcAttributes(DWORD(-1));
	return 0;
}

// Multiplayer crate removal path.
ASMJIT_PATCH(0x56C1DA, MapClass_Remove_Crate_RecalcAttributes, 0x6)
{
	GET(CellClass*, pCell, EBX);
	pCell->RecalcAttributes(DWORD(-1));
	return 0;
}

// ============================================================
// Flag removal RecalcAttributes
// ============================================================

// HouseClass::Flag_Remove: clears the flag home cell overlay without RecalcAttributes.
ASMJIT_PATCH(0x4FBF3C, HouseClass_Flag_Remove_RecalcAttributes, 0x5)
{
	GET(CellClass*, pCell, EAX);
	pCell->RecalcAttributes(DWORD(-1));
	return 0;
}

// ============================================================
// Veinhole constructor RecalcAttributes
// ============================================================

// VeinholeMonsterClass constructor directly writes SlopeIndex, IsoTileTypeIndex,
// Height, and Level for a 3x3 cell grid without calling RecalcAttributes.
// Hook after the last per-cell write (Level) each iteration to fix all 9 cells.
ASMJIT_PATCH(0x74C775, VeinholeMonster_Constructor_RecalcAttributes, 0x6)
{
	GET(CellClass*, pCell, EAX);
	pCell->Level = (char)R->DL(); // write Level-1 before RecalcAttributes
	pCell->RecalcAttributes(DWORD(-1));
	MapClass::Instance->ResetZones(pCell->MapCoords);
	MapClass::Instance->RecalculateSubZones(pCell->MapCoords);
	return 0x74C77B;
}

// ============================================================
// Bridge RecalcAttributes helpers
// ============================================================

// Called when a bridge section overlay is fully removed (OverlayTypeIndex = -1).
static void BridgeCellDestroyed(CellClass* pCell)
{
	pCell->RecalcAttributes(DWORD(-1));
	MapClass::Instance->ResetZones(pCell->MapCoords);
	MapClass::Instance->RecalculateSubZones(pCell->MapCoords);
}

// Called when a bridge cell's damage state changes (OverlayData only, overlay
// type index still valid).
static void BridgeCellDamaged(CellClass* pCell)
{
	pCell->RecalcAttributes(DWORD(-1));
	MapClass::Instance->RecalculateZones(pCell->MapCoords);
	MapClass::Instance->RecalculateSubZones(pCell->MapCoords);
}

// ============================================================
// Bridge hooks - Group A: ESI = CellClass*, OverlayTypeIndex = -1 (7 bytes)
// ============================================================

ASMJIT_PATCH(0x56EFF2, MapBridge_56EF50_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x56EFF9;
}

ASMJIT_PATCH(0x56F392, MapBridge_56F2F0_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x56F399;
}

ASMJIT_PATCH(0x56F956, MapBridge_Destroy_56F8B0_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x56F95D;
}

ASMJIT_PATCH(0x56FD26, MapBridge_56FCC0_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x56FD2D;
}

ASMJIT_PATCH(0x5721C2, MapBridge_572100_RecalcCell_A, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x5721C9;
}

ASMJIT_PATCH(0x5724E2, MapBridge_572480_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x5724E9;
}

ASMJIT_PATCH(0x572882, MapBridge_572820_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x572889;
}

ASMJIT_PATCH(0x572E46, MapBridge_572DE0_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x572E4D;
}

ASMJIT_PATCH(0x573216, MapBridge_5731B0_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x57321D;
}

ASMJIT_PATCH(0x57779F, MapBridge_577740_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x5777A6;
}

ASMJIT_PATCH(0x5778BB, MapBridge_577860_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x5778C2;
}

// ============================================================
// Bridge hooks - Group B: EAX = CellClass*, OverlayData change (7 bytes)
// ============================================================

ASMJIT_PATCH(0x56F712, MapBridge_56F690_Damaged_EAX_F1, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xF;
	BridgeCellDamaged(pCell);
	return 0x56F719;
}

ASMJIT_PATCH(0x56F71B, MapBridge_56F690_Damaged_EAX_E1, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xE;
	BridgeCellDamaged(pCell);
	return 0x56F722;
}

ASMJIT_PATCH(0x56F822, MapBridge_56F7A0_Damaged_EAX_F2, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xF;
	BridgeCellDamaged(pCell);
	return 0x56F829;
}

ASMJIT_PATCH(0x56F82B, MapBridge_56F7A0_Damaged_EAX_D2, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xD;
	BridgeCellDamaged(pCell);
	return 0x56F832;
}

ASMJIT_PATCH(0x572C02, MapBridge_572BC0_Damaged_EAX_F3, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xF;
	BridgeCellDamaged(pCell);
	return 0x572C09;
}

ASMJIT_PATCH(0x572C0B, MapBridge_572BC0_Damaged_EAX_E3, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xE;
	BridgeCellDamaged(pCell);
	return 0x572C12;
}

ASMJIT_PATCH(0x572D12, MapBridge_572CD0_Damaged_EAX_F4, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xF;
	BridgeCellDamaged(pCell);
	return 0x572D19;
}

ASMJIT_PATCH(0x572D1B, MapBridge_572CD0_Damaged_EAX_D4, 0x7)
{
	GET(CellClass*, pCell, EAX);
	pCell->OverlayData = 0xD;
	BridgeCellDamaged(pCell);
	return 0x572D22;
}

// ============================================================
// Bridge hooks - Group C: ESI = CellClass*, OverlayData change (7 bytes)
// ============================================================

ASMJIT_PATCH(0x572101, MapBridge_572100_Damaged_ESI, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayData = 0xF;
	BridgeCellDamaged(pCell);
	return 0x572108;
}

ASMJIT_PATCH(0x5777FC, MapBridge_577740_Damaged_ESI, 0x7)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayData = 0xF;
	BridgeCellDamaged(pCell);
	return 0x577803;
}

// ============================================================
// Bridge hooks - Group D: EBP = CellClass*, OverlayTypeIndex = -1 (7 bytes)
// ============================================================

// VeinholeMonsterClass area bridge cell clear (0x74CBEE).
ASMJIT_PATCH(0x74CBEE, VeinholeArea_Bridge_RecalcCell, 0x7)
{
	GET(CellClass*, pCell, EBP);
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x74CBF5;
}

// ============================================================
// Bridge hooks - Group E: ESI = CellClass*, OverlayData + OverlayTypeIndex (10 bytes)
// ============================================================

ASMJIT_PATCH(0x576721, MapBridge_576200_RecalcCell, 0xA)
{
	GET(CellClass*, pCell, ESI);
	pCell->OverlayData = 0;
	pCell->OverlayTypeIndex = -1;
	BridgeCellDestroyed(pCell);
	return 0x57672B;
}

// Do_Blit's 50ms wait guards the cursor restore after the primary-surface blit, but that restore
// (0x7B92D0) and the draw before it (0x7B90C0) are both no-ops unless IsCaptured(). Loading screens
// pass mouse_captured = true while the mouse is uncaptured, so vanilla sleeps 40+ times per scenario
// load guarding nothing - about two seconds. When captured, this is the vanilla path unchanged.
void __stdcall _Sleep(DWORD dwMilliseconds)
{
	// Do_Blit already tested WWMouse for null at 0x4F4B8A.
	if (WWMouseClass::Instance->IsCaptured())
		Imports::Sleep.invoke()(dwMilliseconds);
}
DEFINE_FUNCTION_JUMP(CALL6, 0x4F4B90, _Sleep)

#include <UDPInterfaceClass.h>
#include <iphlpapi.h>

void AddAddress(DynamicVectorClass<void*>& addresses, DWORD address)
{
	auto value = GameCreate<DWORD>(address);
	if (!addresses.push_back(value))
		GameDelete(value);
}

void LocalInterfaces()
{
	constexpr unsigned IPv4AddressBits = 32;
	const auto pUDPInterface = UDPInterfaceClass::Instance();
	constexpr ULONG InitialAdapterBufferSize = 15 * 1024;

	ULONG bufferSize = InitialAdapterBufferSize;
	const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME;
	std::unique_ptr<char[]> buffer;
	ULONG result = ERROR_BUFFER_OVERFLOW;

	// Adapter changes can increase the required buffer between calls.
	for (int attempt = 0; attempt < 3 && result == ERROR_BUFFER_OVERFLOW; ++attempt) {
		buffer = std::make_unique_for_overwrite<char[]>(bufferSize);
		auto adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.get());
		result = GetAdaptersAddresses(AF_INET, flags, nullptr, adapters, &bufferSize);
	}

	if (result != NO_ERROR) {
		Debug::Log("GetAdaptersAddresses failed - error code %lu", result);
		return;
	}

	// The game owns and frees the separately allocated four-byte addresses.
	for (auto address : pUDPInterface->LocalAddresses)
		GameDelete(static_cast<DWORD*>(address));

	pUDPInterface->LocalAddresses.Count = 0;

	auto adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.get());
	for (auto adapter = adapters; adapter; adapter = adapter->Next) {
		if (adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK)
			continue;

		for (auto entry = adapter->FirstUnicastAddress; entry; entry = entry->Next) {
			auto socketAddress = entry->Address.lpSockaddr;

			if (!socketAddress || socketAddress->sa_family != AF_INET
				|| entry->Address.iSockaddrLength < static_cast<int>(sizeof(sockaddr_in)))
				continue;

			const auto address = reinterpret_cast<const sockaddr_in*>(socketAddress)->sin_addr.s_addr;
			if (!address)
				continue;

			AddAddress(pUDPInterface->LocalAddresses, address);

			const auto prefix = entry->OnLinkPrefixLength;
			if (prefix > IPv4AddressBits)
				continue;

			// Address and broadcast use network byte order.
			const auto hostBits = prefix == IPv4AddressBits ? 0u : UINT32_MAX >> prefix;
			const DWORD broadcast = address | htonl(hostBits);
			bool exists = false;
			for (auto value : pUDPInterface->BroadcastAddresses)
				exists |= *static_cast<DWORD*>(value) == broadcast;

			// Each broadcast has a port in the game's fixed 256-entry array.
			const auto index = pUDPInterface->BroadcastAddresses.Count;
			if (!exists && index < static_cast<int>(std::size(pUDPInterface->BroadcastPorts))) {
				AddAddress(pUDPInterface->BroadcastAddresses, broadcast);
				if (pUDPInterface->BroadcastAddresses.Count > index)
					pUDPInterface->BroadcastPorts[index] = UDPInterfaceClass::UDPListenPort();
			}
		}
	}
}

// Replace gethostname/gethostbyname and the unchecked hostent traversal.
// Resume at the remaining listening-socket initialization.
ASMJIT_PATCH(0x7B3493, UDPInterfaceClass_StartListening_LocalInterfaces, 0x9)
{
	LocalInterfaces();
	return 0x7B35E4;
}

DEFINE_JUMP(LJMP, 0x4896B2, 0x4896BF) // No need this shit

ASMJIT_PATCH(0x480EF6, CellClass_DamageWall_BecomUntargetable, 0x6)
{
	GET(CellClass*, pThis, EDI);

	TechnoClass::ClearWhoTargetingThis(pThis);

	return 0;
}

ASMJIT_PATCH(0x4808A9, Sub_480630_BecomUntargetable, 0xA)
{
	GET(CellClass*, pCell, ESI);

	TechnoClass::ClearWhoTargetingThis(pCell);

	if (R->Origin() == 0x4808A9)
		pCell->WallOwnerIndex = -1;

	return 0;
}ASMJIT_PATCH_AGAIN(0x480952, Sub_480630_BecomUntargetable, 0xA)
ASMJIT_PATCH_AGAIN(0x48092B, Sub_480630_BecomUntargetable, 0xA)
ASMJIT_PATCH_AGAIN(0x4808FF, Sub_480630_BecomUntargetable, 0xA)
ASMJIT_PATCH_AGAIN(0x4808D8, Sub_480630_BecomUntargetable, 0xA)

// Allow Tab presses while input is locked, preserving the normal Escape press/release events.
ASMJIT_PATCH(0x54F21F, WWKeyboardClass_PutKeyMessage_AllowLockedTab, 0xA)
{
	enum { QueueKey = 0x54F229, IgnoreKey = 0x54F2D7 };
	GET(unsigned short, key, ESI);
	GET_STACK(bool, release, STACK_OFFSET(0xC, 0x8));

	if (key == VK_ESCAPE || (key == VK_TAB && !release))
		return QueueKey;

	return IgnoreKey;
}

// Ignore Escape releases in locked gameplay input; movies still need them to skip playback.
ASMJIT_PATCH(0x55DEED, KeyboardProcess_IgnoreLockedEscapeRelease, 0x5)
{
	if (!Game::UserInputLocked())
		return 0;

	enum { IgnoreKey = 0x55E155 };
	GET(const int*, pKey, EBP);

	const bool isEscapeRelease = (*pKey & 0xFF) == VK_ESCAPE && (*pKey & static_cast<int>(WWKey::Release)) != 0;
	if (isEscapeRelease)
		return IgnoreKey;

	return 0;
}

// Fix crash at 705DEE on exit: Prog_End frees the colour schemes before destroying the
// remaining objects.
DEFINE_FUNCTION_JUMP(CALL , 0x6BE21D , FakeSessionClass::_FreeScenarioDescriptions) // Prog_End
// The call this replaces, now that the vectors are already empty.
DEFINE_JUMP(LJMP, 0x6BE280, 0x6BE285); // Prog_End

// The sync check is skipped for the first 256 frames of a game, but the game sets that to the current
// frame + 256. After loading a save from frame F, no desync is detected until frame 2F + 256.
// Make it 256 frames from the load.
DEFINE_PATCH(0x647849, 0xB8, 0x00, 0x01, 0x00, 0x00, 0x90);


// A player's loading progress as another reports it can only go up. Reports at 100% are sent reliably,
// the ones before unreliably, so a 99% one that arrives after the 100% (reordered on the way) set the
// player back to 99% for good: the loading screen waited for it until it timed out and dropped that
// player, who had gone on into the game with everyone else - a game that split at frame 0.
// 0x48DAA3 is in Network_Call_Back's NET_PROGRESS_REPORT case, where it loads the reported percent;
// ESI is the sender's index in Players, as ProgressScreenClass::Init (0x642A60) zeroes them.
// The scale at +0x48 is a double (0x643C98 loads it with fld qword), not the int YRpp declares.
#include <ProgressScreenClass.h>

ASMJIT_PATCH(0x48DAA3, NetworkCallBack_ProgressNeverBack, 0x6)
{
	enum { Skip = 0x48DAD3 };

	GET(int, index, ESI);
	const int percent = SessionClass::GlobalReceivePacket->Progress.Percent;

	auto& screen = ProgressScreenClass::Instance();
	const double scale = screen.MainProgress;
	if (index >= 0 && index < 8 && scale * 0.01 * percent < screen.PlayerProgresses[index])
		return Skip;

	return 0;
}

static_assert(offsetof(ProgressScreenClass, MainProgress) == 0x48, "ClassMember Shifted !");