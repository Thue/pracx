#pragma once

// Show the unit designs in a panel next to the design workshop, instead of in the small strip below it.
// pfUseDesignList is whether to do so. Must be called while SMAC's code is writable.
void InstallDesignList(const int* pfUseDesignList);

// These must be called with SMAC's input, before SMAC sees it. They return true if it was for the panel.
// The point is in SMAC's coordinates. Positive lines are down.
bool DesignListMouse(UINT uiMsg, WPARAM wParam, POINT pt);
bool DesignListWheel(int iLines);
bool DesignListKey(UINT uiMsg, WPARAM wParam);
