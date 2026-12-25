#pragma once

// Let *pfUpgradeDesigns decide if the player's unit designs are upgraded when they discover a new
// reactor. Can be changed at any time. Must be called while SMAC's code is writable.
void InstallReactorDesignSetting(const int* pfUpgradeDesigns);
