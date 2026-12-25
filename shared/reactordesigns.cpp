// A setting to not upgrade the player's unit designs when they discover a new reactor.
//
// SMAC then normally makes a version with the new reactor of every design that the player has, and
// shows the "All of our prototypes have been modified" popup. The new designs can also overwrite
// designs that aren't in use.

#include <windows.h>
#include "reactordesigns.h"

#ifdef _SMAC
#define MULTIPLAYER_ADDRESS		0x00949308
#define HUMAN_FACTIONS_ADDRESS	0x00959FF0
#define PATCH_ADDRESS			0x005D2A16
#else
#define MULTIPLAYER_ADDRESS		0x0093F660
#define HUMAN_FACTIONS_ADDRESS	0x009A64E8
#define PATCH_ADDRESS			0x005BB4FD
#endif

static const int* m_pfUpgradeDesigns;

// Not in network games, where all computers must have the same designs. The other factions always
// upgrade their designs.
static int __stdcall KeepDesigns(int iFaction)
{
	return !*m_pfUpgradeDesigns && !*(int*)MULTIPLAYER_ADDRESS &&
		(*(BYTE*)HUMAN_FACTIONS_ADDRESS & (1 << iFaction));
}

// SMAC compares the new technology to the one that a reactor needs, and upgrades the designs if they
// are equal. Do the same comparison, but also say that they differ if the designs should be kept.
static __declspec(naked) void IsReactorTechnology(void)
{
	__asm{
#ifdef _SMAC
		MOVSX EDX, WORD PTR [ECX]
		CMP  [ESP + 0x542C], EDX	// 0x5428, plus the return address
		JNE  done
		PUSH EAX
		PUSH ECX
		PUSH EBP
#else
		MOVSX ECX, WORD PTR [EDX]
		CMP  [EBP + 0x0C], ECX
		JNE  done
		PUSH EAX
		PUSH ECX
		PUSH EDI
#endif
		CALL KeepDesigns
		TEST EAX, EAX
		POP  ECX
		POP  EAX
	done:
		RET
	}
}

void InstallReactorDesignSetting(const int* pfUpgradeDesigns)
{
#ifdef _SMAC
	// movsx edx, word ptr [ecx]; cmp [esp + 0x5428], edx
	static const BYTE abOld[] = { 0x0F, 0xBF, 0x11, 0x39, 0x94, 0x24, 0x28, 0x54, 0x00, 0x00 };
	BYTE abNew[] = { 0xE8, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90, 0x90 };
#else
	// movsx ecx, word ptr [edx]; cmp [ebp + 0x0C], ecx
	static const BYTE abOld[] = { 0x0F, 0xBF, 0x0A, 0x39, 0x4D, 0x0C };
	BYTE abNew[] = { 0xE8, 0, 0, 0, 0, 0x90 };
#endif

	m_pfUpgradeDesigns = pfUpgradeDesigns;
	*(int*)(abNew + 1) = (int)IsReactorTechnology - (PATCH_ADDRESS + 5);

	// Other mods may have changed the code.
	if (!memcmp((void*)PATCH_ADDRESS, abOld, sizeof(abOld)))
		memcpy((void*)PATCH_ADDRESS, abNew, sizeof(abNew));
}

// vi:ts=4
