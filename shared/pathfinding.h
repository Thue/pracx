#pragma once

// Fixes for SMAC's own goto pathfinding. Must be called while SMAC's code is writable.
//
// fFixSearch:     fix two bugs that make units loop, or leave in the wrong direction.
// iKeepMoving:    steps in one go before the game asks "Keep moving?" (the original is 32).
// fStopGotoLoops: cancel a goto order that keeps returning to the same tile.
void InstallPathfindingFixes(bool fFixSearch, int iKeepMoving, bool fStopGotoLoops);
