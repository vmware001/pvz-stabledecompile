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
//  * The panel UI is Simplified Chinese.  The text is embedded as UTF-8
//    literals (the Windows project is compiled with /utf-8) and the CJK
//    glyphs come from a *system* font (Noto Sans CJK SC on Android,
//    Microsoft YaHei on Windows): no font has to be shipped with the APK
//    or the installer.  See InitializeFonts() below.

#include "ToolkitOverlay.h"

#if _HAS_TOOLKIT_OVERLAY

#include "../LawnApp.h"
#include "../GameConstants.h"
#include "../Lawn/Board.h"
#include "../Lawn/Challenge.h"
#include "../Lawn/Plant.h"
#include "../Lawn/Zombie.h"
#include "../Lawn/System/Music.h"

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>

#include <cstdio>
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

	// Checkbox that also clears the opposite bit of a mutually exclusive pair
	// (exactly like the PC toolkit treats e.g. plant invincible / plant weak).
	void CheatCheckbox(const char* theLabel, unsigned int theBit, unsigned int theClearMask = 0)
	{
		bool aValue = CheatOn(theBit);
		if (ImGui::Checkbox(theLabel, &aValue))
		{
			if (aValue && theClearMask != 0)
				gPvzToolkitBridge.flags &= ~theClearMask;
			CheatSet(theBit, aValue);
		}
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

	void InitializeFonts()
	{
		static bool sDone = false;
		if (sDone)
			return;
		sDone = true;

		ImGuiIO& aIO = ImGui::GetIO();

		// Keep the built-in ASCII font around as a last-resort fallback.
		aIO.Fonts->AddFontDefault();

#ifdef __ANDROID__
		const float aFontSize = 11.0f;		// logical px on the 800x600 game canvas
		static const FontCandidate sCandidates[] = {
			{ "/system/fonts/NotoSansCJK-Regular.ttc", 2 },		// 2 = Noto Sans CJK SC
			{ "/system/fonts/NotoSerifCJK-Regular.ttc", 2 },	// 2 = Noto Serif CJK SC (static CFF, present on Android 15)
			{ "/system/fonts/DroidSansFallbackFull.ttf", 0 },
			{ "/system/fonts/DroidSansFallback.ttf", 0 },
		};
#else
		const float aFontSize = 13.0f;		// matches the old default font size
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
			aConfig.OversampleH = 2;
			aConfig.OversampleV = 1;
			aCJKFont = aIO.Fonts->AddFontFromFileTTF(aCandidate.mPath, aFontSize, &aConfig,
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
			ImGui::GetStyle().FontSizeBase = aFontSize;
			SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION,
				"[PvzToolkit] CJK font loaded: %s (ttc index %d, %.0f px)", aChosenPath, aChosenFontNo, aFontSize);
		}
		else
		{
			// Keep the built-in font; Chinese labels will be missing glyphs.
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
				"[PvzToolkit] no usable CJK system font found -- falling back to the built-in ASCII font, "
				"the Chinese labels will not render");
		}
	}

	// ------------------------------------------------------------------
	// cached combo lists (built lazily, the data is static)
	// ------------------------------------------------------------------

	struct SeedList
	{
		int	mItems[128];
		int	mCount = 0;
	};

	const SeedList& PlantSeeds()
	{
		static SeedList sList;
		static bool sBuilt = false;
		if (!sBuilt)
		{
			sBuilt = true;
			int aLimit = (int)SeedType::SEED_IMITATER;
			for (int i = 0; i < aLimit; i++)
			{
				if (gPlantDefs[i].mPlantName != nullptr)
					sList.mItems[sList.mCount++] = i;
			}
		}
		return sList;
	}

	const SeedList& ZombieCards()
	{
		// IZ plant-numbered cards: seed 0..32 map to zombie 0..32.
		static SeedList sList;
		static bool sBuilt = false;
		if (!sBuilt)
		{
			sBuilt = true;
			for (int i = 0; i <= 32; i++)
				sList.mItems[sList.mCount++] = i;
		}
		return sList;
	}

	struct ZombieList
	{
		int	mItems[128];
		int	mCount = 0;
	};

	const ZombieList& SpawnableZombies()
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
	// persistent UI state
	// ------------------------------------------------------------------

	bool	gVisible = false;
// Logical-coordinate rects of the toggle button / open panel, refreshed every
// frame; used by the Android event loop to stop touch click-through.
float gButtonRect[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
float gPanelRect[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	ImGuiContext* gStyledContext = nullptr;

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

	void ApplyTouchStyle(ImGuiContext* theContext)
	{
		if (theContext == gStyledContext)
			return;
		gStyledContext = theContext;

		ImGuiStyle& aStyle = ImGui::GetStyle();
#ifdef __ANDROID__
		// Android draws the overlay in the game's *logical* 800x600 canvas
		// (ImGui DisplaySize = 800x600), so all metrics below are logical
		// pixels; one logical pixel is 2.4 device pixels on MuMu's 2560x1440
		// screen.  The CJK font is 11 px, and FramePadding.y is raised to 12
		// so a button / checkbox row is 11 + 2*12 = 35 logical px = 84 device
		// px tall: after shrinking the text the touch targets stay usable.
		aStyle.WindowPadding = ImVec2(8.0f, 8.0f);
		aStyle.FramePadding = ImVec2(8.0f, 12.0f);
		aStyle.ItemSpacing = ImVec2(8.0f, 5.0f);
		aStyle.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
		aStyle.ScrollbarSize = 22.0f;
		aStyle.GrabMinSize = 22.0f;

		aStyle.WindowMinSize = ImVec2(80.0f, 40.0f);
		aStyle.WindowTitleAlign = ImVec2(0.0f, 0.5f);
#else
		aStyle.WindowPadding = ImVec2(12.0f, 12.0f);
		aStyle.FramePadding = ImVec2(10.0f, 10.0f);		// >= 40 px tall buttons at 1.35 font scale
		aStyle.ItemSpacing = ImVec2(10.0f, 8.0f);
		aStyle.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
		aStyle.ScrollbarSize = 28.0f;
		aStyle.GrabMinSize = 26.0f;
		aStyle.WindowMinSize = ImVec2(80.0f, 40.0f);
		aStyle.WindowTitleAlign = ImVec2(0.0f, 0.5f);
#endif
		aStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.09f, 0.12f, 0.90f);
		aStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.12f, 0.14f, 0.20f, 0.95f);
		aStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.20f, 0.28f, 0.95f);
	}

	// ------------------------------------------------------------------
	// widgets
	// ------------------------------------------------------------------

	void DrawGearButton()
	{
		ImGuiIO& aIO = ImGui::GetIO();
#ifdef __ANDROID__
		// 11 px CJK text + 24 px of extra height = 35 logical px (~84 device
		// px on MuMu), so the toggle stays easy to hit with a finger.
		const float aButtonW = ImGui::CalcTextSize("修改器").x + 40.0f;
		const float aButtonH = ImGui::GetFontSize() + 24.0f;
#else
		const float aButtonW = ImGui::CalcTextSize("修改器").x + 22.0f;
		const float aButtonH = ImGui::GetFontSize() + 24.0f;
#endif
#ifdef __ANDROID__
		// Android: bottom-right.  The game's top-right corner is where the main
		// menu puts the ADVENTURE tombstone and in-level where the menu button is,
		// so the PC top-right placement would cover them on a touch screen.
		ImGui::SetNextWindowPos(ImVec2(aIO.DisplaySize.x - aButtonW - 6.0f,
			aIO.DisplaySize.y - aButtonH - 6.0f), ImGuiCond_Always);
#else
		// 右上角卡片栏下方, 不遮挡左下角菜单文字, 横屏下右手拇指也够得到.
		ImGui::SetNextWindowPos(ImVec2(aIO.DisplaySize.x - aButtonW - 6.0f, 86.0f), ImGuiCond_Always);
#endif
		ImGui::SetNextWindowSize(ImVec2(aButtonW, aButtonH), ImGuiCond_Always);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.55f));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.45f, 0.10f, 0.92f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.55f, 0.15f, 0.95f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.75f, 0.35f, 0.05f, 0.95f));
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(3.0f, 3.0f));
#ifdef __ANDROID__
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 2.0f));
#endif
		ImGui::Begin("##pvz_toolkit_button", nullptr,
			ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
		{
			const ImVec2 aPos = ImGui::GetWindowPos();
			const ImVec2 aSize = ImGui::GetWindowSize();
			gButtonRect[0] = aPos.x; gButtonRect[1] = aPos.y;
			gButtonRect[2] = aPos.x + aSize.x; gButtonRect[3] = aPos.y + aSize.y;
		}
		if (ImGui::Button(gVisible ? "关闭" : "修改器", ImVec2(-1.0f, -1.0f)))
			gVisible = !gVisible;
		ImGui::End();
#ifdef __ANDROID__
		ImGui::PopStyleVar();
#endif
		ImGui::PopStyleVar();
		ImGui::PopStyleColor(5);
	}

	void DrawStatusLine()
	{
		if (gLawnApp == nullptr)
		{
			ImGui::TextDisabled("未获取到游戏状态。");
			return;
		}

		int aMode = (int)gLawnApp->mGameMode;
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::Text("模式: %d   场景: 菜单（无棋盘）", aMode);
			return;
		}

		ImGui::Text("模式: %d   关卡: %d   场景: %d   阳光: %d   金币: %d",
			aMode, aBoard->mLevel, (int)aBoard->mBackground,
			gPvzToolkitBridge.sun != nullptr ? *gPvzToolkitBridge.sun : -1,
			gPvzToolkitBridge.money != nullptr ? *gPvzToolkitBridge.money : -1);
#ifdef __ANDROID__
		// Android-only verification helper (used by the M2/M3 IZE test matrix):
		// report how many main plants / flower pots / pumpkin shells / seed slots
		// the level actually spawned.  Not shown on Windows so the PC overlay is
		// left untouched.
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
			int aSlots = gPvzToolkitBridge.slotCount;
			ImGui::Text("植物(主体): %d  睡莲: %d  花盆: %d  南瓜头: %d  卡槽: %d  僵尸: %d",
				aPlants, aPads, aPots, aPumpkins, aSlots, aZombies);
		}
#endif
	}

	void DrawCheatsTab()
	{
		ImGui::TextWrapped("作弊开关与外部 PC 修改器共用同一套桥接表。");
		ImGui::SeparatorText("植物");
		CheatCheckbox("植物无敌", TK_CHEAT_PLANT_INVINCIBLE, TK_CHEAT_PLANT_WEAK);
		CheatCheckbox("植物脆弱", TK_CHEAT_PLANT_WEAK, TK_CHEAT_PLANT_INVINCIBLE);
		CheatCheckbox("立刻装填", TK_CHEAT_RELOAD_INSTANT);
		CheatCheckbox("只投黄油（玉米投手）", TK_CHEAT_BUTTER_ONLY);
		CheatCheckbox("蘑菇睡醒", TK_CHEAT_MUSHROOM_AWAKE);

		ImGui::SeparatorText("僵尸");
		CheatCheckbox("僵尸无敌", TK_CHEAT_ZOMBIE_INVINCIBLE, TK_CHEAT_ZOMBIE_WEAK);
		CheatCheckbox("僵尸虚弱", TK_CHEAT_ZOMBIE_WEAK, TK_CHEAT_ZOMBIE_INVINCIBLE);
		CheatCheckbox("暂停刷怪", TK_CHEAT_STOP_SPAWNING);
		CheatCheckbox("停滞不前", TK_CHEAT_STOP_ZOMBIES);
		CheatCheckbox("核弹无坑", TK_CHEAT_NO_CRATER);
		CheatCheckbox("冰车无痕", TK_CHEAT_NO_ICE_TRAIL);
		CheatCheckbox("丑椒不爆", TK_CHEAT_JACK_NO_EXPLODE);
		CheatCheckbox("清除浓雾", TK_CHEAT_NO_FOG);

		ImGui::SeparatorText("经济 / 种植");
		CheatCheckbox("自动收集", TK_CHEAT_AUTO_COLLECT);
		CheatCheckbox("不掉战利品", TK_CHEAT_NO_LOOT);
		CheatCheckbox("免费用卡", TK_CHEAT_FREE_PLANT);
		CheatCheckbox("随意放置", TK_CHEAT_PLANT_ANYWHERE);
		CheatCheckbox("无缝传送", TK_CHEAT_FAST_BELT);
		CheatCheckbox("连续铲子", TK_CHEAT_LOCK_SHOVEL);
		CheatCheckbox("解锁阳光", TK_CHEAT_UNLOCK_SUN);

		ImGui::SeparatorText("杂项");
		CheatCheckbox("后台运行", TK_CHEAT_BACKGROUND);
		CheatCheckbox("存档只读", TK_CHEAT_READONLY);
		CheatCheckbox("显示隐藏页面", TK_CHEAT_UNLOCK_LIMBO);
		CheatCheckbox("罐子透视", TK_CHEAT_SEE_VASE);
		CheatCheckbox("花肥x10", TK_CHEAT_FERTILIZER);
		CheatCheckbox("杀虫剂x10", TK_CHEAT_BUG_SPRAY);
		CheatCheckbox("树肥x10", TK_CHEAT_TREE_FOOD);
		CheatCheckbox("巧克力x10", TK_CHEAT_CHOCOLATE);
	}

	void DrawBattleTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("请先进入或读取关卡。");
			return;
		}

		ImGui::SeparatorText("资源");
		int aSun = gPvzToolkitBridge.sun != nullptr ? *gPvzToolkitBridge.sun : 0;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt("阳光", &aSun) && gPvzToolkitBridge.sun != nullptr)
			*gPvzToolkitBridge.sun = aSun < 0 ? 0 : aSun;
		ImGui::SameLine();
		if (ImGui::Button("+1000 阳光") && gPvzToolkitBridge.sun != nullptr)
			*gPvzToolkitBridge.sun += 1000;

		int aCoins = gPvzToolkitBridge.money != nullptr ? *gPvzToolkitBridge.money : 0;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt("金币", &aCoins) && gPvzToolkitBridge.money != nullptr)
			*gPvzToolkitBridge.money = aCoins < 0 ? 0 : aCoins;

		ImGui::SeparatorText("关卡 / 轮数");
		int aLevel = gPvzToolkitBridge.adventureLevel != nullptr ? *gPvzToolkitBridge.adventureLevel : aBoard->mLevel;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt("关卡", &aLevel) && gPvzToolkitBridge.adventureLevel != nullptr)
			*gPvzToolkitBridge.adventureLevel = aLevel < 0 ? 0 : (aLevel > 999 ? 999 : aLevel);

		bool aEndless = gPvzToolkitBridge.endlessRounds != nullptr;
		int aRounds = aEndless ? *gPvzToolkitBridge.endlessRounds : 0;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt(aEndless ? "无尽轮数" : "无尽轮数（不可用）", &aRounds) && aEndless)
			*gPvzToolkitBridge.endlessRounds = aRounds < 0 ? 0 : aRounds;
		ImGui::SameLine();
		ImGui::TextDisabled("（%s）", IsEndlessIZE() ? "IZE：下一轮编号" : "仅生存 / 坚不可摧");

		ImGui::SeparatorText("调试");
		int aDebug = gPvzToolkitBridge.debugMode != nullptr ? *gPvzToolkitBridge.debugMode : 0;
		static const char* aDebugNames[] = { "关闭", "僵尸生成", "音乐", "内存", "碰撞", "网格调试" };
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::BeginCombo("调试文字", aDebug >= 0 && aDebug < 6 ? aDebugNames[aDebug] : "?"))
		{
			for (int i = 0; i < 6; i++)
			{
				if (ImGui::Selectable(aDebugNames[i], aDebug == i) && gPvzToolkitBridge.debugMode != nullptr)
					*gPvzToolkitBridge.debugMode = i;
			}
			ImGui::EndCombo();
		}

		int aFrameDuration = gPvzToolkitBridge.frameDuration != nullptr ? *gPvzToolkitBridge.frameDuration : 10;
		ImGui::SetNextItemWidth(320.0f);
		if (ImGui::SliderInt("帧生成时间(毫秒)", &aFrameDuration, 1, 100) && gPvzToolkitBridge.frameDuration != nullptr)
			*gPvzToolkitBridge.frameDuration = aFrameDuration;

		bool aShowFPS = gLawnApp != nullptr && gLawnApp->mShowFPS;
		if (ImGui::Checkbox("显示 FPS", &aShowFPS) && gLawnApp != nullptr)
			gLawnApp->mShowFPS = aShowFPS;

		ImGui::SeparatorText("棋盘");
		ImGui::Text("行数: %d   列数: 9   IZE: %s   泳池: %s   屋顶: %s",
			aBoard->StageHas6Rows() ? 6 : 5, IsIZE() ? "是" : "否",
			aBoard->StageHasPool() ? "是" : "否", aBoard->StageHasRoof() ? "是" : "否");
	}

	void DrawSlotsTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr || gPvzToolkitBridge.slotCount <= 0)
		{
			ImGui::TextDisabled("请先进入关卡（卡槽尚未就绪）。");
			return;
		}

		const int aSlotCount = gPvzToolkitBridge.slotCount;

		ImGui::SeparatorText("当前卡槽");
		if (ImGui::BeginTable("##slots", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("格", ImGuiTableColumnFlags_WidthFixed, 48.0f);
			ImGui::TableSetupColumn("卡片", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("价格", ImGuiTableColumnFlags_WidthFixed, 64.0f);
			ImGui::TableHeadersRow();

			for (int i = 0; i < aSlotCount; i++)
			{
				char aCard[192];
				FormatSlotCard(i, aCard, sizeof(aCard));
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				if (ImGui::Selectable(std::to_string((long long)i + 1).c_str(), gSlotIndex == i, ImGuiSelectableFlags_SpanAllColumns))
					gSlotIndex = i;
				ImGui::TableSetColumnIndex(1);
				ImGui::TextUnformatted(aCard);
				ImGui::TableSetColumnIndex(2);
				ImGui::Text("%d", gPvzToolkitBridge.packetCost[i]);
			}
			ImGui::EndTable();
		}

		if (gSlotIndex < 0 || gSlotIndex >= aSlotCount)
			gSlotIndex = 0;

		ImGui::SeparatorText("替换卡片");
		ImGui::Text("正在编辑第 %d 格（共 %d 格）", gSlotIndex + 1, aSlotCount);

		const bool aIZE = IsEndlessIZE();
		ImGui::RadioButton("植物卡", &gSlotKind, 0);
		if (aIZE)
		{
			ImGui::SameLine();
			ImGui::RadioButton("IZE 僵尸卡", &gSlotKind, 1);
		}
		else if (gSlotKind == 1)
		{
			gSlotKind = 0;
		}

		const char* aPreview = "?";
		char aPreviewBuffer[192];
		aPreviewBuffer[0] = 0;

		if (gSlotKind == 0)
		{
			const SeedList& aSeeds = PlantSeeds();
			if (gSlotSeed < 0 || gSlotSeed >= aSeeds.mCount)
				gSlotSeed = 0;
			if (ImGui::BeginCombo("植物", SeedName(aSeeds.mItems[gSlotSeed])))
			{
				for (int i = 0; i < aSeeds.mCount; i++)
				{
					if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gSlotSeed == i))
						gSlotSeed = i;
				}
				ImGui::EndCombo();
			}
			ImGui::Checkbox("模仿者", &gSlotImitater);
			aPreview = SeedName(aSeeds.mItems[gSlotSeed]);
		}
		else
		{
			const SeedList& aCards = ZombieCards();
			if (gSlotSeed < 0 || gSlotSeed >= aCards.mCount)
				gSlotSeed = 0;
			FormatIZCard(aCards.mItems[gSlotSeed], aPreviewBuffer, sizeof(aPreviewBuffer));
			if (ImGui::BeginCombo("IZE 卡片", aPreviewBuffer))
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

		if (ImGui::Button("应用卡片到该格", ImVec2(300.0f, 0.0f)))
		{
			int* aType = gPvzToolkitBridge.packetType[gSlotIndex];
			int* aImitater = gPvzToolkitBridge.packetImitater[gSlotIndex];
			if (aType != nullptr && aImitater != nullptr)
			{
				if (gSlotKind == 0)
				{
					const SeedList& aSeeds = PlantSeeds();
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
					const SeedList& aCards = ZombieCards();
					*aType = aCards.mItems[gSlotSeed];
					*aImitater = -1;
				}
			}
		}
		ImGui::SameLine();
		ImGui::TextDisabled("→ %s", aPreview);

		ImGui::SeparatorText("卡片价格");
		const int aMaxCostIndex = MaxPlantCostIndex();
		ImGui::RadioButton("植物价格", &gCostKind, 0);
		if (aIZE)
		{
			ImGui::SameLine();
			ImGui::RadioButton("IZE 僵尸价格", &gCostKind, 1);
		}
		else if (gCostKind == 1)
		{
			gCostKind = 0;
		}

		if (gCostKind == 0)
		{
			const SeedList& aSeeds = PlantSeeds();
			if (gCostIndex < 0 || gCostIndex >= aSeeds.mCount)
				gCostIndex = 0;
			if (ImGui::BeginCombo("编辑卡片", SeedName(aSeeds.mItems[gCostIndex])))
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
			const SeedList& aCards = ZombieCards();
			if (gCostIndex < 0 || gCostIndex >= aCards.mCount)
				gCostIndex = 0;
			char aLabel[192];
			FormatIZCard(aCards.mItems[gCostIndex], aLabel, sizeof(aLabel));
			if (ImGui::BeginCombo("编辑卡片", aLabel))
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

		int aIndex = (gCostKind == 0 ? PlantSeeds().mItems[gCostIndex] : ZombieCards().mItems[gCostIndex]);
		if (gCostValueDirty)
		{
			int aCurrent = GetCardCost(aIndex);
			if (aCurrent >= 0)
				gCostValue = aCurrent;
			gCostValueDirty = false;
		}
		ImGui::SetNextItemWidth(220.0f);
		ImGui::InputInt("新价格", &gCostValue);
		ImGui::SameLine();
		if (ImGui::Button("设置价格"))
		{
			int aNewCost = gCostValue < 0 ? 0 : (gCostValue > 999999 ? 999999 : gCostValue);
			SetCardCost(aIndex, aNewCost);
			gCostValueDirty = true;
		}
		ImGui::SameLine();
		ImGui::TextDisabled("当前: %d", GetCardCost(aIndex));
	}

	void DrawFormationTab()
	{
		ImGui::TextWrapped("仅强制指定下一轮的 IZE 阵型主题；随机 = 按正常的加权随机规则。");
		if (!IsEndlessIZE())
		{
			ImGui::TextDisabled("仅在 IZE 无尽类模式可用（无尽 / 满花 / 困难 / 增强 / 泳池黑夜 / 黑夜屋顶）。");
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
		ImGui::SetNextItemWidth(260.0f);
		if (ImGui::BeginCombo("下一关阵型", aNames[aSelected]))
		{
			for (int i = 0; i < 9; i++)
			{
				if (ImGui::Selectable(aNames[i], aSelected == i))
					gFormation = i - 1;
			}
			ImGui::EndCombo();
		}

		if (ImGui::Button("应用阵型", ImVec2(260.0f, 0.0f)))
			*gPvzToolkitBridge.nextIzFormation = gFormation;

		ImGui::SameLine();
		ImGui::TextDisabled("当前: %d", *gPvzToolkitBridge.nextIzFormation);

		ImGui::Separator();
		if (ImGui::Button("恢复随机", ImVec2(260.0f, 0.0f)))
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
		ImGui::SetNextItemWidth(120.0f);
		if (ImGui::BeginCombo("行", std::to_string((long long)gSpawnRow + 1).c_str()))
		{
			for (int i = 0; i < aRows; i++)
				if (ImGui::Selectable(std::to_string((long long)i + 1).c_str(), gSpawnRow == i))
					gSpawnRow = i;
			ImGui::EndCombo();
		}
		ImGui::SameLine();
		ImGui::SetNextItemWidth(120.0f);
		if (ImGui::BeginCombo("列", std::to_string((long long)gSpawnCol + 1).c_str()))
		{
			for (int i = 0; i < 9; i++)
				if (ImGui::Selectable(std::to_string((long long)i + 1).c_str(), gSpawnCol == i))
					gSpawnCol = i;
			ImGui::EndCombo();
		}

		const ZombieList& aZombies = SpawnableZombies();
		if (gSpawnZombie < 0 || gSpawnZombie >= (int)NUM_ZOMBIE_TYPES)
			gSpawnZombie = (int)ZombieType::ZOMBIE_NORMAL;
		ImGui::SetNextItemWidth(320.0f);
		if (ImGui::BeginCombo("僵尸", ZombieName(gSpawnZombie)))
		{
			for (int i = 0; i < aZombies.mCount; i++)
			{
				int aZombie = aZombies.mItems[i];
				if (ImGui::Selectable(ZombieName(aZombie), gSpawnZombie == aZombie))
					gSpawnZombie = aZombie;
			}
			ImGui::EndCombo();
		}

		const SeedList& aSeeds = PlantSeeds();
		if (gSpawnPlant < 0 || gSpawnPlant >= aSeeds.mCount)
			gSpawnPlant = 0;
		ImGui::SetNextItemWidth(320.0f);
		if (ImGui::BeginCombo("植物", SeedName(aSeeds.mItems[gSpawnPlant])))
		{
			for (int i = 0; i < aSeeds.mCount; i++)
			{
				if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gSpawnPlant == i))
					gSpawnPlant = i;
			}
			ImGui::EndCombo();
		}

		ImGui::SeparatorText("出怪");
		if (ImGui::Button("在行/列出僵尸", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(2, gSpawnRow, gSpawnCol, gSpawnZombie, 0);
		ImGui::SameLine();
		if (ImGui::Button("在行/列种植物", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(1, gSpawnRow, gSpawnCol, aSeeds.mItems[gSpawnPlant], 0);

		if (IsIZE())
		{
			if (ImGui::Button("IZE 在列/行出僵尸", ImVec2(230.0f, 0.0f)))
				PushToolkitCommand(15, gSpawnCol, gSpawnRow, gSpawnZombie, 0);
			ImGui::SameLine();
			if (ImGui::Button("IZE 在列/行种植物", ImVec2(230.0f, 0.0f)))
				PushToolkitCommand(14, gSpawnCol, gSpawnRow, aSeeds.mItems[gSpawnPlant], 0);
		}

		if (ImGui::Button("僵王", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(5, gSpawnRow, 0, 0, 0);
		ImGui::SameLine();
		if (ImGui::Button("在行/列放梯子", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(4, gSpawnRow, gSpawnCol, 0, 0);

		if (ImGui::Button("在行/列放墓碑", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(3, gSpawnRow, gSpawnCol, 0, 0);
		ImGui::SameLine();
		if (ImGui::Button("在行/列放钉耙", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(13, gSpawnRow, gSpawnCol, 0, 0);

		ImGui::SeparatorText("清除");
		if (ImGui::Button("清僵尸", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(6, 0, 0, 0, 0);
		ImGui::SameLine();
		if (ImGui::Button("清植物", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(7, 0, 0, 0, 0);

		if (ImGui::Button("清场地物件", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(8, 0, 0, 0, 0);
		ImGui::SameLine();
		unsigned int aGraveMask = (1u << GRIDITEM_GRAVESTONE) | (1u << GRIDITEM_LADDER) | (1u << GRIDITEM_RAKE);
		if (ImGui::Button("清墓碑/梯子/钉耙", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(11, (int)aGraveMask, 0, 0, 0);
	}

	void DrawMiscTab()
	{
		ImGui::SeparatorText("一次性存档操作");
		if (ImGui::Button("解锁全部", ImVec2(280.0f, 0.0f)))
			gPvzToolkitBridge.command = TK_COMMAND_UNLOCK_ALL;
		ImGui::SameLine();
		ImGui::TextDisabled("50 关、全部模式、金币、商店植物");

		if (ImGui::Button("直接过关", ImVec2(280.0f, 0.0f)))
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
		ImGui::SetNextItemWidth(320.0f);
		if (ImGui::BeginCombo("曲目", aMusicNames[aTune]))
		{
			for (int i = 1; i < aTuneCount && i < 16; i++)
			{
				if (ImGui::Selectable(aMusicNames[i], gMusicTune == i))
					gMusicTune = i;
			}
			ImGui::EndCombo();
		}
		ImGui::SameLine();
		if (ImGui::Button("播放", ImVec2(120.0f, 0.0f)))
			PushToolkitCommand(9, gMusicTune, 0, 0, 0);

		ImGui::SeparatorText("面板");
		if (ImGui::Button("隐藏面板", ImVec2(200.0f, 0.0f)))
			gVisible = false;

		ImGui::Separator();
		ImGui::TextDisabled("游戏内修改器面板：Windows 与 Android 通用。");
		ImGui::TextDisabled("PC 上仍可同时使用外部 PvZToolkit.exe。");
		ImGui::TextDisabled("桥接: %s v%u, 大小 %u", gPvzToolkitBridge.magic, gPvzToolkitBridge.version, gPvzToolkitBridge.size);
	}

	void DrawMainWindow()
	{
		ImGuiIO& aIO = ImGui::GetIO();
#ifdef __ANDROID__
		// Default panel stays small: at most 420x360 logical px on the 800x600
		// game canvas (the user asked for a compact overlay).  It can still be
		// dragged/resized; long lists scroll inside their tab.
		ImGui::SetNextWindowSize(
			ImVec2(min(420.0f, aIO.DisplaySize.x - 24.0f), min(360.0f, aIO.DisplaySize.y - 36.0f)),
			ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f), ImGuiCond_FirstUseEver);
#else
		ImGui::SetNextWindowSize(ImVec2(aIO.DisplaySize.x > 700.0f ? 620.0f : aIO.DisplaySize.x - 24.0f,
			aIO.DisplaySize.y > 520.0f ? 470.0f : aIO.DisplaySize.y - 60.0f), ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos(ImVec2(24.0f, 30.0f), ImGuiCond_FirstUseEver);
#endif

		bool aOpen = gVisible;
		if (ImGui::Begin("PvZ 修改器（游戏内）", &aOpen,
			ImGuiWindowFlags_NoCollapse))
		{
			DrawStatusLine();
			{
				const ImVec2 aPos = ImGui::GetWindowPos();
				const ImVec2 aSize = ImGui::GetWindowSize();
				gPanelRect[0] = aPos.x; gPanelRect[1] = aPos.y;
				gPanelRect[2] = aPos.x + aSize.x; gPanelRect[3] = aPos.y + aSize.y;
			}
			ImGui::Separator();

			if (ImGui::BeginTabBar("##toolkit_tabs"))
			{
				if (ImGui::BeginTabItem("作弊"))
				{
					ImGui::BeginChild("##cheat_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawCheatsTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("战场"))
				{
					ImGui::BeginChild("##battle_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawBattleTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("卡槽"))
				{
					ImGui::BeginChild("##slots_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawSlotsTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("阵型"))
				{
					ImGui::BeginChild("##formation_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawFormationTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("出怪"))
				{
					ImGui::BeginChild("##spawn_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawSpawnTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("杂项"))
				{
					ImGui::BeginChild("##misc_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawMiscTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
			}
		}
		ImGui::End();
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

		// Load the system CJK font once (before the first NewFrame locks the
		// font atlas).
		InitializeFonts();

		ImGuiIO& aIO = ImGui::GetIO();
		aIO.IniFilename = nullptr;			// never drop imgui.ini into the game folder
#ifdef __ANDROID__
		// 11 px CJK font on the 800x600 logical canvas (the device scales the
		// whole canvas by ~2.4x).  FontScaleMain is the ImGui 1.92 way of
		// scaling text; io.FontGlobalScale must stay at 1.0 (it asserts when
		// used above 1.0 together with FontScaleMain != 1.0).
		aIO.FontGlobalScale = 1.0f;
		ImGui::GetStyle().FontScaleMain = 1.0f;
#else
		// Keep the previous on-screen text size: 13 px * 1.35.
		aIO.FontGlobalScale = 1.0f;
		ImGui::GetStyle().FontScaleMain = 1.35f;
#endif

		ApplyTouchStyle(aContext);

		ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
#ifdef __ANDROID__
		// Android renders through the SDL renderer's logical presentation
		// (the 800x600 game canvas is letterboxed onto a 2560x1440 surface).
		// SDL_ConvertEventToRenderCoordinates() already puts SDL event
		// coordinates into that logical space, so ImGui must use it too;
		// otherwise the overlay is drawn in window pixels, comes out ~2.4x too
		// large and clipped (the TOOLKIT button fell off the right edge).
		if (gLawnApp != nullptr)
		{
			ImGui::GetIO().DisplaySize = ImVec2((float)gLawnApp->mWidth, (float)gLawnApp->mHeight);
		}
#endif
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

		DrawGearButton();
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
		if (theX >= gButtonRect[0] && theX <= gButtonRect[2] &&
			theY >= gButtonRect[1] && theY <= gButtonRect[3])
		{
			return true;
		}
		if (gVisible &&
			theX >= gPanelRect[0] && theX <= gPanelRect[2] &&
			theY >= gPanelRect[1] && theY <= gPanelRect[3])
		{
			return true;
		}
		return false;
	}
} // namespace PvzToolkitOverlay

#endif // _HAS_TOOLKIT_OVERLAY
