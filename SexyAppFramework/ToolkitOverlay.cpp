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
//  * Every string is ASCII because the default ImGui font has no CJK glyphs.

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

	const char* SeedName(int theSeed)
	{
		if (theSeed >= 0 && theSeed < (int)SeedType::NUM_SEED_TYPES && gPlantDefs[theSeed].mPlantName != nullptr)
			return gPlantDefs[theSeed].mPlantName;
		return "?";
	}

	const char* ZombieName(int theZombie)
	{
		if (theZombie >= 0 && theZombie < (int)NUM_ZOMBIE_TYPES && gZombieDefs[theZombie].mZombieName != nullptr)
			return gZombieDefs[theZombie].mZombieName;
		return "?";
	}

	// In IZ levels a "plant numbered card" N spawns zombie N  ->  "Peashooter => Normal".
	void FormatIZCard(int theSeed, char* theBuffer, size_t theSize)
	{
		snprintf(theBuffer, theSize, "%s => %s", SeedName(theSeed), ZombieName(theSeed));
	}

	void FormatSlotCard(int theSlot, char* theBuffer, size_t theSize)
	{
		int aDisplay = -1;
		if (theSlot >= 0 && theSlot < 15)
			aDisplay = gPvzToolkitBridge.packetDisplayType[theSlot];
		if (aDisplay < 0)
		{
			snprintf(theBuffer, theSize, "(empty)");
			return;
		}

		int aType = gPvzToolkitBridge.packetType[theSlot] != nullptr ? *gPvzToolkitBridge.packetType[theSlot] : -1;
		if (aType == (int)SeedType::SEED_IMITATER && aDisplay >= 48)
			snprintf(theBuffer, theSize, "Imitater: %s", SeedName(aDisplay - 48));
		else if (IsIZE() && (aDisplay <= 32 || (aType >= (int)SeedType::SEED_ZOMBIE_NORMAL && aType < (int)SeedType::NUM_SEED_TYPES)))
			snprintf(theBuffer, theSize, "%s", ZombieName(aDisplay));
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
		// pixels.  The default ImGui metrics are designed for a ~1080p desktop
		// window and come out oversized here; keep the overlay compact.  A
		// 13px font + 2x canvas scale is still comfortably tappable on the
		// device (physical pixel = logical * 2.4 on MuMu's 2560x1440 screen).
		aStyle.WindowPadding = ImVec2(8.0f, 8.0f);
		aStyle.FramePadding = ImVec2(8.0f, 6.0f);
		aStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		aStyle.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
		aStyle.ScrollbarSize = 20.0f;
		aStyle.GrabMinSize = 18.0f;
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
		// Compact touch label (~90x30 logical px, i.e. ~1/8 of the old area);
		// the button itself uses a reduced FramePadding so the text still fits.
		const float aButtonW = ImGui::CalcTextSize("TOOLKIT").x + 40.0f;
		const float aButtonH = ImGui::GetFontSize() + 15.0f;
#else
		const float aButtonW = ImGui::CalcTextSize("TOOLKIT").x + 22.0f;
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
		if (ImGui::Button(gVisible ? "CLOSE" : "TOOLKIT", ImVec2(-1.0f, -1.0f)))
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
			ImGui::TextDisabled("No application state.");
			return;
		}

		int aMode = (int)gLawnApp->mGameMode;
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::Text("Mode: %d   Scene: menu   (no board)", aMode);
			return;
		}

		ImGui::Text("Mode: %d   Level: %d   Scene: %d   Sun: %d   Coins: %d",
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
			ImGui::Text("Plants(core): %d  pads: %d  pots: %d  pumpkin: %d  slots: %d  zombies: %d",
				aPlants, aPads, aPots, aPumpkins, aSlots, aZombies);
		}
#endif
	}

	void DrawCheatsTab()
	{
		ImGui::TextWrapped("Cheat flags are shared with the external PC toolkit (same bridge table).");
		ImGui::SeparatorText("Plants");
		CheatCheckbox("Plant invincible", TK_CHEAT_PLANT_INVINCIBLE, TK_CHEAT_PLANT_WEAK);
		CheatCheckbox("Plant weak", TK_CHEAT_PLANT_WEAK, TK_CHEAT_PLANT_INVINCIBLE);
		CheatCheckbox("Instant reload", TK_CHEAT_RELOAD_INSTANT);
		CheatCheckbox("Butter only (kernel-pult)", TK_CHEAT_BUTTER_ONLY);
		CheatCheckbox("Mushrooms awake", TK_CHEAT_MUSHROOM_AWAKE);

		ImGui::SeparatorText("Zombies");
		CheatCheckbox("Zombie invincible", TK_CHEAT_ZOMBIE_INVINCIBLE, TK_CHEAT_ZOMBIE_WEAK);
		CheatCheckbox("Zombie weak", TK_CHEAT_ZOMBIE_WEAK, TK_CHEAT_ZOMBIE_INVINCIBLE);
		CheatCheckbox("Stop spawning", TK_CHEAT_STOP_SPAWNING);
		CheatCheckbox("Freeze zombies", TK_CHEAT_STOP_ZOMBIES);
		CheatCheckbox("No crater", TK_CHEAT_NO_CRATER);
		CheatCheckbox("No ice trail", TK_CHEAT_NO_ICE_TRAIL);
		CheatCheckbox("Jack-in-the-box no explosion", TK_CHEAT_JACK_NO_EXPLODE);
		CheatCheckbox("No fog", TK_CHEAT_NO_FOG);

		ImGui::SeparatorText("Economy / planting");
		CheatCheckbox("Auto collect", TK_CHEAT_AUTO_COLLECT);
		CheatCheckbox("No loot drop", TK_CHEAT_NO_LOOT);
		CheatCheckbox("Free planting", TK_CHEAT_FREE_PLANT);
		CheatCheckbox("Plant anywhere", TK_CHEAT_PLANT_ANYWHERE);
		CheatCheckbox("Fast belt", TK_CHEAT_FAST_BELT);
		CheatCheckbox("Lock shovel", TK_CHEAT_LOCK_SHOVEL);
		CheatCheckbox("Unlock sun limit", TK_CHEAT_UNLOCK_SUN);

		ImGui::SeparatorText("Misc");
		CheatCheckbox("Run in background", TK_CHEAT_BACKGROUND);
		CheatCheckbox("Read-only save data", TK_CHEAT_READONLY);
		CheatCheckbox("Unlock limbo page", TK_CHEAT_UNLOCK_LIMBO);
		CheatCheckbox("Visible vases", TK_CHEAT_SEE_VASE);
		CheatCheckbox("Fertilizer x10", TK_CHEAT_FERTILIZER);
		CheatCheckbox("Bug spray x10", TK_CHEAT_BUG_SPRAY);
		CheatCheckbox("Tree food x10", TK_CHEAT_TREE_FOOD);
		CheatCheckbox("Chocolate x10", TK_CHEAT_CHOCOLATE);
	}

	void DrawBattleTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("Start or load a level first.");
			return;
		}

		ImGui::SeparatorText("Resources");
		int aSun = gPvzToolkitBridge.sun != nullptr ? *gPvzToolkitBridge.sun : 0;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt("Sun", &aSun) && gPvzToolkitBridge.sun != nullptr)
			*gPvzToolkitBridge.sun = aSun < 0 ? 0 : aSun;
		ImGui::SameLine();
		if (ImGui::Button("+1000 Sun") && gPvzToolkitBridge.sun != nullptr)
			*gPvzToolkitBridge.sun += 1000;

		int aCoins = gPvzToolkitBridge.money != nullptr ? *gPvzToolkitBridge.money : 0;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt("Coins", &aCoins) && gPvzToolkitBridge.money != nullptr)
			*gPvzToolkitBridge.money = aCoins < 0 ? 0 : aCoins;

		ImGui::SeparatorText("Level / rounds");
		int aLevel = gPvzToolkitBridge.adventureLevel != nullptr ? *gPvzToolkitBridge.adventureLevel : aBoard->mLevel;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt("Level", &aLevel) && gPvzToolkitBridge.adventureLevel != nullptr)
			*gPvzToolkitBridge.adventureLevel = aLevel < 0 ? 0 : (aLevel > 999 ? 999 : aLevel);

		bool aEndless = gPvzToolkitBridge.endlessRounds != nullptr;
		int aRounds = aEndless ? *gPvzToolkitBridge.endlessRounds : 0;
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::InputInt(aEndless ? "Endless rounds" : "Endless rounds (n/a)", &aRounds) && aEndless)
			*gPvzToolkitBridge.endlessRounds = aRounds < 0 ? 0 : aRounds;
		ImGui::SameLine();
		ImGui::TextDisabled("(%s)", IsEndlessIZE() ? "IZE: next round number" : "survival / last stand only");

		ImGui::SeparatorText("Debug");
		int aDebug = gPvzToolkitBridge.debugMode != nullptr ? *gPvzToolkitBridge.debugMode : 0;
		static const char* aDebugNames[] = { "Off", "Zombie spawn", "Music", "Memory", "Collision", "Grid debug" };
		ImGui::SetNextItemWidth(220.0f);
		if (ImGui::BeginCombo("Debug text", aDebug >= 0 && aDebug < 6 ? aDebugNames[aDebug] : "?"))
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
		if (ImGui::SliderInt("Frame duration (ms)", &aFrameDuration, 1, 100) && gPvzToolkitBridge.frameDuration != nullptr)
			*gPvzToolkitBridge.frameDuration = aFrameDuration;

		bool aShowFPS = gLawnApp != nullptr && gLawnApp->mShowFPS;
		if (ImGui::Checkbox("Show FPS", &aShowFPS) && gLawnApp != nullptr)
			gLawnApp->mShowFPS = aShowFPS;

		ImGui::SeparatorText("Board");
		ImGui::Text("Rows: %d   Columns: 9   IZE: %s   Pool: %s   Roof: %s",
			aBoard->StageHas6Rows() ? 6 : 5, IsIZE() ? "yes" : "no",
			aBoard->StageHasPool() ? "yes" : "no", aBoard->StageHasRoof() ? "yes" : "no");
	}

	void DrawSlotsTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr || gPvzToolkitBridge.slotCount <= 0)
		{
			ImGui::TextDisabled("Start a level first (seed bank not ready).");
			return;
		}

		const int aSlotCount = gPvzToolkitBridge.slotCount;

		ImGui::SeparatorText("Current seed bank");
		if (ImGui::BeginTable("##slots", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Slot", ImGuiTableColumnFlags_WidthFixed, 48.0f);
			ImGui::TableSetupColumn("Card", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("Cost", ImGuiTableColumnFlags_WidthFixed, 64.0f);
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

		ImGui::SeparatorText("Replace card");
		ImGui::Text("Editing slot %d of %d", gSlotIndex + 1, aSlotCount);

		const bool aIZE = IsEndlessIZE();
		ImGui::RadioButton("Plant card", &gSlotKind, 0);
		if (aIZE)
		{
			ImGui::SameLine();
			ImGui::RadioButton("IZE zombie card", &gSlotKind, 1);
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
			if (ImGui::BeginCombo("Plant", SeedName(aSeeds.mItems[gSlotSeed])))
			{
				for (int i = 0; i < aSeeds.mCount; i++)
				{
					if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gSlotSeed == i))
						gSlotSeed = i;
				}
				ImGui::EndCombo();
			}
			ImGui::Checkbox("Imitater", &gSlotImitater);
			aPreview = SeedName(aSeeds.mItems[gSlotSeed]);
		}
		else
		{
			const SeedList& aCards = ZombieCards();
			if (gSlotSeed < 0 || gSlotSeed >= aCards.mCount)
				gSlotSeed = 0;
			FormatIZCard(aCards.mItems[gSlotSeed], aPreviewBuffer, sizeof(aPreviewBuffer));
			if (ImGui::BeginCombo("IZE card", aPreviewBuffer))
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

		if (ImGui::Button("Apply card to slot", ImVec2(300.0f, 0.0f)))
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
		ImGui::TextDisabled("-> %s", aPreview);

		ImGui::SeparatorText("Card cost");
		const int aMaxCostIndex = MaxPlantCostIndex();
		ImGui::RadioButton("Plant cost", &gCostKind, 0);
		if (aIZE)
		{
			ImGui::SameLine();
			ImGui::RadioButton("IZE zombie cost", &gCostKind, 1);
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
			if (ImGui::BeginCombo("Card to edit", SeedName(aSeeds.mItems[gCostIndex])))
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
			if (ImGui::BeginCombo("Card to edit", aLabel))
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
		ImGui::InputInt("New cost", &gCostValue);
		ImGui::SameLine();
		if (ImGui::Button("Set cost"))
		{
			int aNewCost = gCostValue < 0 ? 0 : (gCostValue > 999999 ? 999999 : gCostValue);
			SetCardCost(aIndex, aNewCost);
			gCostValueDirty = true;
		}
		ImGui::SameLine();
		ImGui::TextDisabled("current: %d", GetCardCost(aIndex));
	}

	void DrawFormationTab()
	{
		ImGui::TextWrapped("Forces the IZE formation theme of the next round only. "
			"Random = follow the normal weighted random rule.");
		if (!IsEndlessIZE())
		{
			ImGui::TextDisabled("Only available in IZE endless modes (endless / full flowers / hard / enhanced / pool night / roof night).");
			return;
		}
		if (gPvzToolkitBridge.nextIzFormation == nullptr)
		{
			ImGui::TextDisabled("Bridge not ready.");
			return;
		}

		static const char* aNames[] = {
			"Random", "Output", "Explosion", "Tilt", "Pierce", "Regen", "Mixed", "Control", "Death"
		};
		int aCurrent = *gPvzToolkitBridge.nextIzFormation;
		int aSelected = aCurrent < 0 ? 0 : (aCurrent > 7 ? 8 : aCurrent + 1);
		ImGui::SetNextItemWidth(260.0f);
		if (ImGui::BeginCombo("Next formation", aNames[aSelected]))
		{
			for (int i = 0; i < 9; i++)
			{
				if (ImGui::Selectable(aNames[i], aSelected == i))
					gFormation = i - 1;
			}
			ImGui::EndCombo();
		}

		if (ImGui::Button("Apply formation", ImVec2(260.0f, 0.0f)))
			*gPvzToolkitBridge.nextIzFormation = gFormation;

		ImGui::SameLine();
		ImGui::TextDisabled("current: %d", *gPvzToolkitBridge.nextIzFormation);

		ImGui::Separator();
		if (ImGui::Button("Reset to random", ImVec2(260.0f, 0.0f)))
			*gPvzToolkitBridge.nextIzFormation = -1;
	}

	void DrawSpawnTab()
	{
		Board* aBoard = GetBoard();
		if (aBoard == nullptr)
		{
			ImGui::TextDisabled("Start a level first.");
			return;
		}

		const int aRows = aBoard->StageHas6Rows() ? 6 : 5;
		if (gSpawnRow >= aRows)
			gSpawnRow = aRows - 1;

		ImGui::SeparatorText("Target");
		ImGui::SetNextItemWidth(120.0f);
		if (ImGui::BeginCombo("Row", std::to_string((long long)gSpawnRow + 1).c_str()))
		{
			for (int i = 0; i < aRows; i++)
				if (ImGui::Selectable(std::to_string((long long)i + 1).c_str(), gSpawnRow == i))
					gSpawnRow = i;
			ImGui::EndCombo();
		}
		ImGui::SameLine();
		ImGui::SetNextItemWidth(120.0f);
		if (ImGui::BeginCombo("Column", std::to_string((long long)gSpawnCol + 1).c_str()))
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
		if (ImGui::BeginCombo("Zombie", ZombieName(gSpawnZombie)))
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
		if (ImGui::BeginCombo("Plant", SeedName(aSeeds.mItems[gSpawnPlant])))
		{
			for (int i = 0; i < aSeeds.mCount; i++)
			{
				if (ImGui::Selectable(SeedName(aSeeds.mItems[i]), gSpawnPlant == i))
					gSpawnPlant = i;
			}
			ImGui::EndCombo();
		}

		ImGui::SeparatorText("Spawn");
		if (ImGui::Button("Zombie at row/col", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(2, gSpawnRow, gSpawnCol, gSpawnZombie, 0);
		ImGui::SameLine();
		if (ImGui::Button("Plant at row/col", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(1, gSpawnRow, gSpawnCol, aSeeds.mItems[gSpawnPlant], 0);

		if (IsIZE())
		{
			if (ImGui::Button("IZE zombie at col/row", ImVec2(230.0f, 0.0f)))
				PushToolkitCommand(15, gSpawnCol, gSpawnRow, gSpawnZombie, 0);
			ImGui::SameLine();
			if (ImGui::Button("IZE plant at col/row", ImVec2(230.0f, 0.0f)))
				PushToolkitCommand(14, gSpawnCol, gSpawnRow, aSeeds.mItems[gSpawnPlant], 0);
		}

		if (ImGui::Button("Zomboss", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(5, gSpawnRow, 0, 0, 0);
		ImGui::SameLine();
		if (ImGui::Button("Ladder at row/col", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(4, gSpawnRow, gSpawnCol, 0, 0);

		if (ImGui::Button("Grave at row/col", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(3, gSpawnRow, gSpawnCol, 0, 0);
		ImGui::SameLine();
		if (ImGui::Button("Rake at row/col", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(13, gSpawnRow, gSpawnCol, 0, 0);

		ImGui::SeparatorText("Clear");
		if (ImGui::Button("Kill all zombies", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(6, 0, 0, 0, 0);
		ImGui::SameLine();
		if (ImGui::Button("Clear all plants", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(7, 0, 0, 0, 0);

		if (ImGui::Button("Clear all grid items", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(8, 0, 0, 0, 0);
		ImGui::SameLine();
		unsigned int aGraveMask = (1u << GRIDITEM_GRAVESTONE) | (1u << GRIDITEM_LADDER) | (1u << GRIDITEM_RAKE);
		if (ImGui::Button("Clear graves/ladders/rakes", ImVec2(230.0f, 0.0f)))
			PushToolkitCommand(11, (int)aGraveMask, 0, 0, 0);
	}

	void DrawMiscTab()
	{
		ImGui::SeparatorText("One-shot profile actions");
		if (ImGui::Button("Unlock everything", ImVec2(280.0f, 0.0f)))
			gPvzToolkitBridge.command = TK_COMMAND_UNLOCK_ALL;
		ImGui::SameLine();
		ImGui::TextDisabled("level 50, all modes, coins, all store plants");

		if (ImGui::Button("Direct win current level", ImVec2(280.0f, 0.0f)))
			gPvzToolkitBridge.command = TK_COMMAND_DIRECT_WIN;

		ImGui::SeparatorText("Music");
		static const char* aMusicNames[] = {
			"Grasswalk (day)", "Moongrains (night)", "Watery Graves (pool)", "Rigor Mormist (fog)",
			"Graze the Roof", "Choose your seeds", "Crazy Dave main theme", "Zen garden",
			"Cerebrawl (puzzle)", "Loonboon (minigame)", "Conveyor", "Brainiac Maniac (boss)",
			"Zombies on your lawn", "-", "-"
		};
		int aTuneCount = (int)MusicTune::NUM_MUSIC_TUNES;
		int aTune = gMusicTune;
		if (aTune < 1 || aTune >= aTuneCount)
			aTune = 1;
		ImGui::SetNextItemWidth(320.0f);
		if (ImGui::BeginCombo("Track", aMusicNames[aTune]))
		{
			for (int i = 1; i < aTuneCount && i < 16; i++)
			{
				if (ImGui::Selectable(aMusicNames[i], gMusicTune == i))
					gMusicTune = i;
			}
			ImGui::EndCombo();
		}
		ImGui::SameLine();
		if (ImGui::Button("Play", ImVec2(120.0f, 0.0f)))
			PushToolkitCommand(9, gMusicTune, 0, 0, 0);

		ImGui::SeparatorText("Panel");
		if (ImGui::Button("Hide panel", ImVec2(200.0f, 0.0f)))
			gVisible = false;

		ImGui::Separator();
		ImGui::TextDisabled("In-process toolkit panel: works on Windows and Android.");
		ImGui::TextDisabled("On PC the external PvZToolkit.exe still works at the same time.");
		ImGui::TextDisabled("Bridge: %s v%u, size %u", gPvzToolkitBridge.magic, gPvzToolkitBridge.version, gPvzToolkitBridge.size);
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
		if (ImGui::Begin("PvZ Toolkit (in-game)", &aOpen,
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
				if (ImGui::BeginTabItem("Cheats"))
				{
					ImGui::BeginChild("##cheat_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawCheatsTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("Battle"))
				{
					ImGui::BeginChild("##battle_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawBattleTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("Slots"))
				{
					ImGui::BeginChild("##slots_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawSlotsTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("Formation"))
				{
					ImGui::BeginChild("##formation_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawFormationTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("Spawn"))
				{
					ImGui::BeginChild("##spawn_scroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
					DrawSpawnTab();
					ImGui::EndChild();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("Misc"))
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

		ImGuiIO& aIO = ImGui::GetIO();
		aIO.IniFilename = nullptr;			// never drop imgui.ini into the game folder
#ifdef __ANDROID__
		// The overlay works in the 800x600 logical canvas, so the default 13 px
		// font is the right size (no extra scale).  style.FontScaleDpi is also
		// forced to 1.0 in LawnApp::MakeWindow() on Android.
		aIO.FontGlobalScale = 1.0f;
		ImGui::GetStyle().FontScaleMain = 1.0f;
#else
		aIO.FontGlobalScale = 1.35f;		// touch friendly; default font is 13 px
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
