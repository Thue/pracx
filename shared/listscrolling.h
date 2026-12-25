#pragma once

// Let the scroll bars in the base window be dragged. Must be called while SMAC's code is writable.
void InstallListScrollingFix();

// Whether a dialog, like the one to load a game, is open and gets all input.
bool IsDialogActive();

// Scroll the list of facilities in the base window, if the mouse is over it. Positive is down. Returns
// false if the mouse isn't over it, or it has nothing to scroll.
bool ScrollFacilities(int iLines);
