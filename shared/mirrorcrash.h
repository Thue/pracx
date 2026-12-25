#pragma once

// Fix a crash when showing the energy of a solar collector next to an echelon mirror before any base was
// opened. Must be called while SMAC's code is writable.
void InstallMirrorCrashFix();
