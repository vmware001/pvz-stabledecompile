#pragma once

// In-game, touch-friendly toolkit overlay drawn with ImGui.
//
// It edits the very same PvzToolkitBridgeV1 table ("PTKBRIDGE1") that the
// external Windows toolkit (pvztoolkit / PvZToolkit.exe) uses, but it does so
// in-process.  That means the panel also works on Android, where no external
// trainer process can be started.  The external toolkit keeps working
// unchanged on Windows, both can be used at the same time.
//
// Android layout (see ANDROID-PORT-UI-PERF.md):
//  * The game renders a fixed 800x600 logical canvas that SDL letterboxes onto
//    the device surface.  Ultra-wide phones therefore have wide black side
//    bars.  The overlay draws in *window pixels* (it temporarily disables
//    SDL's logical presentation for its own pass), docks the panel into the
//    right letterbox bar and keeps a fixed toggle button / live FPS readout in
//    the left bar.  The panel cannot be moved or resized.
//  * Font size is chosen from the window height in pixels (26-30 px at 1440p),
//    labels are arranged in two columns where they fit, and touch rows are
//    scaled with the font.
//  * When a device has no usable side bar (bar narrower than ~260 px) the
//    panel falls back to a fixed, non-movable overlay on the right edge.
//
// The panel is hidden by default.  The left-bar button toggles it (touch
// friendly); F8 also toggles it on keyboard builds.

#ifndef _HAS_TOOLKIT_OVERLAY
#define _HAS_TOOLKIT_OVERLAY 1
#endif

#if _HAS_TOOLKIT_OVERLAY

struct SDL_Renderer;
union SDL_Event;

namespace PvzToolkitOverlay
{
	// Builds the ImGui frame (NewFrame + widgets + Render).
	// Must be called exactly once per drawn frame, after the window/renderer
	// exist and the game finished building its own frame.
	void Frame();

	void Toggle();
	void SetVisible(bool theVisible);
	bool IsVisible();

	// True when the given point in the game's *logical* 800x600 canvas is over
	// the overlay's toggle button or its open panel.  The game's SDL event loop
	// uses this to swallow clicks that belong to the overlay (Android touch has
	// no separate mouse cursor, so ImGui's WantCaptureMouse lags one frame
	// behind and would let the click through into the game).
	bool WantsMouseAt(float theX, float theY);

	// Android event bridge: the game already converted the event into logical
	// canvas coordinates, the overlay maps it into window pixels and forwards it
	// to the ImGui SDL3 backend.
	void ProcessEvent(const SDL_Event* theEvent);

	// Android render bridge: the overlay is drawn in window pixels so it can
	// use the letterbox bars.  The game calls these around
	// ImGui_ImplSDLRenderer3_RenderDrawData(): the logical 800x600 presentation
	// is disabled for that single pass and restored afterwards so the game
	// keeps drawing into its letterboxed canvas.
	void BeginPixelRender(SDL_Renderer* theRenderer);
	void EndPixelRender(SDL_Renderer* theRenderer, int theLogicalWidth, int theLogicalHeight);
}

#endif // _HAS_TOOLKIT_OVERLAY
