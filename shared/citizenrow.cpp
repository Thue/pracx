// Fix the citizen row in the base window showing superdrones that aren't there.
//
// Each base stores its number of drones, and how many of those are superdrones. Facilities and police
// reduce the number of drones, but not the number of superdrones, which can end up higher. The citizen
// row then drew that many superdrones, even if the base had no drones left. The psych tab and the F4
// screen draw the right number, and riots only depend on the number of drones.

#include <windows.h>
#include "citizenrow.h"

#ifdef _SMAC
#define CURRENT_BASE_ADDRESS	0x00918720
#define BASE_DRONES				0x118
#define BASE_SUPERDRONES		0x11C
#else
#define CURRENT_BASE_ADDRESS	0x0090EA30
#define BASE_DRONES				0x11C
#define BASE_SUPERDRONES		0x120
#endif

// Subtract the number of superdrones from ECX, but at most the number of drones. Must preserve the
// other registers.
static __declspec(naked) void SubtractSuperdrones(void)
{
	__asm{
		PUSH EAX
		PUSH EDX
		MOV  EDX, CURRENT_BASE_ADDRESS
		MOV  EDX, [EDX]
		MOV  EAX, [EDX + BASE_SUPERDRONES]
		CMP  EAX, [EDX + BASE_DRONES]
		JLE  subtract
		MOV  EAX, [EDX + BASE_DRONES]
	subtract:
		SUB  ECX, EAX
		POP  EDX
		POP  EAX
		RET
	}
}

void InstallCitizenRowFix()
{
	// sub ecx, [base + BASE_SUPERDRONES]
	static const struct
	{
		int iAddress;
		BYTE abOld[6];
	} astPlaces[] = {
#ifdef _SMAC
		{ 0x0041A780, { 0x2B, 0x8E, 0x1C, 0x01, 0x00, 0x00 } }
#else
		{ 0x00414D43, { 0x2B, 0x8A, 0x20, 0x01, 0x00, 0x00 } }, // Progenitors
		{ 0x00414ED6, { 0x2B, 0x8B, 0x20, 0x01, 0x00, 0x00 } }  // Humans
#endif
	};

	for (int i = 0; i < sizeof(astPlaces) / sizeof(astPlaces[0]); i++)
	{
		const int iAddress = astPlaces[i].iAddress;
		BYTE abNew[] = { 0xE8, 0, 0, 0, 0, 0x90 }; // call SubtractSuperdrones; nop

		*(int*)(abNew + 1) = (int)SubtractSuperdrones - (iAddress + 5);

		// Other mods may have changed the code.
		if (!memcmp((void*)iAddress, astPlaces[i].abOld, sizeof(abNew)))
			memcpy((void*)iAddress, abNew, sizeof(abNew));
	}
}

// vi:ts=4
