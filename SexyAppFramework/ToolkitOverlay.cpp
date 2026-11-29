// In-game toolkit overlay (ImGui), see ToolkitOverlay.h.
//
// Design notes:
//  * It reuses the existing PvzToolkitBridgeV1 ("PTKBRIDGE1") table that the
//    external Windows toolkit already talks to: flags are set directly and all
//    the "one shot" actions go through the bridge command queue, so the
//    behaviour is identical to the PC toolkit and the bridge layout is not
//    changed at all.
//  * No Windows-only API is used here; the only dependency is SDL3 + ImGui,
//    which are already initialised by LawnApp::MakeWindow() for the particle
//    editor.  The Android port reuses this exact file.
//  * Android draws in *window pixels*, not in the game's 800x600 logical
//    canvas: the game uses SDL_RenderSetLogicalSize-style letterboxing
//    (SDL_SetRenderLogicalPresentation(800x600, LETTERBOX)), which leaves wide
//    black bars on the left/right of an ultra-wide phone screen.  The panel is
//    docked into the right bar, a toggle button and a live FPS readout live in
//    the left bar, and nothing can be dragged.  See ANDROID-PORT-UI-PERF.md.
//  * The panel UI is Simplified Chinese.  The text is embedded as UTF-8
//    literals and the CJK glyphs come from a *system* font (Noto Sans/Serif CJK
//    SC on Android, Microsoft YaHei on Windows): no font has to be shipped with
//    the APK or the installer.  See InitializeFonts().

#include "ToolkitOverlay.h"

#if _HAS_TOOLKIT_OVERLAY

#include "../LawnApp.h"
#include "../GameConstants.h"
#include "../Lawn/Board.h"
#include "../Lawn/Challenge.h"
#include "../Lawn/Plant.h"
#include "../Lawn/Zombie.h"
#include "../Lawn/System/Music.h"

#ifdef __ANDROID__
#include "platform/android/AndroidDebug.h"
#endif

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
	// ------------------------------------------------------------------
	// small helpers
	// ------------------------------------------------------------------

	Board* GetBoard()
	{
		return gLawnApp != nullptr ? gLawnApp->mBoard : nullptr;
	}

	bool IsIZE()
	{
		return gLawnApp != nullptr && gLawnApp->IsIZombieLevel();
	}

	bool IsEndlessIZE()
	{
		return gLawnApp != nullptr && LawnApp::IsEndlessIZombie(gLawnApp->mGameMode);
	}

	bool CheatOn(unsigned int theBit)
	{
		return (gPvzToolkitBridge.flags & theBit) != 0;
	}

	void CheatSet(unsigned int theBit, bool theOn)
	{
		if (theOn)
			gPvzToolkitBridge.flags |= theBit;
		else
			gPvzToolkitBridge.flags &= ~theBit;
	}

	void PushToolkitCommand(int theCode, int theA, int theB, int theC, int theD)
	{
		// Same ring buffer the external toolkit uses (game executes one per frame).
		if ((unsigned int)(gPvzToolkitBridge.cmdHead - gPvzToolkitBridge.cmdTail) >= 64)
			return;

		unsigned int aIndex = gPvzToolkitBridge.cmdHead & 63;
		gPvzToolkitBridge.cmdCode[aIndex] = theCode;
		gPvzToolkitBridge.cmdA[aIndex] = theA;
		gPvzToolkitBridge.cmdB[aIndex] = theB;
		gPvzToolkitBridge.cmdC[aIndex] = theC;
		gPvzToolkitBridge.cmdD[aIndex] = theD;
		gPvzToolkitBridge.cmdHead++;
	}

	// ------------------------------------------------------------------
	// Chinese display names (same wording as the external PC toolkit).
	// Indexed by SeedType / ZombieType; unknown entries fall back to the
	// English names from the game definitions so a future game version cannot
	// break the panel.
	// ------------------------------------------------------------------

	const char* const sPlantNamesZh[] = {
		"豌豆射手", "向日葵", "樱桃炸弹", "坚果", "土豆雷", "寒冰射手", "大嘴花", "双发射手",
		"小喷菇", "阳光菇", "大喷菇", "墓碑吞噬者", "魅惑菇", "胆小菇", "寒冰菇", "毁灭菇",
		"睡莲", "倭瓜", "三线射手", "缠绕海草", "火爆辣椒", "地刺", "火炬树桩", "高坚果",
		"海蘑菇", "路灯花", "仙人掌", "三叶草", "裂荚射手", "杨桃", "南瓜头", "磁力菇",
		"卷心菜投手", "花盆", "玉米投手", "咖啡豆", "大蒜", "叶子保护伞", "金盏花", "西瓜投手",
		"机枪射手", "双子向日葵", "忧郁蘑菇", "香蒲", "冰瓜", "吸金磁", "地刺王", "玉米加农炮",
	};

	const char* const sZombieNamesZh[] = {
		"普僵", "旗帜", "路障", "撑杆", "铁桶", "读报", "铁门", "橄榄", "舞王", "伴舞",
		"鸭子", "潜水", "冰车", "雪橇", "海豚", "小丑", "气球", "矿工", "跳跳", "雪人",
		"蹦极", "扶梯", "投篮", "白眼", "小鬼", "僵王", "豌豆", "坚果", "辣椒", "机枪",
		"倭瓜", "高墙", "红眼",
	};

	// IZE "plant numbered card" list: seed N spawns zombie N, show the full name.
	const char* const sIZZombieNamesZh[] = {
		"普通僵尸", "旗帜僵尸", "路障僵尸", "撑杆僵尸", "铁桶僵尸",
		"读报僵尸", "铁门僵尸", "橄榄球僵尸", "舞王僵尸", "伴舞僵尸",
		"鸭子救生圈僵尸", "潜水僵尸", "冰车", "雪橇僵尸小队", "海豚骑士僵尸",
		"小丑僵尸", "气球僵尸", "矿工僵尸", "跳跳僵尸", "雪人僵尸",
		"蹦极僵尸", "扶梯僵尸", "投篮僵尸", "巨人僵尸", "小鬼僵尸",
		"僵王博士", "豌豆射手僵尸", "坚果墙僵尸", "火爆辣椒僵尸", "机枪豌豆僵尸",
		"窝瓜僵尸", "高坚果僵尸", "红眼巨人僵尸",
	};

	const char* PlantNameZh(int theSeed)
	{
		if (theSeed >= 0 && theSeed < (int)(sizeof(sPlantNamesZh) / sizeof(sPlantNamesZh[0])))
			return sPlantNamesZh[theSeed];
		return nullptr;
	}

	const char* ZombieNameZh(int theZombie)
	{
		if (theZombie >= 0 && theZombie < (int)(sizeof(sZombieNamesZh) / sizeof(sZombieNamesZh[0])))
			return sZombieNamesZh[theZombie];
		return nullptr;
	}

	const char* IZZombieNameZh(int theZombie)
	{
		if (theZombie >= 0 && theZombie < (int)(sizeof(sIZZombieNamesZh) / sizeof(sIZZombieNamesZh[0])))
			return sIZZombieNamesZh[theZombie];
		return nullptr;
	}

	const char* SeedName(int theSeed)
	{
		const char* aZh = PlantNameZh(theSeed);
		if (aZh != nullptr)
			return aZh;
		if (theSeed >= 0 && theSeed < (int)SeedType::NUM_SEED_TYPES && gPlantDefs[theSeed].mPlantName != nullptr)
			return gPlantDefs[theSeed].mPlantName;
		return "?";
	}

	const char* ZombieName(int theZombie)
	{
		const char* aZh = ZombieNameZh(theZombie);
		if (aZh != nullptr)
			return aZh;
		if (theZombie >= 0 && theZombie < (int)NUM_ZOMBIE_TYPES && gZombieDefs[theZombie].mZombieName != nullptr)
			return gZombieDefs[theZombie].mZombieName;
		return "?";
	}

	// In IZ levels a "plant numbered card" N spawns zombie N  ->  "豌豆射手 => 普通僵尸".
	void FormatIZCard(int theSeed, char* theBuffer, size_t theSize)
	{
		const char* aZombie = IZZombieNameZh(theSeed);
		if (aZombie == nullptr)
			aZombie = ZombieName(theSeed);
		snprintf(theBuffer, theSize, "%s => %s", SeedName(theSeed), aZombie);
	}

	void FormatSlotCard(int theSlot, char* theBuffer, size_t theSize)
	{
		int aDisplay = -1;
		if (theSlot >= 0 && theSlot < 15)
			aDisplay = gPvzToolkitBridge.packetDisplayType[theSlot];
		if (aDisplay < 0)
		{
			snprintf(theBuffer, theSize, "（空）");
			return;
		}

		int aType = gPvzToolkitBridge.packetType[theSlot] != nullptr ? *gPvzToolkitBridge.packetType[theSlot] : -1;
		if (aType == (int)SeedType::SEED_IMITATER && aDisplay >= 48)
			snprintf(theBuffer, theSize, "模仿者: %s", SeedName(aDisplay - 48));
		else if (IsIZE() && (aDisplay <= 32 || (aType >= (int)SeedType::SEED_ZOMBIE_NORMAL && aType < (int)SeedType::NUM_SEED_TYPES)))
		{
			const char* aZombie = IZZombieNameZh(aDisplay);
			snprintf(theBuffer, theSize, "%s", aZombie != nullptr ? aZombie : ZombieName(aDisplay));
		}
		else
			snprintf(theBuffer, theSize, "%s", SeedName(aDisplay));
	}

	int GetCardCost(int theIndex)
	{
		if (gPvzToolkitBridge.plantCosts == nullptr || gPvzToolkitBridge.plantCostStride <= 0)
			return -1;
		const char* aBase = (const char*)gPvzToolkitBridge.plantCosts;
		return *(const int*)(aBase + (size_t)theIndex * (size_t)gPvzToolkitBridge.plantCostStride);
	}

	bool SetCardCost(int theIndex, int theCost)
	{
		if (gPvzToolkitBridge.plantCosts == nullptr || gPvzToolkitBridge.plantCostStride <= 0)
			return false;
		char* aBase = (char*)gPvzToolkitBridge.plantCosts;
		*(int*)(aBase + (size_t)theIndex * (size_t)gPvzToolkitBridge.plantCostStride) = theCost;
		return true;
	}

	int MaxPlantCostIndex()
	{
		return IsEndlessIZE() ? 32 : (int)SeedType::SEED_IMITATER - 1;
	}

	// ------------------------------------------------------------------
	// cached combo lists (built lazily, the data is static)
	// ------------------------------------------------------------------

	struct ToolkitList
	{
		int	mItems[128];
		int	mCount = 0;
	};
	typedef ToolkitList SeedTypeList;
	typedef ToolkitList ZombieCardList;
	typedef ToolkitList ZombieList;

	const SeedTypeList& GetPlantSeeds()
	{
		static SeedTypeList sList;
		static bool sBuilt = false;
		if (!sBuilt)
		{
			sBuilt = true;
			const int aLimit = (int)SeedType::SEED_IMITATER;
			for (int i = 0; i < aLimit; i++)
			{
				if (gPlantDefs[i].mPlantName != nullptr)
					sList.mItems[sList.mCount++] = i;
			}
		}
		return sList;
	}

	const ZombieCardList& GetZombieCards()
	{
		// IZ plant-numbered cards: seed 0..32 map to zombie 0..32.
		static ZombieCardList sList;
		static bool sBuilt = false;
		if (!sBuilt)
		{
			sBuilt = true;
			for (int i = 0; i <= 32; i++)
				sList.mItems[sList.mCount++] = i;
		}
		return sList;
	}

	const ZombieList& GetSpawnableZombies()
	{
		static ZombieList sList;
		static bool sBuilt = false;
		if (!sBuilt)
		{
			sBuilt = true;
			for (int i = (int)ZombieType::ZOMBIE_NORMAL; i < (int)NUM_ZOMBIE_TYPES; i++)
			{
				if (gZombieDefs[i].mZombieName != nullptr)
					sList.mItems[sList.mCount++] = i;
			}
		}
		return sList;
	}

	// ------------------------------------------------------------------
	// CJK font
	//
	// The APK/installer must stay small, so no font file is bundled: the glyphs
	// come from an operating-system font.
	//
	// Two caveats learned the hard way:
	//  * The collections bundle several faces; the one we want is selected with
	//    ImFontConfig::FontNo (Android TTC order: 0=JP 1=KR 2=SC 3=TC 4=HK).
	//  * ImGui's bundled stb_truetype can rasterize "glyf" (TrueType) and static
	//    "CFF " (Type 2) outlines, but NOT "CFF2" (variable) outlines.  Android
	//    15 ships NotoSansCJK-Regular.ttc as CFF2, which makes
	//    AddFontFromFileTTF() fail with "stbtt_InitFont(): failed to parse
	//    FontData"; the very same image still has NotoSerifCJK-Regular.ttc in
	//    the older static CFF format.  FontStbSupported() inspects the font
	//    tables first, so unsupported faces are skipped instead of loading ~30
	//    MB and failing (which would also trip an assert in Debug builds).
	//
	// When nothing usable is found the built-in ASCII font stays active (the
	// Chinese labels then show up as '?') and the failure is written to the
	// platform log (logcat on Android, debug output on Windows).
	// ------------------------------------------------------------------

	unsigned int ReadBigEndian16(const unsigned char* theData)
	{
		return ((unsigned int)theData[0] << 8) | (unsigned int)theData[1];
	}

	unsigned int ReadBigEndian32(const unsigned char* theData)
	{
		return ((unsigned int)theData[0] << 24) | ((unsigned int)theData[1] << 16) |
			((unsigned int)theData[2] << 8) | (unsigned int)theData[3];
	}

	// Does this face contain outlines the bundled stb_truetype can rasterize?
	bool FontStbSupported(const char* thePath, int theFontNo)
	{
		FILE* aFile = fopen(thePath, "rb");
		if (aFile == nullptr)
			return false;

		unsigned char aHeader[12];
		bool aOk = fread(aHeader, 1, sizeof(aHeader), aFile) == sizeof(aHeader);
		long aSfntOffset = 0;
		if (aOk && memcmp(aHeader, "ttcf", 4) == 0)
		{
			unsigned int aFaceCount = ReadBigEndian32(aHeader + 8);
			if (theFontNo < 0 || (unsigned int)theFontNo >= aFaceCount || aFaceCount > 64)
			{
				aOk = false;
			}
			else if (fseek(aFile, 12 + 4 * theFontNo, SEEK_SET) != 0)
			{
				aOk = false;
			}
			else
			{
				unsigned char aOffset[4];
				aOk = fread(aOffset, 1, sizeof(aOffset), aFile) == sizeof(aOffset);
				if (aOk)
					aSfntOffset = (long)ReadBigEndian32(aOffset);
			}
		}
		else if (aOk && theFontNo != 0)
		{
			aOk = false;			// plain TTF/OTF: only face 0 exists
		}

		bool aHasGlyf = false;
		bool aHasLoca = false;
		bool aHasCFF = false;
		if (aOk && fseek(aFile, aSfntOffset, SEEK_SET) == 0)
		{
			unsigned char aSfnt[12];
			aOk = fread(aSfnt, 1, sizeof(aSfnt), aFile) == sizeof(aSfnt);
			if (aOk)
			{
				const unsigned int aNumTables = ReadBigEndian16(aSfnt + 4);
				for (unsigned int i = 0; i < aNumTables && aOk; i++)
				{
					unsigned char aRecord[16];
					aOk = fread(aRecord, 1, sizeof(aRecord), aFile) == sizeof(aRecord);
					if (!aOk)
						break;
					if (memcmp(aRecord, "glyf", 4) == 0)
						aHasGlyf = true;
					else if (memcmp(aRecord, "loca", 4) == 0)
						aHasLoca = true;
					else if (memcmp(aRecord, "CFF ", 4) == 0)
						aHasCFF = true;
				}
			}
		}

		fclose(aFile);
		return (aHasGlyf && aHasLoca) || aHasCFF;
	}

	bool IsFileReadable(const char* thePath)
	{
		FILE* aFile = fopen(thePath, "rb");
		if (aFile == nullptr)
			return false;
		fclose(aFile);
		return true;
	}

	struct FontCandidate
	{
		const char*	mPath;
		int			mFontNo;
	};

	// Loads the CJK font for the requested pixel size.  The size is fixed for
	// the lifetime of the process (rotation changes are not expected on the
	// target devices) and is chosen from the real window height, in device
	// pixels, by the caller.
	void InitializeFonts(float theFontPx)
	{
		static bool sDone = false;
		static float sFontPx = 0.0f;
		if (sDone && std::fabs(sFontPx - theFontPx) < 0.5f)
			return;

		ImGuiIO& aIO = ImGui::GetIO();
		if (sDone)
		{
			// Window size changed (e.g. display rotation): rebuild the atlas at
			// the new pixel size.  This happens between frames, which is safe.
			aIO.Fonts->Clear();
			aIO.FontDefault = nullptr;
		}
		sDone = true;
		sFontPx = theFontPx;

		// Keep the built-in ASCII font around as a last-resort fallback.
		aIO.Fonts->AddFontDefault();

#ifdef __ANDROID__
		static const FontCandidate sCandidates[] = {
			{ "/system/fonts/NotoSansCJK-Regular.ttc", 2 },		// 2 = Noto Sans CJK SC
			{ "/system/fonts/NotoSerifCJK-Regular.ttc", 2 },	// 2 = Noto Serif CJK SC (static CFF, present on Android 15)
			{ "/system/fonts/DroidSansFallbackFull.ttf", 0 },
			{ "/system/fonts/DroidSansFallback.ttf", 0 },
		};
#else
		static const FontCandidate sCandidates[] = {
			{ "C:\\Windows\\Fonts\\msyh.ttc", 0 },		// 0 = Microsoft YaHei Regular
			{ "C:\\Windows\\Fonts\\simhei.ttf", 0 },
			{ "C:\\Windows\\Fonts\\simsun.ttc", 0 },
		};
#endif
		const int aCandidateCount = (int)(sizeof(sCandidates) / sizeof(sCandidates[0]));

		ImFont* aCJKFont = nullptr;
		const char* aChosenPath = nullptr;
		int aChosenFontNo = 0;
		for (int i = 0; i < aCandidateCount; i++)
		{
			const FontCandidate& aCandidate = sCandidates[i];
			if (!FontStbSupported(aCandidate.mPath, aCandidate.mFontNo))
			{
				if (IsFileReadable(aCandidate.mPath))
				{
					SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION,
						"[PvzToolkit] skipping system font %s (ttc index %d): outline format not supported by stb_truetype",
						aCandidate.mPath, aCandidate.mFontNo);
				}
				continue;
			}

			ImFontConfig aConfig;
			aConfig.FontNo = (ImU32)aCandidate.mFontNo;
			aConfig.OversampleH = 1;
			aConfig.OversampleV = 1;
			aCJKFont = aIO.Fonts->AddFontFromFileTTF(aCandidate.mPath, theFontPx, &aConfig,
				aIO.Fonts->GetGlyphRangesChineseSimplifiedCommon());
			if (aCJKFont != nullptr)
			{
				aChosenPath = aCandidate.mPath;
				aChosenFontNo = aCandidate.mFontNo;
				break;
			}
		}

		if (aCJKFont != nullptr)
		{
			aIO.FontDefault = aCJKFont;
			ImGui::GetStyle().FontSizeBase = theFontPx;
			SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION,
				"[PvzToolkit] CJK font loaded: %s (ttc index %d, %.0f px)", aChosenPath, aChosenFontNo, theFontPx);
		}
		else
		{
			ImGui::GetStyle().FontSizeBase = theFontPx;
			// Keep the built-in font; Chinese labels will be missing glyphs.
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
				"[PvzToolkit] no usable CJK system font found -- falling back to the built-in ASCII font, "
				"the Chinese labels will not render");
		}
	}

	// ------------------------------------------------------------------
	// pixel-space layout
	//
	// All coordinates below are *window pixels* on the device surface.  The
	// game itself renders into a letterboxed 4:3 area (SDL logical
	// presentation); mBandLeft/mBandRight are the black side bars.
	// ------------------------------------------------------------------

	struct OverlayLayout
	{
		bool	mValid = false;
		bool	mPixelSpace = false;
		float	mOutW = 800.0f;
		float	mOutH = 600.0f;
		// game canvas inside the output surface (letterbox rect)
		float	mGameX = 0.0f;
		float	mGameY = 0.0f;
		float	mGameW = 800.0f;
		float	mGameH = 600.0f;
		// letterbox bars
		float	mBandLeft = 0.0f;
		float	mBandRight = 0.0f;
		float	mBandTop = 0.0f;
		float	mBandBottom = 0.0f;

		float	mFontPx = 27.0f;
		float	mRowH = 70.0f;			// touch row height
		float	mMargin = 2.0f;

		// right-docked panel (or fixed overlay when there is no side bar)
		bool	mDocked = false;
		float	mPanelX = 0.0f;
		float	mPanelY = 0.0f;
		float	mPanelW = 320.0f;
		float	mPanelH = 600.0f;

		// fixed toggle button in the left bar
		float	mToggleX = 0.0f;
		float	mToggleY = 0.0f;
		float	mToggleW = 160.0f;
		float	mToggleH = 70.0f;

		// live FPS readout below the toggle button
		float	mFpsX = 0.0f;
		float	mFpsY = 0.0f;
		float	mFpsW = 160.0f;
		float	mFpsH = 90.0f;
	};

	OverlayLayout gLayout;

	// Device-pixel rects of the toggle button and the open panel, used by the
	// Android event loop to stop touch click-through (see WantsMouseAt).
	float gButtonRect[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float gPanelRect[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

	bool gVisible = false;
	ImGuiContext* gStyledContext = nullptr;

	// panel state (same as the old overlay)
	int		gCheatTab = 0;
	int		gSlotIndex = 0;
	int		gSlotKind = 0;				// 0 = plant card, 1 = IZE zombie card
	int		gSlotSeed = 0;				// index into the active list
	bool	gSlotImitater = false;
	int		gCostKind = 0;
	int		gCostIndex = 0;
	int		gCostValue = 0;
	bool	gCostValueDirty = true;
	int		gFormation = -1;
	int		gSpawnRow = 2;
	int		gSpawnCol = 4;
	int		gSpawnZombie = (int)ZombieType::ZOMBIE_NORMAL;
	int		gSpawnPlant = (int)SeedType::SEED_PEASHOOTER;
	int		gMusicTune = (int)MusicTune::MUSIC_TUNE_DAY_GRASSWALK;

	void ComputeLayout()
	{
		OverlayLayout& L = gLayout;
		bool aPixelSpace = false;
		float aOutW = 800.0f;
		float aOutH = 600.0f;
		float aGameX = 0.0f;
		float aGameY = 0.0f;
		float aGameW = 800.0f;
		float aGameH = 600.0f;

#ifdef __ANDROID__
		SDL_Renderer* aRenderer = LawnApp::mSDLRenderer;
		if (aRenderer != nullptr)
		{
			int aW = 0;
			int aH = 0;
			if (SDL_GetRenderOutputSize(aRenderer, &aW, &aH) && aW > 0 && aH > 0)
			{
				aOutW = (float)aW;
				aOutH = (float)aH;
				aPixelSpace = true;

				SDL_FRect aRect = {};
				if (SDL_GetRenderLogicalPresentationRect(aRenderer, &aRect) && aRect.w > 1.0f && aRect.h > 1.0f)
				{
					aGameX = aRect.x;
					aGameY = aRect.y;
					aGameW = aRect.w;
					aGameH = aRect.h;
				}
				else
				{
					float aLogicalW = gLawnApp != nullptr && gLawnApp->mWidth > 0 ? (float)gLawnApp->mWidth : 800.0f;
					float aLogicalH = gLawnApp != nullptr && gLawnApp->mHeight > 0 ? (float)gLawnApp->mHeight : 600.0f;
					float aScale = SDL_min(aOutW / aLogicalW, aOutH / aLogicalH);
					aGameW = SDL_floorf(aLogicalW * aScale);
					aGameH = SDL_floorf(aLogicalH * aScale);
					aGameX = (aOutW - aGameW) * 0.5f;
					aGameY = (aOutH - aGameH) * 0.5f;
				}
			}
		}
#else
		if (gLawnApp != nullptr && gLawnApp->mWidth > 0 && gLawnApp->mHeight > 0)
		{
			aOutW = (float)gLawnApp->mWidth;
			aOutH = (float)gLawnApp->mHeight;
			aGameW = aOutW;
			aGameH = aOutH;
		}
#endif
		L.mPixelSpace = aPixelSpace;
		L.mOutW = aOutW;
		L.mOutH = aOutH;
		L.mGameX = aGameX;
		L.mGameY = aGameY;
		L.mGameW = aGameW;
		L.mGameH = aGameH;
		L.mBandLeft = SDL_max(0.0f, aGameX);
		L.mBandRight = SDL_max(0.0f, aOutW - (aGameX + aGameW));
		L.mBandTop = SDL_max(0.0f, aGameY);
		L.mBandBottom = SDL_max(0.0f, aOutH - (aGameY + aGameH));
		L.mValid = true;

#ifdef __ANDROID__
		// Device pixels: 1440p -> 30 px, 1080p -> 23 px.  On very narrow side
		// bars (e.g. a 16:9 emulator window) the font is capped so that common
		// 4-character labels still fit into two columns.
		float aFontPx = SDL_roundf(aOutH * 0.021f);
		if (aFontPx < 20.0f)
			aFontPx = 20.0f;
		if (aFontPx > 32.0f)
			aFontPx = 32.0f;
		if (L.mBandRight >= 260.0f && L.mBandRight < 420.0f && aFontPx > 27.0f)
			aFontPx = 27.0f;
		L.mFontPx = aFontPx;
#else
		L.mFontPx = 13.0f;
#endif
		// Touch rows grow with the font (>= 76 px at 1440p, i.e. slightly taller
		// than the old 84 device-px rows at the previous 11 logical-px font).
		L.mRowH = SDL_roundf(SDL_clamp(L.mFontPx * 2.9f, 68.0f, 96.0f));
		L.mMargin = 2.0f;

		// Dock into the right letterbox bar when it is wide enough; otherwise
		// fall back to a fixed overlay flush against the right edge (recorded in
		// ANDROID-PORT-UI-PERF.md: < 260 device px side bar => overlap the game).
		L.mDocked = L.mBandRight >= 260.0f;
		if (L.mDocked)
		{
			L.mPanelX = aGameX + aGameW + L.mMargin;
			L.mPanelW = SDL_max(200.0f, L.mBandRight - L.mMargin * 2.0f);
			L.mPanelY = L.mMargin;
			L.mPanelH = SDL_max(200.0f, aOutH - L.mMargin * 2.0f);
		}
		else
		{
			L.mPanelW = SDL_clamp(aOutW * 0.36f, 300.0f, 560.0f);
			if (L.mPanelW > aOutW - 8.0f)
				L.mPanelW = aOutW - 8.0f;
			L.mPanelX = aOutW - L.mPanelW - 4.0f;
			L.mPanelY = 4.0f;
			L.mPanelH = SDL_max(200.0f, aOutH - 8.0f);
		}

		// Toggle button: centred in the left bar; if the bar is too narrow put
		// it in the top-left corner over the game (still fixed).
		if (L.mBandLeft >= 90.0f)
		{
			L.mToggleW = SDL_min(L.mBandLeft - 8.0f, SDL_max(140.0f, L.mFontPx * 7.5f));
			L.mToggleX = (L.mBandLeft - L.mToggleW) * 0.5f;
		}
		else
		{
			L.mToggleW = SDL_min(180.0f, aOutW * 0.22f);
			L.mToggleX = 4.0f;
		}
		L.mToggleH = SDL_roundf(L.mFontPx * 2.6f);
		L.mToggleY = SDL_roundf(aOutH * 0.5f - L.mToggleH * 0.5f);

		L.mFpsX = L.mToggleX;
		L.mFpsW = L.mToggleW;
		L.mFpsY = L.mToggleY + L.mToggleH + SDL_roundf(L.mFontPx * 0.35f);
		L.mFpsH = SDL_roundf(L.mFontPx * 3.6f);

#ifndef __ANDROID__
		// Keep the old desktop-ish placement of the toggle when this file is
		// ever compiled for Windows again (it is Android-only today).
		L.mToggleW = ImGui::CalcTextSize("修改器").x + 22.0f;
		L.mToggleH = L.mFontPx + 24.0f;
		L.mToggleX = aOutW - L.mToggleW - 6.0f;
		L.mToggleY = 86.0f;
		L.mFpsH = 0.0f;
#endif
	}

	// Map a point in the game's logical 800x600 canvas to window pixels.
	void LogicalToPixel(float theX, float theY, float& thePixelX, float& thePixelY)
	{
		const float aLogicalW = gLawnApp != nullptr && gLawnApp->mWidth > 0 ? (float)gLawnApp->mWidth : 800.0f;
		const float aLogicalH = gLawnApp != nullptr && gLawnApp->mHeight > 0 ? (float)gLawnApp->mHeight : 600.0f;
		if (!gLayout.mPixelSpace)
		{
			thePixelX = theX;
			thePixelY = theY;
			return;
		}
		thePixelX = gLayout.mGameX + theX * (gLayout.mGameW / aLogicalW);
		thePixelY = gLayout.mGameY + theY * (gLayout.mGameH / aLogicalH);
	}

	// ------------------------------------------------------------------
	// ImGui style
	// ------------------------------------------------------------------

	void ApplyStyle()
	{
		ImGuiContext* aContext = ImGui::GetCurrentContext();
		if (aContext == nullptr)
			return;

		ImGuiStyle& aStyle = ImGui::GetStyle();
		const float aFontPx = gLayout.mFontPx;
		const float aPadY = SDL_max(4.0f, SDL_roundf(aFontPx * 0.28f));

		aStyle.WindowPadding = ImVec2(6.0f, 6.0f);
		aStyle.FramePadding = ImVec2(ImGui::GetStyle().FramePadding.x, aPadY);
		aStyle.FramePadding.x = SDL_max(6.0f, SDL_roundf(aFontPx * 0.30f));
		aStyle.ItemSpacing = ImVec2(6.0f, 5.0f);
		aStyle.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
		aStyle.CellPadding = ImVec2(6.0f, 5.0f);
		aStyle.ScrollbarSize = SDL_max(18.0f, SDL_roundf(aFontPx * 0.8f));
		aStyle.GrabMinSize = SDL_max(24.0f, SDL_roundf(aFontPx * 1.1f));
		aStyle.WindowMinSize = ImVec2(80.0f, 40.0f);
		aStyle.WindowTitleAlign = ImVec2(0.0f, 0.5f);
		aStyle.WindowRounding = 4.0f;
		aStyle.FrameRounding = 4.0f;
		aStyle.GrabRounding = 4.0f;
		aStyle.ScrollbarRounding = 4.0f;
		aStyle.ChildBorderSize = 0.0f;
		aStyle.WindowBorderSize = 0.0f;

#ifdef __ANDROID__
		aStyle.FontScaleMain = 1.0f;
		ImGui::GetIO().FontGlobalScale = 1.0f;
#else
		// Old Windows overlay scale (13 px * 1.35).
		aStyle.FontScaleMain = 1.35f;
		ImGui::GetIO().FontGlobalScale = 1.0f;
#endif

		ImVec4* aColors = aStyle.Colors;
		aColors[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.063f, 0.082f, 0.97f);
		aColors[ImGuiCol_ChildBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		aColors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.08f, 0.10f, 0.98f);
		aColors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.12f, 0.16f, 0.98f);
		aColors[ImGuiCol_TitleBgActive] = ImVec4(0.13f, 0.16f, 0.21f, 0.98f);
		aColors[ImGuiCol_Text] = ImVec4(0.88f, 0.90f, 0.94f, 1.0f);
		aColors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.58f, 0.64f, 1.0f);
		aColors[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.16f, 0.20f, 1.0f);
		aColors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.23f, 0.29f, 1.0f);
		aColors[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.28f, 0.35f, 1.0f);
		aColors[ImGuiCol_Button] = ImVec4(0.16f, 0.19f, 0.24f, 1.0f);
		aColors[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.28f, 0.35f, 1.0f);
		aColors[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.35f, 0.43f, 1.0f);
		aColors[ImGuiCol_Header] = ImVec4(0.20f, 0.24f, 0.31f, 1.0f);
		aColors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.31f, 0.39f, 1.0f);
		aColors[ImGuiCol_HeaderActive] = ImVec4(0.32f, 0.38f, 0.47f, 1.0f);
		aColors[ImGuiCol_Separator] = ImVec4(0.22f, 0.26f, 0.33f, 1.0f);
		aColors[ImGuiCol_TableHeaderBg] = ImVec4(0.12f, 0.14f, 0.18f, 1.0f);
		aColors[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		aColors[ImGuiCol_TableRowBgAlt] = ImVec4(0.10f, 0.12f, 0.15f, 0.55f);
		aColors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.06f, 0.08f, 0.6f);
		aColors[ImGuiCol_ScrollbarGrab] = ImVec4(0.30f, 0.35f, 0.43f, 1.0f);
		aColors[ImGuiCol_CheckMark] = ImVec4(0.98f, 0.66f, 0.20f, 1.0f);
		aColors[ImGuiCol_SliderGrab] = ImVec4(0.80f, 0.52f, 0.16f, 1.0f);
		aColors[ImGuiCol_SliderGrabActive] = ImVec4(0.98f, 0.66f, 0.20f, 1.0f);

		gStyledContext = aContext;
	}

	// Accent colour used by the touch check rows and selected tab.
	const ImU32 kAccent = IM_COL32(250, 168, 48, 255);
	const ImU32 kAccentDim = IM_COL32(196, 124, 32, 255);
	const ImU32 kRowBg = IM_COL32(30, 34, 44, 255);
	const ImU32 kRowBgOn = IM_COL32(44, 52, 66, 255);
	const ImU32 kRowBgHover = IM_COL32(48, 56, 72, 255);

	// ------------------------------------------------------------------
	// touch widgets
	// ------------------------------------------------------------------

	float ContentWidth()
	{
		return ImGui::GetContentRegionAvail().x;
	}

	// Full-width / column-width touch checkbox: draws the row itself, so the
	// whole row (not only a small square) is a finger-sized target.
	bool TouchCheckRow(const char* theLabel, bool* theValue, float theWidth)
	{
		ImGui::PushID(theLabel);
		const ImVec2 aPos = ImGui::GetCursorScreenPos();
		const float aH = gLayout.mRowH;
		ImGui::InvisibleButton("##row", ImVec2(theWidth, aH));
		const bool aClicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
		const bool aHovered = ImGui::IsItemHovered();

		ImDrawList* aDraw = ImGui::GetWindowDrawList();
		ImU32 aBg = *theValue ? kRowBgOn : kRowBg;
		if (aHovered)
			aBg = kRowBgHover;
		aDraw->AddRectFilled(aPos, ImVec2(aPos.x + theWidth, aPos.y + aH), aBg, 6.0f);

		// Icon metrics follow the font size (not the row height): a tall touch
		// row must not widen the leading check box, otherwise common
		// 4-character labels would stop fitting into two columns.
		const float aFontPx = ImGui::GetFontSize();
		const float aBox = SDL_roundf(aFontPx * 0.85f);
		const float aLeftPad = SDL_roundf(aFontPx * 0.30f);
		const float aGap = SDL_roundf(aFontPx * 0.18f);
		const float aBoxX = aPos.x + aLeftPad;
		const float aBoxY = aPos.y + (aH - aBox) * 0.5f;
		aDraw->AddRect(ImVec2(aBoxX, aBoxY), ImVec2(aBoxX + aBox, aBoxY + aBox),
			*theValue ? kAccent : IM_COL32(120, 132, 152, 255), 3.0f, 0, 2.0f);
		if (*theValue)
			aDraw->AddRectFilled(ImVec2(aBoxX + 3.0f, aBoxY + 3.0f),
				ImVec2(aBoxX + aBox - 3.0f, aBoxY + aBox - 3.0f), kAccent, 2.0f);

		const float aTextX = aBoxX + aBox + aGap;
		const float aTextY = aPos.y + (aH - aFontPx) * 0.5f;
		aDraw->PushClipRect(aPos, ImVec2(aPos.x + theWidth, aPos.y + aH), true);
		aDraw->AddText(ImVec2(aTextX, aTextY),
			*theValue ? IM_COL32(255, 255, 255, 255) : IM_COL32(210, 216, 228, 255), theLabel);
		aDraw->PopClipRect();

		ImGui::PopID();
		if (aClicked)
		{
			*theValue = !*theValue;
			return true;
		}
		return false;
	}

	float CheckRowWidth(const char* theLabel)
	{
		const float aFontPx = ImGui::GetFontSize();
		const float aPrefix = SDL_roundf(aFontPx * 0.30f) + SDL_roundf(aFontPx * 0.85f) +
			SDL_roundf(aFontPx * 0.18f);
		return aPrefix + ImGui::CalcTextSize(theLabel).x + 3.0f;
	}

	// Two-column (where labels fit) touch checkbox list.  Long labels fall back
	// to a full-width row so nothing is clipped on narrow side bars.
	struct CheatDef
	{
		const char*	mLabel;
		unsigned int mBit;
		unsigned int mClear;
	};

	struct CheatGroup
	{
		const char*	mTitle;
		const CheatDef* mItems;
		int			mCount;
	};

	void ApplyCheat(const CheatDef& theDef, bool theValue)
	{
		if (theValue && theDef.mClear != 0)
			gPvzToolkitBridge.flags &= ~theDef.mClear;
		CheatSet(theDef.mBit, theValue);
	}

	void DrawCheatGroups(const CheatGroup* theGroups, int theGroupCount)
	{
		const float aSpacing = ImGui::GetStyle().ItemSpacing.x;
		const float aContentW = ContentWidth();
		const float aColW = (aContentW - aSpacing) * 0.5f;

		for (int g = 0; g < theGroupCount; g++)
		{
			const CheatGroup& aGroup = theGroups[g];
			ImGui::SeparatorText(aGroup.mTitle);

			int i = 0;
			while (i < aGroup.mCount)
			{
				const bool aFirstFits = CheckRowWidth(aGroup.mItems[i].mLabel) <= aColW;
				const bool aSecondFits = (i + 1 < aGroup.mCount) &&
					CheckRowWidth(aGroup.mItems[i + 1].mLabel) <= aColW;

				if (aFirstFits && aSecondFits)
				{
					bool aValue0 = CheatOn(aGroup.mItems[i].mBit);
					if (TouchCheckRow(aGroup.mItems[i].mLabel, &aValue0, aColW))
						ApplyCheat(aGroup.mItems[i], aValue0);

					// SameLine() puts the second cell in column 2 without ever
					// moving the cursor backwards (ImGui 1.92 asserts on
					// SetCursorPos() used to extend the content boundaries).
					ImGui::SameLine();
					bool aValue1 = CheatOn(aGroup.mItems[i + 1].mBit);
					if (TouchCheckRow(aGroup.mItems[i + 1].mLabel, &aValue1, aColW))
						ApplyCheat(aGroup.mItems[i + 1], aValue1);
					i += 2;
				}
				else
				{
					bool aValue = CheatOn(aGroup.mItems[i].mBit);
					if (TouchCheckRow(aGroup.mItems[i].mLabel, &aValue, aContentW))
						ApplyCheat(aGroup.mItems[i], aValue);
					i++;
				}
			}
		}
	}

	// Two-column action buttons (labels that fit share a row, long ones take a
	// full row).  Returns the clicked index or -1.
	int DrawButtonGrid(const char* const* theLabels, int theCount)
	{
		const float aSpacing = ImGui::GetStyle().ItemSpacing.x;
		const float aContentW = ContentWidth();
		const float aColW = (aContentW - aSpacing) * 0.5f;
		const float aBtnH = SDL_roundf(gLayout.mRowH * 0.9f);
		const float aPadX = ImGui::GetStyle().FramePadding.x;
		int aClicked = -1;

		int i = 0;
		while (i < theCount)
		{
			const bool aFirstFits = ImGui::CalcTextSize(theLabels[i]).x + aPadX * 2.0f <= aColW;
			const bool aSecondFits = (i + 1 < theCount) &&
				ImGui::CalcTextSize(theLabels[i + 1]).x + aPadX * 2.0f <= aColW;
			if (aFirstFits && aSecondFits)
			{
				if (ImGui::Button(theLabels[i], ImVec2(aColW, aBtnH)))
					aClicked = i;
				ImGui::SameLine();
				if (ImGui::Button(theLabels[i + 1], ImVec2(aColW, aBtnH)))
					aClicked = i + 1;
				i += 2;
			}
			else
			{
				if (ImGui::Button(theLabels[i], ImVec2(-1.0f, aBtnH)))
					aClicked = i;
				i++;
			}
		}
		return aClicked;
	}

	// Segmented on/off control (replaces tiny ImGui radio buttons for touch).
	int DrawSegmented(const char* const* theLabels, int theCount, int theCurrent)
	{
		const float aSpacing = ImGui::GetStyle().ItemSpacing.x;
		const float aContentW = ContentWidth();
		const float aW = (aContentW - aSpacing * (theCount - 1)) / theCount;
		const float aH = SDL_roundf(gLayout.mRowH * 0.8f);
		int aSelected = theCurrent;

		for (int i = 0; i < theCount; i++)
		{
			if (i > 0)
				ImGui::SameLine(0.0f, aSpacing);
			const bool aOn = (aSelected == i);
			ImGui::PushStyleColor(ImGuiCol_Button, aOn ? ImVec4(0.62f, 0.38f, 0.10f, 1.0f) : ImVec4(0.16f, 0.19f, 0.24f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, aOn ? ImVec4(0.72f, 0.45f, 0.13f, 1.0f) : ImVec4(0.24f, 0.28f, 0.35f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.85f, 0.55f, 0.16f, 1.0f));
			if (ImGui::Button(theLabels[i], ImVec2(aW, aH)))
				aSelected = i;
			ImGui::PopStyleColor(3);
		}
		return aSelected;
	}

	// Drag-to-scroll for the content child (Android touch produces synthesized
	// mouse drags; ImGui itself only handles the wheel and the scrollbar).
	void BeginContentChild(const char* theId)
	{
		ImGui::BeginChild(theId, ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_None);

		static bool sDragging = false;
		static float sDragStartY = 0.0f;
		static float sDragStartScroll = 0.0f;
		ImGuiIO& aIO = ImGui::GetIO();
		if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
			!ImGui::IsAnyItemActive())
		{
			sDragging = true;
			sDragStartY = aIO.MousePos.y;
			sDragStartScroll = ImGui::GetScrollY();
		}
		if (sDragging)
		{
			if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
				sDragging = false;
			else
				ImGui::SetScrollY(sDragStartScroll - (aIO.MousePos.y - sDragStartY));
		}
	}

	void EndContentChild()
	{
		ImGui::EndChild();
	}

	// ------------------------------------------------------------------
	// tabs
	// ------------------------------------------------------------------

	void DrawStatusLine()
	{
		if (gLawnApp == nullptr)
		{
			ImGui::TextDisabled("未获取到游戏状态。");
			return;
		}

		const int aMode = (int)gLawnApp->mGameMode;
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::PushTextWrapPos(0.0f);
			ImGui::Text("模式 %d   场景：菜单（无棋盘）", aMode);
			ImGui::PopTextWrapPos();
			return;
		}

		ImGui::PushTextWrapPos(0.0f);
		ImGui::Text("模式 %d   关卡 %d   场景 %d", aMode, aBoard->mLevel, (int)aBoard->mBackground);
		ImGui::Text("阳光 %d   金币 %d",
			gPvzToolkitBridge.sun != nullptr ? *gPvzToolkitBridge.sun : -1,
			gPvzToolkitBridge.money != nullptr ? *gPvzToolkitBridge.money : -1);
#ifdef __ANDROID__
		{
			int aPlants = 0;
			int aPads = 0;
			int aPots = 0;
			int aPumpkins = 0;
			int aZombies = 0;
			Plant* aPlant = nullptr;
			while (aBoard->IteratePlants(aPlant))
			{
				if (aPlant->mSeedType == SeedType::SEED_FLOWERPOT)
					aPots++;
				else if (aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
					aPumpkins++;
				else if (aPlant->mSeedType == SeedType::SEED_LILYPAD)
					aPads++;
				else
					aPlants++;
			}
			Zombie* aZombie = nullptr;
			while (aBoard->IterateZombies(aZombie))
				aZombies++;
			ImGui::Text("植物 %d  睡莲 %d  花盆 %d  南瓜头 %d  卡槽 %d  僵尸 %d",
				aPlants, aPads, aPots, aPumpkins, gPvzToolkitBridge.slotCount, aZombies);
		}
#endif
		ImGui::PopTextWrapPos();
	}

	void DrawCheatsTab()
	{
		static const CheatDef sPlantCheats[] = {
			{ "植物无敌", TK_CHEAT_PLANT_INVINCIBLE, TK_CHEAT_PLANT_WEAK },
			{ "植物脆弱", TK_CHEAT_PLANT_WEAK, TK_CHEAT_PLANT_INVINCIBLE },
			{ "立刻装填", TK_CHEAT_RELOAD_INSTANT, 0 },
			{ "只投黄油", TK_CHEAT_BUTTER_ONLY, 0 },
			{ "蘑菇睡醒", TK_CHEAT_MUSHROOM_AWAKE, 0 },
		};
		static const CheatDef sZombieCheats[] = {
			{ "僵尸无敌", TK_CHEAT_ZOMBIE_INVINCIBLE, TK_CHEAT_ZOMBIE_WEAK },
			{ "僵尸虚弱", TK_CHEAT_ZOMBIE_WEAK, TK_CHEAT_ZOMBIE_INVINCIBLE },
			{ "暂停刷怪", TK_CHEAT_STOP_SPAWNING, 0 },
			{ "停滞不前", TK_CHEAT_STOP_ZOMBIES, 0 },
			{ "核弹无坑", TK_CHEAT_NO_CRATER, 0 },
			{ "冰车无痕", TK_CHEAT_NO_ICE_TRAIL, 0 },
			{ "丑椒不爆", TK_CHEAT_JACK_NO_EXPLODE, 0 },
			{ "清除浓雾", TK_CHEAT_NO_FOG, 0 },
		};
		static const CheatDef sEconomyCheats[] = {
			{ "自动收集", TK_CHEAT_AUTO_COLLECT, 0 },
			{ "不掉战利品", TK_CHEAT_NO_LOOT, 0 },
			{ "免费用卡", TK_CHEAT_FREE_PLANT, 0 },
			{ "随意放置", TK_CHEAT_PLANT_ANYWHERE, 0 },
			{ "无缝传送", TK_CHEAT_FAST_BELT, 0 },
			{ "连续铲子", TK_CHEAT_LOCK_SHOVEL, 0 },
			{ "解锁阳光", TK_CHEAT_UNLOCK_SUN, 0 },
		};
		static const CheatDef sMiscCheats[] = {
			{ "后台运行", TK_CHEAT_BACKGROUND, 0 },
			{ "存档只读", TK_CHEAT_READONLY, 0 },
			{ "显示隐藏页面", TK_CHEAT_UNLOCK_LIMBO, 0 },
			{ "罐子透视", TK_CHEAT_SEE_VASE, 0 },
			{ "花肥x10", TK_CHEAT_FERTILIZER, 0 },
			{ "杀虫剂x10", TK_CHEAT_BUG_SPRAY, 0 },
			{ "树肥x10", TK_CHEAT_TREE_FOOD, 0 },
			{ "巧克力x10", TK_CHEAT_CHOCOLATE, 0 },
		};
		static const CheatGroup sGroups[] = {
			{ "植物", sPlantCheats, (int)(sizeof(sPlantCheats) / sizeof(sPlantCheats[0])) },
			{ "僵尸", sZombieCheats, (int)(sizeof(sZombieCheats) / sizeof(sZombieCheats[0])) },
			{ "经济 / 种植", sEconomyCheats, (int)(sizeof(sEconomyCheats) / sizeof(sEconomyCheats[0])) },
			{ "杂项", sMiscCheats, (int)(sizeof(sMiscCheats) / sizeof(sMiscCheats[0])) },
		};
		DrawCheatGroups(sGroups, (int)(sizeof(sGroups) / sizeof(sGroups[0])));
	}

	// Label to the left of a full-width numeric input.
	void LabeledInputInt(const char* theLabel, int* theValue)
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(theLabel);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::InputInt("##value", theValue);
	}

	void DrawBattleTab()
	{
		Board* aBoard = GetBoard();

		ImGui::SeparatorText("资源");
		int aSun = gPvzToolkitBridge.sun != nullptr ? *gPvzToolkitBridge.sun : 0;
		LabeledInputInt("阳光", &aSun);
		if (gPvzToolkitBridge.sun != nullptr && aSun != *gPvzToolkitBridge.sun)
			*gPvzToolkitBridge.sun = aSun < 0 ? 0 : aSun;
		if (ImGui::Button("+1000 阳光", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.8f))) && gPvzToolkitBridge.sun != nullptr)
			*gPvzToolkitBridge.sun += 1000;

		int aCoins = gPvzToolkitBridge.money != nullptr ? *gPvzToolkitBridge.money : 0;
		LabeledInputInt("金币", &aCoins);
		if (gPvzToolkitBridge.money != nullptr && aCoins != *gPvzToolkitBridge.money)
			*gPvzToolkitBridge.money = aCoins < 0 ? 0 : aCoins;

		ImGui::SeparatorText("关卡 / 轮数");
		int aLevel = gPvzToolkitBridge.adventureLevel != nullptr ? *gPvzToolkitBridge.adventureLevel :
			(aBoard != nullptr ? aBoard->mLevel : 0);
		LabeledInputInt("关卡", &aLevel);
		if (gPvzToolkitBridge.adventureLevel != nullptr && aLevel != *gPvzToolkitBridge.adventureLevel)
			*gPvzToolkitBridge.adventureLevel = aLevel < 0 ? 0 : (aLevel > 999 ? 999 : aLevel);

		const bool aEndless = gPvzToolkitBridge.endlessRounds != nullptr;
		int aRounds = aEndless ? *gPvzToolkitBridge.endlessRounds : 0;
		ImGui::BeginDisabled(!aEndless);
		LabeledInputInt("无尽轮数", &aRounds);
		ImGui::EndDisabled();
		if (aEndless && aRounds != *gPvzToolkitBridge.endlessRounds)
			*gPvzToolkitBridge.endlessRounds = aRounds < 0 ? 0 : aRounds;
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("（%s）", IsEndlessIZE() ? "IZE：下一轮编号" : "仅生存 / 坚不可摧");
		ImGui::PopTextWrapPos();

		ImGui::SeparatorText("调试");
		int aDebug = gPvzToolkitBridge.debugMode != nullptr ? *gPvzToolkitBridge.debugMode : 0;
		static const char* aDebugNames[] = { "关闭", "僵尸生成", "音乐", "内存", "碰撞", "网格调试" };
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##debugtext", aDebug >= 0 && aDebug < 6 ? aDebugNames[aDebug] : "?"))
		{
			for (int i = 0; i < 6; i++)
			{
				if (ImGui::Selectable(aDebugNames[i], aDebug == i) && gPvzToolkitBridge.debugMode != nullptr)
					*gPvzToolkitBridge.debugMode = i;
			}
			ImGui::EndCombo();
		}

		int aFrameDuration = gPvzToolkitBridge.frameDuration != nullptr ? *gPvzToolkitBridge.frameDuration : 10;
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted("帧生成时间(毫秒)");
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::SliderInt("##frameduration", &aFrameDuration, 1, 100) && gPvzToolkitBridge.frameDuration != nullptr)
			*gPvzToolkitBridge.frameDuration = aFrameDuration;

		bool aShowFPS = gLawnApp != nullptr && gLawnApp->mShowFPS;
		if (TouchCheckRow("显示 FPS（游戏内计数）", &aShowFPS, ContentWidth()) && gLawnApp != nullptr)
			gLawnApp->mShowFPS = aShowFPS;

		ImGui::SeparatorText("性能");
#ifdef __ANDROID__
		{
			AndroidDebug::PerfSnapshot aSnapshot = {};
			AndroidDebug::PerfGetSnapshot(&aSnapshot);
			const float aCpuDrawMs = SDL_max(0.0f, (float)(aSnapshot.mDrawMs - aSnapshot.mPresentMs));
			ImGui::PushTextWrapPos(0.0f);
			ImGui::Text("FPS %d   帧 %.1fms", aSnapshot.mFPS, aSnapshot.mFrameMs);
			ImGui::Text("更新 %.1fms  绘制 %.1fms", aSnapshot.mUpdateMs, aCpuDrawMs);
			ImGui::TextDisabled("（每秒写入 logcat 标签 PvzAndroid）");
			ImGui::PopTextWrapPos();
		}
#else
		ImGui::TextDisabled("性能日志仅在 Android 构建中可用。");
#endif

		ImGui::SeparatorText("棋盘");
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("请先进入或读取关卡。");
			return;
		}
		ImGui::PushTextWrapPos(0.0f);
		ImGui::Text("行数 %d   列数 9   IZE %s", aBoard->StageHas6Rows() ? 6 : 5, IsIZE() ? "是" : "否");
		ImGui::Text("泳池 %s   屋顶 %s", aBoard->StageHasPool() ? "是" : "否", aBoard->StageHasRoof() ? "是" : "否");
		ImGui::PopTextWrapPos();
	}

	void DrawSlotsTab()
	{
		Board* aBoard = GetBoard();
		ImGui::SeparatorText("当前卡槽");
		if (aBoard == nullptr || gPvzToolkitBridge.slotCount <= 0)
		{
			ImGui::TextDisabled("请先进入关卡（卡槽尚未就绪）。");
			return;
		}

		const int aSlotCount = gPvzToolkitBridge.slotCount;
		const float aTouchRowH = SDL_roundf(gLayout.mRowH * 0.72f);

		if (ImGui::BeginTable("##slots", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit))
		{
			ImGui::TableSetupColumn("格", ImGuiTableColumnFlags_WidthFixed, SDL_roundf(gLayout.mFontPx * 1.9f));
			ImGui::TableSetupColumn("卡片", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("价格", ImGuiTableColumnFlags_WidthFixed, SDL_roundf(gLayout.mFontPx * 3.2f));
			ImGui::TableHeadersRow();

			for (int i = 0; i < aSlotCount; i++)
			{
				char aCard[192];
				FormatSlotCard(i, aCard, sizeof(aCard));
				ImGui::TableNextRow(ImGuiTableRowFlags_None, aTouchRowH);
				ImGui::TableSetColumnIndex(0);
				char aIndex[16];
				snprintf(aIndex, sizeof(aIndex), "%d", i + 1);
				if (ImGui::Selectable(aIndex, gSlotIndex == i, ImGuiSelectableFlags_SpanAllColumns, ImVec2(0.0f, aTouchRowH - 6.0f)))
					gSlotIndex = i;
				ImGui::TableSetColumnIndex(1);
				ImGui::AlignTextToFramePadding();
				ImGui::TextUnformatted(aCard);
				ImGui::TableSetColumnIndex(2);
				ImGui::AlignTextToFramePadding();
				ImGui::Text("%d", gPvzToolkitBridge.packetCost[i]);
			}
			ImGui::EndTable();
		}

		if (gSlotIndex < 0 || gSlotIndex >= aSlotCount)
			gSlotIndex = 0;

		ImGui::SeparatorText("替换卡片");
		ImGui::PushTextWrapPos(0.0f);
		ImGui::Text("正在编辑第 %d 格（共 %d 格）", gSlotIndex + 1, aSlotCount);
		ImGui::PopTextWrapPos();

		const bool aIZE = IsEndlessIZE();
		const char* aKindLabels[2] = { "植物卡", "IZE 僵尸卡" };
		gSlotKind = DrawSegmented(aKindLabels, aIZE ? 2 : 1, gSlotKind);
		if (!aIZE)
			gSlotKind = 0;

		const char* aPreview = "?";
		char aPreviewBuffer[192];
		aPreviewBuffer[0] = 0;

		if (gSlotKind == 0)
		{
			const SeedTypeList& aSeeds = GetPlantSeeds();
			if (gSlotSeed < 0 || gSlotSeed >= aSeeds.mCount)
				gSlotSeed = 0;
			ImGui::SetNextItemWidth(-1.0f);
			if (ImGui::BeginCombo("##plantseed", SeedName(aSeeds.mItems[gSlotSeed])))
			{
				for (int i = 0; i < aSeeds.mCount; i++)
				{
					if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gSlotSeed == i))
						gSlotSeed = i;
				}
				ImGui::EndCombo();
			}
			if (TouchCheckRow("模仿者", &gSlotImitater, ContentWidth()))
			{
			}
			aPreview = SeedName(aSeeds.mItems[gSlotSeed]);		}
		else
		{
			const ZombieCardList& aCards = GetZombieCards();
			if (gSlotSeed < 0 || gSlotSeed >= aCards.mCount)
				gSlotSeed = 0;
			FormatIZCard(aCards.mItems[gSlotSeed], aPreviewBuffer, sizeof(aPreviewBuffer));
			ImGui::SetNextItemWidth(-1.0f);
			if (ImGui::BeginCombo("##izcard", aPreviewBuffer))
			{
				for (int i = 0; i < aCards.mCount; i++)
				{
					char aLabel[192];
					FormatIZCard(aCards.mItems[i], aLabel, sizeof(aLabel));
					if (ImGui::Selectable(aLabel, gSlotSeed == i))
						gSlotSeed = i;
				}
				ImGui::EndCombo();
			}
			aPreview = aPreviewBuffer;
		}

		if (ImGui::Button("应用卡片到该格", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.85f))))
		{
			int* aType = gPvzToolkitBridge.packetType[gSlotIndex];
			int* aImitater = gPvzToolkitBridge.packetImitater[gSlotIndex];
			if (aType != nullptr && aImitater != nullptr)
			{
				if (gSlotKind == 0)
				{
					const SeedTypeList& aSeeds = GetPlantSeeds();
					int aSeed = aSeeds.mItems[gSlotSeed];
					if (gSlotImitater)
					{
						*aType = (int)SeedType::SEED_IMITATER;
						*aImitater = aSeed;
					}
					else
					{
						*aType = aSeed;
						*aImitater = -1;
					}
				}
				else
				{
					const ZombieCardList& aCards = GetZombieCards();
					*aType = aCards.mItems[gSlotSeed];
					*aImitater = -1;
				}
			}
		}
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("→ %s", aPreview);
		ImGui::PopTextWrapPos();

		ImGui::SeparatorText("卡片价格");
		const int aMaxCostIndex = MaxPlantCostIndex();
		const char* aCostKindLabels[2] = { "植物价格", "IZE 僵尸价格" };
		gCostKind = DrawSegmented(aCostKindLabels, aIZE ? 2 : 1, gCostKind);
		if (!aIZE)
			gCostKind = 0;

		if (gCostKind == 0)
		{
			const SeedTypeList& aSeeds = GetPlantSeeds();
			if (gCostIndex < 0 || gCostIndex >= aSeeds.mCount)
				gCostIndex = 0;
			ImGui::SetNextItemWidth(-1.0f);
			if (ImGui::BeginCombo("##costseed", SeedName(aSeeds.mItems[gCostIndex])))
			{
				for (int i = 0; i < aSeeds.mCount && i <= aMaxCostIndex; i++)
				{
					if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gCostIndex == i))
					{
						gCostIndex = i;
						gCostValueDirty = true;
					}
				}
				ImGui::EndCombo();
			}
		}
		else
		{
			const ZombieCardList& aCards = GetZombieCards();
			if (gCostIndex < 0 || gCostIndex >= aCards.mCount)
				gCostIndex = 0;
			char aLabel[192];
			FormatIZCard(aCards.mItems[gCostIndex], aLabel, sizeof(aLabel));
			ImGui::SetNextItemWidth(-1.0f);
			if (ImGui::BeginCombo("##costiz", aLabel))
			{
				for (int i = 0; i < aCards.mCount; i++)
				{
					FormatIZCard(aCards.mItems[i], aLabel, sizeof(aLabel));
					if (ImGui::Selectable(aLabel, gCostIndex == i))
					{
						gCostIndex = i;
						gCostValueDirty = true;
					}
				}
				ImGui::EndCombo();
			}
		}

		int aIndex = (gCostKind == 0 ? GetPlantSeeds().mItems[gCostIndex] : GetZombieCards().mItems[gCostIndex]);
		if (gCostValueDirty)
		{
			int aCurrent = GetCardCost(aIndex);
			if (aCurrent >= 0)
				gCostValue = aCurrent;
			gCostValueDirty = false;
		}
		LabeledInputInt("新价格", &gCostValue);
		if (ImGui::Button("设置价格", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.8f))))
		{
			int aNewCost = gCostValue < 0 ? 0 : (gCostValue > 999999 ? 999999 : gCostValue);
			SetCardCost(aIndex, aNewCost);
			gCostValueDirty = true;
		}
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("当前价 %d", GetCardCost(aIndex));
		ImGui::PopTextWrapPos();
	}

	void DrawFormationTab()
	{
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("强制指定下一轮的 IZE 阵型主题；随机 = 按正常的加权随机规则。");
		ImGui::PopTextWrapPos();
		if (!IsEndlessIZE())
		{
			ImGui::TextDisabled("仅在 IZE 无尽类模式可用。");
			return;
		}
		if (gPvzToolkitBridge.nextIzFormation == nullptr)
		{
			ImGui::TextDisabled("桥接未就绪。");
			return;
		}

		static const char* aNames[] = {
			"随机", "输出", "爆炸", "倾斜", "穿透", "回复", "综合", "控制", "即死"
		};
		int aCurrent = *gPvzToolkitBridge.nextIzFormation;
		int aSelected = aCurrent < 0 ? 0 : (aCurrent > 7 ? 8 : aCurrent + 1);
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##formation", aNames[aSelected]))
		{
			for (int i = 0; i < 9; i++)
			{
				if (ImGui::Selectable(aNames[i], aSelected == i))
					gFormation = i - 1;
			}
			ImGui::EndCombo();
		}

		if (ImGui::Button("应用阵型", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.85f))))
			*gPvzToolkitBridge.nextIzFormation = gFormation;
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("当前 %d", *gPvzToolkitBridge.nextIzFormation);
		ImGui::PopTextWrapPos();

		ImGui::Separator();
		if (ImGui::Button("恢复随机", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.85f))))
			*gPvzToolkitBridge.nextIzFormation = -1;
	}

	void DrawSpawnTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("请先进入关卡。");
			return;
		}

		const int aRows = aBoard->StageHas6Rows() ? 6 : 5;
		if (gSpawnRow >= aRows)
			gSpawnRow = aRows - 1;

		ImGui::SeparatorText("目标");
		const float aSpacing = ImGui::GetStyle().ItemSpacing.x;
		const float aHalf = (ContentWidth() - aSpacing) * 0.5f;
		char aRowLabel[32];
		char aColLabel[32];
		snprintf(aRowLabel, sizeof(aRowLabel), "行 %d", gSpawnRow + 1);
		snprintf(aColLabel, sizeof(aColLabel), "列 %d", gSpawnCol + 1);

		ImGui::SetNextItemWidth(aHalf);
		if (ImGui::BeginCombo("##row", aRowLabel))
		{
			for (int i = 0; i < aRows; i++)
			{
				char aLabel[16];
				snprintf(aLabel, sizeof(aLabel), "行 %d", i + 1);
				if (ImGui::Selectable(aLabel, gSpawnRow == i))
					gSpawnRow = i;
			}
			ImGui::EndCombo();
		}
		ImGui::SameLine();
		ImGui::SetNextItemWidth(aHalf);
		if (ImGui::BeginCombo("##col", aColLabel))
		{
			for (int i = 0; i < 9; i++)
			{
				char aLabel[16];
				snprintf(aLabel, sizeof(aLabel), "列 %d", i + 1);
				if (ImGui::Selectable(aLabel, gSpawnCol == i))
					gSpawnCol = i;
			}
			ImGui::EndCombo();
		}

		const ZombieList& aZombies = GetSpawnableZombies();
		if (gSpawnZombie < 0 || gSpawnZombie >= (int)NUM_ZOMBIE_TYPES)
			gSpawnZombie = (int)ZombieType::ZOMBIE_NORMAL;
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##zombie", ZombieName(gSpawnZombie)))
		{
			for (int i = 0; i < aZombies.mCount; i++)
			{
				int aZombie = aZombies.mItems[i];
				if (ImGui::Selectable(ZombieName(aZombie), gSpawnZombie == aZombie))
					gSpawnZombie = aZombie;
			}
			ImGui::EndCombo();
		}

		const SeedTypeList& aSeeds = GetPlantSeeds();
		if (gSpawnPlant < 0 || gSpawnPlant >= aSeeds.mCount)
			gSpawnPlant = 0;
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##spawnplant", SeedName(aSeeds.mItems[gSpawnPlant])))
		{
			for (int i = 0; i < aSeeds.mCount; i++)
			{
				if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gSpawnPlant == i))
					gSpawnPlant = i;
			}
			ImGui::EndCombo();
		}

		ImGui::SeparatorText("出怪");
		{
			static const char* aSpawnButtons[] = { "出僵尸", "种植物", "IZE 出僵尸", "IZE 种植物" };
			int aClicked = DrawButtonGrid(aSpawnButtons, IsIZE() ? 4 : 2);
			if (aClicked == 0)
				PushToolkitCommand(2, gSpawnRow, gSpawnCol, gSpawnZombie, 0);
			else if (aClicked == 1)
				PushToolkitCommand(1, gSpawnRow, gSpawnCol, aSeeds.mItems[gSpawnPlant], 0);
			else if (aClicked == 2)
				PushToolkitCommand(15, gSpawnCol, gSpawnRow, gSpawnZombie, 0);
			else if (aClicked == 3)
				PushToolkitCommand(14, gSpawnCol, gSpawnRow, aSeeds.mItems[gSpawnPlant], 0);
		}

		ImGui::SeparatorText("场地");
		{
			static const char* aSiteButtons[] = { "召唤僵王", "放梯子", "放墓碑", "放钉耙" };
			int aClicked = DrawButtonGrid(aSiteButtons, 4);
			if (aClicked == 0)
				PushToolkitCommand(5, gSpawnRow, 0, 0, 0);
			else if (aClicked == 1)
				PushToolkitCommand(4, gSpawnRow, gSpawnCol, 0, 0);
			else if (aClicked == 2)
				PushToolkitCommand(3, gSpawnRow, gSpawnCol, 0, 0);
			else if (aClicked == 3)
				PushToolkitCommand(13, gSpawnRow, gSpawnCol, 0, 0);
		}

		ImGui::SeparatorText("清除");
		{
			static const char* aClearButtons[] = { "清僵尸", "清植物", "清场地物件", "清墓碑等" };
			int aClicked = DrawButtonGrid(aClearButtons, 4);
			if (aClicked == 0)
				PushToolkitCommand(6, 0, 0, 0, 0);
			else if (aClicked == 1)
				PushToolkitCommand(7, 0, 0, 0, 0);
			else if (aClicked == 2)
				PushToolkitCommand(8, 0, 0, 0, 0);
			else if (aClicked == 3)
			{
				unsigned int aGraveMask = (1u << GRIDITEM_GRAVESTONE) | (1u << GRIDITEM_LADDER) | (1u << GRIDITEM_RAKE);
				PushToolkitCommand(11, (int)aGraveMask, 0, 0, 0);
			}
		}
	}

	void DrawMiscTab()
	{
		ImGui::SeparatorText("一次性存档操作");
		if (ImGui::Button("解锁全部", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.85f))))
			gPvzToolkitBridge.command = TK_COMMAND_UNLOCK_ALL;
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("50 关、全部模式、金币、商店植物");
		ImGui::PopTextWrapPos();
		if (ImGui::Button("直接过关", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.85f))))
			gPvzToolkitBridge.command = TK_COMMAND_DIRECT_WIN;

		ImGui::SeparatorText("音乐");
		static const char* aMusicNames[] = {
			"-", "草地漫步（白天）", "月下谷物（黑夜）", "水之墓（泳池）", "僵雾墓园（浓雾）",
			"啃食屋顶（屋顶）", "选择你的种子", "疯狂戴夫主题曲", "禅境花园",
			"脑力大战（解谜）", "草坪狂欢（小游戏）", "传送带", "僵王博士（Boss）",
			"草坪上的僵尸", "-"
		};
		int aTuneCount = (int)MusicTune::NUM_MUSIC_TUNES;
		int aTune = gMusicTune;
		if (aTune < 1 || aTune >= aTuneCount)
			aTune = 1;
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##music", aMusicNames[aTune]))
		{
			for (int i = 1; i < aTuneCount && i < 16; i++)
			{
				if (ImGui::Selectable(aMusicNames[i], gMusicTune == i))
					gMusicTune = i;
			}
			ImGui::EndCombo();
		}
		if (ImGui::Button("播放", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.8f))))
			PushToolkitCommand(9, gMusicTune, 0, 0, 0);

		ImGui::SeparatorText("面板");
		if (ImGui::Button("隐藏面板", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.85f))))
			gVisible = false;

		ImGui::Separator();
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("游戏内修改器面板与外部 PC 修改器共用桥接表。");
		ImGui::TextDisabled("桥接 %s v%u 大小 %u", gPvzToolkitBridge.magic, gPvzToolkitBridge.version, gPvzToolkitBridge.size);
		ImGui::PopTextWrapPos();
	}

	// ------------------------------------------------------------------
	// left band: fixed toggle button + live FPS readout
	// ------------------------------------------------------------------

	void DrawLeftBand()
	{
		const OverlayLayout& L = gLayout;
		const float aSpacing = SDL_roundf(L.mFontPx * 0.3f);

		// toggle button
		ImGui::SetNextWindowPos(ImVec2(L.mToggleX, L.mToggleY), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(L.mToggleW, L.mToggleH), ImGuiCond_Always);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGuiWindowFlags aFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings |
			ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus;
		if (ImGui::Begin("##pvz_toolkit_toggle", nullptr, aFlags))
		{
			const ImVec2 aPos = ImGui::GetWindowPos();
			gButtonRect[0] = aPos.x;
			gButtonRect[1] = aPos.y;
			gButtonRect[2] = aPos.x + L.mToggleW;
			gButtonRect[3] = aPos.y + L.mToggleH;

			ImGui::PushStyleColor(ImGuiCol_Button, gVisible ? ImVec4(0.55f, 0.20f, 0.16f, 0.95f) : ImVec4(0.85f, 0.45f, 0.10f, 0.96f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, gVisible ? ImVec4(0.68f, 0.27f, 0.20f, 0.98f) : ImVec4(0.95f, 0.55f, 0.15f, 0.98f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.75f, 0.35f, 0.05f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
			if (ImGui::Button(gVisible ? "关闭" : "修改器", ImVec2(-1.0f, -1.0f)))
				gVisible = !gVisible;
			ImGui::PopStyleColor(4);
		}
		ImGui::End();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();

		// live FPS readout (useful on phones where there is no logcat console)
		if (L.mFpsH > 1.0f)
		{
			ImGui::SetNextWindowPos(ImVec2(L.mFpsX, L.mFpsY), ImGuiCond_Always);
			ImGui::SetNextWindowSize(ImVec2(L.mFpsW, L.mFpsH), ImGuiCond_Always);
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.45f));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 4.0f));
			if (ImGui::Begin("##pvz_toolkit_fps", nullptr, aFlags))
			{
#ifdef __ANDROID__
				AndroidDebug::PerfSnapshot aSnapshot = {};
				AndroidDebug::PerfGetSnapshot(&aSnapshot);
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.72f, 0.30f, 1.0f));
				ImGui::Text("FPS %d", aSnapshot.mFPS);
				ImGui::PopStyleColor();
				ImGui::Text("%.1f ms", aSnapshot.mFrameMs);
				if (L.mFpsH >= L.mFontPx * 3.0f)
					ImGui::TextDisabled("绘制 %.1f", SDL_max(0.0f, (float)(aSnapshot.mDrawMs - aSnapshot.mPresentMs)));
#else
				ImGui::TextDisabled("FPS --");
#endif
			}
			ImGui::End();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();
		}

		(void)aSpacing;
	}

	// ------------------------------------------------------------------
	// main panel
	// ------------------------------------------------------------------

	void DrawTabStrip()
	{
		static const char* sTabs[] = { "作弊", "战场", "卡槽", "阵型", "出怪", "杂项" };
		const int aTabCount = 6;
		const float aSpacing = 4.0f;
		const float aContentW = ContentWidth();
		const float aMinBtnW = ImGui::CalcTextSize("作弊").x + ImGui::GetStyle().FramePadding.x * 2.0f;
		const int aPerRow = (aTabCount * (aMinBtnW + aSpacing) - aSpacing <= aContentW) ? 6 : 3;
		const float aBtnH = SDL_roundf(SDL_max(gLayout.mFontPx * 1.9f, gLayout.mRowH * 0.75f));
		const float aBtnW = (aContentW - (aPerRow - 1) * aSpacing) / aPerRow;

		for (int i = 0; i < aTabCount; i++)
		{
			if (i % aPerRow != 0)
				ImGui::SameLine(0.0f, aSpacing);
			const bool aSelected = gCheatTab == i;
			ImGui::PushStyleColor(ImGuiCol_Button, aSelected ? ImVec4(0.62f, 0.38f, 0.10f, 1.0f) : ImVec4(0.13f, 0.15f, 0.19f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, aSelected ? ImVec4(0.72f, 0.45f, 0.13f, 1.0f) : ImVec4(0.20f, 0.23f, 0.29f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.85f, 0.55f, 0.16f, 1.0f));
			if (aSelected)
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.92f, 0.75f, 1.0f));
			if (ImGui::Button(sTabs[i], ImVec2(aBtnW, aBtnH)))
				gCheatTab = i;
			if (aSelected)
				ImGui::PopStyleColor();
			ImGui::PopStyleColor(3);
		}
	}

	void DrawPanelHeader(bool* theOpen)
	{
		const float aHeaderH = SDL_roundf(gLayout.mRowH * 0.85f);
		const ImVec2 aPos = ImGui::GetCursorScreenPos();
		const float aContentW = ContentWidth();

		const float aTextY = aPos.y + (aHeaderH - ImGui::GetTextLineHeight()) * 0.5f;
		ImGui::SetCursorScreenPos(ImVec2(aPos.x + 4.0f, aTextY));
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.55f, 1.0f));
		ImGui::TextUnformatted("PvZ 修改器");
		ImGui::PopStyleColor();

		const float aBtnW = SDL_min(aContentW * 0.34f, ImGui::CalcTextSize("关闭").x + gLayout.mFontPx * 1.4f);
		ImGui::SetCursorScreenPos(ImVec2(aPos.x + aContentW - aBtnW, aPos.y));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.16f, 0.14f, 1.0f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.58f, 0.22f, 0.18f, 1.0f));
		if (ImGui::Button("关闭", ImVec2(aBtnW, aHeaderH)))
			*theOpen = false;
		ImGui::PopStyleColor(2);

		ImGui::SetCursorScreenPos(ImVec2(aPos.x, aPos.y + aHeaderH + ImGui::GetStyle().ItemSpacing.y));
	}

	void DrawMainWindow()
	{
		const OverlayLayout& L = gLayout;
		bool aOpen = gVisible;

		ImGui::SetNextWindowPos(ImVec2(L.mPanelX, L.mPanelY), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(L.mPanelW, L.mPanelH), ImGuiCond_Always);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.055f, 0.063f, 0.082f, 0.97f));
		ImGuiWindowFlags aFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus;

		if (ImGui::Begin("##pvz_toolkit_panel", &aOpen, aFlags))
		{
			const ImVec2 aPos = ImGui::GetWindowPos();
			const ImVec2 aSize = ImGui::GetWindowSize();
			gPanelRect[0] = aPos.x;
			gPanelRect[1] = aPos.y;
			gPanelRect[2] = aPos.x + aSize.x;
			gPanelRect[3] = aPos.y + aSize.y;

			DrawPanelHeader(&aOpen);
			DrawStatusLine();
			ImGui::Separator();
			DrawTabStrip();
			ImGui::Spacing();

			BeginContentChild("##panel_content");
			switch (gCheatTab)
			{
			case 0: DrawCheatsTab(); break;
			case 1: DrawBattleTab(); break;
			case 2: DrawSlotsTab(); break;
			case 3: DrawFormationTab(); break;
			case 4: DrawSpawnTab(); break;
			default: DrawMiscTab(); break;
			}
			EndContentChild();
		}
		ImGui::End();
		ImGui::PopStyleColor();

		gVisible = aOpen;
	}

} // namespace

namespace PvzToolkitOverlay
{
	void Frame()
	{
		ImGuiContext* aContext = ImGui::GetCurrentContext();
		if (aContext == nullptr)
			return;

		ComputeLayout();
		InitializeFonts(gLayout.mFontPx);
		ApplyStyle();

		ImGuiIO& aIO = ImGui::GetIO();
		aIO.IniFilename = nullptr;			// never drop imgui.ini into the game folder

		ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();

		// Device pixels: the overlay is rendered with SDL's logical presentation
		// disabled (see BeginPixelRender), so ImGui must use the full window
		// size in pixels and a 1:1 framebuffer scale.
		aIO.DisplaySize = ImVec2(gLayout.mOutW, gLayout.mOutH);
		aIO.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

		ImGui::NewFrame();

		// 调试/Automation: PVZ_TOOLKIT_OPEN=1 启动即展开面板, 默认仍然隐藏.
		static bool sEnvChecked = false;
		if (!sEnvChecked)
		{
			sEnvChecked = true;
			const char* aEnv = getenv("PVZ_TOOLKIT_OPEN");
			if (aEnv != nullptr && aEnv[0] == '1')
				gVisible = true;
		}

		if (ImGui::IsKeyPressed(ImGuiKey_F8, false))
			gVisible = !gVisible;

		DrawLeftBand();
		if (gVisible)
			DrawMainWindow();

		ImGui::Render();
	}

	void Toggle()
	{
		gVisible = !gVisible;
	}

	void SetVisible(bool theVisible)
	{
		gVisible = theVisible;
	}

	bool IsVisible()
	{
		return gVisible;
	}

	bool WantsMouseAt(float theX, float theY)
	{
		if (!gLayout.mValid)
			return false;

		float aPixelX = theX;
		float aPixelY = theY;
		LogicalToPixel(theX, theY, aPixelX, aPixelY);

		if (aPixelX >= gButtonRect[0] && aPixelX <= gButtonRect[2] &&
			aPixelY >= gButtonRect[1] && aPixelY <= gButtonRect[3])
		{
			return true;
		}
		if (gVisible &&
			aPixelX >= gPanelRect[0] && aPixelX <= gPanelRect[2] &&
			aPixelY >= gPanelRect[1] && aPixelY <= gPanelRect[3])
		{
			return true;
		}
		return false;
	}

	void ProcessEvent(const SDL_Event* theEvent)
	{
		if (theEvent == nullptr)
			return;

		SDL_Event aEvent = *theEvent;
		if (gLayout.mValid && gLayout.mPixelSpace)
		{
			const float aLogicalW = gLawnApp != nullptr && gLawnApp->mWidth > 0 ? (float)gLawnApp->mWidth : 800.0f;
			const float aLogicalH = gLawnApp != nullptr && gLawnApp->mHeight > 0 ? (float)gLawnApp->mHeight : 600.0f;
			const float aScaleX = gLayout.mGameW / aLogicalW;
			const float aScaleY = gLayout.mGameH / aLogicalH;
			switch (aEvent.type)
			{
			case SDL_EVENT_MOUSE_MOTION:
				aEvent.motion.x = gLayout.mGameX + aEvent.motion.x * aScaleX;
				aEvent.motion.y = gLayout.mGameY + aEvent.motion.y * aScaleY;
				aEvent.motion.xrel *= aScaleX;
				aEvent.motion.yrel *= aScaleY;
				break;
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP:
				aEvent.button.x = gLayout.mGameX + aEvent.button.x * aScaleX;
				aEvent.button.y = gLayout.mGameY + aEvent.button.y * aScaleY;
				break;
			case SDL_EVENT_MOUSE_WHEEL:
				aEvent.wheel.mouse_x = gLayout.mGameX + aEvent.wheel.mouse_x * aScaleX;
				aEvent.wheel.mouse_y = gLayout.mGameY + aEvent.wheel.mouse_y * aScaleY;
				break;
			default:
				break;
			}
		}
		ImGui_ImplSDL3_ProcessEvent(&aEvent);
	}

	void BeginPixelRender(SDL_Renderer* theRenderer)
	{
#ifdef __ANDROID__
		if (theRenderer == nullptr || !gLayout.mPixelSpace)
			return;

		// Draw the overlay without SDL's 800x600 logical presentation so it can
		// cover the whole window, letterbox bars included.
		SDL_SetRenderLogicalPresentation(theRenderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);

		// The game only clears/paints the 4:3 game area.  Repaint the letterbox
		// bars opaque black so stale overlay pixels cannot smear there.
		SDL_SetRenderDrawBlendMode(theRenderer, SDL_BLENDMODE_NONE);
		SDL_SetRenderDrawColor(theRenderer, 0, 0, 0, 255);
		SDL_FRect aRects[4];
		int aRectCount = 0;
		if (gLayout.mGameX > 0.5f)
			aRects[aRectCount++] = SDL_FRect{ 0.0f, 0.0f, gLayout.mGameX, gLayout.mOutH };
		const float aRightX = gLayout.mGameX + gLayout.mGameW;
		if (aRightX < gLayout.mOutW - 0.5f)
			aRects[aRectCount++] = SDL_FRect{ aRightX, 0.0f, gLayout.mOutW - aRightX, gLayout.mOutH };
		if (gLayout.mGameY > 0.5f)
			aRects[aRectCount++] = SDL_FRect{ 0.0f, 0.0f, gLayout.mOutW, gLayout.mGameY };
		const float aBottomY = gLayout.mGameY + gLayout.mGameH;
		if (aBottomY < gLayout.mOutH - 0.5f)
			aRects[aRectCount++] = SDL_FRect{ 0.0f, aBottomY, gLayout.mOutW, gLayout.mOutH - aBottomY };
		for (int i = 0; i < aRectCount; i++)
			SDL_RenderFillRect(theRenderer, &aRects[i]);
		SDL_SetRenderDrawBlendMode(theRenderer, SDL_BLENDMODE_BLEND);
#else
		(void)theRenderer;
#endif
	}

	void EndPixelRender(SDL_Renderer* theRenderer, int theLogicalWidth, int theLogicalHeight)
	{
#ifdef __ANDROID__
		if (theRenderer == nullptr || !gLayout.mPixelSpace)
			return;
		// Restore the game's letterboxed 800x600 presentation for the next frame.
		SDL_SetRenderLogicalPresentation(theRenderer, theLogicalWidth, theLogicalHeight,
			SDL_LOGICAL_PRESENTATION_LETTERBOX);
#else
		(void)theRenderer;
		(void)theLogicalWidth;
		(void)theLogicalHeight;
#endif
	}
} // namespace PvzToolkitOverlay

#endif // _HAS_TOOLKIT_OVERLAY
