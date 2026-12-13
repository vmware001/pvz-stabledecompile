#include <time.h>
#include "LawnApp.h"
#include "Lawn/Board.h"
#include "Lawn/Plant.h"
#include "Lawn/Zombie.h"
#include "Lawn/Cutscene.h"
#include "GameConstants.h"
#include "Lawn/Challenge.h"
#include "Lawn/ZenGarden.h"
#include "Sexy.TodLib/Trail.h"
#include "Lawn/System/Music.h"
#include "Lawn/System/SaveGame.h"
#include "Sexy.TodLib/TodDebug.h"
#include "Sexy.TodLib/TodFoley.h"
#include "Sexy.TodLib/Attachment.h"
#include "Lawn/System/PlayerInfo.h"
#include "Lawn/System/PoolEffect.h"
#include "Lawn/System/ProfileMgr.h"
#include "Lawn/System/PopDRMComm.h"
#include "Lawn/Widget/GameButton.h"
#include "Sexy.TodLib/Reanimator.h"
#include "Lawn/Widget/UserDialog.h"
#include "Lawn/System/TypingCheck.h"
#include "Sexy.TodLib/TodParticle.h"
#include "Lawn/Widget/AwardScreen.h"
#include "Lawn/Widget/TitleScreen.h"
#include "Lawn/Widget/StoreScreen.h"
#include "Lawn/Widget/CheatDialog.h"
#include "Lawn/Widget/GameSelector.h"
#include "Lawn/Widget/CreditScreen.h"
#include "Sexy.TodLib/EffectSystem.h"
#include "Sexy.TodLib/FilterEffect.h"
#include "SexyAppFramework/Graphics.h"
#include "Sexy.TodLib/TodStringFile.h"
#include "Lawn/Widget/AlmanacDialog.h"
#include "Lawn/Widget/NewUserDialog.h"
#include "Lawn/Widget/ContinueDialog.h"
#include "Lawn/Widget/ZombatarTOS.h"
#include "Lawn/Widget/LanguageScreen.h"
#include "Lawn/System/ReanimationLawn.h"
#include "Lawn/Widget/ChallengeScreen.h"
#include "Lawn/Widget/NewOptionsDialog.h"
#include "Lawn/Widget/SeedChooserScreen.h"
#include "SexyAppFramework/WidgetManager.h"
#include "SexyAppFramework/ResourceManager.h"

#include "SexyAppFramework/Checkbox.h"
#include "SexyAppFramework/BassMusicInterface.h"
#include "SexyAppFramework/Dialog.h"
#include "SexyAppFramework/resource.h"

#ifdef __ANDROID__
#include "SexyAppFramework/platform/android/AndroidAudio.h"
#include "SexyAppFramework/platform/android/AndroidDebug.h"
#endif

#include "Lawn/SeedPacket.h"

#include "Sexy.TodLib/Definition.h"

#include "portaudio.h"

#include "Editor/ParticleScreen.h"
#include "SexyAppFramework/D3DInterface.h"

#include "Lawn/Widget/MoreSettingsDialog.h"

#include <windows.h>
#include <windowsx.h>
#include <winhttp.h>
#if defined(_MSC_VER)
#pragma comment(lib, "winhttp.lib")
#endif

bool gIsPartnerBuild = false;
bool gSlowMo = false;  //0x6A9EAA
bool gFastMo = false;  //0x6A9EAB
LawnApp* gLawnApp = nullptr;  //0x6A9EC0

// ---- PvZ Toolkit 桥接表 ----
// 修改器通过扫描 "PTKBRIDGE1" 找到这张表, 直接拿到各字段地址,
// 不再依赖版本相关的硬编码偏移.
PvzToolkitBridgeV1 gPvzToolkitBridge = {
	"PTKBRIDGE1", 1, sizeof(PvzToolkitBridgeV1),
	nullptr, nullptr, nullptr, 0,
	nullptr, nullptr, nullptr, nullptr, nullptr,
	{ nullptr }, { nullptr }, nullptr, nullptr,
	nullptr, 0, TK_COMMAND_NONE,
	0, 0,
	{ 0 }, { 0 }, { 0 }, { 0 }, { 0 },
	nullptr, nullptr, nullptr, nullptr, nullptr,
	{ 0 }, nullptr, 0, nullptr
};

extern unsigned int gPvzToolkitCheatDotRequestSeq;   // 2026-12-08: 作弊红点一次性请求
extern bool ToolkitShouldDrawCheatDot();   // 2026-12-08: 作弊小红点
static void PvzToolkitBridgeUpdate()
{
	Board* aBoard = gLawnApp != nullptr ? gLawnApp->mBoard : nullptr;
	SeedBank* aBank = aBoard != nullptr ? aBoard->mSeedBank : nullptr;

	gPvzToolkitBridge.lawn = gLawnApp;
	gPvzToolkitBridge.board = aBoard;
	gPvzToolkitBridge.seedBank = aBank;

	int aCount = aBank != nullptr ? aBank->mNumPackets : 0;
	if (aCount > 16) aCount = 16;
	gPvzToolkitBridge.slotCount = aCount;

	gPvzToolkitBridge.sun = aBoard != nullptr ? &aBoard->mSunMoney : nullptr;
	gPvzToolkitBridge.money = gLawnApp != nullptr && gLawnApp->mPlayerInfo != nullptr ? &gLawnApp->mPlayerInfo->mCoins : nullptr;
	gPvzToolkitBridge.level = gLawnApp != nullptr && gLawnApp->mPlayerInfo != nullptr ? &gLawnApp->mPlayerInfo->mLevel : nullptr;
	gPvzToolkitBridge.gameMode = gLawnApp != nullptr ? (int*)&gLawnApp->mGameMode : nullptr;
	gPvzToolkitBridge.gameScene = gLawnApp != nullptr ? (int*)&gLawnApp->mGameScene : nullptr;
	gPvzToolkitBridge.adventureLevel = aBoard != nullptr ? (int*)&aBoard->mLevel : nullptr;
	gPvzToolkitBridge.endlessRounds = aBoard != nullptr && aBoard->mChallenge != nullptr ? (int*)&aBoard->mChallenge->mSurvivalStage : nullptr;

	gPvzToolkitBridge.spawnList = aBoard != nullptr ? (void*)&aBoard->mZombiesInWave[0][0] : nullptr;
	gPvzToolkitBridge.spawnType = aBoard != nullptr ? (void*)&aBoard->mZombieAllowed[0] : nullptr;
	gPvzToolkitBridge.frameDuration = gLawnApp != nullptr ? &gLawnApp->mFrameTime : nullptr;
	gPvzToolkitBridge.debugMode = aBoard != nullptr ? (int*)&aBoard->mDebugTextMode : nullptr;
	if (gPvzToolkitBridge.appDataPath[0] == 0)
	{
		std::string aPath = Sexy::GetAppDataFolder();
		strncpy(gPvzToolkitBridge.appDataPath, aPath.c_str(), sizeof(gPvzToolkitBridge.appDataPath) - 1);
		gPvzToolkitBridge.appDataPath[sizeof(gPvzToolkitBridge.appDataPath) - 1] = 0;
	}
	gPvzToolkitBridge.scene = aBoard != nullptr ? (int*)&aBoard->mBackground : nullptr;
	bool aUseIZombieCosts = gLawnApp != nullptr && gLawnApp->IsEndlessIZombie(gLawnApp->mGameMode);
	gPvzToolkitBridge.plantCosts = aUseIZombieCosts ? GetIZombiePlantCosts(gLawnApp->mGameMode) : &gPlantDefs[0].mSeedCost;
	gPvzToolkitBridge.plantCostStride = aUseIZombieCosts ? sizeof(int) : sizeof(PlantDefinition);
	gPvzToolkitBridge.nextIzFormation = &gIZombieNextFormation;

	gPvzToolkitBridge.treeHeight = nullptr;
	if (gLawnApp != nullptr && gLawnApp->mPlayerInfo != nullptr && gLawnApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		gPvzToolkitBridge.treeHeight = (int*)&gLawnApp->mPlayerInfo->mChallengeRecords[gLawnApp->GetCurrentChallengeIndex()];

	if (gLawnApp != nullptr && gLawnApp->mPlayerInfo != nullptr)
	{
		PlayerInfo* aInfo = gLawnApp->mPlayerInfo;
		unsigned int aFlags = gPvzToolkitBridge.flags;
		auto refill = [&](StoreItem theItem)
		{
			if (aInfo->mPurchases[(int)theItem] < PURCHASE_COUNT_OFFSET + 10)
				aInfo->mPurchases[(int)theItem] = PURCHASE_COUNT_OFFSET + 10;
		};
		if (aFlags & TK_CHEAT_FERTILIZER)	refill(StoreItem::STORE_ITEM_FERTILIZER);
		if (aFlags & TK_CHEAT_BUG_SPRAY)	refill(StoreItem::STORE_ITEM_BUG_SPRAY);
		if (aFlags & TK_CHEAT_TREE_FOOD)	refill(StoreItem::STORE_ITEM_TREE_FOOD);
		if (aFlags & TK_CHEAT_CHOCOLATE)	refill(StoreItem::STORE_ITEM_CHOCOLATE);

		if ((gPvzToolkitBridge.flags & TK_CHEAT_STOP_SPAWNING) && aBoard != nullptr)
		{
			aBoard->mZombieCountDown = 99999;
			aBoard->mHugeWaveCountDown = 99999;
		}
		if ((gPvzToolkitBridge.flags & TK_CHEAT_MUSHROOM_AWAKE) && aBoard != nullptr)
		{
			Plant* aPlant = nullptr;
			while (aBoard->IteratePlants(aPlant))
			{
				if (aPlant->mIsAsleep)
					aPlant->SetSleeping(false);   // 正确唤醒: 移除睡觉贴图/动画, 而不是只改逻辑标志
			}
		}
		if ((gPvzToolkitBridge.flags & TK_CHEAT_UNLOCK_LIMBO) && gLawnApp->mGameSelector != nullptr)
			gLawnApp->mGameSelector->mUnlockSelectorCheat = true;

		if (gPvzToolkitBridge.command == TK_COMMAND_UNLOCK_ALL)
		{
			gPvzToolkitCheatDotRequestSeq++;   // 一次性作弊: 红点 1 秒
			aInfo->mLevel = 50;
			aInfo->mFinishedAdventure = 1;
			aInfo->mHasUnlockedMinigames = true;
			aInfo->mHasUnlockedPuzzleMode = true;
			aInfo->mHasUnlockedSurvivalMode = true;
			aInfo->mHasSeenUpsell = true;
			aInfo->mCoins = aInfo->mCoins < 10000000 ? 10000000 : aInfo->mCoins;
			for (int i = (int)StoreItem::STORE_ITEM_PLANT_GATLINGPEA; i <= (int)StoreItem::STORE_ITEM_PLANT_IMITATER; ++i)
				aInfo->mPurchases[i] = 1;
			for (int i = 0; i < NUM_CHALLENGE_MODES; ++i)
			{
				if (aInfo->mChallengeRecords[i] < 1)
					aInfo->mChallengeRecords[i] = 1;
			}

			if (gLawnApp->mGameSelector != nullptr)
				gLawnApp->mGameSelector->SyncProfile(false);
			aInfo->SaveDetails();

			gPvzToolkitBridge.command = TK_COMMAND_NONE;
		}
	}

	if (gPvzToolkitBridge.command == TK_COMMAND_DIRECT_WIN && gLawnApp != nullptr && gLawnApp->mBoard != nullptr)
	{
		gPvzToolkitCheatDotRequestSeq++;   // 一次性作弊: 红点 1 秒
		gLawnApp->mBoard->ToolkitDirectWin();
		gPvzToolkitBridge.command = TK_COMMAND_NONE;
	}

	for (int i = 0; i < 16; ++i)
	{
		if (aBank != nullptr && i < aCount)
		{
			SeedPacket& aPacket = aBank->mSeedPackets[i];
			gPvzToolkitBridge.packetType[i] = (int*)&aPacket.mPacketType;
			gPvzToolkitBridge.packetImitater[i] = (int*)&aPacket.mImitaterType;
			if (aPacket.mPacketType == SeedType::SEED_IMITATER)
				gPvzToolkitBridge.packetDisplayType[i] = (int)aPacket.mImitaterType + 48;
			else if (Challenge::IsZombieSeedType(aPacket.mPacketType))
				gPvzToolkitBridge.packetDisplayType[i] = (int)Challenge::IZombieSeedTypeToZombieType(aPacket.mPacketType);
			else
				gPvzToolkitBridge.packetDisplayType[i] = (int)aPacket.mPacketType;
			// Slots are empty during seed selection. SEED_NONE is not a plant definition.
			gPvzToolkitBridge.packetCost[i] = aPacket.mPacketType == SEED_NONE ? -1 :
				aBoard->GetCurrentPlantCost(aPacket.mPacketType, aPacket.mImitaterType);
		}
		else
		{
			gPvzToolkitBridge.packetType[i] = nullptr;
			gPvzToolkitBridge.packetImitater[i] = nullptr;
			gPvzToolkitBridge.packetDisplayType[i] = -1;
			gPvzToolkitBridge.packetCost[i] = -1;
		}
	}

	while (gPvzToolkitBridge.cmdTail != gPvzToolkitBridge.cmdHead)
	{
		unsigned int aIndex = gPvzToolkitBridge.cmdTail & 63;
		int aCode = gPvzToolkitBridge.cmdCode[aIndex];
		int aA = gPvzToolkitBridge.cmdA[aIndex];
		int aB = gPvzToolkitBridge.cmdB[aIndex];
		int aC = gPvzToolkitBridge.cmdC[aIndex];
		int aD = gPvzToolkitBridge.cmdD[aIndex];
		gPvzToolkitBridge.cmdTail++;
		gPvzToolkitCheatDotRequestSeq++;   // 一次性命令: 红点 1 秒

		Board* aBoard = gLawnApp != nullptr ? gLawnApp->mBoard : nullptr;
		if (aBoard == nullptr)
			continue;

		switch (aCode)
		{
		case 1: // 种植物: a=row, b=col, c=type, d=imitater
		{
			Plant* aPlant = aBoard->NewPlant(aB, aA, (SeedType)aC, aD ? (SeedType)aC : SeedType::SEED_NONE);
			if (aPlant != nullptr && gLawnApp->IsIZombieLevel() && aBoard->mChallenge != nullptr)
				aBoard->mChallenge->IZombieSetupPlant(aPlant);
			break;
		}
		case 2: // 放僵尸: a=row, b=col, c=type
		{
			Zombie* aZombie = aBoard->AddZombieInRow((ZombieType)aC, aA, 0);
			if (aZombie != nullptr)
				aZombie->mPosX = aBoard->GridToPixelX(aB, aA) - 30.0f;
			break;
		}
		case 3: // 墓碑
			aBoard->AddAGraveStone(aB, aA);
			break;
		case 4: // 梯子
			aBoard->AddALadder(aB, aA);
			break;
		case 5: // 僵王
			aBoard->AddZombieInRow(ZombieType::ZOMBIE_BOSS, aA >= 0 ? aA : 0, 0);
			break;
		case 6: // 清空僵尸
			aBoard->RemoveAllZombies();
			break;
		case 7: // 清空植物
		{
			Plant* aPlant = nullptr;
			while (aBoard->IteratePlants(aPlant))
				aPlant->Die();
			break;
		}
		case 8: // 清空场地物件
		{
			GridItem* aItem = nullptr;
			while (aBoard->IterateGridItems(aItem))
				aItem->GridItemDie();
			break;
		}
		case 9: // 背景音乐
			if (gLawnApp->mMusic != nullptr)
				gLawnApp->mMusic->PlayMusic((MusicTune)aA);
			break;
		case 10: // 切换场地
			aBoard->PickBackground();
			break;
		case 11: // 按位掩码清除场地物件
		{
			GridItem* aItem = nullptr;
			while (aBoard->IterateGridItems(aItem))
				if (aItem->mGridItemType >= 0 && aItem->mGridItemType < 31 && (aA & (1 << aItem->mGridItemType)))
					aItem->GridItemDie();
			break;
		}
		case 12: // 设置植物唤醒/成长状态
		{
			Plant* aPlant = aBoard->GetTopPlantAt(aB, aA, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
			if (aPlant != nullptr)
			{
				if (aC >= 0)
					aPlant->SetSleeping(aC == 0);
				if (aD != 0 && aPlant->mSeedType == SEED_POTATOMINE)
					aPlant->mState = STATE_POTATO_ARMED;
				else if (aD != 0 && aPlant->mSeedType == SEED_SUNSHROOM)
					aPlant->mState = STATE_SUNSHROOM_BIG;
			}
			break;
		}
		case 15: // 在指定格放置僵尸: a=列 b=行 c=僵尸类型
		{
			if (aBoard->mChallenge != nullptr)
				aBoard->mChallenge->IZombiePlaceZombie((ZombieType)aC, aA, aB);
			break;
		}
		case 14: // 在指定格放置植物: a=列 b=行 c=植物类型
		{
			Plant* aPlant = aBoard->NewPlant(aA, aB, (SeedType)aC, SeedType::SEED_NONE);
			if (aPlant != nullptr && gLawnApp->IsIZombieLevel() && aBoard->mChallenge != nullptr)
				aBoard->mChallenge->IZombieSetupPlant(aPlant);
			if (aPlant != nullptr && aPlant->mIsAsleep)
				aPlant->SetSleeping(false);
			break;
		}
		case 13: // 在指定行放置钉耙
		{
			GridItem* aRake = aBoard->mGridItems.DataArrayAlloc();
			aRake->mGridItemType = GRIDITEM_RAKE;
			aRake->mGridX = aB;
			aRake->mGridY = aA;
			aRake->mPosX = aBoard->GridToPixelX(aB, aA);
			aRake->mPosY = aBoard->GridToPixelY(aB, aA);
			aRake->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, aA, 9);
			aRake->mGridItemReanimID = gLawnApp->ReanimationGetID(aBoard->CreateRakeReanim(aB, aA, 0));
			aRake->mGridItemState = GRIDITEM_STATE_RAKE_ATTRACTING;
			break;
		}
		}
	}

	gPvzToolkitBridge.plantCount = 0;
	gPvzToolkitBridge.gridItemCount = 0;
	if (aBoard != nullptr)
	{
		Plant* aPlant = nullptr;
		while (aBoard->IteratePlants(aPlant) && gPvzToolkitBridge.plantCount < 96)
		{
			int i = gPvzToolkitBridge.plantCount++;
			gPvzToolkitBridge.plantType[i] = aPlant->mSeedType;
			gPvzToolkitBridge.plantRow[i] = aPlant->mRow;
			gPvzToolkitBridge.plantCol[i] = aPlant->mPlantCol;
			gPvzToolkitBridge.plantImitater[i] = aPlant->mSeedType == SEED_IMITATER || aPlant->mImitaterType != SEED_NONE;
			gPvzToolkitBridge.plantAwake[i] = !aPlant->mIsAsleep;
		}
		GridItem* aItem = nullptr;
		while (aBoard->IterateGridItems(aItem) && gPvzToolkitBridge.gridItemCount < 96)
		{
			int i = gPvzToolkitBridge.gridItemCount++;
			gPvzToolkitBridge.gridItemType[i] = aItem->mGridItemType;
			gPvzToolkitBridge.gridItemRow[i] = aItem->mGridY;
			gPvzToolkitBridge.gridItemCol[i] = aItem->mGridX;
		}
	}
}

int gSlowMoCounter = 0;  //0x6A9EC4

#include "SexyAppFramework/Debug.h"

#include <SDL3/SDL.h>
#include "SexyAppFramework/SDL3Image.h"
SDL_Window* LawnApp::mSDLWindow = nullptr;
SDL_Renderer* LawnApp::mSDLRenderer = nullptr;
SDL_Cursor* LawnApp::mSDLPointerCursor = nullptr;
SDL_Cursor* LawnApp::mSDLHandCursor = nullptr;
SDL_Cursor* LawnApp::mSDLDraggingCursor = nullptr;
SDL_Cursor* LawnApp::mSDLTextCursor = nullptr;
SDL_Cursor* LawnApp::mSDLWaitCursor = nullptr;
SDL_Cursor* LawnApp::mSDLNoCursor = nullptr;

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#ifdef __ANDROID__
#include "SexyAppFramework/ToolkitOverlay.h"
#endif
#ifdef __ANDROID__
#include "SexyAppFramework/platform/android/AndroidDebug.h"
#endif

#ifndef __ANDROID__
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}
#endif

#include <SDL3_ttf/SDL_ttf.h>

#include <thread>

bool LawnApp::mIsPlayingVideo = false;

// I wouldn't be able to make this without Codotaku. Huge W for them
bool LawnApp::PlayVideo(std::string url, bool isSkipable, Color bgColor)
{
#ifdef __ANDROID__
	// M1: the ffmpeg/libav video path is not compiled on Android (no libav in
	// the APK).  Callers only use PlayVideo for optional intro videos.
	(void)isSkipable;
	(void)bgColor;
	mIsPlayingVideo = false;
	TodTrace("Video playback disabled on Android: %s\n", url.c_str());
	return false;
#else
	mIsPlayingVideo = true;

	AVFormatContext* format_context = NULL;
	const int ret = avformat_open_input(&format_context, url.c_str(), NULL, NULL);
	if (ret < 0) 
	{
		TodTrace("Video: %s is missing or corrupted!\n", url.c_str());
		return false;
	}

	SDL_HideCursor();

	const AVCodec* video_codec = NULL;
	const int video_stream_index = av_find_best_stream(format_context, AVMEDIA_TYPE_VIDEO, -1, -1, &video_codec, 0);
	const AVStream* video_stream = format_context->streams[video_stream_index];

	const AVCodec* audio_codec = NULL;
	const int  audio_stream_index = av_find_best_stream(format_context, AVMEDIA_TYPE_AUDIO, -1, video_stream_index, &audio_codec, 0);
	const AVStream* audio_stream = format_context->streams[audio_stream_index];

	AVCodecContext* video_decoder = avcodec_alloc_context3(video_codec);
	video_decoder->thread_count = 0;
	avcodec_parameters_to_context(video_decoder, video_stream->codecpar);
	avcodec_open2(video_decoder, video_codec, NULL);

	AVCodecContext* audio_decoder = avcodec_alloc_context3(audio_codec);
	audio_decoder->thread_count = 0;
	avcodec_parameters_to_context(audio_decoder, audio_stream->codecpar);
	avcodec_open2(audio_decoder, audio_codec, NULL);

	AVPacket* packet = av_packet_alloc();
	AVFrame* frame = av_frame_alloc();

	SDL_AudioSpec audio_spec = { SDL_AUDIO_F32, audio_decoder->ch_layout.nb_channels, audio_decoder->sample_rate };
	SDL_AudioStream* audio_playback_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_spec, NULL, NULL);
	SDL_ResumeAudioStreamDevice(audio_playback_stream);

	SDL_Texture* texture = SDL_CreateTexture(mSDLRenderer, SDL_PIXELFORMAT_YV12, SDL_TEXTUREACCESS_STREAMING, video_decoder->width, video_decoder->height);
	SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);

	SDL_SetRenderDrawColor(mSDLRenderer, bgColor.mRed, bgColor.mGreen, bgColor.mBlue, bgColor.mAlpha);
	SDL_RenderClear(mSDLRenderer);

	bool willShutdown = false;

	Uint64 start_ns = 0;
	Uint64 curElapsed = 0;

	while (av_read_frame(format_context, packet) >= 0) {
		mLastUserInputTick = mLastTimerTime;

		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			switch (event.type)
			{
			case SDL_EVENT_QUIT:
				willShutdown = true;
				break;
			case SDL_EVENT_WINDOW_FOCUS_GAINED:
				mActive = true;
				RehupFocus();
				EnforceCursor();
				break;
			case SDL_EVENT_WINDOW_FOCUS_LOST:
				if (!(gPvzToolkitBridge.flags & TK_CHEAT_BACKGROUND))
					mActive = false;
				RehupFocus();
				break;
			case SDL_EVENT_KEY_DOWN:
			{
				mLastUserInputTick = mLastTimerTime;
				if (mDebugKeysEnabled)
				{
					if (DebugKeyDown(GetKeyCodeFromCodeSDL(event.key.key)))
						break;
				}
				else
				{
					KeyCode theKey = GetKeyCodeFromCodeSDL(event.key.key);
					if (theKey == KEYCODE_F10)
					{
						TakeScreenshot();
						break;
					}
					else if (theKey == KeyCode::KEYCODE_F11)
					{
						gLawnApp->SwitchScreenMode(!gLawnApp->mIsWindowed, true);
						break;
					}
				}

				if (isSkipable && event.key.key == SDLK_ESCAPE)
				{
					mIsPlayingVideo = false;
					break;
				}

				int theChar = GetKeyCodeFromCodeSDL(event.key.key);

				if ((theChar < KEYCODE_ASCIIBEGIN || theChar > KEYCODE_ASCIIEND) && (theChar < KEYCODE_ASCIIBEGIN2 || theChar > KEYCODE_ASCIIEND2))
				{
					theChar = -1;
				}

				switch (event.key.key)
				{
				case SDLK_KP_PLUS:   theChar = '+'; break;
				case SDLK_KP_MINUS:  theChar = '-'; break;
				case SDLK_KP_MULTIPLY: theChar = '*'; break;
				case SDLK_SLASH:
				case SDLK_KP_DIVIDE: theChar = '/'; break;
				case SDLK_KP_PERIOD: theChar = '.'; break;

				case SDLK_KP_0: theChar = '0'; break;
				case SDLK_KP_1: theChar = '1'; break;
				case SDLK_KP_2: theChar = '2'; break;
				case SDLK_KP_3: theChar = '3'; break;
				case SDLK_KP_4: theChar = '4'; break;
				case SDLK_KP_5: theChar = '5'; break;
				case SDLK_KP_6: theChar = '6'; break;
				case SDLK_KP_7: theChar = '7'; break;
				case SDLK_KP_8: theChar = '8'; break;
				case SDLK_KP_9: theChar = '9'; break;
				}

				if (theChar == 'D' && (mWidgetManager != NULL) && (mWidgetManager->mKeyDown[KEYCODE_CONTROL]) && (mWidgetManager->mKeyDown[KEYCODE_MENU]))
				{
					PlaySoundA("c:\\windows\\media\\Windows XP Menu Command.wav", NULL, SND_ASYNC);
					mDebugKeysEnabled = !mDebugKeysEnabled;
				}

				mWidgetManager->KeyDown(GetKeyCodeFromCodeSDL(event.key.key));

				if (!SDL_TextInputActive(mSDLWindow)) {

					bool shift = (event.key.mod & SDL_KMOD_SHIFT) != 0;
					bool caps = (event.key.mod & SDL_KMOD_CAPS) != 0;

					SexyChar c = theChar;

					if (isalpha(c))
					{
						if (shift ^ caps)
							c = toupper(c);
						else
							c = tolower(c);
					}
					mWidgetManager->KeyChar(c);
				}

				break;
			}
			case SDL_EVENT_KEY_UP:
				mLastUserInputTick = mLastTimerTime;
				mWidgetManager->KeyUp(GetKeyCodeFromCodeSDL(event.key.key));
				break;
			}
		}

		if (!mIsPlayingVideo || willShutdown)
		{
			SDL_RenderClear(mSDLRenderer);
			av_packet_unref(packet);
			break;
		}

		std::vector<std::thread> _jobs;

		curElapsed = SDL_GetTicksNS();

		if (packet->stream_index == video_stream_index && start_ns != 0) {
			const int width = mWidth;
			const int height = mHeight;

			_jobs.emplace_back(std::thread([video_decoder, packet, frame, &start_ns, video_stream, texture, width, height, curElapsed]() {
				avcodec_send_packet(video_decoder, packet);					
				while (avcodec_receive_frame(video_decoder, frame) == 0) {
					const double frame_time_s = (double)frame->pts * av_q2d(video_stream->time_base);
					const Uint64 elapsed_time_ns = curElapsed - start_ns;
					const double elapsed_time_s = (double)elapsed_time_ns / SDL_NS_PER_SECOND;
					const double delay_s = frame_time_s - elapsed_time_s;
					if (delay_s > 0) SDL_Delay((Uint32)(delay_s * SDL_MS_PER_SECOND));
					else if (delay_s < -0.5) continue;

					SDL_UpdateYUVTexture(texture, NULL,
						frame->data[0], frame->linesize[0],
						frame->data[1], frame->linesize[1],
						frame->data[2], frame->linesize[2]);

					const float frame_width = (float)video_decoder->width;
					const float frame_height = (float)video_decoder->height;
					const float scale_w = (float)width / frame_width;
					const float scale_h = (float)height / frame_height;
					const float scale = SDL_max(scale_w, scale_h);
					SDL_FRect dstrect;
					dstrect.w = frame_width * scale;
					dstrect.h = frame_height * scale;
					dstrect.x = ((float)width - dstrect.w) / 2;
					dstrect.y = ((float)height - dstrect.h) / 2;

					SDL_RenderTexture(mSDLRenderer, texture, NULL, &dstrect);
					SDL_RenderPresent(mSDLRenderer);
				}
				av_packet_unref(packet);
			}));
		}
		else if (packet->stream_index == audio_stream_index) {
			_jobs.emplace_back(std::thread([audio_decoder, packet, frame, audio_playback_stream, &start_ns, curElapsed]() {
				avcodec_send_packet(audio_decoder, packet);
				while (avcodec_receive_frame(audio_decoder, frame) == 0) {
					if (start_ns == 0) start_ns = curElapsed;

					SDL_PutAudioStreamPlanarData(audio_playback_stream, (const void* const*)frame->data, audio_decoder->ch_layout.nb_channels, frame->nb_samples);
				}
				av_packet_unref(packet);
			}));
		}

		for (auto& job : _jobs) {
			job.join();
		}
	}
	
	SDL_DestroyTexture(texture);

	mIsPlayingVideo = false;

	SDL_ShowCursor();

	if (willShutdown) Shutdown();

	return true;
#endif // __ANDROID__
}

void LawnApp::MakeWindow()
{
	//SexyAppBase::MakeWindow();
	if (mSDLWindow != nullptr) {
		SDL_DestroyRenderer(mSDLRenderer);
		SDL_DestroyWindow(mSDLWindow);
	}

	if (mDDInterface == nullptr) {
		mDDInterface = new DDInterface(this);
	}

	if (IsScreenSaver())
	{
		mTitle = _S("Zen Garden");
		mIsWindowed = false;
		mFullScreenWindow = true;
	}
	else if (IsPreviewSaver())
	{
		mTitle = _S("Zen Garden Preview");
		mIsWindowed = true;
		mFullScreenWindow = false;
	}
	else if (IsParticleEditor())
	{
		mTitle = _S("Particle Editor v0.1 by @inliothixie");
		mIsWindowed = true;
		mFullScreenWindow = false;
	}

	mWidth = 800;
	mHeight = 600;
#ifdef _ULTRA_WIDESCREEN
	mWidth = 1280;
	mHeight = 720;

	mDDInterface->mWideScreenOffsetX = 240;
	mDDInterface->mWideScreenOffsetY = 60;
#elif defined(_WIDE_SCREEN)
	mWidth = 1066;
	mHeight = 600;

	mDDInterface->mWideScreenOffsetX = 133;
#endif

	gBoardBounds = Rect{ 0, 0, mWidth, mHeight };

	unsigned long long windowFlags = 0UL;
	if (!IsParticleEditor()) windowFlags |= SDL_WINDOW_RESIZABLE;
	if (IsScreenSaver() || !mIsWindowed) windowFlags |= SDL_WINDOW_FULLSCREEN;
	windowFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

	SDL_RendererLogicalPresentation presentationMode;

	mSDLWindow = SDL_CreateWindow(mTitle.c_str(), mWidth, mHeight, windowFlags);
	// 测试用: 允许把窗口直接创建在屏幕外(PVZ_WINDOW_X), 便于无人值守静默测试时不打扰用户.
	if (mSDLWindow != nullptr)
	{
		const char* aTestWindowX = getenv("PVZ_WINDOW_X");
		if (aTestWindowX != nullptr)
			SDL_SetWindowPosition(mSDLWindow, atoi(aTestWindowX), 0);
	}
#ifdef __ANDROID__
	// Android has no D3D/desktop-GL backends: use SDL's default (OpenGL ES) and
	// only steer away from the "gpu" backend, which cannot read pixels back for
	// ReanimatorCache.
	mSDLRenderer = SDL_CreateRenderer(mSDLWindow, nullptr);
	{
		const char* aName = mSDLRenderer ? SDL_GetRendererName(mSDLRenderer) : nullptr;
		if (aName != nullptr && strcmp(aName, "gpu") == 0)
		{
			SDL_DestroyRenderer(mSDLRenderer);
			mSDLRenderer = SDL_CreateRenderer(mSDLWindow, "opengles2");
			if (mSDLRenderer == nullptr)
				mSDLRenderer = SDL_CreateRenderer(mSDLWindow, nullptr);
		}
	}
#else
	// 部分机器的 SDL3 默认选中不支持纹理回读的渲染后端(如 gpu), 会导致
	// ReanimatorCache 回读崩溃; 按回读兼容性排序指定优先级, 游戏其余渲染不受影响。
	SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11,direct3d12,opengl,gpu,software");
	mSDLRenderer = SDL_CreateRenderer(mSDLWindow, nullptr);
	{
		// 若仍落到 gpu 后端(不支持纹理回读), 强制换成 direct3d11 / opengl
		const char* aName = mSDLRenderer ? SDL_GetRendererName(mSDLRenderer) : nullptr;
		if (aName != nullptr && strcmp(aName, "gpu") == 0)
		{
			SDL_DestroyRenderer(mSDLRenderer);
			mSDLRenderer = SDL_CreateRenderer(mSDLWindow, "direct3d11");
			if (mSDLRenderer == nullptr)
				mSDLRenderer = SDL_CreateRenderer(mSDLWindow, "opengl");
			if (mSDLRenderer == nullptr)
				mSDLRenderer = SDL_CreateRenderer(mSDLWindow, nullptr);
		}
	}
#endif
	CacheDiag::SessionBegin();
	char aProbeDetail[512] = { 0 };
	bool aProbeOk = false;
#ifndef __ANDROID__
	// 回读能力探测 + 后端自动回退: 部分显卡/驱动上当前后端的 TARGET 纹理回读会失败
	// (或 SDL 落到不支持回读的 gpu 后端), 会让 ReanimatorCache 的卡图/压扁图退化。
	// 启动时用一张 16x16 TARGET 纹理做 清屏->回读 探测, 失败则按回读兼容性顺序尝试
	// 其它后端, 记录最终后端; 仍失败则走“TARGET 纹理直接绘制 + 压扁纹理压缩”兜底。
	{
		aProbeOk = ReanimatorCacheProbeReadback(mSDLRenderer, aProbeDetail, (int)sizeof(aProbeDetail));
		const char* aRendererName = mSDLRenderer ? SDL_GetRendererName(mSDLRenderer) : "(null)";
		CacheDiag::Log("[probe] renderer=%s ok=%d detail=%s", aRendererName ? aRendererName : "(null)", (int)aProbeOk, aProbeDetail);
		bool aForceNoReadback = false;
		{
			const char* aEnv = getenv("PVZ_FORCE_NO_READBACK");
			aForceNoReadback = aEnv != nullptr && aEnv[0] != '\0' && strcmp(aEnv, "0") != 0;
		}
		if (!aProbeOk && !aForceNoReadback)
		{
			static const char* aCandidates[] = { "direct3d11", "opengl", "d3d12", "software" };
			const char* aCurrentName = mSDLRenderer ? SDL_GetRendererName(mSDLRenderer) : nullptr;
			for (int i = 0; i < 4; i++)
			{
				if (aCurrentName != nullptr && strcmp(aCurrentName, aCandidates[i]) == 0)
					continue;
				SDL_Renderer* aCandidate = SDL_CreateRenderer(mSDLWindow, aCandidates[i]);
				if (aCandidate == nullptr)
				{
					CacheDiag::Log("[probe] candidate %s create FAILED: %s", aCandidates[i], SDL_GetError());
					continue;
				}
				char aCandidateDetail[512] = { 0 };
				bool aCandidateOk = ReanimatorCacheProbeReadback(aCandidate, aCandidateDetail, (int)sizeof(aCandidateDetail));
				CacheDiag::Log("[probe] candidate %s ok=%d detail=%s", aCandidates[i], (int)aCandidateOk, aCandidateDetail);
				if (aCandidateOk)
				{
					SDL_DestroyRenderer(mSDLRenderer);
					mSDLRenderer = aCandidate;
					aProbeOk = true;
					CacheDiag::Log("[probe] switched renderer to %s (TARGET readback works)", aCandidates[i]);
					break;
				}
				SDL_DestroyRenderer(aCandidate);
			}
		}
		if (aForceNoReadback)
		{
			CacheDiag::Log("[probe] PVZ_FORCE_NO_READBACK=1: 强制按“回读不可用”处理(测试兜底路径)");
			aProbeOk = false;
		}
		ReanimatorCacheSetReadbackUsable(aProbeOk, aProbeOk ? "startup TARGET readback probe OK" : "startup TARGET readback probe failed or forced off");
		ReanimatorCacheResetRendererInfo();
	}
#endif
	{
		// 记录实际后端/尺寸/回读探测结果便于远程诊断; 详细日志见同目录 cache_diag.txt
		const char* aRendererName = mSDLRenderer ? SDL_GetRendererName(mSDLRenderer) : "(null)";
		SDL_DisplayID aDisplay = SDL_GetPrimaryDisplay();
		const SDL_DisplayMode* aMode = SDL_GetCurrentDisplayMode(aDisplay);
		int aOutputW = 0, aOutputH = 0;
		int aWindowW = 0, aWindowH = 0, aPixelW = 0, aPixelH = 0;
		if (mSDLRenderer) SDL_GetRenderOutputSize(mSDLRenderer, &aOutputW, &aOutputH);
		if (mSDLWindow)
		{
			SDL_GetWindowSize(mSDLWindow, &aWindowW, &aWindowH);
			SDL_GetWindowSizeInPixels(mSDLWindow, &aPixelW, &aPixelH);
		}
		Sint64 aMaxTex = 0;
		if (mSDLRenderer)
			aMaxTex = SDL_GetNumberProperty(SDL_GetRendererProperties(mSDLRenderer), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0);
		float aCacheScale = (aMode && aMode->h > 0) ? (float)aMode->h / 600.0f : 1.0f;
		float aContentScale = aDisplay ? SDL_GetDisplayContentScale(aDisplay) : 0.0f;
		const char* aReadbackText = ReanimatorCacheIsReadbackUsable() ? "ok" : "unavailable";

		FILE* rf = fopen("renderer.txt", "w");
		if (rf)
		{
			fprintf(rf, "renderer=%s\n", aRendererName ? aRendererName : "(null)");
			fprintf(rf, "sdl=%d.%d.%d\n", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
			fprintf(rf, "display_mode=%dx%d content_scale=%.2f\n", aMode ? aMode->w : 0, aMode ? aMode->h : 0, aContentScale);
			fprintf(rf, "window=%dx%d pixels=%dx%d output=%dx%d logical=%dx%d\n", aWindowW, aWindowH, aPixelW, aPixelH, aOutputW, aOutputH, mWidth, mHeight);
			fprintf(rf, "max_texture_size=%d\n", (int)aMaxTex);
			fprintf(rf, "cache_scale=%.3f\n", aCacheScale);
			fprintf(rf, "readback=%s\n", aReadbackText);
			fprintf(rf, "readback_probe=%s\n", aProbeDetail[0] != '\0' ? aProbeDetail : (aProbeOk ? "OK" : "FAILED"));
			fprintf(rf, "cache_diag=cache_diag.txt (最近 3 次启动的详细诊断)\n");
			fclose(rf);
		}
		CacheDiag::Log("[display] mode=%dx%d content_scale=%.2f cache_scale=%.3f dpi_scale_guess=%.3f",
			aMode ? aMode->w : 0, aMode ? aMode->h : 0, aContentScale, aCacheScale, aCacheScale);
		CacheDiag::Log("[window] size=%dx%d pixels=%dx%d render_output=%dx%d logical=%dx%d",
			aWindowW, aWindowH, aPixelW, aPixelH, aOutputW, aOutputH, mWidth, mHeight);
		CacheDiag::Log("[renderer] name=%s sdl=%d.%d.%d max_texture_size=%d",
			aRendererName ? aRendererName : "(null)", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION, (int)aMaxTex);
		CacheDiag::Log("[summary] renderer=%s display=%dx%d cache_scale=%.2f readback=%s (诊断文件 cache_diag.txt)",
			aRendererName ? aRendererName : "(null)", aMode ? aMode->w : 0, aMode ? aMode->h : 0, aCacheScale, aReadbackText);
	}
	SDL_SetRenderVSync(mSDLRenderer, mEnableVsync);
#ifdef __ANDROID__
	// The toolkit panel lives in the black bar on the LEFT side of the window,
	// so the 800x600 canvas is scaled manually and pinned to the right edge
	// instead of using SDL's centred logical presentation.
	// ToolkitOverlay::ApplyGameViewport() installs that viewport/scale and must
	// be re-applied before game drawing and before event coordinates are
	// converted (see UpdateAppStep/DrawDirtyStuff).
	PvzToolkitOverlay::ApplyGameViewport(mSDLRenderer, mWidth, mHeight);
#else
	SDL_SetRenderLogicalPresentation(mSDLRenderer, mWidth, mHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
#endif
#ifdef __ANDROID__
	// 一次性记录真实渲染路径(后端/VSync/窗口尺寸/黑边矩形), 供真机性能诊断.
	AndroidDebug::LogVideoInfo(mSDLRenderer, mSDLWindow, mWidth, mHeight);
#endif
	mHWnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(mSDLWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);

	mWidgetManager->mWidth = mWidth;
	mWidgetManager->mHeight = mHeight;

	mWidgetManager->mImage = new SDL3Image(mSDLRenderer);
	mWidgetManager->mImage->mWidth = mWidth;
	mWidgetManager->mImage->mHeight = mHeight;
	mWidgetManager->mImage->mD3DData = SDL_CreateTexture(mSDLRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, mWidgetManager->mImage->mWidth, mWidgetManager->mImage->mHeight);
	SDL_SetTextureBlendMode((SDL_Texture*)mWidgetManager->mImage->mD3DData, SDL_BLENDMODE_BLEND);
	mWidgetManager->MarkAllDirty();

	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	ImGui::StyleColorsClassic();

	ImGuiStyle& style = ImGui::GetStyle();
	float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
#ifdef __ANDROID__
	// The game renders on a fixed 800x600 logical canvas (letterboxed onto the
	// device surface).  SDL reports the *physical* display scale (4.0 on a
	// 640dpi device), but ImGui runs in the logical canvas space, so applying it
	// made every overlay widget ~4x too large (TOOLKIT button and panel spilled
	// over half the screen).  The toolkit overlay applies its own touch-friendly
	// font scale instead (ToolkitOverlay.cpp FontGlobalScale).
	main_scale = 1.0f;
#endif
	style.ScaleAllSizes(main_scale);      
	style.FontScaleDpi = main_scale;

	ImGui_ImplSDL3_InitForSDLRenderer(mSDLWindow, mSDLRenderer);
	ImGui_ImplSDLRenderer3_Init(mSDLRenderer);

	SDL_RaiseWindow(mSDLWindow);
}

bool LawnApp::DrawDirtyStuff()
{
#ifdef __ANDROID__
	// 绘制阶段总耗时(不含 UpdateAppStep), 每秒汇总一次.
	struct PerfDrawScope
	{
		Uint64 mStart = SDL_GetPerformanceCounter();
		~PerfDrawScope()
		{
			double aMs = (double)(SDL_GetPerformanceCounter() - mStart) * 1000.0 /
				(double)SDL_GetPerformanceFrequency();
			AndroidDebug::PerfAddDraw(aMs);
		}
	} aPerfDrawScope;
#endif
	if (mIsPlayingVideo) return true;
#if _HAS_TOOLKIT_OVERLAY && defined(__ANDROID__)
	// 游戏内悬浮窗修改器(仅 Android: PC 版继续用独立的 PvZToolkit.exe). 粒子编辑器自己管理 ImGui 帧.
	if (!(IsParticleEditor() && mParticleScreen != nullptr))
		PvzToolkitOverlay::Frame();
#endif
#ifndef __ANDROID__
	if (IsParticleEditor() && mParticleScreen) mParticleScreen->ImGuiDraw();
#endif
#if _HAS_TOOLKIT_OVERLAY && defined(__ANDROID__)
	// Draw the game into its right-aligned 4:3 viewport; the leftover space on
	// the left stays black and belongs to the toolkit panel.
	PvzToolkitOverlay::ApplyGameViewport(mSDLRenderer, mWidth, mHeight);
#endif
	SDL_SetRenderDrawColor(mSDLRenderer, 0, 0, 0, SDL_ALPHA_TRANSPARENT);
	SDL_RenderClear(mSDLRenderer);
	return SexyAppBase::DrawDirtyStuff();
}

void LawnApp::Redraw(Rect* theClipRect)
{
	if (mIsPlayingVideo) return;
#ifdef __ANDROID__
	// 提交阶段(ImGui + SDL_RenderPresent)耗时; 同时按 present 次数统计帧率.
	Uint64 aPerfPresentStart = SDL_GetPerformanceCounter();
#endif
	//SexyAppBase::Redraw(theClipRect);
	if (auto drawData = ImGui::GetDrawData())
	{
#ifdef __ANDROID__
		// Android 修改器面板按窗口像素(device px)绘制, 才能停靠到 4:3 游戏区两侧的黑边里.
		// 关掉 SDL 的 800x600 逻辑呈现渲染这一遍, 画完立刻恢复, 不影响游戏自身绘制.
		PvzToolkitOverlay::BeginPixelRender(mSDLRenderer);
		ImGui_ImplSDLRenderer3_RenderDrawData(drawData, mSDLRenderer);
		// Debug aid: file-triggered framebuffer screenshot (no F10 key on phones).
		// Read it inside the pixel-space pass so the capture covers the full
		// 2560x1440 window (game area + both letterbox bars with the panel).
		AndroidDebug::MaybeSaveScreenshot(mSDLRenderer);
		PvzToolkitOverlay::EndPixelRender(mSDLRenderer, mWidth, mHeight);
#else
		ImGui_ImplSDLRenderer3_RenderDrawData(drawData, mSDLRenderer);
#endif
	}
#ifdef __ANDROID__
	if (ImGui::GetDrawData() == nullptr)
	{
		// 没有 ImGui 帧时也要处理截图请求, 保持旧的调试行为.
		AndroidDebug::MaybeSaveScreenshot(mSDLRenderer);
	}
#endif
	// 2026-12-08: 修改器作弊提示 — 画在所有 UI 之上, 游戏窗口真正的左下角
	if (mBoard != nullptr && ToolkitShouldDrawCheatDot())
	{
		SDL_FRect aDotRect = { 8.0f, (float)mHeight - 14.0f, 5.0f, 5.0f };   // 2026-12-08: 缩小到原来的 1/4
		SDL_SetRenderDrawColor(mSDLRenderer, 230, 30, 30, 255);
		SDL_RenderFillRect(mSDLRenderer, &aDotRect);
	}
	SDL_RenderPresent(mSDLRenderer);
#ifdef __ANDROID__
	{
		double aMs = (double)(SDL_GetPerformanceCounter() - aPerfPresentStart) * 1000.0 /
			(double)SDL_GetPerformanceFrequency();
		AndroidDebug::PerfAddPresent(aMs);
		AndroidDebug::PerfFramePresented();
	}
#endif
}

static int mouseMoveCount = 0;
static int lastMouseX = -1;
static int lastMouseY = -1;

bool IsRealMouseMove(const SDL_Event& e)
{
	if (lastMouseX == -1)
	{
		lastMouseX = e.motion.x;
		lastMouseY = e.motion.y;
		return false;
	}

	if (e.motion.x != lastMouseX || e.motion.y != lastMouseY)
	{
		lastMouseX = e.motion.x;
		lastMouseY = e.motion.y;
		mouseMoveCount++;
	}

	return mouseMoveCount >= 4;
}

bool LawnApp::UpdateAppStep(bool* updated)
{
#ifdef __ANDROID__
	// 帧耗时统计(见 platform/android/AndroidDebug.cpp): 每秒向 logcat 打一行 PVZPERF.
	struct PerfUpdateScope
	{
		Uint64 mStart = SDL_GetPerformanceCounter();
		~PerfUpdateScope()
		{
			double aMs = (double)(SDL_GetPerformanceCounter() - mStart) * 1000.0 /
				(double)SDL_GetPerformanceFrequency();
			AndroidDebug::PerfAddUpdate(aMs);
		}
	} aPerfUpdateScope;
#endif
#if _HAS_TOOLKIT_OVERLAY && defined(__ANDROID__)
	// Events are converted from window pixels to the 800x600 logical canvas by
	// SDL_ConvertEventToRenderCoordinates(), which uses the renderer viewport
	// and scale: keep the game viewport installed before polling events.
	PvzToolkitOverlay::ApplyGameViewport(mSDLRenderer, mWidth, mHeight);
#endif
	if (updated != nullptr)
		*updated = false;

	if (mExitToTop)
		return false;

	if (mUpdateAppState == UPDATESTATE_PROCESS_DONE)
		mUpdateAppState = UPDATESTATE_MESSAGES;

	mUpdateAppDepth++;

	auto buttonTrans = [](Uint8 button)
	{
		switch (button)
		{
		case SDL_BUTTON_LEFT: return 1;
		case SDL_BUTTON_RIGHT: return -1;
		case SDL_BUTTON_MIDDLE: return 3;
		}
		return 0;
	};

	if (mUpdateAppState == UPDATESTATE_MESSAGES)
	{
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			ImGuiIO& io = ImGui::GetIO();
			bool imguiWantsMouse = io.WantCaptureMouse;
			bool imguiWantsKeyboard = io.WantCaptureKeyboard;
			
			SDL_ConvertEventToRenderCoordinates(mSDLRenderer, &event);

#ifdef __ANDROID__
			// Touch has no hover: ImGui's WantCaptureMouse reflects the previous
			// frame's mouse position, which both let game clicks through and
			// blocked game clicks after using the overlay.  Hit-test the overlay
			// against this event's logical position instead.
			float aEventX = 0.0f, aEventY = 0.0f;
			if (event.type == SDL_EVENT_MOUSE_MOTION)
			{
				aEventX = event.motion.x;
				aEventY = event.motion.y;
			}
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP)
			{
				aEventX = event.button.x;
				aEventY = event.button.y;
			}
#if _HAS_TOOLKIT_OVERLAY && defined(__ANDROID__)
			const bool aImGuiWantsMouse = PvzToolkitOverlay::WantsMouseAt(aEventX, aEventY);
#else
			const bool aImGuiWantsMouse = false;
#endif
#define PVZ_IMGUI_WANTS_MOUSE aImGuiWantsMouse
#else
#define PVZ_IMGUI_WANTS_MOUSE imguiWantsMouse
#endif

			// Android touch produces BOTH finger events and synthesized mouse
			// events.  ImGui's SDL3 backend handles both, which made one tap look
			// like a double click (e.g. the TOOLKIT button toggled twice and the
			// panel never opened).  Feed ImGui the mouse events only.
			if (event.type != SDL_EVENT_FINGER_DOWN && event.type != SDL_EVENT_FINGER_UP &&
				event.type != SDL_EVENT_FINGER_MOTION && event.type != SDL_EVENT_FINGER_CANCELED)
			{
#ifdef __ANDROID__
				// 事件已经转换成 800x600 逻辑坐标; 面板用窗口像素, 由 overlay 内部换算.
				PvzToolkitOverlay::ProcessEvent(&event);
#else
				ImGui_ImplSDL3_ProcessEvent(&event);
#endif
			}

			if (IsScreenSaver()) {
				switch (event.type)
				{
					case SDL_EVENT_QUIT:
						Shutdown();
						break;

					case SDL_EVENT_MOUSE_MOTION:
						if (IsRealMouseMove(event))
							Shutdown();
						break;

					case SDL_EVENT_MOUSE_BUTTON_DOWN:
					case SDL_EVENT_KEY_DOWN:
					case SDL_EVENT_TEXT_INPUT:
							Shutdown();
						break;

					default:
						break;
				}
			}
			else {
				switch (event.type)
				{
				case SDL_EVENT_QUIT:
					Shutdown();
					break;
				case SDL_EVENT_MOUSE_BUTTON_DOWN:
					if ((!gInAssert) && (!mSEHOccured) && !PVZ_IMGUI_WANTS_MOUSE)
					{
						int x = event.button.x;
						int y = event.button.y;
						mWidgetManager->RemapMouse(x, y);
						mLastUserInputTick = mLastTimerTime;
						mWidgetManager->MouseMove(x, y);

						if (!mMouseIn)
						{
							mMouseIn = true;
							EnforceCursor();
						}

						mWidgetManager->MouseDown(event.button.x, event.button.y, buttonTrans(event.button.button));
					}
					break;
				case SDL_EVENT_MOUSE_BUTTON_UP:
					if ((!gInAssert) && (!mSEHOccured) && !PVZ_IMGUI_WANTS_MOUSE)
					{
						int x = event.button.x;
						int y = event.button.y;
						mWidgetManager->RemapMouse(x, y);
						mLastUserInputTick = mLastTimerTime;
						mWidgetManager->MouseMove(x, y);

						if (!mMouseIn)
						{
							mMouseIn = true;
							EnforceCursor();
						}

						mWidgetManager->MouseUp(event.button.x, event.button.y, buttonTrans(event.button.button));
					}
					break;
				case SDL_EVENT_MOUSE_MOTION:
					if ((!gInAssert) && (!mSEHOccured) && !PVZ_IMGUI_WANTS_MOUSE)
					{
						int x = event.motion.x;
						int y = event.motion.y;
						mWidgetManager->RemapMouse(x, y);
						mLastUserInputTick = mLastTimerTime;
						mWidgetManager->MouseMove(x, y);

						if (!mMouseIn)
						{
							mMouseIn = true;
							EnforceCursor();
						}
					}
					break;
				case SDL_EVENT_MOUSE_WHEEL:
					if (!imguiWantsMouse)
					{
						mLastUserInputTick = mLastTimerTime;
						mWidgetManager->MouseWheel(event.wheel.y);
						
					}
					break;
				case SDL_EVENT_WINDOW_FOCUS_GAINED:
					mActive = true;
					RehupFocus();
					EnforceCursor();
					break;
				case SDL_EVENT_WINDOW_FOCUS_LOST:
					if (!(gPvzToolkitBridge.flags & TK_CHEAT_BACKGROUND))
						mActive = false;
					RehupFocus();
					break;
#ifdef __ANDROID__
				case SDL_EVENT_WILL_ENTER_BACKGROUND:
					// Home / app switch: freeze music + SFX exactly where they
					// are.  Resume() on the matching foreground event continues
					// them (music order is preserved, unlike Stop/Play).
					Sexy::AndroidAudio::Suspend();
					break;
				case SDL_EVENT_WILL_ENTER_FOREGROUND:
				case SDL_EVENT_DID_ENTER_FOREGROUND:
					Sexy::AndroidAudio::Resume();
					break;
				case SDL_EVENT_DID_ENTER_BACKGROUND:
					// The OS can kill a backgrounded process at any time; write the
					// current level so "continue" works after Home / app switch.
					// (LostFocus() below does the same for focus changes; MuMu's
					// virtual game display does not always report those.)
					if (mBoard != nullptr && mPlayerInfo != nullptr)
						mBoard->TryToSaveGame();
					break;
#endif
				case SDL_EVENT_WINDOW_RESIZED:
				{
					float scale = 1.0f;
					int pw, ph;
					SDL_GetWindowSizeInPixels(mSDLWindow, &pw, &ph);

					if (pw >= 800 || ph >= 600) scale = max(max(static_cast<float>(pw) / 800.0f, static_cast<float>(ph) / 600.0f), 1.0f);
					SDL3Font::RebuildFonts(scale);
					break;
				}
				case SDL_EVENT_KEY_DOWN:
				{
					if (!imguiWantsKeyboard)
					{
						mLastUserInputTick = mLastTimerTime;
						if (mDebugKeysEnabled)
						{
							if (DebugKeyDown(GetKeyCodeFromCodeSDL(event.key.key)))
								break;
						}
						else
						{
							KeyCode theKey = GetKeyCodeFromCodeSDL(event.key.key);
							if (theKey == KEYCODE_F10)
							{
								TakeScreenshot();
								break;
							}
							else if (theKey == KeyCode::KEYCODE_F11)
							{
								gLawnApp->SwitchScreenMode(!gLawnApp->mIsWindowed, true);
								break;
							}
						}

						int theChar = GetKeyCodeFromCodeSDL(event.key.key);

						if ((theChar < KEYCODE_ASCIIBEGIN || theChar > KEYCODE_ASCIIEND) && (theChar < KEYCODE_ASCIIBEGIN2 || theChar > KEYCODE_ASCIIEND2))
						{
							theChar = -1;
						}

						{
							bool shift = (event.key.mod & SDL_KMOD_SHIFT) != 0;
							switch (event.key.key)
							{
							case SDLK_EXCLAIM: theChar = '!'; break;
							case SDLK_AT: theChar = '@'; break;
							case SDLK_KP_HASH:   theChar = '#'; break;
							case SDLK_DOLLAR:   theChar = '$'; break;
							case SDLK_PERCENT:   theChar = '%'; break;
							case SDLK_AMPERSAND:   theChar = '&'; break;
							case SDLK_ASTERISK:   theChar = '*'; break;

							case SDLK_KP_PLUS:   theChar = '+'; break;
							case SDLK_KP_MINUS:  theChar = '-'; break;
							case SDLK_KP_MULTIPLY: theChar = '*'; break;
							case SDLK_SLASH:
							case SDLK_KP_DIVIDE: theChar = '/'; break;
							case SDLK_KP_PERIOD: theChar = '.'; break;

							case SDLK_KP_0: theChar = shift ? ')' : '0'; break;
							case SDLK_KP_1: theChar = shift ? '!' : '1'; break;
							case SDLK_KP_2: theChar = shift ? '@' : '2'; break;
							case SDLK_KP_3: theChar = shift ? '#' : '3'; break;
							case SDLK_KP_4: theChar = shift ? '$' : '4'; break;
							case SDLK_KP_5: theChar = shift ? '%' : '5'; break;
							case SDLK_KP_6: theChar = shift ? '^' : '6'; break;
							case SDLK_KP_7: theChar = shift ? '&' : '7'; break;
							case SDLK_KP_8: theChar = shift ? '*' : '8'; break;
							case SDLK_KP_9: theChar = shift ? '(' : '9'; break;
							}
						}

						if (theChar != -1 && theChar == 'D' && (mWidgetManager != NULL) && (mWidgetManager->mKeyDown[KEYCODE_CONTROL]) && (mWidgetManager->mKeyDown[KEYCODE_MENU]))
						{
							PlaySoundA("c:\\windows\\media\\Windows XP Menu Command.wav", NULL, SND_ASYNC);
							mDebugKeysEnabled = !mDebugKeysEnabled;
						}

						mWidgetManager->KeyDown(GetKeyCodeFromCodeSDL(event.key.key));

						if (theChar != -1 && !SDL_TextInputActive(mSDLWindow)) {

							bool shift = (event.key.mod & SDL_KMOD_SHIFT) != 0;
							bool caps = (event.key.mod & SDL_KMOD_CAPS) != 0;

							SexyChar c = theChar;

							if (isalpha(c))
							{
								if (shift ^ caps)
									c = toupper(c);
								else
									c = tolower(c);
							}
							mWidgetManager->KeyChar(c);
						}	
					}
					break;
				}
				case SDL_EVENT_KEY_UP:					
					if (!imguiWantsKeyboard)
					{
						mLastUserInputTick = mLastTimerTime;
						mWidgetManager->KeyUp(GetKeyCodeFromCodeSDL(event.key.key));
					}
					break;
				case SDL_EVENT_TEXT_INPUT:
					if (!imguiWantsKeyboard)
					{
						mLastUserInputTick = mLastTimerTime;
						SexyChar aChar = event.text.text[0];

						mWidgetManager->KeyChar((SexyChar)aChar);
					}
					break;

				}
			}

			
		}
		mUpdateAppState = UPDATESTATE_PROCESS_1;
	}
	else
	{
		if (mStepMode)
		{
			if (mStepMode == 2)
			{
				Sleep(mFrameTime);
				mUpdateAppState = UPDATESTATE_PROCESS_DONE;
			}
			else
			{
				mStepMode = 2;
				DoUpdateFrames();
				DoUpdateFramesF(1.0f);
				DrawDirtyStuff();
			}
		}
		else
		{
			int anOldUpdateCnt = mUpdateCount;
			Process();
			if (updated != NULL)
				*updated = mUpdateCount != anOldUpdateCnt;
		}
#undef PVZ_IMGUI_WANTS_MOUSE
	}

	mUpdateAppDepth--;

	return true;
}

//0x44E8A0
bool LawnGetCloseRequest()
{
	if (gLawnApp == nullptr)
		return false;

	return gLawnApp->mCloseRequest;
}

//0x44E8C0
bool LawnHasUsedCheatKeys()
{
	return gLawnApp && gLawnApp->mPlayerInfo && gLawnApp->mPlayerInfo->mHasUsedCheatKeys;
}

//0x44EAA0

LawnApp::LawnApp()
{

	mBoard = nullptr;
	mGameSelector = nullptr;
	mChallengeScreen = nullptr;
	mSeedChooserScreen = nullptr;
	mAwardScreen = nullptr;
	mCreditScreen = nullptr;
	mLanguageScreen = nullptr;
	mParticleScreen = nullptr;
	mTitleScreen = nullptr;
	mSoundSystem = nullptr;
	mKonamiCheck = nullptr;
	mMustacheCheck = nullptr;
	mMoustacheCheck = nullptr;
	mSuperMowerCheck = nullptr;
	mSuperMowerCheck2 = nullptr;
	mFutureCheck = nullptr;
	mPinataCheck = nullptr;
	mDanceCheck = nullptr;
	mDaisyCheck = nullptr;
	mSukhbirCheck = nullptr;
	mMustacheMode = false;
	mSuperMowerMode = false;
	mFutureMode = false;
	mPinataMode = false;
	mDanceMode = false;
	mDaisyMode = false;
	mSukhbirMode = false;
	mGameScene = GameScenes::SCENE_LOADING;
	mPoolEffect = nullptr;
	mZenGarden = nullptr;
	mEffectSystem = nullptr;
	mReanimatorCache = nullptr;
	mCloseRequest = false;
	mWidth = BOARD_WIDTH;
	mHeight = BOARD_HEIGHT;
	mFullscreenBits = 32;
	mAppCounter = 0;
	mAppRandSeed = _time64(nullptr);
	mTrialType = TrialType::TRIALTYPE_NONE;
	mDebugTrialLocked = false;
	mMuteSoundsForCutscene = false;
	mMusicVolume = 0.85;
	mSfxVolume = 0.5525;
	mAutoStartLoadingThread = false;
	mDebugKeysEnabled = false;
	mProdName = "PlantsVsZombies";
	SexyString aTitleName = _S("Plants vs. Zombies");
#ifdef _DEBUG
	aTitleName += _S(" ") + StringToSexyString(mProductVersion);
	aTitleName += _S(" DEBUG");
#endif
	mTitle = aTitleName;
	mCustomCursorsEnabled = false;
	mPlayerInfo = nullptr;
	mLastLevelStats = new LevelStats();
	mFirstTimeGameSelector = true;
	mGameMode = GameMode::GAMEMODE_ADVENTURE;
	mEasyPlantingCheat = false;
	mAutoEnable3D = true;
	Tod_SWTri_AddAllDrawTriFuncs();
	mLoadingZombiesThreadCompleted = true;
	mGamesPlayed = 0;
	mMaxExecutions = 0;
	mMaxPlays = 0;
	mMaxTime = 0;
	mCompletedLoadingThreadTasks = 0;
	mProfileMgr = new ProfileMgr();
	mRegisterResourcesLoaded = false;
	mTodCheatKeys = false;
	mCrazyDaveReanimID = ReanimationID::REANIMATIONID_NULL;
	mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_OFF;
	mCrazyDaveBlinkCounter = 0;
	mCrazyDaveBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
	mCrazyDaveMessageIndex = -1;
	mBigArrowCursor = LoadCursor(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDC_CURSOR1));
	mDRM = nullptr;
	mShowHealthBar = false;
	mVoiceVolume = 0.0f;
	memset(&mFlowersPlucked, false, sizeof(mFlowersPlucked));
	mRIPMode = false;
	mPlayerLevelRef = -1;
}

//0x44EDD0、0x44EDF0
LawnApp::~LawnApp()
{
	if (mBoard)
	{
		WriteCurrentUserConfig();
	}

	if (mBoard)
	{
		mBoardResult = BoardResult::BOARDRESULT_QUIT_APP;
		mBoard->TryToSaveGame();
		mWidgetManager->RemoveWidget(mBoard);
		delete mBoard;
		mBoard = nullptr;
	}

	if (mTitleScreen)
	{
		mWidgetManager->RemoveWidget(mTitleScreen);
		delete mTitleScreen;
	}

	delete mSoundSystem;
	delete mMusic;

	if (mKonamiCheck)
	{
		delete mKonamiCheck;
	}
	if (mMustacheCheck)
	{
		delete mMustacheCheck;
	}
	if (mMoustacheCheck)
	{
		delete mMoustacheCheck;
	}
	if (mSuperMowerCheck)
	{
		delete mSuperMowerCheck;
	}
	if (mSuperMowerCheck2)
	{
		delete mSuperMowerCheck2;
	}
	if (mFutureCheck)
	{
		delete mFutureCheck;
	}
	if (mPinataCheck)
	{
		delete mPinataCheck;
	}
	if (mDanceCheck)
	{
		delete mDanceCheck;
	}
	if (mDaisyCheck)
	{
		delete mDaisyCheck;
	}
	if (mSukhbirCheck)
	{
		delete mSukhbirCheck;
	}

	if (mGameSelector)
	{
		mWidgetManager->RemoveWidget(mGameSelector);
		delete mGameSelector;
	}
	if (mChallengeScreen)
	{
		mWidgetManager->RemoveWidget(mChallengeScreen);
		delete mChallengeScreen;
	}
	if (mSeedChooserScreen)
	{
		mWidgetManager->RemoveWidget(mSeedChooserScreen);
		delete mSeedChooserScreen;
	}
	if (mAwardScreen)
	{
		mWidgetManager->RemoveWidget(mAwardScreen);
		delete mAwardScreen;
	}
	if (mCreditScreen)
	{
		mWidgetManager->RemoveWidget(mCreditScreen);
		delete mCreditScreen;
	}
	if (mLanguageScreen)
	{
		mWidgetManager->RemoveWidget(mLanguageScreen);
		delete mLanguageScreen;
	}
#ifndef __ANDROID__
	if (mParticleScreen)
	{
		mWidgetManager->RemoveWidget(mParticleScreen);
		delete mParticleScreen;
	}
#endif

	delete mProfileMgr;
	delete mLastLevelStats;

	mResourceManager->DeleteResources("");
#ifdef _DEBUG
	BetaSubmit(true);
#endif
}

//0x44F200
void LawnApp::Shutdown()
{
	if (!mLoadingThreadCompleted)
	{
		mLoadingFailed = true;
		return;
	}

	if (!mShutdown)
	{
		for (int i = 0; i < Dialogs::NUM_DIALOGS; i++)
		{
			KillDialog(i);
		}

		if (mBoard)
		{
			mBoardResult = BoardResult::BOARDRESULT_QUIT_APP;
			mBoard->TryToSaveGame();
			KillBoard();
			WriteCurrentUserConfig();
		}

#ifdef _HAS_ZOMBATAR
		if (mGameSelector && mGameSelector->mZombatarWidget && mGameSelector->mZombatarWidget->mZombie) {
			mGameSelector->mZombatarWidget->mZombie->DieNoLoot();
			delete mGameSelector->mZombatarWidget->mZombie;
			mGameSelector->mZombatarWidget->mZombie = nullptr;
		}
#endif

		ProcessSafeDeleteList();

		if (mPoolEffect)
		{
			mPoolEffect->PoolEffectDispose();
			delete mPoolEffect;
			mPoolEffect = nullptr;
		}

		if (mZenGarden)
		{
			delete mZenGarden;
			mZenGarden = nullptr;
		}

		if (mEffectSystem)
		{
			mEffectSystem->EffectSystemDispose();
			delete mEffectSystem;
			mEffectSystem = nullptr;
		}

		if (mReanimatorCache)
		{
			mReanimatorCache->ReanimatorCacheDispose();
			delete mReanimatorCache;
			mReanimatorCache = nullptr;
		}

		DisposeZombatarClothesCache();
		FilterEffectDisposeForApp();
		TodParticleFreeDefinitions();
		ReanimatorFreeDefinitions();
		TrailFreeDefinitions();
		FreeGlobalAllocators();
		UpdateRegisterInfo();

		if (mPortAudioStream)
		{
			Pa_StopStream(mPortAudioStream);
			Pa_CloseStream(mPortAudioStream);
			Pa_Terminate();

			mPortAudioStream = nullptr;
		}

		SexyAppBase::Shutdown();

		ImGui_ImplSDLRenderer3_Shutdown();
		ImGui_ImplSDL3_Shutdown();
		ImGui::DestroyContext();

		SDL_DestroyRenderer(mSDLRenderer);
		SDL_DestroyWindow(mSDLWindow);
		SDL_Quit();

		if (mDRM)
		{
			delete mDRM;
		}
		mDRM = nullptr;
	}
}

//0x44F380
void LawnApp::KillBoard()
{
	if (mPortAudioStream)
	{
		Pa_StopStream(mPortAudioStream);
		Pa_CloseStream(mPortAudioStream);
		Pa_Terminate();

		mPortAudioStream = nullptr;
	}

	FinishModelessDialogs();
	KillSeedChooserScreen();
	if (mBoard)
	{
#ifdef _DEBUG
		BetaRecordLevelStats();
#endif
		mBoard->DisposeBoard();
		mWidgetManager->RemoveWidget(mBoard);
		SafeDeleteWidget(mBoard);
		mBoard = nullptr;
	}

	SetCursor(CURSOR_POINTER);
}

//0x44F410
bool LawnApp::CanPauseNow()
{
	if (mBoard == nullptr)  // 不在关卡内
		return false;

	if (mSeedChooserScreen && mSeedChooserScreen->mMouseVisible)  // 处于选卡界面
		return false;

	if (mBoard->mBoardFadeOutCounter >= 0)  // 退出关卡过程中
		return false;

	if (mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF)  // 存在戴夫
		return false;

	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)  // 处于禅境花园或智慧树
		return false;

	return GetDialogCount() <= 0;  // 不存在对话
}

void LawnApp::GotFocus()
{
}

//0x44F460
void LawnApp::LostFocus()
{
#ifdef __ANDROID__
	// Android can kill a backgrounded process at any time; the user expects
	// "continue" to resume the level after Home / app switch / swiping the app
	// away.  Persist the board before the pause dialog is shown.
	if (mBoard != nullptr && mPlayerInfo != nullptr)
		mBoard->TryToSaveGame();
#endif
	if (!mTodCheatKeys && CanPauseNow())
	{
		DoPauseDialog();
	}
}

//0x44F480
void LawnApp::WriteToRegistry()
{
	if (mPlayerInfo)
	{
		RegistryWriteString("CurUser", SexyStringToString(mPlayerInfo->mName));
		mPlayerInfo->SaveDetails();
	}

	SexyAppBase::WriteToRegistry();
}

//0x44F530
void LawnApp::ReadFromRegistry()
{
	SexyApp::ReadFromRegistry();
}

//0x44F540
bool LawnApp::WriteCurrentUserConfig()
{
	if (mPlayerInfo)
		mPlayerInfo->SaveDetails();

	return true;
}

// 存档是整块结构体裸拷贝, 读档失败(旧版本/写坏/布局变化)时直接 EraseFile 会把玩家进度彻底删掉.
// 这里在成功读档后留一份 .bak; 主存档读不出来时回退 .bak, 尽量保住进度.
static bool CopyFileRaw(const SexyString& theSrc, const SexyString& theDst)
{
	FILE* aIn = fopen(theSrc.c_str(), "rb");
	if (aIn == nullptr)
		return false;
	FILE* aOut = fopen(theDst.c_str(), "wb");
	if (aOut == nullptr)
	{
		fclose(aIn);
		return false;
	}
	char aBuf[65536];
	size_t aRead = 0;
	bool aOk = true;
	while ((aRead = fread(aBuf, 1, sizeof(aBuf), aIn)) > 0)
	{
		if (fwrite(aBuf, 1, aRead, aOut) != aRead)
		{
			aOk = false;
			break;
		}
	}
	fclose(aIn);
	fclose(aOut);
	return aOk;
}

static void BackupSaveFile(const SexyString& theFileName)
{
	if (gLawnApp == nullptr || !gLawnApp->FileExists(theFileName))
		return;
	CopyFileRaw(theFileName, theFileName + _S(".bak"));
}

// 开始新游戏前清掉旧存档: 改名成 .bad 保留现场(方便找回/诊断), 不再直接删除
static void RetireSaveFile(const SexyString& theFileName)
{
	if (gLawnApp == nullptr || !gLawnApp->FileExists(theFileName))
		return;
	SexyString aBadName = theFileName + _S(".bad");
	remove(aBadName.c_str());
	rename(theFileName.c_str(), aBadName.c_str());
}

//0x44F560
void LawnApp::PreNewGame(GameMode theGameMode, bool theLookForSavedGame)
{
	// 全新安装(还没有任何玩家档案)时 mPlayerInfo 为空, 继续取 mPlayerInfo->mId 会崩溃; 退回正常建档流程.
	if (mPlayerInfo == nullptr)
	{
		ShowGameSelector();
		return;
	}

	//if (NeedRegister())
	//{
	//	ShowGameSelector();
	//	return;
	//}

	mGameMode = theGameMode;
	if (theLookForSavedGame && TryLoadGame())
		return;

	SexyString aFileName = GetSavedGameName(mGameMode, mPlayerInfo->mId);
	RetireSaveFile(aFileName);
	NewGame();
}

void LawnApp::PreNewGame(GameMode theGameMode, bool theLookForSavedGame, int theLevel)
{
	// 全新安装(还没有任何玩家档案)时 mPlayerInfo 为空, 继续取 mPlayerInfo->mId 会崩溃; 退回正常建档流程.
	if (mPlayerInfo == nullptr)
	{
		ShowGameSelector();
		return;
	}

	//if (NeedRegister())
	//{
	//	ShowGameSelector();
	//	return;
	//}

	mGameMode = theGameMode;
	if (theLookForSavedGame && TryLoadGame(theLevel))
		return;

	SexyString aFileName = GetSavedGameName(mGameMode, mPlayerInfo->mId, theLevel);
	RetireSaveFile(aFileName);
	int thePlayerLevel = mPlayerInfo->mLevel;
	bool isReplaying = mPlayerLevelRef > theLevel;
	mPlayerLevelRef = isReplaying ? thePlayerLevel : -1;
	mPlayerInfo->mLevel = theLevel;
	NewGame();
	mBoard->mIsReplay = isReplaying;
	mPlayerInfo->mLevel = thePlayerLevel;
}

//0x44F5F0
void LawnApp::MakeNewBoard()
{
	KillBoard();
	mBoard = new Board(this);
	mBoard->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mBoard);
	mWidgetManager->BringToBack(mBoard);
	mWidgetManager->SetFocus(mBoard);
	if (!mPortAudioStream && ChallengeUsesMicrophone(mGameMode))
	{
		if (!TryToInitializePA())
		{
			DoDialog(Dialogs::DIALOG_INFO, true, "Error", "Something went wrong when starting Port Audio.\n\n Please check your Audio driver or whether your system meets the requirements to support PortAudio. Please contact the devoleper", _S("[OK_LABEL]"), Dialog::BUTTONS_FOOTER);
			mPortAudioStream = nullptr;
			DoBackToMain();
			return;
		}
	}
}

//0x44F6B0
void LawnApp::StartPlaying()
{
	KillSeedChooserScreen();
	mBoard->StartLevel();
	mGameScene = GameScenes::SCENE_PLAYING;
}

//0x44F700
bool LawnApp::SaveFileExists()
{
	SexyString aFileName = GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mPlayerInfo->mId);
	return this->FileExists(aFileName);
}

//0x44F7A0
bool LawnApp::TryLoadGame()
{
	return TryLoadGame(mPlayerInfo->mLevel);
}

bool LawnApp::TryLoadGame(int theLevel)
{
	SexyString aSaveName = GetSavedGameName(mGameMode, mPlayerInfo->mId, theLevel);
	mMusic->StopAllMusic();

	if (this->FileExists(aSaveName))
	{
		MakeNewBoard();
		if (mBoard->LoadGame(aSaveName))
		{
			BackupSaveFile(aSaveName);   // 记下最近一次能成功读出来的存档
			mFirstTimeGameSelector = false;
			DoContinueDialog();
			return true;
		}

		KillBoard();
	}

	// 主存档打不开(旧版本存档/上次写到一半崩溃/结构体布局变了)时, 回退 .bak, 避免直接丢进度
	SexyString aBackupName = aSaveName + _S(".bak");
	if (this->FileExists(aBackupName))
	{
		MakeNewBoard();
		if (mBoard->LoadGame(aBackupName))
		{
			CopyFileRaw(aBackupName, aSaveName);   // 用备份修复主存档
			mFirstTimeGameSelector = false;
			DoContinueDialog();
			return true;
		}

		KillBoard();
	}

	return false;
}


//0x44F890
void LawnApp::NewGame()
{
	mFirstTimeGameSelector = false;

	MakeNewBoard();
	if (!mBoard) return;
	mBoard->InitLevel();
	mBoardResult = BoardResult::BOARDRESULT_NONE;
	mGameScene = GameScenes::SCENE_LEVEL_INTRO;

	ShowSeedChooserScreen();
	mBoard->mCutScene->StartLevelIntro();
}

//0x44F8E0
void LawnApp::ShowGameSelector()
{
	KillBoard();
	//UpdateRegisterInfo();
	if (mGameSelector)
	{
		mWidgetManager->RemoveWidget(mGameSelector);
		SafeDeleteWidget(mGameSelector);
	}
	mGameMode = GameMode::GAMEMODE_ADVENTURE;
	mGameScene = GameScenes::SCENE_MENU;
	mGameSelector = new GameSelector(this);
	mGameSelector->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mGameSelector);
	mWidgetManager->BringToBack(mGameSelector);
	mWidgetManager->SetFocus(mGameSelector);

	//if (NeedRegister())
	//{
	//	DoNeedRegisterDialog();
	//}
}

//0x44F9E0
void LawnApp::KillGameSelector()
{
	if (mGameSelector)
	{
		mWidgetManager->RemoveWidget(mGameSelector);
		SafeDeleteWidget(mGameSelector);
		mGameSelector = nullptr;
	}
}

//0x44FA20
void LawnApp::ShowAwardScreen(AwardType theAwardType, bool theShowAchievements)
{
	mGameScene = GameScenes::SCENE_AWARD;
	mAwardScreen = new AwardScreen(this, theAwardType, theShowAchievements);
	mAwardScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mAwardScreen);
	mWidgetManager->BringToBack(mAwardScreen);
	mWidgetManager->SetFocus(mAwardScreen);
}

//0x44FAF0
void LawnApp::KillAwardScreen()
{
	if (mAwardScreen)
	{
		mWidgetManager->RemoveWidget(mAwardScreen);
		SafeDeleteWidget(mAwardScreen);
		mAwardScreen = nullptr;
	}
}

//0x44FB30
void LawnApp::ShowCreditScreen()
{
	mCreditScreen = new CreditScreen(this);
	mCreditScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mCreditScreen);
	mWidgetManager->BringToBack(mCreditScreen);
	mWidgetManager->SetFocus(mCreditScreen);
}

//0x44FBF0
void LawnApp::KillCreditScreen()
{
	if (mCreditScreen)
	{
		mWidgetManager->RemoveWidget(mCreditScreen);
		SafeDeleteWidget(mCreditScreen);
		mCreditScreen = nullptr;
	}
}

//0x44FC30
void LawnApp::ShowChallengeScreen(ChallengePage thePage)
{
	mGameScene = GameScenes::SCENE_CHALLENGE;
	mChallengeScreen = new ChallengeScreen(this, thePage);
	mChallengeScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mChallengeScreen);
	mWidgetManager->BringToBack(mChallengeScreen);
	mWidgetManager->SetFocus(mChallengeScreen);
}

//0x44FD00
void LawnApp::KillChallengeScreen()
{
	if (mChallengeScreen)
	{
		mWidgetManager->RemoveWidget(mChallengeScreen);
		SafeDeleteWidget(mChallengeScreen);
		mChallengeScreen = nullptr;
	}
}

//0x44FD40
StoreScreen* LawnApp::ShowStoreScreen()
{
	//FinishModelessDialogs();
	TOD_ASSERT(!GetDialog((int)Dialogs::DIALOG_STORE));

	StoreScreen* aStoreScreen = new StoreScreen(this);
	AddDialog(aStoreScreen);
	mWidgetManager->SetFocus(aStoreScreen);

	return aStoreScreen;
}

void LawnApp::KillStoreScreen()
{
	if (GetDialog(Dialogs::DIALOG_STORE))
	{
		KillDialog(Dialogs::DIALOG_STORE);
		ClearUpdateBacklog(false);
	}
}

//0x44FDC0
void LawnApp::ShowSeedChooserScreen()
{
	TOD_ASSERT(mSeedChooserScreen == nullptr);

	mSeedChooserScreen = new SeedChooserScreen();
	mSeedChooserScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mSeedChooserScreen);
	mWidgetManager->BringToBack(mSeedChooserScreen);
}

//0x44FE70
void LawnApp::KillSeedChooserScreen()
{
	if (mSeedChooserScreen)
	{
		mWidgetManager->RemoveWidget(mSeedChooserScreen);
		SafeDeleteWidget(mSeedChooserScreen);
		mSeedChooserScreen = nullptr;
	}
}

void LawnApp::EndLevel()
{
	KillBoard();
	if (IsAdventureMode())
	{
		NewGame();
	}

	mFirstTimeGameSelector = true;

	MakeNewBoard();
	mBoard->InitLevel();
	mBoardResult = BoardResult::BOARDRESULT_NONE;
	mGameScene = GameScenes::SCENE_LEVEL_INTRO;
	ShowSeedChooserScreen();
	mBoard->mCutScene->StartLevelIntro();
}

//0x44FEB0
void LawnApp::DoBackToMain()
{
	mMusic->StopAllMusic();
	mSoundSystem->CancelPausedFoley();
	WriteCurrentUserConfig();
	KillNewOptionsDialog();
	KillBoard();
	ShowGameSelector();
}

//0x44FF00
void LawnApp::DoConfirmBackToMain()
{
	LawnDialog* aDialog = (LawnDialog*)DoDialog(
		Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN, 
		true, 
		_S("Leave Game?"/*"[LEAVE_GAME]"*/),
		_S("Do you want to return\nto the main menu?\n\nYour game will be saved."/*"[LEAVE_GAME_HEADER]"*/), 
		_S(""), 
		Dialog::BUTTONS_YES_NO
	);

	aDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[LEAVE_BUTTON]")); 
	aDialog->mLawnNoButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_CANCEL]"));
	//aDialog->CalcSize(0, 0);
}

//0x4500D0
void LawnApp::DoNewOptions(bool theFromGameSelector)
{
	//FinishModelessDialogs();

	NewOptionsDialog* aDialog = new NewOptionsDialog(this, theFromGameSelector);
	CenterDialog(aDialog, IMAGE_OPTIONS_MENUBACK->mWidth, IMAGE_OPTIONS_MENUBACK->mHeight);
	AddDialog(Dialogs::DIALOG_NEWOPTIONS, aDialog);
	mWidgetManager->SetFocus(aDialog);
}

//0x450180
AlmanacDialog* LawnApp::DoAlmanacDialog(SeedType theSeedType, ZombieType theZombieType)
{
	PerfTimer mTimer;
	mTimer.Start();

	//FinishModelessDialogs();

	AlmanacDialog* aDialog = new AlmanacDialog(this);
	AddDialog(Dialogs::DIALOG_ALMANAC, aDialog);
	mWidgetManager->SetFocus(aDialog);

	if (theSeedType != SeedType::SEED_NONE)
	{
		aDialog->ShowPlant(theSeedType);
	}
	else if (theZombieType != ZombieType::ZOMBIE_INVALID)
	{
		aDialog->ShowZombie(theZombieType);
	}

	int aDuration = mTimer.GetDuration();
	TodTrace("almanac load time: %d ms", aDuration);

	return aDialog;
}

//0x450220
void LawnApp::DoContinueDialog()
{
	ContinueDialog* aDialog = new ContinueDialog(this);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	AddDialog(Dialogs::DIALOG_CONTINUE, aDialog);
}

//0x4502C0
void LawnApp::DoPauseDialog()
{
	mBoard->Pause(true);
	//FinishModelessDialogs();

	LawnDialog* aDialog = (LawnDialog*)DoDialog(
		Dialogs::DIALOG_PAUSED,
		true,
		_S("GAME PAUSED"/*"[GAME_PAUSED]"*/),
		_S("Click to resume game"), 
		_S("Resume Game"/*"[RESUME_GAME]"*/),
		Dialog::BUTTONS_FOOTER
	);

	aDialog->mReanimation->AddReanimation(72.0f, 42.0f, ReanimationType::REANIM_ZOMBIE_NEWSPAPER);
	aDialog->mSpaceAfterHeader = 155;
	aDialog->CalcSize(0, 10);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
}

//0x4504B0
int LawnApp::LawnMessageBox(int theDialogId, const SexyChar* theHeaderName, const SexyChar* theLinesName, const SexyChar* theButton1Name, const SexyChar* theButton2Name, int theButtonMode)
{
	Widget* aOldFocus = mWidgetManager->mFocusWidget;

	LawnDialog* aDialog = (LawnDialog*)DoDialog(theDialogId, true, theHeaderName, theLinesName, theButton1Name, theButtonMode);
	if (aDialog->mYesButton)
	{
		aDialog->mYesButton->mLabel = TodStringTranslate(theButton1Name);
	}
	if (aDialog->mNoButton)
	{
		aDialog->mNoButton->mLabel = TodStringTranslate(theButton2Name);
	}
	//aDialog->CalcSize(0, 0);

	mWidgetManager->SetFocus(aDialog);
	int aResult = aDialog->WaitForResult(true);
	mWidgetManager->SetFocus(aOldFocus);

	return aResult;
}

//0x450770
Dialog* LawnApp::DoDialog(int theDialogId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)
{
	SexyString aHeader = TodStringTranslate(theDialogHeader);
	SexyString aLines = TodStringTranslate(theDialogLines);
	SexyString aFooter = TodStringTranslate(theDialogFooter);

	Dialog* aDialog = SexyAppBase::DoDialog(theDialogId, isModal, aHeader, aLines, aFooter, theButtonMode);
	if (mWidgetManager->mFocusWidget == nullptr)
	{
		mWidgetManager->mFocusWidget = aDialog;
	}

	return aDialog;
}

Dialog* LawnApp::DoDialogDelay(int theDialogId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)
{
	LawnDialog* aDialog = (LawnDialog*)SexyAppBase::DoDialog(theDialogId, isModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode);
	aDialog->SetButtonDelay(30);
	return aDialog;
}

//0x450880
void LawnApp::DoUserDialog()
{
	KillDialog(Dialogs::DIALOG_USERDIALOG);

	UserDialog* aDialog = new UserDialog(this);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	AddDialog(Dialogs::DIALOG_USERDIALOG, aDialog);
	mWidgetManager->SetFocus(aDialog);
}

//0x450930
void LawnApp::FinishUserDialog(bool isYes)
{
	UserDialog* aUserDialog = (UserDialog*)GetDialog(Dialogs::DIALOG_USERDIALOG);
	if (aUserDialog)
	{
		if (isYes)
		{
			PlayerInfo* aProfile = mProfileMgr->GetProfile(aUserDialog->GetSelName());
			if (aProfile)
			{
				mPlayerInfo = aProfile;
				mWidgetManager->MarkAllDirty();

				if (mGameSelector)
				{
					mGameSelector->SyncProfile(true);
				}
			}
			mPlayerLevelRef = mPlayerInfo ? mPlayerInfo->GetLevel() : -1;
		}

		KillDialog(Dialogs::DIALOG_USERDIALOG);
	}
}

//0x450A10
void LawnApp::DoCreateUserDialog()
{
	KillDialog(Dialogs::DIALOG_CREATEUSER);

	NewUserDialog* aDialog = new NewUserDialog(this, false);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	AddDialog(Dialogs::DIALOG_CREATEUSER, aDialog);
}

//0x450AC0
void LawnApp::FinishCreateUserDialog(bool isYes)
{
	NewUserDialog* aNewUserDialog = (NewUserDialog*)GetDialog(Dialogs::DIALOG_CREATEUSER);
	if (aNewUserDialog == nullptr)
		return;

	SexyString aName = aNewUserDialog->GetName();

	if (isYes && aName.empty())
	{
		DoDialog(
			Dialogs::DIALOG_CREATEUSERERROR,
			true,
			_S("Enter Your Name"),
			_S("Please enter your name to create a new user profile for storing high score data and game progress"),
			_S("OK"),
			Dialog::BUTTONS_FOOTER
		);
	}
	else if (mPlayerInfo == nullptr && (!isYes || aName.empty()))
	{
		DoDialog(
			Dialogs::DIALOG_CREATEUSERERROR,
			true,
			_S("Enter Your Name"/*"[ENTER_YOUR_NAME]"*/),
			_S("Please enter your name to create a new user profile for storing high score data and game progress"/*"[ENTER_NEW_USER]"*/),
			_S("OK"/*"[DIALOG_BUTTON_OK]"*/),
			Dialog::BUTTONS_FOOTER
		);
	}
	else if (!isYes)
	{
		KillDialog(Dialogs::DIALOG_CREATEUSER);
	}
	else
	{
		PlayerInfo* aProfile = mProfileMgr->AddProfile(aName);
		if (aProfile == nullptr)
		{
			DoDialog(
				Dialogs::DIALOG_CREATEUSERERROR,
				true,
				_S("Name Conflict"/*"[NAME_CONFLICT]"*/),
				_S("The name you entered is already being used.  Please enter a unique player name"/*"[ENTER_UNIQUE_PLAYER_NAME]"*/),
				_S("OK"/*"[DIALOG_BUTTON_OK]"*/),
				Dialog::BUTTONS_FOOTER
			);
		}
		else
		{
			mProfileMgr->Save();
			mPlayerInfo = aProfile;

			/*string name = mPlayerInfo->mName;

			transform(name.begin(), name.end(), name.begin(), ::tolower);
			
			if (name == "patrice")
			{
				mPlayerInfo->mHardMode = true;
				LawnDialog* aDialog = (LawnDialog*)DoDialog(
					Dialogs::DIALOG_PAUSED,
					true,
					_S("WARNING!"),
					_S("You are now playing HARD MODE!"),
					_S("Continue"),
					Dialog::BUTTONS_FOOTER
				);

				aDialog->mReanimation->AddReanimation(72.0f, 67.0f, ReanimationType::REANIM_GARGANTUAR);
				aDialog->mReanimation->mReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD_REDEYE);
				aDialog->mSpaceAfterHeader = 225;
				aDialog->CalcSize(0, 10);
				CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
			}*/

			KillDialog(Dialogs::DIALOG_USERDIALOG);
			KillDialog(Dialogs::DIALOG_CREATEUSER);
			mWidgetManager->MarkAllDirty();

			if (mGameSelector)
			{
				mGameSelector->SyncProfile(true);
			}
		}
	}
}

//0x450E20
void LawnApp::DoConfirmDeleteUserDialog(const SexyString& theName)
{
	KillDialog(Dialogs::DIALOG_CONFIRMDELETEUSER);
	DoDialog(
		Dialogs::DIALOG_CONFIRMDELETEUSER, 
		true, 
		_S("Are You Sure"/*"[ARE_YOU_SURE]"*/), 
		// StrFormat(TodStringTranslate(_S("[DELETE_USER_WARNING]")).c_str(), StringToSexyStringFast(theName))
		StrFormat(_S("This will permanently remove '%s' from the player roster!"), theName.c_str()),
		_S(""), 
		Dialog::BUTTONS_YES_NO
	);
}

//0x450F40
void LawnApp::FinishConfirmDeleteUserDialog(bool isYes)
{
	KillDialog(Dialogs::DIALOG_CONFIRMDELETEUSER);
	UserDialog* aUserDialog = (UserDialog*)GetDialog(Dialogs::DIALOG_USERDIALOG);
	if (aUserDialog == nullptr)
		return;

	mWidgetManager->SetFocus(aUserDialog);

	if (!isYes)
		return;

	SexyString aCurName = mPlayerInfo ? mPlayerInfo->mName : _S("");
	SexyString aName = aUserDialog->GetSelName();
	if (aName == aCurName)
	{
		mPlayerInfo = nullptr;
	}

	mProfileMgr->DeleteProfile(aName);
	aUserDialog->FinishDeleteUser();
	if (mPlayerInfo == nullptr)
	{
		mPlayerInfo = mProfileMgr->GetProfile(aUserDialog->GetSelName());
		if (mPlayerInfo == nullptr)
		{
			mPlayerInfo = mProfileMgr->GetAnyProfile();
		}
		mPlayerLevelRef = mPlayerInfo ? mPlayerInfo->GetLevel() : -1;
	}

	mProfileMgr->Save();
	if (mPlayerInfo == nullptr)
	{
		DoCreateUserDialog();
	}

	mWidgetManager->MarkAllDirty();
	if (mGameSelector != nullptr)
	{
		mGameSelector->SyncProfile(true);
	}
}

//0x451180
void LawnApp::DoRenameUserDialog(const SexyString& theName)
{
	KillDialog(Dialogs::DIALOG_RENAMEUSER);

	NewUserDialog* aDialog = new NewUserDialog(this, true);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	aDialog->SetName(theName);
	AddDialog(Dialogs::DIALOG_RENAMEUSER, aDialog);
}

//0x451260
void LawnApp::FinishRenameUserDialog(bool isYes)
{
	UserDialog* aUserDialog = (UserDialog*)GetDialog(Dialogs::DIALOG_USERDIALOG);
	if (!isYes)
	{
		KillDialog(Dialogs::DIALOG_RENAMEUSER);
		mWidgetManager->SetFocus(aUserDialog);
		return;
	}

	NewUserDialog* aNewUserDialog = (NewUserDialog*)GetDialog(Dialogs::DIALOG_RENAMEUSER);
	if (aUserDialog == nullptr || aNewUserDialog == nullptr)
		return;

	SexyString anOldName = aUserDialog->GetSelName();
	SexyString aNewName = aNewUserDialog->GetName();
	if (aNewName.empty())
		return;
	
	bool isCurrentUser = mProfileMgr->GetProfile(anOldName) == mPlayerInfo;
	if (!mProfileMgr->RenameProfile(anOldName, aNewName))
	{
		DoDialog(
			Dialogs::DIALOG_RENAMEUSERERROR,
			true,
			_S("Name Conflict"/*"[NAME_CONFLICT]"*/),
			_S("The name you entered is already being used.  Please enter a unique player name"/*"[ENTER_UNIQUE_PLAYER_NAME]"*/),
			_S("OK"/*"[DIALOG_BUTTON_OK]"*/),
			Dialog::BUTTONS_FOOTER
		);
		return;
	}

	mProfileMgr->Save();
	if (isCurrentUser)
	{
		mPlayerInfo = mProfileMgr->GetProfile(aNewName);
	}
	mPlayerLevelRef = mPlayerInfo ? mPlayerInfo->GetLevel() : -1;

	aUserDialog->FinishRenameUser(aNewName);
	mWidgetManager->MarkAllDirty();
	KillDialog(Dialogs::DIALOG_RENAMEUSER);
	mWidgetManager->SetFocus(aUserDialog);
}

//0x451490
void LawnApp::FinishNameError(int theId)
{
	KillDialog(theId);

	NewUserDialog* aNewUserDialog = (NewUserDialog*)GetDialog(theId == Dialogs::DIALOG_CREATEUSERERROR ? Dialogs::DIALOG_CREATEUSER : Dialogs::DIALOG_RENAMEUSER);
	if (aNewUserDialog)
	{
		mWidgetManager->SetFocus(aNewUserDialog->mNameEditWidget);
	}
}

//0x4514D0
void LawnApp::FinishRestartConfirmDialog()
{
	mSawYeti = mBoard->mKilledYeti;
	int theLevel = -1;

	KillDialog(Dialogs::DIALOG_CONTINUE);
	KillDialog(Dialogs::DIALOG_RESTARTCONFIRM);
	if (mBoard && mGameMode == GameMode::GAMEMODE_ADVENTURE)
		theLevel = mBoard->mLevel;
	KillBoard();

	if (theLevel > 0)
		PreNewGame(mGameMode, false, theLevel);
	else
		PreNewGame(mGameMode, false);
}

void LawnApp::DoCheatDialog()
{
	KillDialog(Dialogs::DIALOG_CHEAT);

	CheatDialog* aDialog = new CheatDialog(this);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	AddDialog(Dialogs::DIALOG_CHEAT, aDialog);
}

void LawnApp::FinishCheatDialog(bool isYes)
{
	CheatDialog* aCheatDialog = (CheatDialog*)GetDialog(Dialogs::DIALOG_CHEAT);
	if (aCheatDialog == nullptr)
		return;

	if (isYes && !aCheatDialog->ApplyCheat())
		return;

	KillDialog(Dialogs::DIALOG_CHEAT);
	if (isYes)
	{
		mMusic->StopAllMusic();
		mBoardResult = BoardResult::BOARDRESULT_CHEAT;
		PreNewGame(mGameMode, false);
	}
}

void LawnApp::FinishTimesUpDialog()
{
	KillDialog(Dialogs::DIALOG_TIMESUP);
}

void LawnApp::DoConfirmSellDialog(const SexyString& theMessage)
{
	Dialog* aConfirmDialog = DoDialog(Dialogs::DIALOG_ZEN_SELL, true, _S("[ZEN_SELL_HEADER]"), theMessage, _S(""), Dialog::BUTTONS_YES_NO);
	aConfirmDialog->mYesButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_YES]"));
	aConfirmDialog->mNoButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_NO]"));
}

void LawnApp::DoConfirmPurchaseDialog(const SexyString& theMessage)
{
	LawnDialog* aComfirmDialog = (LawnDialog*)DoDialog(Dialogs::DIALOG_STORE_PURCHASE, true, _S("买下这个物品？"), theMessage, _S(""), Dialog::BUTTONS_YES_NO);
	aComfirmDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_YES]"));
	aComfirmDialog->mLawnNoButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_NO]"));
}

//0x451580
Dialog* LawnApp::NewDialog(int theDialogId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)
{
	LawnDialog* aDialog = new LawnDialog(
		this, 
		theDialogId, 
		isModal, 
		theDialogHeader, 
		theDialogLines, 
		theDialogFooter, 
		theButtonMode
	);

	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	return aDialog;
}

//0x451630
bool LawnApp::KillNewOptionsDialog()
{
	NewOptionsDialog* aNewOptionsDialog = (NewOptionsDialog*)GetDialog(Dialogs::DIALOG_NEWOPTIONS);
	if (aNewOptionsDialog == nullptr)
		return false;

	bool wantWindowed = !aNewOptionsDialog->mFullscreenCheckbox->IsChecked();
	//bool want3D = aNewOptionsDialog->mHardwareAccelerationCheckbox->IsChecked();
	mEnableVsync = aNewOptionsDialog->mHardwareAccelerationCheckbox->IsChecked();
	RegistryWriteBoolean(_S("EnableVsync"), mEnableVsync);
	SDL_SetRenderVSync(mSDLRenderer, mEnableVsync);
	SwitchScreenMode(wantWindowed, true, false);

	KillDialog(Dialogs::DIALOG_NEWOPTIONS);
	ClearUpdateBacklog();
	return true;
}

//0x4516C0
bool LawnApp::KillAlmanacDialog()
{
	if (GetDialog(Dialogs::DIALOG_ALMANAC))
	{
		KillDialog(Dialogs::DIALOG_ALMANAC);
		ClearUpdateBacklog(false);
		return true;
	}

	return false;
}

//0x4516F0
bool LawnApp::NeedPauseGame()
{
	if (mDialogList.size() == 0)
		return false;

	if (mDialogList.size() == 1 && mDialogList.front()->mId != Dialogs::DIALOG_NEW_GAME)
	{
		int anId = mDialogList.front()->mId;
		if (anId == Dialogs::DIALOG_CHOOSER_WARNING || anId == Dialogs::DIALOG_PURCHASE_PACKET_SLOT || anId == Dialogs::DIALOG_IMITATER)
		{
			return false;
		}
	}

	return (mBoard == nullptr || mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) && (mBoard == nullptr || mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM);
}

//0x451780
void LawnApp::ModalOpen()
{
	if (mBoard && NeedPauseGame())
	{
		mBoard->Pause(true);
	}
}

void LawnApp::ModalClose()
{
}

//0x451800
bool LawnApp::KillDialog(int theDialogId)
{
	if (SexyAppBase::KillDialog(theDialogId))
	{
		if (mDialogMap.size() == 0)
		{
			if (mBoard)
			{
				mWidgetManager->SetFocus(mBoard);
			}
			else if (mGameSelector)
			{
				mWidgetManager->SetFocus(mGameSelector);
			}
		}

		if (mBoard && !NeedPauseGame())
		{
			mBoard->Pause(false);
		}

		return true;
	}

	return false;
}

//0x451870
void LawnApp::ShowResourceError(bool doExit)
{
	SexyAppBase::ShowResourceError(doExit);
}

void BetaSubmitFunc()
{
	if (gLawnApp)
	{
		gLawnApp->BetaSubmit(false);
	}
}

SDL_Cursor* CreateCursorFromResource(HINSTANCE hInstance, int resourceID, int hotX, int hotY)
{
	HRSRC hRes = FindResource(hInstance, MAKEINTRESOURCE(resourceID), RT_RCDATA);
	HGLOBAL hResData = LoadResource(hInstance, hRes);
	void* pData = LockResource(hResData);
	DWORD size = SizeofResource(hInstance, hRes);
	SDL_IOStream* io = SDL_IOFromConstMem(pData, size);
	SDL_Surface* surface = SDL_LoadBMP_IO(io, true);
	SDL_Cursor* cursor = SDL_CreateColorCursor(surface, hotX, hotY);
	SDL_DestroySurface(surface);
	return cursor;
}

//HotSpot: 11 4
//Size: 32 32
unsigned char mFingerCursorData[] = {
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xe7, 0xff, 0xff, 0xff, 0xc3, 0xff, 0xff, 0xff, 0xc3, 0xff, 0xff, 0xff, 0xc3,
	0xff, 0xff, 0xff, 0xc3, 0xff, 0xff, 0xff, 0xc0, 0xff, 0xff, 0xff, 0xc0, 0x1f, 0xff, 0xff,
	0xc0, 0x07, 0xff, 0xff, 0xc0, 0x03, 0xff, 0xfc, 0x40, 0x01, 0xff, 0xfc, 0x00, 0x01, 0xff,
	0xfc, 0x00, 0x01, 0xff, 0xfc, 0x00, 0x01, 0xff, 0xff, 0x00, 0x01, 0xff, 0xff, 0x00, 0x01,
	0xff, 0xff, 0x80, 0x01, 0xff, 0xff, 0x80, 0x03, 0xff, 0xff, 0xc0, 0x03, 0xff, 0xff, 0xc0,
	0x03, 0xff, 0xff, 0xe0, 0x07, 0xff, 0xff, 0xe0, 0x07, 0xff, 0xff, 0xe0, 0x07, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18,
	0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00,
	0x18, 0x00, 0x00, 0x00, 0x1b, 0x00, 0x00, 0x00, 0x1b, 0x60, 0x00, 0x00, 0x1b, 0x68, 0x00,
	0x00, 0x1b, 0x6c, 0x00, 0x01, 0x9f, 0xec, 0x00, 0x01, 0xdf, 0xfc, 0x00, 0x00, 0xdf, 0xfc,
	0x00, 0x00, 0x5f, 0xfc, 0x00, 0x00, 0x7f, 0xfc, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x3f,
	0xf8, 0x00, 0x00, 0x1f, 0xf8, 0x00, 0x00, 0x1f, 0xf8, 0x00, 0x00, 0x0f, 0xf0, 0x00, 0x00,
	0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00
};

//HotSpot: 15 10
//Size: 32 32
unsigned char mDraggingCursorData[] = {
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xfe, 0x7f, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xf0, 0x07, 0xff, 0xff, 0xe0,
	0x01, 0xff, 0xff, 0xe0, 0x00, 0xff, 0xff, 0xe0, 0x00, 0xff, 0xff, 0xe0, 0x00, 0xff, 0xff,
	0xe0, 0x00, 0xff, 0xfe, 0x60, 0x00, 0xff, 0xfc, 0x20, 0x00, 0xff, 0xfc, 0x00, 0x00, 0xff,
	0xfe, 0x00, 0x00, 0xff, 0xfe, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0x80, 0x00,
	0xff, 0xff, 0x80, 0x01, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xe0, 0x01, 0xff, 0xff, 0xf0,
	0x03, 0xff, 0xff, 0xf8, 0x03, 0xff, 0xff, 0xf8, 0x03, 0xff, 0xff, 0xf8, 0x03, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
	0x80, 0x00, 0x00, 0x01, 0xb0, 0x00, 0x00, 0x0d, 0xb0, 0x00, 0x00, 0x0d, 0xb6, 0x00, 0x00,
	0x0d, 0xb6, 0x00, 0x00, 0x0d, 0xb6, 0x00, 0x00, 0x0d, 0xb6, 0x00, 0x00, 0x0d, 0xb6, 0x00,
	0x01, 0x8d, 0xb6, 0x00, 0x01, 0xcf, 0xfe, 0x00, 0x00, 0xef, 0xfe, 0x00, 0x00, 0xff, 0xfe,
	0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x1f,
	0xfc, 0x00, 0x00, 0x0f, 0xfc, 0x00, 0x00, 0x07, 0xf8, 0x00, 0x00, 0x03, 0xf8, 0x00, 0x00,
	0x03, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00
};

SDL_Cursor* CreateCursorFromRaw(const unsigned char* src, int w, int h, int hotX, int hotY)
{
	size_t maskSize = (w * h) / 8;
	SDL_Surface* surface = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888);

	Uint32* pixels = (Uint32*)surface->pixels;
	int pitch = surface->pitch / sizeof(Uint32);  
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			pixels[y * pitch + x] = 0x00000000;  
		}
	}
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			int byteIndex = y * (w / 8) + (x / 8);
			int bitIndex = 7 - (x % 8); 

			Uint8 andBit = (src[byteIndex] >> bitIndex) & 1;
			Uint8 xorBit = (src[byteIndex + maskSize] >> bitIndex) & 1;

			if (andBit == 0) {  
				if (xorBit == 0) {
					pixels[y * pitch + x] = 0xFF000000;
				}
				else {
					pixels[y * pitch + x] = 0xFFFFFFFF;  
				}
			}
		}
	}
	SDL_UnlockSurface(surface);
	SDL_Cursor* cursor = SDL_CreateColorCursor(surface, hotX, hotY);
	SDL_DestroySurface(surface);
	return cursor;
}

//0x451880
void LawnApp::Init()
{
	DoParseCmdLine();
	if (!mTodCheatKeys)
	{
		mOnlyAllowOneCopyToRun = false;
	}

	//if (!gSexyCache->Connected() &&
	//	gLawnApp->mTodCheatKeys &&
	//	MessageBox(gLawnApp->mHWnd, _S("Start SexyCache now?"), _S("SexyCache"), MB_YESNO) == IDYES &&
	//	WinExec("SexyCache.exe", SW_MINIMIZE) >= 32)
	//{
	//	gSexyCache = SexyCache();
	//}
	//if (gSexyCache->Connected() && !gLawnApp->mTodCheatKeys)
	//{
	//	gSexyCache->Disconnect();
	//}

	mSessionID = _time32(nullptr);
	mPlayTimeActiveSession = 0;
	mPlayTimeInactiveSession = 0;
	mBoardResult = BoardResult::BOARDRESULT_NONE;
	mSawYeti = false;

	SexyApp::Init();

#ifdef _DEBUG
	TodAssertInitForApp();
	gBetaSubmitFunc = BetaSubmitFunc;
	TodLog("session id: %u", mSessionID);
#endif

	
	WIN32_FILE_ATTRIBUTE_DATA fileInfo;
	bool IsXMLPackLoaded = mResourceManager->ParseResourcesFile(_S("properties\\resources.xml"));

	if (GetFileAttributesExA("dependency\\properties\\resources.xml", GetFileExInfoStandard, &fileInfo) != 0 || IsFileInPakFile("dependency\\properties\\resources.xml"))
	{
		IsXMLPackLoaded &= mResourceManager->ParseResourcesFile(_S("dependency\\properties\\resources.xml"));
	}
	else
	{
		MsgBox("dependency files missing! Please get the dependency.pak from the Stable Decompile Github Repo. Contact the developers.", "Error");
	}

	if (GetFileAttributesExA("extension\\properties\\resources.xml", GetFileExInfoStandard, &fileInfo) != 0 || IsFileInPakFile("extension\\properties\\resources.xml"))
		IsXMLPackLoaded &= mResourceManager->ParseResourcesFile(_S("extension\\properties\\resources.xml"));

#ifdef _ALLOW_RESOURCE_PACKS
	if (GetFileAttributesExA("resourcepack\\properties\\resources.xml", GetFileExInfoStandard, &fileInfo) != 0 || IsFileInPakFile("resourcepack\\properties\\resources.xml"))
		IsXMLPackLoaded &= mResourceManager->ParseResourcesFile(_S("resourcepack\\properties\\resources.xml"));
#endif

	if (!IsXMLPackLoaded)
	{
		ShowResourceError(true);
		return;
	}

	if (!TodLoadResources("Init"))
	{
		return;
	}

	PerfTimer mTimer;
	mTimer.Start();

	mProfileMgr->Load();

	std::string theUser;
	SexyString aCurUser;
	if (mPlayerInfo == nullptr && RegistryReadString("CurUser", &theUser))
	{
		aCurUser = StringToSexyString(theUser);
		mPlayerInfo = mProfileMgr->GetProfile(aCurUser);
		mPlayerLevelRef = mPlayerInfo ? mPlayerInfo->GetLevel() : -1;
	}
	if (mPlayerInfo == nullptr)
	{
		mPlayerInfo = mProfileMgr->GetAnyProfile();
	}

	mMaxExecutions = GetInteger("MaxExecutions", 0);
	mMaxPlays = GetInteger("MaxPlays", 0);
	mMaxTime = GetInteger("MaxTime", 60);

	mTitleScreen = new TitleScreen(this);
	mTitleScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mTitleScreen);
	mWidgetManager->SetFocus(mTitleScreen);
	
#ifdef _DEBUG
	int aDuration = mTimer.GetDuration();
	TodTrace("loading: 'profiles' %d ms", aDuration);
#endif
	mTimer.Start();

	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
#ifdef __ANDROID__
	// Android: SDL's app-lifecycle events are pushed from the Java onPause /
	// onResume callbacks.  SDL blocks the native thread inside onPause when
	// SDL_HINT_ANDROID_BLOCK_ON_PAUSE is enabled (default), so an event watch
	// is the only place where the background pause can still act *before* the
	// app is frozen/suspended: pause the mixer tracks right there and resume
	// them on WILL_ENTER_FOREGROUND.  (The event loop below repeats it as a
	// harmless no-op fallback.)
	SDL_AddEventWatch([](void*, SDL_Event* theEvent) -> bool
		{
			switch (theEvent->type)
			{
			case SDL_EVENT_WILL_ENTER_BACKGROUND:
			case SDL_EVENT_DID_ENTER_BACKGROUND:
				Sexy::AndroidAudio::Suspend();
				break;
			case SDL_EVENT_WILL_ENTER_FOREGROUND:
			case SDL_EVENT_DID_ENTER_FOREGROUND:
				Sexy::AndroidAudio::Resume();
				break;
			default:
				break;
			}
			return true; // keep the event in the queue
		}, nullptr);
#endif
	TTF_Init();
	HINSTANCE hInstance = GetModuleHandle(NULL);
	mSDLPointerCursor = CreateCursorFromResource(hInstance, IDC_CURSOR1, 0, 0);
	mSDLHandCursor = CreateCursorFromRaw(mFingerCursorData, 32, 32, 11, 4);
	mSDLDraggingCursor = CreateCursorFromRaw(mDraggingCursorData, 32, 32, 15, 10);
	mSDLTextCursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_TEXT);
	mSDLWaitCursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_WAIT);
	mSDLNoCursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NOT_ALLOWED);

	mMusic = new Music();
	mSoundSystem = new TodFoley();
	mEffectSystem = new EffectSystem();
	mEffectSystem->EffectSystemInitialize();

	mKonamiCheck = new TypingCheck();
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_UP);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_UP);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_DOWN);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_DOWN);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_LEFT);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_RIGHT);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_LEFT);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_RIGHT);
	mKonamiCheck->AddChar('b');
	mKonamiCheck->AddChar('a');
	mMustacheCheck = new TypingCheck("mustache");
	mMoustacheCheck = new TypingCheck("moustache");
	mSuperMowerCheck = new TypingCheck("trickedout");
	mSuperMowerCheck2 = new TypingCheck("tricked out");
	mFutureCheck = new TypingCheck("future");
	mPinataCheck = new TypingCheck("pinata");
	mDanceCheck = new TypingCheck("dance");
	mDaisyCheck = new TypingCheck("daisies");
	mSukhbirCheck = new TypingCheck("sukhbir");

#ifdef _DEBUG
	aDuration = mTimer.GetDuration();
	TodTrace("loading: 'system' %d ms", aDuration);
#endif
	mTimer.Start();

	ReanimatorLoadDefinitions(gLawnReanimationArray, ReanimationType::NUM_REANIMS);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LOADBAR_SPROUT, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LOADBAR_ZOMBIEHEAD, true);

#ifdef _DEBUG
	aDuration = mTimer.GetDuration();
	TodTrace("loading: 'loaderbar' %d ms", aDuration);
#endif
	mTimer.Start();

	SDL_RaiseWindow(LawnApp::mSDLWindow);
}

//0x4522A0
bool LawnApp::ChangeDirHook(const char* theIntendedPath)
{
	return false;
}

//0x4522B0
void LawnApp::Start()
{
	if (mLoadingFailed)
		return;

	SexyAppBase::Start();
}

int LawnApp::AudioCallback(const void* inputBuffer, void* outputBuffer, unsigned long framesPerBuffer, const PaStreamCallbackTimeInfo* timeInfo, PaStreamCallbackFlags statusFlags, void* userData) {
	if (!inputBuffer) {
		*(float*)userData = 0.0f;
		return paContinue;
	}

	const float* input = (const float*)inputBuffer;
	float rms = 0.0f;
	for (unsigned long i = 0; i < framesPerBuffer; ++i) {
		rms += input[i] * input[i];  // 
	}

	rms = sqrt(rms / framesPerBuffer);

	float* volume = (float*)userData;
	*volume = rms;

	return paContinue;
}
//0x4522C0
bool LawnApp::DebugKeyDown(int theKey)
{
	return SexyAppBase::DebugKeyDown(theKey);
}

//0x4522E0
void LawnApp::HandleCmdLineParam(const std::string& theParamName, const std::string& theParamValue)
{
	if (theParamName == "--iz-endless" || theParamName == "--iz-plant-icons" || theParamName == "--iz-full-flowers" || theParamName == "--iz-strengthened" || theParamName == "--iz-enhanced" || theParamName == "--iz-pool-night" || theParamName == "--iz-roof-night" || theParamName == "--iz-plant-zombies" || theParamName == "--iz-grave" || theParamName == "--iz-resume")
		return;
	if (theParamName == "-tod")
	{
#ifdef _DEBUG
		mTodCheatKeys = true;
		mDebugKeysEnabled = true;
#endif
	}
	else
	{
		SexyApp::HandleCmdLineParam(theParamName, theParamValue);
	}
}

//0x452310
bool LawnApp::UpdatePlayerProfileForFinishingLevel()
{
	bool aUnlockedNewChallenge = false;

	if (IsAdventureMode())
	{
		if (abs(mBoard->mLevel) == FINAL_LEVEL)
		{
			if (mPlayerInfo->mFinishedAdventure == 1)
			{
				if (mBoard->mLevel >= 0)
				{
					mPlayerInfo->SetLevel(51);
					mPlayerInfo->mFinishedAdventure++;
				}
				else
				{
					mPlayerInfo->SetLevel(-49);
				}
			}
			else
			{
				if (mBoard->mLevel >= 0)
				{
					mPlayerInfo->SetLevel(1);  // 存档回到第 1-1 关
					mPlayerInfo->mFinishedAdventure++;
				}
				else
				{
					mPlayerInfo->SetLevel(-49);
				}
			}

			  // 完成冒险模式周目数增加 1 次
			if (mPlayerInfo->mFinishedAdventure == 1)
			{
				mPlayerInfo->mNeedsMessageOnGameSelector = 1;
			}
			ReportAchievement::GiveAchievement(this, AchievementId::HomeSecurity, false); // @Patoke: add achievement
		}
		else
		{
			if (!mBoard->mIsReplay)
				mPlayerInfo->SetLevel(mBoard->mLevel + 1);  // 存档进入下一关
		}

		if (!HasFinishedAdventure() && abs(mPlayerInfo->mLevel) == 34)
		{
			mPlayerInfo->mNeedsMagicTacoReward = 1;
		}

		// @Patoke: implemented
		if (mBoard->StageIsDayWithPool() && !mBoard->mPeaShooterUsed) 
		{
			ReportAchievement::GiveAchievement(this, AchievementId::DontPea, false);
		}
		if (mBoard->StageHasRoof() && !mBoard->HasConveyorBeltSeedBank() && !mBoard->mCatapultPlantsUsed) 
		{
			ReportAchievement::GiveAchievement(this, AchievementId::Grounded, false);
		}
		if (mBoard->StageIsNight() && !mBoard->mMushroomsUsed && mPlayerInfo->mLevel != 35 && mPlayerInfo->mLevel != 40)
		{
			ReportAchievement::GiveAchievement(this, AchievementId::NoFungusAmongUs, false);
		}
		if (!mBoard->StageIsNight() && mBoard->mMushroomAndCoffeeBeansOnly) 
		{
			ReportAchievement::GiveAchievement(this, AchievementId::GoodMorning, false);
		}
#ifdef _HAS_UNUSED_ACHIEVEMENTS
		if (mBoard->mSpawnedDiggerZombie && !mBoard->mDiggerHasReachLeftSide) 
		{
			ReportAchievement::GiveAchievement(this, AchievementId::FaceToFace, false);
		}
		if (!mBoard->mHadPlantedNuts && mPlayerInfo->mLevel > 3)
		{
			ReportAchievement::GiveAchievement(this, AchievementId::MayNotContainNuts, true);
		}
#endif
	}
	else if (IsSurvivalMode())
	{
		if (mBoard->IsFinalSurvivalStage())
		{
			aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
			mBoard->SurvivalSaveScore();

			if (aUnlockedNewChallenge && HasFinishedAdventure())
			{
				int aNumTrophies = GetNumTrophies(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
				if (aNumTrophies != 8 && aNumTrophies != 9)
				{
					mPlayerInfo->mHasNewSurvival = true;
				}
			}
		}
	}
	else if (IsPuzzleMode())
	{
		aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
		mPlayerInfo->mChallengeRecords[GetCurrentChallengeIndex()]++;

		if (!HasFinishedAdventure() && (mGameMode == GameMode::GAMEMODE_SCARY_POTTER_3 || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3))
		{
			aUnlockedNewChallenge = false;
		}

		if (aUnlockedNewChallenge)
		{
			if (IsScaryPotterLevel())
			{
				mPlayerInfo->mHasNewScaryPotter = 1;
			}
			else
			{
				mPlayerInfo->mHasNewIZombie = 1;
			}
		}
	}
	else
	{
		aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
		mPlayerInfo->mChallengeRecords[GetCurrentChallengeIndex()]++;

		if (aUnlockedNewChallenge && HasFinishedAdventure())
		{
			int aNumTrophies = GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
			if (aNumTrophies <= 17)
			{
				mPlayerInfo->mHasNewMiniGame = 1;
			}
		}

		// @Patoke: implemented
		int aNumTrophies = GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
		if (aNumTrophies == 20)
			ReportAchievement::GiveAchievement(this, AchievementId::BeyondTheGrave, false);
	}

	WriteCurrentUserConfig();

	return aUnlockedNewChallenge;
}


//0x4524F0
//0x4524F0
// GOTY @Patoke: 0x4558E0
void LawnApp::CheckForGameEnd()
{
	if (mBoard == nullptr || !mBoard->mLevelComplete)
		return;

	bool aUnlockedNewChallenge = UpdatePlayerProfileForFinishingLevel();

	if (IsAdventureMode())
	{
		int aLevel = mBoard->mLevel;
		bool isReplaying = mBoard->mIsReplay;
		KillBoard();

		if (!isReplaying)
		{
			if (IsFirstTimeAdventureMode() && aLevel < 50)
			{
				ShowAwardScreen(AwardType::AWARD_FORLEVEL, true);
			}
			else if (aLevel == FINAL_LEVEL && mPlayerInfo->mFinishedAdventure == 1)
			{
				if (mPlayerInfo->mFinishedAdventure > 1)
				{
					ShowAwardScreen(AwardType::AWARD_FORLEVEL, true);
				}
				else
				{
					ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIENOTE, true);
				}
			}
			else if (aLevel == 9 || aLevel == 19 || aLevel == 29 || aLevel == 39 || aLevel == 49)
			{
				ShowAwardScreen(AwardType::AWARD_FORLEVEL, true);
			}
			else
			{
				PreNewGame(mGameMode, false);
			}
		}
		else
		{
			DoBackToMain();
		}
	}
	else if (IsLastStandEndless(mGameMode))
	{
		mBoard->mNukeCounter = 0;
		mBoard->mChallenge->mSurvivalStage++;
		KillGameSelector();
		mBoard->InitSurvivalStage();
	}
	else if (IsSurvivalMode())
	{
		if (mBoard->IsFinalSurvivalStage())
		{
			KillBoard();

			if (aUnlockedNewChallenge && HasFinishedAdventure())
			{
				ShowAwardScreen(AwardType::AWARD_FORLEVEL, true);
			}
			else
			{
				ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
			}
		}
		else
		{
			mBoard->mNukeCounter = 0;
			mBoard->mChallenge->mSurvivalStage++;
			KillGameSelector();
			mBoard->InitSurvivalStage();
		}
	}
	else if (IsPuzzleMode())
	{
		KillBoard();

		if (aUnlockedNewChallenge)
		{
			ShowAwardScreen(AwardType::AWARD_FORLEVEL, true);
		}
		else
		{
			ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
		}
	}
	else
	{
		KillBoard();
		ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
	}
}


void LawnApp::UpdatePlayTimeStats()
{
	static int aLastTime = -1;

	int aTickCount = GetTickCount();
	int aSession = (aTickCount - aLastTime) / 1000;

	if (mPlayerInfo && !mPlayerInfo->mHasUsedCheatKeys && !mDebugKeysEnabled && mTodCheatKeys)
	{
		mPlayerInfo->mHasUsedCheatKeys = 1;
	}

	if (aLastTime == -1)
	{
		aLastTime = aTickCount;
		return;
	}

	if (aSession > 0)
	{
		aLastTime = aTickCount;

		if ((mBoard == nullptr || !mBoard->mPaused) && mHasFocus && mLastTimerTime - mLastUserInputTick <= 10000)
		{
			mPlayTimeActiveSession += aSession;

			if (mBoard)
			{
				mBoard->mPlayTimeActiveLevel += aSession;
			}

			if (mPlayerInfo)
			{
				mPlayerInfo->mPlayTimeActivePlayer += aSession;
			}
		}
		else
		{
			mPlayTimeInactiveSession += aSession;

			if (mBoard)
			{
				mBoard->mPlayTimeInactiveLevel += aSession;
			}

			if (mPlayerInfo)
			{
				mPlayerInfo->mPlayTimeInactivePlayer += aSession;
			}
		}
	}
}

//0x452650
void LawnApp::UpdateFrames()
{
	PvzToolkitBridgeUpdate();
	if ((!mActive || mMinimized) && mBoard)
	{
		mBoard->ResetFPSStats();
	}

#ifdef _DEBUG
	UpdatePlayTimeStats();
#endif

	int aUpdateCount = 1;
	if (gSlowMo)
	{
		++gSlowMoCounter;
		if (gSlowMoCounter < 4)
		{
			aUpdateCount = 0;
		}
		else
		{
			gSlowMoCounter = 0;
		}
	}
	else if (gFastMo)
	{
		aUpdateCount = 20;
	}

	for (int i = 0; i < aUpdateCount; i++)
	{
		mAppCounter++;
		
		if (mBoard)
		{
			mBoard->ProcessDeleteQueue();

			if (mBoard->mTimeStopCounter > 0)	
			{
				mBoard->mTimeStopCounter--;

				for (int j = 0; j <= 5; j++)
				{
					for (int k = 0; k < mBoard->mSeedBank->mNumPackets; k++)
					{
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
						if (mBoard->mSeedBank->mSeedPackets[k].mPacketType == SeedType::SEED_TIMESTOPPER)
							continue;
#endif

						mBoard->mSeedBank->mSeedPackets[k].Update();
					}
				}
			}

			if (mGameMode == GameMode::GAMEMODE_CHALLENGE_SPEED && !mBoard->HasLevelAwardDropped()) {
				if (mBoard->mTimeStopCounter > 0)
				{
					mBoard->mTimeStopCounter--;

					for (int j = 0; j <= 5; j++)
					{
						for (int k = 0; k < mBoard->mSeedBank->mNumPackets; k++)
						{
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
							if (mBoard->mSeedBank->mSeedPackets[k].mPacketType == SeedType::SEED_TIMESTOPPER)
								continue;
#endif

							mBoard->mSeedBank->mSeedPackets[k].Update();
						}
					}
				}
			}
		}

		SexyApp::UpdateFrames();
		if (mMusic && mMusic->mMusicInterface)
			mMusic->MusicUpdate();
		if (mLoadingThreadCompleted && mEffectSystem)
		{
			mEffectSystem->ProcessDeleteQueue();
		}

		CheckForGameEnd();
	}
}

void LawnApp::ToggleSlowMo()
{
	gSlowMoCounter = 0;
	gSlowMo = !gSlowMo;
	gFastMo = false;
}

void LawnApp::ToggleFastMo()
{
	gSlowMo = false;
	gFastMo = !gFastMo;
}

//0x452740
void LawnApp::LoadGroup(const char* theGroupName, int theGroupAveMsToLoad)
{
	PerfTimer aTimer;
	aTimer.Start();

	mResourceManager->StartLoadResources(theGroupName);
	while (!mShutdown && !mCloseRequest && !mLoadingFailed && TodLoadNextResource())
	{
		mCompletedLoadingThreadTasks += theGroupAveMsToLoad;
	}

	if (mShutdown || mCloseRequest)
		return;

	if (mResourceManager->HadError() || !ExtractResourcesByName(mResourceManager, theGroupName))
	{
		ShowResourceError();
		mLoadingFailed = true;
	}

	int aTotalGroupWeight = mResourceManager->GetNumResources(theGroupName) * theGroupAveMsToLoad;
	int aGroupTime = max(aTimer.GetDuration(), 0);
	TraceLoadGroup(theGroupName, aGroupTime, aTotalGroupWeight, theGroupAveMsToLoad);
}

//0x4528E0
void LawnApp::LoadingThreadProc()
{
	if (!TodLoadResources("LoaderBar"))
		return;

	TodStringListLoad(_S("Properties\\LawnStrings.txt"));

	WIN32_FILE_ATTRIBUTE_DATA fileInfo;
	if (GetFileAttributesExA("dependency\\properties\\LawnStrings.txt", GetFileExInfoStandard, &fileInfo) != 0 || IsFileInPakFile("dependency\\properties\\LawnStrings.txt"))
		TodStringListLoad(_S("dependency\\properties\\LawnStrings.txt"));

	if (GetFileAttributesExA("extension\\properties\\LawnStrings.txt", GetFileExInfoStandard, &fileInfo) != 0 || IsFileInPakFile("extension\\properties\\LawnStrings.txt"))
		TodStringListLoad(_S("extension\\properties\\LawnStrings.txt"));

#ifdef _ALLOW_RESOURCE_PACKS
	if (GetFileAttributesExA("resourcepack\\properties\\LawnStrings.txt", GetFileExInfoStandard, &fileInfo) != 0 || IsFileInPakFile("resourcepack\\properties\\LawnStrings.txt"))
		TodStringListLoad(_S("resourcepack\\properties\\LawnStrings.txt"));
#endif

#ifdef _HAS_ZOMBATAR
	if (!IsScreenSaver() && !IsParticleEditor())
		TodStringListLoad(_S("Properties\\ZombatarTOS.txt"));
#endif
	
	if (mTitleScreen)
	{
		mTitleScreen->mLoaderScreenIsLoaded = true;
	}

	const char* groups[] = { "LoadingFonts", "LoadingImages", "LoadingSounds" };
	int group_ave_ms_to_load[] = { 54, 9, 54 };
	for (int i = 0; i < 3; i++)
	{
		if (IsParticleEditor()) continue;

		mNumLoadingThreadTasks += mResourceManager->GetNumResources(groups[i]) * group_ave_ms_to_load[i];
	}
	mNumLoadingThreadTasks += 636;
	if (!IsParticleEditor())
		mNumLoadingThreadTasks += GetNumPreloadingTasks();
	mNumLoadingThreadTasks += mMusic->GetNumLoadingTasks();

	PerfTimer aTimer;
	aTimer.Start();

	TodHesitationTrace("start loading");
	TodHesitationBracket aHesitationResources("Resources");
	TodHesitationTrace("loading thread start");

	LoadGroup("LoadingFonts", 54);
	LoadGroup("LoadingImages", 9);

	if (mLoadingFailed || mShutdown || mCloseRequest)
		return;

	aHesitationResources.EndBracket();
	TodTrace("loading '%s' %d ms", "resources", (int)aTimer.GetDuration());

	mMusic->MusicInit();
	int aDuration = max(aTimer.GetDuration(), 0);
	aTimer.Start();

	if (/*!IsScreenSaver() && */!IsParticleEditor())
	{
		mPoolEffect = new PoolEffect();
		mPoolEffect->PoolEffectInitialize();
		mZenGarden = new ZenGarden();
	}

	if (!IsParticleEditor())
	{
		mReanimatorCache = new ReanimatorCache();
		mReanimatorCache->ReanimatorCacheInitialize();
	}

	TodFoleyInitialize(gLawnFoleyParamArray, LENGTH(gLawnFoleyParamArray));

	TodTrace("loading '%s' %d ms", "stuff", (int)aTimer.GetDuration());
	aTimer.Start();

	TrailLoadDefinitions(gLawnTrailArray, LENGTH(gLawnTrailArray));
	TodTrace("loading '%s' %d ms", "trail", (int)aTimer.GetDuration());
	aTimer.Start();
	TodHesitationTrace("trail");

	TodParticleLoadDefinitions(gLawnParticleArray, LENGTH(gLawnParticleArray));
	//aDuration = max(aTimer.GetDuration(), 0);
	aTimer.Start();

	if (!IsParticleEditor())
		PreloadForUser();
	
	if (mLoadingFailed || mShutdown || mCloseRequest)
		return;

	//aDuration = max(aTimer.GetDuration(), 0);
	aTimer.Start();

	//GetNumPreloadingTasks();
	if (!IsParticleEditor())
		LoadGroup("LoadingSounds", 54);
	TodHesitationTrace("finished loading");
}

//0x452C60
void LawnApp::FastLoad(GameMode theGameMode)
{
	if (!mShutdown)
	{
		mWidgetManager->RemoveWidget(mTitleScreen);
		SafeDeleteWidget(mTitleScreen);
		mTitleScreen = nullptr;

		PreNewGame(theGameMode, false);
	}
}

void LawnApp::LoadingThreadCompleted()
{
}

//0x452CB0
// ---- 自动更新与修改器随启 ----
#ifndef __ANDROID__
static bool GetExeDirW(wchar_t* out, int n)
{
	if (!GetModuleFileNameW(NULL, out, n))
		return false;
	wchar_t* p = wcsrchr(out, L'\\');
	if (!p)
		return false;
	*p = 0;
	return true;
}

// 安装包场景: 修改器与游戏同目录, 找到则一并启动
static void TryLaunchToolkit()
{
	wchar_t dir[MAX_PATH], tk[MAX_PATH];
	if (!GetExeDirW(dir, MAX_PATH))
		return;
	swprintf(tk, MAX_PATH, L"%s\\PvZToolkit.exe", dir);
	if (GetFileAttributesW(tk) != INVALID_FILE_ATTRIBUTES)
		ShellExecuteW(NULL, L"open", tk, NULL, dir, SW_SHOW);
}

static bool HttpFetch(const wchar_t* host, const wchar_t* path, const wchar_t* outFile, std::string* outMem)
{
	bool ok = false;
	HINTERNET ses = WinHttpOpen(L"PvZUpdate/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0);
	if (!ses)
		return false;
	WinHttpSetTimeouts(ses, 8000, 8000, 8000, 30000);
	HINTERNET con = WinHttpConnect(ses, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
	HINTERNET req = NULL;
	if (con)
		req = WinHttpOpenRequest(con, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
	if (req && WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, NULL, 0, 0, 0) && WinHttpReceiveResponse(req, NULL))
	{
		if (outFile)
		{
			HANDLE f = CreateFileW(outFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
			if (f != INVALID_HANDLE_VALUE)
			{
				ok = true;
				DWORD n, w;
				char buf[65536];
				for (;;)
				{
					if (!WinHttpReadData(req, buf, sizeof(buf), &n) || n == 0)
						break;
					if (!WriteFile(f, buf, n, &w, NULL) || w != n)
					{
						ok = false;
						break;
					}
				}
				CloseHandle(f);
				if (!ok)
					DeleteFileW(outFile);
			}
		}
		else if (outMem)
		{
			ok = true;
			DWORD n;
			char buf[4096];
			std::string data;
			while (WinHttpReadData(req, buf, sizeof(buf), &n) && n)
				data.append(buf, n);
			*outMem = data;
		}
	}
	if (req) WinHttpCloseHandle(req);
	if (con) WinHttpCloseHandle(con);
	WinHttpCloseHandle(ses);
	return ok;
}


// ---------- 崩溃上报 ----------
// 崩溃时 SEHCatcher 会在游戏目录写 crash.txt 和 crash_pending.txt;
// 下次启动时本线程把 crash_pending.txt POST 到崩溃收集服务(静态站点无法接收 POST, 默认本地 8765),
// 成功后删除该文件; 失败静默, 下次启动再试, 绝不影响游戏启动.
static const wchar_t* kDefaultCrashReportUrl = L"https://cf.a0x7fff.site/pvz/crash";

static bool ParseHttpUrl(const wchar_t* theUrl, std::wstring* theHost, INTERNET_PORT* thePort, std::wstring* thePath, bool* theSecure)
{
	if (theUrl == NULL)
		return false;

	// 支持 http:// 和 https:// (https 走 443 + WinHTTP 的 TLS, 供 CF Tunnel 上的公网地址使用)
	bool aSecure = false;
	const wchar_t* aHostStart = NULL;
	if (_wcsnicmp(theUrl, L"https://", 8) == 0)
	{
		aSecure = true;
		aHostStart = theUrl + 8;
	}
	else if (_wcsnicmp(theUrl, L"http://", 7) == 0)
	{
		aHostStart = theUrl + 7;
	}
	else
	{
		return false;
	}
	*theSecure = aSecure;
	const wchar_t* aSlash = wcschr(aHostStart, L'/');
	std::wstring aHostPort = aSlash != NULL ? std::wstring(aHostStart, aSlash) : std::wstring(aHostStart);
	if (aHostPort.empty())
		return false;

	size_t aColon = aHostPort.find(L':');
	if (aColon != std::wstring::npos)
	{
		*theHost = aHostPort.substr(0, aColon);
		*thePort = (INTERNET_PORT)wcstol(aHostPort.c_str() + aColon + 1, NULL, 10);
	}
	else
	{
		*theHost = aHostPort;
		*thePort = aSecure ? 443 : 80;
	}
	*thePath = aSlash != NULL ? std::wstring(aSlash) : std::wstring(L"/");
	return !theHost->empty() && *thePort != 0;
}

static bool HttpPostText(const wchar_t* theUrl, const std::string& theBody)
{
	std::wstring aHost, aPath;
	INTERNET_PORT aPort = 80;
	bool aSecure = false;
	if (!ParseHttpUrl(theUrl, &aHost, &aPort, &aPath, &aSecure))
		return false;

	bool anOk = false;
	HINTERNET aSession = WinHttpOpen(L"PvZCrashReport/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0);
	if (aSession == NULL)
		return false;
	WinHttpSetTimeouts(aSession, 5000, 5000, 5000, 15000);

	HINTERNET aConnect = WinHttpConnect(aSession, aHost.c_str(), aPort, 0);
	HINTERNET aRequest = NULL;
	if (aConnect != NULL)
		aRequest = WinHttpOpenRequest(aConnect, L"POST", aPath.c_str(), NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
			aSecure ? WINHTTP_FLAG_SECURE : 0);

	if (aRequest != NULL &&
		WinHttpSendRequest(aRequest, L"Content-Type: text/plain; charset=utf-8\r\n", (DWORD)-1, (LPVOID)theBody.data(), (DWORD)theBody.size(), (DWORD)theBody.size(), 0) &&
		WinHttpReceiveResponse(aRequest, NULL))
	{
		DWORD aStatus = 0, aSize = sizeof(aStatus);
		if (WinHttpQueryHeaders(aRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &aStatus, &aSize, WINHTTP_NO_HEADER_INDEX))
			anOk = aStatus >= 200 && aStatus < 300;
	}

	if (aRequest != NULL) WinHttpCloseHandle(aRequest);
	if (aConnect != NULL) WinHttpCloseHandle(aConnect);
	WinHttpCloseHandle(aSession);
	return anOk;
}

static bool ReadTextFileW(const std::wstring& thePath, std::string* theOut, size_t theMaxSize)
{
	HANDLE aFile = CreateFileW(thePath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (aFile == INVALID_HANDLE_VALUE)
		return false;

	LARGE_INTEGER aSize = { 0 };
	GetFileSizeEx(aFile, &aSize);
	size_t aWant = (size_t)aSize.QuadPart;
	if (aWant > theMaxSize)
		aWant = theMaxSize;
	theOut->resize(aWant);

	DWORD aRead = 0;
	bool anOk = aWant == 0 || (ReadFile(aFile, &(*theOut)[0], (DWORD)aWant, &aRead, NULL) != 0 && aRead <= aWant);
	theOut->resize(anOk ? aRead : 0);
	CloseHandle(aFile);
	return anOk;
}

static std::string TrimTextLine(const std::string& theText)
{
	size_t aStart = theText.find_first_not_of(" \t\r\n");
	if (aStart == std::string::npos)
		return std::string();
	size_t anEnd = theText.find_last_of("\r\n");
	if (anEnd == std::string::npos || anEnd < aStart)
		anEnd = theText.size() - 1;
	return theText.substr(aStart, anEnd - aStart + 1);
}

// 上传上次崩溃留下的 crash_pending.txt(存在才上传; 成功删除, 失败保留等下次启动再试)
static void UploadPendingCrashReport()
{
	wchar_t aDir[MAX_PATH];
	if (!GetExeDirW(aDir, MAX_PATH))
		return;

	wchar_t aPending[MAX_PATH];
	swprintf(aPending, MAX_PATH, L"%s\\crash_pending.txt", aDir);
	if (GetFileAttributesW(aPending) == INVALID_FILE_ATTRIBUTES)
	{
		// 安装版工作目录一般就是游戏目录, 这里再兼容一下从其它工作目录启动的情况
		wcscpy(aPending, L"crash_pending.txt");
		if (GetFileAttributesW(aPending) == INVALID_FILE_ATTRIBUTES)
			return;
	}

	std::string aCrashText;
	if (!ReadTextFileW(aPending, &aCrashText, 1024 * 1024) || aCrashText.empty())
		return;

	// 版本号: 优先读同目录 version.txt
	std::string aVersion = "unknown";
	wchar_t aVerPath[MAX_PATH];
	swprintf(aVerPath, MAX_PATH, L"%s\\version.txt", aDir);
	std::string aVersionText;
	if (ReadTextFileW(aVerPath, &aVersionText, 64))
	{
		std::string aTrimmed = TrimTextLine(aVersionText);
		if (!aTrimmed.empty())
			aVersion = aTrimmed;
	}

	// 上报地址: 同目录 crash_report_url.txt(一行 http://host[:port]/path) 可覆盖默认值
	std::wstring aUrl = kDefaultCrashReportUrl;
	wchar_t aUrlPath[MAX_PATH];
	swprintf(aUrlPath, MAX_PATH, L"%s\\crash_report_url.txt", aDir);
	std::string aUrlText;
	if (ReadTextFileW(aUrlPath, &aUrlText, 512))
	{
		std::string aTrimmed = TrimTextLine(aUrlText);
		if (!aTrimmed.empty())
			aUrl.assign(aTrimmed.begin(), aTrimmed.end());
	}

	// 先改名成 .uploading: 避免同机多开时重复上传同一个崩溃
	wchar_t aUploading[MAX_PATH];
	swprintf(aUploading, MAX_PATH, L"%s.uploading", aPending);
	if (!MoveFileExW(aPending, aUploading, MOVEFILE_REPLACE_EXISTING))
	{
		if (!CopyFileW(aPending, aUploading, FALSE))
			return;
	}

	std::string aBody = "version=" + aVersion + "\r\n";
	aBody += "----crash.txt----\r\n";
	aBody += aCrashText;

	if (!HttpPostText(aUrl.c_str(), aBody))
	{
		// 上传失败: 还原成待上传状态, 下次启动再试
		MoveFileExW(aUploading, aPending, MOVEFILE_REPLACE_EXISTING);
		return;
	}
	DeleteFileW(aUploading);
}

static DWORD WINAPI UpdateThreadProc(LPVOID)
{
	// 整个进程生命周期内只检查一次: LoadingCompleted 在标题界面会被多次调用
	static LONG sUpdateCheckStarted = 0;
	if (InterlockedExchange(&sUpdateCheckStarted, 1) != 0)
		return 0;


	// 先把上次崩溃留下的报告上传(静默, 失败下次启动再试)
	UploadPendingCrashReport();

	wchar_t dir[MAX_PATH];
	if (!GetExeDirW(dir, MAX_PATH))
		return 0;

	// 只有安装目录(存在 version.txt)才做更新检查, 开发目录静默跳过
	wchar_t verPath[MAX_PATH];
	swprintf(verPath, MAX_PATH, L"%s\\version.txt", dir);
	HANDLE vf = CreateFileW(verPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (vf == INVALID_HANDLE_VALUE)
		return 0;
	char vbuf[64] = { 0 };
	DWORD nrd = 0;
	ReadFile(vf, vbuf, 63, &nrd, NULL);
	CloseHandle(vf);
	std::string local(vbuf, strcspn(vbuf, "\r\n"));
	int lm = 0, ln = 0;
	if (local.empty() || sscanf(local.c_str(), "%d.%d", &lm, &ln) != 2)
		return 0;

	std::string remoteRaw;
	if (!HttpFetch(L"cf.a0x7fff.site", L"/pvz/version.txt", NULL, &remoteRaw))
		return 0; // 离线或服务器不可达: 静默继续
	std::string remote = remoteRaw.substr(0, strcspn(remoteRaw.c_str(), "\r\n"));
	int rm = 0, rn = 0;
	if (sscanf(remote.c_str(), "%d.%d", &rm, &rn) != 2)
		return 0;
	if (rm < lm || (rm == lm && rn <= ln))
		return 0; // 已是最新

	// 下载更新包到临时目录
	wchar_t tmp[MAX_PATH];
	GetTempPathW(MAX_PATH, tmp);
	wchar_t zip[MAX_PATH];
	swprintf(zip, MAX_PATH, L"%sPvZ_GOTY-%S.zip", tmp, remote.c_str());
	std::wstring zpath = L"/pvz/PvZ_GOTY-" + std::wstring(remote.begin(), remote.end()) + L".zip";
	if (!HttpFetch(L"cf.a0x7fff.site", zpath.c_str(), zip, NULL))
		return 0;

	wchar_t msg[256];
	swprintf(msg, 256, L"\u53d1\u73b0\u65b0\u7248\u672c v%S\uff08\u5f53\u524d v%S\uff09\uff0c\u662f\u5426\u7acb\u5373\u5b89\u88c5\u5e76\u91cd\u542f\u6e38\u620f\uff1f", remote.c_str(), local.c_str());
	if (MessageBoxW(NULL, msg, L"\u81ea\u52a8\u66f4\u65b0", MB_YESNO | MB_ICONQUESTION | MB_TOPMOST | MB_SETFOREGROUND) != IDYES)
		return 0;

	// 解包到临时目录(用 tar.exe, 系统自带且数字签名, 杀软不拦截)
	wchar_t tmpParent[MAX_PATH];
	GetTempPathW(MAX_PATH, tmpParent);
	swprintf(tmpParent + wcslen(tmpParent), MAX_PATH - wcslen(tmpParent), L"PvZUp_%lu", GetTickCount());
	if (!CreateDirectoryW(tmpParent, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
		return 0;

	wchar_t tarCmd[2048];
	swprintf(tarCmd, 2048, L"\"C:\\Windows\\System32\\tar.exe\" -xf \"%s\" -C \"%s\"", zip, tmpParent);
	STARTUPINFOW si = { sizeof(si) };
	si.dwFlags = STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	PROCESS_INFORMATION pi;
	if (!CreateProcessW(NULL, tarCmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
		return 0;
	WaitForSingleObject(pi.hProcess, 5 * 60 * 1000);
	DWORD tarCode = 1;
	GetExitCodeProcess(pi.hProcess, &tarCode);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	if (tarCode != 0)
	{
		MessageBoxW(NULL, L"\u66f4\u65b0\u5305\u89e3\u538b\u5931\u8d25\uff0c\u8bf7\u7a0d\u540e\u91cd\u8bd5\u3002", L"\u81ea\u52a8\u66f4\u65b0", MB_ICONWARNING | MB_TOPMOST);
		return 0;
	}

	// 交给随包附带的 PvZUpdater.exe: 等待本进程退出后覆盖文件并重启
	wchar_t updater[MAX_PATH], upCmd[2048];
	swprintf(updater, MAX_PATH, L"%s\\PvZUpdater.exe", dir);
	if (GetFileAttributesW(updater) == INVALID_FILE_ATTRIBUTES)
	{
		MessageBoxW(NULL, L"\u7f3a\u5c11 PvZUpdater.exe \uff0c\u65e0\u6cd5\u5b8c\u6210\u66f4\u65b0\u3002", L"\u81ea\u52a8\u66f4\u65b0", MB_ICONWARNING | MB_TOPMOST);
		return 0;
	}
	swprintf(upCmd, 2048, L"\"%s\" \"%s\" \"%s\" %S", updater, dir, tmpParent, remote.c_str());
	STARTUPINFOW si2 = { sizeof(si2) };
	si2.dwFlags = STARTF_USESHOWWINDOW;
	si2.wShowWindow = SW_SHOW;
	PROCESS_INFORMATION pi2;
	if (CreateProcessW(NULL, upCmd, NULL, NULL, FALSE, 0, NULL, dir, &si2, &pi2))
	{
		CloseHandle(pi2.hProcess);
		CloseHandle(pi2.hThread);
		ExitProcess(0);
	}
	MessageBoxW(NULL, L"\u66f4\u65b0\u7a0b\u5e8f\u542f\u52a8\u5931\u8d25\u3002", L"\u81ea\u52a8\u66f4\u65b0", MB_ICONWARNING | MB_TOPMOST);
	return 0;
}

#endif // __ANDROID__

// 启动时只做一次的任务: 拉起修改器 + 起自动更新/崩溃上报线程
// (LoadingCompleted 会被标题界面的点击/按键多次调用, 不能每次都联网)
static LONG sStartupTasksDone = 0;
static void StartupTasksOnce()
{
	if (InterlockedExchange(&sStartupTasksDone, 1) != 0)
		return;

#ifdef __ANDROID__
	// M1: no external toolkit process, no WinHTTP auto-update / crash upload
	// (the helper block above is not compiled on Android).
#else
	TryLaunchToolkit();
	DWORD aTid;
	HANDLE aTh = CreateThread(NULL, 0, UpdateThreadProc, NULL, 0, &aTid);
	if (aTh != NULL)
		CloseHandle(aTh);
#endif
}

void LawnApp::LoadingCompleted()
{

	// 自动拉起修改器 / 自动更新检查: 只在本次启动做一次
	StartupTasksOnce();

	mWidgetManager->RemoveWidget(mTitleScreen);
	SafeDeleteWidget(mTitleScreen);
	mTitleScreen = nullptr;

	mResourceManager->DeleteImage("IMAGE_TITLESCREEN");
	if (IsScreenSaver()) 
	{
		KillBoard();
		mZenGarden->UpdatePlantNeeds();
		PreNewGame(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
	}
	else if (IsParticleEditor())
	{
		KillBoard();
		ShowParticleEditor();
	}
	else
	{
		bool aTestArgsAllowed = false;
#if defined(_DEBUG) || defined(__ANDROID__)
		aTestArgsAllowed = true;
#else
		// Release 默认屏蔽测试参数; 仅在显式设置 PVZ_TEST_ARGS=1 时放行, 供本地调试/压测使用.
		const char* aTestArgsEnv = getenv("PVZ_TEST_ARGS");
		aTestArgsAllowed = aTestArgsEnv != nullptr && aTestArgsEnv[0] == '1';
#endif
		// Android has no command line for `--iz-*`; the release build keeps this
		// test-only shortcut because the args come from
		// files/pvz_args.txt (adb push) or `am start --es pvzargs ...`
		// (see GetCommandLineA in PortableWin32.cpp).  The shortcut only fires
		// when one of the switches is explicitly present.
		// 全新安装(空 userdata, 无档案)时 mPlayerInfo 为空, 走 IZE 快捷入口会在 PreNewGame 里崩溃, 这里退回正常菜单
		if (aTestArgsAllowed && mPlayerInfo != nullptr && (strstr(GetCommandLineA(), "--iz-endless") != nullptr || strstr(GetCommandLineA(), "--iz-full-flowers") != nullptr || strstr(GetCommandLineA(), "--iz-strengthened") != nullptr || strstr(GetCommandLineA(), "--iz-enhanced") != nullptr || strstr(GetCommandLineA(), "--iz-pool-night") != nullptr || strstr(GetCommandLineA(), "--iz-roof-night") != nullptr || strstr(GetCommandLineA(), "--iz-plant-zombies") != nullptr || strstr(GetCommandLineA(), "--iz-grave") != nullptr))
		{
			KillBoard();
			GameMode aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS;
			if (strstr(GetCommandLineA(), "--iz-full-flowers") != nullptr)
				aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_FULL_FLOWERS;
			else if (strstr(GetCommandLineA(), "--iz-enhanced") != nullptr)
				aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED;
			else if (strstr(GetCommandLineA(), "--iz-strengthened") != nullptr)
				aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED;
			else if (strstr(GetCommandLineA(), "--iz-pool-night") != nullptr)
				aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT;
			else if (strstr(GetCommandLineA(), "--iz-roof-night") != nullptr)
				aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT;
			else if (strstr(GetCommandLineA(), "--iz-plant-zombies") != nullptr)
				aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES;
			else if (strstr(GetCommandLineA(), "--iz-grave") != nullptr)
				aMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE;
			// 调试用: 带 --iz-resume 时走真实菜单流程(先尝试读档, 有存档会弹"是否继续"), 方便验证存档/读档
			bool aLookForSavedGame = strstr(GetCommandLineA(), "--iz-resume") != nullptr;
			PreNewGame(aMode, aLookForSavedGame);
			StartPlaying();
			return;
		}
		ShowGameSelector();
	}
}

//0x452D80
void LawnApp::URLOpenFailed(const std::string& theURL)
{
	SexyAppBase::URLOpenFailed(theURL);
	KillDialog(Dialogs::DIALOG_OPENURL_WAIT);
	CopyToClipboard(theURL);

	std::string aString = 
		"Please open the following URL in your browser\n\n" + 
		theURL + 
		"\n\nFor your convenience, this URL has already been copied to your clipboard.";

	DoDialog(Dialogs::DIALOG_OPENURL_WAIT, true, _S("Open Browser"), _S("OK"), StringToSexyStringFast(aString), Dialog::BUTTONS_FOOTER);
}

//0x452EE0
void LawnApp::URLOpenSucceeded(const std::string& theURL)
{
	SexyAppBase::URLOpenSucceeded(theURL);
	KillDialog(Dialogs::DIALOG_OPENURL_WAIT);
}

//0x452F00
bool LawnApp::OpenURL(const std::string& theURL, bool shutdownOnOpen)
{
	DoDialog(
		Dialogs::DIALOG_OPENURL_WAIT, 
		true, 
		_S("Opening Browser"), 
		StringToSexyString(theURL),
		_S(""), 
		Dialog::BUTTONS_NONE
	);

	DrawDirtyStuff();

	return SexyAppBase::OpenURL(theURL, shutdownOnOpen);
}

//0x453040
void LawnApp::ConfirmQuit()
{
	SexyString aBody = TodStringTranslate(_S("[QUIT_MESSAGE]"));
	SexyString aHeader = TodStringTranslate(_S("[QUIT_HEADER]"));
	LawnDialog* aDialog = (LawnDialog*)DoDialog(Dialogs::DIALOG_QUIT, true, aHeader, aBody, _S(""), Dialog::BUTTONS_OK_CANCEL);
	aDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[QUIT_BUTTON]"));
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
}

//0x4531D0
void LawnApp::PreDisplayHook()
{
	SexyApp::PreDisplayHook();
}

void LawnApp::ButtonPress(int theId)
{
}

//0x4531E0
void LawnApp::ButtonDepress(int theId)
{
	if (theId % 10000 >= 2000 && theId % 10000 < 3000)  // 按钮编号 theId ∈ [2000, 3000) 时，表示按下 theId - 2000 编号的对话中的“是”按钮
	{
		switch (theId - 2000)
		{
		case Dialogs::DIALOG_NEW_GAME:
			KillDialog(Dialogs::DIALOG_NEW_GAME);
			ShowGameSelector();
			return;

		case Dialogs::DIALOG_NEWOPTIONS:
			KillNewOptionsDialog();
			return;

		case Dialogs::DIALOG_PREGAME_NAG:
			DoRegister();
			return;

		case Dialogs::DIALOG_LOAD_GAME:
			return;

		case Dialogs::DIALOG_CONFIRM_UPDATE_CHECK:
			KillDialog(Dialogs::DIALOG_CONFIRM_UPDATE_CHECK);
			CheckForUpdates();
			return;

		case Dialogs::DIALOG_QUIT:
			KillDialog(Dialogs::DIALOG_QUIT);
			SendMessage(mHWnd, WM_CLOSE, NULL, NULL);
			return;

		case Dialogs::DIALOG_NAG:
			KillDialog(Dialogs::DIALOG_NAG);
			DoRegister();
			return;

		case Dialogs::DIALOG_INFO:
			KillDialog(Dialogs::DIALOG_INFO);
			return;

		case Dialogs::DIALOG_PAUSED:
			KillDialog(Dialogs::DIALOG_PAUSED);
			return;

		case Dialogs::DIALOG_NO_MORE_MONEY:
			KillDialog(Dialogs::DIALOG_NO_MORE_MONEY);
			mBoard->AddSunMoney(100);
			return;

		case Dialogs::DIALOG_BONUS:
			KillDialog(Dialogs::DIALOG_BONUS);
			return;

		case Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN:
			KillDialog(Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN);
			mBoardResult = BoardResult::BOARDRESULT_QUIT;
			mBoard->TryToSaveGame();
			DoBackToMain();
			return;

		case Dialogs::DIALOG_USERDIALOG:
			FinishUserDialog(true);
			return;

		case Dialogs::DIALOG_CREATEUSER:
			FinishCreateUserDialog(true);
			return;

		case Dialogs::DIALOG_CONFIRMDELETEUSER:
			FinishConfirmDeleteUserDialog(true);
			return;

		case Dialogs::DIALOG_RENAMEUSER:
			FinishRenameUserDialog(true);
			return;

		case Dialogs::DIALOG_CREATEUSERERROR:
		case Dialogs::DIALOG_RENAMEUSERERROR:
			FinishNameError(theId - 2000);
			return;

		case Dialogs::DIALOG_CHEAT:
			FinishCheatDialog(true);
			return;

		case Dialogs::DIALOG_RESTARTCONFIRM:
			FinishRestartConfirmDialog();
			return;

		case Dialogs::DIALOG_TIMESUP:
			FinishTimesUpDialog();
			return;

		case 20008:
			KillDialog(20008);
			KillDialog(Dialogs::DIALOG_CHECKING_UPDATES);
			return;

		case Dialogs::DIALOG_CONFIRM_RIP_MODE:
			KillDialog(Dialogs::DIALOG_CONFIRM_RIP_MODE);
			mRIPMode = true;
			mPlayerInfo->mDidRIPMode = true;
			return;
		
		case Dialogs::DIALOG_UNLOCK:
		{
			KillDialog(Dialogs::DIALOG_UNLOCK);
			if (mPlayerInfo)
			{
				mPlayerInfo->SetLevel(1);
				mPlayerInfo->mFinishedAdventure = 2;
				mPlayerInfo->AddCoins(50000);
				mPlayerInfo->mHasUsedCheatKeys = true;
				mPlayerInfo->mHasUnlockedMinigames = true;
				mPlayerInfo->mHasUnlockedPuzzleMode = true;
				mPlayerInfo->mHasUnlockedSurvivalMode = true;

				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FERTILIZER] = PURCHASE_COUNT_OFFSET + 5;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY] = PURCHASE_COUNT_OFFSET + 5;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE] = PURCHASE_COUNT_OFFSET + 5;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] = PURCHASE_COUNT_OFFSET + 5;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_GATLINGPEA] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_CATTAIL] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_WINTERMELON] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_SPIKEROCK] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_COBCANNON] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_IMITATER] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 4;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PHONOGRAPH] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_GARDENING_GLOVE] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_MUSHROOM_GARDEN] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_WHEEL_BARROW] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_AQUARIUM_GARDEN] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_OF_WISDOM] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FIRSTAID] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_GOLD_WATERINGCAN] = 1;
				mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_STINKY_THE_SNAIL] = 1;

				if (mGameSelector) mGameSelector->SyncProfile(true);

				EraseFile(GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mPlayerInfo->mId));
			}
			return;
		}

		//case Dialogs::DIALOG_MORESETTINGS:
		//{
		//	MoreSettingsDialog* aDialog = (MoreSettingsDialog*)GetDialog(Dialogs::DIALOG_MORESETTINGS);
		//	if (aDialog)
		//	{
		//		mWindowCursor = !aAdvanceDialog->mCustomCursor->IsChecked();
		//		RegistryWriteBoolean("WindowCursor", mWindowCursor);
		//		EnforceCursor();
		//		bool prevFPS = mFPSToggled;
		//		mFPSToggled = aAdvanceDialog->mFPSToggle->IsChecked();
		//		RegistryWriteBoolean("FPSToggled", mFPSToggled);
		//		mShowFPS = mFPSToggled;
		//		if (prevFPS != mShowFPS && mShowFPS)
		//		{
		//			mShowFPSMode = 0;
		//			Sexy::gFPSTimer.Start();
		//			Sexy::gFrameCount = 0;
		//			Sexy::gFPSDisplay = 0;
		//			Sexy::gForceDisplay = true;
		//		}
		//		mNoAutoPause = !aAdvanceDialog->mAutoPause->IsChecked();
		//		RegistryWriteBoolean("NoAutoPause", mNoAutoPause);
		//		mShowKeybindHint = aAdvanceDialog->mKeybindHint->IsChecked();
		//		RegistryWriteBoolean("ShowKeybindHint", mShowKeybindHint);
		//		mOptimizedGameplay = aAdvanceDialog->mOptimizedGameplay->IsChecked();
		//		RegistryWriteBoolean("OptimizeGameplay", mOptimizedGameplay);
		//		mClearerSeedCost = aAdvanceDialog->mClearerSeedCost->IsChecked();
		//		RegistryWriteBoolean("ClearerSeedCost", mClearerSeedCost);
		//		mNoTooltip = !aAdvanceDialog->mShowToolTip->IsChecked();
		//		RegistryWriteBoolean("NoTooltip", mNoTooltip);
		//		mNumericRecharge = aAdvanceDialog->mNumericRecharge->IsChecked();
		//		RegistryWriteBoolean("NumericRecharge", mNumericRecharge);
		//		bool prevWide = mWideToggled;
		//		mWideToggled = aAdvanceDialog->mWideScreen->IsChecked();
		//		RegistryWriteBoolean("WideToggled", mWideToggled);
		//		mNoWarnings = !aAdvanceDialog->mShowWarnings->IsChecked();
		//		RegistryWriteBoolean("NoWarnings", mNoWarnings);

		//		bool want3D = aAdvanceDialog->mHardwareAcceleration->IsChecked();
		//		SwitchScreenMode(mIsWindowed, want3D, false);

		//	/*	if (prevWide != mWideToggled) {
		//			SwitchScreenMode(mIsWindowed, mDDInterface->mIs3D, !mPlayerInfo->mHardmodeIsOff, !mPlayerInfo->mIsNotCoop, true);
		//			if (gLawnApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mBoard->mCutScene) mBoard->mCutScene->RehupScreen();
		//		}*/

		//		KillDialog(Dialogs::DIALOG_MORESETTINGS);
		//		ClearUpdateBacklog();
		//	}
		//	return;
		//}

		default:
			KillDialog(theId - 2000);
			return;
		}
	}

	if (theId % 10000 >= 3000 && theId < 4000)  // 按钮编号 theId ∈ [3000, 4000) 时，表示按下 theId - 3000 编号的对话中的“否”按钮
	{
		switch (theId - 3000)
		{
		case Dialogs::DIALOG_PREGAME_NAG:
			KillDialog(Dialogs::DIALOG_PREGAME_NAG);
			Shutdown();
			return;

		case Dialogs::DIALOG_LOAD_GAME:
			KillDialog(Dialogs::DIALOG_LOAD_GAME);
			return;

		case Dialogs::DIALOG_USERDIALOG:
			FinishUserDialog(false);
			return;

		case Dialogs::DIALOG_CREATEUSER:
			FinishCreateUserDialog(false);
			return;

		case Dialogs::DIALOG_CONFIRMDELETEUSER:
			FinishConfirmDeleteUserDialog(false);
			return;

		case Dialogs::DIALOG_RENAMEUSER:
			FinishRenameUserDialog(false);
			return;

		case Dialogs::DIALOG_CHEAT:
			FinishCheatDialog(false);
			return;

		case Dialogs::DIALOG_TIMESUP:
			FinishTimesUpDialog();
			return;

		case 10008:
			KillDialog(10008);
			KillDialog(Dialogs::DIALOG_CHECKING_UPDATES);
			return;

		default:
			KillDialog(theId - 3000);
			return;
		}
	}
}

void LawnApp::CenterDialog(Dialog* theDialog, int theWidth, int theHeight)
{
	theDialog->Resize((gLawnApp->mWidth - theWidth) / 2, (gLawnApp->mHeight - theHeight) / 2, theWidth, theHeight);
}

//0x453630
void LawnApp::PlayFoley(FoleyType theFoleyType)
{
	if (!mMuteSoundsForCutscene)
	{
		mSoundSystem->PlayFoley(theFoleyType);
	}
}

//0x453650
void LawnApp::PlayFoleyPitch(FoleyType theFoleyType, float thePitch)
{
	if (!mMuteSoundsForCutscene)
	{
		mSoundSystem->PlayFoleyPitch(theFoleyType, thePitch);
	}
}

//0x453670
SexyString LawnApp::GetStageString(int theLevel)
{
	int aArea = ClampInt((abs(theLevel) - 1) / LEVELS_PER_AREA + 1, 1, ADVENTURE_AREAS + 1);
	int aSub = abs(theLevel) - (aArea - 1) * LEVELS_PER_AREA;
	SexyString aFormat;
	if (theLevel < 0) aFormat = StrFormat(_S(" -%d-%d"), aArea, aSub);
	else aFormat = StrFormat(_S(" %d-%d"), aArea, aSub);
	return aFormat;
} 

bool LawnApp::IsAdventureMode()
{
	return mGameMode == GameMode::GAMEMODE_ADVENTURE;
}

//0x4536D0
bool LawnApp::IsSurvivalMode()
{
	return mGameMode >= GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1 && mGameMode <= GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5 || mGameMode >= GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_6 && mGameMode <= GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_HIGHGROUND;
}

//0x4536F0
bool LawnApp::IsPuzzleMode()
{
	return
		(mGameMode >= GameMode::GAMEMODE_SCARY_POTTER_1 && mGameMode <= GameMode::GAMEMODE_SCARY_POTTER_ENDLESS) ||
		(mGameMode >= GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1 && mGameMode <= GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS) ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_FULL_FLOWERS || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE;
}

//0x453710
bool LawnApp::IsChallengeMode()
{
	return !IsAdventureMode() && !IsPuzzleMode() && !IsSurvivalMode();
}

bool LawnApp::IsSurvivalNormal(GameMode theGameMode)
{
	int aLevel = theGameMode - GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
	int aLimboLevel = theGameMode - GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_6;
	return aLevel >= 0 && aLevel <= 4 || aLimboLevel >= 0 && aLimboLevel <= 1;
}

bool LawnApp::IsSurvivalHard(GameMode theGameMode)
{
	int aLevel = theGameMode - GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1;
	int aLimboLevel = theGameMode - GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_6;
	return aLevel >= 0 && aLevel <= 4 || aLimboLevel >= 0 && aLimboLevel <= 1;
}

bool LawnApp::IsSurvivalEndless(GameMode theGameMode)
{
	int aLevel = theGameMode - GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1;
	int aLimboLevel = theGameMode - GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_6;
	return aLevel >= 0 && aLevel <= 4 || aLimboLevel >= 0 && aLimboLevel <= 1;
}

bool LawnApp::IsEndlessScaryPotter(GameMode theGameMode)
{
	return theGameMode == GameMode::GAMEMODE_SCARY_POTTER_ENDLESS;
}

bool LawnApp::IsEndlessIZombie(GameMode theGameMode)
{
	return theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS ||
		theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_FULL_FLOWERS || theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
		theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED || theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
		theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT || theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES ||
		theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE;
}

//0x453740
bool LawnApp::IsContinuousChallenge()
{
	return 
		IsArtChallenge() || 
		IsSlotMachineLevel() || 
		IsFinalBossLevel() || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || 
		mGameMode == GameMode::GAMEMODE_UPSELL || 
		mGameMode == GameMode::GAMEMODE_INTRO || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST
#ifdef _DS_MINIGAMES
		|| mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIE_TRAP 
#endif
		;
}

bool LawnApp::IsArtChallenge()
{
	if (mBoard == nullptr)
		return false;

	return 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_SEEING_STARS;
}

//0x4537B0
bool LawnApp::IsSquirrelLevel()
{
	return mBoard && mGameMode == GameMode::GAMEMODE_CHALLENGE_SQUIRREL;
}

//0x4537D0
bool LawnApp::IsIZombieLevel()
{
	if (mBoard == nullptr)
		return false;

	return
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_FULL_FLOWERS || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE;
}

bool LawnApp::IsCustomIZombieLevel()
{
	return mBoard != nullptr && (
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_FULL_FLOWERS ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE);
}

//0x453820
bool LawnApp::IsShovelLevel()
{
	return mBoard && mGameMode == GameMode::GAMEMODE_CHALLENGE_SHOVEL;
}

//0x453840
bool LawnApp::IsWallnutBowlingLevel()
{
	if (mBoard == nullptr)
		return false;

	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING || mGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2)
		return true;

	return IsAdventureMode() && mPlayerInfo->mLevel == 5;
}

//0x453870
bool LawnApp::IsSlotMachineLevel()
{
	return (mBoard && mGameMode == GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE);
}

//0x453890
bool LawnApp::IsWhackAZombieLevel()
{
	if (mBoard == nullptr)
		return false;

	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE)
		return true;

	return IsAdventureMode() && mPlayerInfo->mLevel == 15;
}

//0x4538C0
bool LawnApp::IsLittleTroubleLevel()
{
	if (mBoard == nullptr)
		return false;

	return mGameMode == GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE || (mGameMode == GameMode::GAMEMODE_ADVENTURE && mPlayerInfo->mLevel == 25);
}

//0x4538F0
bool LawnApp::IsScaryPotterLevel()
{
	if (mGameMode >= GameMode::GAMEMODE_SCARY_POTTER_1 && mGameMode <= GameMode::GAMEMODE_SCARY_POTTER_ENDLESS)
		return true;

#ifdef _MOBILE_MINIGAMES
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_VASEBREAKER)
		return true;
#endif

	if (mBoard == nullptr)
		return false;

	return IsAdventureMode() && mPlayerInfo->mLevel == 35;
}

//0x453920
bool LawnApp::IsStormyNightLevel()
{
	if (mBoard == nullptr)
		return false;

	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT)
		return true;

	return IsAdventureMode() && mPlayerInfo->mLevel == 40;
}

//0x453950
bool LawnApp::IsBungeeBlitzLevel()
{
	if (mBoard == nullptr)
		return false;

	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ)
		return true;

	return IsAdventureMode() && mPlayerInfo->mLevel == 45;
}

//0x453980
bool LawnApp::IsMiniBossLevel()
{
	if (mBoard == nullptr)
		return false;

	return
		(IsAdventureMode() && mPlayerInfo->mLevel == 10) ||
		(IsAdventureMode() && mPlayerInfo->mLevel == 20) ||
		(IsAdventureMode() && mPlayerInfo->mLevel == 30) ||
		(IsAdventureMode() && mPlayerInfo->mLevel == 40);
}

//0x4539D0
bool LawnApp::IsFinalBossLevel()
{
	if (mBoard == nullptr)
		return false;

	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS)
		return true;

	return IsAdventureMode() && mPlayerInfo->mLevel == 50;
}

//0x453A00
bool LawnApp::IsChallengeWithoutSeedBank()
{
	return 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS || 
		mGameMode == GameMode::GAMEMODE_UPSELL || 
		mGameMode == GameMode::GAMEMODE_INTRO || 
		IsWhackAZombieLevel() || 
		IsSquirrelLevel() || 
		IsScaryPotterLevel() || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || 
		mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM 
#ifdef _MOBILE_MINIGAMES
		|| mGameMode == GameMode::GAMEMODE_CHALLENGE_BUTTERED_POPCORN
#endif
#ifdef _DS_MINIGAMES
		|| mGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE
		|| mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIE_TRAP 
#endif
		;
}

bool LawnApp::IsNight()
{
	if (IsIceDemo() || mPlayerInfo == nullptr /*&& mBoard == nullptr*/)
		return false;

	if (mBoard)
		return (mBoard->mLevel >= 11 && mBoard->mLevel <= 20) || (mBoard->mLevel >= 31 && mBoard->mLevel <= 40) || mBoard->mLevel == 50;

	return (mPlayerInfo->mLevel >= 11 && mPlayerInfo->mLevel <= 20) || (mPlayerInfo->mLevel >= 31 && mPlayerInfo->mLevel <= 40) || mPlayerInfo->mLevel == 50;
}

int LawnApp::GetCurrentChallengeIndex()
{
	return (int)mGameMode - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
}

ChallengeDefinition& LawnApp::GetCurrentChallengeDef()
{
	return GetChallengeDefinition(GetCurrentChallengeIndex());
}

PottedPlant* LawnApp::GetPottedPlantByIndex(int thePottedPlantIndex)
{
	TOD_ASSERT(thePottedPlantIndex >= 0 && thePottedPlantIndex < mPlayerInfo->mNumPottedPlants);
	return &mPlayerInfo->mPottedPlant[thePottedPlantIndex];
}

//0x453A50
bool LawnApp::UpdateApp()
{
	if (mCloseRequest)
	{
		Shutdown();
		return false;
	}

	//if (mLoadingThreadCompleted)
	//{
	//	LoadingThreadCompleted();
	//}

	bool updated = SexyAppBase::UpdateApp();

	//if (mLoadingThreadCompleted && !mExitToTop)
	//{
	//	CheckForUpdates();
	//}

	return updated;
}

//0x453A70
void LawnApp::CloseRequestAsync()
{
	mDeferredMessages.clear();
	mExitToTop = true;
	mCloseRequest = true;
}

//0x453A90
SeedType LawnApp::GetAwardSeedForLevel(int theLevel)
{
	int aArea = (theLevel - 1) / LEVELS_PER_AREA + 1;
	int aSub = (theLevel - 1) % LEVELS_PER_AREA + 1;
	int aSeedsHasGot = (aArea - 1) * 8 + aSub;  // 一般来说，每大关可以获得 8 种植物，每小关可以获得 1 种植物
	if (aSub >= 10)
	{
		aSeedsHasGot -= 2;  // 到达第 10 小关时，本大关中有 2 小关的奖励不是新植物
	}
	else if (aSub >= 5)
	{
		aSeedsHasGot -= 1;  // 到达第 5 小关时，本大关中有 1 小关的奖励不是新植物
	}
	if (aSeedsHasGot > 40)
	{
		aSeedsHasGot = 40;
	}
	
	return (SeedType)aSeedsHasGot;
}

//0x453AC0
int LawnApp::GetSeedsAvailable()
{
	int aLevel = mBoard && mBoard->mIsReplay && mPlayerLevelRef > 4 ? mPlayerLevelRef : mPlayerInfo->GetLevel();
	int maxPlants = 49;

	if (HasFinishedAdventure() || aLevel > 50 && mPlayerInfo && mPlayerInfo->mHasUsedCheatKeys)
	{
		if (mTodCheatKeys || mDebugKeysEnabled || mPlayerInfo && mPlayerInfo->mHasUsedCheatKeys) maxPlants += NUM_SEEDS_IN_CHOOSER - SEED_IMITATER - 1;
		return maxPlants;
	}

	SeedType aSeedTypeMax = GetAwardSeedForLevel(aLevel);
	return min(maxPlants, aSeedTypeMax); 
}

//0x453B20
bool LawnApp::HasSeedType(SeedType theSeedType)
{
	if (IsTrialStageLocked() && theSeedType >= SeedType::SEED_JALAPENO)
		return false;

	/*  优化
	if (theSeedType >= SeedType::SEED_TWINSUNFLOWER && theSeedType <= SeedType::SEED_IMITATER)
		return mPlayerInfo->mPurchases[theSeedType - SeedType::SEED_GATLINGPEA];
	*/

	if (theSeedType == SeedType::SEED_GATLINGPEA)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_GATLINGPEA] > 0;
	}

	if (theSeedType == SeedType::SEED_TWINSUNFLOWER)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER] > 0;
	}
	if (theSeedType == SeedType::SEED_GLOOMSHROOM)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM] > 0;
	}
	if (theSeedType == SeedType::SEED_CATTAIL)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_CATTAIL] > 0;
	}
	if (theSeedType == SeedType::SEED_WINTERMELON)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_WINTERMELON] > 0;
	}
	if (theSeedType == SeedType::SEED_GOLD_MAGNET)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET] > 0;
	}
	if (theSeedType == SeedType::SEED_SPIKEROCK)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_SPIKEROCK] > 0;
	}
	if (theSeedType == SeedType::SEED_COBCANNON)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_COBCANNON] > 0;
	}
	if (theSeedType == SeedType::SEED_IMITATER)
	{
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_IMITATER] > 0;
	}

	return theSeedType < GetSeedsAvailable();
}

bool LawnApp::SeedTypeAvailable(SeedType theSeedType)
{
	return HasSeedType(theSeedType);
}

// 崩溃日志附加信息: 记录模式/场景/关卡/回合数/植物僵尸数量, 便于定位偶发崩溃
std::string LawnApp::GetGameSEHInfo()
{
	std::string aInfo = SexyApp::GetGameSEHInfo();
	char aBuf[256];
	int aLevel = mBoard != nullptr ? mBoard->mLevel : -1;
	int aRounds = (mBoard != nullptr && mBoard->mChallenge != nullptr) ? mBoard->mChallenge->mSurvivalStage : -1;
	int aPlants = mBoard != nullptr ? mBoard->mPlants.mSize : -1;
	int aZombies = mBoard != nullptr ? mBoard->mZombies.mSize : -1;
	sexysprintf(aBuf, _S("GameMode: %d  Scene: %d  Level: %d  Rounds: %d  Plants: %d  Zombies: %d\r\n"),
		(int)mGameMode, (int)mGameScene, aLevel, aRounds, aPlants, aZombies);
	aInfo += aBuf;
	return aInfo;
}
//0x453C30
Reanimation* LawnApp::AddReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType)
{
	if (mEffectSystem == nullptr || mEffectSystem->mReanimationHolder == nullptr)
		return nullptr;
	return mEffectSystem->mReanimationHolder->AllocReanimation(theX, theY, theRenderOrder, theReanimationType);
}

//0x453C80
TodParticleSystem* LawnApp::AddTodParticle(float theX, float theY, int theRenderOrder, ParticleEffect theEffect)
{
	if (mEffectSystem == nullptr || mEffectSystem->mParticleHolder == nullptr)
		return nullptr;
	return mEffectSystem->mParticleHolder->AllocParticleSystem(theX, theY, theRenderOrder, theEffect);
}

ParticleSystemID LawnApp::ParticleGetID(TodParticleSystem* theParticle)
{
	return (ParticleSystemID)mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGetID(theParticle);
}

ReanimationID LawnApp::ReanimationGetID(Reanimation* theReanimation)
{
	return (ReanimationID)mEffectSystem->mReanimationHolder->mReanimations.DataArrayGetID(theReanimation);
}

TodParticleSystem* LawnApp::ParticleGet(ParticleSystemID theParticleID)
{
	return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGet((unsigned int)theParticleID);
}

TodParticleSystem* LawnApp::ParticleTryToGet(ParticleSystemID theParticleID)
{
	if (mEffectSystem == nullptr || mEffectSystem->mParticleHolder == nullptr)
		return nullptr;
	return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet((unsigned int)theParticleID);
}

Reanimation* LawnApp::ReanimationGet(ReanimationID theReanimationID)
{
	if (mEffectSystem == nullptr || mEffectSystem->mReanimationHolder == nullptr)
		return nullptr;
	return mEffectSystem->mReanimationHolder->mReanimations.DataArrayGet((unsigned int)theReanimationID);
}

//0x453CB0
Reanimation* LawnApp::ReanimationTryToGet(ReanimationID theReanimationID)
{
	// 防崩溃: 关卡切换/关闭时 EffectSystem 可能已被释放, 此时访问会空指针崩溃
	if (mEffectSystem == nullptr || mEffectSystem->mReanimationHolder == nullptr)
		return nullptr;
	return mEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet((unsigned int)theReanimationID);
}

//0x453CF0
void LawnApp::RemoveReanimation(ReanimationID theReanimationID)
{
	Reanimation* aReanim = ReanimationTryToGet(theReanimationID);
	if (aReanim)
	{
		aReanim->ReanimationDie();
	}
}

void LawnApp::RemoveParticle(ParticleSystemID theParticleID)
{
	TodParticleSystem* aParticle = ParticleTryToGet(theParticleID);
	if (aParticle)
	{
		aParticle->ParticleSystemDie();
	}
}

//0x453D20
bool LawnApp::AdvanceCrazyDaveText()
{
	std::string aMessageName = StrFormat("[CRAZY_DAVE_%d]", mCrazyDaveMessageIndex + 1).c_str();
	if (!TodStringListExists(aMessageName))
	{
		return false;
	}

	CrazyDaveTalkIndex(mCrazyDaveMessageIndex + 1);
	return true;
}

//0x453DC0
SexyString LawnApp::GetCrazyDaveText(int theMessageIndex)
{
	SexyString aMessage = StrFormat(_S("[CRAZY_DAVE_%d]"), theMessageIndex);
	aMessage = TodReplaceString(aMessage, _S("{PLAYER_NAME}"), mPlayerInfo->mName);
	aMessage = TodReplaceString(aMessage, _S("{MONEY}"), GetMoneyString(mPlayerInfo->mCoins));
	int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);
	aMessage = TodReplaceString(aMessage, _S("{UPGRADE_COST}"), GetMoneyString(aCost));
	return aMessage;
}

//0x454070
bool LawnApp::CanShowAlmanac()
{
	if (IsIceDemo())
		return false;

	if (mPlayerInfo == nullptr)
		return false;

	return HasFinishedAdventure() || mPlayerInfo->mLevel >= 15;
}

//0x454090
bool LawnApp::CanShowStore()
{
	if (IsIceDemo())
		return false;

	if (mPlayerInfo == nullptr)
		return false;

	return HasFinishedAdventure() || mPlayerInfo->mHasSeenUpsell || mPlayerInfo->mLevel >= 25;
}

//0x4540C0
bool LawnApp::CanShowZenGarden()
{
	if (mPlayerInfo == nullptr)
		return false;

	if (IsTrialStageLocked())
		return false;

	return HasFinishedAdventure() || mPlayerInfo->mLevel >= 45;
}

bool LawnApp::CanSpawnYetis()
{
	const ZombieDefinition& aZombieDef = GetZombieDefinition(ZombieType::ZOMBIE_YETI);
	return HasFinishedAdventure() && (mPlayerInfo->mFinishedAdventure >= 2 || mPlayerInfo->mLevel >= aZombieDef.mStartingLevel);
}

//0x454120
bool LawnApp::HasBeatenChallenge(GameMode theGameMode)
{
	if (mPlayerInfo == nullptr)
		return false;

	int aChallengeIndex = theGameMode - GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
	TOD_ASSERT(aChallengeIndex >= 0 && aChallengeIndex < NUM_CHALLENGE_MODES);
	if (IsSurvivalNormal(theGameMode))
	{
		return mPlayerInfo->mChallengeRecords[aChallengeIndex] >= SURVIVAL_NORMAL_FLAGS;
	}
	if (IsSurvivalHard(theGameMode))
	{
		return mPlayerInfo->mChallengeRecords[aChallengeIndex] >= SURVIVAL_HARD_FLAGS;
	}
	if (IsSurvivalEndless(theGameMode) || IsEndlessScaryPotter(theGameMode) || IsEndlessIZombie(theGameMode) || IsLastStandEndless(theGameMode))
	{
		return false;
	}

	if (mGameMode == GameMode::GAMEMODE_UPSELL && theGameMode > GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE) {
		return false;
	}
	return mPlayerInfo->mChallengeRecords[aChallengeIndex] > 0;
}

//0x454170
bool LawnApp::HasFinishedAdventure()
{
	return mPlayerInfo && mPlayerInfo->mFinishedAdventure > 0;
}

//0x454190
bool LawnApp::IsFirstTimeAdventureMode()
{
	return IsAdventureMode() && !HasFinishedAdventure();
}

//0x4541B0
void LawnApp::CrazyDaveEnter()
{
	TOD_ASSERT(mCrazyDaveState == CRAZY_DAVE_OFF);
	TOD_ASSERT(!ReanimationTryToGet(mCrazyDaveReanimID));

	Reanimation* aCrazyDaveReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CRAZY_DAVE);
	aCrazyDaveReanim->mIsAttachment = true;
	aCrazyDaveReanim->SetBasePoseFromAnim("anim_idle_handing");
	mCrazyDaveReanimID = ReanimationGetID(aCrazyDaveReanim);
	aCrazyDaveReanim->PlayReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);

	mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_ENTERING;
	mCrazyDaveMessageIndex = -1;
	mCrazyDaveMessageText.clear();
	mCrazyDaveBlinkCounter = RandRangeInt(400, 800);

	if (mGameScene == GameScenes::SCENE_LEVEL_INTRO && IsStormyNightLevel())
	{
		aCrazyDaveReanim->mColorOverride = Color(64, 64, 64);
	}
}

//0x4542F0
void LawnApp::CrazyDaveDie()
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim)
	{
		aCrazyDaveReanim->ReanimationDie();

		mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_OFF;
		mCrazyDaveReanimID = ReanimationID::REANIMATIONID_NULL;
		mCrazyDaveMessageIndex = -1;
		mCrazyDaveMessageText.clear();

		CrazyDaveStopSound();
	}
}

//0x454350
void LawnApp::CrazyDaveLeave()
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim)
	{
		if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING)
		{
			CrazyDaveDoneHanding();
		}

		aCrazyDaveReanim->PlayReanim("anim_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
		aCrazyDaveReanim->SetImageOverride("Dave_mouths", nullptr);

		mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_LEAVING;
		mCrazyDaveMessageIndex = -1;
		mCrazyDaveMessageText.clear();

		CrazyDaveStopSound();
	}
}

//0x454430
void LawnApp::CrazyDaveTalkIndex(int theMessageIndex)
{
	mCrazyDaveMessageIndex = theMessageIndex;
	SexyString aMessageText = GetCrazyDaveText(theMessageIndex);
	CrazyDaveTalkMessage(aMessageText);
}

//0x4544A0
void LawnApp::CrazyDaveDoneHanding()
{
	Reanimation* aCrazyDaveReanim = ReanimationGet(mCrazyDaveReanimID);
	ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
	AttachmentDie(aHandTrackInstance->mAttachmentID);

	TodTrace("DoneHanding");
}

//0x454520
void LawnApp::CrazyDaveStopSound()
{
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_SHORT);
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_EXTRA_LONG);
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_CRAZY);
}

//0x454570
void LawnApp::CrazyDaveTalkMessage(const SexyString& theMessage)
{
	Reanimation* aCrazyDaveReanim = ReanimationGet(mCrazyDaveReanimID);

	bool doHanding = false;
	if (theMessage.find(_S("{HANDING}")) != SexyString::npos)
	{
		doHanding = true;
	}
	if ((mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING) && !doHanding)
	{
		CrazyDaveDoneHanding();
	}

	bool doSound = true;
	if (theMessage.find(_S("{NO_SOUND}")) != SexyString::npos)
	{
		doSound = false;
	}
	else
	{
		CrazyDaveStopSound();
	}

	int aWordsCount = 0;
	bool isControlWord = false;
	for (int i = 0; i < theMessage.size(); i++)
	{
		if (theMessage[i] == _S('{'))
		{
			isControlWord = true;
		}
		else if (theMessage[i] == _S('}'))
		{
			isControlWord = false;
		}
		else if (!isControlWord)
		{
			aWordsCount++;
		}
	}

	aCrazyDaveReanim->SetImageOverride("Dave_mouths", nullptr);

	if (mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_TALKING || doSound)
	{
		if (doHanding)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			if (doSound)
			{
				if (theMessage.find(_S("{SHORT_SOUND}")) != SexyString::npos)
				{
					PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_SHORT);
				}
				else if (theMessage.find(_S("{SCREAM}")) != SexyString::npos)
				{
					PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_SCREAM);
				}
				else
				{
					PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
				}
			}
			
			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHAKE}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_crazy", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_CRAZY);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
		}
		else if (theMessage.find(_S("{SCREAM}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_smalltalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_SCREAM);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
		}
		else if (theMessage.find(_S("{SCREAM2}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_mediumtalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_SCREAM_2);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_WALLNUT}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aWallnutReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_WALLNUT);
			aWallnutReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
			TodTrace("Handed");

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachEffect* aAttachEffect = AttachReanim(aHandTrackInstance->mAttachmentID, aWallnutReanim, 100.0f, 393.0f);
			aAttachEffect->mOffset.m00 = 1.2f;
			aAttachEffect->mOffset.m11 = 1.2f;

			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_SCREAM_2);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_HAMMER}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aHammerReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_HAMMER);
			aHammerReanim->PlayReanim("anim_whack_zombie", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aHammerReanim->mAnimTime = 1.0f;

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachEffect* aAttachEffect = AttachReanim(aHandTrackInstance->mAttachmentID, aHammerReanim, 62.0f, 445.0f);
			aAttachEffect->mOffset.m00 = 1.5f;
			aAttachEffect->mOffset.m11 = 1.5f;

			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_FERTILIZER}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aFertilizerReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZENGARDEN_FERTILIZER);
			aFertilizerReanim->PlayReanim("bag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aFertilizerReanim->mAnimRate = 0.0f;

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachReanim(aHandTrackInstance->mAttachmentID, aFertilizerReanim, 102.0f, 412.0f);
			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_TREE_FOOD}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aTreeFoodReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TREEOFWISDOM_TREEFOOD);
			aTreeFoodReanim->PlayReanim("bag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aTreeFoodReanim->mAnimRate = 0.0f;

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachReanim(aHandTrackInstance->mAttachmentID, aTreeFoodReanim, 102.0f, 412.0f);
			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_MONEYBAG}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aMoneyBagReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZENGARDEN_FERTILIZER);
			aMoneyBagReanim->PlayReanim("bag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aMoneyBagReanim->mAnimRate = 0.0f;
			aMoneyBagReanim->SetImageOverride("bag", IMAGE_MONEYBAG);

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachReanim(aHandTrackInstance->mAttachmentID, aMoneyBagReanim, 90.0f, 405.0f);
			aCrazyDaveReanim->Update();
			/*
			v16 = Reanimation::GetTrackInstanceByName(v3, "Dave_handinghand");
			theAnimRate = 405.0;
			v17 = 90.0;
			*/
			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else
		{
			if (aWordsCount < 23)
			{
				aCrazyDaveReanim->PlayReanim("anim_smalltalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

				if (doSound)
				{
					PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_SHORT);
				}

				mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
			}
			else if (aWordsCount < 52)
			{
				aCrazyDaveReanim->PlayReanim("anim_mediumtalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

				if (doSound)
				{
					PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
				}

				mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
			}
			else
			{
				aCrazyDaveReanim->PlayReanim("anim_blahblah", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

				if (doSound)
				{
					PlayFoley(FoleyType::FOLEY_CRAZY_DAVE_EXTRA_LONG);
				}

				mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
			}
		}
	}

	mCrazyDaveMessageText = theMessage;
}

//0x454ED0
void LawnApp::CrazyDaveStopTalking()
{
	bool aDoneHanding = true;
	if (mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		aDoneHanding = false;
	}
	if (aDoneHanding && mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING)
	{
		CrazyDaveDoneHanding();
	}

	Reanimation* aCrazyDaveReanim = ReanimationGet(mCrazyDaveReanimID);
	aCrazyDaveReanim->SetImageOverride("Dave_mouths", nullptr);
	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING && !aDoneHanding)
	{
		aCrazyDaveReanim->PlayReanim("anim_idle_handing", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
		mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_IDLING;
	}
	else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING)
	{
		aCrazyDaveReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
		mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_IDLING;
	}

	mCrazyDaveMessageIndex = -1;
	mCrazyDaveMessageText.clear();
	CrazyDaveStopSound();
}

//0x455040
void LawnApp::UpdateCrazyDave()
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim == nullptr)
		return;

	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_ENTERING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING)
	{
		if (aCrazyDaveReanim->mLoopCount > 0)
		{
			aCrazyDaveReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_IDLING;
		}
	}
	else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING)
	{
		if (aCrazyDaveReanim->mLoopCount > 0)
		{
			aCrazyDaveReanim->PlayReanim("anim_idle_handing", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_IDLING;
		}
	}
	else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_LEAVING && aCrazyDaveReanim->mLoopCount > 0)
	{
		CrazyDaveDie();
	}

	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_IDLING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING)
	{
		if (mCrazyDaveMessageText.find(_S("{MOUTH_BIG_SMILE}")) != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH1);
		}
		else if (mCrazyDaveMessageText.find(_S("{MOUTH_SMALL_SMILE}")) != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH5);
		}
		else if (mCrazyDaveMessageText.find(_S("{MOUTH_BIG_OH}")) != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH4);
		}
		else if (mCrazyDaveMessageText.find(_S("{MOUTH_SMALL_OH}")) != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH6);
		}
	}

	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_IDLING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING || 
		mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING)
	{
		mCrazyDaveBlinkCounter--;
		if (mCrazyDaveBlinkCounter <= 0)
		{
			mCrazyDaveBlinkCounter = RandRangeInt(400, 800);
			Reanimation* aBlinkReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CRAZY_DAVE);
			aBlinkReanim->SetFramesForLayer("anim_blink");
			aBlinkReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD;
			aBlinkReanim->mAnimRate = 15.0f;
			aBlinkReanim->AttachToAnotherReanimation(aCrazyDaveReanim, "Dave_head");
			aBlinkReanim->mColorOverride = aCrazyDaveReanim->mColorOverride;
			aCrazyDaveReanim->AssignRenderGroupToTrack("Dave_eye", RENDER_GROUP_HIDDEN);
			mCrazyDaveBlinkReanimID = ReanimationGetID(aBlinkReanim);
		}
	}

	Reanimation* aBlinkReanim = ReanimationTryToGet(mCrazyDaveBlinkReanimID);
	if (aBlinkReanim && aBlinkReanim->mLoopCount > 0)
	{
		aCrazyDaveReanim->AssignRenderGroupToTrack("Dave_eye", RENDER_GROUP_NORMAL);
		RemoveReanimation(mCrazyDaveBlinkReanimID);
		mCrazyDaveBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
	}

	aCrazyDaveReanim->Update();
}

//0x4552F0
void LawnApp::DrawCrazyDave(Graphics* g)
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim == nullptr)
		return;

	if (mCrazyDaveMessageText.size())
	{
		Image* aBubbleImage = IMAGE_STORE_SPEECHBUBBLE2;
		int aPosX = 285;
		int aPosY = 20;
		if (GetDialog(Dialogs::DIALOG_STORE))
		{
			aBubbleImage = IMAGE_STORE_SPEECHBUBBLE;
			aPosX -= 180;
			aPosY -= 78;
		}
		else if (mGameMode == GameMode::GAMEMODE_UPSELL)
		{
			aPosX += 130;
			aPosY += 70;
		}
		g->DrawImage(aBubbleImage, aPosX, aPosY);

		SexyString aBubbleText = mCrazyDaveMessageText;
		Rect aRect(aPosX + 25, aPosY + 6, 233, 144);
		if (aBubbleText.find(_S("{SHAKE}")) != SexyString::npos)
		{
			aBubbleText = TodReplaceString(aBubbleText, _S("{SHAKE}"), _S(""));
			aRect.mX += rand() % 2;
			aRect.mY += rand() % 2;
		}

		bool clickToContinue = true;
		if (mGameMode == GameMode::GAMEMODE_UPSELL)
		{
			clickToContinue = false;
		}
		else if (aBubbleText.find(_S("{NO_CLICK}")) != SexyString::npos)
		{
			aBubbleText = TodReplaceString(aBubbleText, _S("{NO_CLICK}"), _S(""));
			clickToContinue = false;
		}

		TodDrawStringWrapped(g, aBubbleText, aRect, FONT_BRIANNETOD16, Color::Black, DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
		if (clickToContinue)
		{
			TodDrawString(g, _S("click to continue"), aPosX + 139, aPosY + 140, FONT_PICO129, Color::Black, DrawStringJustification::DS_ALIGN_CENTER);
		}
	}

	aCrazyDaveReanim->Draw(g);
}

//0x455670
int LawnApp::GetNumPreloadingTasks()
{
	int aTaskCount = IsScreenSaver() ? 0 : 13;
	if (mPlayerInfo)
	{
		for (SeedType i = SeedType::SEED_PEASHOOTER; i < SeedType::NUM_SEED_TYPES; i = (SeedType)((int)i + 1))
		{
			if (SeedTypeAvailable(i) || HasFinishedAdventure())
			{
				aTaskCount++;
			}

		}

		for (ZombieType i = ZombieType::ZOMBIE_NORMAL; i < ZombieType::NUM_ZOMBIE_TYPES;i = (ZombieType)((int)i + 1))
		{
			if (IsScreenSaver()) break;

			if (HasFinishedAdventure() || mPlayerInfo->mLevel >= GetZombieDefinition(i).mStartingLevel)
			{
				/*if (i != ZombieType::ZOMBIE_BOSS &&
					i != ZombieType::ZOMBIE_CATAPULT &&
					i != ZombieType::ZOMBIE_GARGANTUAR &&
					i != ZombieType::ZOMBIE_DIGGER &&
					i != ZombieType::ZOMBIE_ZAMBONI)*/
				{
					aTaskCount++;
				}
			}
		}
	}
	return aTaskCount * 68;
}

//0x455720
void LawnApp::PreloadForUser()
{
	int aNumTasks = mCompletedLoadingThreadTasks + GetNumPreloadingTasks();
	if (mTitleScreen && mTitleScreen->mQuickLoadKey != KeyCode::KEYCODE_UNKNOWN)
	{
		TodTrace("preload canceled\n");
		mNumLoadingThreadTasks = aNumTasks;
		return;
	}

	if (!IsScreenSaver())
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFF, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_READYSETPLANT, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68; // 204
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_FINAL_WAVE, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SUN, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TEXT_FADE_ON, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68; // 204
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68;
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_NEWSPAPER, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68; // 393
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SELECTOR_SCREEN, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 340; // 340
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_HAND, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68;
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TEXT_SLIDE_ON, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68;
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TEXT_SLIDE_DOWN, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68;
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SELECTORSCREEN_SPOTLIGHT, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 68;
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BUSHES3, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BUSHES4, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BUSHES5, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_NIGHT_BUSHES3, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_NIGHT_BUSHES4, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_NIGHT_BUSHES5, true);
		if (mCompletedLoadingThreadTasks < aNumTasks)
			mCompletedLoadingThreadTasks += 408;
	}

	if (mPlayerInfo)
	{
		for (SeedType i = SeedType::SEED_PEASHOOTER; i < SeedType::NUM_SEED_TYPES; i = (SeedType)((int)i + 1))
		{
			if (SeedTypeAvailable(i) || HasFinishedAdventure())
			{
				Plant::PreloadPlantResources(i);
				if (mCompletedLoadingThreadTasks < aNumTasks)
				{
					mCompletedLoadingThreadTasks += 68;
				}

				if (mTitleScreen && mTitleScreen->mQuickLoadKey != KeyCode::KEYCODE_UNKNOWN)
				{
					TodTrace("preload canceled\n");
					mNumLoadingThreadTasks = aNumTasks;
					return;
				}

				if (mShutdown || mCloseRequest)
				{
					return;
				}
			}
		}

		for (ZombieType i = ZombieType::ZOMBIE_NORMAL; i < ZombieType::NUM_ZOMBIE_TYPES;i = (ZombieType)((int)i + 1))
		{
			if (IsScreenSaver()) break;

			if (mPlayerInfo->mLevel >= GetZombieDefinition(i).mStartingLevel || HasFinishedAdventure())
			{
				if (i == ZombieType::ZOMBIE_BOSS && i == ZombieType::ZOMBIE_CATAPULT && i == ZombieType::ZOMBIE_GARGANTUAR ||
					i == ZombieType::ZOMBIE_DIGGER && i == ZombieType::ZOMBIE_ZAMBONI)
				{
					continue;
				}

				Zombie::PreloadZombieResources(i);
				if (mCompletedLoadingThreadTasks < aNumTasks)
				{
					mCompletedLoadingThreadTasks += 68;
				}

				if (mTitleScreen && mTitleScreen->mQuickLoadKey != KeyCode::KEYCODE_UNKNOWN)
				{
					TodTrace("preload canceled\n");
					mNumLoadingThreadTasks = aNumTasks;
					return;
				}

				if (mShutdown || mCloseRequest)
				{
					return;
				}
			}
		}
	}

	if (mCompletedLoadingThreadTasks != aNumTasks)
	{
		TodTrace("num preload tasks wasn't calculated correctly");
		mCompletedLoadingThreadTasks = aNumTasks;
	}
}


//0x455930
void LawnApp::EnforceCursor()
{
	if (mSEHOccured || !mMouseIn)
	{
		SDL_SetCursor(NULL);
		return;
	}

#ifdef __ANDROID__
    // The SDL window has no Win32 client area; skip the hit test.
    LRESULT hitTest = HTCLIENT;
#else
    LRESULT hitTest = SendMessage(mHWnd, WM_NCHITTEST, 0, MAKELPARAM(GET_X_LPARAM(GetMessagePos()), GET_Y_LPARAM(GetMessagePos())));
#endif
	if (hitTest != HTCLIENT)
		return;

	SDL_Cursor* newCursor = nullptr;

	if (mIsPlayingVideo)
	{
		SDL_HideCursor();
	}
	else if (mOverrideCursor)
	{
		SDL_SetCursor(newCursor);
		SDL_ShowCursor();
	}
	else
	{
		switch (mCursorNum)
		{
			//case CURSOR_POINTER: newCursor = mSDLPointerCursor; break;
			case CURSOR_HAND: newCursor = mSDLHandCursor; break;
			case CURSOR_DRAGGING: newCursor = mSDLDraggingCursor; break;
			case CURSOR_TEXT: newCursor = mSDLTextCursor; break;
			case CURSOR_CIRCLE_SLASH: newCursor = mSDLNoCursor; break;
			case CURSOR_WAIT: newCursor = mSDLWaitCursor; break;
			case CURSOR_CUSTOM:
			case CURSOR_NONE: SDL_HideCursor(); break;
			default: newCursor = IsParticleEditor() ? SDL_GetDefaultCursor() : mSDLPointerCursor; break;
		}
	}

	if (newCursor || IsParticleEditor())
	{
		SDL_ShowCursor();
		SDL_SetCursor(newCursor);
	}
}

//0x455AA0
SexyString LawnApp::Pluralize(int theCount, const SexyChar* theSingular, const SexyChar* thePlural)
{
	if (theCount == 1)
	{
		return TodReplaceNumberString(theSingular, _S("{COUNT}"), theCount);
	}

	return TodReplaceNumberString(thePlural, _S("{COUNT}"), theCount);
}

//0x455BA0
int LawnApp::GetNumTrophies(ChallengePage thePage)
{
	int aNumTrophies = 0;

	for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(i);
		if (aDef.mPage == thePage && HasBeatenChallenge(aDef.mChallengeMode))
		{
			aNumTrophies++;
		}
	}

	return aNumTrophies;
}

//0x455C20
int LawnApp::TrophiesNeedForGoldSunflower()
{
	return 48 - GetNumTrophies(CHALLENGE_PAGE_SURVIVAL) - GetNumTrophies(CHALLENGE_PAGE_CHALLENGE) - GetNumTrophies(CHALLENGE_PAGE_PUZZLE);
}

//0x455C50
bool LawnApp::EarnedGoldTrophy()
{
	return HasFinishedAdventure() && TrophiesNeedForGoldSunflower() <= 0;
}

void LawnApp::FinishZenGardenToturial()
{
	mBoardResult = BoardResult::BOARDRESULT_WON;
	KillBoard();
	PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
}

//0x455C90
bool LawnApp::IsTrialStageLocked()
{
	if (mDebugTrialLocked)
		return true;

	if (mDRM && mDRM->QueryData())
		return false;

	return mTrialType == TrialType::TRIALTYPE_STAGELOCKED;
}

//0x455CC0
void LawnApp::InitHook()
{
#ifdef _DEBUG
	mDRM = nullptr;
#else
	mDRM = new PopDRMComm();
	mDRM->DoIPC();
	if (sexystricmp(GetString("MarketingMode", _S("")).c_str(), _S("StageLocked")) == 0)
	{
		mTrialType = TrialType::TRIALTYPE_STAGELOCKED;
		mDRM->EnableLocking();
	}
	else
	{
		mTrialType = TrialType::TRIALTYPE_NONE;
	}
#endif
}

//0x455E10
SexyString LawnApp::GetMoneyString(int theAmount)
{
	int aValue = theAmount * 10;
	if (aValue > 999999)
	{
		return StrFormat(_S("$%d,%03d,%03d"), aValue / 1000000, (aValue - aValue / 1000000 * 1000000) / 1000, aValue - aValue / 1000 * 1000);
	}
	else if (aValue > 9999)
	{
		return StrFormat(_S("$%d,%03d"), aValue / 1000, aValue - aValue / 1000 * 1000);
	}
	else
	{
		return StrFormat(_S("$%d"), aValue);
	}
}

//0x455EE0
SexyString LawnGetCurrentLevelName()
{
	if (gLawnApp == nullptr)
	{
		return _S("Before App");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_LOADING)
	{
		return _S("Game Loading");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_MENU)
	{
		return _S("Game Selector");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_AWARD)
	{
		return _S("Award Screen");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_CHALLENGE)
	{
		return _S("Challenge Screen");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_CREDIT)
	{
		return _S("Credits");
	}
	if (gLawnApp->mBoard == nullptr)
	{
		return _S("Not Playing");
	}

	if (gLawnApp->IsFirstTimeAdventureMode())
	{
		return gLawnApp->GetStageString(gLawnApp->mBoard->mLevel);
	}
	if (gLawnApp->IsAdventureMode())
	{
		return StrFormat(_S("F%d"), gLawnApp->GetStageString(gLawnApp->mBoard->mLevel).c_str());
	}

	return gLawnApp->GetCurrentChallengeDef().mChallengeName;
}

//0x456060
bool LawnApp::CanDoPinataMode()
{
	if (mPlayerInfo == nullptr)
		return false;

	return mPlayerInfo->mChallengeRecords[(int)GameMode::GAMEMODE_TREE_OF_WISDOM - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1] >= 1000;
}

//0x456080
bool LawnApp::CanDoDanceMode()
{
	if (mPlayerInfo == nullptr)
		return false;

	return mPlayerInfo->mChallengeRecords[(int)GameMode::GAMEMODE_TREE_OF_WISDOM - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1] >= 500;
}

//0x4560A0
bool LawnApp::CanDoDaisyMode()
{
	if (mPlayerInfo == nullptr)
		return false;

	return mPlayerInfo->mChallengeRecords[(int)GameMode::GAMEMODE_TREE_OF_WISDOM - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1] >= 100;
}

//0x4560C0
void LawnApp::PlaySample(int theSoundNum)
{
	if (!mMuteSoundsForCutscene)
	{
		SexyAppBase::PlaySample(theSoundNum);
	}
}

//0x4560E0
void LawnApp::SwitchScreenMode(bool wantWindowed, bool is3d, bool force)
{
	//SexyAppBase::SwitchScreenMode(wantWindowed, is3d, force);
	mIsWindowed = wantWindowed;
	SDL_SetWindowFullscreen(mSDLWindow, !wantWindowed);

	NewOptionsDialog* aNewOptionsDialog = (NewOptionsDialog*)GetDialog(Dialogs::DIALOG_NEWOPTIONS);
	if (aNewOptionsDialog)
	{
		aNewOptionsDialog->mFullscreenCheckbox->SetChecked(!mIsWindowed);
	}
}

/* #################################################################################################### */

void LawnApp::BetaSubmit(bool theAskForComments)
{

}

void LawnApp::BetaRecordLevelStats()
{

}

void LawnApp::BetaAddFile(std::list<std::string>& theUploadFileList, std::string theFileName, std::string theShortName)
{

}

void LawnApp::TraceLoadGroup(const char* theGroupName, int theGroupTime, int theTotalGroupWeigth, int theTaskWeight)
{

}

/* #################################################################################################### */

void LawnApp::DoHighScoreDialog()
{

}

void LawnApp::DoRegister()
{

}

void LawnApp::DoRegisterError()
{

}

bool LawnApp::CanDoRegisterDialog()
{
	return false;
}

void LawnApp::DoNeedRegisterDialog()
{

}

void LawnApp::FinishModelessDialogs()
{

}

bool LawnApp::NeedRegister()
{
	return false;
}

void LawnApp::UpdateRegisterInfo()
{

}

#ifdef _HAS_ZOMBATAR
void LawnApp::ShowZombatarTOS()
{
	KillDialog(Dialogs::DIALOG_ZOMBATARTOS);

	ZombatarTOS* aDialog = new ZombatarTOS(this);
	aDialog->mApp = this;
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	aDialog->mY -= 16.5f;
	AddDialog(Dialogs::DIALOG_ZOMBATARTOS, aDialog);
	mWidgetManager->SetFocus(aDialog);
}
#endif

void LawnApp::ShowLanagugeScreen()
{
	mLanguageScreen = new LanguageWidget(this);
	mWidgetManager->AddWidget(mLanguageScreen);
	mWidgetManager->BringToBack(mLanguageScreen);
	mWidgetManager->SetFocus(mLanguageScreen);
}

void LawnApp::KillLanguageScreen()
{
	if (mLanguageScreen)
	{
		mWidgetManager->RemoveWidget(mLanguageScreen);
		SafeDeleteWidget(mLanguageScreen);
		mLanguageScreen = nullptr;
	}
}

bool LawnApp::ChallengeUsesMicrophone(GameMode theGameMode)
{
	return
#ifdef _DS_MINIGAMES
		theGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE; // ||
#endif
		//theGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && gLawnApp->IsScreenSaver();
}

bool LawnApp::ChallengeHasScores(GameMode theGameMode)
{
#ifndef _HAS_SCORE_SYSTEM
	return false;
#endif
	return IsEndlessIZombie(theGameMode) || IsEndlessScaryPotter(theGameMode) || IsSurvivalEndless(theGameMode) || IsLastStandEndless(theGameMode);
}

bool LawnApp::IsLastStand() {
	bool aIsLastStand = mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND;
	aIsLastStand |= (mGameMode >= GameMode::GAMEMODE_LAST_STAND_STAGE_1 && mGameMode <= GameMode::GAMEMODE_LAST_STAND_STAGE_5);
	aIsLastStand |= IsLastStandEndless(mGameMode);
	return aIsLastStand;
}

bool LawnApp::IsLastStandEndless(GameMode theGameMode)
{
	int aLevel = theGameMode - GameMode::GAMEMODE_LAST_STAND_ENDLESS_STAGE_1;
	return aLevel >= 0 && aLevel <= 4;
}

void LawnApp::ShowParticleEditor()
{
#ifdef __ANDROID__
	// The particle editor is a Windows-only developer tool (Editor/ sources are
	// not compiled for Android); IsParticleEditor() is always false here.
	return;
#else
	if (mGameSelector)
	{
		mWidgetManager->RemoveWidget(mGameSelector);
		SafeDeleteWidget(mGameSelector);
	}

	mParticleScreen = new ParticleScreen(this);
	mParticleScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mParticleScreen);
	mWidgetManager->BringToBack(mParticleScreen);
	mWidgetManager->SetFocus(mParticleScreen);
#endif // __ANDROID__
}

bool LawnApp::TryToInitializePA()
{
	PaError err = Pa_Initialize();
	if (err != paNoError)
		return false;

	err = Pa_OpenDefaultStream(&mPortAudioStream, 1, 0, paFloat32, SAMPLE_RATE, FRAMES_PER_BUFFER, AudioCallback, &mVoiceVolume);
	if (err != paNoError)
		return false;

	err = Pa_StartStream(mPortAudioStream);
	if (err != paNoError)
		return false;

	return true;
}


void LawnApp::DoConfirmRIPMode()
{
	LawnDialog* aDialog = (LawnDialog*)DoDialog(
		Dialogs::DIALOG_CONFIRM_RIP_MODE,
		true,
		_S("Turn On R.I.P. Mode?"),
		_S("Are you sure you are up to the challenge?\nThe game will be extra difficult- one game over and you're back to the beginning."),
		_S(""),
		Dialog::BUTTONS_YES_NO
	);
}

void LawnApp::DoMoreSettingsDialog()
{
	MoreSettingsDialog* aDialog = new MoreSettingsDialog(this);
	AddDialog(Dialogs::DIALOG_MORESETTINGS, aDialog);
}
