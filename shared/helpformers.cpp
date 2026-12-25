// Don't ask for confirmation when a former joins work that is already in progress.
//
// SMAC warns when terraforming would replace something on the tile, like a farm replacing a forest. It
// also did that for each further former told to help with the same work, although the player had just
// confirmed it.

#include <windows.h>
#include <stddef.h>
#include "helpformers.h"

#ifdef _SMAC
#define _cx(smac, smacx) ((smac))
#else
#define _cx(smac, smacx) ((smacx))
#endif

#define POPUP_CALL			_cx(0x004E96D7, 0x004D4CCB)
#define POPUP_ADDRESS		_cx(0x005D6330, 0x005BF310)
#define UNITS_ADDRESS		_cx(0x009951B0, 0x00952828)
#define UNIT_COUNT_ADDRESS	_cx(0x00959FD0, 0x009A64C8)

// The order for terraforming is this plus the type of terraforming.
#define ORDER_TERRAFORM		4

struct CFormer
{
	__int16 sTileX;
	__int16 sTileY;
	char acUnknown04[10];
	BYTE bFaction;
	char acUnknown0F[2];
	BYTE bOrder;
	char acUnknown12[34];
};

static_assert(offsetof(CFormer, bFaction) == 0x0E, "CFormer layout");
static_assert(offsetof(CFormer, bOrder) == 0x11, "CFormer layout");
static_assert(sizeof(CFormer) == 0x34, "CFormer layout");

// Whether another unit of the same faction is already doing this on the unit's tile.
static BOOL __stdcall IsAlreadyInProgress(int iUnit, int iTerraforming)
{
	const CFormer* pUnits = (const CFormer*)UNITS_ADDRESS;
	const CFormer* pUnit = &pUnits[iUnit];
	const int iUnits = *(const int*)UNIT_COUNT_ADDRESS;

	for (int i = 0; i < iUnits; i++)
		if (i != iUnit &&
			pUnits[i].sTileX == pUnit->sTileX && pUnits[i].sTileY == pUnit->sTileY &&
			pUnits[i].bFaction == pUnit->bFaction &&
			pUnits[i].bOrder == ORDER_TERRAFORM + iTerraforming)
			return TRUE;

	return FALSE;
}

// Replaces the call that shows the warning, which returns whether to continue. The unit and the type of
// terraforming are parameters of the calling function.
static __declspec(naked) void ConfirmReplacing(void)
{
	__asm{
#ifdef _SMAC
		MOV  EAX, [ESP + 0x53D4] // unit
		MOV  ECX, [ESP + 0x53D8] // type
#else
		MOV  EAX, [EBP + 0x08]
		MOV  ECX, [EBP + 0x0C]
#endif
		PUSH ECX
		PUSH EAX
		CALL IsAlreadyInProgress
		TEST EAX, EAX
		JNZ  done
		MOV  EAX, POPUP_ADDRESS
		JMP  EAX
	done:
		RET
	}
}

void InstallHelpFormersFix()
{
	int* piOffset = (int*)(POPUP_CALL + 1);

	// Other mods may have changed the code.
	if (*(BYTE*)POPUP_CALL == 0xE8 && *piOffset == POPUP_ADDRESS - (POPUP_CALL + 5))
		*piOffset = (int)ConfirmReplacing - (POPUP_CALL + 5);
}

// vi:ts=4
