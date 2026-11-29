#pragma once

// In-game, touch-friendly toolkit overlay drawn with ImGui.
//
// It edits the very same PvzToolkitBridgeV1 table ("PTKBRIDGE1") that the
// external Windows toolkit (pvztoolkit / PvZToolkit.exe) uses, but it does so
// in-process.  That means the panel also works on Android, where no external
// trainer process can be started.  The external toolkit keeps working
// unchanged on Windows, both can be used at the same time.
//
// Android layout (see ANDROID-PORT-PANEL2.md):
//  * The game keeps its 800x600 logical canvas, but the canvas is scaled
//    manually (SDL render viewport + render scale) and pinned to the RIGHT
//    edge of the window, flush right.  All the unused space therefore forms
//    one black bar on the LEFT, which the panel occupies (no dragging).
//  * The overlay draws in *window pixels* during its own pass: it restores a
//    full-window viewport, paints the bars opaque black, draws ImGui, then
//    re-applies the game viewport.
//  * Font size comes from the window height in device pixels (about 37 px on
//    a 1380p phone, 39 px at 1440p; capped while the left bar is narrow so the
//    layout stays usable).  Touch rows are 80-110 px tall.
//  * The content area scrolls: finger drag, scrollbar, and dedicated up/down
//    buttons in the panel header (a fallback for devices where drags are
//    unreliable).
//  * When the left bar is too narrow (< ~260 px) the panel falls back to a
//    fixed, non-movable overlay on the left edge, over the game.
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

	// Android render bridge: installs the game's 800x600 render viewport/scale
	// (game canvas pinned to the right edge, top/bottom bars centred).  Called
	// before the game draws and before events are converted, so SDL's
	// window->logical conversion stays correct and the leftover space on the
	// left is completely free for the overlay.
	void ApplyGameViewport(SDL_Renderer* theRenderer, int theLogicalWidth, int theLogicalHeight);

	// Called around ImGui_ImplSDLRenderer3_RenderDrawData(): the overlay needs a
	// full-window viewport (it draws in device pixels for the whole surface).
	void BeginPixelRender(SDL_Renderer* theRenderer);
	void EndPixelRender(SDL_Renderer* theRenderer, int theLogicalWidth, int theLogicalHeight);
}

#endif // _HAS_TOOLKIT_OVERLAY
