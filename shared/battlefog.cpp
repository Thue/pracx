// Don't show battles between other factions inside the fog of war.
//
// SMAC shows such a battle if the player has seen either unit. That's stored per unit, and only
// cleared when the unit moves. So once the player has seen a fungal tower, which never moves, every
// later attack on it was shown, however far away. Also require that the unit is in view now, by the
// same rules that SMAC uses to draw the fog.
//
// Only for smaX: smaC doesn't have fungal towers.

#include <windows.h>
#include "battlefog.h"

#ifdef _SMAC

void InstallBattleFogFix(){}

#else

#define UNITS_ADDRESS		0x00952828
#define UNIT_SIZE			0x34
#define BASES_ADDRESS		0x0097D040
#define BASE_SIZE			0x134
#define UNITTYPES_ADDRESS	0x009AB868
#define UNITTYPE_SIZE		0x34
#define CHASSIS_TRIAD		0x0094A379
#define CHASSIS_SIZE		0x90
#define TREATIES_ADDRESS	0x0096C9F8
#define TILE_SIZE			0x2C

#define TILE_HAS_BASE		1
#define TILE_HAS_UNIT		2
#define TREATY_PACT			1
#define ABILITY_DEEP_RADAR	2
#define FACILITY_SURVEY_POD	41
#define TRIAD_SEA			1
#define TRIAD_AIR			2

// Tiles by distance: [0] is the tile itself, [1..8] its neighbours, [9..24] the next ring.
#define NEAR_TILES			9
#define RADAR_TILES			25
#define SURVEY_POD_TILES	81
#define SURVEY_POD_RANGE2	25

static const int* const m_piNearX = (int*)0x0066EFBC;
static const int* const m_piNearY = (int*)0x0066F440;

static int* const m_piPlayer = (int*)0x00939284;
static int* const m_piMapWidth = (int*)0x00949870;
static int* const m_piMapHeight = (int*)0x00949874;
static int* const m_piMapHalfWidth = (int*)0x0068FAF0;
static BYTE* const m_pbMapFlat = (BYTE*)0x0094988C;
static BYTE** const m_ppTiles = (BYTE**)0x0094A30C;
static int* const m_pfExpansion = (int*)0x009A6488;

typedef int(__cdecl *AT_TILE_F)(int iTileX, int iTileY);
typedef int(__cdecl *UNITTYPE_HAS_ABILITY_F)(int iUnitType, int iAbility);
static const AT_TILE_F m_pfncBaseAt = (AT_TILE_F)0x004E3A50;
static const AT_TILE_F m_pfncUnitAt = (AT_TILE_F)0x005BFE90;
static const AT_TILE_F m_pfncSensorAt = (AT_TILE_F)0x005BF010;
static const UNITTYPE_HAS_ABILITY_F m_pfncHasAbility = (UNITTYPE_HAS_ABILITY_F)0x005BF1F0;

static BYTE* Unit(int i){ return (BYTE*)UNITS_ADDRESS + i * UNIT_SIZE; }
static int UnitOwner(int i){ return Unit(i)[0x0E]; }
static int UnitNext(int i){ return *(short*)(Unit(i) + 0x30); }
static int UnitPrevious(int i){ return *(short*)(Unit(i) + 0x32); }

static BYTE* TileAt(int x, int y)
{
	return *m_ppTiles + (y * *m_piMapHalfWidth + (x >> 1)) * TILE_SIZE;
}

static bool IsOcean(const BYTE* pTile){ return (pTile[0] & 0xE0) < 0x60; }

// The faction with a unit or base on the tile, or -1.
static int Occupant(const BYTE* pTile, int iMask)
{
	int iOwner = pTile[2] & 0xF;

	return ((pTile[8] & iMask) && iOwner < 8) ? iOwner : -1;
}

static bool HasPact(int iFaction1, int iFaction2)
{
	return !!(*(BYTE*)(TREATIES_ADDRESS + (iFaction1 * 2099 + iFaction2) * 4) & TREATY_PACT);
}

// Does the player have a unit on the tile? If fRadar, only count units with deep radar that match
// the terrain that is being looked at.
static bool HasPlayerUnit(int x, int y, bool fRadar, bool fOcean)
{
	int iUnit = m_pfncUnitAt(x, y);

	while (iUnit >= 0 && UnitPrevious(iUnit) >= 0)
		iUnit = UnitPrevious(iUnit);

	for (; iUnit >= 0; iUnit = UnitNext(iUnit))
	{
		if (UnitOwner(iUnit) != *m_piPlayer)
			continue;
		if (!fRadar)
			return true;

		int iType = *(short*)(Unit(iUnit) + 0x0A);
		if (m_pfncHasAbility(iType, ABILITY_DEEP_RADAR))
		{
			int iChassis = *(BYTE*)(UNITTYPES_ADDRESS + iType * UNITTYPE_SIZE + 0x24);
			int iTriad = *(BYTE*)(CHASSIS_TRIAD + iChassis * CHASSIS_SIZE);
			if (iTriad == TRIAD_AIR || (iTriad == TRIAD_SEA) == fOcean)
				return true;
		}
	}

	return false;
}

// Is the tile outside the fog of war? The same rules as when SMAC draws the map (at 0x4636B8).
static bool IsInView(int iTileX, int iTileY)
{
	const int iPlayer = *m_piPlayer;
	const bool fOcean = IsOcean(TileAt(iTileX, iTileY));

	for (int i = 0; i < SURVEY_POD_TILES; i++)
	{
		int x = iTileX + m_piNearX[i];
		int y = iTileY + m_piNearY[i];

		if (!(*m_pbMapFlat & 1))
		{
			if (x < 0)
				x += *m_piMapWidth;
			else if (x >= *m_piMapWidth)
				x -= *m_piMapWidth;
		}
		if (x < 0 || x >= *m_piMapWidth || y < 0 || y >= *m_piMapHeight)
			continue;

		const BYTE* pTile = TileAt(x, y);

		if (i < NEAR_TILES)
		{
			int iOwner = Occupant(pTile, TILE_HAS_BASE | TILE_HAS_UNIT);
			if (iOwner == iPlayer)
				return true;
			if (iOwner >= 0 && HasPact(iPlayer, iOwner) && HasPlayerUnit(x, y, false, false))
				return true;
		}

		if (i < RADAR_TILES)
		{
			if (Occupant(pTile, TILE_HAS_BASE) == iPlayer)
				return true;
			if ((signed char)pTile[7] == iPlayer && m_pfncSensorAt(x, y))
				return true;

			int iOwner = Occupant(pTile, TILE_HAS_UNIT);
			if (iOwner >= 0 && (iOwner == iPlayer || HasPact(iOwner, iPlayer)) &&
				HasPlayerUnit(x, y, true, fOcean))
				return true;
		}

		if (*m_pfExpansion && Occupant(pTile, TILE_HAS_BASE) == iPlayer)
		{
			// Convert from SMAC's diagonal coordinates.
			int a = (m_piNearX[i] + m_piNearY[i]) >> 1;
			int b = (m_piNearY[i] - m_piNearX[i]) >> 1;
			int iBase = m_pfncBaseAt(x, y);

			if (a * a + b * b < SURVEY_POD_RANGE2 && iBase >= 0 &&
				*(BYTE*)(BASES_ADDRESS + iBase * BASE_SIZE + 0x8C + FACILITY_SURVEY_POD / 8) &
					(1 << FACILITY_SURVEY_POD % 8))
				return true;
		}
	}

	return false;
}

// The same check as SMAC's, plus IsInView. The flags hide the player's own units from themselves.
static bool IsUnitInView(int iUnitOffset)
{
	const BYTE* pUnit = (BYTE*)UNITS_ADDRESS + iUnitOffset;
	bool fSeen = (pUnit[0x27] & (1 << *m_piPlayer)) ||
		(pUnit[0x0E] == *m_piPlayer && (*(WORD*)(pUnit + 8) & 0x440) != 0x440);
	int x = *(short*)pUnit;
	int y = *(short*)(pUnit + 2);

	return fSeen && x >= 0 && x < *m_piMapWidth && y >= 0 && y < *m_piMapHeight && IsInView(x, y);
}

// Should this battle be shown? Gets the stack frame of SMAC's battle function, and is only called if
// the player's preferences are to show the moves of the attacker. Battles that involve the player
// are always shown.
static int __stdcall IsBattleVisible(const BYTE* pFrame)
{
	const int fSeen = *(int*)(pFrame - 0x78);
	const int iAttackerOffset = *(int*)(pFrame - 0x04);
	const int iDefenderOffset = *(int*)(pFrame - 0x08);

	return fSeen && (IsUnitInView(iAttackerOffset) || IsUnitInView(iDefenderOffset));
}

void InstallBattleFogFix()
{
	// mov eax, fSeen; mov ecx, fShow; or ecx, eax; mov fShow, ecx
	static const BYTE abOld[] = { 0x8B, 0x45, 0x88, 0x8B, 0x4D, 0x1C, 0x0B, 0xC8, 0x89, 0x4D, 0x1C };
	// push ebp; call IsBattleVisible; or fShow, eax; nop; nop
	BYTE abNew[] = { 0x55, 0xE8, 0, 0, 0, 0, 0x09, 0x45, 0x1C, 0x90, 0x90 };
	const int iAddress = 0x0050849D;

	*(int*)(abNew + 2) = (int)IsBattleVisible - (iAddress + 6);

	// Other mods may have changed the code.
	if (!memcmp((void*)iAddress, abOld, sizeof(abOld)))
		memcpy((void*)iAddress, abNew, sizeof(abNew));
}

#endif

// vi:ts=4
