// Fix scrolling in the base window's lists, and with the mouse wheel in windows over the map.
//
// The base window redraws its list of facilities whenever that list is scrolled. The redraw created the
// scroll bar anew, which made SMAC forget that the mouse button was held down on it. Dragging the scroll
// bar thus stopped after the first step, and holding down its arrows did nothing. The list of units in
// the base had the same problem.

#include <windows.h>
#include "listscrolling.h"

#ifdef _SMAC
#define _cx(smac, smacx) ((smac))
#else
#define _cx(smac, smacx) ((smacx))
#endif

#define CITY_WINDOW				_cx(0x006C7310, 0x006A7628)
#define FACILITIES_RECT			(CITY_WINDOW + _cx(0x3FFDC, 0x40BAC))
#define FACILITIES_SCROLLBAR	((void*)(CITY_WINDOW + _cx(0x40884, 0x41454)))

// The dialog that currently gets all input, if any.
#define ACTIVE_DIALOG			(*(void**)_cx(0x009BFFC8, 0x009B7AE0))
// The window which the left or right mouse button was pressed on, while it is held down.
#define LEFT_BUTTON_WINDOW		(*(void**)_cx(0x009BFFB4, 0x009B7ACC))
#define RIGHT_BUTTON_WINDOW		(*(void**)_cx(0x009BFFB8, 0x009B7AD0))

#define SCROLLBAR_CREATE		_cx(0x0061ED00, 0x00605840)

typedef int (__thiscall *SCROLLBAR_CREATE_F)(void* pThis, RECT* pRect, void* pParent, int iId, int iFlags);
typedef void (__thiscall *SCROLLBAR_STEP_F)(void* pThis, int fNotifyParent);
typedef int (__thiscall *WINDOW_ISVISIBLE_F)(void* pThis);
typedef void (__thiscall *WINDOW_GETCURSORPOS_F)(void* pThis, int* piX, int* piY);

static const SCROLLBAR_CREATE_F pfncCreate = (SCROLLBAR_CREATE_F)SCROLLBAR_CREATE;
static const SCROLLBAR_STEP_F pfncStepDown = (SCROLLBAR_STEP_F)_cx(0x0061F7E0, 0x00606320);
static const SCROLLBAR_STEP_F pfncStepUp = (SCROLLBAR_STEP_F)_cx(0x0061F900, 0x00606440);
static const WINDOW_ISVISIBLE_F pfncIsVisible = (WINDOW_ISVISIBLE_F)_cx(0x00610D10, 0x005F7E90);
static const WINDOW_GETCURSORPOS_F pfncGetCursorPos = (WINDOW_GETCURSORPOS_F)_cx(0x00605720, 0x005EC8A0);

// Whether a mouse button is held down on a window, or on a direct child, like a scroll bar's arrows.
static bool IsHeld(void* pWindow, void* pButtonWindow)
{
	return pButtonWindow &&
		(pButtonWindow == pWindow || *(void**)((char*)pButtonWindow + 0xC4) == pWindow);
}

// Replaces the calls that create the base window's scroll bars. Keep a scroll bar that is in use.
// (__fastcall with an unused second parameter is the same as __thiscall.)
static int __fastcall CreateScrollBar(void* pThis, void*, RECT* pRect, void* pParent, int iId, int iFlags)
{
	if ((IsHeld(pThis, LEFT_BUTTON_WINDOW) || IsHeld(pThis, RIGHT_BUTTON_WINDOW)) && pfncIsVisible(pThis))
		return 0;

	return pfncCreate(pThis, pRect, pParent, iId, iFlags);
}

bool IsDialogActive()
{
	return ACTIVE_DIALOG != NULL;
}

bool ScrollFacilities(int iLines)
{
	if (IsDialogActive() || !pfncIsVisible(FACILITIES_SCROLLBAR))
		return false;

	// Relative to the top left of the scroll bar, which is at the right edge of the list.
	const RECT* pList = (const RECT*)FACILITIES_RECT;
	const RECT* pBar = (const RECT*)((char*)FACILITIES_SCROLLBAR + 0x474);
	int iBarWidth = pBar->right - pBar->left;
	int x = 0, y = 0;
	pfncGetCursorPos(FACILITIES_SCROLLBAR, &x, &y);

	if (x >= iBarWidth || x < iBarWidth - (pList->right - pList->left) ||
		y < 0 || y >= pBar->bottom - pBar->top)
		return false;

	for (; iLines > 0; iLines--)
		pfncStepDown(FACILITIES_SCROLLBAR, 1);
	for (; iLines < 0; iLines++)
		pfncStepUp(FACILITIES_SCROLLBAR, 1);

	return true;
}

void InstallListScrollingFix()
{
	static const int aiCalls[] = {
		_cx(0x00414869, 0x0041002C), // Facilities
		_cx(0x00410BED, 0x0040CC1A)  // Units in the base
	};

	for (int i = 0; i < sizeof(aiCalls) / sizeof(aiCalls[0]); i++)
	{
		int* piOffset = (int*)(aiCalls[i] + 1);

		// Other mods may have changed the code.
		if (*(BYTE*)aiCalls[i] == 0xE8 && *piOffset == SCROLLBAR_CREATE - (aiCalls[i] + 5))
			*piOffset = (int)CreateScrollBar - (aiCalls[i] + 5);
	}
}

// vi:ts=4
