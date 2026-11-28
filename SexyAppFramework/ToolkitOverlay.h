#pragma once

// In-game, touch-friendly toolkit overlay drawn with ImGui.
//
// It edits the very same PvzToolkitBridgeV1 table ("PTKBRIDGE1") that the
// external Windows toolkit (pvztoolkit / PvZToolkit.exe) uses, but it does so
// in-process.  That means the panel also works on Android, where no external
// trainer process can be started.  The external toolkit keeps working
// unchanged on Windows, both can be used at the same time.
//
// The panel is hidden by default.  A small "TOOL" button in the bottom-left
// corner toggles it (touch friendly); F8 also toggles it on keyboard builds.

#ifndef _HAS_TOOLKIT_OVERLAY
#define _HAS_TOOLKIT_OVERLAY 1
#endif

#if _HAS_TOOLKIT_OVERLAY

namespace PvzToolkitOverlay
{
	// Builds the ImGui frame (NewFrame + widgets + Render).
	// Must be called exactly once per drawn frame, after the window/renderer
	// exist and the game finished building its own frame.
	void Frame();

	void Toggle();
	void SetVisible(bool theVisible);
	bool IsVisible();

	// True when the given game-logical point is over the overlay's toggle button
	// or its open panel.  The game's SDL event loop uses this to swallow clicks
	// that belong to the overlay (Android touch has no separate mouse cursor, so
	// ImGui's WantCaptureMouse lags one frame behind and would let the click
	// through into the game).
	bool WantsMouseAt(float theX, float theY);
}

#endif // _HAS_TOOLKIT_OVERLAY
