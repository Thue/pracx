// Fixes for SMAC's own goto pathfinding.
//
// SMAC searches from the destination outwards, storing the cost to the destination for each tile.
// A unit then repeatedly steps to the neighbour with the lowest cost. If the search doesn't reach
// the unit, SMAC instead steps to whichever neighbour is nearest the destination. That fallback has
// no memory, so it can go back and forth forever.

#include <windows.h>
#include <stddef.h>
#include "pathfinding.h"

// See pracx.cpp: first value for smaC, second for smaX.
#ifdef _SMAC
#define _cx(a,b) a
#else
#define _cx(a,b) b
#endif

typedef struct CODEPATCH_S {
	int iAddress;
	int iSize;
	const char* pacOld;
	const char* pacNew;
} CODEPATCH_T;

// Write a group of patches, but only if all the original code is as expected. Other mods may have
// changed it.
static bool ApplyPatches(const CODEPATCH_T* pPatches, int iCount)
{
	for (int i = 0; i < iCount; i++)
		if (memcmp((void*)pPatches[i].iAddress, pPatches[i].pacOld, pPatches[i].iSize))
			return false;

	for (int i = 0; i < iCount; i++)
		memcpy((void*)pPatches[i].iAddress, pPatches[i].pacNew, pPatches[i].iSize);

	return true;
}

// The stored costs are reused if the next search has the same destination. If they don't reach the
// new unit, SMAC restarts the search without clearing them. No cost can then improve, so the search
// ends at once and the unit uses the fallback. Jump to the code that clears the costs instead.
static const CODEPATCH_T m_astReusePatch[] = {
	{ _cx(0x005B20F9, 0x0059A7F7), 2, _cx("\xEB\x29", "\xEB\x34"), "\xEB\x00" }
};

// The stored costs already include each tile's penalties (zone of control, territory, nearby
// enemies). SMAC adds a neighbour's penalties again when choosing the step, so that the correct tile
// can look worse than going back. Don't add them again. The extra cost for moving from one zone of
// control to another belongs to the step rather than the tile, so that one is kept.
static const CODEPATCH_T m_astPenaltyPatches[] = {
	// add ecx, 1000 -> add ecx, 0
	{ _cx(0x005B31D1, 0x0059B7C0), 6, "\x81\xC1\xE8\x03\x00\x00", "\x81\xC1\x00\x00\x00\x00" },
	// jmp past the other penalties
	{ _cx(0x005B31EA, 0x0059B7D7), 5, _cx("\x8B\x44\x24\x58\x85", "\x8B\x45\xB8\x85\xC0"),
		_cx("\xE9\xE6\x03\x00\x00", "\xE9\xB9\x03\x00\x00") }
};

// {{{ Goto loop detector

#define UNITS_ADDRESS		_cx(0x009951B0, 0x00952828)
#define ORDER_GOTO			0x18
#define PATROL_FLAGS		0x4200
#define MAX_VISITS			3

// Just enough of a unit for the loop detector.
struct CGotoUnit
{
	__int16 sTileX;
	__int16 sTileY;
	int iFlags;
	char acUnknown08[9];
	char cOrder;
	char acUnknown12[2];
	__int16 sMoveToTileX;
	char acUnknown16[6];
	__int16 sMoveToTileY;
	char acUnknown1E[12];
	BYTE bSteps; // Steps since the trip started. This is what triggers "Keep moving?"
};

static_assert(offsetof(CGotoUnit, cOrder) == 0x11, "CGotoUnit layout");
static_assert(offsetof(CGotoUnit, sMoveToTileX) == 0x14, "CGotoUnit layout");
static_assert(offsetof(CGotoUnit, sMoveToTileY) == 0x1C, "CGotoUnit layout");
static_assert(offsetof(CGotoUnit, bSteps) == 0x2A, "CGotoUnit layout");

static const void* m_pContinueMoving = (void*)_cx(0x005B1133, 0x00599A52);
static const void* m_pCancelOrders = (void*)_cx(0x005B11B0, 0x00599ACB);

// Called after each step of the current player's goto. Returns whether the unit is going in circles.
//
// A single trip has no reason to visit a tile twice, except for turning back when it discovers
// something in the way. So only the third visit counts as a loop.
static BOOL __stdcall IsGotoLoop(int iUnitOffset)
{
	static int iLastUnitOffset = -1;
	static __int16 sLastToX, sLastToY;
	static POINT aptVisited[256];
	static int iVisited = 0;

	CGotoUnit* pUnit = (CGotoUnit*)(UNITS_ADDRESS + iUnitOffset);

	// Patrolling units go back and forth on purpose.
	if (pUnit->cOrder != ORDER_GOTO || (pUnit->iFlags & PATROL_FLAGS))
	{
		iLastUnitOffset = -1;
		return FALSE;
	}

	if (pUnit->bSteps == 0 || iUnitOffset != iLastUnitOffset ||
		pUnit->sMoveToTileX != sLastToX || pUnit->sMoveToTileY != sLastToY ||
		iVisited >= sizeof(aptVisited) / sizeof(aptVisited[0]))
	{
		iLastUnitOffset = iUnitOffset;
		sLastToX = pUnit->sMoveToTileX;
		sLastToY = pUnit->sMoveToTileY;
		iVisited = 0;
	}

	int iVisits = 1;
	for (int i = 0; i < iVisited; i++)
		if (aptVisited[i].x == pUnit->sTileX && aptVisited[i].y == pUnit->sTileY)
			iVisits++;

	aptVisited[iVisited].x = pUnit->sTileX;
	aptVisited[iVisited].y = pUnit->sTileY;
	iVisited++;

	if (iVisits < MAX_VISITS)
		return FALSE;

	iLastUnitOffset = -1;
	return TRUE;
}

// Replaces "mov dl, [edi + bSteps]", where edi is the unit's offset.
__declspec(naked) static void GotoStep_Thunk(void)
{
	__asm {
		pushad
		push	edi
		call	IsGotoLoop
		test	eax, eax
		popad
		jnz		cancel
		mov		dl, byte ptr [edi + UNITS_ADDRESS + 0x2A]
		jmp		dword ptr [m_pContinueMoving]
	cancel:
		jmp		dword ptr [m_pCancelOrders]
	}
}

// }}}

void InstallPathfindingFixes(bool fFixSearch, int iKeepMoving, bool fStopGotoLoops)
{
	if (fFixSearch)
	{
		ApplyPatches(m_astReusePatch, sizeof(m_astReusePatch) / sizeof(m_astReusePatch[0]));
		ApplyPatches(m_astPenaltyPatches, sizeof(m_astPenaltyPatches) / sizeof(m_astPenaltyPatches[0]));
	}

	// cmp byte ptr [edi + bSteps], 32
	char acKeepMoving[] = _cx("\x80\xBF\xDA\x51\x99\x00\x20", "\x80\xBF\x52\x28\x95\x00\x20");
	acKeepMoving[6] = (char)iKeepMoving;
	const CODEPATCH_T stKeepMoving = { _cx(0x005B1168, 0x00599A83), 7,
		_cx("\x80\xBF\xDA\x51\x99\x00\x20", "\x80\xBF\x52\x28\x95\x00\x20"), acKeepMoving };
	ApplyPatches(&stKeepMoving, 1);

	if (fStopGotoLoops)
	{
		// jmp GotoStep_Thunk; nop
		const int iAddress = _cx(0x005B112D, 0x00599A4C);
		char acJump[] = "\xE9\x00\x00\x00\x00\x90";
		*(int*)(acJump + 1) = (int)GotoStep_Thunk - (iAddress + 5);
		const CODEPATCH_T stJump = { iAddress, 6,
			_cx("\x8A\x97\xDA\x51\x99\x00", "\x8A\x97\x52\x28\x95\x00"), acJump };
		ApplyPatches(&stJump, 1);
	}
}

// vi:ts=4
