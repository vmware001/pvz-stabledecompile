// Silent SDL3_ttf replacement for the Android M1 build.
//
// Linking the real SDL3_ttf pulls in freetype -> libpng16, whose symbols
// collide with the *vendored* libpng 1.0.5 that ImageLib.cpp is written
// against (it touches png_struct internals such as io_ptr/jmpbuf, so the
// vendored library cannot be replaced by libpng16 during M1).
//
// SDL3_ttf is only used for the debug overlay fonts (Board::mDebugFont,
// SexyAppBase's FPS font) and LawnApp's TTF_Init(), so M1 ships these no-ops:
// debug text is simply not drawn.  M3.5 replaces this with a real font stack.
#include <SDL3_ttf/SDL_ttf.h>

extern "C" {

bool TTF_Init(void)
{
    return false;
}

void TTF_Quit(void)
{
}

TTF_Font* TTF_OpenFont(const char*, float)
{
    return nullptr;
}

TTF_Font* TTF_OpenFontIO(SDL_IOStream*, bool, float)
{
    return nullptr;
}

void TTF_CloseFont(TTF_Font*)
{
}

void TTF_SetFontStyle(TTF_Font*, TTF_FontStyleFlags)
{
}

TTF_FontStyleFlags TTF_GetFontStyle(const TTF_Font*)
{
    return TTF_STYLE_NORMAL;
}

void TTF_SetFontHinting(TTF_Font*, TTF_HintingFlags)
{
}

void TTF_SetFontKerning(TTF_Font*, bool)
{
}

int TTF_GetFontHeight(const TTF_Font*)
{
    return 0;
}

int TTF_GetFontAscent(const TTF_Font*)
{
    return 0;
}

int TTF_GetFontDescent(const TTF_Font*)
{
    return 0;
}

int TTF_GetFontLineSkip(const TTF_Font*)
{
    return 0;
}

SDL_Surface* TTF_GetGlyphImageForIndex(TTF_Font*, Uint32, TTF_ImageType*)
{
    return nullptr;
}

bool TTF_GetGlyphKerning(TTF_Font*, Uint32, Uint32, int* theKerning)
{
    if (theKerning != nullptr)
    {
        *theKerning = 0;
    }
    return false;
}

SDL_Surface* TTF_RenderGlyph_Blended(TTF_Font*, Uint32, SDL_Color)
{
    return nullptr;
}

} // extern "C"
