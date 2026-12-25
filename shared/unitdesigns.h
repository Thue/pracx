#pragma once

// SMAC's unit designs

#ifdef _SMAC
#define _cx(smac, smacx) ((smac))
#else
#define _cx(smac, smacx) ((smacx))
#endif

#define SLOTS					64

// The designs. The first 64 are built into the game, and then there are 64 for each faction.
#pragma pack(push, 1)
struct CDesign
{
	char szName[32];
	int iAbilities;
	BYTE cChassis;
	BYTE cWeapon;
	BYTE cArmour;
	BYTE cReactor;
	BYTE cCarry; // What the game compares after the reactor
	BYTE cCost;
	BYTE cPlan;
	BYTE cOrigin; // Which of the automatic designs it is
	BYTE cObsoleteFactions; // One bit for each faction
	BYTE field_2D[3];
	short sFlags;
	short sTech;
};
#pragma pack(pop)

#define DESIGNS					((CDesign*)_cx(0x009B01E8, 0x009AB868))
#define DESIGN_ACTIVE			1
#define DESIGN_CUSTOM_NAME		2
#define DESIGN_PROTOTYPED		4

#define WEAPON_ATTACK(iWeapon)	(*(signed char*)(_cx(0x009B6FB0, 0x0094AE68) + (iWeapon) * 16))
#define UNITS_IN_USE(iFaction, iDesign) \
	(*(BYTE*)(_cx(0x0095D9FC, 0x0096D238) + (iFaction) * _cx(0x20BC, 0x20CC) + (iDesign)))
#define UNITS_IN_PRODUCTION(iFaction, iDesign) \
	(*(BYTE*)(_cx(0x0095DBFC, 0x0096D438) + (iFaction) * _cx(0x20BC, 0x20CC) + (iDesign)))
