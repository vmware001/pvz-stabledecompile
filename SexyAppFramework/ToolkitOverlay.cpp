#include "ToolkitOverlay.h"

#include "LawnApp.h"
#include "Lawn/Board.h"
#include "Lawn/Plant.h"
#include "Lawn/Zombie.h"
#include "Lawn/SeedPacket.h"
#include "Lawn/System/Music.h"
#include "Lawn/System/PlayerInfo.h"
#include "GameConstants.h"
#include "ConstEnums.h"
#include "Sexy.TodLib/TodCommon.h"
#include "SexyAppFramework/Common.h"

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <SDL3/SDL.h>

#ifdef __ANDROID__
#include "SexyAppFramework/platform/android/AndroidDebug.h"
#endif

#include <cmath>
#include <cstdarg>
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

	bool PushToolkitCommand(int theCode, int theA, int theB, int theC, int theD)
	{
		// Same ring buffer the external toolkit uses (game executes one per frame).
		if ((unsigned int)(gPvzToolkitBridge.cmdHead - gPvzToolkitBridge.cmdTail) >= 64)
			return false;

		unsigned int aIndex = gPvzToolkitBridge.cmdHead & 63;
		gPvzToolkitBridge.cmdCode[aIndex] = theCode;
		gPvzToolkitBridge.cmdA[aIndex] = theA;
		gPvzToolkitBridge.cmdB[aIndex] = theB;
		gPvzToolkitBridge.cmdC[aIndex] = theC;
		gPvzToolkitBridge.cmdD[aIndex] = theD;
		gPvzToolkitBridge.cmdHead++;
		return true;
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
		"倭瓜", "高墙", "红眼", "寒冰射手", "双发射手", "大喷菇", "三线射手", "玉米投手",
		"叶子保护伞", "西瓜投手", "忧郁蘑菇", "卷心菜投手", "杨桃",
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
		"寒冰射手僵尸", "双发射手僵尸", "大喷菇僵尸", "三线射手僵尸", "玉米投手僵尸",
		"叶子保护伞僵尸", "西瓜投手僵尸", "忧郁蘑菇僵尸", "卷心菜投手僵尸", "杨桃僵尸",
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
		if (theSlot >= 0 && theSlot < 16)
			aDisplay = gPvzToolkitBridge.packetDisplayType[theSlot];
		if (aDisplay < 0)
		{
			snprintf(theBuffer, theSize, "（空）");
			return;
		}

		int aType = gPvzToolkitBridge.packetType[theSlot] != nullptr ? *gPvzToolkitBridge.packetType[theSlot] : -1;
		if (aType == (int)SeedType::SEED_IMITATER && aDisplay >= 48)
			snprintf(theBuffer, theSize, "模仿者: %s", SeedName(aDisplay - 48));
		else if (IsIZE() && (aDisplay <= 32 || (aType >= (int)SeedType::SEED_ZOMBIE_NORMAL && aType <= (int)SeedType::SEED_ZOMBIE_THREEPEATER_HEAD)))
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
	// game canvas is scaled manually and pinned to the RIGHT edge of the
	// window, so the whole unused area is one black bar on the left side.
	// ------------------------------------------------------------------

	struct OverlayLayout
	{
		bool	mValid = false;
		bool	mPixelSpace = false;
		float	mOutW = 800.0f;
		float	mOutH = 600.0f;
		// game canvas inside the output surface (right-aligned, vertically centred)
		float	mGameX = 0.0f;
		float	mGameY = 0.0f;
		float	mGameW = 800.0f;
		float	mGameH = 600.0f;
		// unused space around the game canvas
		float	mBandLeft = 0.0f;
		float	mBandRight = 0.0f;
		float	mBandTop = 0.0f;
		float	mBandBottom = 0.0f;

		float	mFontPx = 27.0f;
		float	mRowH = 70.0f;			// touch row height
		float	mMargin = 2.0f;

		// left-docked panel (or fixed overlay when there is no side bar)
		bool	mDocked = false;
		float	mPanelX = 0.0f;
		float	mPanelY = 0.0f;
		float	mPanelW = 320.0f;
		float	mPanelH = 600.0f;

		// fixed toggle button shown while the panel is closed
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

	// one-line result/status feedback ("已放置 N 个梯子" ...)
	char gMessage[192] = "";
	double gMessageExpire = 0.0;

	void SetMessage(const char* theFormat, ...)
	{
		va_list aArgs;
		va_start(aArgs, theFormat);
		vsnprintf(gMessage, sizeof(gMessage), theFormat, aArgs);
		va_end(aArgs);
		gMessageExpire = ImGui::GetTime() + 4.0;
	}

	// scroll request produced by the header up/down buttons, consumed by
	// BeginContentChild() on the next frame.
	float gScrollRequestPx = 0.0f;
	bool gResetContentScroll = false;
	int gLastTabShown = -1;

	// ------------------------------------------------------------------
	// Tap-versus-drag gesture state (touch and mouse).
	//
	// A finger press that moves more than kGestureDragThresholdLogical pixels
	// is a scroll, not a click: the pending ImGui press is cancelled (mouse-up
	// is injected while the virtual pointer is parked far away, so the widget
	// under the finger never activates) and the rest of the gesture feeds the
	// scroll offset.  A press that never leaves the threshold on release is a
	// normal click and is forwarded to ImGui untouched.
	//
	// Without this, ImGui's default button behaviour fires "released inside"
	// even after a long drag: swiping the panel toggled whatever checkbox the
	// finger happened to stop on.
	// ------------------------------------------------------------------
	const float kGestureDragThresholdLogical = 12.0f;	// 10-14 px per design
	enum GesturePhase
	{
		GESTURE_NONE = 0,		// no press in flight
		GESTURE_PENDING,		// pressed, still inside the click threshold
		GESTURE_SCROLL,			// drag confirmed; clicks are suppressed until release
	};
	GesturePhase gGesturePhase = GESTURE_NONE;
	float gGestureStartX = 0.0f;		// window pixels
	float gGestureStartY = 0.0f;
	float gGestureLastY = 0.0f;
	bool gGestureInContent = false;		// press started inside the scrollable content child
	float gGestureScrollPx = 0.0f;		// pending scroll delta (pixels), applied by BeginContentChild()
	// Content child rect in window pixels, refreshed every frame in BeginContentChild().
	float gContentRect[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	bool gContentRectValid = false;

	float GestureThresholdPx()
	{
		// 12 logical canvas pixels converted to window pixels (2.4x at 1440p).
		float aScale = 1.0f;
		if (gLayout.mValid && gLayout.mGameH > 0.0f)
			aScale = gLayout.mGameH / 600.0f;
		if (aScale < 1.0f)
			aScale = 1.0f;
		return kGestureDragThresholdLogical * aScale;
	}

	bool GesturePointInContent(float thePixelX, float thePixelY)
	{
		if (!gContentRectValid)
			return false;
		return thePixelX >= gContentRect[0] && thePixelX <= gContentRect[2] &&
			thePixelY >= gContentRect[1] && thePixelY <= gContentRect[3];
	}

	// Drop any press/scroll state, e.g. when the panel is closed mid-gesture.
	void ResetGestureState()
	{
		gGesturePhase = GESTURE_NONE;
		gGestureInContent = false;
		gGestureScrollPx = 0.0f;
	}


	// panel state
	int		gCheatTab = 0;				// 0 资源 1 战场 2 阵型 3 卡槽 4 出怪 5 杂项
	int		gSlotIndex = 0;
	int		gSlotKind = 0;				// 0 = plant card, 1 = IZE zombie card
	int		gSlotSeed = 0;				// index into the active list
	bool	gSlotImitater = false;
	int		gCostKind = 0;
	int		gCostIndex = 0;
	int		gCostValue = 0;
	bool	gCostValueDirty = true;
	int		gFormation = -1;

	// 战场 / 阵型
	int		gBattleRow = 2;				// -1 = all rows
	int		gBattleCol = 4;				// -1 = all columns
	int		gBattleZombie = (int)ZombieType::ZOMBIE_NORMAL;
	int		gBattlePlant = 0;			// index into GetPlantSeeds()
	bool	gBattleImitater = false;
	bool	gQuickLineup = false;		// 快捷布阵模式: auto lily pad / flower pot
	bool	gLineupAutoLily = true;
	bool	gLineupAutoPot = true;
	char	gLineupCode[8192] = "";

	// 出怪
	void FillSpawnList(bool theRandom);
	bool	gSpawnAllowInit = false;
	bool	gSpawnAllow[33] = {};

	// music
	int		gMusicTune = (int)MusicTune::MUSIC_TUNE_DAY_GRASSWALK;

	// Compute the game canvas rect (window pixels) for a given window size.
	// The game is 4:3 and is pinned to the right edge; leftover space becomes
	// one black bar on the left (and centred top/bottom bars if needed).
	void ComputeGameRect(float theOutW, float theOutH, float theLogicalW, float theLogicalH,
		float& theX, float& theY, float& theW, float& theH)
	{
		if (theLogicalW <= 0.0f)
			theLogicalW = 800.0f;
		if (theLogicalH <= 0.0f)
			theLogicalH = 600.0f;

		const float aScale = SDL_min(theOutW / theLogicalW, theOutH / theLogicalH);
		float aW = SDL_roundf(theLogicalW * aScale);
		float aH = SDL_roundf(theLogicalH * aScale);
		if (aW > theOutW)
			aW = theOutW;
		if (aH > theOutH)
			aH = theOutH;

		theX = theOutW - aW;							// flush right
		theY = SDL_roundf((theOutH - aH) * 0.5f);		// centred vertically
		theW = aW;
		theH = aH;
	}

	void ComputeLayout()
	{
		OverlayLayout& L = gLayout;
		bool aPixelSpace = false;
		float aOutW = 800.0f;
		float aOutH = 600.0f;
		float aLogicalW = 800.0f;
		float aLogicalH = 600.0f;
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
				if (gLawnApp != nullptr && gLawnApp->mWidth > 0 && gLawnApp->mHeight > 0)
				{
					aLogicalW = (float)gLawnApp->mWidth;
					aLogicalH = (float)gLawnApp->mHeight;
				}
				ComputeGameRect(aOutW, aOutH, aLogicalW, aLogicalH, aGameX, aGameY, aGameW, aGameH);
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
		L.mMargin = 2.0f;

#ifdef __ANDROID__
		// Font from the real window height: 1440p -> 39 px, 1380p -> 37 px.
		// A narrow left bar (common on 16:9 emulator windows / video-out) gets
		// a reduced but still large font so the layout stays usable.
		const bool aLeftUsable = L.mBandLeft >= 260.0f;
		float aFontPx = SDL_roundf(aOutH * 0.027f);
		if (aFontPx < 26.0f)
			aFontPx = 26.0f;
		if (aFontPx > 40.0f)
			aFontPx = 40.0f;
		if (aLeftUsable && L.mBandLeft < 430.0f && aFontPx > 34.0f)
			aFontPx = 34.0f;
		L.mFontPx = aFontPx;
#else
		L.mFontPx = 13.0f;
#endif
		// Touch rows/buttons are 80-110 px tall at 1440p (the PC toolkit's
		// buttons are ~24 px on a 1080p desktop, so this is finger-sized).
		L.mRowH = SDL_roundf(SDL_clamp(L.mFontPx * 2.6f, 80.0f, 110.0f));

		// Dock the panel into the left bar when it is wide enough; otherwise
		// fall back to a fixed overlay flush against the left edge (documented
		// in ANDROID-PORT-PANEL2.md: < 260 device px side bar => overlap game).
		L.mDocked = L.mBandLeft >= 260.0f;
		if (L.mDocked)
		{
			L.mPanelX = L.mMargin;
			L.mPanelW = SDL_max(200.0f, L.mBandLeft - L.mMargin * 2.0f);
			L.mPanelY = L.mMargin;
			L.mPanelH = SDL_max(200.0f, aOutH - L.mMargin * 2.0f);
		}
		else
		{
			L.mPanelW = SDL_clamp(aOutW * 0.36f, 300.0f, 560.0f);
			if (L.mPanelW > aOutW - 8.0f)
				L.mPanelW = aOutW - 8.0f;
			L.mPanelX = 4.0f;
			L.mPanelY = 4.0f;
			L.mPanelH = SDL_max(200.0f, aOutH - 8.0f);
		}

		// Toggle button (only visible while the panel is closed): horizontally
		// centred in the left bar; when there is no bar, top-left over the game.
		if (L.mBandLeft >= 120.0f)
		{
			L.mToggleW = SDL_min(L.mBandLeft - 8.0f, SDL_max(160.0f, L.mFontPx * 5.5f));
			L.mToggleX = (L.mBandLeft - L.mToggleW) * 0.5f;
		}
		else
		{
			L.mToggleW = SDL_min(200.0f, aOutW * 0.24f);
			L.mToggleX = 4.0f;
		}
		L.mToggleH = L.mRowH;
		L.mToggleY = SDL_roundf(aOutH * 0.5f - L.mToggleH * 0.5f);

		L.mFpsX = L.mToggleX;
		L.mFpsW = L.mToggleW;
		L.mFpsY = L.mToggleY + L.mToggleH + SDL_roundf(L.mFontPx * 0.4f);
		L.mFpsH = SDL_roundf(L.mFontPx * 4.6f);

#ifndef __ANDROID__
		// Keep a sane desktop placement if this file is ever compiled for
		// Windows again (it is Android-only today).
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
		const float aPadY = SDL_max(6.0f, SDL_roundf(aFontPx * 0.30f));

		aStyle.WindowPadding = ImVec2(4.0f, 4.0f);
		aStyle.FramePadding = ImVec2(ImGui::GetStyle().FramePadding.x, aPadY);
		aStyle.FramePadding.x = SDL_max(8.0f, SDL_roundf(aFontPx * 0.32f));
		aStyle.ItemSpacing = ImVec2(5.0f, 5.0f);
		aStyle.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
		aStyle.CellPadding = ImVec2(6.0f, 6.0f);
		aStyle.ScrollbarSize = SDL_max(26.0f, SDL_roundf(aFontPx * 0.92f));
		aStyle.GrabMinSize = SDL_max(30.0f, SDL_roundf(aFontPx * 1.2f));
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
		// Release semantics, not IsItemClicked(): IsItemClicked() fires on the
		// mouse-down frame, which toggled the row the moment a finger landed on it
		// even if the same gesture then turned into a scroll drag.  InvisibleButton
		// returns true on release-inside, and the gesture state machine cancels the
		// press (mouse-up injected with an invalid pointer position) as soon as the
		// finger moves past the drag threshold.
		const bool aClicked = ImGui::InvisibleButton("##row", ImVec2(theWidth, aH));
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
		const float aBox = SDL_roundf(aFontPx * 0.88f);
		const float aLeftPad = SDL_roundf(aFontPx * 0.28f);
		const float aGap = SDL_roundf(aFontPx * 0.16f);
		const float aBoxX = aPos.x + aLeftPad;
		const float aBoxY = aPos.y + (aH - aBox) * 0.5f;
		aDraw->AddRect(ImVec2(aBoxX, aBoxY), ImVec2(aBoxX + aBox, aBoxY + aBox),
			*theValue ? kAccent : IM_COL32(120, 132, 152, 255), 3.0f, 0, 2.0f);
		if (*theValue)
			aDraw->AddRectFilled(ImVec2(aBoxX + 4.0f, aBoxY + 4.0f),
				ImVec2(aBoxX + aBox - 4.0f, aBoxY + aBox - 4.0f), kAccent, 2.0f);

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
		const float aPrefix = SDL_roundf(aFontPx * 0.28f) + SDL_roundf(aFontPx * 0.88f) +
			SDL_roundf(aFontPx * 0.16f);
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

	// Button wrapper used by the tabs (single place for shared sizing/logging).
	bool LoggedButton(const char* theLabel, ImVec2 theSize = ImVec2(0.0f, 0.0f))
	{
		return ImGui::Button(theLabel, theSize);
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
				if (LoggedButton(theLabels[i], ImVec2(aColW, aBtnH)))
					aClicked = i;
				ImGui::SameLine();
				if (LoggedButton(theLabels[i + 1], ImVec2(aColW, aBtnH)))
					aClicked = i + 1;
				i += 2;
			}
			else
			{
				if (LoggedButton(theLabels[i], ImVec2(-1.0f, aBtnH)))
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

		// Each tab shares this child window; start a newly opened tab at the top.
		if (gResetContentScroll)
		{
			ImGui::SetScrollY(0.0f);
			gResetContentScroll = false;
		}

		// Scroll requests from the header buttons (▲ / ▼).
		if (gScrollRequestPx != 0.0f)
		{
			float aTarget = ImGui::GetScrollY() + gScrollRequestPx;
			const float aMax = ImGui::GetScrollMaxY();
			if (aTarget < 0.0f)
				aTarget = 0.0f;
			if (aTarget > aMax)
				aTarget = aMax;
			ImGui::SetScrollY(aTarget);
			gScrollRequestPx = 0.0f;
		}

		// Drag-to-scroll delta accumulated by the gesture state machine in
		// ProcessEvent() (finger/mouse drags over the content, past the click
		// threshold).  ImGui's own mouse state intentionally does not drive this:
		// the press is cancelled from ImGui's point of view once the drag starts.
		if (gGestureScrollPx != 0.0f)
		{
			float aTarget = ImGui::GetScrollY() + gGestureScrollPx;
			const float aMax = ImGui::GetScrollMaxY();
			if (aTarget < 0.0f)
				aTarget = 0.0f;
			if (aTarget > aMax)
				aTarget = aMax;
			ImGui::SetScrollY(aTarget);
			gGestureScrollPx = 0.0f;
		}

		// Remember the content rect (window pixels) so ProcessEvent() can tell a
		// press inside the scrollable area (drag = scroll) apart from a press on
		// the header/tabs (drag = click suppression only, no scrolling).
		{
			const ImVec2 aPos = ImGui::GetWindowPos();
			const ImVec2 aSize = ImGui::GetWindowSize();
			gContentRect[0] = aPos.x;
			gContentRect[1] = aPos.y;
			gContentRect[2] = aPos.x + aSize.x;
			gContentRect[3] = aPos.y + aSize.y;
			gContentRectValid = true;
		}
	}

	void EndContentChild()
	{
		ImGui::EndChild();
	}

	// ------------------------------------------------------------------
	// shared small controls
	// ------------------------------------------------------------------

	void LabeledInputInt(const char* theLabel, int* theValue)
	{
		// Several labeled inputs share the same window: give the inner widget a
		// unique ID stack entry or ImGui shows the "conflicting ID" assert.
		ImGui::PushID(theLabel);
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(theLabel);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::InputInt("##value", theValue);
		ImGui::PopID();
	}

	bool BigButton(const char* theLabel)
	{
		return LoggedButton(theLabel, ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.85f)));
	}

	void DrawStatusLine()
	{
		if (gLawnApp == nullptr)
		{
			ImGui::TextDisabled("未获取到游戏状态。");
			return;
		}

		const int aMode = (int)gLawnApp->mGameMode;
		Board* aBoard = GetBoard();
		ImGui::PushTextWrapPos(0.0f);
		if (aBoard == nullptr)
		{
			ImGui::Text("模式 %d   场景：菜单", aMode);
		}
		else
		{
			ImGui::Text("模式 %d   关卡 %d", aMode, aBoard->mLevel);
			ImGui::Text("阳光 %d   金币 %d",
				gPvzToolkitBridge.sun != nullptr ? *gPvzToolkitBridge.sun : -1,
				gPvzToolkitBridge.money != nullptr ? *gPvzToolkitBridge.money : -1);
		}
		if (gMessage[0] != 0 && ImGui::GetTime() < gMessageExpire)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.72f, 0.30f, 1.0f));
			ImGui::TextWrapped("%s", gMessage);
			ImGui::PopStyleColor();
		}
		ImGui::PopTextWrapPos();
	}

	// ------------------------------------------------------------------
	// tab: 资源 (PC: 资源)
	// ------------------------------------------------------------------

	void DrawResourceTab()
	{
		Board* aBoard = GetBoard();

		ImGui::SeparatorText("数值");
		int aSun = gPvzToolkitBridge.sun != nullptr ? *gPvzToolkitBridge.sun : 0;
		LabeledInputInt("阳光", &aSun);
		if (gPvzToolkitBridge.sun != nullptr && aSun != *gPvzToolkitBridge.sun)
			*gPvzToolkitBridge.sun = aSun < 0 ? 0 : aSun;
		if (BigButton("+1000 阳光") && gPvzToolkitBridge.sun != nullptr)
			*gPvzToolkitBridge.sun += 1000;

		int aCoins = gPvzToolkitBridge.money != nullptr ? *gPvzToolkitBridge.money : 0;
		LabeledInputInt("金币", &aCoins);
		if (gPvzToolkitBridge.money != nullptr && aCoins != *gPvzToolkitBridge.money)
			*gPvzToolkitBridge.money = aCoins < 0 ? 0 : aCoins;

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

		int aModeWrite = gPvzToolkitBridge.gameMode != nullptr ? *gPvzToolkitBridge.gameMode : (int)gLawnApp->mGameMode;
		LabeledInputInt("游戏模式", &aModeWrite);
		if (gPvzToolkitBridge.gameMode != nullptr && aModeWrite != *gPvzToolkitBridge.gameMode)
			*gPvzToolkitBridge.gameMode = aModeWrite;

		ImGui::SeparatorText("开卡 / 收集");
		static const CheatDef sEconomyCheats[] = {
			{ "自动收集", TK_CHEAT_AUTO_COLLECT, 0 },
			{ "不掉战利品", TK_CHEAT_NO_LOOT, 0 },
			{ "免费用卡", TK_CHEAT_FREE_PLANT, 0 },
			{ "随意放置", TK_CHEAT_PLANT_ANYWHERE, 0 },
			{ "无缝传送", TK_CHEAT_FAST_BELT, 0 },
			{ "连续铲子", TK_CHEAT_LOCK_SHOVEL, 0 },
			{ "解锁阳光", TK_CHEAT_UNLOCK_SUN, 0 },
		};
		static const CheatGroup sEconomyGroup[] = {
			{ "经济 / 种植", sEconomyCheats, (int)(sizeof(sEconomyCheats) / sizeof(sEconomyCheats[0])) },
		};
		DrawCheatGroups(sEconomyGroup, 1);
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("自动收集在 Android 上默认开启，可在此手动关闭。");
		ImGui::PopTextWrapPos();

		ImGui::SeparatorText("一次性操作");
		{
			static const char* aButtons[] = { "杀光僵尸", "清空植物", "通关存档", "直接过关" };
			int aClicked = DrawButtonGrid(aButtons, 4);
			if (aClicked == 0)
			{
				PushToolkitCommand(6, 0, 0, 0, 0);
				SetMessage("已清空僵尸");
			}
			else if (aClicked == 1)
			{
				PushToolkitCommand(7, 0, 0, 0, 0);
				SetMessage("已清空植物");
			}
			else if (aClicked == 2)
			{
				gPvzToolkitBridge.command = TK_COMMAND_UNLOCK_ALL;
				SetMessage("已发送通关存档命令");
			}
			else if (aClicked == 3)
			{
				gPvzToolkitBridge.command = TK_COMMAND_DIRECT_WIN;
				SetMessage("已发送直接过关命令");
			}
		}
		ImGui::SeparatorText("棋盘");
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("请先进入或读取关卡。");
			return;
		}
		ImGui::PushTextWrapPos(0.0f);
		ImGui::Text("行数 %d   列数 9   IZE %s", aBoard->StageHas6Rows() ? 6 : 5, IsIZE() ? "是" : "否");
		ImGui::Text("泳池 %s   屋顶 %s", aBoard->StageHasPool() ? "是" : "否", aBoard->StageHasRoof() ? "是" : "否");
		ImGui::Text("场上植物 %d", gPvzToolkitBridge.plantCount);
		ImGui::Text("调试文字");
		ImGui::PopTextWrapPos();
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
	}

	// ------------------------------------------------------------------
	// tab: 战场 (PC: 战场)
	// ------------------------------------------------------------------

	void PushPlantAt(int theRow, int theCol, int theSeed, int theImitater)
	{
		if (IsIZE())
			PushToolkitCommand(14, theCol, theRow, theSeed, 0);
		else
			PushToolkitCommand(1, theRow, theCol, theSeed, theImitater);
	}

	void PutBaseAt(int theRow, int theCol)
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
			return;
		if (aBoard->StageHasRoof())
			PushToolkitCommand(1, theRow, theCol, (int)SeedType::SEED_FLOWERPOT, 0);
		else if (aBoard->StageHasPool() && (theRow == 2 || theRow == 3))
			PushToolkitCommand(1, theRow, theCol, (int)SeedType::SEED_LILYPAD, 0);
	}

	void PlantSelected()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			SetMessage("请先进入关卡");
			return;
		}
		const SeedTypeList& aSeeds = GetPlantSeeds();
		if (gBattlePlant < 0 || gBattlePlant >= aSeeds.mCount)
			gBattlePlant = 0;
		const int aSeed = aSeeds.mItems[gBattlePlant];
		const int aRows = aBoard->StageHas6Rows() ? 6 : 5;
		const int aRowStart = gBattleRow < 0 ? 0 : gBattleRow;
		const int aRowEnd = gBattleRow < 0 ? aRows : gBattleRow + 1;
		const int aColStart = gBattleCol < 0 ? 0 : gBattleCol;
		// 玉米加农炮占两列且不种在第九列（与 PC 修改器一致）
		const bool aCannon = (aSeed == 47);
		const int aColEnd = gBattleCol < 0 ? (aCannon ? 8 : 9) : gBattleCol + 1;
		const int aColStep = aCannon ? 2 : 1;

		int aPlaced = 0;
		for (int r = aRowStart; r < aRowEnd; r++)
		{
			for (int c = aColStart; c < aColEnd; c += aColStep)
			{
				if (gQuickLineup && gBattleRow >= 0 && gBattleCol >= 0)
					PutBaseAt(r, c);
				PushPlantAt(r, c, aSeed, gBattleImitater ? 1 : 0);
				aPlaced++;
			}
		}
		SetMessage("已种下 %d 棵 %s", aPlaced, SeedName(aSeed));
	}

	void PutRowBase(int theBaseSeed)
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			SetMessage("请先进入关卡");
			return;
		}
		const int aRows = aBoard->StageHas6Rows() ? 6 : 5;
		const int aRow = gBattleRow < 0 ? 0 : gBattleRow;
		int aCount = 0;
		for (int r = aRow; r < (gBattleRow < 0 ? aRows : aRow + 1); r++)
		{
			for (int c = 0; c < 9; c++)
			{
				PushToolkitCommand(1, r, c, theBaseSeed, 0);
				aCount++;
			}
		}
		SetMessage("已放置 %d 个%s", aCount, SeedName(theBaseSeed));
	}

	void DrawBattleTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("请先进入关卡。");
			return;
		}

		const int aRows = aBoard->StageHas6Rows() ? 6 : 5;
		if (gBattleRow >= aRows)
			gBattleRow = aRows - 1;

		ImGui::SeparatorText("目标行列");
		const float aSpacing = ImGui::GetStyle().ItemSpacing.x;
		const float aHalf = (ContentWidth() - aSpacing) * 0.5f;
		char aRowLabel[32];
		char aColLabel[32];
		snprintf(aRowLabel, sizeof(aRowLabel), gBattleRow < 0 ? "所有行" : "行 %d", gBattleRow + 1);
		snprintf(aColLabel, sizeof(aColLabel), gBattleCol < 0 ? "所有列" : "列 %d", gBattleCol + 1);

		ImGui::SetNextItemWidth(aHalf);
		if (ImGui::BeginCombo("##row", aRowLabel))
		{
			if (ImGui::Selectable("所有行", gBattleRow < 0))
				gBattleRow = -1;
			for (int i = 0; i < aRows; i++)
			{
				char aLabel[16];
				snprintf(aLabel, sizeof(aLabel), "行 %d", i + 1);
				if (ImGui::Selectable(aLabel, gBattleRow == i))
					gBattleRow = i;
			}
			ImGui::EndCombo();
		}
		ImGui::SameLine();
		ImGui::SetNextItemWidth(aHalf);
		if (ImGui::BeginCombo("##col", aColLabel))
		{
			if (ImGui::Selectable("所有列", gBattleCol < 0))
				gBattleCol = -1;
			for (int i = 0; i < 9; i++)
			{
				char aLabel[16];
				snprintf(aLabel, sizeof(aLabel), "列 %d", i + 1);
				if (ImGui::Selectable(aLabel, gBattleCol == i))
					gBattleCol = i;
			}
			ImGui::EndCombo();
		}

		ImGui::SeparatorText("植物");
		const SeedTypeList& aSeeds = GetPlantSeeds();
		if (gBattlePlant < 0 || gBattlePlant >= aSeeds.mCount)
			gBattlePlant = 0;
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##battleplant", SeedName(aSeeds.mItems[gBattlePlant])))
		{
			for (int i = 0; i < aSeeds.mCount; i++)
			{
				if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gBattlePlant == i))
					gBattlePlant = i;
			}
			ImGui::EndCombo();
		}
		if (TouchCheckRow("模仿者", &gBattleImitater, ContentWidth()))
		{
		}
		{
			static const char* aButtons[] = { "种植物", "IZE 种植物" };
			int aClicked = DrawButtonGrid(aButtons, IsIZE() ? 2 : 1);
			if (aClicked == 0 || aClicked == 1)
				PlantSelected();
		}

		ImGui::SeparatorText("僵尸");
		const ZombieList& aZombies = GetSpawnableZombies();
		if (gBattleZombie < 0 || gBattleZombie >= (int)NUM_ZOMBIE_TYPES)
			gBattleZombie = (int)ZombieType::ZOMBIE_NORMAL;
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##battlezombie", ZombieName(gBattleZombie)))
		{
			for (int i = 0; i < aZombies.mCount; i++)
			{
				int aZombie = aZombies.mItems[i];
				if (ImGui::Selectable(ZombieName(aZombie), gBattleZombie == aZombie))
					gBattleZombie = aZombie;
			}
			ImGui::EndCombo();
		}
		{
			int aPlaced = 0;
			static const char* aButtons[] = { "出僵尸", "IZE 出僵尸" };
			int aClicked = DrawButtonGrid(aButtons, IsIZE() ? 2 : 1);
			if (aClicked == 0 || aClicked == 1)
			{
				const int aRowStart = gBattleRow < 0 ? 0 : gBattleRow;
				const int aRowEnd = gBattleRow < 0 ? aRows : gBattleRow + 1;
				const int aColStart = gBattleCol < 0 ? 0 : gBattleCol;
				const int aColEnd = gBattleCol < 0 ? 9 : gBattleCol + 1;
				for (int r = aRowStart; r < aRowEnd; r++)
				{
					for (int c = aColStart; c < aColEnd; c++)
					{
						if (IsIZE())
							PushToolkitCommand(15, c, r, gBattleZombie, 0);
						else
							PushToolkitCommand(2, r, c, gBattleZombie, 0);
						aPlaced++;
					}
				}
				SetMessage("已放出 %d 只 %s", aPlaced, ZombieName(gBattleZombie));
			}
		}

		ImGui::SeparatorText("场地");
		{
			static const char* aSiteButtons[] = { "召唤僵王", "搭梯子", "冒墓碑", "放钉耙" };
			int aClicked = DrawButtonGrid(aSiteButtons, 4);
			const int aRow = gBattleRow < 0 ? 0 : gBattleRow;
			const int aCol = gBattleCol < 0 ? 0 : gBattleCol;
			if (aClicked == 0)
			{
				PushToolkitCommand(5, aRow, 0, 0, 0);
				SetMessage("已召唤僵王");
			}
			else if (aClicked == 1)
			{
				PushToolkitCommand(4, aRow, aCol, 0, 0);
				SetMessage("已放置梯子");
			}
			else if (aClicked == 2)
			{
				PushToolkitCommand(3, aRow, aCol, 0, 0);
				SetMessage("已放置墓碑");
			}
			else if (aClicked == 3)
			{
				PushToolkitCommand(13, aRow, aCol, 0, 0);
				SetMessage("已放置钉耙");
			}
		}

		ImGui::SeparatorText("清除");
		{
			static const char* aClearButtons[] = { "清僵尸", "清植物", "清场地物件", "清墓碑等" };
			int aClicked = DrawButtonGrid(aClearButtons, 4);
			if (aClicked == 0)
			{
				PushToolkitCommand(6, 0, 0, 0, 0);
				SetMessage("已清空僵尸");
			}
			else if (aClicked == 1)
			{
				PushToolkitCommand(7, 0, 0, 0, 0);
				SetMessage("已清空植物");
			}
			else if (aClicked == 2)
			{
				PushToolkitCommand(8, 0, 0, 0, 0);
				SetMessage("已清空场地物件");
			}
			else if (aClicked == 3)
			{
				unsigned int aGraveMask = (1u << GRIDITEM_GRAVESTONE) | (1u << GRIDITEM_LADDER) | (1u << GRIDITEM_RAKE);
				PushToolkitCommand(11, (int)aGraveMask, 0, 0, 0);
				SetMessage("已清除墓碑/梯子/钉耙");
			}
		}

		ImGui::SeparatorText("作弊开关");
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
		};
		static const CheatGroup sGroups[] = {
			{ "植物 / 僵尸", sPlantCheats, (int)(sizeof(sPlantCheats) / sizeof(sPlantCheats[0])) },
			{ "僵尸行为", sZombieCheats, (int)(sizeof(sZombieCheats) / sizeof(sZombieCheats[0])) },
		};
		DrawCheatGroups(sGroups, (int)(sizeof(sGroups) / sizeof(sGroups[0])));

		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("小推车：PC 版独有，桥接表未提供该字段。");
		ImGui::PopTextWrapPos();
	}

	// ------------------------------------------------------------------
	// tab: 阵型 (PC: 阵型)
	// ------------------------------------------------------------------

	void SmartLadder(bool theImitaterOnly)
	{
		int aCount = 0;
		for (int i = 0; i < gPvzToolkitBridge.plantCount; i++)
		{
			if (gPvzToolkitBridge.plantType[i] != (int)SeedType::SEED_PUMPKINSHELL)
				continue;
			if (gPvzToolkitBridge.plantCol[i] <= 0)
				continue;
			if (theImitaterOnly && gPvzToolkitBridge.plantImitater[i] == 0)
				continue;
			PushToolkitCommand(4, gPvzToolkitBridge.plantRow[i], gPvzToolkitBridge.plantCol[i], 0, 0);
			aCount++;
		}
		SetMessage("智能搭梯：%d 个南瓜头", aCount);
	}

	void AppendLineupText(size_t& theUsed, const char* theText)
	{
		if (theUsed >= sizeof(gLineupCode) - 1)
			return;
		int aWritten = snprintf(gLineupCode + theUsed, sizeof(gLineupCode) - theUsed, "%s", theText);
		if (aWritten <= 0)
			return;
		theUsed += (size_t)aWritten;
		if (theUsed >= sizeof(gLineupCode))
			theUsed = sizeof(gLineupCode) - 1;
	}

	void CaptureLineup()
	{
		gLineupCode[0] = 0;
		size_t aUsed = 0;
		AppendLineupText(aUsed, "PVZLINEUP1\n");
		char aLine[128];
		for (int i = 0; i < gPvzToolkitBridge.plantCount; i++)
		{
			snprintf(aLine, sizeof(aLine), "P,%d,%d,%d,%d,%d\n",
				gPvzToolkitBridge.plantType[i], gPvzToolkitBridge.plantRow[i],
				gPvzToolkitBridge.plantCol[i], gPvzToolkitBridge.plantImitater[i] != 0 ? 1 : 0,
				gPvzToolkitBridge.plantAwake[i] != 0 ? 1 : 0);
			AppendLineupText(aUsed, aLine);
		}
		for (int i = 0; i < gPvzToolkitBridge.gridItemCount; i++)
		{
			snprintf(aLine, sizeof(aLine), "G,%d,%d,%d\n",
				gPvzToolkitBridge.gridItemType[i], gPvzToolkitBridge.gridItemRow[i],
				gPvzToolkitBridge.gridItemCol[i]);
			AppendLineupText(aUsed, aLine);
		}
		SetMessage("已获取阵型代码（植物 %d / 场地 %d）",
			gPvzToolkitBridge.plantCount, gPvzToolkitBridge.gridItemCount);
	}

	void ApplyLineup()
	{
		if (strncmp(gLineupCode, "PVZLINEUP1", 10) != 0)
		{
			SetMessage("阵型代码格式不对（应以 PVZLINEUP1 开头）");
			return;
		}

		PushToolkitCommand(7, 0, 0, 0, 0);			// clear plants
		PushToolkitCommand(8, 0, 0, 0, 0);			// clear grid items

		// Parse a copy: the editable text box must stay intact for the user.
		static char sParseBuffer[8192];
		strncpy(sParseBuffer, gLineupCode, sizeof(sParseBuffer) - 1);
		sParseBuffer[sizeof(sParseBuffer) - 1] = 0;

		int aPlants = 0;
		int aItems = 0;
		char* aLine = sParseBuffer;
		while (aLine != nullptr && *aLine != 0)
		{
			char* aNext = strchr(aLine, '\n');
			if (aNext != nullptr)
			{
				*aNext = 0;
				aNext++;
			}
			if (aLine[0] == 'P' && aLine[1] == ',')
			{
				int aType = 0, aRow = 0, aCol = 0, aImi = 0, aAwake = 1;
				if (sscanf(aLine + 2, "%d,%d,%d,%d,%d", &aType, &aRow, &aCol, &aImi, &aAwake) == 5)
				{
					if (IsIZE())
						PushToolkitCommand(14, aCol, aRow, aType, 0);
					else
						PushToolkitCommand(1, aRow, aCol, aType, aImi);
					if (aAwake == 0)
						PushToolkitCommand(12, aRow, aCol, 1, 0);
					aPlants++;
				}
			}
			else if (aLine[0] == 'G' && aLine[1] == ',')
			{
				int aType = 0, aRow = 0, aCol = 0;
				if (sscanf(aLine + 2, "%d,%d,%d", &aType, &aRow, &aCol) == 3)
				{
					if (aType == GRIDITEM_GRAVESTONE)
						PushToolkitCommand(3, aRow, aCol, 0, 0);
					else if (aType == GRIDITEM_LADDER)
						PushToolkitCommand(4, aRow, aCol, 0, 0);
					else if (aType == GRIDITEM_RAKE)
						PushToolkitCommand(13, aRow, aCol, 0, 0);
					aItems++;
				}
			}
			aLine = aNext;
		}
		SetMessage("已布置阵型：植物 %d / 场地 %d", aPlants, aItems);
	}

	void DrawFormationTab()
	{
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("与 PC 修改器一致：快捷布阵模式、智能搭梯、水路睡莲/屋顶花盆、重置场地、阵型代码。");
		ImGui::PopTextWrapPos();

		ImGui::SeparatorText("快捷布阵");
		if (TouchCheckRow("快捷布阵模式（自动铺底）", &gQuickLineup, ContentWidth()))
		{
		}
		if (TouchCheckRow("水路自动铺睡莲", &gLineupAutoLily, ContentWidth()))
		{
		}
		if (TouchCheckRow("屋顶自动铺花盆", &gLineupAutoPot, ContentWidth()))
		{
		}

		{
			static const char* aButtons[] = { "睡莲铺满行", "花盆铺满行" };
			int aClicked = DrawButtonGrid(aButtons, 2);
			if (aClicked == 0)
			{
				if (GetBoard() != nullptr && GetBoard()->StageHasPool())
					PutRowBase((int)SeedType::SEED_LILYPAD);
				else
					SetMessage("当前关卡没有水路");
			}
			else if (aClicked == 1)
			{
				if (GetBoard() != nullptr && GetBoard()->StageHasRoof())
					PutRowBase((int)SeedType::SEED_FLOWERPOT);
				else
					SetMessage("当前关卡不是屋顶");
			}
		}

		{
			static const char* aButtons[] = { "智能搭梯", "仅模仿者南瓜头搭梯", "重置场地" };
			int aClicked = DrawButtonGrid(aButtons, 3);
			if (aClicked == 0)
				SmartLadder(false);
			else if (aClicked == 1)
				SmartLadder(true);
			else if (aClicked == 2)
			{
				PushToolkitCommand(7, 0, 0, 0, 0);
				PushToolkitCommand(8, 0, 0, 0, 0);
				SetMessage("已重置场地（清空植物与场地物件）");
			}
		}
		if (BigButton("切换场地背景"))
		{
			PushToolkitCommand(10, 0, 0, 0, 0);
			SetMessage("已切换场地背景");
		}

		ImGui::SeparatorText("指定下一关 IZE 阵型");
		if (!IsEndlessIZE())
			ImGui::TextDisabled("仅在 IZE 无尽类模式可用。");
		else if (gPvzToolkitBridge.nextIzFormation == nullptr)
			ImGui::TextDisabled("桥接未就绪。");
		else
		{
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
			if (BigButton("应用阵型"))
				*gPvzToolkitBridge.nextIzFormation = gFormation;
			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextDisabled("当前 %d（随机 = -1）", *gPvzToolkitBridge.nextIzFormation);
			ImGui::PopTextWrapPos();
			if (BigButton("恢复随机"))
				*gPvzToolkitBridge.nextIzFormation = -1;
		}

		ImGui::SeparatorText("阵型代码");
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("格式：首行 PVZLINEUP1；P,植物,行,列,模仿者,唤醒；G,物件,行,列");
		ImGui::PopTextWrapPos();
		ImGui::InputTextMultiline("##lineup", gLineupCode, sizeof(gLineupCode),
			ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 3.0f)));
		{
			static const char* aButtons[] = { "获取代码", "复制导出", "粘贴导入", "布置阵型" };
			int aClicked = DrawButtonGrid(aButtons, 4);
			if (aClicked == 0)
			{
				CaptureLineup();
			}
			else if (aClicked == 1)
			{
				if (gLineupCode[0] == 0)
					CaptureLineup();
				if (SDL_SetClipboardText(gLineupCode))
					SetMessage("阵型代码已复制到剪贴板");
				else
					SetMessage("复制失败");
			}
			else if (aClicked == 2)
			{
				char* aClip = SDL_GetClipboardText();
				if (aClip != nullptr)
				{
					strncpy(gLineupCode, aClip, sizeof(gLineupCode) - 1);
					gLineupCode[sizeof(gLineupCode) - 1] = 0;
					SDL_free(aClip);
					SetMessage("已从剪贴板粘贴");
				}
				else
					SetMessage("剪贴板为空");
			}
			else if (aClicked == 3)
				ApplyLineup();
		}
	}

	// ------------------------------------------------------------------
	// tab: 卡槽 (PC: 卡槽)
	// ------------------------------------------------------------------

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
		const float aTouchRowH = SDL_roundf(gLayout.mRowH * 0.62f);

		if (ImGui::BeginTable("##slots", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit))
		{
			ImGui::TableSetupColumn("格", ImGuiTableColumnFlags_WidthFixed, SDL_roundf(gLayout.mFontPx * 1.5f));
			ImGui::TableSetupColumn("卡片", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("价格", ImGuiTableColumnFlags_WidthFixed, SDL_roundf(gLayout.mFontPx * 2.6f));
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

		ImGui::SeparatorText("换卡片并改价");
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
			TouchCheckRow("模仿者", &gSlotImitater, ContentWidth());
			aPreview = SeedName(aSeeds.mItems[gSlotSeed]);
		}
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

		int aCardCost = gPvzToolkitBridge.packetCost[gSlotIndex];
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted("新价格");
		ImGui::SameLine();
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::InputInt("##slotcost", &aCardCost);
		if (LoggedButton("换卡片并改价", ImVec2(-1.0f, SDL_roundf(gLayout.mRowH * 0.9f))))
		{
			int* aType = gPvzToolkitBridge.packetType[gSlotIndex];
			int* aImitater = gPvzToolkitBridge.packetImitater[gSlotIndex];
			if (aType != nullptr && aImitater != nullptr)
			{
				// Cost table index == card's "seed" number for both plant cards
				// and IZE plant-numbered zombie cards (PC toolkit does the same).
				int aCostIndex = 0;
				if (gSlotKind == 0)
				{
					const SeedTypeList& aSeeds = GetPlantSeeds();
					int aSeed = aSeeds.mItems[gSlotSeed];
					aCostIndex = aSeed;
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
					aCostIndex = aCards.mItems[gSlotSeed];
					*aType = aCostIndex;
					*aImitater = -1;
				}
				SetCardCost(aCostIndex, aCardCost < 0 ? 0 : aCardCost);
				SetMessage("第 %d 格已换成 %s（价格 %d）", gSlotIndex + 1, aPreview, aCardCost);
			}
		}
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("→ %s", aPreview);
		ImGui::TextDisabled("当前价 %d", gPvzToolkitBridge.packetCost[gSlotIndex]);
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
		if (BigButton("设置价格"))
		{
			int aNewCost = gCostValue < 0 ? 0 : (gCostValue > 999999 ? 999999 : gCostValue);
			SetCardCost(aIndex, aNewCost);
			SetMessage("价格已设为 %d", aNewCost);
			gCostValueDirty = true;
		}
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("当前价 %d", GetCardCost(aIndex));
		ImGui::PopTextWrapPos();
	}

	// ------------------------------------------------------------------
	// tab: 出怪 (PC: 出怪)
	// ------------------------------------------------------------------

	void InitSpawnAllow()
	{
		if (gSpawnAllowInit)
			return;
		gSpawnAllowInit = true;
		bool* aAllowed = (bool*)gPvzToolkitBridge.spawnType;
		if (aAllowed != nullptr)
		{
			for (int i = 0; i < 33; i++)
				gSpawnAllow[i] = aAllowed[i];
		}
		else
		{
			static const int aDefault[] = { 0, 2, 3, 4, 5, 6, 7, 11, 12, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 32 };
			for (int i = 0; i < (int)(sizeof(aDefault) / sizeof(aDefault[0])); i++)
				gSpawnAllow[aDefault[i]] = true;
		}
	}

	void DrawSpawnTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("请先进入关卡。");
			return;
		}
		if (gPvzToolkitBridge.spawnList == nullptr)
		{
			ImGui::TextDisabled("桥接未就绪（出怪列表不可用）。");
			return;
		}
		InitSpawnAllow();

		const int* aSpawn = (const int*)gPvzToolkitBridge.spawnList;

		ImGui::SeparatorText("出怪详情");
		{
			int aTotal = 0;
			int aWaves = 0;
			char aWaveText[512];
			size_t aUsed = 0;
			aWaveText[0] = 0;
			int aCounts[33] = {};
			for (int w = 0; w < 20; w++)
			{
				int aWaveCount = 0;
				for (int i = 0; i < 50; i++)
				{
					int aZombie = aSpawn[w * 50 + i];
					if (aZombie < 0)
						break;
					aWaveCount++;
					if (aZombie < 33)
						aCounts[aZombie]++;
				}
				aTotal += aWaveCount;
				if (aWaveCount > 0)
					aWaves++;
				if (w < 10 && aUsed < sizeof(aWaveText) - 16)
					aUsed += (size_t)snprintf(aWaveText + aUsed, sizeof(aWaveText) - aUsed, "%s%d", w == 0 ? "" : ",", aWaveCount);
			}
			ImGui::PushTextWrapPos(0.0f);
			ImGui::Text("已读取 20 波：共 %d 只，非空波 %d", aTotal, aWaves);
			ImGui::TextDisabled("前10波数量：%s", aWaveText);
			ImGui::PopTextWrapPos();

			char aDetail[512];
			size_t aDetailUsed = 0;
			aDetail[0] = 0;
			for (int z = 0; z < 33 && aDetailUsed < sizeof(aDetail) - 32; z++)
			{
				if (aCounts[z] > 0)
				{
					aDetailUsed += (size_t)snprintf(aDetail + aDetailUsed, sizeof(aDetail) - aDetailUsed,
						"%sx%d ", ZombieName(z), aCounts[z]);
				}
			}
			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextDisabled("%s", aDetail);
			ImGui::PopTextWrapPos();
		}

		ImGui::SeparatorText("出怪类型（用于填充）");
		{
			static const int aTypes[] = {
				2, 3, 4, 5, 6,
				7, 8, 11, 12, 14,
				15, 16, 17, 18, 19,
				20, 21, 22, 23, 32,
			};
			const float aSpacing = ImGui::GetStyle().ItemSpacing.x;
			const float aContentW = ContentWidth();
			const float aColW = (aContentW - aSpacing) * 0.5f;
			int i = 0;
			while (i < (int)(sizeof(aTypes) / sizeof(aTypes[0])))
			{
				int aTypesLeft = (int)(sizeof(aTypes) / sizeof(aTypes[0])) - i;
				bool aPair = false;
				if (aTypesLeft >= 2)
				{
					const char* aZ0 = ZombieName(aTypes[i]);
					const char* aZ1 = ZombieName(aTypes[i + 1]);
					if (CheckRowWidth(aZ0) <= aColW && CheckRowWidth(aZ1) <= aColW)
						aPair = true;
				}
				if (aPair)
				{
					bool aValue0 = gSpawnAllow[aTypes[i]];
					if (TouchCheckRow(ZombieName(aTypes[i]), &aValue0, aColW))
						gSpawnAllow[aTypes[i]] = aValue0;
					ImGui::SameLine();
					bool aValue1 = gSpawnAllow[aTypes[i + 1]];
					if (TouchCheckRow(ZombieName(aTypes[i + 1]), &aValue1, aColW))
						gSpawnAllow[aTypes[i + 1]] = aValue1;
					i += 2;
				}
				else
				{
					bool aValue = gSpawnAllow[aTypes[i]];
					if (TouchCheckRow(ZombieName(aTypes[i]), &aValue, aContentW))
						gSpawnAllow[aTypes[i]] = aValue;
					i++;
				}
			}
		}

		ImGui::SeparatorText("填充出怪列表");
		{
			static const char* aButtons[] = { "均匀填充", "随机填充", "全部允许", "全部禁止" };
			int aClicked = DrawButtonGrid(aButtons, 4);
			if (aClicked == 2)
			{
				for (int i = 0; i < 33; i++)
					gSpawnAllow[i] = true;
			}
			else if (aClicked == 3)
			{
				for (int i = 0; i < 33; i++)
					gSpawnAllow[i] = false;
			}
			else if (aClicked == 0)
				FillSpawnList(false);
			else if (aClicked == 1)
				FillSpawnList(true);
		}

		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("写入出怪列表后，仅影响当前轮剩余波次；下一轮由游戏重新生成。");
		ImGui::PopTextWrapPos();

		ImGui::SeparatorText("变速");
		int aFrameDuration = gPvzToolkitBridge.frameDuration != nullptr ? *gPvzToolkitBridge.frameDuration : 10;
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted("帧生成时间(毫秒)");
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::SliderInt("##frameduration", &aFrameDuration, 1, 100) && gPvzToolkitBridge.frameDuration != nullptr)
			*gPvzToolkitBridge.frameDuration = aFrameDuration;
	}

	void FillSpawnList(bool theRandom)
	{
		if (gPvzToolkitBridge.spawnList == nullptr)
			return;

		int aTypes[33];
		int aTypeCount = 0;
		for (int i = 0; i < 33; i++)
			if (gSpawnAllow[i])
				aTypes[aTypeCount++] = i;
		if (aTypeCount == 0)
		{
			SetMessage("请先选择至少一种僵尸");
			return;
		}

		int* aSpawn = (int*)gPvzToolkitBridge.spawnList;
		for (int i = 0; i < 20 * 50; i++)
			aSpawn[i] = -1;

		int aTotal = 0;
		int aPick = 0;
		for (int w = 0; w < 20; w++)
		{
			int aCount = 4 + (w / 2);
			if (w == 9 || w == 19)
				aCount *= 2;
			if (aCount > 50)
				aCount = 50;
			for (int i = 0; i < aCount; i++)
			{
				int aType;
				if (theRandom)
					aType = aTypes[(int)(SDL_rand((Sint32)aTypeCount))];
				else
					aType = aTypes[aPick++ % aTypeCount];
				aSpawn[w * 50 + i] = aType;
				aTotal++;
			}
		}

		// Also publish the allowed-type flags the game reads.
		bool* aAllowed = (bool*)gPvzToolkitBridge.spawnType;
		if (aAllowed != nullptr)
		{
			for (int i = 0; i < 33; i++)
				aAllowed[i] = gSpawnAllow[i];
		}

		SetMessage("已填充 %d 只僵尸（%s）", aTotal, theRandom ? "随机" : "均匀");
	}

	// ------------------------------------------------------------------
	// tab: 杂项 (PC: 杂项)
	// ------------------------------------------------------------------

	void DrawMiscTab()
	{
		ImGui::SeparatorText("作弊开关");
		static const CheatDef sMiscCheats[] = {
			{ "后台运行", TK_CHEAT_BACKGROUND, 0 },
			{ "存档只读", TK_CHEAT_READONLY, 0 },
			{ "隐藏页面", TK_CHEAT_UNLOCK_LIMBO, 0 },
			{ "罐子透视", TK_CHEAT_SEE_VASE, 0 },
			{ "清除浓雾", TK_CHEAT_NO_FOG, 0 },
			{ "显示血量", TK_CHEAT_SHOW_HEALTH, 0 },
			{ "花肥x10", TK_CHEAT_FERTILIZER, 0 },
			{ "杀虫剂x10", TK_CHEAT_BUG_SPRAY, 0 },
			{ "树肥x10", TK_CHEAT_TREE_FOOD, 0 },
			{ "巧克力x10", TK_CHEAT_CHOCOLATE, 0 },
		};
		static const CheatGroup sMiscGroups[] = {
			{ "游戏", sMiscCheats, (int)(sizeof(sMiscCheats) / sizeof(sMiscCheats[0])) },
		};
		DrawCheatGroups(sMiscGroups, 1);

		ImGui::SeparatorText("背景音乐");
		static const char* aMusicNames[] = {
			"-", "草地漫步（白天）", "月下谷物（黑夜）", "水之墓（泳池）", "僵雾墓园（浓雾）",
			"啃食屋顶（屋顶）", "选择你的种子", "疯狂戴夫主题曲", "禅境花园",
			"脑力大战（解谜）", "草坪狂欢（小游戏）", "传送带", "僵王博士（Boss）",
			"草坪上的僵尸", "-"
		};
		int aTuneCount = (int)MusicTune::NUM_MUSIC_TUNES;
		int aTune = gMusicTune;
		if (aTune < 1 || aTune >= aTuneCount || aTune >= 14)
			aTune = 1;
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::BeginCombo("##music", aMusicNames[aTune]))
		{
			for (int i = 1; i < aTuneCount && i < 14; i++)
			{
				if (ImGui::Selectable(aMusicNames[i], gMusicTune == i))
					gMusicTune = i;
			}
			ImGui::EndCombo();
		}
		if (BigButton("播放音乐"))
			PushToolkitCommand(9, gMusicTune, 0, 0, 0);

		ImGui::SeparatorText("存档 / 信息");
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("存档文件夹：");
		ImGui::TextWrapped("%s", gPvzToolkitBridge.appDataPath);
		ImGui::TextDisabled("桥接 %s v%u 大小 %u", gPvzToolkitBridge.magic, gPvzToolkitBridge.version, gPvzToolkitBridge.size);
		ImGui::TextDisabled("游戏内修改器与外部 PC 修改器共用桥接表。");
		ImGui::PopTextWrapPos();

		ImGui::SeparatorText("面板");
		if (BigButton("隐藏面板"))
			gVisible = false;
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextDisabled("面板内容可上下拖动滚动，也可用标题栏的 上/下 按钮。");
		ImGui::PopTextWrapPos();
	}

	// ------------------------------------------------------------------
	// left band: fixed toggle button + live FPS readout (panel closed only)
	// ------------------------------------------------------------------

	void DrawLeftBand()
	{
		const OverlayLayout& L = gLayout;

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

			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.45f, 0.10f, 0.96f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.55f, 0.15f, 0.98f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.75f, 0.35f, 0.05f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
			if (ImGui::Button("修改器", ImVec2(-1.0f, -1.0f)))
				gVisible = true;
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
				if (L.mFpsH >= L.mFontPx * 4.0f)
					ImGui::TextDisabled("绘制 %.1f", SDL_max(0.0f, (float)(aSnapshot.mDrawMs - aSnapshot.mPresentMs)));
#else
				ImGui::TextDisabled("FPS --");
#endif
			}
			ImGui::End();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();
		}
	}

	// ------------------------------------------------------------------
	// main panel
	// ------------------------------------------------------------------

	void DrawTabStrip()
	{
		static const char* sTabs[] = { "资源", "战场", "阵型", "卡槽", "出怪", "杂项" };
		const int aTabCount = 6;
		const float aSpacing = 4.0f;
		const float aContentW = ContentWidth();
		const float aMinBtnW = ImGui::CalcTextSize("资源").x + ImGui::GetStyle().FramePadding.x * 2.0f;
		const int aPerRow = (aTabCount * (aMinBtnW + aSpacing) - aSpacing <= aContentW) ? 6 : 3;
		const float aBtnH = SDL_roundf(SDL_max(gLayout.mFontPx * 1.9f, gLayout.mRowH * 0.72f));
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
		const float aContentW = ContentWidth();
		const float aHeaderH = SDL_roundf(gLayout.mRowH * 0.78f);
		const float aHeader2H = SDL_roundf(gLayout.mRowH * 0.62f);

		// ---- row 1: title + close ----
		{
			const ImVec2 aPos = ImGui::GetCursorScreenPos();
			const float aTextY = aPos.y + (aHeaderH - ImGui::GetTextLineHeight()) * 0.5f;
			ImGui::SetCursorScreenPos(ImVec2(aPos.x + 4.0f, aTextY));
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.55f, 1.0f));
			ImGui::TextUnformatted("PvZ 修改器");
			ImGui::PopStyleColor();

			const float aBtnW = SDL_min(aContentW * 0.34f, ImGui::CalcTextSize("关闭").x + gLayout.mFontPx * 1.2f);
			ImGui::SetCursorScreenPos(ImVec2(aPos.x + aContentW - aBtnW, aPos.y));
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.16f, 0.14f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.58f, 0.22f, 0.18f, 1.0f));
			if (ImGui::Button("关闭", ImVec2(aBtnW, aHeaderH)))
				*theOpen = false;
			ImGui::PopStyleColor(2);
			ImGui::SetCursorScreenPos(ImVec2(aPos.x, aPos.y + aHeaderH + ImGui::GetStyle().ItemSpacing.y));
		}

		// ---- row 2: live FPS + scroll up/down buttons ----
		{
			const ImVec2 aPos = ImGui::GetCursorScreenPos();
			const float aTextY = aPos.y + (aHeader2H - ImGui::GetTextLineHeight()) * 0.5f;
			ImGui::SetCursorScreenPos(ImVec2(aPos.x + 4.0f, aTextY));
#ifdef __ANDROID__
			AndroidDebug::PerfSnapshot aSnapshot = {};
			AndroidDebug::PerfGetSnapshot(&aSnapshot);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.72f, 0.30f, 1.0f));
			ImGui::Text("FPS %d  %.1fms", aSnapshot.mFPS, aSnapshot.mFrameMs);
			ImGui::PopStyleColor();
#else
			ImGui::TextDisabled("FPS --");
#endif

			const float aBtnW = SDL_roundf(gLayout.mFontPx * 1.55f);
			const float aBtnH = aHeader2H;
			ImGui::SetCursorScreenPos(ImVec2(aPos.x + aContentW - aBtnW * 2.0f - 4.0f, aPos.y));
			if (ImGui::Button("上", ImVec2(aBtnW, aBtnH)))
				gScrollRequestPx = -gLayout.mPanelH * 0.55f;
			ImGui::SameLine(0.0f, 4.0f);
			if (ImGui::Button("下", ImVec2(aBtnW, aBtnH)))
				gScrollRequestPx = gLayout.mPanelH * 0.55f;
			ImGui::SetCursorScreenPos(ImVec2(aPos.x, aPos.y + aHeader2H + ImGui::GetStyle().ItemSpacing.y));
		}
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

			if (gLastTabShown != gCheatTab)
			{
				gLastTabShown = gCheatTab;
				gResetContentScroll = true;
				gScrollRequestPx = 0.0f;
			}

			BeginContentChild("##panel_content");
			switch (gCheatTab)
			{
			case 0: DrawResourceTab(); break;
			case 1: DrawBattleTab(); break;
			case 2: DrawFormationTab(); break;
			case 3: DrawSlotsTab(); break;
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

		// Device pixels: the overlay is rendered with a full-window viewport
		// (see BeginPixelRender), so ImGui must use the full window size in
		// pixels and a 1:1 framebuffer scale.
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

		if (gVisible)
			DrawMainWindow();
		else
		{
			// Hidden: no content child exists this frame, so drop any leftover
			// drag/scroll state instead of applying it after the panel reopens.
			gContentRectValid = false;
			ResetGestureState();
			DrawLeftBand();
		}

		ImGui::Render();
	}

	void Toggle()
	{
		gVisible = !gVisible;
		ResetGestureState();
	}

	void SetVisible(bool theVisible)
	{
		gVisible = theVisible;
		ResetGestureState();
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

		if (!gVisible &&
			aPixelX >= gButtonRect[0] && aPixelX <= gButtonRect[2] &&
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
		// Tap-versus-drag discrimination (see the gesture state machine above).
		// Runs on the already converted window-pixel coordinates.
		bool aForward = true;
		if (gLayout.mValid && gLayout.mPixelSpace)
		{
			switch (aEvent.type)
			{
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
				if (aEvent.button.button == SDL_BUTTON_LEFT)
				{
					gGesturePhase = GESTURE_PENDING;
					gGestureStartX = aEvent.button.x;
					gGestureStartY = aEvent.button.y;
					gGestureLastY = aEvent.button.y;
					gGestureScrollPx = 0.0f;
					// Only drags that started inside the scrollable content scroll it;
					// drags over the header/tabs just cancel the click they started on.
					gGestureInContent = gVisible && GesturePointInContent(aEvent.button.x, aEvent.button.y);
				}
				break;

			case SDL_EVENT_MOUSE_MOTION:
				if (gGesturePhase == GESTURE_PENDING)
				{
					const float aDx = aEvent.motion.x - gGestureStartX;
					const float aDy = aEvent.motion.y - gGestureStartY;
					const float aThreshold = GestureThresholdPx();
					if (aDx * aDx + aDy * aDy > aThreshold * aThreshold)
					{
						gGesturePhase = GESTURE_SCROLL;
						// The gesture is a drag, not a tap: cancel the pending ImGui
						// press.  Park the virtual pointer outside every window and
						// inject the release, otherwise ImGui still reports
						// "released inside" and toggles the widget under the finger.
						ImGuiIO& aIO = ImGui::GetIO();
						aIO.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
						aIO.AddMouseButtonEvent(0, false);
						gGestureLastY = aEvent.motion.y;
						aForward = false;
					}
				}
				else if (gGesturePhase == GESTURE_SCROLL)
				{
					// Finger moves up -> content scrolls down (positive scrollY).
					if (gGestureInContent)
						gGestureScrollPx += (gGestureLastY - aEvent.motion.y);
					gGestureLastY = aEvent.motion.y;
					aForward = false;
				}
				break;

			case SDL_EVENT_MOUSE_BUTTON_UP:
				if (aEvent.button.button == SDL_BUTTON_LEFT && gGesturePhase != GESTURE_NONE)
				{
					if (gGesturePhase == GESTURE_SCROLL)
						aForward = false;	// the click was already cancelled when the drag began
					gGesturePhase = GESTURE_NONE;
					gGestureInContent = false;
				}
				break;

			default:
				break;
			}
		}
		if (aForward)
			ImGui_ImplSDL3_ProcessEvent(&aEvent);
	}

	void ApplyGameViewport(SDL_Renderer* theRenderer, int theLogicalWidth, int theLogicalHeight)
	{
#ifdef __ANDROID__
		if (theRenderer == nullptr)
			return;

		int aOutW = 0;
		int aOutH = 0;
		if (!SDL_GetRenderOutputSize(theRenderer, &aOutW, &aOutH) || aOutW <= 0 || aOutH <= 0)
			return;

		const float aLogicalW = theLogicalWidth > 0 ? (float)theLogicalWidth :
			(gLawnApp != nullptr && gLawnApp->mWidth > 0 ? (float)gLawnApp->mWidth : 800.0f);
		const float aLogicalH = theLogicalHeight > 0 ? (float)theLogicalHeight :
			(gLawnApp != nullptr && gLawnApp->mHeight > 0 ? (float)gLawnApp->mHeight : 600.0f);

		float aGameX = 0.0f;
		float aGameY = 0.0f;
		float aGameW = aLogicalW;
		float aGameH = aLogicalH;
		ComputeGameRect((float)aOutW, (float)aOutH, aLogicalW, aLogicalH, aGameX, aGameY, aGameW, aGameH);

		// SDL's render viewport is expressed in *scaled* render coordinates:
		// with SDL_SetRenderScale(s) a viewport of (x,y,w,h) ends up at
		// (x*s, y*s, w*s, h*s) in window pixels.  Pass the logical viewport so
		// the game lands exactly at the right-aligned pixel rect.
		//
		// Defensive reset: the game renders reanimation/font caches through
		// SDL_SetRenderTarget(TEXTURE) and restores NULL afterwards.  If any of
		// those paths ever leaves a target bound (early return, cache error,
		// future code), the next frame's clear/draw would silently go into that
		// texture: the window then keeps stale pixels and the texture can later
		// be blitted as a HUD/card image, which shows up as doubled/ghosted HUD
		// and glitched cards.  Starting every game frame on the window target
		// makes that class of bug impossible.
		SDL_SetRenderTarget(theRenderer, nullptr);

		const float aScale = aGameW / aLogicalW;
		SDL_Rect aViewport = {};
		aViewport.x = (int)SDL_lroundf(aGameX / aScale);
		aViewport.y = (int)SDL_lroundf(aGameY / (aGameH / aLogicalH));
		aViewport.w = theLogicalWidth > 0 ? theLogicalWidth : (int)aLogicalW;
		aViewport.h = theLogicalHeight > 0 ? theLogicalHeight : (int)aLogicalH;
		if (aViewport.w <= 0 || aViewport.h <= 0)
			return;

		SDL_SetRenderViewport(theRenderer, &aViewport);
		SDL_SetRenderScale(theRenderer, aScale, aGameH / aLogicalH);
		// The ImGui pass leaves its own clip rects behind; the game expects the
		// clip rect of a fresh frame.
		SDL_SetRenderClipRect(theRenderer, nullptr);

		// Keep the overlay layout in sync even before the first Frame() call.
		gLayout.mPixelSpace = true;
		gLayout.mOutW = (float)aOutW;
		gLayout.mOutH = (float)aOutH;
		gLayout.mGameX = aGameX;
		gLayout.mGameY = aGameY;
		gLayout.mGameW = aGameW;
		gLayout.mGameH = aGameH;
		gLayout.mBandLeft = SDL_max(0.0f, aGameX);
		gLayout.mBandRight = SDL_max(0.0f, (float)aOutW - (aGameX + aGameW));
		gLayout.mBandTop = SDL_max(0.0f, aGameY);
		gLayout.mBandBottom = SDL_max(0.0f, (float)aOutH - (aGameY + aGameH));
#else
		(void)theRenderer;
		(void)theLogicalWidth;
		(void)theLogicalHeight;
#endif
	}

	void BeginPixelRender(SDL_Renderer* theRenderer)
	{
#ifdef __ANDROID__
		if (theRenderer == nullptr || !gLayout.mPixelSpace)
			return;

		// Draw the overlay with a full-window viewport at a 1:1 scale so it can
		// use the whole device surface (all the leftover space is the left bar).
		// Reset the target first: the game may have left a cache/texture target
		// bound (see ApplyGameViewport), and drawing the panel into it would
		// both lose the panel and corrupt that texture.
		SDL_SetRenderTarget(theRenderer, nullptr);
		SDL_SetRenderViewport(theRenderer, nullptr);
		SDL_SetRenderScale(theRenderer, 1.0f, 1.0f);
		SDL_SetRenderClipRect(theRenderer, nullptr);

		// The game only clears/paints its 4:3 area.  Repaint the unused space
		// opaque black so stale overlay pixels cannot smear there.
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
		// Restore the game's right-aligned 800x600 viewport for the next frame.
		ApplyGameViewport(theRenderer, theLogicalWidth, theLogicalHeight);
#else
		(void)theRenderer;
		(void)theLogicalWidth;
		(void)theLogicalHeight;
#endif
	}
} // namespace PvzToolkitOverlay

