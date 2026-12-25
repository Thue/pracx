#pragma once

// Whether the design is in the build queue of any of the faction's bases, and can be replaced there.
// Always false in network games, where all computers must have the same queues.
bool CanSwitchProduction(int iFaction, int iDesign);

// Ask the player whether their bases should build iNew instead of iOld, and if so do it. The question says
// how many minerals would be lost. fTellIfImpossible is whether to say so if none of the bases can build
// iNew, instead of doing nothing.
void OfferToSwitchProduction(int iFaction, int iOld, int iNew, bool fTellIfImpossible);

// Also offer this when a changed design is saved in the design workshop, and when the player doesn't
// upgrade the units of a design. Must be called while SMAC's code is writable.
void InstallProductionSwitching();
