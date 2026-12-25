// Replace a unit design by another one in the build queues of all bases.
//
// SMAC only does this together with upgrading all units, or by asking about it if "auto-prune obsolete
// units" is on and the new design is better in every way.
//
// The rules are the same as in SMAC. Its own question doesn't cost any minerals, so replacing a design is
// free if SMAC could have asked that. Otherwise, bases lose the same minerals as if the player changed their
// production by hand.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "unitdesigns.h"
#include "switchproduction.h"

#define MULTIPLAYER				(*(int*)_cx(0x00949308, 0x0093F660))
#define CURRENT_PLAYER			(*(int*)_cx(0x009430D4, 0x00939284))
#define HUMAN_FACTIONS			(*(BYTE*)_cx(0x00959FF0, 0x009A64E8))

#define BASE_COUNT				(*(int*)_cx(0x00959FD4, 0x009A64CC))
#define QUEUE_SIZE				10
#define ITEM_STOCKPILE_ENERGY	-69

#pragma pack(push, 1)
struct CBase
{
	short sTileX;
	short sTileY;
	BYTE cFaction;
	BYTE field_5[0x40 - 5];
	int iMinerals;
	int iStartItem; // What it was building at the start of the turn
	int field_48;
	int iQueueLength; // Not counting the current item
	int aiQueue[QUEUE_SIZE]; // Designs, or negative facilities. The first one is the current item.
	BYTE field_78[_cx(0x98, 0x9C) - 0x78];
	int iStartMinerals; // At the start of the turn, or after hurrying
	BYTE field_A0[_cx(0x130, 0x134) - _cx(0x98, 0x9C) - 4];
};
#pragma pack(pop)

#define BASES					((CBase*)_cx(0x0096F1B0, 0x0097D040))

#define DIFFICULTY(iFaction)	(*(int*)(_cx(0x0095D1B0, 0x0096C9E8) + (iFaction) * _cx(0x20BC, 0x20CC)))
#define RETOOL_PERCENT			(*(int*)_cx(0x009BA51C, 0x0094982C))
#define RETOOL_EXEMPTION		(*(int*)_cx(0x009BA520, 0x00949830))

#define DESIGN_WAS_KEPT			(0x8 | 0x200) // The player answered "no" to SMAC's question.
#define PLAN_DEFENSIVE			3

#define CHASSIS(iChassis)		((BYTE*)(_cx(0x009B7140, 0x0094A378) + (iChassis) * 0x90))
#define CHASSIS_SPEED			0
#define CHASSIS_TRIAD			1
#define CHASSIS_RANGE			2
#define ARMOUR_DEFENSE(iArmour)	(*(signed char*)(_cx(0x009B6F10, 0x0094F280) + (iArmour) * 16))
#define PSI_ENERGY(iFaction)	(*(int*)(_cx(0x0095D9D0, 0x0096D20C) + (iFaction) * _cx(0x20BC, 0x20CC)))
#define PSI_FACTOR				(*(int*)_cx(0x009BA498, 0x009497A8))
#define PSI_DIVISOR				(*(int*)_cx(0x009BA48C, 0x0094979C))
// Abilities that don't matter for whether a design is better
#define MINOR_ABILITIES			0x00042A03

// SMAC shows this dialog, but its text is replaced. It must exist and be short.
#define DIALOG_FILE				(*(char**)_cx(0x006AFF94, 0x00691B0C))
#define DIALOG_NAME				"DESIGNSTATS"

#define SAVE_DESIGN				_cx(0x00441E20, 0x00437BF0)
#define UPGRADE_UNITS			_cx(0x00504FE0, 0x004EFE80)
#define GET_TEXT_LINE			_cx(0x00616690, 0x005FD570)

// In the design workshop
#define WORKSHOP_FACTION(p)		(*(int*)((char*)(p) + 0x141F4))
#define WORKSHOP_DESIGN(p)		(*(int*)((char*)(p) + 0x141F8))

typedef int (__cdecl *TWO_INTS_F)(int, int);
typedef int (__cdecl *THREE_INTS_F)(int, int, int);
typedef int (__cdecl *FOUR_INTS_F)(int, int, int, int);
typedef int (__cdecl *DIALOG_F)(const char* pszFile, const char* pszName, int, const char* pszPicture, void* pfncCallback);
typedef int (__cdecl *SET_STRING_F)(int iVariable, const char* pszText, int iGender, int iPlural);
typedef void (__cdecl *DESIGN_STRENGTH_F)(char* pszAppendTo, int iDesign);
typedef char* (__cdecl *GET_TEXT_LINE_F)(void);
typedef int (__thiscall *SAVE_DESIGN_F)(void* pThis);

static const TWO_INTS_F pfncRetoolCategory = (TWO_INTS_F)_cx(0x004FA010, 0x004E4700);
static const THREE_INTS_F pfncCanBuild = (THREE_INTS_F)_cx(0x005D1EB0, 0x005BA910);
static const FOUR_INTS_F pfncRedrawTiles = (FOUR_INTS_F)_cx(0x00477740, 0x0046AEF0);
static const FOUR_INTS_F pfncAdjustPsi = (FOUR_INTS_F)_cx(0x00515E10, 0x00501500);
static const DIALOG_F pfncDialog = (DIALOG_F)_cx(0x00499B70, 0x0048C0A0);
static const SET_STRING_F pfncSetString = (SET_STRING_F)_cx(0x00633910, 0x00625EC0);
static const DESIGN_STRENGTH_F pfncAddStrength = (DESIGN_STRENGTH_F)_cx(0x005932D0, 0x0057D7D0);
static const GET_TEXT_LINE_F pfncGetTextLine = (GET_TEXT_LINE_F)GET_TEXT_LINE;
static const SAVE_DESIGN_F pfncSaveDesign = (SAVE_DESIGN_F)SAVE_DESIGN;
static const FOUR_INTS_F pfncUpgradeUnits = (FOUR_INTS_F)UPGRADE_UNITS;

// The rest of the text for the dialog that is being opened, or NULL to read SMAC's own
static const char* m_pszDialogText = NULL;

// Replaces the call that reads the next line of a dialog
static char* __cdecl GetDialogLine(void)
{
	static char szLine[256];
	size_t uiLength;

	if (!m_pszDialogText)
		return pfncGetTextLine();

	if (!*m_pszDialogText)
	{
		// The start of the next dialog in the file
		m_pszDialogText = NULL;
		strcpy_s(szLine, "#PRACXEND");
		return szLine;
	}

	uiLength = strcspn(m_pszDialogText, "\n");
	strncpy_s(szLine, m_pszDialogText, min(uiLength, sizeof(szLine) - 1));
	m_pszDialogText += uiLength;
	if (*m_pszDialogText)
		m_pszDialogText++;

	return szLine;
}

// Shows a dialog of SMAC's, with this text in the format of its script.txt. Returns which option was chosen.
static int ShowDialog(const char* pszText)
{
	m_pszDialogText = pszText;
	int iAnswer = pfncDialog(DIALOG_FILE, DIALOG_NAME, 0, "unit_sm.pcx", NULL);
	m_pszDialogText = NULL;

	return iAnswer;
}

// The same as in SMAC's question
static int Defense(int iArmour, int iFaction)
{
#ifndef _SMAC
	// Only the original game's technologies are used.
	if (!*(int*)0x009A6488 && iArmour > 9)
		return 1;
#endif
	if (ARMOUR_DEFENSE(iArmour) < 0)
		return pfncAdjustPsi(PSI_ENERGY(iFaction) * PSI_FACTOR / PSI_DIVISOR, iFaction, 0, 0);

	return ARMOUR_DEFENSE(iArmour);
}

// Whether SMAC would offer to replace a design by the new one for free
static bool IsSuccessor(int iFaction, int iOld, int iNew)
{
	const CDesign* pOld = &DESIGNS[iOld];
	const CDesign* pNew = &DESIGNS[iNew];
	int iOldAttack = WEAPON_ATTACK(pOld->cWeapon);
	int iNewAttack = WEAPON_ATTACK(pNew->cWeapon);
	int iOldDefense = ARMOUR_DEFENSE(pOld->cArmour);

	if (iNew >= SLOTS && !(pNew->sFlags & DESIGN_PROTOTYPED) &&
		(iOld < SLOTS || (pOld->sFlags & DESIGN_PROTOTYPED)))
		return false;

	if ((iOldAttack > 0) ? iOldAttack > iNewAttack : pOld->cWeapon != pNew->cWeapon)
		return false;
	if ((iOldDefense > 0) ? Defense(pOld->cArmour, iFaction) > Defense(pNew->cArmour, iFaction) :
		pOld->cArmour != pNew->cArmour)
		return false;

	// Don't replace units that are for attack by units for defense, or the other way around.
	if (pOld->cPlan != PLAN_DEFENSIVE && ((iOldAttack > 1) != (iNewAttack > 1) ||
		(iOldDefense > 1) != (ARMOUR_DEFENSE(pNew->cArmour) > 1)))
		return false;

	if (pOld->cPlan != pNew->cPlan || pOld->cReactor > pNew->cReactor || pOld->cCarry > pNew->cCarry)
		return false;

	const BYTE* pcOldChassis = CHASSIS(pOld->cChassis);
	const BYTE* pcNewChassis = CHASSIS(pNew->cChassis);
	if (pcOldChassis[CHASSIS_RANGE] != pcNewChassis[CHASSIS_RANGE] ||
		pcOldChassis[CHASSIS_TRIAD] != pcNewChassis[CHASSIS_TRIAD] ||
		pcOldChassis[CHASSIS_SPEED] > pcNewChassis[CHASSIS_SPEED])
		return false;

	if ((pOld->iAbilities ^ pNew->iAbilities) & ~MINOR_ABILITIES)
		return false;
	if (pOld->cReactor == pNew->cReactor)
	{
		if ((pOld->iAbilities & pNew->iAbilities) != pOld->iAbilities)
			return false;
		// The built-in designs are only replaced by more expensive ones if those have a better reactor.
		if (iOld < SLOTS && pOld->cCost < pNew->cCost)
			return false;
		if ((iOld < SLOTS || iNew < SLOTS) && pOld->cWeapon == pNew->cWeapon &&
			pOld->cArmour == pNew->cArmour && pOld->cChassis == pNew->cChassis)
			return false;
	}

	return true;
}

// The minerals that a base keeps when it builds something else. This is what SMAC does when the player
// changes the production in the base window.
static int MineralsAfterRetooling(int iBase, int iNew)
{
	const CBase* pBase = &BASES[iBase];
	int iStart = pBase->iStartMinerals;

	if (!iStart)
		return pBase->iMinerals;

	int iStartCategory = pfncRetoolCategory(pBase->iStartItem, iBase);

	if (iStartCategory == pfncRetoolCategory(iNew, iBase) || DIFFICULTY(pBase->cFaction) <= 1 ||
		!RETOOL_PERCENT || iStart <= RETOOL_EXEMPTION || pBase->iStartItem == ITEM_STOCKPILE_ENERGY)
		return iStart;

	// It was already retooled in this turn.
	if (iStartCategory != pfncRetoolCategory(pBase->aiQueue[0], iBase))
		return pBase->iMinerals;

	return RETOOL_EXEMPTION + (iStart - RETOOL_EXEMPTION) * (100 - RETOOL_PERCENT) / 100;
}

static int MineralsAfterSwitch(int iBase, int iNew, bool fFree)
{
	int iMinerals = MineralsAfterRetooling(iBase, iNew);

	return (fFree) ? max(iMinerals, BASES[iBase].iMinerals) : iMinerals;
}

static bool IsInQueue(int iBase, int iDesign)
{
	for (int i = 0; i < QUEUE_SIZE && i <= BASES[iBase].iQueueLength; i++)
		if (BASES[iBase].aiQueue[i] == iDesign)
			return true;

	return false;
}

bool CanSwitchProduction(int iFaction, int iDesign)
{
	if (MULTIPLAYER || iFaction != CURRENT_PLAYER || !(HUMAN_FACTIONS & (1 << iFaction)))
		return false;

	for (int i = 0; i < BASE_COUNT; i++)
		if (BASES[i].cFaction == iFaction && IsInQueue(i, iDesign))
			return true;

	return false;
}

// The minerals that a base would lose, or 0 if it only builds iOld later
static int LostMinerals(int iBase, int iOld, int iNew, bool fFree)
{
	const CBase* pBase = &BASES[iBase];

	return (pBase->aiQueue[0] == iOld) ? max(pBase->iMinerals - MineralsAfterSwitch(iBase, iNew, fFree), 0) : 0;
}

static void SwitchBase(int iBase, int iOld, int iNew, bool fFree)
{
	CBase* pBase = &BASES[iBase];

	if (pBase->aiQueue[0] == iOld)
		pBase->iMinerals = MineralsAfterSwitch(iBase, iNew, fFree);

	for (int i = 0; i < QUEUE_SIZE && i <= pBase->iQueueLength; i++)
	{
		if (pBase->aiQueue[i] != iOld)
			continue;

		pBase->aiQueue[i] = iNew;
		if (UNITS_IN_PRODUCTION(pBase->cFaction, iOld))
			UNITS_IN_PRODUCTION(pBase->cFaction, iOld)--;
		UNITS_IN_PRODUCTION(pBase->cFaction, iNew)++;
	}

	pfncRedrawTiles(pBase->sTileX, pBase->sTileY, 2, 2);
}

static void SetDesignName(int iVariable, int iDesign)
{
	char szText[256];

	sprintf_s(szText, "%.32s (", DESIGNS[iDesign].szName);
	pfncAddStrength(szText, iDesign);
	strcat_s(szText, ")");
	pfncSetString(iVariable, szText, -1, -1);
}

void OfferToSwitchProduction(int iFaction, int iOld, int iNew, bool fTellIfImpossible)
{
	int iBases = 0;
	int iImpossible = 0;
	int iLosing = 0;
	int iLost = 0;

	if (iOld == iNew || !CanSwitchProduction(iFaction, iOld))
		return;

	bool fFree = IsSuccessor(iFaction, iOld, iNew);

	for (int i = 0; i < BASE_COUNT; i++)
	{
		if (BASES[i].cFaction != iFaction || !IsInQueue(i, iOld))
			continue;
		if (!pfncCanBuild(iNew, iFaction, i))
		{
			iImpossible++;
			continue;
		}

		int iBaseLoses = LostMinerals(i, iOld, iNew, fFree);
		iBases++;
		iLost += iBaseLoses;
		if (iBaseLoses)
			iLosing++;
	}

	SetDesignName(0, iOld);
	SetDesignName(1, iNew);

	char szText[1024];
	strcpy_s(szText, "#xs 440\n#caption Production Chief\n");
	size_t uiHeader = strlen(szText);
	char* pszText = szText + uiHeader;
	size_t uiSize = sizeof(szText) - uiHeader;

	if (!iBases)
	{
		if (fTellIfImpossible)
		{
			sprintf_s(pszText, uiSize, "None of the bases that have {$UNITTYPE0} in their build\n"
				"queue can build {$UNITTYPE1}.\n");
			ShowDialog(szText);
		}
		return;
	}

	char szLoss[160] = "No minerals would be lost.";
	char szImpossible[80] = "";
	char szPartly[80] = "";

	if (iLost)
	{
		sprintf_s(szLoss, "Retooling in mid-course would lose {%d mineral%s} in %d base%s.", iLost, (iLost == 1) ? "" : "s",
			iLosing, (iLosing == 1) ? "" : "s");
		if (iBases > iLosing)
			sprintf_s(szPartly, "Yes, but only in the %d base%s that would lose nothing.\n", iBases - iLosing,
				(iBases - iLosing == 1) ? "" : "s");
	}
	if (iImpossible)
		sprintf_s(szImpossible, "%d other base%s can't build it.\n", iImpossible, (iImpossible == 1) ? "" : "s");

	sprintf_s(pszText, uiSize, "%d base%s {$UNITTYPE0} in the build queue.\n"
		"Shall we build {$UNITTYPE1} instead?\n"
		"%s\n%s"
		"\n"
		"No, don't change production.\n"
		"Yes, switch production.\n"
		"%s",
		iBases, (iBases == 1) ? " has" : "s have", szLoss, szImpossible, szPartly);

	int iAnswer = ShowDialog(szText);
	if (iAnswer != 1 && iAnswer != 2)
		return;

	for (int i = 0; i < BASE_COUNT; i++)
		if (BASES[i].cFaction == iFaction && IsInQueue(i, iOld) && pfncCanBuild(iNew, iFaction, i) &&
			(iAnswer == 1 || !LostMinerals(i, iOld, iNew, fFree)))
			SwitchBase(i, iOld, iNew, fFree);
}

// Replaces the calls that save the design shown in the workshop. If it was changed, it's now a new design in
// another slot. Returns whether it was saved.
static int __fastcall SaveDesign(void* pThis, void*)
{
	int iOld = WORKSHOP_DESIGN(pThis);
	short sOldFlags = DESIGNS[iOld].sFlags;
	int fSaved = pfncSaveDesign(pThis);
	int iNew = WORKSHOP_DESIGN(pThis);

	// SMAC may just have asked the same.
	bool fAsked = ((DESIGNS[iOld].sFlags & ~sOldFlags) & DESIGN_WAS_KEPT) != 0;

	if (fSaved && iNew != iOld && (sOldFlags & DESIGN_ACTIVE) && (DESIGNS[iOld].sFlags & DESIGN_ACTIVE) && !fAsked)
		OfferToSwitchProduction(WORKSHOP_FACTION(pThis), iOld, iNew, false);

	return fSaved;
}

// Replaces the calls to upgrade all units of a design, which also change the production. Returns 0 if the
// player didn't want to or didn't have enough energy.
static int __cdecl UpgradeUnits(int iFaction, int iNew, int iOld, int fAutomatic)
{
	int fUpgraded = pfncUpgradeUnits(iFaction, iNew, iOld, fAutomatic);

	if (!fUpgraded)
		OfferToSwitchProduction(iFaction, iOld, iNew, false);

	return fUpgraded;
}

static void ReplaceCall(int iAddress, int iOldFunction, void* pfncNew)
{
	int* piOffset = (int*)(iAddress + 1);

	// Other mods may have changed the code.
	if (*(BYTE*)iAddress == 0xE8 && *piOffset == iOldFunction - (iAddress + 5))
		*piOffset = (int)pfncNew - (iAddress + 5);
}

void InstallProductionSwitching()
{
	ReplaceCall(_cx(0x0061B0BE, 0x00601D05), GET_TEXT_LINE, (void*)GetDialogLine);

	ReplaceCall(_cx(0x004426E4, 0x0043853F), SAVE_DESIGN, (void*)SaveDesign);
	ReplaceCall(_cx(0x00442709, 0x00438563), SAVE_DESIGN, (void*)SaveDesign);
	ReplaceCall(_cx(0x00442786, 0x004385E4), SAVE_DESIGN, (void*)SaveDesign);

	// In the workshop, and in the list of designs
	ReplaceCall(_cx(0x00442EF3, 0x00438DEF), UPGRADE_UNITS, (void*)UpgradeUnits);
	ReplaceCall(_cx(0x0059B487, 0x005843F5), UPGRADE_UNITS, (void*)UpgradeUnits);
}

// vi:ts=4
