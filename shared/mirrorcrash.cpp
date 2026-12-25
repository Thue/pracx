// Fix a crash when showing the energy of a solar collector next to an echelon mirror.
//
// SMAC only counts mirrors of the faction that owns the current base. There is no current base until one is
// opened or calculated after starting the program, so moving the mouse over a supply crawler on such a tile
// in a game that was just loaded read from a null pointer.

#include <windows.h>
#include "mirrorcrash.h"

#ifdef _SMAC
#define _cx(smac, smacx) ((smac))
#define CURRENT_BASE_ADDRESS	0x00918720
#else
#define _cx(smac, smacx) ((smacx))
#define CURRENT_BASE_ADDRESS	0x0090EA30
#endif

// Loads the current base into ECX
#define LOAD_BASE_ADDRESS		_cx(0x004FD216, 0x004E7C5C)

// Sets ECX to the current base. SMAC only reads its owner, the byte at offset 4. If there is no base, let that
// be the function's first parameter, the faction to calculate the energy for. Must preserve the other registers.
static __declspec(naked) void LoadBaseOrFaction(void)
{
	__asm{
		MOV  ECX, CURRENT_BASE_ADDRESS
		MOV  ECX, [ECX]
		TEST ECX, ECX
		JNZ  done
#ifdef _SMAC
		LEA  ECX, [ESP + 0x2C - 4]
#else
		LEA  ECX, [EBP + 0x08 - 4]
#endif
	done:
		RET
	}
}

void InstallMirrorCrashFix()
{
	BYTE* pbCode = (BYTE*)LOAD_BASE_ADDRESS;

	// Other mods may have changed the code.
	if (pbCode[0] == 0x8B && pbCode[1] == 0x0D && *(int*)(pbCode + 2) == CURRENT_BASE_ADDRESS)
	{
		pbCode[0] = 0xE8;
		*(int*)(pbCode + 1) = (int)LoadBaseOrFaction - (LOAD_BASE_ADDRESS + 5);
		pbCode[5] = 0x90;
	}
}

// vi:ts=4
