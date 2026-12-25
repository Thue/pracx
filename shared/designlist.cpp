// Show the unit designs in a panel next to the design workshop.
//
// SMAC shows the designs in a strip of ten below the design workshop, in the order of the 64 slots each
// faction has for them, with all the empty slots included. This shows them all at once instead, as tiles
// like those in the base window's list of things to build, and in the same order.
//
// The panel is one of SMAC's own windows, so that SMAC draws it together with everything else. But the
// workshop is a dialog, so SMAC would never send any input to a window next to it. The panel's input is
// thus taken from the window procedure.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "designlist.h"
#include "unitdesigns.h"
#include "switchproduction.h"

// The design workshop, and offsets in it. They are the same in both games.
#define WORKSHOP				_cx(0x0073E238, 0x0071F2B0)
#define WORKSHOP_VTABLE			_cx(0x0068D328, 0x0066B148)
#define WORKSHOP_STRIP_RECT		((RECT*)(WORKSHOP + 0xB0C))
#define WORKSHOP_HOVER			(*(int*)(WORKSHOP + 0xCE0)) // The design below the mouse.
#define WORKSHOP_ARROW(i)		((void*)(WORKSHOP + 0x110C0 + 0xB4C * (i)))
#define WORKSHOP_STRIP_HITBOXES	((void*)(WORKSHOP + 0x12758))
#define WORKSHOP_FACTION		(*(int*)(WORKSHOP + 0x141F4))
#define WORKSHOP_DESIGN			(*(int*)(WORKSHOP + 0x141F8))
#define WORKSHOP_COST_FACTOR	(*(int*)(WORKSHOP + 0x14214))
#define WORKSHOP_NAME			((char*)(WORKSHOP + 0x14220))
// All about the design being edited, from the slot to the name
#define WORKSHOP_STATE			((void*)(WORKSHOP + 0x141F8))
#define WORKSHOP_STATE_SIZE		(0x14240 - 0x141F8)

#define HOVER_NONE				0x3F

// What the workshop's buttons do.
#define ACTION_RETIRE			0
#define ACTION_RENAME			5
#define ACTION_OBSOLETE			6
#define ACTION_UPGRADE			7
#define ACTION_SWITCH			100 // Not one of the workshop's

// The window at the bottom of the screen, which has the strip.
#define CONSOLE					_cx(0x007CB7C0, 0x007AE820)
#define ACTIVE_DIALOG			(*(void**)_cx(0x009BFFC8, 0x009B7AE0))
#define MAIN_WINDOW				_cx(0x0091F500, 0x009156B0)
#define SCREEN_WIDTH			(*(int*)_cx(0x009C0004, 0x009B7B1C))

// Offsets in all windows
#define WINDOW_RECT				0x13C
#define WINDOW_CANVAS			0x444
#define CANVAS_RECT				0x30
#define CANVAS_WIDTH			0x80
#define CANVAS_HEIGHT			0x84 // Negative
#define WINDOW_SIZE				0xA14
#define VTABLE_ENTRIES			(0x168 / 4)
#define VTABLE_SHOW				(0x4 / 4)
#define VTABLE_HIDE				(0x8 / 4)
#define VTABLE_DRAW				(0x30 / 4)
#define VTABLE_ACTION			(0xB0 / 4)
#define VTABLE_REDRAW			(0xF8 / 4)

#define BACKGROUND				(*(void**)_cx(0x007B01E0, 0x0078D6B0))
#define STYLE_FRAME				((void*)_cx(0x007B00D0, 0x0078D5A0))
#define STYLE_TILE				((void*)_cx(0x007B0058, 0x0078D528))
#define STYLE_TILE_SELECTED		((void*)(_cx(0x007B0058, 0x0078D528) + 2 * 40))
#define FONT_FACE				(*(char**)_cx(0x006AFFAC, 0x00691B2C))
// Units are drawn at this size, as a fraction, if it is positive.
#define UNIT_SCALE				(*(int*)_cx(0x006B0114, 0x00691E6C))
#define UNIT_SCALE_DIVISOR		(*(int*)_cx(0x006B0118, 0x00691E70))

#define SLOT_HIDDEN				15 // The workshop never shows this one.
#define SLOT_SCRATCH			63 // The workshop uses this for the design being edited.

// The list of designs, as sorted by the last call of one of the two functions
#define SORTED_COUNT			(*(int*)_cx(0x0094F7A0, 0x00945B40))
#define SORTED_DESIGNS			((int*)_cx(0x0094F7A4, 0x00945B44))

#define DRAW_STRIP				_cx(0x00447D40, 0x0043D510)

typedef void (__thiscall *THIS_F)(void* pThis);
typedef void (__thiscall *THIS_INT_F)(void* pThis, int);
typedef void (__thiscall *THIS_PTR_F)(void* pThis, void*);
typedef int (__cdecl *FACTION_F)(int iFaction);
typedef int (__cdecl *TWO_INTS_F)(int, int);

typedef int (__thiscall *WINDOW_CREATE_F)(void* pThis, int iLeft, int iTop, int iWidth, int iHeight,
	const char* pszCaption, int iFlags, void* pParent, int, int);
typedef int (__thiscall *WINDOW_ISVISIBLE_F)(void* pThis);
typedef int (__thiscall *WINDOW_INVALIDATE_F)(void* pThis, const RECT* pRect);
typedef void (__thiscall *CANVAS_CLIP_F)(void* pThis, const RECT* pRect);
typedef void (__thiscall *CANVAS_FILL_F)(void* pThis, int iColor);
typedef void (__thiscall *CANVAS_COPY_F)(void* pThis, void* pSource, int iFromX, int iFromY,
	int iToX, int iToY, int iWidth, int iHeight);
typedef void (__thiscall *CANVAS_BOX_F)(void* pThis, RECT* pRect, void* pStyle);
typedef void (__thiscall *CANVAS_OUTLINE_F)(void* pThis, RECT* pRect, int iColor1, int iColor2);
typedef void (__thiscall *CANVAS_SETFONT_F)(void* pThis, void* pFont, int, int, int);
typedef void (__thiscall *CANVAS_SETCOLOR_F)(void* pThis, int iColor, int iShadow, int, int);
typedef void (__thiscall *CANVAS_TEXT_F)(void* pThis, const char* pszText, RECT* pRect, int iLength);
typedef void (__thiscall *CANVAS_WRAPPEDTEXT_F)(void* pThis, const char* pszText, RECT* pRect);
typedef int (__thiscall *FONT_CREATE_F)(void* pThis, const char* pszFace, int iHeight, int iStyle);
typedef void (__thiscall *DESIGN_LOAD_F)(void* pThis, int iDesign, int fSuggest);
typedef void (__cdecl *DESIGN_STRENGTH_F)(char* pszAppendTo, int iDesign);
typedef int (__cdecl *COLOR_F)(int iKind);
typedef void (__cdecl *DESIGN_CHANGED_F)(int iDesign);
typedef int (__cdecl *DRAWUNIT_F)(void* pCanvas, int iUnit, int x, int y, int iZoom, int iFlags, int);
typedef void (__cdecl *MODEL_LOAD_F)(int iUnit, void* pView);
typedef void (__cdecl *VIEW_MATRIX_F)(const float* pfAngles, float* pfMatrix);
typedef void (__thiscall *VIEW_CAMERA_F)(void* pThis, const float* pfPosition, const float* pfMatrix);
typedef void (__thiscall *VIEW_SCALE_F)(void* pThis, float fScale);
typedef void (__thiscall *VIEW_ROTATE_F)(void* pThis, float x, float y, float z);
typedef void (__thiscall *VIEW_DRAW_F)(void* pThis, void* pCanvas, int x, int y, int);

static const THIS_F pfncDrawStrip = (THIS_F)DRAW_STRIP;
static const THIS_F pfncDrawInfo = (THIS_F)_cx(0x004487C0, 0x0043DD50);
static const DESIGN_LOAD_F pfncLoadDesign = (DESIGN_LOAD_F)_cx(0x004490B0, 0x0043E490);
static const FACTION_F pfncSortForWorkshop = (FACTION_F)_cx(0x005BDB60, 0x005A63D0);
static const FACTION_F pfncSortForBase = (FACTION_F)_cx(0x005BDA00, 0x005A6270);
static const TWO_INTS_F pfncHasTech = (TWO_INTS_F)_cx(0x005D17B0, 0x005B9F20);
static const TWO_INTS_F pfncMakeUnit = (TWO_INTS_F)_cx(0x005D9CA0, 0x005C1D50);
static const DESIGN_STRENGTH_F pfncAddStrength = (DESIGN_STRENGTH_F)_cx(0x005932D0, 0x0057D7D0);
static const DESIGN_CHANGED_F pfncDesignChanged = (DESIGN_CHANGED_F)_cx(0x005AAA00, 0x005933F0);
static const COLOR_F pfncKindColor = (COLOR_F)_cx(0x00522890, 0x0050E820);
static const DRAWUNIT_F pfncDrawUnit = (DRAWUNIT_F)_cx(0x0056FD50, 0x005594F0);

static const THIS_F pfncWindowConstruct = (THIS_F)_cx(0x005EDAF0, 0x005D4CF0);
static const THIS_F pfncWindowDestroy = (THIS_F)_cx(0x005EDC60, 0x005D4E40);
static const WINDOW_CREATE_F pfncWindowCreate = (WINDOW_CREATE_F)_cx(0x005EDD10, 0x005D4EF0);
static const THIS_INT_F pfncWindowShow = (THIS_INT_F)_cx(0x00606850, 0x005ED9D0);
static const THIS_F pfncWindowHide = (THIS_F)_cx(0x00606B50, 0x005EDCD0);
static const WINDOW_INVALIDATE_F pfncInvalidate = (WINDOW_INVALIDATE_F)_cx(0x005EE750, 0x005D5930);
static const WINDOW_ISVISIBLE_F pfncIsVisible = (WINDOW_ISVISIBLE_F)_cx(0x00610D10, 0x005F7E90);
static const THIS_INT_F pfncClearHitBoxes = (THIS_INT_F)_cx(0x00613A90, 0x005FAA90);

static const CANVAS_CLIP_F pfncClip = (CANVAS_CLIP_F)_cx(0x005F0E00, 0x005D8000);
static const CANVAS_FILL_F pfncFill = (CANVAS_FILL_F)_cx(0x005F8950, 0x005DFB50);
static const CANVAS_COPY_F pfncCopy = (CANVAS_COPY_F)_cx(0x005F3660, 0x005DA860);
static const CANVAS_BOX_F pfncBox = (CANVAS_BOX_F)_cx(0x005FBBD3, 0x005E2DD3);
static const CANVAS_OUTLINE_F pfncOutline = (CANVAS_OUTLINE_F)_cx(0x005FC003, 0x005E3203);
static const CANVAS_SETFONT_F pfncSetFont = (CANVAS_SETFONT_F)_cx(0x005F3A70, 0x005DAC70);
static const CANVAS_SETCOLOR_F pfncSetColor = (CANVAS_SETCOLOR_F)_cx(0x005F3AB0, 0x005DACB0);
static const CANVAS_TEXT_F pfncText = (CANVAS_TEXT_F)_cx(0x005F5F30, 0x005DD130);
static const CANVAS_WRAPPEDTEXT_F pfncWrappedText = (CANVAS_WRAPPEDTEXT_F)_cx(0x005F68B0, 0x005DDAB0);
static const THIS_F pfncFontConstruct = (THIS_F)_cx(0x006303B0, 0x00618EA0);
static const FONT_CREATE_F pfncFontCreate = (FONT_CREATE_F)_cx(0x00630450, 0x00618F40);

static const THIS_F pfncViewConstruct = (THIS_F)_cx(0x00630EE0, 0x00616DA0);
static const THIS_F pfncViewInit = (THIS_F)_cx(0x00630F20, 0x00616DE0);
static const VIEW_MATRIX_F pfncViewMatrix = (VIEW_MATRIX_F)_cx(0x00641930, 0x00627D00);
static const VIEW_CAMERA_F pfncViewCamera = (VIEW_CAMERA_F)_cx(0x006323E0, 0x006182A0);
static const VIEW_SCALE_F pfncViewScale = (VIEW_SCALE_F)_cx(0x006324F0, 0x006183B0);
static const VIEW_ROTATE_F pfncViewRotate = (VIEW_ROTATE_F)_cx(0x006324B0, 0x00618370);
static const VIEW_DRAW_F pfncViewDraw = (VIEW_DRAW_F)_cx(0x00631370, 0x00617230);
static const MODEL_LOAD_F pfncLoadModel = (MODEL_LOAD_F)_cx(0x004D8400, 0x004C1D20);

// Sizes in pixels. The tiles are as large as in the base window's list.
#define TILE_WIDTH				135 // Including the gap between them
#define TILE_HEIGHT				108
#define TILE_GAP				2
#define MODEL_SIZE				72
#define BORDER					22
#define TITLE_HEIGHT			42
#define FOOTER_HEIGHT			36
#define BAR_HEIGHT				28
#define MIN_COLUMNS				2
#define MAX_COLUMNS				4
#define WORKSHOP_FRAME			36 // The frame around the workshop is drawn outside of its window.
#define CONSOLE_CORNER			40 // The console's corner sticks out above the bottom of the workshop.
#define SCREEN_MARGIN			8
#define SCROLLBAR_WIDTH			8
#define MENU_WIDTH				170
#define MENU_ITEM_HEIGHT		26
#define MENU_BORDER				3

#define COLOR_TEXT				0xA1
#define COLOR_HIGHLIGHT			0xFF

// Items that aren't designs
#define ITEM_NONE				-1
#define ITEM_NEW				-2 // The tile to make a new design
#define ITEM_OBSOLETE_BAR		-3
#define ITEM_SCROLLBAR			-4
#define ITEM_MENU				-10 // Minus the menu item's index

#define MAX_ITEMS				(2 * SLOTS + 1)
#define MAX_MENU_ITEMS			5

struct CMenuItem
{
	const char* pszText;
	int iAction;
};

static const int* m_pfUseDesignList = NULL;
static THIS_INT_F m_pfncWorkshopShow = NULL;
static THIS_F m_pfncWorkshopHide = NULL;

// SMAC's window, which it only knows as such while m_fPanel is set
static __declspec(align(16)) BYTE m_acPanel[WINDOW_SIZE];
static void* m_apfncPanelVtable[VTABLE_ENTRIES];
static bool m_fPanel = false;

static BYTE m_acView[0x14D0]; // How to draw the 3D models of units
static BYTE m_acFontTitle[40];
static BYTE m_acFontPlus[40];
static BYTE m_acFontName[40];
static BYTE m_acFontText[40];

// The tiles, with the obsolete designs last
static int m_aiItems[MAX_ITEMS];
static int m_iCurrent = 0; // How many tiles are before the bar for the obsolete designs
static int m_iItems = 0;
static int m_iObsolete = 0;
static bool m_fShowObsolete = false;

static int m_iColumns = 0;
static int m_iViewHeight = 0; // The scrolled part of the panel
static int m_iMinHeight = 0; // So that the tiles don't move when there are fewer of them
static int m_iContentHeight = 0;
static int m_iScroll = 0; // In pixels

static int m_iHover = ITEM_NONE;
static int m_iPressed = ITEM_NONE;
static bool m_fPressed = false; // Whether a mouse button was pressed in the panel and is still down
static int m_iScrollGrab = 0;
static POINT m_ptMouse = { -1, -1 };

static CMenuItem m_astMenu[MAX_MENU_ITEMS];
static int m_iMenuItems = 0; // The menu is open if there are any.
static int m_iMenuDesign = 0;
static RECT m_rMenu;

// The design to replace in the build queues, while the player chooses the design to replace it with.
// Otherwise ITEM_NONE.
static int m_iSwitchFrom = ITEM_NONE;

static void* Canvas(void* pWindow)
{
	return (char*)pWindow + WINDOW_CANVAS;
}

static void CallAction(void* pWindow, int iEntry)
{
	((THIS_F)(*(void***)pWindow)[iEntry])(pWindow);
}

static void CallAction(void* pWindow, int iEntry, int iParameter)
{
	((THIS_INT_F)(*(void***)pWindow)[iEntry])(pWindow, iParameter);
}

static bool IsMenuOpen()
{
	return m_iMenuItems > 0;
}

static bool IsObsolete(int iDesign)
{
	return (DESIGNS[iDesign].cObsoleteFactions & (1 << WORKSHOP_FACTION)) != 0;
}

// Whether SMAC would show this design in the workshop
static bool IsShown(int iDesign)
{
	const CDesign* pDesign = &DESIGNS[iDesign];

	if (!(pDesign->sFlags & DESIGN_ACTIVE))
		return false;
	if (iDesign >= SLOTS)
		return true;

	return iDesign != SLOT_HIDDEN && WEAPON_ATTACK(pDesign->cWeapon) >= 0 &&
		pfncHasTech(pDesign->sTech, WORKSHOP_FACTION);
}

// An unused slot, or -1 if there are none
static int FindFreeSlot()
{
	for (int i = 0; i < SLOTS; i++)
	{
		int iDesign = WORKSHOP_FACTION * SLOTS + i;
		if (!(DESIGNS[iDesign].sFlags & DESIGN_ACTIVE))
			return iDesign;
	}

	return -1;
}

// Make the list of tiles, sorted like the base window's list
static void UpdateItems()
{
	int aiObsolete[2 * SLOTS];

	m_iItems = 0;
	m_iObsolete = 0;

	pfncSortForBase(WORKSHOP_FACTION);

	for (int i = 0; i < SORTED_COUNT && i < 2 * SLOTS; i++)
	{
		int iDesign = SORTED_DESIGNS[i];

		if (!IsShown(iDesign))
			continue;
		if (IsObsolete(iDesign))
			aiObsolete[m_iObsolete++] = iDesign;
		else
			m_aiItems[m_iItems++] = iDesign;
	}

	// The workshop uses this list, too.
	pfncSortForWorkshop(WORKSHOP_FACTION);

	if (FindFreeSlot() >= 0)
		m_aiItems[m_iItems++] = ITEM_NEW;
	m_iCurrent = m_iItems;

	if (m_fShowObsolete)
	{
		for (int i = 0; i < m_iObsolete; i++)
			m_aiItems[m_iItems++] = aiObsolete[i];
	}
}

static int Rows(int iTiles)
{
	return (iTiles + m_iColumns - 1) / m_iColumns;
}

static const RECT* WorkshopRect()
{
	return (const RECT*)(WORKSHOP + WINDOW_RECT);
}

static int FittingColumns()
{
	int iColumns = (SCREEN_WIDTH - SCREEN_MARGIN - WorkshopRect()->right - WORKSHOP_FRAME - 2 * BORDER) / TILE_WIDTH;

	return (iColumns > MAX_COLUMNS) ? MAX_COLUMNS : iColumns;
}

static bool UsePanel()
{
	return *m_pfUseDesignList && FittingColumns() >= MIN_COLUMNS;
}

static int MaxScroll()
{
	return (m_iContentHeight > m_iViewHeight) ? m_iContentHeight - m_iViewHeight : 0;
}

static void ClampScroll()
{
	if (m_iScroll > MaxScroll())
		m_iScroll = MaxScroll();
	if (m_iScroll < 0)
		m_iScroll = 0;
}

static RECT MakeRect(int iLeft, int iTop, int iWidth, int iHeight)
{
	RECT r = { iLeft, iTop, iLeft + iWidth, iTop + iHeight };
	return r;
}

// All of these are relative to the panel.

static RECT ViewRect()
{
	return MakeRect(BORDER, TITLE_HEIGHT, m_iColumns * TILE_WIDTH, m_iViewHeight);
}

static RECT TileRect(int iItem)
{
	int iTop = TITLE_HEIGHT - m_iScroll;

	if (iItem >= m_iCurrent)
	{
		iTop += Rows(m_iCurrent) * TILE_HEIGHT + BAR_HEIGHT;
		iItem -= m_iCurrent;
	}

	return MakeRect(BORDER + iItem % m_iColumns * TILE_WIDTH, iTop + iItem / m_iColumns * TILE_HEIGHT,
		TILE_WIDTH - TILE_GAP, TILE_HEIGHT - TILE_GAP);
}

static RECT ObsoleteBarRect()
{
	return MakeRect(BORDER, TITLE_HEIGHT - m_iScroll + Rows(m_iCurrent) * TILE_HEIGHT,
		m_iColumns * TILE_WIDTH - TILE_GAP, BAR_HEIGHT - TILE_GAP);
}

static RECT ScrollBarRect()
{
	return MakeRect(BORDER + m_iColumns * TILE_WIDTH + 2, TITLE_HEIGHT, SCROLLBAR_WIDTH, m_iViewHeight);
}

static RECT ScrollThumbRect()
{
	RECT r = ScrollBarRect();
	int iHeight = m_iViewHeight * m_iViewHeight / m_iContentHeight;

	r.top += (m_iViewHeight - iHeight) * m_iScroll / MaxScroll();
	r.bottom = r.top + iHeight;
	return r;
}

static RECT MenuItemRect(int i)
{
	return MakeRect(m_rMenu.left + MENU_BORDER, m_rMenu.top + MENU_BORDER + i * MENU_ITEM_HEIGHT,
		MENU_WIDTH - 2 * MENU_BORDER, MENU_ITEM_HEIGHT);
}

static void DrawLine(void* pCanvas, const char* pszText, const RECT& r, void* pFont, int iColor)
{
	RECT rText = r;
	pfncSetFont(pCanvas, pFont, 0, 0, 0);
	pfncSetColor(pCanvas, iColor, -1, 1, 1);
	pfncText(pCanvas, pszText, &rText, strlen(pszText));
}

// Fill with SMAC's usual background. It may be smaller than the area to fill.
static void DrawBackground(void* pCanvas, const RECT& r)
{
	void* pSource = BACKGROUND;
	int iWidth = *(int*)((char*)pSource + CANVAS_WIDTH);
	int iHeight = abs(*(int*)((char*)pSource + CANVAS_HEIGHT));

	if (iWidth <= 0 || iHeight <= 0)
		return;

	for (int y = r.top; y < r.bottom; y += iHeight)
		for (int x = r.left; x < r.right; x += iWidth)
			pfncCopy(pCanvas, pSource, 0, 0, x, y, min(iWidth, r.right - x), min(iHeight, r.bottom - y));
}

// The kinds of units that the base window's list has colors for
static int DesignKind(int iDesign)
{
	static const int aiPlanKinds[] = { 0, 3, 3, 3, 0, 0, 2, 2, 1 }; // From plan 3
	const CDesign* pDesign = &DESIGNS[iDesign];

	if (iDesign >= SLOTS && !(pDesign->sFlags & DESIGN_PROTOTYPED))
		return 1;
	if (pDesign->cPlan < 3 || pDesign->cPlan > 11)
		return 3;

	return aiPlanKinds[pDesign->cPlan - 3];
}

// The same way as in the base window's list
static void DrawDesignPicture(void* pCanvas, int iDesign, const RECT& r)
{
	int iCenterX = (r.left + r.right) / 2;
	int iCenterY = (r.top + r.bottom) / 2;
	int iHeight = MODEL_SIZE * 75 / 100;
	int iUnit = pfncMakeUnit(iDesign, WORKSHOP_FACTION);

	UNIT_SCALE = MODEL_SIZE;
	UNIT_SCALE_DIVISOR = 100;

	if (pfncDrawUnit(pCanvas, iUnit, iCenterX - MODEL_SIZE / 2, iCenterY - iHeight / 2, 1, 0xCC, 0))
	{
		*(int*)(m_acView + 0x13CC) = 0;
		pfncLoadModel(iUnit, m_acView);
		pfncViewScale(m_acView, MODEL_SIZE * 0.0007f);
		pfncViewRotate(m_acView, 30 * 0.0174444f, 0, 0);
		pfncViewDraw(m_acView, pCanvas, iCenterX, iCenterY, 0);
	}

	UNIT_SCALE = -1;
	UNIT_SCALE_DIVISOR = -1;
}

static void DrawTile(void* pCanvas, int iItem)
{
	RECT r = TileRect(iItem);
	RECT rView = ViewRect();
	RECT rClip;

	if (!IntersectRect(&rClip, &r, &rView))
		return;

	int iDesign = m_aiItems[iItem];
	bool fSelected = (iDesign == ITEM_NEW) ? !(DESIGNS[WORKSHOP_DESIGN].sFlags & DESIGN_ACTIVE) :
		iDesign == WORKSHOP_DESIGN;

	pfncClip(pCanvas, &rClip);
	pfncBox(pCanvas, &r, (fSelected) ? STYLE_TILE_SELECTED : STYLE_TILE);

	RECT rText = MakeRect(r.left + 3, r.top + 5, r.right - r.left - 6, 30);

	if (iDesign == ITEM_NEW)
	{
		rText.bottom = rText.top + 14;
		DrawLine(pCanvas, "New Design", rText, m_acFontName, COLOR_HIGHLIGHT);
		DrawLine(pCanvas, "+", r, m_acFontPlus, COLOR_HIGHLIGHT);
	}
	else
	{
		const CDesign* pDesign = &DESIGNS[iDesign];
		char szText[256];

		DrawDesignPicture(pCanvas, iDesign, r);

		pfncSetFont(pCanvas, m_acFontName, 0, 0, 0);
		pfncSetColor(pCanvas, IsObsolete(iDesign) ? COLOR_TEXT : pfncKindColor(DesignKind(iDesign)), -1, 1, 1);
		pfncWrappedText(pCanvas, pDesign->szName, &rText);

		int iInUse = UNITS_IN_USE(WORKSHOP_FACTION, iDesign);
		int iInProduction = UNITS_IN_PRODUCTION(WORKSHOP_FACTION, iDesign);
		if (iInUse && iInProduction)
			sprintf_s(szText, (iInUse < 100) ? "%d in use, %d in production" : "%d in use, %d in prod.",
				iInUse, iInProduction);
		else if (iInProduction)
			sprintf_s(szText, "%d in production", iInProduction);
		else if (iInUse)
			sprintf_s(szText, "%d in use", iInUse);
		else
			sprintf_s(szText, "not in use");
		rText.bottom = r.bottom - 13;
		rText.top = rText.bottom - 12;
		DrawLine(pCanvas, szText, rText, m_acFontText, COLOR_TEXT);

		szText[0] = 0;
		pfncAddStrength(szText, iDesign);
		sprintf_s(szText + strlen(szText), sizeof(szText) - strlen(szText), ", cost %d",
			pDesign->cCost * WORKSHOP_COST_FACTOR);
		rText.bottom = r.bottom - 2;
		rText.top = rText.bottom - 12;
		DrawLine(pCanvas, szText, rText, m_acFontText, COLOR_TEXT);
	}

	// SMAC's functions may have changed it.
	pfncClip(pCanvas, &rClip);
	if (fSelected || iDesign == m_iHover)
	{
		int iColor = (fSelected) ? COLOR_HIGHLIGHT : COLOR_TEXT;
		pfncOutline(pCanvas, &r, iColor, iColor);
	}
}

static void DrawMenu(void* pCanvas)
{
	pfncBox(pCanvas, &m_rMenu, STYLE_TILE);
	pfncOutline(pCanvas, &m_rMenu, COLOR_TEXT, COLOR_TEXT);

	for (int i = 0; i < m_iMenuItems; i++)
	{
		RECT r = MenuItemRect(i);
		bool fHover = (m_iHover == ITEM_MENU - i);

		if (fHover)
			pfncBox(pCanvas, &r, STYLE_TILE_SELECTED);
		DrawLine(pCanvas, m_astMenu[i].pszText, r, m_acFontName, (fHover) ? COLOR_HIGHLIGHT : COLOR_TEXT);
	}
}

// Called by SMAC when the panel has to be drawn anew
static void __fastcall DrawPanel(void* pThis, void*)
{
	void* pCanvas = Canvas(pThis);
	const RECT* pWindowRect = (const RECT*)((char*)pThis + WINDOW_RECT);
	RECT rAll = MakeRect(0, 0, pWindowRect->right - pWindowRect->left, pWindowRect->bottom - pWindowRect->top);
	RECT r = rAll;

	pfncClip(pCanvas, &rAll);
	pfncFill(pCanvas, 0);
	DrawBackground(pCanvas, rAll);
	pfncBox(pCanvas, &r, STYLE_FRAME);
	InflateRect(&r, -6, -6);
	pfncBox(pCanvas, &r, STYLE_FRAME);

	const char* pszTitle = "UNIT DESIGNS";
	const char* pszHelp = "Click: open in workshop     Right-click: manage";
	int iColor = COLOR_TEXT;
	char szHelp[128];

	if (m_iSwitchFrom != ITEM_NONE)
	{
		sprintf_s(szHelp, "Click: build this instead of %.32s     Right-click: cancel", DESIGNS[m_iSwitchFrom].szName);
		pszTitle = "SWITCH PRODUCTION TO...";
		pszHelp = szHelp;
		iColor = COLOR_HIGHLIGHT;
	}
	DrawLine(pCanvas, pszTitle, MakeRect(0, 8, rAll.right, TITLE_HEIGHT - 8), m_acFontTitle, iColor);
	DrawLine(pCanvas, pszHelp, MakeRect(0, rAll.bottom - FOOTER_HEIGHT + 4, rAll.right, 14), m_acFontText, iColor);

	for (int i = 0; i < m_iItems; i++)
		DrawTile(pCanvas, i);

	if (m_iObsolete)
	{
		RECT rView = ViewRect();
		RECT rBar = ObsoleteBarRect();
		char szText[64];

		sprintf_s(szText, "%s OBSOLETE DESIGNS (%d)", (m_fShowObsolete) ? "HIDE" : "SHOW", m_iObsolete);
		pfncClip(pCanvas, &rView);
		pfncBox(pCanvas, &rBar, STYLE_TILE_SELECTED);
		DrawLine(pCanvas, szText, rBar, m_acFontName,
			(m_iHover == ITEM_OBSOLETE_BAR) ? COLOR_HIGHLIGHT : COLOR_TEXT);
	}

	pfncClip(pCanvas, &rAll);

	if (MaxScroll())
	{
		RECT rBar = ScrollBarRect();
		RECT rThumb = ScrollThumbRect();

		pfncOutline(pCanvas, &rBar, COLOR_TEXT, COLOR_TEXT);
		pfncBox(pCanvas, &rThumb, STYLE_TILE_SELECTED);
		pfncOutline(pCanvas, &rThumb, COLOR_HIGHLIGHT, COLOR_HIGHLIGHT);
	}

	if (IsMenuOpen())
		DrawMenu(pCanvas);

	pfncClip(pCanvas, (const RECT*)((char*)pCanvas + CANVAS_RECT));
}

static void InitDrawing()
{
	static bool fDone = false;
	if (fDone)
		return;
	fDone = true;

	pfncFontConstruct(m_acFontTitle);
	pfncFontCreate(m_acFontTitle, FONT_FACE, 16, 1);
	pfncFontConstruct(m_acFontPlus);
	pfncFontCreate(m_acFontPlus, FONT_FACE, 36, 1);
	pfncFontConstruct(m_acFontName);
	pfncFontCreate(m_acFontName, FONT_FACE, 12, 1);
	pfncFontConstruct(m_acFontText);
	pfncFontCreate(m_acFontText, FONT_FACE, 10, 0);

	// Look at the units from the same direction as the base window's list does
	const float afAngles[3] = { 0, 0, 0.785f };
	const float afForward[3] = { 0, 0, 1 };
	float afMatrix[9];
	float afPosition[3];

	pfncViewConstruct(m_acView);
	pfncViewInit(m_acView);
	m_acView[0xA4] = 0;
	pfncViewMatrix(afAngles, afMatrix);
	for (int i = 0; i < 3; i++)
	{
		afMatrix[6 + i] = -afMatrix[6 + i];
		afPosition[i] = afMatrix[6 + i] * -10000;
	}
	pfncViewCamera(m_acView, afPosition, afMatrix);
	pfncViewScale(m_acView, 0.1f);
	memcpy(m_acView + 0x60, afForward, sizeof(afForward));
	memcpy(m_acView + 0x6C, afForward, sizeof(afForward));

	pfncWindowConstruct(m_acPanel);
	memcpy(m_apfncPanelVtable, *(void***)m_acPanel, sizeof(m_apfncPanelVtable));
	m_apfncPanelVtable[VTABLE_DRAW] = (void*)DrawPanel;
	*(void***)m_acPanel = m_apfncPanelVtable;
}

static void ClosePanel()
{
	if (!m_fPanel)
		return;

	m_fPanel = false;
	pfncWindowHide(m_acPanel);
	pfncWindowDestroy(m_acPanel);
}

static void ShowArrows(bool fShow)
{
	static bool fHidden = false;

	for (int i = 0; i < 2; i++)
	{
		void* pArrow = WORKSHOP_ARROW(i);

		if (!fShow && pfncIsVisible(pArrow))
			CallAction(pArrow, VTABLE_HIDE);
		else if (fShow && fHidden)
			CallAction(pArrow, VTABLE_SHOW, 4);
	}

	fHidden = !fShow;
}

// Make the panel match the designs, opening it if needed
static void UpdatePanel()
{
	if (!pfncIsVisible((void*)WORKSHOP) || !UsePanel())
	{
		ClosePanel();
		return;
	}

	InitDrawing();
	UpdateItems();

	m_iColumns = FittingColumns();
	m_iContentHeight = Rows(m_iCurrent) * TILE_HEIGHT + ((m_iObsolete) ? BAR_HEIGHT : 0) +
		Rows(m_iItems - m_iCurrent) * TILE_HEIGHT;

	const RECT* pWorkshop = WorkshopRect();
	int iBottom = pWorkshop->bottom - CONSOLE_CORNER;
	int iMaxHeight = iBottom - SCREEN_MARGIN - TITLE_HEIGHT - FOOTER_HEIGHT;
	m_iViewHeight = min(max(m_iContentHeight, m_iMinHeight), iMaxHeight);
	m_iMinHeight = m_iViewHeight;
	ClampScroll();

	RECT r = MakeRect(pWorkshop->right + WORKSHOP_FRAME, iBottom - m_iViewHeight - TITLE_HEIGHT - FOOTER_HEIGHT,
		m_iColumns * TILE_WIDTH + 2 * BORDER, m_iViewHeight + TITLE_HEIGHT + FOOTER_HEIGHT);

	if (m_fPanel && !EqualRect(&r, (const RECT*)(m_acPanel + WINDOW_RECT)))
		ClosePanel();

	if (m_fPanel)
		CallAction(m_acPanel, VTABLE_REDRAW);
	else
	{
		char* pMain = (char*)MAIN_WINDOW;
		void* pParent = pMain + *(int*)(*(char**)pMain + 4);

		if (pfncWindowCreate(m_acPanel, r.left, r.top, r.right - r.left, r.bottom - r.top, NULL, 0x1000000,
			pParent, 0, 0))
			return;
		m_fPanel = true;
		pfncWindowShow(m_acPanel, 0);
	}
}

// What the panel shows, to see if it has to be drawn anew
static unsigned int Checksum()
{
	unsigned int uiSum = WORKSHOP_DESIGN * 31 + WORKSHOP_FACTION;

	for (int i = 0; i < 2 * SLOTS; i++)
	{
		if (i == SLOT_SCRATCH)
			continue;

		int iDesign = (i < SLOTS) ? i : WORKSHOP_FACTION * SLOTS + i - SLOTS;
		const BYTE* pcDesign = (const BYTE*)&DESIGNS[iDesign];

		for (int j = 0; j < sizeof(CDesign); j++)
			uiSum = uiSum * 31 + pcDesign[j];
		uiSum = uiSum * 31 + UNITS_IN_USE(WORKSHOP_FACTION, iDesign);
		uiSum = uiSum * 31 + UNITS_IN_PRODUCTION(WORKSHOP_FACTION, iDesign);
	}

	return uiSum;
}

// Replaces the function that draws the strip. SMAC calls it whenever any of the designs may have changed,
// but also when the mouse is moved to another one.
static void __fastcall DrawStrip(void* pThis, void*)
{
	static unsigned int uiLastChecksum = 0;

	if (!UsePanel())
	{
		ClosePanel();
		ShowArrows(true);
		pfncDrawStrip(pThis);
		return;
	}

	void* pCanvas = Canvas((void*)CONSOLE);
	const RECT* pStrip = WORKSHOP_STRIP_RECT;
	RECT r = *pStrip;

	pfncSortForWorkshop(WORKSHOP_FACTION);
	ShowArrows(false);
	pfncClearHitBoxes(WORKSHOP_STRIP_HITBOXES, 0);
	pfncClip(pCanvas, (const RECT*)((char*)pCanvas + CANVAS_RECT));
	pfncCopy(pCanvas, BACKGROUND, r.left, r.top, r.left, r.top, r.right - r.left, r.bottom - r.top);
	pfncBox(pCanvas, &r, STYLE_FRAME);
	pfncInvalidate((void*)CONSOLE, pStrip);

	unsigned int uiChecksum = Checksum();
	if (uiChecksum != uiLastChecksum || !m_fPanel)
	{
		uiLastChecksum = uiChecksum;
		UpdatePanel();
	}
}

static void __fastcall ShowWorkshop(void* pThis, void*, int iFlags)
{
	m_iHover = ITEM_NONE;
	m_iMenuItems = 0;
	m_iSwitchFrom = ITEM_NONE;
	m_fPressed = false;
	m_iScroll = 0;
	m_iMinHeight = 0;
	m_fShowObsolete = false;

	m_pfncWorkshopShow(pThis, iFlags);
	if (UsePanel())
		DrawStrip(pThis, NULL); // Showing the workshop has also shown the strip's arrows.
	UpdatePanel();
}

static void __fastcall HideWorkshop(void* pThis, void*)
{
	ClosePanel();
	m_pfncWorkshopHide(pThis);
}

// The item at a point relative to the panel
static int ItemAt(POINT pt)
{
	if (IsMenuOpen())
	{
		for (int i = 0; i < m_iMenuItems; i++)
		{
			RECT r = MenuItemRect(i);
			if (PtInRect(&r, pt))
				return ITEM_MENU - i;
		}
		return ITEM_NONE;
	}

	RECT rBar = ScrollBarRect();
	if (MaxScroll() && PtInRect(&rBar, pt))
		return ITEM_SCROLLBAR;

	RECT rView = ViewRect();
	if (!PtInRect(&rView, pt))
		return ITEM_NONE;

	rBar = ObsoleteBarRect();
	if (m_iObsolete && PtInRect(&rBar, pt))
		return ITEM_OBSOLETE_BAR;

	for (int i = 0; i < m_iItems; i++)
	{
		RECT r = TileRect(i);
		if (PtInRect(&r, pt))
			return m_aiItems[i];
	}

	return ITEM_NONE;
}

static void RedrawItem(int iItem)
{
	void* pCanvas = Canvas(m_acPanel);

	for (int i = 0; i < m_iItems; i++)
	{
		if (m_aiItems[i] == iItem)
		{
			RECT r = TileRect(i);
			DrawTile(pCanvas, i);
			pfncClip(pCanvas, (const RECT*)((char*)pCanvas + CANVAS_RECT));
			pfncInvalidate(m_acPanel, &r);
		}
	}
}

static void SetHover(int iItem)
{
	int iOld = m_iHover;

	if (iItem == iOld)
		return;

	m_iHover = iItem;

	if (IsMenuOpen() || iItem == ITEM_OBSOLETE_BAR || iOld == ITEM_OBSOLETE_BAR || iOld <= ITEM_MENU)
		CallAction(m_acPanel, VTABLE_REDRAW);
	else
	{
		RedrawItem(iOld);
		RedrawItem(iItem);
	}

	// Show the design in the lower left corner, as for the strip
	int iInfo = (IsMenuOpen()) ? m_iMenuDesign : (iItem >= 0) ? iItem : HOVER_NONE;
	if (iInfo != WORKSHOP_HOVER)
	{
		WORKSHOP_HOVER = iInfo;
		pfncDrawInfo((void*)WORKSHOP);
	}
}

static void SetSwitchFrom(int iDesign)
{
	if (iDesign == m_iSwitchFrom)
		return;

	m_iSwitchFrom = iDesign;
	CallAction(m_acPanel, VTABLE_REDRAW);
}

static void CloseMenu()
{
	if (!IsMenuOpen())
		return;

	m_iMenuItems = 0;
	m_iHover = ITEM_NONE;
	CallAction(m_acPanel, VTABLE_REDRAW);
}

static void AddMenuItem(const char* pszText, int iAction)
{
	m_astMenu[m_iMenuItems].pszText = pszText;
	m_astMenu[m_iMenuItems].iAction = iAction;
	m_iMenuItems++;
}

static void OpenMenu(int iDesign, POINT pt)
{
	const RECT* pPanel = (const RECT*)(m_acPanel + WINDOW_RECT);
	bool fOwn = (iDesign >= SLOTS);

	m_iMenuItems = 0;
	m_iMenuDesign = iDesign;

	if (fOwn)
		AddMenuItem("Rename...", ACTION_RENAME);
	AddMenuItem("Upgrade all units...", ACTION_UPGRADE);
	if (CanSwitchProduction(WORKSHOP_FACTION, iDesign))
		AddMenuItem("Switch production to...", ACTION_SWITCH);
	AddMenuItem(IsObsolete(iDesign) ? "Mark as not obsolete" : "Mark as obsolete", ACTION_OBSOLETE);
	if (fOwn)
		AddMenuItem("Retire design...", ACTION_RETIRE);

	int iHeight = m_iMenuItems * MENU_ITEM_HEIGHT + 2 * MENU_BORDER;
	m_rMenu = MakeRect(min(pt.x, pPanel->right - pPanel->left - MENU_WIDTH - MENU_BORDER),
		min(pt.y, pPanel->bottom - pPanel->top - iHeight - MENU_BORDER), MENU_WIDTH, iHeight);
	if (m_rMenu.top < MENU_BORDER)
		OffsetRect(&m_rMenu, 0, MENU_BORDER - m_rMenu.top);

	CallAction(m_acPanel, VTABLE_REDRAW);
}

// fSuggest is whether to suggest a design, if the slot is empty.
static void SelectDesign(int iDesign, bool fSuggest)
{
	WORKSHOP_DESIGN = iDesign;
	pfncLoadDesign((void*)WORKSHOP, iDesign, fSuggest);
	CallAction((void*)WORKSHOP, VTABLE_REDRAW);
}

static void DoMenuAction(int iAction, int iDesign)
{
	BYTE acState[WORKSHOP_STATE_SIZE];
	bool fSame = (WORKSHOP_DESIGN == iDesign);

	memcpy(acState, WORKSHOP_STATE, sizeof(acState));

	// The workshop's buttons are for the design shown there.
	if (!fSame)
		SelectDesign(iDesign, false);
	CallAction((void*)WORKSHOP, VTABLE_ACTION, iAction);

	CDesign* pDesign = &DESIGNS[iDesign];
	bool fActive = (pDesign->sFlags & DESIGN_ACTIVE) != 0;

	if (iAction == ACTION_RENAME)
	{
		// This only changed the name in the workshop, not in the design.
		if (WORKSHOP_DESIGN == iDesign && WORKSHOP_NAME[0] && fActive &&
			strncmp(WORKSHOP_NAME, pDesign->szName, sizeof(pDesign->szName) - 1))
		{
			strncpy_s(pDesign->szName, WORKSHOP_NAME, _TRUNCATE);
			pDesign->sFlags |= DESIGN_CUSTOM_NAME;
			pfncDesignChanged(iDesign);
		}
		if (fSame)
		{
			CallAction((void*)WORKSHOP, VTABLE_REDRAW);
			return;
		}
	}

	// Return to what was being edited before, if it's still there
	if (pfncIsVisible((void*)WORKSHOP) && (!fSame || fActive))
	{
		memcpy(WORKSHOP_STATE, acState, sizeof(acState));
		CallAction((void*)WORKSHOP, VTABLE_REDRAW);
	}
}

static void Click(int iItem)
{
	if (m_iSwitchFrom != ITEM_NONE && iItem != ITEM_OBSOLETE_BAR)
	{
		int iFrom = m_iSwitchFrom;

		// Obsolete designs can't be built.
		if (iItem < 0 || iItem == iFrom || IsObsolete(iItem))
			return;

		SetSwitchFrom(ITEM_NONE);
		OfferToSwitchProduction(WORKSHOP_FACTION, iFrom, iItem, true);
		UpdatePanel();
		return;
	}

	if (iItem == ITEM_OBSOLETE_BAR)
	{
		m_fShowObsolete = !m_fShowObsolete;
		m_iMinHeight = 0;
		UpdatePanel();
	}
	else if (iItem == ITEM_NEW)
	{
		int iSlot = FindFreeSlot();
		if (iSlot >= 0)
			SelectDesign(iSlot, true);
	}
	else if (iItem >= 0)
		SelectDesign(iItem, false);
}

static bool IsInputForPanel()
{
	return m_fPanel && ACTIVE_DIALOG == (void*)WORKSHOP && pfncIsVisible(m_acPanel);
}

static void ScrollTo(int iScroll)
{
	int iOld = m_iScroll;

	m_iScroll = iScroll;
	ClampScroll();
	if (m_iScroll != iOld)
		CallAction(m_acPanel, VTABLE_REDRAW);
}

bool DesignListMouse(UINT uiMsg, WPARAM wParam, POINT pt)
{
	m_ptMouse = pt;

	if (!IsInputForPanel())
	{
		m_fPressed = false;
		return false;
	}

	const RECT* pPanel = (const RECT*)(m_acPanel + WINDOW_RECT);
	bool fInside = PtInRect(pPanel, pt) != 0;
	POINT ptPanel = { pt.x - pPanel->left, pt.y - pPanel->top };
	int iItem = (fInside) ? ItemAt(ptPanel) : ITEM_NONE;

	switch (uiMsg)
	{
	case WM_MOUSEMOVE:
		if (m_fPressed && m_iPressed == ITEM_SCROLLBAR)
		{
			RECT rBar = ScrollBarRect();
			RECT rThumb = ScrollThumbRect();
			int iRange = (rBar.bottom - rBar.top) - (rThumb.bottom - rThumb.top);

			if (iRange > 0)
				ScrollTo((ptPanel.y - m_iScrollGrab - rBar.top) * MaxScroll() / iRange);
			return true;
		}
		// Something else may be being dragged over the panel.
		if (!m_fPressed && (wParam & (MK_LBUTTON | MK_RBUTTON)))
			return false;
		SetHover(iItem);
		return fInside || m_fPressed;

	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONDBLCLK:
		if (!fInside)
		{
			CloseMenu();
			SetSwitchFrom(ITEM_NONE);
			return false;
		}
		m_fPressed = true;
		m_iPressed = iItem;
		if (iItem == ITEM_SCROLLBAR)
		{
			RECT rThumb = ScrollThumbRect();
			m_iScrollGrab = PtInRect(&rThumb, ptPanel) ? ptPanel.y - rThumb.top : (rThumb.bottom - rThumb.top) / 2;
			DesignListMouse(WM_MOUSEMOVE, wParam, pt);
		}
		return true;

	case WM_LBUTTONUP:
	case WM_RBUTTONUP:
		if (!m_fPressed)
			return false;
		m_fPressed = false;

		if (IsMenuOpen())
		{
			int i = ITEM_MENU - iItem;
			bool fChosen = (iItem <= ITEM_MENU && iItem == m_iPressed);
			int iAction = (fChosen) ? m_astMenu[i].iAction : 0;

			CloseMenu();
			if (fChosen && iAction == ACTION_SWITCH)
				SetSwitchFrom(m_iMenuDesign);
			else if (fChosen)
				DoMenuAction(iAction, m_iMenuDesign);
		}
		else if (uiMsg == WM_RBUTTONUP && m_iSwitchFrom != ITEM_NONE)
			SetSwitchFrom(ITEM_NONE);
		else if (iItem == m_iPressed)
		{
			if (uiMsg == WM_LBUTTONUP)
				Click(iItem);
			else if (iItem >= 0)
				OpenMenu(iItem, ptPanel);
		}
		return true;
	}

	return fInside;
}

bool DesignListWheel(int iLines)
{
	if (!IsInputForPanel() || !PtInRect((const RECT*)(m_acPanel + WINDOW_RECT), m_ptMouse))
		return false;

	if (!IsMenuOpen() && !m_fPressed)
	{
		ScrollTo(m_iScroll + iLines * TILE_HEIGHT);
		DesignListMouse(WM_MOUSEMOVE, 0, m_ptMouse);
	}

	return true;
}

bool DesignListKey(UINT uiMsg, WPARAM wParam)
{
	if (!IsInputForPanel() || (!IsMenuOpen() && m_iSwitchFrom == ITEM_NONE))
		return false;

	if (uiMsg == WM_KEYDOWN && wParam == VK_ESCAPE)
	{
		CloseMenu();
		SetSwitchFrom(ITEM_NONE);
		return true;
	}

	return false;
}

void InstallDesignList(const int* pfUseDesignList)
{
	void** ppfncVtable = (void**)WORKSHOP_VTABLE;
	DWORD dwOldProtect;

	m_pfUseDesignList = pfUseDesignList;

	// Other mods may have changed this.
	if (ppfncVtable[VTABLE_SHOW] != (void*)_cx(0x004478E0, 0x0043D0C0) ||
		ppfncVtable[VTABLE_HIDE] != (void*)_cx(0x00447910, 0x0043D0F0) ||
		!VirtualProtect(ppfncVtable, 3 * sizeof(void*), PAGE_READWRITE, &dwOldProtect))
		return;

	m_pfncWorkshopShow = (THIS_INT_F)ppfncVtable[VTABLE_SHOW];
	m_pfncWorkshopHide = (THIS_F)ppfncVtable[VTABLE_HIDE];
	ppfncVtable[VTABLE_SHOW] = (void*)ShowWorkshop;
	ppfncVtable[VTABLE_HIDE] = (void*)HideWorkshop;
	VirtualProtect(ppfncVtable, 3 * sizeof(void*), dwOldProtect, &dwOldProtect);

	static const int aiCalls[] = {
#ifdef _SMAC
		0x00441D42, 0x0044267F, 0x004426AA, 0x00442BCA, 0x00442F6D,
		0x00443BBD, 0x00443BD0, 0x00443BF2, 0x00447D2D, 0x00449066
#else
		0x00437B17, 0x004384DB, 0x00438506, 0x00438AE4, 0x00438E6D,
		0x00439A9F, 0x00439AB2, 0x00439AD4, 0x0043D4FF, 0x0043E452
#endif
	};

	for (int i = 0; i < sizeof(aiCalls) / sizeof(aiCalls[0]); i++)
	{
		int* piOffset = (int*)(aiCalls[i] + 1);

		if (*(BYTE*)aiCalls[i] == 0xE8 && *piOffset == DRAW_STRIP - (aiCalls[i] + 5))
			*piOffset = (int)DrawStrip - (aiCalls[i] + 5);
	}
}

// vi:ts=4
