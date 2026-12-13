#include "Coin.h"
#include "Board.h"
#include "Plant.h"
#include "Zombie.h"
#include "GridItem.h"
#include "Cutscene.h"
#include "ZenGarden.h"
#include "LawnMower.h"
#include "Challenge.h"
#include "SeedPacket.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "CursorObject.h"
#include "System/Music.h"
#include "ToolTipWidget.h"
#include "MessageWidget.h"
#include "../GameConstants.h"
#include "System/PlayerInfo.h"
#include "Widget/GameButton.h"
#include "Widget/StoreScreen.h"
#include "../Sexy.TodLib/TodDebug.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../SexyAppFramework/Font.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../SexyAppFramework/Debug.h"
#include "../SexyAppFramework/MTRand.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../Sexy.TodLib/TodStringFile.h"
#include "../SexyAppFramework/WidgetManager.h"
#include "Widget/AchievementsScreen.h"
#include <random>
#include <vector>

#include "../Sexy.TodLib/Attachment.h"
#include "../Sexy.TodLib/EffectSystem.h"

int gZombieWaves[NUM_LEVELS] = {  //0x6A34E8
	4,  6,  8,  10, 8,  10, 20, 10, 20, 20,
	10, 20, 10, 20, 10, 10, 20, 10, 20, 20,
	10, 20, 20, 30, 20, 20, 30, 20, 30, 30,
	10, 20, 10, 20, 20, 10, 20, 10, 20, 20,
	10, 20, 20, 30, 20, 20, 30, 20, 30, 30,
};

ZombieAllowedLevels gZombieAllowedLevels[NUM_ZOMBIE_TYPES] = {  //0x6A35B0
	{ ZOMBIE_NORMAL,
		{
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		}
	},
	{ ZOMBIE_FLAG, 
		{
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		}
	},
	{ ZOMBIE_TRAFFIC_CONE,
		{
			0, 0, 1, 1, 1, 1, 1, 1, 1, 1,
			0, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		}
	},
	{ ZOMBIE_POLEVAULTER,
		{
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
			0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
			0, 0, 0, 1, 0, 0, 0, 0, 1, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_PAIL,
		{
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 1, 0, 0, 1, 0, 0, 0, 0, 0,
			0, 1, 0, 1, 0, 0, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 0, 1, 1,
			0, 1, 0, 0, 1, 0, 0, 0, 1, 1,
		}
	},
	{ ZOMBIE_NEWSPAPER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 1, 0, 0, 1, 0, 0, 0, 0, 0,
			0, 1, 0, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DOOR,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 0, 0, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_FOOTBALL,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 0, 1,
			0, 1, 0, 0, 1, 0, 0, 0, 0, 0,
			0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DANCER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_BACKUP_DANCER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0
		}
	},
	{ ZOMBIE_DUCKY_TUBE, { 0 } },
	{ ZOMBIE_SNORKEL,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 1, 0, 1, 0, 0, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_ZAMBONI,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_BOBSLED,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DOLPHIN_RIDER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_JACK_IN_THE_BOX,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 1, 0, 0, 0, 0, 1, 0, 0, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
		}
	},
	{ ZOMBIE_BALLOON,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 0, 0, 0, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DIGGER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 0, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_POGO,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_YETI, {0} },
	{ ZOMBIE_BUNGEE,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 1, 0, 0, 0, 0, 1, 0, 1, 1,
		}
	},
	{ ZOMBIE_LADDER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 1, 0, 1, 0, 1, 1,
		}
	},
	{ ZOMBIE_CATAPULT,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
		}
	},
	{ ZOMBIE_GARGANTUAR,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		}
	},
	{ ZOMBIE_IMP,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		}
	},
	{ ZOMBIE_BOSS, {0} },
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
	{ ZOMBIE_DOG_WALKER, {0} },
	{ ZOMBIE_DOG, {0} },
	{ ZOMBIE_PROPELLER, {0} },
#endif
	{ ZOMBIE_PEA_HEAD, {0} },
	{ ZOMBIE_WALLNUT_HEAD, {0} },
	{ ZOMBIE_JALAPENO_HEAD, {0} },
	{ ZOMBIE_GATLING_HEAD, {0} },
	{ ZOMBIE_SQUASH_HEAD, {0} },
	{ ZOMBIE_TALLNUT_HEAD, {0} },
	{ ZOMBIE_REDEYE_GARGANTUAR, {0} },
#ifdef _HAS_NEW_GIGA_ZOMBIES
	{ ZOMBIE_BLACK_FOOTBALL, {0} },
	{ ZOMBIE_TRASHCAN, {0} },
#endif
};

SeedType gArtChallengeWallnut[MAX_GRID_SIZE_Y][MAX_GRID_SIZE_X] = {  //0x6A3260
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};

SeedType gArtChallengeSunFlower[MAX_GRID_SIZE_Y][MAX_GRID_SIZE_X] = {  //0x6A3338
	{SEED_NONE,     SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_STARFRUIT, SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_UMBRELLA,  SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_UMBRELLA,  SEED_UMBRELLA,  SEED_UMBRELLA,  SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};

SeedType gArtChallengeStarFruit[MAX_GRID_SIZE_Y][MAX_GRID_SIZE_X] = {  //0x6A3410
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};

//0x41F1B0
Challenge::Challenge()
{
	mApp = (LawnApp*)gSexyAppBase;
	mBoard = mApp->mBoard;
	mBeghouledMouseCapture = false;
	mBeghouledMouseDownX = 0;
	mBeghouledMouseDownY = 0;
	mChallengeStateCounter = 0;
	mConveyorBeltCounter = 0;
	mChallengeScore = 0;
	mChallengeState = STATECHALLENGE_NORMAL;
	mShowBowlingLine = false;
	mLastConveyorSeedType = SEED_NONE;
	mSurvivalStage = 0;
	mSlotMachineRollCount = 0;
	mReanimChallenge = REANIMATIONID_NULL;
	mChallengeGridX = 0;
	mChallengeGridY = 0;
	mScaryPotterPots = 0;
	mBeghouledMatchesThisMove = 0;
	mRainCounter = 0;
	mTreeOfWisdomTalkIndex = 0;
	mShoutingCounter = -1;
	mChallengePoints = 0;
	mHadInitBombs = false;
	mBombsLeft = -1;
	mBBLeft = 3;
	mCageLeft = 7;
	mDoesBrainAttracts = false;
	mBrainHealth = 0;
	mBrainX = 0;
	mBrainY = 0;
	for (int i = 0; i < 6; i++)
		mReanimClouds[i] = REANIMATIONID_NULL;
	memset(mBeghouledEated, 0, sizeof(mBeghouledEated));
	for (int i = 0; i < (int)BeghouledUpgrade::NUM_BEGHOULED_UPGRADES; i++)
		mBeghouledPurcasedUpgrade[i] = false;

	if (mApp->mBoard && mApp->mGameMode == GAMEMODE_CHALLENGE_SLOT_MACHINE)
	{
		Rect aHandleRect = SlotMachineGetHandleRect();
		ReanimatorEnsureDefinitionLoaded(REANIM_SLOT_MACHINE_HANDLE, true);
		Reanimation* aHandleReanim = mApp->AddReanimation(aHandleRect.mX - 377, aHandleRect.mY - 20, 0, REANIM_SLOT_MACHINE_HANDLE);
		aHandleReanim->mIsAttachment = true;
		aHandleReanim->mAnimRate = 0;
		mReanimChallenge = mApp->ReanimationGetID(aHandleReanim);
	}
}

//0x41F320
void Challenge::LoadBeghouledBoardState(BeghouledBoardState* theBoardState)
{
	for (int i = 0; i < MAX_GRID_SIZE_X; i++)
		for (int j = 0; j < MAX_GRID_SIZE_Y; j++)
			theBoardState->mSeedType[i][j] = SEED_NONE;

	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
		theBoardState->mSeedType[aPlant->mPlantCol][aPlant->mRow] = aPlant->mSeedType;
}

//0x41F380
void Challenge::InitLevel()
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		mChallengeStateCounter = 100;
		mApp->PlayFoley(FOLEY_RAIN);
	}
	if (mApp->IsStormyNightLevel())
	{
		mChallengeState = STATECHALLENGE_STORM_FLASH_2;
		mChallengeStateCounter = 100;
		mApp->PlayFoley(FOLEY_RAIN);
	}
	if (mApp->IsFinalBossLevel())
	{
		mBoard->mSeedBank->AddSeed(SEED_CABBAGEPULT);
		mBoard->mSeedBank->AddSeed(SEED_JALAPENO);
		mBoard->mSeedBank->AddSeed(SEED_CABBAGEPULT);
		mBoard->mSeedBank->AddSeed(SEED_ICESHROOM);
		mConveyorBeltCounter = 1000;
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mZenGarden->mGardenType = GARDEN_MAIN;
		mApp->mZenGarden->ZenGardenInitLevel(false);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		mBoard->mSeedBank->AddSeed(SEED_POTATOMINE);
		mBoard->mSeedBank->AddSeed(SEED_TALLNUT);
		mBoard->mSeedBank->AddSeed(SEED_MELONPULT);
		mBoard->mSeedBank->AddSeed(SEED_MAGNETSHROOM);
		mBoard->mSeedBank->AddSeed(SEED_INSTANT_COFFEE);
		mBoard->mSeedBank->AddSeed(SEED_MELONPULT);
		mConveyorBeltCounter = 1000;
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		mBoard->mSeedBank->AddSeed(SEED_PEASHOOTER);
		mBoard->mSeedBank->AddSeed(SEED_ICESHROOM);
		mConveyorBeltCounter = 1000;
	}
	if (mApp->IsIZombieLevel())
	{
		IZombieInitLevel();
	}
	if (mApp->IsScaryPotterLevel())
	{
		ScaryPotterPopulate();
	}
	if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 5)
	{
		mBoard->NewPlant(5, 1, SEED_PEASHOOTER, SEED_NONE);
		mBoard->NewPlant(7, 2, SEED_PEASHOOTER, SEED_NONE);
		mBoard->NewPlant(6, 3, SEED_PEASHOOTER, SEED_NONE);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		mChallengeGridX = -1;
		mChallengeGridY = -1;
	}
	if (mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM)
	{
		TreeOfWisdomInit();
	}
}

//0x41F6E0
void Challenge::StartLevel()
{
	if (mApp->IsWhackAZombieLevel())
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_HAMMER;
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
	}
#ifdef _DS_MINIGAMES
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE)
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_GLOVE;
	}
#endif
	if (mApp->IsStormyNightLevel())
	{
		mChallengeState = STATECHALLENGE_STORM_FLASH_1;
		mChallengeStateCounter = 400;
	}
	GameMode aGameMode = mApp->mGameMode;
	if (aGameMode == GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
	{
		for (int i = 0; i < MAX_GRID_SIZE_Y; i++)
		{
			if (mBoard->mPlantRow[i] != PLANTROW_POOL)
			{
				mBoard->mIceMinX[i] = 400;
				mBoard->mIceTimer[i] = 0x7FFFFFFF;
			}
		}
	}
	if (mApp->IsWallnutBowlingLevel())
	{
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mBoard->mSeedBank->AddSeed(SEED_WALLNUT);
		mConveyorBeltCounter = 400;
		mShowBowlingLine = true;
	}
	if (aGameMode == GAMEMODE_CHALLENGE_SHOVEL || aGameMode == GAMEMODE_CHALLENGE_SQUIRREL)
	{
		ShovelAddWallnuts();
	}
	if (mApp->IsScaryPotterLevel())
	{
		ScaryPotterStart();
	}
	if (mApp->IsLittleTroubleLevel() || mApp->IsStormyNightLevel() || mApp->IsBungeeBlitzLevel() || aGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mConveyorBeltCounter = 200;
	}
	if (mApp->IsSurvivalMode() && mSurvivalStage == 0)
	{
		SexyString aMessage =
			mApp->IsSurvivalNormal(aGameMode) ? TodReplaceNumberString(_S("[ADVICE_SURVIVE_FLAGS]"), _S("{FLAGS}"), SURVIVAL_NORMAL_FLAGS) :
			mApp->IsSurvivalHard(aGameMode) ? TodReplaceNumberString(_S("[ADVICE_SURVIVE_FLAGS]"), _S("{FLAGS}"), SURVIVAL_HARD_FLAGS) : 
			_S("[ADVICE_SURVIVE_ENDLESS]");
		mBoard->DisplayAdvice(aMessage, MESSAGE_STYLE_HINT_FAST, ADVICE_SURVIVE_FLAGS);
	}
	if (mApp->IsLastStand() && mSurvivalStage == 0)
	{
		mBoard->DisplayAdvice(TodReplaceNumberString(_S("[ADVICE_SURVIVE_FLAGS]"), _S("{FLAGS}"), LAST_STAND_FLAGS), MESSAGE_STYLE_BIG_MIDDLE_FAST, ADVICE_SURVIVE_FLAGS);
	}
	if (aGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_FILL_IN_WALLNUTS]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	if (aGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_FILL_IN_SPACES]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	if (aGameMode == GAMEMODE_CHALLENGE_SEEING_STARS)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_FILL_IN_STARFRUIT]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	if (mApp->IsSlotMachineLevel())
	{
		mBoard->SetTutorialState(TUTORIAL_SLOT_MACHINE_PULL);
	}
	if (aGameMode == GAMEMODE_CHALLENGE_BEGHOULED || aGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mChallengeStateCounter = 1500;
		BeghouledMakeStartBoard();
		BeghouledUpdateCraters();

		if (aGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_DRAG_TO_MATCH_3]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
		}
		else if (aGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_TWIST_TO_MATCH_3]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
		}
	}
	if (mApp->IsMiniBossLevel())
	{
		mBoard->mZombieCountDown = 100;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mConveyorBeltCounter = 200;
	}
	if (aGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		PortalStart();
	}
	if (aGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		mBoard->mCurrentWave = 9;
		mBoard->mZombieCountDown = 2400;
	}
	if (aGameMode == GAMEMODE_CHALLENGE_AIR_RAID || aGameMode == GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
	{
		mBoard->mZombieCountDown = 4500;
	}
	if (aGameMode == GAMEMODE_CHALLENGE_POGO_PARTY)
	{
		mBoard->mZombieCountDown = 5500;
	}
	if (aGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED]"), MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED);
		ZombiquariumSpawnSnorkle();
		ZombiquariumSpawnSnorkle();
	}
	if (mApp->IsIZombieLevel())
	{
		IZombieStart();
	}
	if (mApp->IsSquirrelLevel())
	{
		SquirrelStart();
	}

#ifdef _MOBILE_MINIGAMES
	if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BUTTERED_POPCORN)
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_BUTTER;
	}
#endif

#ifdef _DS_MINIGAMES
	if (aGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_HEAT_WAVE]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
		mChallengeStateCounter = 2000;
	}
	if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BOMB_ALL_TOGETHER)
	{
		mBombsLeft = 25;
		mBoard->ClearAdvice(ADVICE_NONE);
		mBoard->DisplayAdvice("[ADVICE_BOMB_ALL_TOGETHER]", MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE, ADVICE_NONE);
	}
	if (aGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIE_TRAP)
	{
		mBrainHealth = 300;
		mBrainX = mBoard->GridToPixelX(4, 2);
		mBrainY = mBoard->GridToPixelY(4, 2);
		mBrainRow = 2;
		mBrainAltitude = 50 - WIDESCREEN_OFFSETY;
		mBrainRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_TOP, mBrainRow, 0);
	}
#endif
}

//0x420150
bool Challenge::BeghouledTwistValidMove(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	if (theGridY == -1 || theGridX > 6 || theGridY > 3)
		return false;

	return 
		theBoardState->mSeedType[theGridX][theGridY] != SEED_NONE && 
		theBoardState->mSeedType[theGridX + 1][theGridY] != SEED_NONE &&
		theBoardState->mSeedType[theGridX][theGridY + 1] != SEED_NONE && 
		theBoardState->mSeedType[theGridX + 1][theGridY + 1] != SEED_NONE;
}

//0x420190
bool Challenge::BeghouledTwistMoveCausesMatch(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	if (!BeghouledTwistValidMove(theGridX, theGridY, theBoardState))
		return false;

	SeedType aSeed1 = theBoardState->mSeedType[theGridX][theGridY];
	SeedType aSeed2 = theBoardState->mSeedType[theGridX + 1][theGridY];
	SeedType aSeed3 = theBoardState->mSeedType[theGridX][theGridY + 1];
	SeedType aSeed4 = theBoardState->mSeedType[theGridX + 1][theGridY + 1];

	theBoardState->mSeedType[theGridX][theGridY] = aSeed3;
	theBoardState->mSeedType[theGridX + 1][theGridY] = aSeed1;
	theBoardState->mSeedType[theGridX][theGridY + 1] = aSeed4;
	theBoardState->mSeedType[theGridX + 1][theGridY + 1] = aSeed2;

	bool aHasMatch = BeghouledBoardHasMatch(theBoardState);

	theBoardState->mSeedType[theGridX][theGridY] = aSeed1;
	theBoardState->mSeedType[theGridX + 1][theGridY] = aSeed2;
	theBoardState->mSeedType[theGridX][theGridY + 1] = aSeed3;
	theBoardState->mSeedType[theGridX + 1][theGridY + 1] = aSeed4;

	return aHasMatch;
}

//0x420220
bool Challenge::BeghouledTwistSquareFromMouse(int theX, int theY, int& theGridX, int& theGridY)
{
	theX -= mApp->mDDInterface->mWideScreenOffsetX;
	theY -= mApp->mDDInterface->mWideScreenOffsetY;

	theGridX = mBoard->PixelToGridX(theX - 40, theY - 40);
	theGridY = mBoard->PixelToGridY(theX - 40, theY - 40);
	if (theGridX == -1 || theGridY == -1 || theGridX > 6 || theGridY > 3)
	{
		theGridX = -1;
		theGridY = -1;
		return false;
	}
	return true;
}

//0x420280
void Challenge::BeghouledTwistMouseDown(int x, int y)
{
	if (mBoard->HasLevelAwardDropped())
		return;

	x += mApp->mDDInterface->mWideScreenOffsetX;
	y += mApp->mDDInterface->mWideScreenOffsetY;

	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);

	int aGridX, aGridY;
	if (BeghouledTwistSquareFromMouse(x, y, aGridX, aGridY) && BeghouledTwistValidMove(aGridX, aGridY, &aBoardState))
	{
		Plant* aPlant1 = mBoard->GetTopPlantAt(aGridX, aGridY, TOPPLANT_ANY);
		Plant* aPlant2 = mBoard->GetTopPlantAt(aGridX + 1, aGridY, TOPPLANT_ANY);
		Plant* aPlant3 = mBoard->GetTopPlantAt(aGridX, aGridY + 1, TOPPLANT_ANY);
		Plant* aPlant4 = mBoard->GetTopPlantAt(aGridX + 1, aGridY + 1, TOPPLANT_ANY);
		if (!BeghouledTwistMoveCausesMatch(aGridX, aGridY, &aBoardState))
		{
			aPlant1->mX = mBoard->GridToPixelX(aPlant1->mPlantCol, aPlant1->mRow) + 20;
			aPlant2->mY = mBoard->GridToPixelY(aPlant2->mPlantCol, aPlant2->mRow) + 20;
			aPlant3->mY = mBoard->GridToPixelY(aPlant3->mPlantCol, aPlant3->mRow) - 20;
			aPlant4->mX = mBoard->GridToPixelX(aPlant4->mPlantCol, aPlant4->mRow) - 20;
			mApp->PlayFoley(FOLEY_FLOOP);
		}
		else
		{
			aPlant1->mPlantCol++;
			aPlant1->mRenderOrder = aPlant1->CalcRenderOrder();
			aPlant2->mRow++;
			aPlant2->mRenderOrder = aPlant2->CalcRenderOrder();
			aPlant3->mRow--;
			aPlant3->mRenderOrder = aPlant3->CalcRenderOrder();
			aPlant4->mPlantCol--;
			aPlant4->mRenderOrder = aPlant4->CalcRenderOrder();
			BeghouledStartFalling(STATECHALLENGE_BEGHOULED_MOVING);
		}
	}
}

//0x420670
void Challenge::BeghouledStartFalling(ChallengeState theState)
{
	mChallengeState = theState;
	mChallengeStateCounter = 100;
	mBoard->ClearAdvice(AdviceType::ADVICE_BEGHOULED_NO_MOVES);
}

//0x4206E0
bool Challenge::BeghouledIsValidMove(int theFromX, int theFromY, int theToX, int theToY, BeghouledBoardState* theBoardState)
{
	if (theFromX < 0 || theFromX > BEGHOULED_MAX_GRIDSIZEX || theToX < 0 || theToX > BEGHOULED_MAX_GRIDSIZEX ||
		theFromY < 0 || theFromY > BEGHOULED_MAX_GRIDSIZEY || theToY < 0 || theToY > BEGHOULED_MAX_GRIDSIZEY ||
		mBeghouledEated[theFromX][theFromY] || mBeghouledEated[theToX][theToY])
		return false;

	SeedType aSeedFrom = theBoardState->mSeedType[theFromX][theFromY];
	SeedType aSeedTo = theBoardState->mSeedType[theToX][theToY];
	if (aSeedFrom == SEED_NONE)
		return false;

	theBoardState->mSeedType[theFromX][theFromY] = aSeedTo;
	theBoardState->mSeedType[theToX][theToY] = aSeedFrom;

	bool aValid = BeghouledBoardHasMatch(theBoardState);

	theBoardState->mSeedType[theFromX][theFromY] = aSeedFrom;
	theBoardState->mSeedType[theToX][theToY] = aSeedTo;

	return aValid;
}

//0x420760
void Challenge::BeghouledDragUpdate(int x, int y)
{
	int aDeltaX = x - mBeghouledMouseDownX - mApp->mDDInterface->mWideScreenOffsetX;
	int aDeltaY = y - mBeghouledMouseDownY - mApp->mDDInterface->mWideScreenOffsetY;
	if (abs(aDeltaX) >= 10 || abs(aDeltaY) >= 10)
	{
		mBoard->ClearAdvice(ADVICE_BEGHOULED_DRAG_TO_MATCH_3);
		mBeghouledMouseCapture = false;

		int aGridXFrom = mBoard->PixelToGridX(mBeghouledMouseDownX, mBeghouledMouseDownY);
		int aGridYFrom = mBoard->PixelToGridY(mBeghouledMouseDownX, mBeghouledMouseDownY);
		int aGridXTo, aGridYTo;
		if (abs(aDeltaX) > abs(aDeltaY))
		{
			aGridXTo = aGridXFrom + (aDeltaX > 0 ? 1 : -1);
			aGridYTo = aGridYFrom;
		}
		else
		{
			aGridXTo = aGridXFrom;
			aGridYTo = aGridYFrom + (aDeltaY > 0 ? 1 : -1);
		}

		BeghouledBoardState aBoardState;
		LoadBeghouledBoardState(&aBoardState);
		Plant* aPlantFrom = mBoard->GetTopPlantAt(aGridXFrom, aGridYFrom, TOPPLANT_ANY);
		if (!BeghouledIsValidMove(aGridXFrom, aGridYFrom, aGridXTo, aGridYTo, &aBoardState))
		{
			if (aPlantFrom)
			{
				int oldPosX = mBoard->GridToPixelX(aPlantFrom->mPlantCol, aPlantFrom->mRow);
				int oldPosY = mBoard->GridToPixelY(aPlantFrom->mPlantCol, aPlantFrom->mRow);

				if (aGridXTo > aGridXFrom)			aPlantFrom->mX = min(aPlantFrom->mX + 30, oldPosX + 30);
				else if (aGridXTo < aGridXFrom)		aPlantFrom->mX = max(aPlantFrom->mX - 30, oldPosX - 30);
				else if (aGridYTo > aGridYFrom)		aPlantFrom->mY = min(aPlantFrom->mY + 30, oldPosY + 30);
				else if (aGridYTo < aGridYFrom)		aPlantFrom->mY = max(aPlantFrom->mY - 30, oldPosY - 30);

				mApp->PlayFoley(FOLEY_FLOOP);
			}
		}
		else
		{
			Plant* aPlantTo = mBoard->GetTopPlantAt(aGridXTo, aGridYTo, TOPPLANT_ANY);

			if (aPlantFrom)
			{
				aPlantFrom->mPlantCol = aGridXTo;
				aPlantFrom->mRow = aGridYTo;
				aPlantFrom->mRenderOrder = aPlantFrom->CalcRenderOrder();
			}

			if (aPlantTo)
			{
				aPlantTo->mPlantCol = aGridXFrom;
				aPlantTo->mRow = aGridYFrom;
				aPlantTo->mRenderOrder = aPlantTo->CalcRenderOrder();
			}

			BeghouledStartFalling(STATECHALLENGE_BEGHOULED_MOVING);
		}
	}
}

SeedType Challenge::BeghouledGetPlantAt(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	if (theGridX < 0 || theGridX > BEGHOULED_MAX_GRIDSIZEX || theGridY < 0 || theGridY > BEGHOULED_MAX_GRIDSIZEY)
		return SEED_NONE;

	return theBoardState->mSeedType[theGridX][theGridY];
}

//0x420A50
void Challenge::BeghouledRemoveHorizontalMatch(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	SeedType aSeedType = BeghouledGetPlantAt(theGridX, theGridY, theBoardState);
	do
	{
		Plant* aPlant = mBoard->GetTopPlantAt(theGridX, theGridY, TOPPLANT_ANY);
		if (aPlant)
		{
			aPlant->Die();
		
		}
		theGridX++;
	} while (BeghouledGetPlantAt(theGridX, theGridY, theBoardState) == aSeedType);
}

//0x420B60
void Challenge::BeghouledRemoveVerticalMatch(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	SeedType aSeedType = BeghouledGetPlantAt(theGridX, theGridY, theBoardState);
	do
	{
		Plant* aPlant = mBoard->GetTopPlantAt(theGridX, theGridY, TOPPLANT_ANY);
		if (aPlant)
		{
			aPlant->Die();
		}
		theGridY++;
	} while (BeghouledGetPlantAt(theGridX, theGridY, theBoardState) == aSeedType);
}

//0x420C60
void Challenge::BeghouledFallIntoSquare(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	if (mBeghouledEated[theGridX][theGridY])
		return;

	for (int aGridY = theGridY - 1; aGridY >= 0; aGridY--)
	{
		Plant* aPlant = mBoard->GetTopPlantAt(theGridX, aGridY, TOPPLANT_ANY);
		if (aPlant)
		{
			aPlant->mRow = theGridY;
			aPlant->mRenderOrder = aPlant->CalcRenderOrder();
			theBoardState->mSeedType[theGridX][theGridY] = aPlant->mSeedType;
			theBoardState->mSeedType[theGridX][aGridY] = SEED_NONE;
			BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
			break;
		}
	}
}

//0x420D50
void Challenge::BeghouledMakePlantsFall(BeghouledBoardState* theBoardState)
{
	for (int aGridY = BEGHOULED_MAX_GRIDSIZEY - 1; aGridY >= 0; aGridY--)
	{
		for (int aGridX = 0; aGridX < BEGHOULED_MAX_GRIDSIZEX; aGridX++)
		{
			if (BeghouledGetPlantAt(aGridX, aGridY, theBoardState) == SEED_NONE)
			{
				BeghouledFallIntoSquare(aGridX, aGridY, theBoardState);
			}
		}
	}
}

//0x420DB0
void Challenge::BeghouledUpdateCraters()
{
	if (mBoard->mSeedBank->mNumPackets != 5)
		return;

	SeedPacket* aSeedPacket = &mBoard->mSeedBank->mSeedPackets[4];
	TOD_ASSERT(aSeedPacket->mPacketType == SeedType::SEED_BEGHOULED_BUTTON_CRATER);
	aSeedPacket->SetActivate(BeghouledCanClearCrater());
}

//0x420E10
void Challenge::BeghouledClearCrater(int theCount)
{
	mBoard->ClearAdvice(ADVICE_BEGHOULED_USE_CRATER_1);
	mBoard->ClearAdvice(ADVICE_BEGHOULED_USE_CRATER_2);

	for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++)
	{
		for (int aGridY = 0; aGridY < BEGHOULED_MAX_GRIDSIZEY; aGridY++)
		{
			if (mBeghouledEated[aGridX][aGridY])
			{
				mBeghouledEated[aGridX][aGridY] = false;
				if (--theCount == 0)
				{
					BeghouledUpdateCraters();
					return;
				}
			}
		}
	}
}

//0x420EF0
void Challenge::BeghouledScore(int theGridX, int theGridY, int theNumPlants, bool theIsHorizontal)
{
	mApp->PlayFoley(FOLEY_ART_CHALLENGE);

	float aPosX = mBoard->GridToPixelX(theGridX, theGridY);
	float aPosY = mBoard->GridToPixelY(theGridX, theGridY);
	if (theIsHorizontal)
	{
		aPosX += theNumPlants == 3 ? 80.0f : theNumPlants == 4 ? 120.0f : 160.0f;
	}
	else
	{
		aPosY += theNumPlants == 3 ? 80.0f : theNumPlants == 4 ? 120.0f : 160.0f;
	}

	mChallengeScore++;
	if (mBoard->mSeedBank->mNumPackets == 0)
	{
		mBoard->mSeedBank->mSeedPackets[0].SetPacketType(SEED_REPEATER, SEED_NONE);
		mBoard->mSeedBank->mSeedPackets[1].SetPacketType(SEED_FUMESHROOM, SEED_NONE);
		mBoard->mSeedBank->mSeedPackets[2].SetPacketType(SEED_TALLNUT, SEED_NONE);
		mBoard->mSeedBank->mSeedPackets[3].SetPacketType(SEED_BEGHOULED_BUTTON_SHUFFLE, SEED_NONE);
		mBoard->mSeedBank->mNumPackets = 4;

		mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_SAVE_SUN]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_SAVE_SUN);

		if (BeghouledCanClearCrater())
		{
			mBoard->mSeedBank->mSeedPackets[4].SetPacketType(SEED_BEGHOULED_BUTTON_CRATER, SEED_NONE);
			mBoard->mSeedBank->mNumPackets = 5;
		}
	}
	else
	{
		if (!mBoard->mAdvice->IsBeingDisplayed())
		{
			SexyString aMsg = TodReplaceNumberString(_S("[ADVICE_BEGHOULED_MATCH_3]"), _S("{SCORE}"), BEGHOULED_WINNING_SCORE);
			mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_MATCH_3);
		}
		if (mChallengeScore >= BEGHOULED_WINNING_SCORE - 5)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_ALMOST_THERE]"), MESSAGE_STYLE_HINT_FAST, ADVICE_ALMOST_THERE);
		}
	}

	if (mChallengeScore >= BEGHOULED_WINNING_SCORE)
	{
		mChallengeScore = BEGHOULED_WINNING_SCORE;
		SpawnLevelAward(theGridX, theGridY);
		mBoard->ClearAdvice(ADVICE_NONE);
	}
	else
	{
		int aNumSuns = theNumPlants - 2 + mBeghouledMatchesThisMove;
		if (theNumPlants >= 5)
		{
			aNumSuns += 2;
		}
		aNumSuns = ClampInt(aNumSuns, 1, 5);

		for (int i = 0; i < aNumSuns; i++)
		{
			mBoard->AddCoin(aPosX + 20 * i - 10, aPosY, COIN_SUN, COIN_MOTION_COIN);
		}
	}

	mBeghouledMatchesThisMove++;
}

//0x421430
void Challenge::BeghouledRemoveMatches(BeghouledBoardState* theBoardState)
{
	for (int aGridY = 0; aGridY < BEGHOULED_MAX_GRIDSIZEY; aGridY++)
	{
		for (int aGridX = 0; aGridX < BEGHOULED_MAX_GRIDSIZEX; aGridX++)
		{
			int aHorMatchLength = BeghouledHorizontalMatchLength(aGridX, aGridY, theBoardState);
			if (aHorMatchLength >= 3)
			{
				BeghouledRemoveHorizontalMatch(aGridX, aGridY, theBoardState);
				BeghouledScore(aGridX, aGridY, aHorMatchLength, true);
			}

			int aVerMatchLength = BeghouledVerticalMatchLength(aGridX, aGridY, theBoardState);
			if (aVerMatchLength >= 3)
			{
				BeghouledRemoveVerticalMatch(aGridX, aGridY, theBoardState);
				BeghouledScore(aGridX, aGridY, aVerMatchLength, false);
			}
		}
	}
}

//0x4214C0
int Challenge::BeghouledHorizontalMatchLength(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	SeedType aSeedType = BeghouledGetPlantAt(theGridX, theGridY, theBoardState);
	if (aSeedType == SEED_NONE || BeghouledGetPlantAt(theGridX - 1, theGridY, theBoardState) == aSeedType)
		return 0;

	int aLength = 1;
	while (BeghouledGetPlantAt(theGridX + aLength, theGridY, theBoardState) == aSeedType)
		aLength++;
	return aLength;
}

//0x421520
int Challenge::BeghouledVerticalMatchLength(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	SeedType aSeedType = BeghouledGetPlantAt(theGridX, theGridY, theBoardState);
	if (aSeedType == SEED_NONE || BeghouledGetPlantAt(theGridX, theGridY - 1, theBoardState) == aSeedType)
		return 0;

	int aLength = 1;
	while (BeghouledGetPlantAt(theGridX, theGridY + aLength, theBoardState) == aSeedType)
		aLength++;
	return aLength;
}

//0x421590
bool Challenge::BeghouledBoardHasMatch(BeghouledBoardState* theBoardState)
{
	for (int aCol = 0; aCol < 8; aCol++)
	{
		for (int aRow = 0; aRow < 5; aRow++)
		{
			if (BeghouledHorizontalMatchLength(aCol, aRow, theBoardState) >= 3 || 
				BeghouledVerticalMatchLength(aCol, aRow, theBoardState) >= 3) 
				return true;
		}
	}
	return false;
}

//0x4215E0
SeedType Challenge::BeghouledPickSeed(int theGridX, int theGridY, BeghouledBoardState* theBoardState, bool theAllowMatches)
{
	TOD_ASSERT(theBoardState->mSeedType[theGridX][theGridY] == SEED_NONE);
	SeedType* aSeedState = &theBoardState->mSeedType[theGridX][theGridY];
	int aCount = 0;
	SeedType aPickArray[6];
	
	for (int i = 0; i < 6; i++)
	{
		SeedType aSeedType;
		switch (i)
		{
		case 0:		aSeedType = SeedType::SEED_PUFFSHROOM;		break;
		case 1:		aSeedType = SeedType::SEED_STARFRUIT;		break;
		case 2:		aSeedType = SeedType::SEED_MAGNETSHROOM;	break;
		case 3:		aSeedType = SeedType::SEED_SNOWPEA;			break;
		case 4:		aSeedType = SeedType::SEED_WALLNUT;			break;
		case 5:		aSeedType = SeedType::SEED_PEASHOOTER;		break;
		default:	TOD_ASSERT();								break;
		}

		if (mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER] && aSeedType == SeedType::SEED_PEASHOOTER)
		{
			aSeedType = SeedType::SEED_REPEATER;
		}
		if (mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM] && aSeedType == SeedType::SEED_PUFFSHROOM)
		{
			aSeedType = SeedType::SEED_FUMESHROOM;
		}
		if (mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT] && aSeedType == SeedType::SEED_WALLNUT)
		{
			aSeedType = SeedType::SEED_TALLNUT;
		}

		theBoardState->mSeedType[theGridX][theGridY] = aSeedType;

		if (theAllowMatches || !BeghouledBoardHasMatch(theBoardState))
		{
			aPickArray[aCount] = aSeedType;
			aCount++;
		}
	}
	
	theBoardState->mSeedType[theGridX][theGridY] = SEED_NONE;
	return (SeedType)TodPickFromArray(aPickArray, aCount);
}

//0x4216E0
void Challenge::BeghouledFillHoles(BeghouledBoardState* theBoardState, bool theAllowMatches)
{
	for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++)
	{
		for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++)
		{
			if (theBoardState->mSeedType[aCol][aRow] == SeedType::SEED_NONE && !mBeghouledEated[aCol][aRow])
			{
				theBoardState->mSeedType[aCol][aRow] = BeghouledPickSeed(aCol, aRow, theBoardState, theAllowMatches);
			}
		}
	}
}

//0x421750
void Challenge::BeghouledCreatePlants(BeghouledBoardState* theOldBoardState, BeghouledBoardState* theNewBoardState)
{
	for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++)
	{
		int aFallY = 80;
		for (int aRow = BEGHOULED_MAX_GRIDSIZEY - 1; aRow >= 0; aRow--)
		{
			SeedType aSeedType = theNewBoardState->mSeedType[aCol][aRow];
			if (theOldBoardState->mSeedType[aCol][aRow] == SEED_NONE && aSeedType != SEED_NONE)
			{
				aFallY -= 100;
				mBoard->NewPlant(aCol, aRow, aSeedType, SEED_NONE)->mY = aFallY;
				BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
			}
		}
	}
}

void Challenge::BeghouledMakeStartBoard()
{
	BeghouledBoardState aEmptyBoardState;
	LoadBeghouledBoardState(&aEmptyBoardState);
	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);

	BeghouledFillHoles(&aBoardState, false);
	TOD_ASSERT(!BeghouledBoardHasMatch(&aBoardState));

	if (!BeghouledBoardHasMatch(&aBoardState))
	{
		BeghouledCreatePlants(&aEmptyBoardState, &aBoardState);
	}
}

//0x421810
void Challenge::BeghouledPopulateBoard()
{
	BeghouledBoardState aEmptyBoardState, aBoardState;
	LoadBeghouledBoardState(&aEmptyBoardState);
	bool aAllowGeneratedCascades = BeghouledBoardHasMatch(&aEmptyBoardState);

	for (int i = 0; i < 2; i++)
	{
		LoadBeghouledBoardState(&aBoardState);
		BeghouledFillHoles(&aBoardState, aAllowGeneratedCascades);
		// 填充后，若不存在可消除的移动，则重新填充 1 次
		if (BeghouledCheckForPossibleMoves(&aBoardState))
			break;
	}

	// 根据填充的结果开始执行创建植物
	BeghouledCreatePlants(&aEmptyBoardState, &aBoardState);
}

//0x421890
bool Challenge::BeghouledCheckForPossibleMoves(BeghouledBoardState* theBoardState)
{
	GameMode aGameMode = mApp->mGameMode;

	for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++)
	{
		for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++)
		{
			if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED)
			{
				if (BeghouledIsValidMove(aCol, aRow, aCol + 1, aRow, theBoardState) || BeghouledIsValidMove(aCol, aRow, aCol, aRow + 1, theBoardState))
				{
					return true;
				}
			}
			else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
			{
				if (BeghouledTwistMoveCausesMatch(aCol, aRow, theBoardState))
				{
					return true;
				}
			}
		}
	}
	return false;
}

void Challenge::BeghouledDragStart(int x, int y)
{
	if (!mBoard->HasLevelAwardDropped())
	{
		mBeghouledMouseCapture = true;
		mBeghouledMouseDownX = x;
		mBeghouledMouseDownY = y;
	}
}

//0x421920
bool Challenge::MouseMove(int x, int y)
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED && !mBoard->HasLevelAwardDropped())
	{
		if (mBeghouledMouseCapture)
		{
			BeghouledDragUpdate(x, y);
			return true;
		}

		HitResult aHitResult;
		mBoard->MouseHitTest(x, y, &aHitResult);
		if (aHitResult.mObjectType == OBJECT_TYPE_PLANT)
			return true;
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mActive)
	{
		if (mChallengeState == STATECHALLENGE_ZEN_FADING)
			mChallengeState = STATECHALLENGE_NORMAL;
		mChallengeStateCounter = 3000;
	}
	return false;
}

//0x4219B0
bool Challenge::UpdateToolTip(int theX, int theY)
{
	if (!mApp->IsSlotMachineLevel())
		return false;
	
	HitResult aHitResult;
	mBoard->MouseHitTest(theX, theY, &aHitResult);
	if (aHitResult.mObjectType != GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE ||
		mBoard->mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL ||
		mChallengeState != ChallengeState::STATECHALLENGE_NORMAL)
		return false;
	
	if (!mBoard->CanTakeSunMoney(25))
	{
		mBoard->mToolTip->SetWarningText(_S("[NOT_ENOUGH_SUN]"));
	}

	Rect aSlotMachineHandleRect = SlotMachineGetHandleRect();
	mBoard->mToolTip->SetLabel(_S("[SLOT_MACHINE_PULL_TOOLTIP]"));
	mBoard->mToolTip->SetPosition(aSlotMachineHandleRect.mX + 15, aSlotMachineHandleRect.mY + 65);
	mBoard->mToolTip->mVisible = true;
	mBoard->mToolTip->mCenter = true;
	return true;
}

//0x421B10
void Challenge::MouseDownWhackAZombie(int theX, int theY)
{
	mApp->ReanimationTryToGet(mBoard->mCursorObject->mReanimCursorID)->mAnimTime = 0.2f;
	mApp->PlayFoley(FOLEY_SWING);

	Zombie* aZombie = nullptr;
	Zombie* aTopZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if (!aZombie->IsDeadOrDying())
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetCircleRectOverlap(theX, theY - 20, 45, aZombieRect))
			{
				if (aTopZombie == nullptr || aZombie->mRenderOrder >= aTopZombie->mRenderOrder)
				{
					aTopZombie = aZombie;
				}
			}
		}
	}

	if (aTopZombie)
	{
		if (aTopZombie->mHelmType != HELMTYPE_NONE)
		{
			if (aTopZombie->mHelmType == HELMTYPE_BUCKET)
			{
				mApp->PlayFoley(FOLEY_SHIELD_HIT);
			}
			else if (aTopZombie->mHelmType == HELMTYPE_TRAFFIC_CONE)
			{
				mApp->PlayFoley(FOLEY_PLASTIC_HIT);
			}

			aTopZombie->TakeHelmDamage(900, 0U);
		}
		else
		{
			mApp->PlayFoley(FOLEY_BONK);
			mApp->AddTodParticle(theX - 3, theY + 9, RENDER_LAYER_ABOVE_UI, PARTICLE_POW);
			aTopZombie->DieWithLoot();
			mBoard->ClearCursor();
		}
	}
}

//0x421E10
void Challenge::AdvanceCrazyDaveDialog()
{
	if (!mBoard->IsScaryPotterDaveTalking() || mApp->mCrazyDaveMessageIndex == -1)
		return;

	if (!mApp->AdvanceCrazyDaveText())
	{
		mApp->CrazyDaveLeave();
		return;
	}

	// “来，我会给你更多花瓶的。” || “这应该他们最后一波了。”
	if (mApp->mCrazyDaveMessageIndex == 2702 || mApp->mCrazyDaveMessageIndex == 2801)
	{
		ScaryPotterPopulate();
		mApp->PlayFoley(FOLEY_PLANT);
		mBoard->PlaceRake();
	}
}

//0x421F10
bool Challenge::MouseDown(int x, int y, int theClickCount, HitResult* theHitResult)
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		return mApp->mZenGarden->MouseDownZenGarden(x, y, theClickCount, theHitResult);
	}

	if (mApp->mGameScene != SCENE_PLAYING)
		return false;

	if (mBoard->IsScaryPotterDaveTalking() && mApp->mCrazyDaveMessageIndex != -1)
	{
		AdvanceCrazyDaveDialog();
		return true;
	}

	if (theHitResult->mObjectType == OBJECT_TYPE_COIN && theClickCount >= 0)
		return false;

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
	{
		if (mChallengeState != STATECHALLENGE_NORMAL)
			return false;

		if (theHitResult->mObjectType == OBJECT_TYPE_PLANT)
		{
			BeghouledDragStart(x, y);
			return true;
		}
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		if (mChallengeState != STATECHALLENGE_NORMAL)
			return false;

		BeghouledTwistMouseDown(x, y);
	}

	if (mApp->IsSlotMachineLevel() && theHitResult->mObjectType == OBJECT_TYPE_SLOT_MACHINE_HANDLE &&
		mBoard->mCursorObject->mCursorType == CURSOR_TYPE_NORMAL && mChallengeState == STATECHALLENGE_NORMAL)
	{
		if (mBoard->TakeSunMoney(25))
		{
			for (int i = 0; i < 3; i++)
			{
				mBoard->mSeedBank->mSeedPackets[i].SlotMachineStart();
			}

			mApp->ReanimationGet(mReanimChallenge)->PlayReanim("anim_pull", REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
			mChallengeState = STATECHALLENGE_SLOT_MACHINE_ROLLING;
			mBoard->SetTutorialState(TUTORIAL_SLOT_MACHINE_COMPLETED);
			mBoard->ClearAdvice(ADVICE_NONE);

			mSlotMachineRollCount++;
			mApp->PlaySample(Sexy::SOUND_SLOT_MACHINE);
		}

		return true;
	}

	if (mApp->IsWhackAZombieLevel() && theHitResult->mObjectType == OBJECT_TYPE_NONE &&
		mBoard->mCursorObject->mCursorType == CURSOR_TYPE_HAMMER && theClickCount >= 0)
	{
		MouseDownWhackAZombie(x, y);
		return true;
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM && theHitResult->mObjectType == OBJECT_TYPE_NONE)
	{
		ZombiquariumMouseDown(x, y);
		return true;
	}

	if (mApp->IsScaryPotterLevel() && theHitResult->mObjectType == OBJECT_TYPE_SCARY_POT)
	{
		ScaryPotterMalletPot((GridItem*)theHitResult->mObject);
		return true;
	}
#ifdef _MOBILE_MINIGAMES
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BUTTERED_POPCORN && theHitResult->mObjectType == OBJECT_TYPE_NONE &&
		mBoard->mCursorObject->mCursorType == CURSOR_TYPE_BUTTER && theClickCount >= 0)
	{
		MouseDownButterAZombie(x, y);
		return true;
	}
#endif

	return false;
}

//0x4221B0
Rect Challenge::SlotMachineGetHandleRect()
{
	return Rect(mBoard->mSeedBank->mX + 473, mBoard->mSeedBank->mY, 55, 80);
}

//0x4221E0
bool Challenge::MouseUp(int x, int y)
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
	{
		if (mBeghouledMouseCapture && !mBoard->mAdvice->IsBeingDisplayed() && mChallengeScore == 0)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_DRAG_TO_MATCH_3]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_DRAG_TO_MATCH_3);
		}

		BeghouledDragCancel();
	}

	return false;
}

//0x422290
void Challenge::ClearCursor()
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
	{
		BeghouledDragCancel();
	}

	if (mApp->IsWhackAZombieLevel() && !mBoard->HasLevelAwardDropped())
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_HAMMER;
	}

#ifdef _DS_MINIGAMES
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE)
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_GLOVE;
	}
#endif
#ifdef _MOBILE_MINIGAMES
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BUTTERED_POPCORN)
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_BUTTER;
	}
#endif
}

//0x4222F0
bool Challenge::UpdateBeghouledPlant(Plant* thePlant)
{
	bool aMoving = false;
	int aDiffX = mBoard->GridToPixelX(thePlant->mPlantCol, thePlant->mRow) - thePlant->mX;
	int aDiffY = mBoard->GridToPixelY(thePlant->mPlantCol, thePlant->mRow) - thePlant->mY;
	int aDelta = mChallengeState == STATECHALLENGE_BEGHOULED_MOVING ? 3 : TodAnimateCurve(90, 30, mChallengeStateCounter, 1, 20, CURVE_EASE_IN);
	int aDeltaX = 0, aDeltaY = 0;

	if (aDiffX > 0)
	{
		aDeltaX = min(aDelta, aDiffX);
		thePlant->mX += aDeltaX;
		aMoving = true;
	}
	else if (aDiffX < 0)
	{
		aDeltaX = -min(aDelta, -aDiffX);
		thePlant->mX += aDeltaX;
		aMoving = true;
	}
	if (aDiffY > 0)
	{
		aDeltaY = min(aDelta, aDiffY);
		thePlant->mY += aDeltaY;
		aMoving = true;
	}
	else if (aDiffY < 0)
	{
		aDeltaY = -min(aDelta, -aDiffY);
		thePlant->mY += aDeltaY;
		aMoving = true;
	}

	if (thePlant->mState == STATE_MAGNETSHROOM_CHARGING || thePlant->mState == STATE_MAGNETSHROOM_SUCKING)
	{
		thePlant->mMagnetItems[0].mPosX += aDeltaX;
		thePlant->mMagnetItems[0].mPosY += aDeltaY;
	}

	return aMoving;
}

//0x422480
void Challenge::BeghouledFlashPlant(int theFlashX, int theFlashY, int theFromX, int theFromY, int theToX, int theToY)
{
	if (theFlashX == theFromX && theFlashY == theFromY)
	{
		theFlashX = theToX;
		theFlashY = theToY;
	}
	else if (theFlashX == theToX && theFlashY == theToY)
	{
		theFlashX = theFromX;
		theFlashY = theFromY;
	}

	Plant* aFlashPlant = mBoard->GetTopPlantAt(theFlashX, theFlashY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
	if (aFlashPlant && aFlashPlant->mBeghouledFlashCountdown <= 300)
		aFlashPlant->mBeghouledFlashCountdown = 300;
}

//0x422510
bool Challenge::BeghouledTwistFlashMatch(BeghouledBoardState* theBoardState, int theGridX, int theGridY)
{
	if (!BeghouledTwistMoveCausesMatch(theGridX, theGridY, theBoardState))
		return false;

	for (int i = 0; i < 4; i++)
	{
		Plant* aPlant = mBoard->GetTopPlantAt(theGridX + (i % 2), theGridY + (i / 2), PlantPriority::TOPPLANT_ANY);
		if (aPlant && aPlant->mBeghouledFlashCountdown <= 300)
		{
			aPlant->mBeghouledFlashCountdown = 300;
		}
	}
	return true;
}

//0x422770
bool Challenge::BeghouledFlashFromBoardState(BeghouledBoardState* theBoardState, int theFromX, int theFromY, int theToX, int theToY)
{
	TOD_ASSERT(theFromX >= 0 && theFromX < BEGHOULED_MAX_GRIDSIZEX && theFromY >= 0 && theFromY < BEGHOULED_MAX_GRIDSIZEY);
	TOD_ASSERT(theToX >= 0 && theToX < BEGHOULED_MAX_GRIDSIZEX && theToY >= 0 && theToY < BEGHOULED_MAX_GRIDSIZEY);

	if (mBeghouledEated[theFromX][theFromY] || mBeghouledEated[theToX][theToY])
		return false;

	SeedType aFromSeedType = theBoardState->mSeedType[theFromX][theFromY];
	SeedType aToSeedType = theBoardState->mSeedType[theToX][theToY];
	theBoardState->mSeedType[theFromX][theFromY] = aToSeedType;
	theBoardState->mSeedType[theToX][theToY] = aFromSeedType;

	bool aHasMatch = false;
	for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++)
	{
		for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++)
		{
			if (BeghouledHorizontalMatchLength(aCol, aRow, theBoardState) >= 3)
			{
				for (int i = 0; i < 3; i++)
				{
					BeghouledFlashPlant(aCol + i, aRow, theFromX, theFromY, theToX, theToY);
				}
			}

			else if (BeghouledVerticalMatchLength(aCol, aRow, theBoardState) >= 3)
			{
				for (int i = 0; i < 3; i++)
				{
					BeghouledFlashPlant(aCol, aRow + i, theFromX, theFromY, theToX, theToY);
				}
			}
			else continue;

			aHasMatch = true;
			break;
		}
	}

	theBoardState->mSeedType[theFromX][theFromY] = aFromSeedType;
	theBoardState->mSeedType[theToX][theToY] = aToSeedType;
	return aHasMatch;
}

//0x4228E0
void Challenge::BeghouledCancelMatchFlashing()
{
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant->mEatenFlashCountdown >= 25)
			aPlant->mEatenFlashCountdown = 25;
	}
}

//0x422930
void Challenge::BeghouledFlashAMatch()
{
	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);
	
	GameMode aGameMode = mApp->mGameMode;
	if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED)
	{
		for (int aRow = 0; aRow <= BEGHOULED_MAX_GRIDSIZEY - 1; aRow++)
		{
			for (int aCol = 0; aCol <= BEGHOULED_MAX_GRIDSIZEX - 1; aCol++)
			{
				if ((aCol < BEGHOULED_MAX_GRIDSIZEX - 1 && BeghouledFlashFromBoardState(&aBoardState, aCol, aRow, aCol + 1, aRow)) ||
					(aRow < BEGHOULED_MAX_GRIDSIZEY - 1 && BeghouledFlashFromBoardState(&aBoardState, aCol, aRow, aCol, aRow + 1)))
					return;
			}
		}
	}
	else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		for (int aRow = 0; aRow <= BEGHOULED_MAX_GRIDSIZEY - 1; aRow++)
		{
			for (int aCol = 0; aCol <= BEGHOULED_MAX_GRIDSIZEX - 1; aCol++)
			{
				if (BeghouledTwistFlashMatch(&aBoardState, aCol, aRow))
					return;
			}
		}
	}
}

//0x4229F0
void Challenge::UpdateBeghouled()
{
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, BEGHOULED_WINNING_SCORE, mChallengeScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);

	bool aMovingPlant = false;
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (UpdateBeghouledPlant(aPlant))
		{
			aMovingPlant = true;
		}
	}

	if (mBoard->mSeedBank->mNumPackets > 4 && !mBoard->mAdvice->IsBeingDisplayed() && !mBoard->mHelpDisplayed[ADVICE_BEGHOULED_USE_CRATER_2])
	{
		int aCost = mBoard->GetCurrentPlantCost(SEED_BEGHOULED_BUTTON_CRATER, SEED_NONE);
		if (mBoard->CanTakeSunMoney(aCost) && BeghouledCanClearCrater() && !mBoard->HasLevelAwardDropped())
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_USE_CRATER_2]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_USE_CRATER_2);
		}
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST && mChallengeState == STATECHALLENGE_NORMAL)
	{
		if (BeghouledTwistSquareFromMouse(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, mChallengeGridX, mChallengeGridY))
		{
			BeghouledBoardState aBoardState;
			LoadBeghouledBoardState(&aBoardState);
			if (!BeghouledTwistValidMove(mChallengeGridX, mChallengeGridY, &aBoardState))
			{
				mChallengeGridX = -1;
				mChallengeGridY = -1;
			}
		}
	}
	else
	{
		mChallengeGridX = -1;
		mChallengeGridY = -1;
	}

	if (!aMovingPlant && (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING))
	{
		mChallengeState = STATECHALLENGE_NORMAL;
		mChallengeStateCounter = 1500;

		BeghouledBoardState aBoardState;
		LoadBeghouledBoardState(&aBoardState);
		BeghouledRemoveMatches(&aBoardState);
		LoadBeghouledBoardState(&aBoardState);
		BeghouledMakePlantsFall(&aBoardState);
		BeghouledPopulateBoard();

		if (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING)
			return;

		mChallengeStateCounter = 1500;
		mBeghouledMatchesThisMove = 0;
		BeghouledCheckStuckState();
	}

	if (mChallengeStateCounter)
	{
		mChallengeStateCounter--;
		if (mChallengeStateCounter <= 0 && !mBoard->HasLevelAwardDropped())
		{
			if (mChallengeState == STATECHALLENGE_NORMAL)
			{
				BeghouledFlashAMatch();
				mChallengeStateCounter = 1500;
			}
			else if (mChallengeState == STATECHALLENGE_BEGHOULED_NO_MATCHES)
			{
				mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, RENDER_LAYER_TOP, PARTICLE_SCREEN_FLASH);
				BeghouledShuffle();
			}
		}
	}
}

//0x422CD0
void Challenge::UpdateConveyorBelt()
{
	if (mBoard->HasLevelAwardDropped())
		return;

	if (!mHadInitBombs && mBoard->mSeedBank->GetNumSeedsOnConveyorBelt() == 10) {
		mHadInitBombs = true;
	}

	mBoard->mSeedBank->UpdateConveyorBelt();
	mConveyorBeltCounter--;
	if (mConveyorBeltCounter > 0)
		return;

	float aConveyorSpeedMultiplier = 1;
	if (mApp->IsFinalBossLevel())
	{
		aConveyorSpeedMultiplier = 0.875f;
	}
	else if (mApp->IsShovelLevel() || mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		aConveyorSpeedMultiplier = 1.5f;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		aConveyorSpeedMultiplier = 2.0f;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		aConveyorSpeedMultiplier = 3.0f;
	}
#ifdef _DS_MINIGAMES
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_BOMB_ALL_TOGETHER)
	{
		aConveyorSpeedMultiplier = 0.0f;
	}
#endif
	int aNumSeedsOnConveyor = mBoard->mSeedBank->GetNumSeedsOnConveyorBelt();
	mConveyorBeltCounter = aConveyorSpeedMultiplier * (aNumSeedsOnConveyor > 8 ? 1000 : aNumSeedsOnConveyor > 6 ? 500 : aNumSeedsOnConveyor > 4 ? 425 : 400);

	TodWeightedArray<int> aSeedPickArray[20];
	int aSeedPickCount = 0;
	if (mBoard->mLevel == 10)
	{
		aSeedPickCount = 7;
		aSeedPickArray[0].mItem = SEED_PEASHOOTER;
		aSeedPickArray[0].mWeight = 20;
		aSeedPickArray[1].mItem = SEED_CHERRYBOMB;
		aSeedPickArray[1].mWeight = 20;
		aSeedPickArray[2].mItem = SEED_WALLNUT;
		aSeedPickArray[2].mWeight = 15;
		aSeedPickArray[3].mItem = SEED_REPEATER;
		aSeedPickArray[3].mWeight = 20;
		aSeedPickArray[4].mItem = SEED_SNOWPEA;
		aSeedPickArray[4].mWeight = 10;
		aSeedPickArray[5].mItem = SEED_CHOMPER;
		aSeedPickArray[5].mWeight = 5;
		aSeedPickArray[6].mItem = SEED_POTATOMINE;
		aSeedPickArray[6].mWeight = 10;
	}
	else if (mBoard->mLevel == 20)
	{
		aSeedPickCount = 7;
		aSeedPickArray[0].mItem = SEED_GRAVEBUSTER;
		aSeedPickArray[0].mWeight = 20;
		aSeedPickArray[1].mItem = SEED_ICESHROOM;
		aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_DOOMSHROOM;
		aSeedPickArray[2].mWeight = 15;
		aSeedPickArray[3].mItem = SEED_HYPNOSHROOM;
		aSeedPickArray[3].mWeight = 10;
		aSeedPickArray[4].mItem = SEED_SCAREDYSHROOM;
		aSeedPickArray[4].mWeight = 15;
		aSeedPickArray[5].mItem = SEED_FUMESHROOM;
		aSeedPickArray[5].mWeight = 15;
		aSeedPickArray[6].mItem = SEED_PUFFSHROOM;
		aSeedPickArray[6].mWeight = 10;
	}
	else if (mBoard->mLevel == 30)
	{
		aSeedPickCount = 8;
		aSeedPickArray[0].mItem = SEED_LILYPAD;
		aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_SQUASH;
		aSeedPickArray[1].mWeight = 5;
		aSeedPickArray[2].mItem = SEED_THREEPEATER;
		aSeedPickArray[2].mWeight = 25;
		aSeedPickArray[3].mItem = SEED_TANGLEKELP;
		aSeedPickArray[3].mWeight = 5;
		aSeedPickArray[4].mItem = SEED_JALAPENO;
		aSeedPickArray[4].mWeight = 10;
		aSeedPickArray[5].mItem = SEED_SPIKEWEED;
		aSeedPickArray[5].mWeight = 10;
		aSeedPickArray[6].mItem = SEED_TORCHWOOD;
		aSeedPickArray[6].mWeight = 10;
		aSeedPickArray[7].mItem = SEED_TALLNUT;
		aSeedPickArray[7].mWeight = 10;
	}
	else if (mBoard->mLevel == 40)
	{
		aSeedPickCount = 8;
		aSeedPickArray[0].mItem = SEED_LILYPAD;
		aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_SEASHROOM;
		aSeedPickArray[1].mWeight = 10;
		aSeedPickArray[2].mItem = SEED_MAGNETSHROOM;
		aSeedPickArray[2].mWeight = 5;
		aSeedPickArray[3].mItem = SEED_BLOVER;
		aSeedPickArray[3].mWeight = 5;
		aSeedPickArray[4].mItem = SEED_CACTUS;
		aSeedPickArray[4].mWeight = 15;
		aSeedPickArray[5].mItem = SEED_STARFRUIT;
		aSeedPickArray[5].mWeight = 25;
		aSeedPickArray[6].mItem = SEED_SPLITPEA;
		aSeedPickArray[6].mWeight = 5;
		aSeedPickArray[7].mItem = SEED_PUMPKINSHELL;
		aSeedPickArray[7].mWeight = 10;
	}
	else if (mApp->IsFinalBossLevel())
	{
		aSeedPickCount = 6;
		aSeedPickArray[0].mItem = SEED_FLOWERPOT;
		aSeedPickArray[0].mWeight = 55;
		aSeedPickArray[1].mItem = SEED_MELONPULT;
		aSeedPickArray[1].mWeight = 10;
		aSeedPickArray[2].mItem = SEED_JALAPENO;
		aSeedPickArray[2].mWeight = 12;
		aSeedPickArray[3].mItem = SEED_CABBAGEPULT;
		aSeedPickArray[3].mWeight = 10;
		aSeedPickArray[4].mItem = SEED_KERNELPULT;
		aSeedPickArray[4].mWeight = 5;
		aSeedPickArray[5].mItem = SEED_ICESHROOM;
		aSeedPickArray[5].mWeight = 8;
	}
	else if (mApp->IsShovelLevel())
	{
		aSeedPickCount = 1;
		aSeedPickArray[0].mItem = SEED_PEASHOOTER;
		aSeedPickArray[0].mWeight = 100;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2)
	{
		aSeedPickCount = 3;
		aSeedPickArray[0].mItem = SEED_WALLNUT;
		aSeedPickArray[0].mWeight = 85;
		aSeedPickArray[1].mItem = SEED_EXPLODE_O_NUT;
		aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_GIANT_WALLNUT;
		aSeedPickArray[2].mWeight = 15;
	}
	else if (mApp->IsWallnutBowlingLevel())
	{
		aSeedPickCount = 2;
		aSeedPickArray[0].mItem = SEED_WALLNUT;
		aSeedPickArray[0].mWeight = 85;
		aSeedPickArray[1].mItem = SEED_EXPLODE_O_NUT;
		aSeedPickArray[1].mWeight = 15;
	}
	else if (mApp->IsLittleTroubleLevel())
	{
		aSeedPickCount = 4;
		aSeedPickArray[0].mItem = SEED_LILYPAD;
		aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_WALLNUT;
		aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_PEASHOOTER;
		aSeedPickArray[2].mWeight = 25;
		aSeedPickArray[3].mItem = SEED_CHERRYBOMB;
		aSeedPickArray[3].mWeight = 35;
	}
	else if (mApp->IsStormyNightLevel())
	{
		aSeedPickCount = 5;
		aSeedPickArray[0].mItem = SEED_LILYPAD;
		aSeedPickArray[0].mWeight = 30;
		aSeedPickArray[1].mItem = SEED_CACTUS;
		aSeedPickArray[1].mWeight = 10;
		aSeedPickArray[2].mItem = SEED_PEASHOOTER;
		aSeedPickArray[2].mWeight = 20;
		aSeedPickArray[3].mItem = SEED_PUFFSHROOM;
		aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_CHERRYBOMB;
		aSeedPickArray[4].mWeight = 25;
	}
	else if (mApp->IsBungeeBlitzLevel())
	{
		aSeedPickCount = 4;
		aSeedPickArray[0].mItem = SEED_FLOWERPOT;
		aSeedPickArray[0].mWeight = 50;
		aSeedPickArray[1].mItem = SEED_CHOMPER;
		aSeedPickArray[1].mWeight = 25;
		aSeedPickArray[2].mItem = SEED_PUMPKINSHELL;
		aSeedPickArray[2].mWeight = 15;
		aSeedPickArray[3].mItem = SEED_CHERRYBOMB;
		aSeedPickArray[3].mWeight = 10;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		aSeedPickCount = 6;
		aSeedPickArray[0].mItem = SEED_PEASHOOTER;
		aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_REPEATER;
		aSeedPickArray[1].mWeight = 20;
		aSeedPickArray[2].mItem = SEED_TORCHWOOD;
		aSeedPickArray[2].mWeight = 10;
		aSeedPickArray[3].mItem = SEED_CACTUS;
		aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_WALLNUT;
		aSeedPickArray[4].mWeight = 15;
		aSeedPickArray[5].mItem = SEED_CHERRYBOMB;
		aSeedPickArray[5].mWeight = 15;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		aSeedPickCount = 6;
		aSeedPickArray[0].mItem = SEED_FLOWERPOT;
		aSeedPickArray[0].mWeight = 155;
		aSeedPickArray[1].mItem = SEED_MELONPULT;
		aSeedPickArray[1].mWeight = 5;
		aSeedPickArray[2].mItem = SEED_CHOMPER;
		aSeedPickArray[2].mWeight = 5;
		aSeedPickArray[3].mItem = SEED_PUMPKINSHELL;
		aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_JALAPENO;
		aSeedPickArray[4].mWeight = 10;
		aSeedPickArray[5].mItem = SEED_SQUASH;
		aSeedPickArray[5].mWeight = 10;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		aSeedPickCount = 6;
		aSeedPickArray[0].mItem = SEED_PEASHOOTER;
		aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_WALLNUT;
		aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_KERNELPULT;
		aSeedPickArray[2].mWeight = 5;
		aSeedPickArray[3].mItem = SEED_SQUASH;
		aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_LILYPAD;
		aSeedPickArray[4].mWeight = 30;
		aSeedPickArray[5].mItem = SEED_ICESHROOM;
		aSeedPickArray[5].mWeight = 10;
	}
#ifdef _DS_MINIGAMES
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_BOMB_ALL_TOGETHER)
	{
		if (mBombsLeft > 0)
		{
			aSeedPickCount = 6;
			aSeedPickArray[0].mItem = SEED_POTATOMINE;
			aSeedPickArray[0].mWeight = 340;
			aSeedPickArray[1].mItem = SEED_WALLNUT;
			aSeedPickArray[1].mWeight = 340;
			aSeedPickArray[2].mItem = SEED_CHERRYBOMB;
			aSeedPickArray[2].mWeight = 25;
			aSeedPickArray[3].mItem = SEED_JALAPENO;
			aSeedPickArray[3].mWeight = 25;
			aSeedPickArray[4].mItem = SEED_DOOMSHROOM;
			aSeedPickArray[4].mWeight = 15;
			aSeedPickArray[5].mItem = SEED_INSTANT_COFFEE;
			aSeedPickArray[5].mWeight = 15;
		}
	}
#endif
	else TOD_ASSERT();

	for (int i = 0; i < aSeedPickCount; i++)
	{
		TodWeightedArray<int>& aSeedPick = aSeedPickArray[i];
		SeedType aSeedType = (SeedType)aSeedPick.mItem;
		int aCountInBank = mBoard->mSeedBank->CountOfTypeOnConveyorBelt(aSeedType);
		int aTotalCount = mBoard->CountPlantByType(aSeedType) + aCountInBank;

		if (aSeedType == SEED_GRAVEBUSTER)
		{
			if (mBoard->GetGraveStonesCount() <= aTotalCount)
			{
				aSeedPick.mWeight = 0;
				continue;
			}
		}
		else if (aSeedType == SEED_LILYPAD)
		{
			aSeedPick.mWeight = TodAnimateCurve(0, 18, aTotalCount, aSeedPick.mWeight, 1, CURVE_LINEAR);
		}
		else if (aSeedType == SEED_FLOWERPOT)
		{
			aSeedPick.mWeight = TodAnimateCurve(0, mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN ? 45 : 35, aTotalCount, aSeedPick.mWeight, 1, CURVE_LINEAR);
		}

#ifdef _DS_MINIGAMES
		if (mApp->mGameMode == GAMEMODE_CHALLENGE_BOMB_ALL_TOGETHER)
		{
			if (aSeedType == SEED_POTATOMINE) {
				aSeedPick.mWeight = TodAnimateCurve(0, 12, aTotalCount, aSeedPick.mWeight, 0, CURVE_LINEAR);
			}
			else if (aSeedType == SEED_WALLNUT) {
				aSeedPick.mWeight = TodAnimateCurve(0, 12, aTotalCount, aSeedPick.mWeight, 0, CURVE_LINEAR);
			}

			if (aSeedPick.mWeight == 0)
				continue;
		}
#endif

		if (mApp->IsFinalBossLevel())
		{
			if (aSeedType == SEED_MELONPULT || aSeedType == SEED_KERNELPULT || aSeedType == SEED_CABBAGEPULT)
			{
				int aEmptyPots = mBoard->CountEmptyPotsOrLilies(SEED_FLOWERPOT);
				if (aEmptyPots <= 2)
				{
					aSeedPick.mWeight /= 5;
				}
				else if (aEmptyPots <= 5)
				{
					aSeedPick.mWeight /= 3;
				}
			}

			bool found = false;
			Zombie* mBoss = nullptr;
			while (mBoard->IterateZombies(mBoss)) {
				if (mBoss->mZombieType == ZombieType::ZOMBIE_BOSS && mBoss->mZombiePhase == PHASE_BOSS_DROP_RV) {
					found = true;
					break;
				}
			}

			if (aSeedType == SEED_FLOWERPOT && found)
			{
				aSeedPick.mWeight = 500;
			}
		}

		if (aSeedPickCount > 2)
		{
			if (aCountInBank >= 4)
			{
				aSeedPick.mWeight = 1;
			}
			else if (aCountInBank >= 3)
			{
				aSeedPick.mWeight = 5;
			}
			else if (aSeedType == mLastConveyorSeedType)
			{
				aSeedPick.mWeight /= 2;
			}
		}
	}

	if (aSeedPickCount == 0)
		return;

	SeedType aSeedType = (SeedType)TodPickFromWeightedArray(aSeedPickArray, aSeedPickCount);

//#ifdef _DS_MINIGAMES
//	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BOMB_ALL_TOGETHER && mHadInitBombs && mBoard->mSeedBank->mNumPackets != mBoard->mSeedBank->GetNumSeedsOnConveyorBelt())
//	{
//		if (aSeedType == SEED_POTATOMINE || aSeedType == SEED_CHERRYBOMB || aSeedType == SEED_JALAPENO || aSeedType == SEED_DOOMSHROOM)
//			mBombsLeft = max(0, mBombsLeft - 1);
//	}
//#endif

	mBoard->mSeedBank->AddSeed(aSeedType);
	mLastConveyorSeedType = aSeedType;
}

//0x4234A0
void Challenge::UpdateRainingSeeds()
{
	if (mBoard->HasLevelAwardDropped() || --mChallengeStateCounter != 0)
		return;

	mChallengeStateCounter = RandRangeInt(500, 999);

	Coin* aCoin = mBoard->AddCoin(RandRangeInt(100, 649), 60, COIN_USABLE_SEED_PACKET, COIN_MOTION_FROM_SKY_SLOW);

	SeedType aSeedType;
	do
		aSeedType = (SeedType)Rand(mApp->GetSeedsAvailable());
	while (
		mBoard->SeedNotRecommendedForLevel(aSeedType) || 
		!mApp->SeedTypeAvailable(aSeedType) || 
		Plant::IsUpgrade(aSeedType) || 
		aSeedType == SEED_SUNFLOWER || 
		aSeedType == SEED_TWINSUNFLOWER || 
		aSeedType == SEED_INSTANT_COFFEE || 
		aSeedType == SEED_UMBRELLA || 
		aSeedType == SEED_SUNSHROOM || 
		aSeedType == SEED_IMITATER
		);
	if (Rand(100) < TodAnimateCurve(0, 18, mBoard->CountPlantByType(SEED_LILYPAD), 30, 1, CURVE_LINEAR))
		aSeedType = SEED_LILYPAD;

	aCoin->mUsableSeedType = aSeedType;
}

//0x423670
void Challenge::UpdateStormyNight()
{
	if (mBoard->mPaused)
	{
		if (mChallengeStateCounter == 1)
			return;

		if (mChallengeStateCounter == 150 && mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_1)
		{
			mChallengeStateCounter = 1;
			return;
		}
	}
	else
	{
		mChallengeStateCounter--;
	}

	if ((mChallengeStateCounter == 300 && (mChallengeState == STATECHALLENGE_STORM_FLASH_1 || mChallengeState == STATECHALLENGE_STORM_FLASH_2)) ||
		(mChallengeStateCounter == 150 && (mChallengeState == STATECHALLENGE_STORM_FLASH_1 || mChallengeState == STATECHALLENGE_STORM_FLASH_3)))
	{
		mApp->PlayFoley(FoleyType::FOLEY_THUNDER);
	}
	if (mChallengeStateCounter > 0)
		return;

	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	{
		mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(-50, 50);
		mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_3;
		return;
	}
	else if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
		mChallengeStateCounter = 0;
		return;
	}
	else
	{
		//判断是否存在雪人僵尸，存在则状态倒计时从 350~450 随机
		if (mBoard->CountZombieByType(ZombieType::ZOMBIE_YETI))
		{
			mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(200, 300);
		}
		else
		{
			int aMaxDur = Sexy::Rand(2) ? 400 : 750;
			mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(300, aMaxDur);
		}

		mChallengeState = (ChallengeState)RandRangeInt((int)STATECHALLENGE_STORM_FLASH_1, (int)STATECHALLENGE_STORM_FLASH_3);
	}
}

//0x423800
void Challenge::UpdateSlotMachine()
{
	int aSunMoney = ClampInt(mBoard->mSunMoney, 0, 2000);
	if (aSunMoney >= SLOT_MACHINE_WINNING_SCORE - 100)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_ALMOST_THERE]"), MESSAGE_STYLE_HINT_FAST, ADVICE_ALMOST_THERE);
	}
	if (aSunMoney >= 2000)
	{
		SpawnLevelAward(4, 2);
		mBoard->ClearAdvice(ADVICE_NONE);
	}
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, SLOT_MACHINE_WINNING_SCORE, aSunMoney, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);

	if (!mBoard->mAdvice->IsBeingDisplayed())
	{
		SexyString aMsg = TodReplaceNumberString(_S("[ADVICE_SLOT_MACHINE_COLLECT_SUN]"), _S("{SCORE}"), SLOT_MACHINE_WINNING_SCORE);
		mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_SLOT_MACHINE, ADVICE_SLOT_MACHINE_COLLECT_SUN);
	}

	if (mChallengeState != STATECHALLENGE_SLOT_MACHINE_ROLLING)
	{
		if (!mBoard->mAdvice->IsBeingDisplayed() && !mBoard->HasLevelAwardDropped())
		{
			mBoard->DisplayAdviceAgain(_S("[ADVICE_SLOT_MACHINE_SPIN_AGAIN]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_SLOT_MACHINE_SPIN_AGAIN);
		}
	}
	else if (mBoard->mSeedBank->mSeedPackets[0].mSlotMachineCountDown <= 0)
	{
		mApp->ReanimationGet(mReanimChallenge)->PlayReanim("anim_return", REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
		mChallengeState = STATECHALLENGE_NORMAL;

		SeedType aPacket1 = mBoard->mSeedBank->mSeedPackets[0].mPacketType;
		SeedType aPacket2 = mBoard->mSeedBank->mSeedPackets[1].mPacketType;
		SeedType aPacket3 = mBoard->mSeedBank->mSeedPackets[2].mPacketType;
		if (aPacket1 != aPacket2 || aPacket2 != aPacket3)
		{
			if (aPacket1 == aPacket2 || aPacket2 == aPacket3 || aPacket1 == aPacket3)
			{
				mApp->PlayFoley(FOLEY_ART_CHALLENGE);
				SeedType aSeedType = (aPacket1 == aPacket2 || aPacket1 == aPacket3) ? aPacket1 : aPacket2;
				if (aSeedType == SEED_SLOT_MACHINE_DIAMOND)
				{
					mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_2_DIAMONDS]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
					mBoard->AddCoin(360, 85, COIN_DIAMOND, COIN_MOTION_COIN);
				}
				else if (aSeedType == SEED_SLOT_MACHINE_SUN)
				{
					mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_2_SUNS]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
					for (int i = 0; i < 4; i++)
					{
						mBoard->AddCoin(320 + i * 15, 85, COIN_SUN, COIN_MOTION_COIN);
					}
				}
				else
				{
					mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_2_OF_A_KIND]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
					mBoard->AddCoin(360, 85, COIN_USABLE_SEED_PACKET, COIN_MOTION_COIN)->mUsableSeedType = aSeedType;
				}
			}
		}
		else
		{
			mApp->PlayFoley(FOLEY_ART_CHALLENGE);
			if (aPacket1 == SEED_SLOT_MACHINE_DIAMOND)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_DIAMOND_JACKPOT]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				for (int i = 0; i < 5; i++)
				{
					mBoard->AddCoin(320 + i * 12, 85, COIN_DIAMOND, COIN_MOTION_COIN);
				}
			}
			else if (aPacket1 == SEED_SLOT_MACHINE_SUN)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_SUN_JACKPOT]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				for (int i = 0; i < 20; i++)
				{
					mBoard->AddCoin(320 + i * 3, 85, COIN_SUN, COIN_MOTION_COIN);
				}
			}
			else
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_3_OF_A_KIND]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				for (int i = 0; i < 3; i++)
				{
					mBoard->AddCoin(320 + i * 20, 85, COIN_USABLE_SEED_PACKET, COIN_MOTION_COIN)->mUsableSeedType = aPacket1;
				}
			}
		}
	}
}

//0x4244C0
void Challenge::BeghouledCheckStuckState()
{
	if (mChallengeState != STATECHALLENGE_NORMAL || mBoard->HasLevelAwardDropped())
		return;

	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);
	if (!BeghouledCheckForPossibleMoves(&aBoardState))
	{
		mChallengeState = STATECHALLENGE_BEGHOULED_NO_MATCHES;
		mChallengeStateCounter = 500;
		mBoard->DisplayAdviceAgain(_S("[ADVICE_BEGHOULED_NO_MOVES]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_NO_MOVES);
	}
}

//0x424590
void Challenge::ZombieAtePlant(Zombie* theZombie, Plant* thePlant)
{
	// theZombie 参数在原版中被优化删去，此处参考内测版将其保留。注意：传入的 theZombie 可能为 nullptr
	if (mApp->mGameMode != GAMEMODE_CHALLENGE_BEGHOULED && mApp->mGameMode != GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		return;

	mBeghouledEated[thePlant->mPlantCol][thePlant->mRow] = true;

	if (mBoard->mSeedBank->mNumPackets == 4)
	{
		mBoard->mSeedBank->mSeedPackets[4].SetPacketType(SEED_BEGHOULED_BUTTON_CRATER);
		mBoard->mSeedBank->mNumPackets = 5;
		mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_USE_CRATER_1]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_USE_CRATER_1);
	}

	BeghouledCheckStuckState();
	BeghouledUpdateCraters();
}

//0x4246B0
void Challenge::Update()
{
	if (mApp->IsStormyNightLevel())
		UpdateStormyNight();

	if (mBoard->mPaused)
	{
		if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		{
			mChallengeGridX = -1;
			mChallengeGridY = -1;
		}
		return;
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS || mApp->IsStormyNightLevel())
	{
		UpdateRain();
	}

	if (mApp->mGameScene != SCENE_PLAYING && mApp->mGameMode != GAMEMODE_TREE_OF_WISDOM)
		return;

	if (mBoard->HasConveyorBeltSeedBank())
	{
		UpdateConveyorBelt();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		UpdateBeghouled();
	}
	if (mApp->IsScaryPotterLevel())
	{
		ScaryPotterUpdate();
	}
	if ((mApp->IsScaryPotterLevel() || mApp->IsWhackAZombieLevel()) && mBoard->mSeedBank->mY < 0)
	{
		if (mBoard->mSunMoney + mBoard->CountSunBeingCollected() > 0 || mBoard->mSeedBank->mY > Sexy::IMAGE_SEEDBANK->mWidth)
		{
			mBoard->mSeedBank->mY += 2;
			if (mBoard->mSeedBank->mY > 0)
			{
				mBoard->mSeedBank->mY = 0;
			}
		}
	}

	if (mApp->IsWhackAZombieLevel())
	{
		WhackAZombieUpdate();
	}
	if (mApp->IsIZombieLevel())
	{
		IZombieUpdate();
	}
	if (mApp->IsSlotMachineLevel())
	{
		UpdateSlotMachine();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_SPEED)
	{
		mBoard->UpdateGame();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		UpdateRainingSeeds();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		UpdatePortalCombat();
	}
	if (mApp->IsSquirrelLevel())
	{
		SquirrelUpdate();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		ZombiquariumUpdate();
	}
	if (mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM)
	{
		TreeOfWisdomUpdate();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ICE && mBoard->mMainCounter == 3000)
	{
		mApp->PlayFoley(FOLEY_FLOOP);
		mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);
	}
	if (mApp->IsLastStand())
	{
		LastStandUpdate();
	}
#ifdef _DS_MINIGAMES
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE)
	{
		HeatWaveUpdate();
	}
#endif

	/*if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		if (mApp->IsScreenSaver() && mApp->mZenGarden->IsStinkySleeping())
		{
			float rms = mApp->mVoiceVolume / SHOUT_THRESHOLD;
			if (rms >= 0.4f)
				mApp->mZenGarden->WakeStinky();
		}
	}*/
	
	Reanimation* aReanim = mApp->ReanimationTryToGet(mReanimChallenge);
	if (aReanim && aReanim->mIsAttachment)
	{
		aReanim->Update();
	}
}

//0x4249F0
SeedType Challenge::GetArtChallengeSeed(int theGridX, int theGridY)
{
	if (theGridY < 6)
	{
		TOD_ASSERT(theGridX >= 0 && theGridX < ART_CHALLEGE_SIZE_X && theGridY >= 0);

		GameMode aGameMode = mApp->mGameMode;
		if (aGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT)		return gArtChallengeWallnut[theGridY][theGridX];
		if (aGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER)	return gArtChallengeSunFlower[theGridY][theGridX];
		if (aGameMode == GAMEMODE_CHALLENGE_SEEING_STARS)				return gArtChallengeStarFruit[theGridY][theGridX];
	}
	return SEED_NONE;
}

//0x424A40
void Challenge::SpawnLevelAward(int theGridX, int theGridY)
{
	if (mBoard->HasLevelAwardDropped())
		return;

	float aPosX = mBoard->GridToPixelX(theGridX, theGridY) + 40;
	float aPosY = mBoard->GridToPixelY(theGridX, theGridY) + 40;
	CoinType aCoinType = 
		mApp->IsFirstTimeAdventureMode() ? COIN_FINAL_SEED_PACKET : 
		mApp->IsAdventureMode() || mApp->HasBeatenChallenge(mApp->mGameMode) ? COIN_AWARD_MONEY_BAG : COIN_TROPHY;
	
	mBoard->mLevelAwardSpawned = true;
	mApp->mBoardResult = BOARDRESULT_WON;
	mApp->PlayFoley(FOLEY_SPAWN_SUN);
	Coin* aCoin = mBoard->AddCoin(aPosX, aPosY, aCoinType, COIN_MOTION_COIN);
	mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, RENDER_LAYER_TOP, PARTICLE_SCREEN_FLASH);

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		aCoin->Collect();
	}
	else if (!mApp->IsIZombieLevel())
	{
		Zombie* aZombie = nullptr;
		while (mBoard->IterateZombies(aZombie))
		{
			if (!aZombie->IsDeadOrDying())
			{
				aZombie->TakeDamage(1800, 0U);
			}
		}
	}
}

//0x424C90
void Challenge::CheckForCompleteArtChallenge(int theGridX, int theGridY)
{
	if (mBoard->HasLevelAwardDropped())
		return;

	for (int aGridY = 0; aGridY < MAX_GRID_SIZE_Y; aGridY++)
	{
		for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++)
		{
			SeedType aSeedType = GetArtChallengeSeed(aGridX, aGridY);
			if (aSeedType != SEED_NONE)
			{
				Plant* aPlant = mBoard->GetTopPlantAt(aGridX, aGridY, TOPPLANT_ONLY_NORMAL_POSITION);
				if (aPlant == nullptr || aPlant->mSeedType != aSeedType)
				{
					return;
				}
			}
		}
	}
	SpawnLevelAward(theGridX, theGridY);
}

//0x424DE0
void Challenge::DrawArtChallenge(Graphics* g)
{
	g->SetColorizeImages(true);
	g->SetColor(Color(255, 255, 255, 100));

	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)
	{
		for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++)
		{
			SeedType aSeedType = GetArtChallengeSeed(aCol, aRow);
			if (aSeedType != SEED_NONE && mBoard->GetTopPlantAt(aCol, aRow, TOPPLANT_ONLY_NORMAL_POSITION) == nullptr)
			{
				Plant::DrawSeedType(g, aSeedType, SEED_NONE, VARIATION_NORMAL, mBoard->GridToPixelX(aCol, aRow), mBoard->GridToPixelY(aCol, aRow) +
					PlantDrawHeightOffset(mBoard, nullptr, aSeedType, aCol, aRow, true));
			}
		}
	}

	if (mBoard->HasLevelAwardDropped()) {
		g->SetColor(Color(255, 255, 255, 255));
	}
	
	// Only for beta 0.1.1
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT)
	{
		g->DrawImage(Sexy::IMAGE_GOOGLYEYE, 357, 174);
		g->DrawImage(Sexy::IMAGE_GOOGLYEYE, 516, 174);
	}

	g->SetColorizeImages(false);
}

//0x424FB0
void Challenge::DrawBeghouled(Graphics* g)
{
	for (int aGridY = 0; aGridY < MAX_GRID_SIZE_Y; aGridY++)
	{
		for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++)
		{
			if (mBeghouledEated[aGridX][aGridY])
			{
				g->DrawImageCel(Sexy::IMAGE_CRATER, mBoard->GridToPixelX(aGridX, aGridY) - 8, mBoard->GridToPixelY(aGridX, aGridY) + 40, 1, 0);
			}
		}
	}
			
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		HitResult aHitResult;
		mBoard->MouseHitTest(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, &aHitResult);
		if (mChallengeGridX != -1 && mChallengeGridY != -1 && aHitResult.mObjectType != OBJECT_TYPE_COIN)
		{
			float aPixelX = mBoard->GridToPixelX(mChallengeGridX, mChallengeGridY) + 80 + mApp->mDDInterface->mWideScreenOffsetX;
			float aPixelY = mBoard->GridToPixelY(mChallengeGridX, mChallengeGridY) + 100 + mApp->mDDInterface->mWideScreenOffsetY;

			SexyTransform2D aTransform;
			TodScaleRotateTransformMatrix(aTransform, aPixelX, aPixelY, -mBoard->mMainCounter * 2 * PI * 0.001f, 1, 1);

			Image* aImageOverlay = Sexy::IMAGE_BEGHOULED_TWIST_OVERLAY;
			Rect aSrcRect = Rect(0, 0, aImageOverlay->mWidth, aImageOverlay->mHeight);
			TodBltMatrix(g, aImageOverlay, aTransform, g->mClipRect, Color(255, 255, 255, 128), g->mDrawMode, aSrcRect);
		}
	}
}

//0x4251E0
void Challenge::DrawSlotMachine(Graphics* g)
{
	if (mApp->mGameScene == SCENE_ZOMBIES_WON)
		return;

	g->PushState();
	g->SetLinearBlend(true);
	if (mSlotMachineRollCount < 3 && mBoard->mCursorObject->mCursorType == CURSOR_TYPE_NORMAL &&
		mChallengeState != STATECHALLENGE_SLOT_MACHINE_ROLLING && !mBoard->HasLevelAwardDropped())
	{
		g->SetColor(GetFlashingColor(mBoard->mMainCounter, 75));
		g->SetColorizeImages(true);
	}
	g->mTransX = mBoard->mSeedBank->mX - mBoard->mX + mApp->mDDInterface->mWideScreenOffsetX;
	g->mTransY = mBoard->mSeedBank->mY - mBoard->mY + mApp->mDDInterface->mWideScreenOffsetY;
	mApp->ReanimationGet(mReanimChallenge)->Draw(g);
	g->PopState();
}

//0x425300
void Challenge::DrawBackdrop(Graphics* g)
{
	GameMode aGameMode = mApp->mGameMode;
	if (mApp->IsArtChallenge())
	{
		DrawArtChallenge(g);
	}
	if (mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM)
	{
		TreeOfWisdomDraw(g);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		DrawBeghouled(g);
	}

	if (mApp->IsWallnutBowlingLevel() && mShowBowlingLine)
	{
		g->DrawImageF(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 268, 77);
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_1 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_2 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_3 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_4 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_5)
	{
		g->DrawImageF(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 352, 73);
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_6 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_7 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_8 ||
		mApp->IsEndlessIZombie(mApp->mGameMode))
	{
		// 黑夜屋顶种植区是 6 列, 红线画在 6 列处
		int aStripeX = mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ? 512 : 432;
		g->DrawImageF(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, aStripeX, 73);
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_9)
	{
		g->DrawImageF(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 512, 73);
	}
#ifdef _DS_MINIGAMES
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIE_TRAP)
	{
		g->DrawImageF(Sexy::IMAGE_STRIPECROWS, 148, 178);
	}
#endif

	if (aGameMode == GAMEMODE_CHALLENGE_SLOT_MACHINE)
	{
		DrawSlotMachine(g);
	}
	if (aGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mZenGarden->DrawBackdrop(g);
	}

#ifdef _DS_MINIGAMES
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BOMB_ALL_TOGETHER && mApp->mGameScene == SCENE_PLAYING) {
		g->DrawImage(IMAGE_BOMB_INDICATOR, 0, -9);
		Rect labelRect = Rect(-12, 61, 96, 200);
		TodDrawStringWrapped(g, to_string(mBombsLeft), labelRect, FONT_CONTINUUMBOLD14OUTLINE, Color::Black, DS_ALIGN_CENTER);
		TodDrawStringWrapped(g, to_string(mBombsLeft), labelRect, FONT_CONTINUUMBOLD14, Color::White, DS_ALIGN_CENTER);
	}
#endif
}

//0x425460
void Challenge::PlantAdded(Plant* thePlant)
{
	if (mApp->IsArtChallenge())
	{
		SeedType anArtSeed = GetArtChallengeSeed(thePlant->mPlantCol, thePlant->mRow);
		if (anArtSeed != SEED_NONE && anArtSeed == thePlant->mSeedType)
		{
			mApp->PlayFoley(FOLEY_ART_CHALLENGE);
			mApp->AddTodParticle(thePlant->mX + 40, thePlant->mY + 40, RENDER_LAYER_TOP, PARTICLE_PRESENT_PICKUP);
			CheckForCompleteArtChallenge(thePlant->mPlantCol, thePlant->mRow);
		}
	}
}

//0x425550
PlantingReason Challenge::CanPlantAt(int theGridX, int theGridY, SeedType theSeedType)
{
	if (mApp->IsWallnutBowlingLevel())
	{
		return theGridX > 2 ? PLANTING_NOT_PASSED_LINE : PLANTING_OK;
	}
	else if (mApp->IsIZombieLevel())
	{
		int aLimit = 6;
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_1 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_2 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_3 ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_4 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_5)
		{
			aLimit = 4;
		}
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_6 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_7 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_8 ||
			mApp->IsEndlessIZombie(mApp->mGameMode))
		{
			aLimit = 5;
		}

		if (theSeedType == SEED_ZOMBIE_BUNGEE)
		{
			return (theGridX < aLimit || Zombie::FindBungeeCharmedTarget(mBoard, theGridX, theGridY) != nullptr)
#ifdef DO_FIX_BUGS
				&& !mBoard->BungeeIsTargetingCell(theGridX, theGridY)
#endif
				? PLANTING_OK : PLANTING_NOT_HERE;
		}
		else if (IsZombieSeedType(theSeedType))
		{
			return theGridX >= aLimit ? PLANTING_OK : PLANTING_NOT_HERE;
		}
	}
	else if (mApp->IsArtChallenge())
	{
		SeedType anArtSeed = GetArtChallengeSeed(theGridX, theGridY);
		if (anArtSeed != SEED_NONE && anArtSeed != theSeedType && theSeedType != SEED_LILYPAD && theSeedType != SEED_PUMPKINSHELL)
		{
			return PLANTING_NOT_ON_ART;
		}
		if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT)
		{
			if ((theGridX == 4 || theGridX == 6) && theGridY == 1)
			{
				return PLANTING_NOT_HERE;
			}
		}
	}
	else if (mApp->IsFinalBossLevel() && theGridX >= 8)
	{
		return PLANTING_NOT_HERE;
	}

	return PLANTING_OK;
}

//0x425690
void Challenge::InitZombieWavesSurvival()
{
	mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
	MTRand aLevelRNG = MTRand(mBoard->GetLevelRandSeed());

	if (aLevelRNG.Next((unsigned long)5) == 0)
	{
		mBoard->mZombieAllowed[ZOMBIE_NEWSPAPER] = true;
	}
	else
	{
		mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
	}

	int aCapacity = min(mSurvivalStage + 1, 9);
	while (aCapacity > 0)
	{
		ZombieType aRandZombie = (ZombieType)aLevelRNG.Next((unsigned long)ZombieType::NUM_ZOMBIE_TYPES);
		if (mBoard->mZombieAllowed[aRandZombie])																															continue;
		if (mBoard->IsZombieTypePoolOnly(aRandZombie) && !mBoard->StageHasPool())																							continue;
		if (mBoard->StageHasRoof() && (aRandZombie == ZombieType::ZOMBIE_DIGGER || aRandZombie == ZombieType::ZOMBIE_DANCER))												continue;
		if (mBoard->StageHasGraveStones() && aRandZombie == ZombieType::ZOMBIE_ZAMBONI)																						continue;
		if (!mBoard->StageHasRoof() && !mApp->IsSurvivalEndless(mApp->mGameMode) && !mApp->IsLastStandEndless(mApp->mGameMode) && aRandZombie == ZombieType::ZOMBIE_BUNGEE)	continue;
		if (mBoard->GetSurvivalFlagsCompleted() < 10 && aRandZombie >= ZombieType::ZOMBIE_REDEYE_GARGANTUAR)																continue;
		if (mApp->IsSurvivalNormal(mApp->mGameMode) && aRandZombie > ZombieType::ZOMBIE_SNORKEL)																			continue;
		if (mBoard->IsZombieTypeSpawnedOnly(aRandZombie) || Zombie::IsZombotany(aRandZombie) ||
			aRandZombie == ZombieType::ZOMBIE_DUCKY_TUBE || aRandZombie == ZombieType::ZOMBIE_YETI || aRandZombie == ZombieType::ZOMBIE_BOSS
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
			|| aRandZombie == ZombieType::ZOMBIE_PROPELLER || aRandZombie == ZombieType::ZOMBIE_DOG_WALKER || aRandZombie == ZombieType::ZOMBIE_DOG
#endif
			)	
																																											continue;
		mBoard->mZombieAllowed[aRandZombie] = true;																															
		aCapacity--;
	}
}

void Challenge::InitZombieWavesFromList(ZombieType* theZombieList, int theListLength)
{
	for (int i = 0; i < theListLength; i++)
	{
		mBoard->mZombieAllowed[(int)theZombieList[i]] = true;
	}
}

//0x425840
void Challenge::InitZombieWaves()
{
	GameMode aGameMode = mApp->mGameMode;
	bool* aList = mBoard->mZombieAllowed;
	if (mApp->IsSurvivalMode())
	{
		if (mSurvivalStage == 0)
		{
			if (mApp->IsSurvivalNormal(mApp->mGameMode))
			{
				aList[ZOMBIE_NORMAL] = true;
				aList[ZOMBIE_TRAFFIC_CONE] = true;
			}
			else
			{
				aList[ZOMBIE_NORMAL] = true;
				aList[ZOMBIE_TRAFFIC_CONE] = true;
				aList[ZOMBIE_PAIL] = true;
			}
		}
		else InitZombieWavesSurvival();
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_SPEED)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_DOLPHIN_RIDER] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_POGO_PARTY)
	{
		aList[ZOMBIE_POGO] = true;
	}
	else if (mApp->IsBungeeBlitzLevel())
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_LADDER] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_SUNNY_DAY)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_JACK_IN_THE_BOX] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_BALLOON] = true;
	}
	else if (mApp->IsLittleTroubleLevel())
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_SNORKEL] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_BIG_TIME)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_JACK_IN_THE_BOX] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_NEWSPAPER] = true;
		aList[ZOMBIE_JACK_IN_THE_BOX] = true;
		aList[ZOMBIE_BUNGEE] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_HIGH_GRAVITY)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_BALLOON] = true;
	}
	else if (mApp->IsWhackAZombieLevel())
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
	{
		aList[ZOMBIE_BOBSLED] = true;
		aList[ZOMBIE_ZAMBONI] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_AIR_RAID)
	{
		aList[ZOMBIE_BALLOON] = true;
		//aList[ZOMBIE_PROPELLER] = true;

	}
	else if (aGameMode == GAMEMODE_CHALLENGE_BEGHOULED || aGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_NEWSPAPER] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_LAST_STAND)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_NEWSPAPER] = true;
		aList[ZOMBIE_JACK_IN_THE_BOX] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_DOLPHIN_RIDER] = true;
		aList[ZOMBIE_LADDER] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_FOOTBALL] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_DOLPHIN_RIDER] = true;
		aList[ZOMBIE_ZAMBONI] = true;
		aList[ZOMBIE_JACK_IN_THE_BOX] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_WAR_AND_PEAS)
	{
		aList[ZOMBIE_PEA_HEAD] = true;
		aList[ZOMBIE_WALLNUT_HEAD] = true;
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
	{
		aList[ZOMBIE_PEA_HEAD] = true;
		aList[ZOMBIE_WALLNUT_HEAD] = true;
		aList[ZOMBIE_JALAPENO_HEAD] = true;
		aList[ZOMBIE_GATLING_HEAD] = true;
		aList[ZOMBIE_SQUASH_HEAD] = true;
		aList[ZOMBIE_TALLNUT_HEAD] = true;
	}
	else if (mApp->IsShovelLevel())
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
	}
	else if (mApp->IsWallnutBowlingLevel())
	{
		if (aGameMode == GAMEMODE_CHALLENGE_WALLNUT_BOWLING || mApp->IsAdventureMode())
		{
			aList[ZOMBIE_NORMAL] = true;
			aList[ZOMBIE_TRAFFIC_CONE] = true;
			aList[ZOMBIE_PAIL] = true;
			aList[ZOMBIE_POLEVAULTER] = true;
			aList[ZOMBIE_NEWSPAPER] = true;
		}
		else if (aGameMode == GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2)
		{
			aList[ZOMBIE_NORMAL] = true;
			aList[ZOMBIE_TRAFFIC_CONE] = true;
			aList[ZOMBIE_PAIL] = true;
			aList[ZOMBIE_POLEVAULTER] = true;
			aList[ZOMBIE_NEWSPAPER] = true;
			aList[ZOMBIE_DANCER] = true;
			aList[ZOMBIE_DOOR] = true;
		}
	}
	else if (mApp->IsStormyNightLevel())
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_DOLPHIN_RIDER] = true;
		aList[ZOMBIE_BALLOON] = true;
	}
	else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		//aList[ZOMBIE_DOG_WALKER] = true;
	}
#ifdef _MOBILE_MINIGAMES
	else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BUTTERED_POPCORN)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_NEWSPAPER] = true;
		aList[ZOMBIE_DOLPHIN_RIDER] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_LADDER] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_JACK_IN_THE_BOX] = true;
		aList[ZOMBIE_GARGANTUAR] = true;
	}
#endif
#ifdef _DS_MINIGAMES
	else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE)
	{
		//
	}
	else if (aGameMode == GAMEMODE_CHALLENGE_BOMB_ALL_TOGETHER)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_LADDER] = true;
		aList[ZOMBIE_NEWSPAPER] = true;
		aList[ZOMBIE_POGO] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_GARGANTUAR] = true;

	}
#endif
	else if (mApp->mGameMode == GameMode::GAMEMODE_LAST_STAND_STAGE_1)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_FOOTBALL] = true;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_LAST_STAND_STAGE_2)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_NEWSPAPER] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_DANCER] = true;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_LAST_STAND_STAGE_3)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_SNORKEL] = true;
		aList[ZOMBIE_DOLPHIN_RIDER] = true;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_LAST_STAND_STAGE_4)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_NEWSPAPER] = true;
		aList[ZOMBIE_DOOR] = true;
		aList[ZOMBIE_JACK_IN_THE_BOX] = true;
		aList[ZOMBIE_BALLOON] = true;
		aList[ZOMBIE_DIGGER] = true;
		aList[ZOMBIE_POGO] = true;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_LAST_STAND_STAGE_5)
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_POLEVAULTER] = true;
		aList[ZOMBIE_PAIL] = true;
		aList[ZOMBIE_FOOTBALL] = true;
		aList[ZOMBIE_POGO] = true;
		aList[ZOMBIE_BUNGEE] = true;
		aList[ZOMBIE_LADDER] = true;
		aList[ZOMBIE_CATAPULT] = true;
		aList[ZOMBIE_GARGANTUAR] = true;
	}
	else if (mApp->IsLastStandEndless(mApp->mGameMode))
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_NEWSPAPER] = true;

		if (mSurvivalStage >= 1)	aList[ZOMBIE_POLEVAULTER] = true;
		if (mSurvivalStage >= 2)	aList[ZOMBIE_PAIL] = true;
		if (mSurvivalStage >= 3)	aList[ZOMBIE_DOOR] = true;
		if (mSurvivalStage >= 4 && mBoard->StageHasPool())	aList[ZOMBIE_SNORKEL] = true;
		if (mSurvivalStage >= 5 && mBoard->StageHasPool())	aList[ZOMBIE_DOLPHIN_RIDER] = true;
		if (mSurvivalStage >= 6)	aList[ZOMBIE_FOOTBALL] = true;
		if (mSurvivalStage >= 7)	aList[ZOMBIE_BALLOON] = true;
		if (mSurvivalStage >= 8)	aList[ZOMBIE_JACK_IN_THE_BOX] = true;
		if (mSurvivalStage >= 9)	aList[ZOMBIE_BUNGEE] = true;
		if (mSurvivalStage >= 10)	aList[ZOMBIE_LADDER] = true;
		if (mSurvivalStage >= 11)	aList[ZOMBIE_CATAPULT] = true;
		/*if (mSurvivalStage >= 12)	aList[ZOMBIE_ZAMBONI] = true;*/
		if (mSurvivalStage >= 13)	aList[ZOMBIE_DIGGER] = true;
		if (mSurvivalStage >= 14)	aList[ZOMBIE_GARGANTUAR] = true;
		if (mSurvivalStage >= 20)	
		{
			aList[ZOMBIE_REDEYE_GARGANTUAR] = true;
			/*aList[ZOMBIE_BLACK_FOOTBALL] = true;
			aList[ZOMBIE_TRASHCAN] = true;
			aList[ZOMBIE_PROPELLER] = true;
			aList[ZOMBIE_DOG_WALKER] = true;*/
		}
	}
	else
	{
		aList[ZOMBIE_NORMAL] = true;
		aList[ZOMBIE_TRAFFIC_CONE] = true;
		aList[ZOMBIE_PAIL] = true;
	}
	
	if (mApp->CanSpawnYetis() && !mApp->IsWhackAZombieLevel() && !mApp->IsLittleTroubleLevel() && 
		aGameMode != GameMode::GAMEMODE_CHALLENGE_POGO_PARTY
#ifdef _DS_MINIGAMES
		&& aGameMode != GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE
#endif
		&&
		aGameMode != GameMode::GAMEMODE_CHALLENGE_AIR_RAID)
		aList[ZOMBIE_YETI] = true;
}

//0x425DA0
void Challenge::WhackAZombiePlaceGraves(int theGraveCount)
{
	int aPickCount = 0;
	TodWeightedGridArray aPicks[36];

	for (int aCol = 3; aCol < MAX_GRID_SIZE_X; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)
		{
			if (!mBoard->CanAddGraveStoneAt(aCol, aRow))
				continue;

			TodWeightedGridArray* aPick = &aPicks[aPickCount++];
			aPick->mWeight = mBoard->GetTopPlantAt(aCol, aRow, TOPPLANT_ANY) ? 1 : 100000;
			aPick->mX = aCol;
			aPick->mY = aRow;
		}
	}

	if (theGraveCount > aPickCount)
		theGraveCount = aPickCount;

	if (aPickCount == 0 || theGraveCount <= 0)
		return;

	for (int i = 0; i < theGraveCount; i++)
	{
		TodWeightedGridArray* aPick = TodPickFromWeightedGridArray(aPicks, aPickCount);

		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mPlantCol == aPick->mX && aPlant->mRow == aPick->mY)
			{
				aPlant->Die();
			}
		}

		mBoard->AddAGraveStone(aPick->mX, aPick->mY);
		aPick->mWeight = 0;
	}
}

//0x425FF0
void Challenge::WhackAZombieSpawning()
{
	if (mBoard->mCurrentWave == mBoard->mNumWaves && mBoard->mZombieCountDown == 0)
		return;

	mBoard->mZombieCountDown--;
	if (mBoard->mZombieCountDown == 100 && mBoard->mCurrentWave > 0)
	{
		int aNumGraves = 5 - mBoard->GetGraveStonesCount();
		WhackAZombiePlaceGraves(max(1, aNumGraves));
	}
	if (mBoard->mZombieCountDown == 5)
	{
		mBoard->NextWaveComing();
	}
	if (mBoard->mZombieCountDown == 0)
	{
		mBoard->mZombieCountDown = 2000;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mBoard->mCurrentWave++;
		mChallengeStateCounter = mBoard->mCurrentWave == mBoard->mNumWaves ? 300 : 1;
	}
	else if (mBoard->mZombieCountDown < 300)
	{
		return;
	}

	if (--mChallengeStateCounter == 0)
	{
		// 根据当前波数计算当前处于的阶段
		int aPhase = ClampInt((mBoard->mCurrentWave - 1) * 6 / 12, 0, 5);
		// 在不同阶段下出现路障、铁桶僵尸及出现二、三只僵尸的权重
		const int aDoubleChance[6] = { 0, 30, 10, 10, 15, 18 };
		const int aTripleChance[6] = { 0, 0, 0, 0, 10, 13 };
		const int aPailChance[6] = { 0, 0, 0, 10, 15, 15 };
		const int aConeChance[6] = { 0, 0, 30, 30, 30, 30 };
		// 默认的僵尸数量为 1 只
		int aZombieCount = 1;
		// 默认的僵尸类型为普通僵尸
		ZombieType aZombieType = ZOMBIE_NORMAL;
		// 分别取僵尸类型及僵尸数量的随机值
		int aNumHit = Rand(100);
		int aTypeHit = Rand(100);
		// 判断是否为最后一波
		bool aIsFinalWave = mBoard->mCurrentWave == mBoard->mNumWaves;

		// 确定僵尸数量
		if (aIsFinalWave)
		{
			aZombieCount = 20;
		}
		else if (aNumHit < aTripleChance[aPhase])
		{
			aZombieCount = 3;
		}
		else if (aNumHit < aTripleChance[aPhase] + aDoubleChance[aPhase])
		{
			aZombieCount = 2;
		}

		// 确定僵尸类型
		if (aTypeHit < aPailChance[aPhase] && aZombieCount < 3)
		{
			aZombieType = ZOMBIE_PAIL;
		}
		else if (aTypeHit < aPailChance[aPhase] + aConeChance[aPhase])
		{
			aZombieType = ZOMBIE_TRAFFIC_CONE;
		}

		TodWeightedArray<GridItem*> aGridPicks[MAX_GRAVE_STONES];
		int aGridPicksCount = 0;

		GridItem* aGridItem = nullptr;
		while(mBoard->IterateGridItems(aGridItem))
		{
			if (aGridItem->mGridItemType == GRIDITEM_GRAVESTONE)
			{
				Plant* aPlant = mBoard->GetTopPlantAt(aGridItem->mGridX, aGridItem->mGridY, TOPPLANT_ONLY_NORMAL_POSITION);
				if (aPlant == nullptr || aPlant->mSeedType != SEED_GRAVEBUSTER)
				{
					aGridPicks[aGridPicksCount].mItem = aGridItem;
					aGridPicks[aGridPicksCount].mWeight = 1;
					aGridPicksCount++;
				}
			}
		}
		float aMaxSpeed = TodAnimateCurve(1, 12, mBoard->mCurrentWave, 1, 3, CURVE_EASE_IN);
		if (aZombieCount > aGridPicksCount)
		{
			aZombieCount = aGridPicksCount;
		}

		for (int i = 0; i < aZombieCount; i++)
		{
			TodWeightedArray<GridItem*>* aGrid = TodPickArrayItemFromWeightedArray(aGridPicks, aGridPicksCount);
			GridItem* aGraveStone = (GridItem*)aGrid->mItem;
			aGrid->mWeight = 0;

			if (aIsFinalWave)
			{
				aZombieType = Rand(2) == 0 ? ZOMBIE_TRAFFIC_CONE : ZOMBIE_PAIL;
				aMaxSpeed = 2;
			}

			Zombie* aZombie = mBoard->AddZombie(aZombieType, mBoard->mCurrentWave);
			if (aZombie == nullptr)
				break;

			aZombie->RiseFromGrave(aGraveStone->mGridX, aGraveStone->mGridY);
			aZombie->mPhaseCounter = 50;
			aZombie->mVelX = RandRangeFloat(0.5f, aMaxSpeed);
			aZombie->UpdateAnimSpeed();
		}

		int aStateCounterMin = TodAnimateCurve(1, 12, mBoard->mCurrentWave, 100, 30, CURVE_LINEAR);
		int aStateCounterMax = TodAnimateCurve(1, 12, mBoard->mCurrentWave, 200, 60, CURVE_LINEAR);
		mChallengeStateCounter = RandRangeInt(aStateCounterMin, aStateCounterMax);
		if (aIsFinalWave)
		{
			mBoard->mZombieCountDown = 0;
			mChallengeStateCounter = 0;
		}
	}
}

//0x426580
bool Challenge::UpdateZombieSpawning()
{
	if (mApp->IsWhackAZombieLevel())
	{
		WhackAZombieSpawning();
		return mApp->IsWhackAZombieLevel();
	}
	else 
	{
		return
			mApp->IsFinalBossLevel() ||
			mApp->mGameMode == GAMEMODE_CHALLENGE_ICE ||
			mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN ||
			mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM ||
			mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
			mApp->IsIZombieLevel() ||
			mApp->IsSquirrelLevel() ||
			mApp->IsScaryPotterLevel() ||
			(mApp->IsLastStand() && mChallengeState != STATECHALLENGE_LAST_STAND_ONSLAUGHT);
	}
}

//0x426620
void Challenge::GraveDangerSpawnGraveAt(int theGridX, int theGridY)
{
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant->mPlantCol == theGridX && aPlant->mRow == theGridY)
		{
			aPlant->Die();
		}
	}

	mBoard->mEnableGraveStones = true;
	GridItem* aGraveStone = mBoard->AddAGraveStone(theGridX, theGridY);
	if (aGraveStone)
	{
		aGraveStone->AddGraveStoneParticles();
	}
}

//0x4266C0
void Challenge::GraveDangerSpawnRandomGrave()
{
	int aPickCount = 0;
	TodWeightedGridArray aPicks[30];

	for (int aCol = 4; aCol < MAX_GRID_SIZE_X; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)
		{
			if (mBoard->CanAddGraveStoneAt(aCol, aRow))
			{
				aPicks[aPickCount].mWeight = mBoard->GetTopPlantAt(aCol, aRow, TOPPLANT_ANY) ? 1 : 100000;
				aPicks[aPickCount].mX = aCol;
				aPicks[aPickCount].mY = aRow;
				aPickCount++;
			}
		}
	}

	if (aPickCount)
	{
		TodWeightedGridArray* aPick = TodPickFromWeightedGridArray(aPicks, aPickCount);
		GraveDangerSpawnGraveAt(aPick->mX, aPick->mY);
	}
}

//0x426850
void Challenge::SpawnZombieWave()
{
	if (mApp->IsContinuousChallenge() && mBoard->mCurrentWave == mBoard->mNumWaves)
	{
		mBoard->mCurrentWave = mBoard->mNumWaves - 1;
		for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)
		{
			ZombieType aWaveZombie = mBoard->mZombiesInWave[mBoard->mCurrentWave][i];
			if (aWaveZombie == ZOMBIE_INVALID)
			{
				break;
			}
			if (aWaveZombie == ZOMBIE_FLAG)
			{
				mBoard->mZombiesInWave[mBoard->mCurrentWave][i] = ZOMBIE_NORMAL;
			}
		}
	}

	bool aIsFlagWave = mBoard->IsFlagWave(mBoard->mCurrentWave);
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_GRAVE_DANGER && mBoard->mCurrentWave != mBoard->mNumWaves - 1)
	{
		if (aIsFlagWave)
		{
			mBoard->SpawnZombiesFromGraves();
		}
		else if (mBoard->mCurrentWave > 5)
		{
			GraveDangerSpawnRandomGrave();
		}
	}
	if (mApp->IsSurvivalMode() && mBoard->mBackground == BACKGROUND_2_NIGHT && mBoard->mCurrentWave == mBoard->mNumWaves - 1)
	{
		int aNumGraves = mBoard->GetGraveStonesCount();
		if ((mApp->IsSurvivalNormal(mApp->mGameMode) && aNumGraves < 8) || aNumGraves < 12)
		{
			GraveDangerSpawnRandomGrave();
		}
	}
	if (mApp->IsBungeeBlitzLevel() && aIsFlagWave)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_BUNGEES_INCOMING]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
}

//0x426A20
void Challenge::DrawStormFlash(Graphics* g, int theTime, int theMaxAmount)
{
	MTRand aDrawRand = MTRand(mBoard->mMainCounter / 6);
	int aDarkness = TodAnimateCurve(150, 0, theTime, 255 - theMaxAmount, 255, CURVE_LINEAR) + aDrawRand.NextNoAssert((unsigned long)64) - 32;
	// 设置暴风雨阴暗的颜色
	g->SetColor(Color(0, 0, 0, ClampInt(aDarkness, 0, 255)));
	// 绘制暴风雨阴暗的主色
	g->FillRect(-1000, -1000, 2800, 2600);

	// 设置闪电亮光的颜色
	g->SetColor(Color(255, 255, 255, TodAnimateCurve(150, 75, theTime, theMaxAmount, 0, CURVE_LINEAR)));
	// 绘制闪光
	g->FillRect(-1000, -1000, 2800, 2600);
}

//0x426B20
void Challenge::DrawWeather(Graphics* g)
{
	if (mApp->IsStormyNightLevel() || mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
		DrawRain(g);

	if (mApp->IsStormyNightLevel())
		DrawStormNight(g);
}

//0x426B90
void Challenge::DrawRain(Graphics* g)
{
	if (mBoard->mCutScene->IsBeforePreloading() || !mApp->Is3DAccelerated())
		return;

	int aBoardOffsetX;
	if (mBoard->mX > 0)
	{
		aBoardOffsetX = (mBoard->mX + 100) / 100 * -100;
	}
	else
	{
		aBoardOffsetX = mBoard->mX / 100 * -100;
	}

	int aTime = mBoard->mEffectCounter % 100;
	float aTimeOffsetXEst = TodAnimateCurveFloat(0, 100, aTime, 0, -100, CURVE_LINEAR);
	float aTimeOffsetYEst = TodAnimateCurveFloat(0, 20, aTime % 20, -100, 0, CURVE_LINEAR);
	// 绘制远景的雨
	for (int aHorCnt = 9; aHorCnt > -2; aHorCnt--)
	{
		for (int aVerCnt = 7; aVerCnt > -2; aVerCnt--)
		{
			float aImageX = aTimeOffsetXEst + 100 * aHorCnt + aBoardOffsetX;
			float aImageY = aTimeOffsetYEst + 100 * aVerCnt;
			g->DrawImageF(Sexy::IMAGE_RAIN, aImageX, aImageY);
		}
	}

	aTime = mBoard->mEffectCounter;
	float aTimeOffsetXCls = TodAnimateCurveFloat(0, 161, aTime % 161, 0, -100, CURVE_LINEAR);
	float aTimeOffsetYCls = TodAnimateCurveFloat(0, 33, aTime % 33, -100, 0, CURVE_LINEAR);
	// 绘制近景的雨
	for (int aHorCnt = -2; aHorCnt < 9; aHorCnt++)
	{
		for (int aVerCnt = -2; aVerCnt < 7; aVerCnt++)
		{
			float aRainScaleCls = 1.5f;
			float aImageClsX = (aHorCnt * 100 + aTimeOffsetXCls) * aRainScaleCls + aBoardOffsetX;
			float aImageClsY = (aVerCnt * 100 + aTimeOffsetYCls) * aRainScaleCls;
			TodDrawImageScaledF(g, Sexy::IMAGE_RAIN, aImageClsX, aImageClsY, aRainScaleCls, aRainScaleCls);
		}
	}
}

//0x426E90
void Challenge::DrawStormNight(Graphics* g)
{
	if (mChallengeState == STATECHALLENGE_STORM_FLASH_1 && mChallengeStateCounter < 300)
	{
		if (mChallengeStateCounter > STORM_FLASH_TIME)
		{
			DrawStormFlash(g, mChallengeStateCounter - STORM_FLASH_TIME, 255);
		}
		else
		{
			DrawStormFlash(g, mChallengeStateCounter, 92);
		}
	}
	else if (mChallengeState == STATECHALLENGE_STORM_FLASH_2 && mChallengeStateCounter < 300)
	{
		DrawStormFlash(g, mChallengeStateCounter / 2, 255);
	}
	else if (mChallengeState == STATECHALLENGE_STORM_FLASH_3 && mChallengeStateCounter < 150)
	{
		DrawStormFlash(g, mChallengeStateCounter, 255);
	}
	else
	{
		g->PushState();
		g->mTransX = 0;
		g->mTransY = 0;
		g->SetColor(Color::Black);
		g->FillRect(-1000, -1000, BOARD_WIDTH + 2000, BOARD_HEIGHT + 2000);
		g->PopState();
	}

	mBoard->DrawUIBottom(g);
	mBoard->DrawTopRightUI(g);
}

//0x426F60
void Challenge::PlayBossEnter()
{
	mBoard->AddZombie(ZOMBIE_BOSS, 0);
}

//0x426FC0
void Challenge::PortalStart()
{
	mChallengeStateCounter = 9000;
	GridItem* aPortal;
	
	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_SQUARE;
	aPortal->mGridX = 2;
	aPortal->mGridY = 0;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_SQUARE;
	aPortal->mGridX = 9;
	aPortal->mGridY = 1;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_CIRCLE;
	aPortal->mGridX = 9;
	aPortal->mGridY = 3;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_CIRCLE;
	aPortal->mGridX = 2;
	aPortal->mGridY = 4;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	mBoard->mZombieCountDown = 200;
	mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
	mConveyorBeltCounter = 200;
}

//0x4270A0
void Challenge::UpdatePortal(GridItem* thePortal)
{
	GridItem* anOtherPortal = GetOtherPortal(thePortal);
	if (anOtherPortal == nullptr)
		return;

	Zombie* aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if (aZombie->mRow == thePortal->mGridY && aZombie->mLastPortalX != thePortal->mGridX)
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			int aZombieX = aZombieRect.mX + aZombieRect.mWidth / 2;
			int aPortalX = thePortal->mGridX * 80 + 25;
			if (abs(aZombieX - aPortalX) <= 45)
			{
				int aDiffX = aZombieX - aZombie->mX;
				if (aZombie->IsWalkingBackwards()) aDiffX -= 60;
				aZombie->mX = anOtherPortal->mGridX * 80 - aDiffX;
				aZombie->mPosX = aZombie->mX;

				aZombie->SetRow(anOtherPortal->mGridY);
				aZombie->mY = aZombie->GetPosYBasedOnRow(anOtherPortal->mGridY);
				aZombie->mPosY = aZombie->mY;

				aZombie->mLastPortalX = anOtherPortal->mGridX;
			}
		}
	}

	Projectile* aProjectile = nullptr;
	while(mBoard->IterateProjectiles(aProjectile))
	{
		if (aProjectile->mMotionType == MOTION_STRAIGHT && aProjectile->mRow == thePortal->mGridY && aProjectile->mLastPortalX != thePortal->mGridX)
		{
			Rect aProjectileRect = aProjectile->GetProjectileRect();
			int aProjectileX = aProjectileRect.mX + aProjectileRect.mWidth / 2;
			int aPortalX = thePortal->mGridX * 80 + 55;
			if (abs(aProjectileX - aPortalX) <= 40)
			{
				int aDeltaY = (anOtherPortal->mGridY - thePortal->mGridY) * 100;
				aProjectile->mX += anOtherPortal->mGridX * 80 - aProjectileX + 60;
				aProjectile->mPosX = aProjectile->mX;

				aProjectile->mRow = anOtherPortal->mGridY;
				aProjectile->mY += aDeltaY;
				aProjectile->mPosY = aProjectile->mY;
				aProjectile->mShadowY += aDeltaY;

				aProjectile->mLastPortalX = anOtherPortal->mGridX;
				aProjectile->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PROJECTILE, aProjectile->mRow, 0);
			}
		}
	}

	LawnMower* aLawnMower = nullptr;
	while (mBoard->IterateLawnMowers(aLawnMower))
	{
		if (aLawnMower->mMowerState == MOWER_TRIGGERED && aLawnMower->mRow == thePortal->mGridY && aLawnMower->mLastPortalX != thePortal->mGridX)
		{
			int aMowerX = aLawnMower->mPosX + 45;
			int aPortalX = thePortal->mGridX * 80 + 25;
			if (abs(aMowerX - aPortalX) <= 20)
			{
				aLawnMower->mPosX = anOtherPortal->mGridX * 80 + 25;
				aLawnMower->mRow = anOtherPortal->mGridY;
				aLawnMower->mPosY = (anOtherPortal->mGridY - thePortal->mGridY) * 100;
				aLawnMower->mLastPortalX = anOtherPortal->mGridX;
				aLawnMower->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_LAWN_MOWER, aLawnMower->mRow, 0);
				aLawnMower->Update();
			}
		}
	}
}

//0x4273C0
GridItem* Challenge::GetOtherPortal(GridItem* thePortal)
{
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem != thePortal && aGridItem->mGridItemType == thePortal->mGridItemType)
		{
			return aGridItem;
		}
	}
	return nullptr;
}

//0x427410
GridItem* Challenge::GetPortalAt(int theGridX, int theGridY)
{
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridX == theGridX && aGridItem->mGridY == theGridY && aGridItem->IsOpenPortal())
		{
			return aGridItem;
		}
	}
	return nullptr;
}

//0x427470
void Challenge::MoveAPortal()
{
	TodWeightedArray<GridItem*> aPickArray[MAX_PORTALS];
	int aNumpicks = 0;

	GridItem* aGridItem = nullptr;
	while(mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->IsOpenPortal())
		{
			TOD_ASSERT(aNumpicks < MAX_PORTALS);
			aPickArray[aNumpicks].mWeight = 1;
			aPickArray[aNumpicks].mItem = aGridItem;
			aNumpicks++;
		}
	}

	TOD_ASSERT(aNumpicks);
	GridItem* aPortal = (GridItem*)TodPickFromWeightedArray(aPickArray, aNumpicks);
	GridItem* aOtherPortal = GetOtherPortal(aPortal);
	TOD_ASSERT(aOtherPortal);

	TodWeightedGridArray aGridArray[MAX_PICK_GRID_SIZE];
	int aGridArrayCount = 0;
	for (int aGridX = 2; aGridX < 10; aGridX++)
	{
		for (int aGridY = 0; aGridY < 5; aGridY++)
		{
			if (GetPortalAt(aGridX, aGridY) == nullptr && aOtherPortal->mGridX != aGridX && aOtherPortal->mGridY != aGridY)
			{
				TOD_ASSERT(aGridArrayCount < MAX_PICK_GRID_SIZE);
				aGridArray[aGridArrayCount].mX = aGridX;
				aGridArray[aGridArrayCount].mY = aGridY;
				aGridArray[aGridArrayCount].mWeight = 1;
				aGridArrayCount++;
			}
		}
	}

	TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aGridArray, aGridArrayCount);
	GridItem* aNewPortal = mBoard->mGridItems.DataArrayAlloc();
	aNewPortal->mGridItemType = aPortal->mGridItemType;
	aNewPortal->mGridX = aGrid->mX;
	aNewPortal->mGridY = aGrid->mY;
	aNewPortal->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PARTICLE, aNewPortal->mGridY, 0);
	aNewPortal->OpenPortal();
	aPortal->ClosePortal();
}

//0x4275E0
void Challenge::UpdatePortalCombat()
{
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->IsOpenPortal())
		{
			UpdatePortal(aGridItem);
		}
	}

	if (mBoard->HasLevelAwardDropped())
	{
		mBoard->ClearAdvice(ADVICE_PORTAL_RELOCATING);
	}
	else
	{
		mChallengeStateCounter--;
		if (mChallengeStateCounter == 500)
		{
			mBoard->DisplayAdviceAgain(_S("[ADVICE_PORTAL_RELOCATING]"), MESSAGE_STYLE_HINT_FAST, ADVICE_PORTAL_RELOCATING);
		}
		else if (mChallengeStateCounter <= 0)
		{
			mBoard->ClearAdvice(ADVICE_PORTAL_RELOCATING);
			mChallengeStateCounter = 6000;
			MoveAPortal();
		}
	}
}

//0x427800
float Challenge::PortalCombatRowSpawnWeight(int theGridY)
{
	if (GetPortalDistanceToMower(theGridY) < 5)
		return 0.01f;

	GridItem* aGridItem = 0;
	while (mBoard->IterateGridItems(aGridItem))
		if (aGridItem->IsOpenPortal() && aGridItem->mGridY == theGridY)
			return 1.0f;

	return 0.2f;
}

//0x427870
GridItem* Challenge::GetPortalToLeft(int theGridX, int theGridY)
{
	GridItem* aGridItemRecord = nullptr;
	
	GridItem* aGridItem = 0;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->IsOpenPortal() && aGridItem->mGridX < theGridX && aGridItem->mGridY == theGridY)
		{
			if (aGridItemRecord == nullptr || aGridItemRecord->mGridX < aGridItem->mGridX)
			{
				aGridItemRecord = aGridItem;
			}
		}
	}

	return aGridItemRecord;
}

//0x4278E0
int Challenge::GetPortalDistanceToMower(int theGridY)
{
	int aGridX = 10;
	int aGridY = theGridY;
	int aDistance = 0;

	while (aDistance < 40)
	{
		GridItem* aPortal = GetPortalToLeft(aGridX, aGridY);
		if (aPortal == nullptr)
		{
			aDistance += aGridX;
			break;
		}

		GridItem* aOtherPortal = GetOtherPortal(aPortal);
		TOD_ASSERT(aOtherPortal);

		aDistance += aGridX - aPortal->mGridX;
		aGridX = aOtherPortal->mGridX;
		aGridY = aOtherPortal->mGridY;
	}

	return aDistance;
}

//0x427970
GridItem* Challenge::GetPortalToRight(int theGridX, int theGridY)
{
	GridItem* aGridItemRecord = nullptr;

	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->IsOpenPortal() && aGridItem->mGridX > theGridX && aGridItem->mGridY == theGridY)
		{
			if (!aGridItemRecord || aGridItemRecord->mGridX > aGridItem->mGridX)
			{
				aGridItemRecord = aGridItem;
			}
		}
	}

	return aGridItemRecord;
}

// BONUS
GridItem* Challenge::GetPortalLeftRight(int theGridX, int theGridY, bool theToLeft)
{
	GridItem* aGridItemRecord = nullptr;

	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		int aPortalX = aGridItem->mGridX;
		if (aPortalX == theGridX)
		{
			continue;  // 排除传送门与 theGridX 在同一列的情况
		}

		bool aIsDir = (aPortalX > theGridX) ^ theToLeft;
		if (aGridItem->IsOpenPortal() && aIsDir && aGridItem->mGridY == theGridY)
		{
			bool aIsCls = (aGridItemRecord->mGridX > aPortalX) ^ theToLeft;
			if (!aGridItemRecord || aIsCls)
			{
				aGridItemRecord = aGridItem;
			}
		}
	}

	return aGridItemRecord;
}
// BONUS_END

//0x4279E0
bool Challenge::CanTargetZombieWithPortals(Plant* thePlant, Zombie* theZombie)
{
	int aGridX = thePlant->mPlantCol;
	int aGridY = thePlant->mRow;

	for (int i = 0; i < 3; i++)
	{
		GridItem* aPortal = GetPortalToRight(aGridX, aGridY);
		if (aGridY == theZombie->mRow)
		{
			int aRangeLeft = aGridX * 80;
			int aRangeRight = aPortal ? aPortal->mGridX * 80 : 800;
			if (theZombie->mX > aRangeLeft&& theZombie->mX < aRangeRight)
				return true;
		}

		if (aPortal)
		{
			GridItem* aOtherPortal = GetOtherPortal(aPortal);
			if (aOtherPortal)
			{
				aGridX = aOtherPortal->mGridX;
				aGridY = aOtherPortal->mGridY;
				continue;
			}
		}
		break;
	}
	return false;
}

//0x427A60
void Challenge::BeghouledPacketClicked(SeedPacket* theSeedPacket)
{
	/*
	SeedType aPacketType = theSeedPacket->mPacketType;
	int aPacketCost = mBoard->GetCurrentPlantCost(aPacketType, SEED_NONE);
	if (!mBoard->CanTakeSunMoney(aPacketCost))
		return;

	int aUpgrade = aPacketType == SEED_REPEATER ? 0 : aPacketType == SEED_FUMESHROOM ? 1 : aPacketType == SEED_TALLNUT ? 2 : -1;
	if (aPacketType == SEED_BEGHOULED_BUTTON_SHUFFLE)
	{
		if (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING)
			return;
		BeghouledShuffle();
	}
	else if (aPacketType == SEED_BEGHOULED_BUTTON_CRATER)
	{
		if (!BeghouledCanClearCrater() || mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING)
			return;
		BeghouledClearCrater(1);
		BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
	}
	else if (aUpgrade != -1 && !mBeghouledPurcasedUpgrade[aUpgrade])
	{
		mBeghouledPurcasedUpgrade[aUpgrade] = true;
		const SeedType gUpgradableSeedTypes[3] = { SEED_PEASHOOTER, SEED_PUFFSHROOM, SEED_WALLNUT };
		SeedType aSeedPrimary = gUpgradableSeedTypes[aUpgrade];
	
		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mSeedType == aSeedPrimary)
			{
				aPlant->Die();
				mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, aPacketType, SEED_NONE);
			}
		}
		theSeedPacket->SetActivate(false);
	}
	*/

	int aPacketCost = mBoard->GetCurrentPlantCost(theSeedPacket->mPacketType, SEED_NONE);
	if (!mBoard->CanTakeSunMoney(aPacketCost))
		return;

	if (theSeedPacket->mPacketType == SEED_REPEATER && !mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER])
	{
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER] = true;

		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mSeedType == SEED_PEASHOOTER)
			{
				aPlant->Die();
				mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SEED_REPEATER, SEED_NONE);
			}
		}
		theSeedPacket->Deactivate();
	}
	else if (theSeedPacket->mPacketType == SEED_FUMESHROOM && !mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM])
	{
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM] = true;

		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mSeedType == SEED_PUFFSHROOM)
			{
				aPlant->Die();
				mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SEED_FUMESHROOM, SEED_NONE);
			}
		}
		theSeedPacket->Deactivate();
	}
	else if (theSeedPacket->mPacketType == SEED_TALLNUT && !mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT])
	{
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT] = true;

		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mSeedType == SEED_WALLNUT)
			{
				aPlant->Die();
				mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SEED_TALLNUT, SEED_NONE);
			}
		}
		theSeedPacket->Deactivate();
	}
	else if (theSeedPacket->mPacketType == SEED_BEGHOULED_BUTTON_SHUFFLE)
	{
		if (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING)
			return;

		BeghouledShuffle();
	}
	else if (theSeedPacket->mPacketType == SEED_BEGHOULED_BUTTON_CRATER)
	{
		if (!BeghouledCanClearCrater() || mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING)
			return;

		BeghouledClearCrater(1);
		BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
	}

#ifdef _HAS_UNUSED_ACHIEVEMENTS
	if (mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER] &&
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM] &&
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT])
		ReportAchievement::GiveAchievement(mApp, AchievementId::SultanOfSpin, true);
#endif

	mBoard->TakeSunMoney(aPacketCost);
}

//0x427C70
void Challenge::BeghouledShuffle()
{
	mBoard->ClearAdvice(ADVICE_NONE);

	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		aPlant->Die();
	}

	BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
}

//0x427D00
bool Challenge::BeghouledCanClearCrater()
{
	for (int aRow = 0; aRow < 5; aRow++)
	{
		for (int aCol = 0; aCol < 8; aCol++)
		{
			if (mBeghouledEated[aCol][aRow])
			{
				return true;
			}
		}
	}

	return false;
}

//0x427D30
Zombie* Challenge::ZombiquariumSpawnSnorkle()
{
	Zombie* aZombie = mBoard->AddZombieInRow(ZOMBIE_SNORKEL, 0, 0);
	aZombie->mPosX = RandRangeFloat(50, 650);
	aZombie->mPosY = RandRangeFloat(100, 400);
	return aZombie;
}

//0x427DD0
void Challenge::ZombiquariumPacketClicked(SeedPacket* theSeedPacket)
{
	int aCost = mBoard->GetCurrentPlantCost(theSeedPacket->mPacketType, SEED_NONE);
	if (mBoard->CanTakeSunMoney(aCost))
	{
		if (theSeedPacket->mPacketType == SEED_ZOMBIQUARIUM_SNORKLE)
		{
			if (mBoard->CountZombiesOnScreen() > 100)
				return;

			if (mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL)
			{
				mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
				mBoard->TutorialArrowRemove();
				mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL;
			}

			Zombie* aZombie = ZombiquariumSpawnSnorkle();
			mApp->PlayFoley(FOLEY_ZOMBIESPLASH);
			mApp->AddTodParticle(aZombie->mPosX + 60.0f, aZombie->mPosY + 20.0f, RENDER_LAYER_TOP, PARTICLE_PLANTING_POOL);
		}
		else if (theSeedPacket->mPacketType == SEED_ZOMBIQUARIUM_TROPHY)
		{
			SpawnLevelAward(2, 0);
			mBoard->ClearAdvice(ADVICE_NONE);
		}

		mBoard->TakeSunMoney(aCost);
	}
}

//0x427F60
void Challenge::ZombiquariumDropBrain(int x, int y)
{
	mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED);
	GridItem* aBrain = mBoard->mGridItems.DataArrayAlloc();
	aBrain->mGridItemType = GRIDITEM_BRAIN;
	aBrain->mRenderOrder = 400000;
	aBrain->mGridX = 0;
	aBrain->mGridY = 0;
	aBrain->mGridItemCounter = 0;
	aBrain->mPosX = x - 15.0f;
	aBrain->mPosY = y - 15.0f;
	mApp->PlaySample(Sexy::SOUND_TAP);
}

//0x428010
void Challenge::ZombiquariumMouseDown(int x, int y)
{
	if (x < 80 || x > 720 || y < 90 || y > 430)
		return;
	
	int aBrainsCount = 0;
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_BRAIN)
		{
			aBrainsCount++;
		}
	}
	if (aBrainsCount < 3 && mBoard->TakeSunMoney(5))
	{
		ZombiquariumDropBrain(x, y);
	}
}

//0x4280A0
void Challenge::ZombiquariumUpdate()
{
	if (mBoard->mZombies.mSize == 0 && !mBoard->HasLevelAwardDropped())
	{
		mBoard->ZombiesWon(nullptr);
		return;
	}
	if (!mBoard->mAdvice->IsBeingDisplayed() && !mBoard->mHelpDisplayed[ADVICE_ZOMBIQUARIUM_COLLECT_SUN])
	{
		SexyString aMsg = TodReplaceNumberString(_S("[ADVICE_ZOMBIQUARIUM_COLLECT_SUN]"), _S("{SCORE}"), ZOMBIQUARIUM_WINNING_SCORE);
		mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_COLLECT_SUN);
	}

	int aScore = ClampInt(mBoard->mSunMoney, 0, ZOMBIQUARIUM_WINNING_SCORE);
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, ZOMBIQUARIUM_WINNING_SCORE, aScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);
	if (aScore >= ZOMBIQUARIUM_WINNING_SCORE - 100)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_ALMOST_THERE]"), MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ALMOST_THERE);
	}
	if (aScore >= 110 && mBoard->mTutorialState == TUTORIAL_OFF)
	{
		mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL;
		float aPosX = mBoard->mSeedBank->mX + mBoard->mSeedBank->mSeedPackets[0].mX;
		float aPosY = mBoard->mSeedBank->mY + mBoard->mSeedBank->mSeedPackets[0].mY;
		mBoard->TutorialArrowShow(aPosX, aPosY);
		mBoard->DisplayAdvice(_S("[ADVICE_ZOMBIQUARIUM_BUY_SNORKEL]"), MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
	}
	else if (aScore < 100 && mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL)
	{
		mBoard->TutorialArrowRemove();
		mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
		mBoard->mTutorialState = TUTORIAL_OFF;
	}
	if (aScore >= ZOMBIQUARIUM_WINNING_SCORE && mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL)
	{
		mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_CLICK_TROPHY;
		float aPosX = mBoard->mSeedBank->mX + mBoard->mSeedBank->mSeedPackets[1].mX;
		float aPosY = mBoard->mSeedBank->mY + mBoard->mSeedBank->mSeedPackets[1].mY;
		mBoard->TutorialArrowShow(aPosX, aPosY);
		mBoard->DisplayAdvice(_S("[ADVICE_ZOMBIQUARIUM_CLICK_TROPHY]"), MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_CLICK_TROPHY);
	}
	else if (aScore < ZOMBIQUARIUM_WINNING_SCORE && mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_CLICK_TROPHY)
	{
		mBoard->TutorialArrowRemove();
		mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_CLICK_TROPHY);
		mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL;
	}

	GridItem* aGridItem = nullptr;
	while(mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_BRAIN)
		{
			aGridItem->mGridItemCounter++;
			aGridItem->mPosY += 0.15f;
			if (aGridItem->mPosY >= 500.0f)
			{
				aGridItem->GridItemDie();
			}
		}
	}
}

//0x428510
void Challenge::ShovelAddWallnuts()
{
	for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y - 1; aRow++)
		{
			mBoard->AddPlant(aCol, aRow, SEED_WALLNUT, SEED_NONE);
		}
	}
}

void Challenge::ScaryPotterDontPlaceInCol(int theCol, TodWeightedGridArray* theGridArray, int theGridArrayCount)
{
	for (int i = 0; i < theGridArrayCount; i++)
	{
		if (theGridArray[i].mX == theCol)
		{
			theGridArray[i].mWeight = 0;
		}
	}
}

void Challenge::ScaryPotterFillColumnWithPlant(int theCol, SeedType theSeedType, TodWeightedGridArray* theGridArray, int theGridArrayCount)
{
	ScaryPotterDontPlaceInCol(theCol, theGridArray, theGridArrayCount);

	for (int i = 0; i < MAX_GRID_SIZE_Y - 1; i++)
	{
		Plant* aPlant = mBoard->NewPlant(theCol, i, theSeedType, SeedType::SEED_NONE);
		if (theSeedType == SeedType::SEED_POTATOMINE)
		{
			aPlant->mStateCountdown = 10;
		}
	}
}

//0x428540
void Challenge::ScaryPotterPlacePot(ScaryPotType theScaryPotType, ZombieType theZombieType, SeedType theSeedType, int theCount, TodWeightedGridArray* theGridArray, int theGridArrayCount)
{
	ScaryPotType aPotType = theScaryPotType;
	while (theCount > 0)
	{
		TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(theGridArray, theGridArrayCount);

		GridItem* aScaryPot = mBoard->mGridItems.DataArrayAlloc();
		aScaryPot->mGridItemType = GRIDITEM_SCARY_POT;
		aScaryPot->mGridItemState = GRIDITEM_STATE_SCARY_POT_QUESTION;
		aScaryPot->mGridX = aGrid->mX;
		aScaryPot->mGridY = aGrid->mY;
		aGrid->mWeight = 0;
		aScaryPot->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PLANT, aGrid->mY, 0);
		aScaryPot->mZombieType = theZombieType; aScaryPot->mSeedType = theSeedType; aScaryPot->mScaryPotType = aPotType;
		if (aPotType == SCARYPOT_SUN)
		{
			aScaryPot->mSunCount = Rand(3) + 1;
		}
		--theCount;
	}
}

//0x428620
void Challenge::ScaryPotterChangePotType(GridItemState thePotType, int theCount)
{
	TodWeightedArray<GridItem*> aPotArray[MAX_SCARY_POTS];
	int aPotCount = 0;

	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_SCARY_POT)
		{
			if ((thePotType == GRIDITEM_STATE_SCARY_POT_LEAF && aGridItem->mScaryPotType == SCARYPOT_SEED) ||
				(thePotType == GRIDITEM_STATE_SCARY_POT_ZOMBIE && aGridItem->mZombieType == ZOMBIE_GARGANTUAR))
			{
				aPotArray[aPotCount].mItem = aGridItem;
				aPotArray[aPotCount].mWeight = 1;
				aPotCount++;
			}
		}
	}
	if (theCount > aPotCount)
	{
		theCount = aPotCount;
	}

	for (int i = 0; i < theCount; i++)
	{
		TodWeightedArray<GridItem*>* aScaryPotArray = TodPickArrayItemFromWeightedArray(aPotArray, aPotCount);
		aScaryPotArray->mWeight = 0;
		((GridItem*)(aScaryPotArray->mItem))->mGridItemState = thePotType;
	}
}

//0x4286F0
void Challenge::ScaryPotterPopulate()
{
	int aGridArrayCount = 0;
	TodWeightedGridArray aGridArray[MAX_SCARY_POTS];
	for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++)
	{
		for (int aGridY = 0; aGridY < MAX_GRID_SIZE_Y - 1; aGridY++)
		{
			aGridArray[aGridArrayCount].mX = aGridX;
			aGridArray[aGridArrayCount].mY = aGridY;
			aGridArray[aGridArrayCount].mWeight = 1;
			aGridArrayCount++;

			TOD_ASSERT(aGridArrayCount <= MAX_SCARY_POTS);
		}
	}

	if (mApp->IsAdventureMode() && mBoard->mLevel == 35 
#ifdef _MOBILE_MINIGAMES
		|| mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_VASEBREAKER
#endif
		)
	{
		switch (mSurvivalStage)
		{
		case 0:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(4, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			break;
		case 1:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case 2:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_DANCER, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 3);
			break;
		}
	}
	else
	{
		switch (mApp->mGameMode)
		{
		case GAMEMODE_SCARY_POTTER_1:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_2:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_POTATOMINE, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_3:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_DANCER, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_4:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PUFFSHROOM, 11, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_5:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PUMPKINSHELL, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_MAGNETSHROOM, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 3, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_6:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 2, aGridArray, aGridArrayCount); 
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_TALLNUT, 5, aGridArray, aGridArrayCount); 
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_THREEPEATER, 2, aGridArray, aGridArrayCount); 
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_TORCHWOOD, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 7, aGridArray, aGridArrayCount); 
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_POLEVAULTER, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 2, aGridArray, aGridArrayCount); 
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_7:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SPIKEWEED, 13, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 10, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_8:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PUFFSHROOM, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_TALLNUT, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_POGO, SEED_NONE, 4, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			break;
		case GAMEMODE_SCARY_POTTER_9:
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_THREEPEATER, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_POTATOMINE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PLANTERN, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_GARGANTUAR, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_ZOMBIE, 1);
			break;
		case GAMEMODE_SCARY_POTTER_ENDLESS:
		{
			/*int aNumExtraGargantuars = ClampInt(mSurvivalStage / 10, 0, 8);
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_THREEPEATER, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_POTATOMINE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PLANTERN, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SUN, ZOMBIE_INVALID, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 8 - aNumExtraGargantuars, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_GARGANTUAR, SEED_NONE, 1 + aNumExtraGargantuars, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_ZOMBIE, aNumExtraGargantuars + 1);*/

			if (mSurvivalStage == 0)
			{
				ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(4, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(5, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 5, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 4, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			}
			else if (mSurvivalStage == 1)
			{
				ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(4, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 4, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 4, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 5, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 5, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 1, aGridArray, aGridArrayCount);
				ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			}
			else if (mSurvivalStage == 2)
			{
				ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(8, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 7, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 2, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 3, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 3, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 3, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
				ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
			}
			else
			{
				int aNumExtraGargantuars = ClampInt(mSurvivalStage / 10, 0, 8);
				ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
				ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 2, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_THREEPEATER, 2, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_POTATOMINE, 1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PLANTERN, 1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_SUN, ZOMBIE_INVALID, SEED_NONE, 1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 8 - aNumExtraGargantuars, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 5, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
				ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_GARGANTUAR, SEED_NONE, 1 + aNumExtraGargantuars, aGridArray, aGridArrayCount);
				ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
				ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_ZOMBIE, aNumExtraGargantuars + 1);
			}

			if (mSurvivalStage == 15) // @Patoke: add achievement
				ReportAchievement::GiveAchievement(mApp, AchievementId::ChinaShop, true);

			break;
		}
		default:
			TOD_ASSERT();
			break;
		}
	}

	mScaryPotterPots = ScaryPotterCountPots();
}

//0x429500
void Challenge::ScaryPotterStart()
{
	if (mApp->IsAdventureMode())
	{
		mBoard->DisplayAdvice(_S("[ADVICE_USE_SHOVEL_ON_POTS]"), MESSAGE_STYLE_HINT_STAY, ADVICE_USE_SHOVEL_ON_POTS);
	}
}

//0x4296A0
bool Challenge::ScaryPotterIsCompleted()
{
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_SCARY_POT)
		{
			return false;
		}
	}

	return !mBoard->AreEnemyZombiesOnScreen();
}

//0x4296F0
void Challenge::ScaryPotterUpdate()
{
	if (mChallengeState == STATECHALLENGE_SCARY_POTTER_MALLETING)
	{
		Reanimation* aMalletReanim = mApp->ReanimationGet(mReanimChallenge);
		if (aMalletReanim->mLoopCount > 0)
		{
			GridItem* aScaryPot = mBoard->GetGridItemAt(GRIDITEM_SCARY_POT, mChallengeGridX, mChallengeGridY);
			if (aScaryPot)
			{
				ScaryPotterOpenPot(aScaryPot);
			}

			mChallengeGridX = 0;
			mChallengeGridY = 0;
			aMalletReanim->ReanimationDie();
			mReanimChallenge = REANIMATIONID_NULL;
			mChallengeState = STATECHALLENGE_NORMAL;
		}
	}
}

//0x429760
void Challenge::ScaryPotterMalletPot(GridItem* theScaryPot)
{
	mChallengeGridX = theScaryPot->mGridX;
	mChallengeGridY = theScaryPot->mGridY;
	int aXPos = mBoard->GridToPixelX(theScaryPot->mGridX, theScaryPot->mGridY);
	int aYPos = mBoard->GridToPixelY(theScaryPot->mGridX, theScaryPot->mGridY);
	Reanimation* aMalletReanim = mApp->AddReanimation(aXPos, aYPos, RENDER_LAYER_TOP, REANIM_HAMMER);
	aMalletReanim->PlayReanim("anim_open_pot", REANIM_PLAY_ONCE_AND_HOLD, 0, 40.0f);
	mReanimChallenge = mApp->ReanimationGetID(aMalletReanim);
	mChallengeState = STATECHALLENGE_SCARY_POTTER_MALLETING;
	mApp->PlayFoley(FOLEY_SWING);

	if (mApp->IsEndlessScaryPotter(mApp->mGameMode)) {
		mChallengeScore += 100;
	}
}

//0x4298E0
int Challenge::ScaryPotterCountPots()
{
	int aCount = 0;
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_SCARY_POT)
		{
			aCount++;
		}
	}
	return aCount;
}

//0x429930
bool Challenge::PuzzleIsAwardStage()
{
	if (mApp->IsAdventureMode() 
#ifdef _MOBILE_MINIGAMES
		|| mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_VASEBREAKER
#endif
		)
		return false;

	if (mApp->mGameMode == GameMode::GAMEMODE_SCARY_POTTER_ENDLESS && mSurvivalStage < 2)
		return false;

	int aGoal = mApp->IsEndlessIZombie(mApp->mGameMode) ? 3 : mApp->mGameMode == GameMode::GAMEMODE_SCARY_POTTER_ENDLESS ? 10 : 1;

	return mSurvivalStage % aGoal == 0 || mApp->mGameMode == GameMode::GAMEMODE_SCARY_POTTER_ENDLESS && mSurvivalStage == 3;
}

//0x429980
void Challenge::PuzzlePhaseComplete(int theGridX, int theGridY)
{
	if (PuzzleIsAwardStage())
	{
		CoinType aCoinType;
		int aHit = Rand(100);
		if (aHit < 15)
		{
			aCoinType = mApp->mZenGarden->CanDropPottedPlantLoot() ? COIN_AWARD_PRESENT : COIN_AWARD_MONEY_BAG;
		}
		else if (aHit < 30)
		{
			aCoinType = mApp->mZenGarden->CanDropChocolate() ? COIN_AWARD_CHOCOLATE : COIN_AWARD_MONEY_BAG; 
		}
		else
		{
			aCoinType = COIN_AWARD_BAG_DIAMOND;
		}

		int aPosX = mBoard->GridToPixelX(theGridX, theGridY) + 40;
		int aPosY = mBoard->GridToPixelY(theGridX, theGridY) + 40;
		mBoard->AddCoin(aPosX, aPosY, aCoinType, COIN_MOTION_COIN);
	}
	else
	{
		mBoard->FadeOutLevel();
	}
}

int Challenge::ScaryPotterCountSunInPot(GridItem* theScaryPot)
{
	return theScaryPot->mSunCount;
}

//0x429AC0
void Challenge::ScaryPotterOpenPot(GridItem* theScaryPot)
{
	int aXPos = mBoard->GridToPixelX(theScaryPot->mGridX, theScaryPot->mGridY);
	int aYPos = mBoard->GridToPixelY(theScaryPot->mGridX, theScaryPot->mGridY);
	switch (theScaryPot->mScaryPotType)
	{
	case SCARYPOT_SEED:
		mBoard->AddCoin(aXPos + 20, aYPos, COIN_USABLE_SEED_PACKET, COIN_MOTION_FROM_PLANT)->mUsableSeedType = theScaryPot->mSeedType;
		break;
	case SCARYPOT_ZOMBIE:
		mBoard->AddZombieInRow(theScaryPot->mZombieType, theScaryPot->mGridY, 0)->mPosX = aXPos;
		break;
	case SCARYPOT_SUN:
	{
		int aSunCount = ScaryPotterCountSunInPot(theScaryPot);
		for (int i = 0; i < aSunCount; i++)
		{
			mBoard->AddCoin(aXPos + 15 * i, aYPos, COIN_SUN, COIN_MOTION_FROM_PLANT);
		}
		break;
	}
	default:
		TOD_ASSERT();
		break;
	}

	theScaryPot->GridItemDie();

	if (mBoard->mHelpIndex == ADVICE_USE_SHOVEL_ON_POTS)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_DESTROY_POTS_TO_FINISH_LEVEL]"), MESSAGE_STYLE_HINT_FAST, ADVICE_DESTORY_POTS_TO_FINISIH_LEVEL);
	}
	if (ScaryPotterIsCompleted())
	{
		if (mApp->IsScaryPotterLevel() && !mBoard->IsFinalScaryPotterStage())
		{
			PuzzlePhaseComplete(theScaryPot->mGridX, theScaryPot->mGridY);
		}
		else
		{
			SpawnLevelAward(theScaryPot->mGridX, theScaryPot->mGridY);
		}
	}

	mApp->PlaySample(Sexy::SOUND_BONK);
	mApp->PlayFoley(FOLEY_VASE_BREAKING);
	ParticleEffect anEffect =
		theScaryPot->mGridItemState == GRIDITEM_STATE_SCARY_POT_LEAF ? PARTICLE_VASE_SHATTER_LEAF :
		theScaryPot->mGridItemState == GRIDITEM_STATE_SCARY_POT_ZOMBIE ? PARTICLE_VASE_SHATTER_ZOMBIE :
		PARTICLE_VASE_SHATTER;
	mApp->AddTodParticle(aXPos + 20, aYPos, /*RENDER_LAYER_TOP*/ Board::MakeRenderOrder(RENDER_LAYER_PARTICLE, theScaryPot->mGridY, 0), anEffect);
}

//0x429DB0
void Challenge::ScaryPotterJackExplode(int thePosX, int thePosY)
{
	int aGridX = mBoard->PixelToGridX(thePosX, thePosY);
	int aGridY = mBoard->PixelToGridY(thePosX, thePosY);

	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_SCARY_POT && GridInRange(aGridItem->mGridX, aGridItem->mGridY, aGridX, aGridY, 1, 1))
		{
			ScaryPotterOpenPot(aGridItem);
		}
	}
}

//0x429E50
void Challenge::PuzzleNextStageClear()
{
	mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
	mBoard->mNextSurvivalStageCounter = 0;
	mBoard->mProgressMeterWidth = 0;

	{
		Zombie* aZombie = nullptr;
		while (mBoard->IterateZombies(aZombie))
		{
			if (aZombie->IsOnBoard())
			{
				aZombie->DieNoLoot();
			}
		}
	}
	{
		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->IsOnBoard())
			{
				aPlant->Die();
			}
		}
	}
	mBoard->RefreshSeedPacketFromCursor();
	{
		Coin* aCoin = nullptr;
		while (mBoard->IterateCoins(aCoin))
		{
			if (aCoin->mType == COIN_USABLE_SEED_PACKET)
			{
				aCoin->Die();
			}
			else
			{
				aCoin->TryAutoCollectAfterLevelAward();
			}
		}
	}
	{
		GridItem* aGridItem = nullptr;
		while (mBoard->IterateGridItems(aGridItem))
		{
			aGridItem->GridItemDie();
		}
	}
	// 2026-12-12 修复: 无尽 IZE 的下一关沿用同一个 Board(本函数后紧接 IZombieInitLevel 重新铺植物),
	// 上一关收尾 5 秒里植物/僵尸还在射, 空中残留的子弹(含投掷物)不会随植物/僵尸一起消失,
	// 到下一关会继续飞并打伤新铺的植物. 这里把场上所有子弹统一清掉.
	{
		Projectile* aProjectile = nullptr;
		while (mBoard->IterateProjectiles(aProjectile))
		{
			if (!aProjectile->mDead)
			{
				aProjectile->Die();
			}
		}
	}

	mSurvivalStage++;
	mBoard->ClearAdviceImmediately();
	mBoard->mLevelAwardSpawned = false;
	mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, RENDER_LAYER_TOP, PARTICLE_SCREEN_FLASH);
}

//0x42A040
ZombieType Challenge::IZombieSeedTypeToZombieType(SeedType theSeedType)
{
	// 2026-12-09: IZE Plant Zombies 模式专用映射(新植物僵尸); 其它模式保持原逻辑.
	if (gLawnApp != nullptr && gLawnApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES)
	{
		switch (theSeedType)
		{
		case SEED_SNOWPEA:       return ZOMBIE_SNOW_PEA_HEAD;
		case SEED_REPEATER:      return ZOMBIE_REPEATER_HEAD;
		case SEED_FUMESHROOM:    return ZOMBIE_FUMESHROOM_HEAD;
		case SEED_THREEPEATER:   return ZOMBIE_THREEPEATER_HEAD;
		case SEED_KERNELPULT:    return ZOMBIE_KERNELPULT_HEAD;
		case SEED_UMBRELLA:      return ZOMBIE_UMBRELLA_HEAD;
		case SEED_MELONPULT:     return ZOMBIE_MELONPULT_HEAD;
		case SEED_GLOOMSHROOM:   return ZOMBIE_GLOOMSHROOM_HEAD;
		case SEED_CABBAGEPULT:   return ZOMBIE_CABBAGEPULT_HEAD;
		case SEED_STARFRUIT:     return ZOMBIE_STARFRUIT_HEAD;
		// 旧测试存档中的植物编号映射保留兼容；当前卡槽已全部改用独立僵尸卡。
		case SEED_CACTUS:        return ZOMBIE_PEA_HEAD;
		case SEED_BLOVER:        return ZOMBIE_WALLNUT_HEAD;
		case SEED_SPLITPEA:      return ZOMBIE_JALAPENO_HEAD;
		case SEED_GATLINGPEA:    return ZOMBIE_GATLING_HEAD;
		case SEED_PUMPKINSHELL:  return ZOMBIE_SQUASH_HEAD;
		case SEED_MAGNETSHROOM:  return ZOMBIE_TALLNUT_HEAD;
		default:                 break;   // 独立植物僵尸卡继续走下方通用映射
		}
	}

	if (theSeedType >= SEED_PEASHOOTER && theSeedType <= SEED_CABBAGEPULT)
	{
		// IZE 植物编号卡: 种子编号直接当僵尸编号用(所以 30 号南瓜头=倭瓜僵尸)
		return (ZombieType)theSeedType;
	}

	// 泳池黑夜: 卡槽第 1 格是"旗帜僵尸卡", 底层种子仍是 SEED_ZOMBIE_NORMAL(枚举里没有 SEED_ZOMBIE_FLAG),
	// 这里按模式映射成 ZOMBIE_FLAG, 保证卡面/名字/实际生成的僵尸都是旗帜僵尸.
	if (theSeedType == SEED_ZOMBIE_NORMAL && gLawnApp != nullptr &&
		gLawnApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
		return ZOMBIE_FLAG;

	switch (theSeedType)
	{
	case SEED_ZOMBIE_NORMAL:		return ZOMBIE_NORMAL;
	case SEED_ZOMBIE_TRAFFIC_CONE:	return ZOMBIE_TRAFFIC_CONE;
	case SEED_ZOMBIE_POLEVAULTER:	return ZOMBIE_POLEVAULTER;
	case SEED_ZOMBIE_PAIL:			return ZOMBIE_PAIL;
	case SEED_ZOMBIE_LADDER:		return ZOMBIE_LADDER;
	case SEED_ZOMBIE_DIGGER:		return ZOMBIE_DIGGER;
	case SEED_ZOMBIE_BUNGEE:		return ZOMBIE_BUNGEE;
	case SEED_ZOMBIE_FOOTBALL:		return ZOMBIE_FOOTBALL;
	case SEED_ZOMBIE_BALLOON:		return ZOMBIE_BALLOON;
	case SEED_ZOMBIE_SCREEN_DOOR:	return ZOMBIE_DOOR;
	case SEED_ZOMBONI:				return ZOMBIE_ZAMBONI;
	case SEED_ZOMBIE_POGO:			return ZOMBIE_POGO;
	case SEED_ZOMBIE_DANCER:		return ZOMBIE_DANCER;
	case SEED_ZOMBIE_GARGANTUAR:	return ZOMBIE_GARGANTUAR;
	case SEED_ZOMBIE_IMP:			return ZOMBIE_IMP;
	case SEED_ZOMBIE_PEA_HEAD:		return ZOMBIE_PEA_HEAD;
	case SEED_ZOMBIE_SQUASH_HEAD:	return ZOMBIE_SQUASH_HEAD;
	case SEED_ZOMBIE_FUMESHROOM_HEAD:	return ZOMBIE_FUMESHROOM_HEAD;
	case SEED_ZOMBIE_GATLING_HEAD:	return ZOMBIE_GATLING_HEAD;
	case SEED_ZOMBIE_CABBAGEPULT_HEAD:	return ZOMBIE_CABBAGEPULT_HEAD;
	case SEED_ZOMBIE_KERNELPULT_HEAD:	return ZOMBIE_KERNELPULT_HEAD;
	case SEED_ZOMBIE_UMBRELLA_HEAD:	return ZOMBIE_UMBRELLA_HEAD;
	case SEED_ZOMBIE_STARFRUIT_HEAD:	return ZOMBIE_STARFRUIT_HEAD;
	case SEED_ZOMBIE_JALAPENO_HEAD:	return ZOMBIE_JALAPENO_HEAD;
	case SEED_ZOMBIE_GLOOMSHROOM_HEAD:	return ZOMBIE_GLOOMSHROOM_HEAD;
	case SEED_ZOMBIE_WALLNUT_HEAD:	return ZOMBIE_WALLNUT_HEAD;
	case SEED_ZOMBIE_SNOW_PEA_HEAD:	return ZOMBIE_SNOW_PEA_HEAD;
	case SEED_ZOMBIE_TALLNUT_HEAD:	return ZOMBIE_TALLNUT_HEAD;
	case SEED_ZOMBIE_REPEATER_HEAD:	return ZOMBIE_REPEATER_HEAD;
	case SEED_ZOMBIE_MELONPULT_HEAD:	return ZOMBIE_MELONPULT_HEAD;
	case SEED_ZOMBIE_THREEPEATER_HEAD:	return ZOMBIE_THREEPEATER_HEAD;
	default:						/*TOD_ASSERT();*/ return ZOMBIE_NORMAL;
	}
}

//0x42A0F0
void Challenge::IZombiePlaceZombie(ZombieType theZombieType, int theGridX, int theGridY)
{
	// 泳池黑夜: 撑杆僵尸在水路直接替换成海豚骑士僵尸(海豚本来就是水路单位), 陆地行不受影响
	bool aDolphinDiveIn = false;
	// 泳池黑夜: 撑杆僵尸放在水路会变成海豚骑士; 原版的海豚骑士僵尸放在水路也走同一套(同样右移一列)
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
		(theZombieType == ZOMBIE_POLEVAULTER || theZombieType == ZOMBIE_DOLPHIN_RIDER) &&
		mBoard->IsPoolSquare(theGridX, theGridY))
	{
		theZombieType = ZOMBIE_DOLPHIN_RIDER;
		if (theGridX + 1 <= 8)
		{
			// 海豚的落点会往左偏一格: 把它往右挪一列放(用户在第六列放, 实际放在第七列), 落点正好回到用户放的那一格
			theGridX = theGridX + 1;
		}
		else
		{
			// 放在最后一列(第 9 列)时没法再往右挪, 改成从池子右侧的入水点按原版流程自然跳入水中
			aDolphinDiveIn = true;
		}
	}

	Zombie* aZombie = mBoard->AddZombieInRow(theZombieType, theGridY, 0);
	if (theZombieType == ZOMBIE_BUNGEE)
	{
		aZombie->mTargetCol = theGridX;
		aZombie->SetRow(theGridY);
		aZombie->mPosX = mBoard->GridToPixelX(theGridX, theGridY);
		aZombie->mPosY = aZombie->GetPosYBasedOnRow(theGridY);
		aZombie->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, theGridY, 7);
	}
	else
	{
		aZombie->mPosX = mBoard->GridToPixelX(theGridX, theGridY) - 30.0f;
	}

	// 泳池黑夜: 潜水僵尸放在水路时走原版的"跳入水中"流程(动画/水花/贴图都是原版状态, 不会像走路那样站在水面上)
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && theZombieType == ZOMBIE_SNORKEL &&
		mBoard->IsPoolSquare(theGridX, theGridY))
	{
		// 放在最后一列时没地方右移, 和"从岸上入水"一样: 放到池子右侧入水点, 交给原版走路->跳水逻辑
		if (theGridX >= 8)
		{
			aZombie->mPosX = 705.0f;
			aZombie->mPosY = aZombie->GetPosYBasedOnRow(theGridY);
		}
		else
		{
			aZombie->mInPool = true;
			aZombie->mZombiePhase = PHASE_SNORKEL_INTO_POOL;
			aZombie->PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
			aZombie->mVelX = 0.2f;

			// 跳水动作会让入水点往左偏一格, 和撑杆->海豚一样把放置点往右挪一列
			theGridX = theGridX + 1;
			aZombie->mPosX = mBoard->GridToPixelX(theGridX, theGridY) - 30.0f;
		}
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && theZombieType == ZOMBIE_DOLPHIN_RIDER &&
		mBoard->IsPoolSquare(theGridX, theGridY))
	{
		aZombie->mInPool = true;
		aZombie->mAltitude = 0.0f;
		aZombie->mPosX -= 70.0f;
		aZombie->mZombiePhase = PHASE_DOLPHIN_RIDING;
		aZombie->mZombieAttackRect = Rect(-29, 0, 70, 115);
		aZombie->PlayZombieReanim("anim_ride", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
	}
	// 泳池黑夜: 冰车/舞王/矿工/投篮车等放在水路不合理(体积/机制会无视植物或无法正常下水),
	// 不再生成缠绕水草植物实体, 只给僵尸挂上缠绕动画并让它慢慢沉入水底(沉没与死亡由 Zombie 侧处理)
	// 巨人/红眼巨人(2026-12-02 用户要求): 允许放在水路, 像陆地行一样正常走路/攻击, 不再被拖下水.
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
		mBoard->IsPoolSquare(theGridX, theGridY) &&
		(theZombieType == ZOMBIE_ZAMBONI || theZombieType == ZOMBIE_BOBSLED ||
			theZombieType == ZOMBIE_DANCER ||
			theZombieType == ZOMBIE_DIGGER || theZombieType == ZOMBIE_CATAPULT ||
			theZombieType == ZOMBIE_POGO || theZombieType == ZOMBIE_BACKUP_DANCER ||
			theZombieType == ZOMBIE_NEWSPAPER || theZombieType == ZOMBIE_YETI ||
			theZombieType == ZOMBIE_JACK_IN_THE_BOX ||
			theZombieType == ZOMBIE_LADDER || theZombieType == ZOMBIE_FOOTBALL))
	{
		// 冰车下水前可能已经在泳池里留下冰道, 一起清掉, 免得水面上留一块冰
		if (theZombieType == ZOMBIE_ZAMBONI)
		{
			mBoard->mIceTimer[theGridY] = 0;
			mBoard->mIceMinX[theGridY] = 0;
		}

		aZombie->PoolSplash(false);
		mApp->PlayFoley(FoleyType::FOLEY_FLOOP);

		// 缠绕水草只作为抓取动画挂在僵尸身上, 不生成水草植物实体
		Reanimation* aGrabReanim = aZombie->AddAttachedReanim(-13.0f, 15.0f, ReanimationType::REANIM_TANGLEKELP);
		if (aGrabReanim != nullptr)
		{
			aGrabReanim->SetFramesForLayer("anim_grab");
			aGrabReanim->mAnimRate = 24.0f;
			aGrabReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
		}

		// 进入"被拖下水"状态: mInPool 让 Zombie::UpdateZombiePool 每帧执行 mAltitude--, 僵尸慢慢下沉;
		// 沉到足够深后的 DieWithLoot 由 Zombie 侧负责, 这里不能直接杀僵尸
		aZombie->mInPool = true;
		aZombie->mPoolNightDrown = true;   // 让 Zombie 侧强制走"只下沉"路径(矿工等类型逻辑不会再把它拽回走路)
		aZombie->mAltitude = 0.0f;
		aZombie->mZombieHeight = ZombieHeight::HEIGHT_DRAGGED_UNDER;
	}
}

//0x42A210
void Challenge::IZombieMouseDownWithZombie(int theX, int theY, int theClickCount)
{
	if (theClickCount >= 0)
	{
		SeedType aSeedType = mBoard->mCursorObject->mType;
		int aGridX = mBoard->PlantingPixelToGridX(theX, theY, aSeedType);
		int aGridY = mBoard->PlantingPixelToGridY(theX, theY, aSeedType);

		// 2026-12-11 坟墓模式: 卡槽里的"气球僵尸"卡改成"墓碑吞噬者"——放到墓碑上会召唤墓碑吞噬者
		// 啃掉该墓碑(原版被吃动画), 150 阳光, 一次消耗一个墓碑.
		if (gLawnApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE &&
			aSeedType == SeedType::SEED_ZOMBIE_BALLOON)
		{
			if (theClickCount && aGridX != -1 && aGridY != -1)
			{
				GridItem* aGraveStone = mBoard->GetGraveStoneAt(aGridX, aGridY);
				if (aGraveStone == nullptr || !aGraveStone->GraveStoneIsIntact())
				{
					mBoard->DisplayAdvice(_S("[ADVICE_GRAVEBUSTERS_ON_GRAVES]"), MESSAGE_STYLE_HINT_FAST, ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES);
					return;
				}

				int aCost = mBoard->GetCurrentPlantCost(aSeedType, SeedType::SEED_NONE);
				if (!mApp->mEasyPlantingCheat && !mBoard->TakeSunMoney(aCost))
				{
					return;
				}

				aGraveStone->GraveStoneStartEaten(true);
				int aSeedBankIndex = mBoard->mCursorObject->mSeedBankIndex;
				if (aSeedBankIndex >= 0 && aSeedBankIndex < mBoard->mSeedBank->mNumPackets)
				{
					mBoard->mSeedBank->mSeedPackets[aSeedBankIndex].WasPlanted();
				}
				mApp->PlayFoley(FoleyType::FOLEY_PLANT);
				mBoard->ClearCursor();
				return;
			}
		}

		if (aGridX != -1 && aGridY != -1 && theClickCount)
		{
			PlantingReason aReason = CanPlantAt(aGridX, aGridY, aSeedType);
			if (IsIZombiePlantSeed(aSeedType))
			{
				ZombieType aZombieType = IZombieSeedTypeToZombieType(aSeedType);
				if (aZombieType == ZOMBIE_BUNGEE)
					aReason = (aGridX < 5 || Zombie::FindBungeeCharmedTarget(mBoard, aGridX, aGridY) != nullptr) &&
						!mBoard->BungeeIsTargetingCell(aGridX, aGridY) ? PLANTING_OK : PLANTING_NOT_HERE;
				else
					aReason = aGridX >= 5 ? PLANTING_OK : PLANTING_NOT_HERE;
			}
			if (gPvzToolkitBridge.flags & TK_CHEAT_PLANT_ANYWHERE)
				aReason = PLANTING_OK;
			if (aReason == PLANTING_OK)
			{
				if (mApp->mEasyPlantingCheat || mBoard->TakeSunMoney(mBoard->GetCurrentPlantCost(aSeedType, SEED_NONE)))
				{
					mBoard->ClearAdvice(ADVICE_I_ZOMBIE_LEFT_OF_LINE);
					mBoard->ClearAdvice(ADVICE_I_ZOMBIE_NOT_PASSED_LINE);
					ZombieType aZombieType = IZombieSeedTypeToZombieType(aSeedType);
					IZombiePlaceZombie(aZombieType, aGridX, aGridY);

					TOD_ASSERT(mBoard->mCursorObject->mSeedBankIndex >= 0 && mBoard->mCursorObject->mSeedBankIndex < mBoard->mSeedBank->mNumPackets);
					mBoard->mSeedBank->mSeedPackets[mBoard->mCursorObject->mSeedBankIndex].WasPlanted();
					mApp->PlayFoley(FOLEY_PLANT);
					mBoard->ClearCursor();
				}
			}
			else
			{
				mBoard->ClearAdvice(ADVICE_NONE);
				if (IZombieSeedTypeToZombieType(aSeedType) == ZOMBIE_BUNGEE)
				{
					mBoard->DisplayAdvice(_S("[ADVICE_I_ZOMBIE_LEFT_OF_LINE]"), MESSAGE_STYLE_HINT_LONG, ADVICE_I_ZOMBIE_LEFT_OF_LINE);
				}
				else
				{
					mBoard->DisplayAdvice(_S("[ADVICE_I_ZOMBIE_NOT_PASSED_LINE]"), MESSAGE_STYLE_HINT_LONG, ADVICE_I_ZOMBIE_NOT_PASSED_LINE);
				}
			}

			return;
		}
	}
	mBoard->RefreshSeedPacketFromCursor();
	mApp->PlayFoley(FOLEY_DROP);
}

//0x42A530
void Challenge::IZombieSetupPlant(Plant* thePlant)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
	Reanimation* aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
	Reanimation* aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);
	if (aBodyReanim)	aBodyReanim->mAnimRate = 0;
	if (aHeadReanim)	aHeadReanim->mAnimRate = 0;
	if (aHeadReanim2)	aHeadReanim2->mAnimRate = 0;
	if (aHeadReanim3)	aHeadReanim3->mAnimRate = 0;

	if (thePlant->mSeedType == SEED_POTATOMINE)
	{
		thePlant->PlayBodyReanim("anim_armed", REANIM_LOOP, 0, 0);
		thePlant->mState = STATE_POTATO_ARMED;
	}

	thePlant->mBlinkCountdown = 0;
	thePlant->UpdateReanim();
}

//0x42A660
void Challenge::IZombiePlacePlantInSquare(SeedType theSeedType, int theGridX, int theGridY)
{
	// 与修改器"随意放置"作弊无关: 布阵落点必须实际空闲 (CanPlantAt 会被作弊绕过)
	if (!mBoard->IsIceAt(theGridX, theGridY) &&
		mBoard->GetTopPlantAt(theGridX, theGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) == nullptr)
	{
		// 泳池黑夜: 泳池格要先铺睡莲再放主体植物(香蒲本身是水生植物, 不需要睡莲)
		// 没有 TOPPLANT_ONLY_LILY_PAD 这个优先级, 用 TOPPLANT_ONLY_UNDER_PLANT 查底层植物
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
			theGridX >= 0 && theGridX < MAX_GRID_SIZE_X && theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y &&
			mBoard->mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_POOL &&
			theSeedType != SEED_CATTAIL && theSeedType != SEED_TANGLEKELP &&   // 缠绕水草不放睡莲
			mBoard->GetTopPlantAt(theGridX, theGridY, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT) == nullptr)
		{
			IZombieSetupPlant(mBoard->NewPlant(theGridX, theGridY, SEED_LILYPAD));
		}
		IZombieSetupPlant(mBoard->NewPlant(theGridX, theGridY, theSeedType));
	}
}

//0x42A6C0
void Challenge::IZombiePlacePlants(SeedType theSeedType, int theCount, int theGridY)
{
	// 关卡中植物（或限制红线）的列数
	int aColumns = 6;
	GameMode aGameMode = mApp->mGameMode;
	if (aGameMode >= GAMEMODE_PUZZLE_I_ZOMBIE_1 && aGameMode <= GAMEMODE_PUZZLE_I_ZOMBIE_5)
	{
		aColumns = 4;
	}
	else if (aGameMode != GAMEMODE_PUZZLE_I_ZOMBIE_9)
	{
		aColumns = 5;
	}

	// 黑夜屋顶: 5 行 x 6 列 = 30 格种植区
	if (aGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT)
	{
		aColumns = 6;
	}

	// 只能生成在 aMinGridY 行与 aMaxGridY 行之间
	int aMinGridY, aMaxGridY;
	if (theGridY == -1)  // 参数 theGridY 使用默认的 -1 时，不限定生成范围
	{
		aMinGridY = 0;  // 从第 0 行开始
		aMaxGridY = aGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ? 5 : 4;  // 泳池黑夜 6 行, 其它 IZE 仍为 5 行
	}
	else
	{
		aMinGridY = theGridY;
		aMaxGridY = theGridY;  // 可种植范围从 theGridY 行至 theGridY 行，表示限定种植的行只能为 theGridY
	}

	std::vector<TodWeightedGridArray> aGridArray;
	// 将从 theGridY 行至 aMaxGridY 行的选择数据写入格子数组中
	for (int aRow = aMinGridY; aRow <= aMaxGridY; aRow++)
	{
		// 对于每一行，写入红线左侧每一列的选择数据
		for (int aCol = 0; aCol < aColumns; aCol++)
		{
			// 当且仅当格子内可以种植目标植物时
			// 注意: 不能用 CanPlantAt —— 修改器"随意放置"作弊会绕过它, 导致布阵挑中已占用格,
			// 产生重叠植物与空位; 这里必须直接按实际占用检查
			GridSquareType aSq = mBoard->mGridSquareType[aCol][aRow];
			bool aFree = aSq != GridSquareType::GRIDSQUARE_NONE && aSq != GridSquareType::GRIDSQUARE_DIRT &&
				!mBoard->IsIceAt(aCol, aRow) &&
				mBoard->GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) == nullptr;
			// 泳池黑夜: 土豆地雷/地刺不能放在水路格, 只在陆地行选落点(其它模式与其它植物不受影响)
			bool aDisallowedOnPool = aGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
				(theSeedType == SEED_POTATOMINE || theSeedType == SEED_SPIKEWEED) &&
				mBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_POOL;
			if (aFree && !aDisallowedOnPool)
			{
				// 坚果和火炬树桩只会出现在靠右侧的 3 列；强化和增强模式的裂荚射手不会出现在首列
				bool aRestrictSplitPea = (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED ||
					mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
					mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
					mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
					mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES) && theSeedType == SEED_SPLITPEA;
				if ((!aRestrictSplitPea && theSeedType != SEED_WALLNUT && theSeedType != SEED_TORCHWOOD) ||
					(aRestrictSplitPea && aCol > 0) ||
					((theSeedType == SEED_WALLNUT || theSeedType == SEED_TORCHWOOD) && aColumns - aCol <= 3))
				{
					aGridArray.push_back({ aCol, aRow, 1 });
				}
			}
		}
	}

	if (theCount > (int)aGridArray.size())
		theCount = (int)aGridArray.size();

	// 依次选择 theCount 个格子并在这些格子中放置植物
	for (int i = 0; i < theCount; i++)
	{
		int aPickIndex = Rand((int)aGridArray.size());
		TodWeightedGridArray aPicked = aGridArray[aPickIndex];
		IZombiePlacePlantInSquare(theSeedType, aPicked.mX, aPicked.mY);
		aGridArray.erase(aGridArray.begin() + aPickIndex);
	}
}


// 按行均匀放置同类植物: 每次优先选"当前该植物数量最少且有空格"的行, 行内随机选列.
// 2026-12-08 用户要求: 让向日葵尽可能在每一路均匀分布.
void Challenge::IZombiePlacePlantsEvenly(SeedType theSeedType, int theCount, int theGridY)
{
	if (!mApp->IsCustomIZombieLevel())
	{
		IZombiePlacePlants(theSeedType, theCount, theGridY);
		return;
	}
	int aColumns = 6;
	GameMode aGameMode = mApp->mGameMode;
	if (aGameMode >= GAMEMODE_PUZZLE_I_ZOMBIE_1 && aGameMode <= GAMEMODE_PUZZLE_I_ZOMBIE_5)
		aColumns = 4;
	else if (aGameMode != GAMEMODE_PUZZLE_I_ZOMBIE_9)
		aColumns = 5;
	if (aGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT)
		aColumns = 6;

	int aMinGridY, aMaxGridY;
	if (theGridY == -1)
	{
		aMinGridY = 0;
		aMaxGridY = aGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ? 5 : 4;
	}
	else
	{
		aMinGridY = theGridY;
		aMaxGridY = theGridY;
	}

	std::vector<int> aFreeCols[MAX_GRID_SIZE_Y];
	int aRowCount[MAX_GRID_SIZE_Y] = { 0 };

	// 已经存在的同类植物也计入行数量(例如关卡固定摆好的向日葵)
	Plant* aExisting = nullptr;
	while (mBoard->IteratePlants(aExisting))
	{
		if (aExisting->mSeedType == theSeedType && aExisting->mRow >= aMinGridY && aExisting->mRow <= aMaxGridY)
			aRowCount[aExisting->mRow]++;
	}

	for (int aRow = aMinGridY; aRow <= aMaxGridY; aRow++)
	{
		for (int aCol = 0; aCol < aColumns; aCol++)
		{
			GridSquareType aSq = mBoard->mGridSquareType[aCol][aRow];
			bool aFree = aSq != GridSquareType::GRIDSQUARE_NONE && aSq != GridSquareType::GRIDSQUARE_DIRT &&
				!mBoard->IsIceAt(aCol, aRow) &&
				mBoard->GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) == nullptr;
			if (aFree)
				aFreeCols[aRow].push_back(aCol);
		}
	}

	for (int i = 0; i < theCount; i++)
	{
		int aBestCount = 0x7FFFFFFF;
		int aBestRows[MAX_GRID_SIZE_Y];
		int aBestRowCount = 0;
		for (int aRow = aMinGridY; aRow <= aMaxGridY; aRow++)
		{
			if (aFreeCols[aRow].empty())
				continue;
			if (aRowCount[aRow] < aBestCount)
			{
				aBestCount = aRowCount[aRow];
				aBestRowCount = 0;
			}
			if (aRowCount[aRow] == aBestCount)
				aBestRows[aBestRowCount++] = aRow;
		}
		if (aBestRowCount == 0)
			break;
		int aRow = aBestRows[Rand(aBestRowCount)];
		int aColIndex = Rand((int)aFreeCols[aRow].size());
		int aCol = aFreeCols[aRow][aColIndex];
		aFreeCols[aRow].erase(aFreeCols[aRow].begin() + aColIndex);
		IZombiePlacePlantInSquare(theSeedType, aCol, aRow);
		aRowCount[aRow]++;
	}
}

// 统计棋盘上的主体植物数量(南瓜头是额外保护层, 睡莲是泳池格地面层, 都不计入主体)
static int IZombieCountMainPlants(Board* theBoard)
{
	int aCount = 0;
	Plant* aPlant = nullptr;
	while (theBoard->IteratePlants(aPlant))
	{
		if (aPlant->mSeedType != SEED_PUMPKINSHELL && aPlant->mSeedType != SEED_LILYPAD && aPlant->mSeedType != SEED_FLOWERPOT)
			aCount++;
	}
	return aCount;
}

// 泳池黑夜 / 黑夜屋顶: 标准 25 株生成后, 把主体植物补满到 30 格(6x5 / 5x6).
// 补充格不再按现有植物比例繁殖, 也不再从全局攻击性植物表里挑, 而是**只在本关原生阵容**
// (标准 25 株里出现的输出植物种类)里随机挑; 后续的 strengthen 阶段会再按各模式的列/水路限制做修正.
static SeedType IZombiePickAttackingPlantForChomper();
static bool IZombieIsOutputPlant(SeedType theSeedType);

void Challenge::IZombiePlaceExtraPlants(int theTargetPlantCount)
{
	int aMainCount = IZombieCountMainPlants(mBoard);
	int aExtraCount = theTargetPlantCount - aMainCount;
	if (aExtraCount <= 0 || aMainCount <= 0)
		return;

	// 补格只在"本关原生阵容里的输出植物"里挑(2026-12-02 用户要求):
	// 标准 25 株就是本关原始阵容, 先把棋盘上已有的主体植物种类收集起来, 过滤出输出植物,
	// 再从这些种类里随机挑; 不再用全局候选表(豌豆/寒冰/西瓜等), 避免补出本关阵容里没有的植物.
	SeedType aNativeTypes[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	int aNativeCount = 0;
	Plant* aNativePlant = nullptr;
	while (mBoard->IteratePlants(aNativePlant))
	{
		SeedType aNativeType = aNativePlant->mSeedType;
		if (aNativeType == SEED_PUMPKINSHELL || aNativeType == SEED_LILYPAD || aNativeType == SEED_FLOWERPOT)
			continue;
		if (!IZombieIsOutputPlant(aNativeType))
			continue;
		bool aListed = false;
		for (int i = 0; i < aNativeCount; i++)
		{
			if (aNativeTypes[i] == aNativeType)
			{
				aListed = true;
				break;
			}
		}
		if (!aListed)
			aNativeTypes[aNativeCount++] = aNativeType;
	}
	if (aNativeCount == 0)
		return;

	// 每格随机挑一种原生输出植物; 连续放不下(没有合法空格)就停止
	int aPlacedCount = 0;
	int aFailStreak = 0;
	while (aPlacedCount < aExtraCount && aFailStreak < 24)
	{
		SeedType aPickType = aNativeTypes[Rand(aNativeCount)];
		int aBeforeCount = IZombieCountMainPlants(mBoard);
		IZombiePlacePlants(aPickType, 1, -1);
		int aAddedCount = IZombieCountMainPlants(mBoard) - aBeforeCount;
		if (aAddedCount <= 0)
		{
			aFailStreak++;
			continue;
		}
		aFailStreak = 0;
		aPlacedCount += aAddedCount;
	}
}

int gIZombieNextFormation = -1;

// 这些植物不能套南瓜头: 一次性/地面类植物(土豆雷、猫尾草、地刺、地刺王、一次性爆炸/冰冻/缠绕类)
static bool IZombieCantHavePumpkin(SeedType theSeedType)
{
    switch (theSeedType)
    {
    case SEED_CHERRYBOMB:
    case SEED_JALAPENO:
    case SEED_SQUASH:
    case SEED_DOOMSHROOM:
    case SEED_ICESHROOM:
    case SEED_POTATOMINE:
    case SEED_CHOMPER:
        // 2026-12-08: 大嘴花不套南瓜头
    case SEED_TANGLEKELP:
    case SEED_SPIKEWEED:
    case SEED_SPIKEROCK:
    case SEED_CATTAIL:
    case SEED_GARLIC:
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    case SEED_CHERRYHOVERBOMB:
    case SEED_NUKECUMBER:
#endif
        return true;
    default:
        return false;
    }
}

// 小喷菇 50% 替换用的攻击性植物候选(黑夜增强/黑夜困难/黑夜泳池);
// 每种植物本关最多替换一次(比如不能同时出现两个仙人掌), 候选用完就不再替换.
// 随机挑一种攻击性植物(不限次数; 泳池黑夜水路大嘴花替换用)
static SeedType IZombiePickAttackingPlantForChomper()
{
    static const SeedType aCandidates[] =
    {
        SEED_PEASHOOTER, SEED_SNOWPEA, SEED_REPEATER, SEED_THREEPEATER, SEED_SPLITPEA,
        SEED_CACTUS, SEED_STARFRUIT, SEED_CABBAGEPULT, SEED_KERNELPULT,
        SEED_FUMESHROOM, SEED_MELONPULT,
    };
    SeedType aPicked = aCandidates[Rand((int)(sizeof(aCandidates) / sizeof(aCandidates[0])))];
    // 黑夜屋顶进一步降低补满空格时的西瓜权重(1/11 -> 1/22), 其它模式不变。
    if (gLawnApp != nullptr && gLawnApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT &&
        aPicked == SEED_MELONPULT && Rand(2) == 0)
        return SEED_CABBAGEPULT;
    return aPicked;
}

static SeedType IZombiePickAttackingPlantForPuffshroom(bool* theUsed)
{
    static const SeedType aCandidates[] =
    {
        SEED_PEASHOOTER, SEED_SNOWPEA, SEED_REPEATER, SEED_THREEPEATER, SEED_SPLITPEA,
        SEED_CACTUS, SEED_STARFRUIT, SEED_CABBAGEPULT, SEED_KERNELPULT,
        SEED_FUMESHROOM, SEED_MELONPULT,
    };
    const int aCount = (int)(sizeof(aCandidates) / sizeof(aCandidates[0]));
    int aAvailable[32];
    int aAvailableCount = 0;
    for (int i = 0; i < aCount; i++)
    {
        if (theUsed[aCandidates[i]])
            continue;
        // 黑夜屋顶的小喷菇替换有一半轮次不提供西瓜候选; 不妨碍"每种最多一次"规则。
        if (gLawnApp != nullptr && gLawnApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT &&
            aCandidates[i] == SEED_MELONPULT && Rand(2) == 0)
            continue;
        aAvailable[aAvailableCount++] = aCandidates[i];
    }
    if (aAvailableCount == 0)
        return SEED_NONE;

    SeedType aPicked = (SeedType)aAvailable[Rand(aAvailableCount)];
    theUsed[aPicked] = true;
    return aPicked;
}

static bool IZombieIsOutputPlant(SeedType theSeedType)
{
	switch (theSeedType)
	{
	case SEED_PEASHOOTER:
	case SEED_SNOWPEA:
	case SEED_CHOMPER:
	case SEED_REPEATER:
	case SEED_PUFFSHROOM:
	case SEED_FUMESHROOM:
	case SEED_SCAREDYSHROOM:
	case SEED_POTATOMINE:
	case SEED_THREEPEATER:
	case SEED_TANGLEKELP:
	case SEED_CACTUS:
	case SEED_SPLITPEA:
	case SEED_STARFRUIT:
	case SEED_CABBAGEPULT:
	case SEED_KERNELPULT:
	case SEED_MELONPULT:
	case SEED_GATLINGPEA:
	case SEED_GLOOMSHROOM:
	case SEED_CATTAIL:
	case SEED_WINTERMELON:
		return true;
	default:
		return false;
	}
}

void Challenge::IZombieStrengthenPlants(bool theSpecialFormation, int theFormationType)
{

	Plant* aPlants[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	SeedType aOldTypes[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	SeedType aNewTypes[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	int aCols[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	int aRows[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	int aPlantCount = 0;
	bool aGloomshroomReplaced = false;
	int aPiercingGloomshroomCount = 0;
	int aCattailCount = 0;
	bool aPuffshroomUsed[NUM_SEED_TYPES] = {};   // 小喷菇替换: 每种攻击性植物本关最多用一次
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		// 睡莲是泳池格的地面层, 花盆是屋顶的地面层, 都不是主体植物, 不参与强化替换
		if (aPlant->mSeedType == SEED_LILYPAD || aPlant->mSeedType == SEED_FLOWERPOT)
			continue;

		SeedType aOldType = aPlant->mSeedType;
		SeedType aNewType = aOldType;
		if (!theSpecialFormation)
		{
			if (aOldType == SEED_PEASHOOTER)
			{
				int aHit = Rand(100);
				if (aHit < 30)
					aNewType = SEED_CABBAGEPULT;
				else if (aHit < 60)
					aNewType = SEED_CACTUS;
			}
			else if (aOldType == SEED_FUMESHROOM && !aGloomshroomReplaced && Rand(3) == 0)
			{
				aNewType = SEED_GLOOMSHROOM;
				aGloomshroomReplaced = true;
			}

			if (mSurvivalStage >= 10)
			{
				if (aOldType == SEED_REPEATER && Rand(100) < 20)
					aNewType = SEED_GATLINGPEA;
			}


			// 黑夜增强 / 黑夜困难 / 黑夜泳池 / 黑夜植物僵尸: 每个小喷菇 50% 概率替换成攻击性植物
			if (aOldType == SEED_PUFFSHROOM && aNewType == aOldType &&
				(mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
					mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
					mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
					mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES) && Rand(100) < 50)
			{
				SeedType aPuffReplacement = IZombiePickAttackingPlantForPuffshroom(aPuffshroomUsed);
				if (aPuffReplacement != SEED_NONE)
					aNewType = aPuffReplacement;
			}

			// 控制主题(forced 6 -> 阵型类型 3/4): 第 11 轮起双发射手 30% -> 机枪射手
			// (不做裂荚->猫尾草, 避免前几轮就出猫尾草)
			if ((theFormationType == 3 || theFormationType == 4) && mSurvivalStage >= 10 &&
				aNewType == aOldType && aOldType == SEED_REPEATER && Rand(100) < 30)
			{
				aNewType = SEED_GATLINGPEA;
			}
		}
		else if (theFormationType == 0)
		{
			if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT)
			{
				// 黑夜屋顶输出主题: 不再生成火炬(生成源在后面火炬判定处已禁用), 射手替换规则:
				// 双发射手: 先按原规则 30% 变成机枪(再统一转冰西瓜), 其余 4/12 玉米 / 1/12 西瓜 / 7/12 卷心菜
				// 寒冰射手: 4/12 大喷菇 / 1/12 西瓜 / 7/12 卷心菜
				// 机枪射手(含由双发变来的): 冰西瓜
				if (aOldType == SEED_REPEATER && Rand(100) < (mSurvivalStage >= 29 ? 50 : 30))   // 第30关起: 30% -> 50%
					aNewType = SEED_GATLINGPEA;

				if (aNewType == SEED_GATLINGPEA)
				{
					aNewType = SEED_WINTERMELON;
				}
				else if (aOldType == SEED_REPEATER)
				{
					// 屋顶夜继续减少西瓜: 玉米 4/12, 西瓜 1/12, 卷心菜 7/12
					int aRoll = Rand(12);
					aNewType = aRoll < 4 ? SEED_KERNELPULT : (aRoll == 4 ? SEED_MELONPULT : SEED_CABBAGEPULT);
				}
				else if (aOldType == SEED_SNOWPEA)
				{
					// 屋顶夜继续减少西瓜: 大喷菇 4/12, 西瓜 1/12, 卷心菜 7/12
					int aRoll = Rand(12);
					aNewType = aRoll < 4 ? SEED_FUMESHROOM : (aRoll == 4 ? SEED_MELONPULT : SEED_CABBAGEPULT);
				}
			}
			else if (aOldType == SEED_REPEATER && Rand(100) < (mSurvivalStage >= 29 ? 50 : 30))   // 第30关起: 30% -> 50%
				aNewType = SEED_GATLINGPEA;
			// 泳池黑夜: 猫尾草只能出现在水路(泳池行)
			else if (aOldType == SEED_SPLITPEA && aCattailCount < (mSurvivalStage >= 19 ? 2 : 1) && Rand(100) < 50 &&   // 第20关起最多 2 个
				(mApp->mGameMode != GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT || mBoard->mPlantRow[aPlant->mRow] == PlantRowType::PLANTROW_POOL))
			{
				aNewType = SEED_CATTAIL;
				aCattailCount++;
			}
		}
		else if (theFormationType == 3 && aOldType == SEED_FUMESHROOM && aPiercingGloomshroomCount < 2 && Rand(100) < 30)
		{
			aNewType = SEED_GLOOMSHROOM;
			aPiercingGloomshroomCount++;
		}

		// 泳池黑夜: 水路的大嘴花 2/3 概率替换成攻击性植物(普通阵和特殊阵都生效)
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
			mBoard->mPlantRow[aPlant->mRow] == PlantRowType::PLANTROW_POOL &&
		// 2026-12-08: 泳池黑夜水路大嘴花替换概率 2/3 -> 1/2
			aOldType == SEED_CHOMPER && aNewType == aOldType && Rand(2) == 0)
		{
			aNewType = IZombiePickAttackingPlantForChomper();
		}

		// 2026-12-08: 泳池黑夜水路(泳池行)的倭瓜 50% 换成缠绕水草
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
			mBoard->mPlantRow[aPlant->mRow] == PlantRowType::PLANTROW_POOL &&
			aOldType == SEED_SQUASH && aNewType == aOldType && Rand(100) < 50)
		{
			aNewType = SEED_TANGLEKELP;
		}

		// 2026-12-08: 第20关起, 所有阵型 豌豆射手/仙人掌 1/3 替换为三线射手
		if (mSurvivalStage >= 19 && (aOldType == SEED_PEASHOOTER || aOldType == SEED_CACTUS) && Rand(3) == 0)
			aNewType = SEED_THREEPEATER;

		// 黑夜屋顶: 左侧四列(0~3)不许有射手(裂荚射手除外), 统一换成投手/蘑菇;
		// 右侧两列(4~5)保持原样. (先替换, 之后的火炬判定按新类型计算)
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT && aPlant->mPlantCol >= 0 && aPlant->mPlantCol <= 3)
		{
			if (aOldType == SEED_PEASHOOTER || aOldType == SEED_CACTUS)
				aNewType = SEED_CABBAGEPULT;
			else if (aOldType == SEED_SNOWPEA || aOldType == SEED_REPEATER)
				aNewType = Rand(100) < 20 ? SEED_MELONPULT : SEED_CABBAGEPULT;   // 屋顶夜西瓜概率: 50% -> 20%
			else if (aOldType == SEED_GATLINGPEA)
				aNewType = SEED_WINTERMELON;
			else if (aOldType == SEED_THREEPEATER)
				aNewType = SEED_GLOOMSHROOM;
			else if (aOldType == SEED_STARFRUIT)
				aNewType = SEED_CABBAGEPULT;
			else if (aOldType == SEED_PUFFSHROOM)
				aNewType = SEED_FUMESHROOM;
			// 裂荚射手保持不变
		}

		if ((mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES) && mSurvivalStage >= 10)
		{
			if (aOldType == SEED_KERNELPULT && Rand(100) < (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ? 10 : 50))
				aNewType = SEED_MELONPULT;   // 屋顶夜西瓜概率: 25% -> 10%, 其它模式不变
			else if (aOldType == SEED_WALLNUT && Rand(100) < 50)
				aNewType = SEED_TALLNUT;
		}
		if ((mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES) && mSurvivalStage >= 20)
		{
			if (aNewType == SEED_MELONPULT &&
				Rand(100) < (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ? 10 : 20))
				aNewType = SEED_WINTERMELON;   // 屋顶夜后期西瓜升级冰瓜概率也减半
			else if (aOldType == SEED_SPIKEWEED && Rand(100) < (mSurvivalStage >= 29 ? 50 : 25))   // 第30关起 25% -> 50%
				aNewType = SEED_SPIKEROCK;
		}

		// 2026-12-08: 保护伞换魅惑菇 50% 改为所有关卡生效
		if (aOldType == SEED_UMBRELLA && Rand(100) < 50)
			aNewType = SEED_HYPNOSHROOM;

		if (aOldType == SEED_MAGNETSHROOM && Rand(100) < 50)
			aNewType = SEED_HYPNOSHROOM;

		if (!theSpecialFormation && theFormationType == 5 && aOldType == SEED_CHOMPER && Rand(100) < 30)
			aNewType = SEED_HYPNOSHROOM;

		// 2026-12-10: 爆炸主题(特殊阵型 1 = 土豆雷 x9 + 大嘴花 x8)里, 大嘴花有 1/3 概率替换成魅惑菇.
		// 只对 5 个增强类模式(增强 91 / 困难 90 / 泳池黑夜 92 / 黑夜屋顶 93 / 植物僵尸 94)生效,
		// 且必须是"爆炸主题"(特殊阵型); 其它主题(含综合阵里的大嘴花)和其它模式完全不变.
		// 概率是独立的一次 Rand(3) == 0, 与前面泳池黑夜水路大嘴花 1/2 替换互不叠加(那一步已改掉的这里跳过).
		if (theSpecialFormation && theFormationType == 1 &&
			(mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED ||
				mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
				mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
				mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
				mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES) &&
			aOldType == SEED_CHOMPER && aNewType == aOldType && Rand(3) == 0)
		{
			aNewType = SEED_HYPNOSHROOM;
		}

		aPlants[aPlantCount] = aPlant;
		aOldTypes[aPlantCount] = aOldType;
		aNewTypes[aPlantCount] = aNewType;
		aCols[aPlantCount] = aPlant->mPlantCol;
		aRows[aPlantCount] = aPlant->mRow;
		aPlantCount++;
	}
	for (int i = 0; i < aPlantCount; i++)
	{
		if (aNewTypes[i] == aPlants[i]->mSeedType)
			continue;
		int aCol = aCols[i];
		int aRow = aRows[i];
		aPlants[i]->RemoveEffects();
		aPlants[i]->PlantInitialize(aCol, aRow, aNewTypes[i], SEED_NONE);
		IZombieSetupPlant(aPlants[i]);
		// 2026-12-08: 缠绕水草不铺睡莲 — 若替换后脚下有睡莲, 一并移除
		if (aNewTypes[i] == SEED_TANGLEKELP &&
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
			mBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_POOL)
		{
			Plant* aLilypad = mBoard->GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
			if (aLilypad != nullptr && aLilypad->mSeedType == SEED_LILYPAD)
			{
				aLilypad->RemoveEffects();
				aLilypad->Die();
			}
		}
	}

	int aTorchRows[MAX_GRID_SIZE_Y] = {};
	if (theSpecialFormation && theFormationType == 0)
	{
		for (int i = 0; i < aPlantCount; i++)
		{
			if (aOldTypes[i] == SEED_TORCHWOOD)
				aTorchRows[aRows[i]]++;
		}
	}
	for (int i = 0; i < aPlantCount; i++)
	{
		// 黑夜屋顶输出主题不生成火炬(屋顶夜的火炬规则由前面的替换负责)
		bool aReplaceWithTorchwood = theSpecialFormation && theFormationType == 0 && aCols[i] >= 3 && aCols[i] <= 4 && aTorchRows[aRows[i]] == 0 && Rand(100) < 25 &&
			mApp->mGameMode != GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT;
		if (aOldTypes[i] != SEED_TORCHWOOD && !aReplaceWithTorchwood)
			continue;
		Plant* aTorch = aPlants[i];
		int aTorchScore = 0;
		Plant* aOtherPlant = nullptr;
		while (mBoard->IteratePlants(aOtherPlant))
		{
			if (aOtherPlant->mRow != aTorch->mRow &&
					!(aOtherPlant->mSeedType == SEED_THREEPEATER &&
					(aOtherPlant->mRow == aTorch->mRow - 1 || aOtherPlant->mRow == aTorch->mRow + 1) &&
					aOtherPlant->mPlantCol <= aTorch->mPlantCol))
				continue;
			if (aOtherPlant->mRow != aTorch->mRow)
			{
				aTorchScore++;
				continue;
			}
			if (aOtherPlant->mSeedType == SEED_SNOWPEA)
			{
				aTorchScore -= 2;
				continue;
			}
			if (aOtherPlant->mPlantCol >= aTorch->mPlantCol)
				continue;
			switch (aOtherPlant->mSeedType)
			{
			case SEED_PEASHOOTER:
			case SEED_SPLITPEA:
			case SEED_THREEPEATER: aTorchScore += 1; break;
			case SEED_REPEATER: aTorchScore += 2; break;
			case SEED_GATLINGPEA: aTorchScore += 4; break;
			}
		}
		if (aOldTypes[i] != SEED_TORCHWOOD)
		{
			if (aTorchScore > 0)
			{
				aTorch->RemoveEffects();
				aTorch->PlantInitialize(aCols[i], aRows[i], SEED_TORCHWOOD, SEED_NONE);
				IZombieSetupPlant(aTorch);
				aTorchRows[aRows[i]]++;
			}
			continue;
		}
		if (aTorchScore > 0)
			continue;

		SeedType aCandidates[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
		int aCandidateCount = 0;
		for (int j = 0; j < aPlantCount; j++)
		{
			if (!IZombieIsOutputPlant(aOldTypes[j]))
				continue;
			// 泳池黑夜: 无效火炬落在泳池格时, 不能被替换成土豆地雷(它只能种在陆地行)
			if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
				aOldTypes[j] == SEED_POTATOMINE &&
				mBoard->mPlantRow[aRows[i]] == PlantRowType::PLANTROW_POOL)
				continue;
			bool aAlreadyListed = false;
			for (int k = 0; k < aCandidateCount; k++)
				aAlreadyListed |= aCandidates[k] == aOldTypes[j];
			if (!aAlreadyListed)
				aCandidates[aCandidateCount++] = aOldTypes[j];
		}
		if (aCandidateCount > 0)
		{
			SeedType aNewType = aCandidates[Rand(aCandidateCount)];
			aTorch->RemoveEffects();
			aTorch->PlantInitialize(aTorch->mPlantCol, aTorch->mRow, aNewType, SEED_NONE);
			IZombieSetupPlant(aTorch);
		}
	}

	int aPumpkinMax = mSurvivalStage >= 19 ? 3 : 2;
	int aPumpkinChance = mSurvivalStage >= 19 ? 7 : 5;
	// 2026-12-08: 第20关起所有阵型都可出南瓜头(7%, 最多3个); 之前仍是非特殊阵型 5% / 最多2个
	if ((mSurvivalStage >= 19) || (!theSpecialFormation && mSurvivalStage >= 10))
	{
		int aPumpkinCount = 0;
		for (int i = 0; i < aPlantCount && aPumpkinCount < aPumpkinMax; i++)
		{
			Plant* aBasePlant = mBoard->GetTopPlantAt(aCols[i], aRows[i], PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
			// 一次性植物(土豆雷/猫尾草等)和地刺/地刺王不能套南瓜头
			if (aBasePlant != nullptr && IZombieIsOutputPlant(aBasePlant->mSeedType) &&
				!IZombieCantHavePumpkin(aBasePlant->mSeedType) && Rand(100) < aPumpkinChance)
			{
				IZombieSetupPlant(mBoard->NewPlant(aCols[i], aRows[i], SEED_PUMPKINSHELL));
				aPumpkinCount++;
			}
		}
	}

	bool aOccupied[MAX_GRID_SIZE_X][MAX_GRID_SIZE_Y] = {};
	int aMoveRows = mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ? 6 : 5;
	aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		// 南瓜头和睡莲都不是主体植物, 不能算占格(睡莲在泳池格与主体植物共格是正常的)
		if (aPlant->mSeedType == SEED_PUMPKINSHELL || aPlant->mSeedType == SEED_LILYPAD ||
			aPlant->mPlantCol < 0 || aPlant->mPlantCol >= MAX_GRID_SIZE_X || aPlant->mRow < 0 || aPlant->mRow >= MAX_GRID_SIZE_Y)
			continue;
		if (aOccupied[aPlant->mPlantCol][aPlant->mRow])
		{
			bool aMoved = false;
			for (int aRow = 0; aRow < aMoveRows && !aMoved; aRow++)
			{
				for (int aCol = 0; aCol < 5; aCol++)
				{
					if (aOccupied[aCol][aRow] || mBoard->IsIceAt(aCol, aRow) ||
						mBoard->GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) != nullptr)
						continue;
					// 泳池黑夜: 被重定位的土豆地雷/地刺只能落在陆地行; 猫尾草只能落在水路行
					if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
					{
						if ((aPlant->mSeedType == SEED_POTATOMINE || aPlant->mSeedType == SEED_SPIKEWEED) &&
							mBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_POOL)
							continue;
						if (aPlant->mSeedType == SEED_CATTAIL && mBoard->mPlantRow[aRow] != PlantRowType::PLANTROW_POOL)
							continue;
					}
					aPlant->mPlantCol = aCol;
					aPlant->mRow = aRow;
					aPlant->mStartRow = aRow;
					aPlant->mX = mBoard->GridToPixelX(aCol, aRow);
					aPlant->mY = mBoard->GridToPixelY(aCol, aRow);
					aPlant->mRenderOrder = aPlant->CalcRenderOrder();
					aPlant->UpdateReanim();
					aOccupied[aCol][aRow] = true;
					aMoved = true;
					break;
				}
			}
			if (!aMoved)
			{
				aPlant->Die();
				mBoard->mPlants.DataArrayFree(aPlant);
			}
		}
		else
			aOccupied[aPlant->mPlantCol][aPlant->mRow] = true;
	}

	// 泳池黑夜: 兜底保证没有陆地格上的猫尾草(优先挪到空的水路格, 挪不动就换成玉米投手).
	// 向日葵数量不在这里处理: 已由 IZombieInitLevel() 按"原版生成数量"直接定好(见那里池夜的分支).
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
	{
		Plant* aPoolFixPlant = nullptr;
		while (mBoard->IteratePlants(aPoolFixPlant))
		{
			if (aPoolFixPlant->mSeedType != SEED_CATTAIL)
				continue;
			if (aPoolFixPlant->mRow >= 0 && aPoolFixPlant->mRow < MAX_GRID_SIZE_Y &&
				mBoard->mPlantRow[aPoolFixPlant->mRow] == PlantRowType::PLANTROW_POOL)
				continue;

			bool aRelocated = false;
			for (int aRow = 0; aRow < aMoveRows && !aRelocated; aRow++)
			{
				if (mBoard->mPlantRow[aRow] != PlantRowType::PLANTROW_POOL)
					continue;
				for (int aCol = 0; aCol < 5 && !aRelocated; aCol++)
				{
					if (mBoard->IsIceAt(aCol, aRow) ||
						mBoard->GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) != nullptr)
						continue;
					aPoolFixPlant->mPlantCol = aCol;
					aPoolFixPlant->mRow = aRow;
					aPoolFixPlant->mStartRow = aRow;
					aPoolFixPlant->mX = mBoard->GridToPixelX(aCol, aRow);
					aPoolFixPlant->mY = mBoard->GridToPixelY(aCol, aRow);
					aPoolFixPlant->mRenderOrder = aPoolFixPlant->CalcRenderOrder();
					aPoolFixPlant->UpdateReanim();
					aRelocated = true;
				}
			}
			if (!aRelocated)
			{
				// 没有空的水路格: 改成玉米投手(陆地上也能用的投手)
				aPoolFixPlant->RemoveEffects();
				aPoolFixPlant->PlantInitialize(aPoolFixPlant->mPlantCol, aPoolFixPlant->mRow, SEED_KERNELPULT, SEED_NONE);
				IZombieSetupPlant(aPoolFixPlant);
			}
		}

	}

	// 黑夜屋顶: 最后兜底一次(火炬无效替换等后续规则可能又改出射手), 保证左侧四列只剩投手/蘑菇,
	// 整关不允许出现地刺/地刺王. 向日葵数量不在这里处理(已由 IZombieInitLevel() 按原版生成数量定好).
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT)
	{
		Plant* aFixPlant = nullptr;
		while (mBoard->IteratePlants(aFixPlant))
		{
			SeedType aFixType = aFixPlant->mSeedType;
			SeedType aFixNew = SEED_NONE;
			if (aFixType == SEED_SPIKEWEED || aFixType == SEED_SPIKEROCK)
			{
				// 屋顶不许地刺/地刺王: 统一换成卷心菜投手
				aFixNew = SEED_CABBAGEPULT;
			}
			else if (aFixPlant->mPlantCol >= 0 && aFixPlant->mPlantCol <= 3)
			{
				if (aFixType == SEED_PEASHOOTER || aFixType == SEED_CACTUS)
					aFixNew = SEED_CABBAGEPULT;
				else if (aFixType == SEED_SNOWPEA || aFixType == SEED_REPEATER)
					aFixNew = Rand(100) < 20 ? SEED_MELONPULT : SEED_CABBAGEPULT;   // 与前面的屋顶夜 20% 规则一致
				else if (aFixType == SEED_GATLINGPEA)
					aFixNew = SEED_WINTERMELON;
				else if (aFixType == SEED_THREEPEATER)
					aFixNew = SEED_GLOOMSHROOM;
				else if (aFixType == SEED_STARFRUIT)
					aFixNew = SEED_CABBAGEPULT;
				else if (aFixType == SEED_PUFFSHROOM)
					aFixNew = SEED_FUMESHROOM;
			}
			if (aFixNew == SEED_NONE)
				continue;
			aFixPlant->RemoveEffects();
			aFixPlant->PlantInitialize(aFixPlant->mPlantCol, aFixPlant->mRow, aFixNew, SEED_NONE);
			IZombieSetupPlant(aFixPlant);
		}
	}
}

// 僵尸公敌通关需要吃掉的脑子数量: 泳池黑夜有 6 行可玩所以是 6 个, 其它 IZE 仍为 5 个
int Challenge::IZombieGetWinningScore(GameMode theGameMode)
{
	return theGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ? I_ZOMBIE_POOL_NIGHT_WINNING_SCORE : I_ZOMBIE_WINNING_SCORE;
}

//0x42A890
// IZE 阵型主题(0输出 1爆炸 2倾斜 3穿透 4回复 5综合 6控制 7即死)的出现记录:
// 越久没出现过的主题权重越高(下一关更容易出现);
// 同一个主题不允许连续出现三把(综合主题 5、控制主题 6 除外).
static int sIZThemeLastSeen[8] = { -999, -999, -999, -999, -999, -999, -999, -999 };
static int sIZThemeRecent[2] = { -1, -1 };
static int sIZThemeRound = 0;

static int IZombiePickThemeId(bool theSpecialGroup, bool theExcludeTilt, bool theExcludeRecovery = false)
{
    int aCandidates[8];
    int aWeights[8];
    int aCount = 0;
    for (int aTheme = 0; aTheme < 8; aTheme++)
    {
        bool aInGroup = theSpecialGroup ? (aTheme <= 4) : (aTheme >= 5);
        if (!aInGroup)
            continue;

        // 黑夜屋顶不参与"倾斜"阵型/主题(2)
        if (theExcludeTilt && aTheme == 2)
            continue;

        // 2026-12-08 用户要求: 回复主题(4)概率减半, 调用方用独立 10% 概率决定是否出回复, 其余情况从该池里排除 4
        if (theExcludeRecovery && aTheme == 4)
            continue;

        // 连续两把都是这个主题时, 下一把不再选它(综合/控制除外)
        if (aTheme != 5 && aTheme != 6 && sIZThemeRecent[0] == aTheme && sIZThemeRecent[1] == aTheme)
            continue;

        int aGap = sIZThemeRound - sIZThemeLastSeen[aTheme];
        aCandidates[aCount] = aTheme;
        aWeights[aCount] = ClampInt(aGap, 1, 24);   // 越久没出现, 权重越大
        aCount++;
    }

    if (aCount == 0)
    {
        if (theSpecialGroup)
        {
            if (theExcludeTilt)
            {
                // 只在 0/1/3/4 里挑
                int aFallback = RandRangeInt(0, 3);
                if (aFallback >= 2)
                    aFallback++;
                if (theExcludeRecovery && aFallback == 4)
                    aFallback = 0;
                return aFallback;
            }
            int aFallback = RandRangeInt(0, 4);
            if (theExcludeRecovery && aFallback == 4)
                aFallback = RandRangeInt(0, 3);
            return aFallback;
        }
        return RandRangeInt(5, 7);
    }

    int aTotalWeight = 0;
    for (int i = 0; i < aCount; i++)
        aTotalWeight += aWeights[i];
    int aPick = Rand(aTotalWeight);
    for (int i = 0; i < aCount; i++)
    {
        aPick -= aWeights[i];
        if (aPick < 0)
            return aCandidates[i];
    }
    return aCandidates[0];
}

static void IZombieRecordTheme(int theTheme)
{
    if (theTheme < 0 || theTheme >= 8)
        return;
    sIZThemeLastSeen[theTheme] = sIZThemeRound;
    sIZThemeRecent[1] = sIZThemeRecent[0];
    sIZThemeRecent[0] = theTheme;
    sIZThemeRound++;
}

void Challenge::IZombieInitLevel()
{
	mChallengeScore = 0;
	int aWinningScore = IZombieGetWinningScore(mApp->mGameMode);
	for (int aRow = 0; aRow < aWinningScore; aRow++)
	{
		GridItem* aBrain = mBoard->mGridItems.DataArrayAlloc();
		aBrain->mGridItemType = GRIDITEM_IZOMBIE_BRAIN;
		aBrain->mGridX = 0;
		aBrain->mGridY = aRow;
		aBrain->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PLANT, aRow, 0);
		aBrain->mGridItemCounter = 70;
		aBrain->mPosX = mBoard->GridToPixelX(0, aRow) - 40;
		aBrain->mPosY = mBoard->GridToPixelY(0, aRow) + 40;
	}

	switch (mApp->mGameMode)
	{
	case GAMEMODE_PUZZLE_I_ZOMBIE_1:
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 3);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 7, -1);
		IZombiePlacePlants(SEED_SQUASH, 3, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 6, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 2, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_2:
		IZombiePlacePlantInSquare(SEED_SPIKEWEED, 3, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 3);
		IZombiePlacePlants(SEED_SPIKEWEED, 1, 0);
		IZombiePlacePlants(SEED_PEASHOOTER, 1, 0);
		IZombiePlacePlants(SEED_SNOWPEA, 2, 3);
		IZombiePlacePlants(SEED_SUNFLOWER, 1, 3);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 4, -1);
		IZombiePlacePlants(SEED_SPIKEWEED, 2, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 2, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 4, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_3:
		IZombiePlacePlantInSquare(SEED_POTATOMINE, 3, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlantInSquare(SEED_POTATOMINE, 2, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 4);
		IZombiePlacePlantInSquare(SEED_TORCHWOOD, 3, 3);
		IZombiePlacePlants(SEED_TORCHWOOD, 2, -1);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 5, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 7, -1);
		IZombiePlacePlants(SEED_SPLITPEA, 1, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_4:
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 1);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 2);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 3);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 4);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 4);
		IZombiePlacePlants(SEED_PEASHOOTER, 1, 0);
		IZombiePlacePlants(SEED_SNOWPEA, 1, 1);
		IZombiePlacePlants(SEED_FUMESHROOM, 2, 2);
		IZombiePlacePlants(SEED_SNOWPEA, 1, 3);
		IZombiePlacePlants(SEED_PEASHOOTER, 1, 4);
		IZombiePlacePlants(SEED_PEASHOOTER, 2, -1);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 4, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_5:
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 3);
		IZombiePlacePlants(SEED_CACTUS, 1, 1);
		IZombiePlacePlants(SEED_CACTUS, 1, 4);
		IZombiePlacePlants(SEED_MAGNETSHROOM, 1, -1);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 5, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 8, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 2, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_6:
		IZombiePlacePlantInSquare(SEED_GARLIC, 4, 1);
		IZombiePlacePlantInSquare(SEED_GARLIC, 4, 3);
		IZombiePlacePlants(SEED_SUNFLOWER, 3, 1);
		IZombiePlacePlants(SEED_SUNFLOWER, 3, 3);
		IZombiePlacePlants(SEED_TORCHWOOD, 2, -1);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 2, -1);
		IZombiePlacePlants(SEED_SPIKEWEED, 3, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 1, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 5, -1);
		IZombiePlacePlants(SEED_SQUASH, 2, -1);
		IZombiePlacePlants(SEED_KERNELPULT, 2, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_7:
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 4, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 4, 4);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 6, -1);
		IZombiePlacePlants(SEED_POTATOMINE, 9, -1);
		IZombiePlacePlants(SEED_CHOMPER, 8, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_8:
		IZombiePlacePlants(SEED_WALLNUT, 3, -1);
		IZombiePlacePlants(SEED_MAGNETSHROOM, 2, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 8, -1);
		IZombiePlacePlants(SEED_SQUASH, 2, -1);
		IZombiePlacePlants(SEED_POTATOMINE, 2, -1);
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 8, -1);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_9:
		IZombiePlacePlantInSquare(SEED_TALLNUT, 5, 1);
		IZombiePlacePlantInSquare(SEED_TORCHWOOD, 5, 3);
		IZombiePlacePlants(SEED_POTATOMINE, 4, 0);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 1);
		IZombiePlacePlants(SEED_THREEPEATER, 1, 1);
		IZombiePlacePlants(SEED_SNOWPEA, 1, 1);
		IZombiePlacePlants(SEED_SPLITPEA, 1, 1);
		IZombiePlacePlants(SEED_CHOMPER, 3, 2);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 2);
		IZombiePlacePlants(SEED_SQUASH, 1, 2);
		IZombiePlacePlants(SEED_PEASHOOTER, 3, 3);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 3);
		IZombiePlacePlants(SEED_SUNFLOWER, 1, 4);
		IZombiePlacePlants(SEED_FUMESHROOM, 1, 4);
		IZombiePlacePlants(SEED_SCAREDYSHROOM, 1, 4);
		IZombiePlacePlants(SEED_STARFRUIT, 1, 4);
		IZombiePlacePlants(SEED_SPLITPEA, 1, 4);
		IZombiePlacePlants(SEED_MAGNETSHROOM, 1, 4);
		break;
	case GAMEMODE_PUZZLE_I_ZOMBIE_FULL_FLOWERS:
	// 2026-12-11 坟墓模式: 植物生成与「原版满花」完全一致(不强化、特殊阵型概率 1/5、主题均匀随机),
	// 之后再按关卡把 1~3 列的非向日葵植物随机替换成墓碑.
	case GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE:
	case GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED:
	case GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED:
	case GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT:
	case GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT:
	// 2026-12-10: 植物僵尸模式完全复用黑夜加强版(91)的植物生成/强化规则, 不再单独生成.
	case GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES:
	case GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS:
	{
		if (mSurvivalStage == 10) // @Patoke: add achievement
			ReportAchievement::GiveAchievement(mApp, AchievementId::BetterOffDead, true);

		int aForcedFormation = gIZombieNextFormation;
		gIZombieNextFormation = -1;
		int aFormationHit = aForcedFormation >= 0 ? 0 : RandRangeInt(0, 4);   // 仅非增强类模式用于判断特殊阵型

		int aPuffshroomCount = RandRangeInt(ClampInt(2 + mSurvivalStage / 3, 2, 4), ClampInt(3 + mSurvivalStage / 2, 2, 6));
		if (mSurvivalStage == 0)
		{
			aPuffshroomCount = 0;
		}
		else if (mSurvivalStage == 1)
		{
			aPuffshroomCount = 1;
		}
		else if (mSurvivalStage >= 10)
		{
			aPuffshroomCount = RandRangeInt(ClampInt(2 + mSurvivalStage / 3, 2, 5), ClampInt(3 + mSurvivalStage / 2, 2, 7));
		}
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_FULL_FLOWERS || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
			aPuffshroomCount = min(aPuffshroomCount, 5);
		int aVanillaSunflower = 8 - aPuffshroomCount;
		int aSunflowerCount = aVanillaSunflower;
		// 泳池黑夜 / 黑夜屋顶: 先按原版公式取"向日葵 = 8 - 小喷菇"(小喷菇按关卡公式随机);
		// 原版值 >= 4 就完全保持原版; 只有原版值 < 4 时才改成 50% 4 朵 / 50% 5 朵,
		// 小喷菇相应变成 4 或 3, 保持"向日葵 + 小喷菇 = 8"与原版总量一致.
		// 黑夜关(增强/困难)不在此列, 保持原有设定(小喷菇最多 5).
		if ((mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT) && aVanillaSunflower < 4)
		{
			aSunflowerCount = 4 + (Rand(100) < 50 ? 1 : 0);
			aPuffshroomCount = 8 - aSunflowerCount;
		}
		// 自定义关卡第11关起 2/3 4朵、1/3 3朵向日葵; 第20关起固定 3 朵
		// 小喷菇数量相应 = 8 - 向日葵, 保持原版「向日葵 + 小喷菇 = 8」总量不变; 回复主题仍额外 +5 朵
		if (mApp->IsCustomIZombieLevel() && mSurvivalStage >= 19)
		{
			aSunflowerCount = 3;
			aPuffshroomCount = 8 - aSunflowerCount;
		}
		else if (mApp->IsCustomIZombieLevel() && mSurvivalStage >= 10)
		{
			aSunflowerCount = Rand(3) < 2 ? 4 : 3;
			aPuffshroomCount = 8 - aSunflowerCount;
		}
		// 2026-12-12 用户要求: 泳池黑夜模式的向日葵数量平均 +1/5 (即期望值 = 原规则 ×1.2), 其它模式不变.
		// 基准增量 q = n/5 必得, 余数 r = n%5 再以 r/5 的概率 +1, 长期平均正好是 n × 1.2;
		// 小喷菇按「向日葵 + 小喷菇 = 8」联动减少(下限 0), 回复主题额外 +5 朵的逻辑不受影响.
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
		{
			const int aSunflowerExtraBase = aSunflowerCount / 5;
			const int aSunflowerExtraRemainder = aSunflowerCount % 5;
			aSunflowerCount += aSunflowerExtraBase;
			if (Rand(5) < aSunflowerExtraRemainder)
				aSunflowerCount++;
			aPuffshroomCount = max(0, 8 - aSunflowerCount);
		}
		IZombiePlacePlantsEvenly(SEED_SUNFLOWER, aSunflowerCount, -1);
		IZombiePlacePlants(SEED_PUFFSHROOM, aPuffshroomCount, -1);

		// 增强 / 困难 / 泳池黑夜 / 黑夜屋顶 / 植物僵尸: 特殊阵型概率 40%, 且主题按"越久没出现越容易"加权、禁止连续三把同一主题;
		// 原版 IZE 无尽和满花保持原版: 特殊阵型 1/5、主题均匀随机, 不做记录、不加权.
		bool aUseThemeWeights = mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES;

		// 增强 / 困难 / 泳池黑夜 / 植物僵尸: 特殊阵型概率提高到 40%(其它模式维持原版 1/5)
		bool aSpecialFormation;
		if (aForcedFormation >= 0)
		{
			aSpecialFormation = aForcedFormation <= 4;
		}
		else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES)
		{
			aSpecialFormation = Rand(100) < 40 && mSurvivalStage >= 1;
		}
		else
		{
			aSpecialFormation = aFormationHit == 0 && mSurvivalStage >= 1;
		}
		int aFormationType = -1;
		int aThemeId = -1;
		if (aSpecialFormation)
		{
			// 2026-12-08 用户要求: 回复阵(4)概率降低到原来的一半.
			// 原来特殊阵型里 回复约占 1/5(加权后实测 ~20%), 现在独立 10% 出回复, 其余 90% 在 0/1/2/3 里选.
			if (aForcedFormation >= 0)
				aFormationType = aForcedFormation;
			else if (!mApp->IsCustomIZombieLevel())
				aFormationType = RandRangeInt(0, 4);
			else if (Rand(100) < 10)
				aFormationType = 4;
			else if (aUseThemeWeights)
				aFormationType = IZombiePickThemeId(true, mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT, true);
			else
				aFormationType = RandRangeInt(0, 3);
			aThemeId = aFormationType;
			// 黑夜屋顶: 不参与"倾斜"阵型(修改器强制指定时改成爆炸阵)
			if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT && aFormationType == 2)
			{
				aFormationType = 1;
				aThemeId = 1;
			}
			switch (aFormationType)
			{
			case 0:  // 输出阵
				IZombiePlacePlants(SEED_SNOWPEA, 9, -1);
				IZombiePlacePlants(SEED_SPLITPEA, 4, -1);
				IZombiePlacePlants(SEED_REPEATER, 4, -1);
				break;
			case 1:  // 爆炸阵
				IZombiePlacePlants(SEED_POTATOMINE, 9, -1);
				IZombiePlacePlants(SEED_CHOMPER, 8, -1);
				break;
			case 2:  // 倾斜阵
				IZombiePlacePlants(SEED_SPIKEWEED, 9, -1);
				IZombiePlacePlants(SEED_STARFRUIT, 8, -1);
				break;
			case 3:  // 穿刺阵
				IZombiePlacePlants(SEED_FUMESHROOM, 9, -1);
				IZombiePlacePlants(SEED_MAGNETSHROOM, 8, -1);
				break;
			default:  // 回复阵
				IZombiePlacePlants(SEED_SCAREDYSHROOM, 12, -1);
				IZombiePlacePlantsEvenly(SEED_SUNFLOWER, 5, -1);
			}
		}
		else
		{
			if (aForcedFormation >= 5)
			{
				aFormationType = aForcedFormation == 5 ? 0 : aForcedFormation == 6 ? 3 : 5;
				aThemeId = aForcedFormation;
			}
			else if (aUseThemeWeights)
			{
				// 非特殊阵型: 按主题权重抽 综合(5)/控制(6)/即死(7) 之一, 再映射到内部阵型类型
				aThemeId = IZombiePickThemeId(false, false);
				if (aThemeId == 5)
					aFormationType = RandRangeInt(0, 2);
				else if (aThemeId == 6)
					aFormationType = RandRangeInt(3, 4);
				else
					aFormationType = 5;
			}
			else
			{
				// 原版 / 满花: 维持原版均匀随机(不记录主题, 不影响加权模式的历史)
				aFormationType = RandRangeInt(0, 5);
			}
			switch (aFormationType)
			{
			case 0:
			case 1:
			case 2:  // 综合阵
				IZombiePlacePlants(SEED_WALLNUT, 1, -1);
				IZombiePlacePlants(SEED_TORCHWOOD, 1, -1);
				IZombiePlacePlants(SEED_POTATOMINE, 1, -1);
				IZombiePlacePlants(SEED_CHOMPER, 2, -1);
				IZombiePlacePlants(SEED_PEASHOOTER, 1, -1);
				IZombiePlacePlants(SEED_SPLITPEA, 1, -1);
				IZombiePlacePlants(SEED_KERNELPULT, 1, -1);
				IZombiePlacePlants(SEED_THREEPEATER, 1, -1);
				IZombiePlacePlants(SEED_SNOWPEA, 1, -1);
				IZombiePlacePlants(SEED_SQUASH, 1, -1);
				IZombiePlacePlants(SEED_FUMESHROOM, 1, -1);
				IZombiePlacePlants(SEED_UMBRELLA, 1, -1);
				IZombiePlacePlants(SEED_STARFRUIT, 1, -1);
				IZombiePlacePlants(SEED_MAGNETSHROOM, 1, -1);
				IZombiePlacePlants(SEED_SPIKEWEED, 2, -1);
				break;
			case 3:
			case 4:  // 控制阵
				IZombiePlacePlants(SEED_TORCHWOOD, 1, -1);
				IZombiePlacePlants(SEED_SPLITPEA, 3, -1);
				IZombiePlacePlants(SEED_REPEATER, 1, -1);
				IZombiePlacePlants(SEED_KERNELPULT, 3, -1);
				IZombiePlacePlants(SEED_THREEPEATER, 1, -1);
				IZombiePlacePlants(SEED_SNOWPEA, 3, -1);
				IZombiePlacePlants(SEED_UMBRELLA, 1, -1);
				IZombiePlacePlants(SEED_MAGNETSHROOM, 1, -1);
				IZombiePlacePlants(SEED_SPIKEWEED, 3, -1);
				break;
			default:  // 即死阵
				IZombiePlacePlants(SEED_POTATOMINE, 4, -1);
				IZombiePlacePlants(SEED_CHOMPER, 3, -1);
				IZombiePlacePlants(SEED_SQUASH, 3, -1);
				IZombiePlacePlants(SEED_FUMESHROOM, 4, -1);
				IZombiePlacePlants(SEED_SPIKEWEED, 3, -1);
				break;
			}
		}
		if (aUseThemeWeights)
			IZombieRecordTheme(aThemeId);

		// 泳池黑夜: 标准 25 株之后按原有比例补足 6 行 x 5 列 = 30 株主体
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
			IZombiePlaceExtraPlants(30);
		// 黑夜屋顶: 5 行 x 6 列 = 30 格, 保证每格都有主体植物
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT)
			IZombiePlaceExtraPlants(30);
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_STRENGTHENED || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENHANCED ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT ||
			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES)
			IZombieStrengthenPlants(aSpecialFormation, aFormationType);
		// 黑夜屋顶: 每格再铺一个花盆(屋顶植物必须种在花盆上), 空着的格子补一棵基础植物
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ROOF_NIGHT)
		{
			for (int aRow = 0; aRow < 5; aRow++)
			{
				for (int aCol = 0; aCol < 6; aCol++)
				{
					if (mBoard->GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) == nullptr)
						IZombiePlacePlantInSquare(aCol <= 3 ? SEED_CABBAGEPULT : SEED_PEASHOOTER, aCol, aRow);
					if (mBoard->GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT) == nullptr)
						IZombieSetupPlant(mBoard->NewPlant(aCol, aRow, SEED_FLOWERPOT));
				}
			}
		}

		// 泳池黑夜: 50% 概率把一个陆地格子上已有的主体植物原地换成大蒜
		// (每关最多 1 个; 主体数量不变; 不套南瓜头; 放在所有布阵/替换规则之后, 不会再被改掉)
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && Rand(100) < 33)   // 2026-12-08: 大蒜概率 50% -> 1/3
		{
			bool aPumpkinAt[MAX_GRID_SIZE_X][MAX_GRID_SIZE_Y] = {};
			Plant* aPumpkinScan = nullptr;
			while (mBoard->IteratePlants(aPumpkinScan))
			{
				if (aPumpkinScan->mSeedType == SEED_PUMPKINSHELL && aPumpkinScan->mPlantCol >= 0 &&
					aPumpkinScan->mPlantCol < MAX_GRID_SIZE_X && aPumpkinScan->mRow >= 0 && aPumpkinScan->mRow < MAX_GRID_SIZE_Y)
					aPumpkinAt[aPumpkinScan->mPlantCol][aPumpkinScan->mRow] = true;
			}

			Plant* aGarlicCandidates[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
			int aGarlicCandidateCount = 0;
			Plant* aGarlicPlant = nullptr;
			while (mBoard->IteratePlants(aGarlicPlant))
			{
				if (aGarlicPlant->mPlantCol < 0 || aGarlicPlant->mRow < 0 || aGarlicPlant->mRow >= MAX_GRID_SIZE_Y)
					continue;
				if (mBoard->mPlantRow[aGarlicPlant->mRow] == PlantRowType::PLANTROW_POOL)
					continue;
				if (aGarlicPlant->mSeedType == SEED_GARLIC || aGarlicPlant->mSeedType == SEED_PUMPKINSHELL ||
					aGarlicPlant->mSeedType == SEED_LILYPAD || aGarlicPlant->mSeedType == SEED_FLOWERPOT ||
					aGarlicPlant->mSeedType == SEED_SUNFLOWER)   // 2026-12-08: 大蒜不替换向日葵(保证向日葵数量规则)
					continue;
				// 已经套着南瓜头的格子不选, 保证大蒜身上没有南瓜头
				if (aPumpkinAt[aGarlicPlant->mPlantCol][aGarlicPlant->mRow])
					continue;
				aGarlicCandidates[aGarlicCandidateCount++] = aGarlicPlant;
			}

			if (aGarlicCandidateCount > 0)
			{
				Plant* aGarlicTarget = aGarlicCandidates[Rand(aGarlicCandidateCount)];
				aGarlicTarget->RemoveEffects();
				aGarlicTarget->PlantInitialize(aGarlicTarget->mPlantCol, aGarlicTarget->mRow, SEED_GARLIC, SEED_NONE);
				IZombieSetupPlant(aGarlicTarget);
			}
		}

		break;
	}
	default:
		TOD_ASSERT();
	}

	// 2026-12-11 坟墓模式: 植物布好之后, 按关卡在 1~3 列随机替换非向日葵植物, 生成 1~3 个魅惑僵尸坟墓.
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
	{
		IZombiePlaceGraveStones();
	}

	// 2026-12-10 用户要求: 植物僵尸模式(94)场上所有磁力菇/吸金磁替换为魅惑菇.
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES)
	{
		Plant* aMagnetPlant = nullptr;
		while (mBoard->IteratePlants(aMagnetPlant))
		{
			if (aMagnetPlant->mDead ||
				(aMagnetPlant->mSeedType != SEED_MAGNETSHROOM && aMagnetPlant->mSeedType != SEED_GOLD_MAGNET))
				continue;
			aMagnetPlant->RemoveEffects();
			aMagnetPlant->PlantInitialize(aMagnetPlant->mPlantCol, aMagnetPlant->mRow, SEED_HYPNOSHROOM, SEED_NONE);
			IZombieSetupPlant(aMagnetPlant);
		}
	}

	mBoard->mBonusLawnMowersRemaining = 0;
}

// 2026-12-11 坟墓模式: 每个墓碑生成魅惑僵尸的间隔(帧, 100 帧/秒): 10~15 秒.
// 2026-12-12 用户要求: 改成 15~20 秒.
static const int I_ZOMBIE_GRAVE_SPAWN_MIN = 1500;
static const int I_ZOMBIE_GRAVE_SPAWN_MAX = 2000;
// 2026-12-11 用户要求: 墓碑生成后 1s 内就要出第一只僵尸(墓碑升起约需 0.7s, 这里再给 0~0.2s).
static const int I_ZOMBIE_GRAVE_FIRST_SPAWN_MIN = 0;
static const int I_ZOMBIE_GRAVE_FIRST_SPAWN_MAX = 20;

// 2026-12-11 坟墓模式: 把 1~3 列里随机一个非向日葵植物替换成墓碑.
//  第 1~9 关:   1 个坟墓(普通)
//  第 10~19 关: 2 个坟墓(1 普通 + 1 路障), 两墓不同行
//  第 20 关起:  3 个坟墓(2 路障 + 1 铁桶), 三墓不同行
void Challenge::IZombiePlaceGraveStones()
{
	int aLevel = mSurvivalStage + 1;
	int aGraveCount = 0;
	ZombieType aGraveTypes[3];
	if (aLevel >= 20)
	{
		aGraveCount = 3;
		aGraveTypes[0] = ZOMBIE_TRAFFIC_CONE;
		aGraveTypes[1] = ZOMBIE_TRAFFIC_CONE;
		aGraveTypes[2] = ZOMBIE_PAIL;
	}
	else if (aLevel >= 10)
	{
		aGraveCount = 2;
		aGraveTypes[0] = ZOMBIE_NORMAL;
		aGraveTypes[1] = ZOMBIE_TRAFFIC_CONE;
	}
	else
	{
		aGraveCount = 1;
		aGraveTypes[0] = ZOMBIE_NORMAL;
	}

	// 让新墓碑从地里长出来(UpdateGridItems 里按 mEnableGraveStones 递增 counter).
	mBoard->mEnableGraveStones = true;
	bool aRowUsed[MAX_GRID_SIZE_Y] = { false };

	for (int aGraveIndex = 0; aGraveIndex < aGraveCount; aGraveIndex++)
	{
		Plant* aCandidates[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
		int aCandidateCount = 0;

		// 2026-12-11 用户要求: 墓碑只能生成在植物的第 1~3 列(不含脑子列), 绝不越界到第 4 列.
		// 若 1~3 列里凑不出 "不同行" 的足够目标, 宁可少生成墓碑, 也不能放宽列范围.
		aCandidateCount = 0;
		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mDead || aPlant->NotOnGround())
				continue;
			int aCol = aPlant->mPlantCol;
			int aRow = aPlant->mRow;
			if (aRow < 0 || aRow >= MAX_GRID_SIZE_Y || aRowUsed[aRow])
				continue;
			// 第 0 行(最上排)不放墓碑: 路障/铁桶头饰会画到顶部卡槽 UI 上面, 观感像贴图错误.
			if (aRow < 1)
				continue;
			// 第 0 列是 IZE 的脑子列, 不放墓碑; 只允许植物的第 1~3 列.
			if (aCol < 1 || aCol > 3)
				continue;
			if (aPlant->mSeedType == SEED_SUNFLOWER || aPlant->mSeedType == SEED_NONE)
				continue;
			aCandidates[aCandidateCount++] = aPlant;
		}

		if (aCandidateCount == 0)
			break;

		Plant* aTarget = aCandidates[Rand(aCandidateCount)];
		int aCol = aTarget->mPlantCol;
		int aRow = aTarget->mRow;
		aRowUsed[aRow] = true;

		// 移除该格上的植物(和 GraveDangerSpawnGraveAt 一致: 同格植物全部 Die).
		Plant* aRemovePlant = nullptr;
		while (mBoard->IteratePlants(aRemovePlant))
		{
			if (!aRemovePlant->mDead && aRemovePlant->mPlantCol == aCol && aRemovePlant->mRow == aRow)
				aRemovePlant->Die();
		}

		GridItem* aGraveStone = mBoard->AddAGraveStone(aCol, aRow);
		if (aGraveStone != nullptr)
		{
			aGraveStone->mZombieType = aGraveTypes[aGraveIndex];
			// 墓碑视为"植物": 血量 = 普通植物 300 x 2.
			aGraveStone->GraveStoneSetHealth(GridItem::GRAVE_STONE_MAX_HEALTH);
			// 玩家要求"墓碑生成后 1s 内出第一只僵尸": 墓碑从 30% 开始升(约 0.7s 升满), 升起后再 0~0.2s 出第一只.
			aGraveStone->mGridItemCounter = 30;
			aGraveStone->mSunCount = RandRangeInt(I_ZOMBIE_GRAVE_FIRST_SPAWN_MIN, I_ZOMBIE_GRAVE_FIRST_SPAWN_MAX);
			aGraveStone->AddGraveStoneParticles();
		}
	}
}

void Challenge::IZombieUpdateGraveStones()
{
	// 过关结算/奖励阶段/淡出过程中不再继续生成.
	if (mBoard->HasLevelAwardDropped())
		return;

	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mDead || aGridItem->mGridItemType != GRIDITEM_GRAVESTONE)
			continue;
		// 被啃食/摧毁中的墓碑(或已经不算墓碑)不再生成僵尸.
		if (aGridItem->mGridItemState != GRIDITEM_STATE_NORMAL || !aGridItem->GraveStoneIsIntact())
			continue;
		if (aGridItem->mZombieType != ZOMBIE_NORMAL && aGridItem->mZombieType != ZOMBIE_TRAFFIC_CONE &&
			aGridItem->mZombieType != ZOMBIE_PAIL)
			continue;
		// 墓碑还没完全升出地面时先不倒计时; 升好后按 mSunCount 倒计时(第一只 0~0.2s, 之后 10~15s).
		if (aGridItem->mGridItemCounter < 100)
			continue;

		aGridItem->mSunCount--;
		if (aGridItem->mSunCount > 0)
			continue;

		aGridItem->mSunCount = RandRangeInt(I_ZOMBIE_GRAVE_SPAWN_MIN, I_ZOMBIE_GRAVE_SPAWN_MAX);

		Zombie* aZombie = mBoard->AddZombieInRow(aGridItem->mZombieType, aGridItem->mGridY, 0);
		if (aZombie == nullptr)
			continue;

		aZombie->RiseFromGrave(aGridItem->mGridX, aGridItem->mGridY);
		// 与原版魅惑菇一致: 出生即被魅惑(紫色), 从墓碑里爬出来之后向右走攻击玩家放下的僵尸.
		aZombie->StartMindControlled();
	}
}

//0x42B290
void Challenge::IZombieStart()
{
	// 坟墓模式: 过场 StartLevelIntro 会把 mEnableGraveStones 重置为 false, 关卡正式开始后再打开,
	// 让墓碑从地里升出来; 后续关卡在 IZombiePlaceGraveStones 里已经设置好.
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
	{
		mBoard->mEnableGraveStones = true;
	}

	// 2026-12-11 用户要求: 坟墓模式卡槽按价格升序. 关卡初始化阶段可能因模式/价格表尚未就绪
	// 导致卡槽顺序不是严格升序, 这里在关卡正式开始(此时价格表/模式已确定)再稳定排序一次.
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE && mBoard != nullptr && mBoard->mSeedBank != nullptr)
	{
		SeedBank* aBank = mBoard->mSeedBank;
		// 排序用的"当前价格"如果被修改器的免费用卡/随意放置等作弊位清零, 会导致所有卡片同价、排序失效;
		// 排序期间临时清掉免费用卡位, 按真实价格排, 排完立刻恢复.
		unsigned int anOldFlags = gPvzToolkitBridge.flags;
		gPvzToolkitBridge.flags &= ~(unsigned int)TK_CHEAT_FREE_PLANT;
		for (int i = 1; i < aBank->mNumPackets; i++)
		{
			SeedType aKeyType = aBank->mSeedPackets[i].mPacketType;
			SeedType aKeyImitater = aBank->mSeedPackets[i].mImitaterType;
			int aKeyCost = mBoard->GetCurrentPlantCost(aKeyType, aKeyImitater);
			int j = i - 1;
			while (j >= 0 &&
				mBoard->GetCurrentPlantCost(aBank->mSeedPackets[j].mPacketType, aBank->mSeedPackets[j].mImitaterType) > aKeyCost)
			{
				aBank->mSeedPackets[j + 1].mPacketType = aBank->mSeedPackets[j].mPacketType;
				aBank->mSeedPackets[j + 1].mImitaterType = aBank->mSeedPackets[j].mImitaterType;
				j--;
			}
			aBank->mSeedPackets[j + 1].mPacketType = aKeyType;
			aBank->mSeedPackets[j + 1].mImitaterType = aKeyImitater;
		}
		gPvzToolkitBridge.flags = anOldFlags;
	}

	mBoard->DisplayAdvice(_S("[ADVICE_I_ZOMBIE_EAT_ALL_BRAINS]"), MESSAGE_STYLE_HINT_FAST, ADVICE_I_ZOMBIE_EAT_ALL_BRAINS);
}

//0x42B340
void Challenge::IZombieUpdate()
{
	// 泳池黑夜: 冰车被拖下水的几帧里仍会持续铺冰, 水路上不应出现冰道, 每帧清掉泳池行的冰
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
	{
		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)
		{
			if (mBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_POOL)
			{
				mBoard->mIceTimer[aRow] = 0;
				mBoard->mIceMinX[aRow] = BOARD_ICE_START;
			}
		}
	}

	// 2026-12-11 坟墓模式: 墓碑每 7~10 秒生成一只对应类型的魅惑僵尸.
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
	{
		IZombieUpdateGraveStones();
	}

	int aSunMoney = mBoard->mSunMoney + mBoard->CountSunBeingCollected();

	Zombie* aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if (!aZombie->IsDeadOrDying() && aZombie->mZombiePhase != PHASE_POLEVAULTER_IN_VAULT && !aZombie->mIsEating && aZombie->mJustGotShotCounter < -500)
		{
			aZombie->PickRandomSpeed();
		}
	}
	
	bool anActive = false;
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		PlantState aState = aPlant->mState;
		if (aState == STATE_SQUASH_FALLING || aState == STATE_SQUASH_DONE_FALLING || aState == STATE_CHOMPER_BITING || aState == STATE_CHOMPER_BITING_GOT_ONE)
		{
			anActive = true;
		}
	}
	TodParticleSystem* aParticle = nullptr;
	while (mBoard->IterateParticles(aParticle))
	{
		if (aParticle->mEffectType == PARTICLE_POTATO_MINE)
		{
			anActive = true;
		}
	}

#ifdef DO_FIX_BUGS
	bool validLose = true;
	Coin* aCoin = nullptr;
	while (mBoard->IterateCoins(aCoin))
	{
		if (aCoin->IsSun())
		{
			validLose = false;
			break;
		}
	}
#endif

	if (mBoard->mZombies.mSize == 0 && aSunMoney < 50 && !mBoard->HasLevelAwardDropped() && !anActive
#ifdef DO_FIX_BUGS
		&& validLose
#endif
		)
	{
		Coin* aCoin = nullptr;
		while (mBoard->IterateCoins(aCoin))
		{
			if (aCoin->IsMoney())
			{
				aCoin->Die();
			}
		}

		mBoard->ZombiesWon(nullptr);
	}
}

// 僵尸公敌无尽中, 植物卡按编号对应的僵尸放出
bool Challenge::IsIZombiePlantSeed(SeedType theSeedType)
{
	return gLawnApp != nullptr &&
		gLawnApp->IsEndlessIZombie(gLawnApp->mGameMode) &&
		theSeedType >= SEED_PEASHOOTER && theSeedType <= SEED_CABBAGEPULT;
}

//0x42B530
bool Challenge::IsZombieSeedType(SeedType theSeedType)
{
	return
		theSeedType == SEED_ZOMBIQUARIUM_SNORKLE ||
		theSeedType == SEED_ZOMBIQUARIUM_TROPHY ||
		(theSeedType >= SEED_ZOMBIE_NORMAL && theSeedType <= SEED_ZOMBIE_THREEPEATER_HEAD);
}

//0x42B590
void Challenge::IZombieSetPlantFilterEffect(Plant* thePlant, FilterEffect theFilterEffect)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
	Reanimation* aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
	Reanimation* aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);
	if (aBodyReanim)	aBodyReanim->mFilterEffect = theFilterEffect;
	if (aHeadReanim)	aHeadReanim->mFilterEffect = theFilterEffect;
	if (aHeadReanim2)	aHeadReanim2->mFilterEffect = theFilterEffect;
	if (aHeadReanim3)	aHeadReanim3->mFilterEffect = theFilterEffect;
}

//0x42B690
void Challenge::IZombieDrawPlant(Graphics* g, Plant* thePlant)
{
	Reanimation* aReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
	if (aReanim) {
		//if (g->mIs3D) 
		{
			IZombieSetPlantFilterEffect(thePlant, FILTER_EFFECT_WHITE);
			g->SetColorizeImages(true);

			float aOffsetX = g->mTransX, aOffsetY = g->mTransY;
			g->mTransX = aOffsetX + 4;
			g->mTransY = aOffsetY + 4;
			g->SetColor(Color(122, 86, 58));
			aReanim->DrawRenderGroup(g, 0);

			g->mTransX = aOffsetX + 2;
			g->mTransY = aOffsetY + 2;
			g->SetColor(Color(171, 135, 107));
			aReanim->DrawRenderGroup(g, 0);

			g->mTransX = aOffsetX - 2;
			g->mTransY = aOffsetY - 2;
			g->SetColor(Color(171, 135, 107));
			aReanim->DrawRenderGroup(g, 0);

			g->mTransX = aOffsetX;
			g->mTransY = aOffsetY;
			g->SetColor(Color(255, 201, 160));
			IZombieSetPlantFilterEffect(thePlant, FILTER_EFFECT_NONE);
			aReanim->DrawRenderGroup(g, 0);

			IZombieSetPlantFilterEffect(thePlant, FILTER_EFFECT_NONE);
			g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
			g->SetColorizeImages(false);
		}
		/*else {
			g->SetColorizeImages(true);

			float aOffsetX = g->mTransX, aOffsetY = g->mTransY;
			g->mTransX = aOffsetX - 2;
			g->mTransY = aOffsetY - 2;
			g->SetColor(Color(122, 86, 58));
			aReanim->DrawRenderGroup(g, 0);
			g->mTransX = aOffsetX;
			g->mTransY = aOffsetY;
			g->SetColor(Color(255, 201, 160));
			aReanim->DrawRenderGroup(g, 0);
			g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
			g->SetColorizeImages(false);
		}*/
	}
}

//0x42B810
GridItem* Challenge::IZombieGetBrainTarget(Zombie* theZombie)
{
	if (theZombie->mZombieType == ZOMBIE_BUNGEE || theZombie->IsWalkingBackwards())
		return nullptr;

	Rect aZombieRect = theZombie->GetZombieAttackRect();
	if (theZombie->mZombiePhase == PHASE_POLEVAULTER_PRE_VAULT)
	{
		aZombieRect = Rect(50 + theZombie->mX, 0, 20, 115);
	}
	if (theZombie->mZombieType == ZOMBIE_BALLOON || theZombie->mZombieType == ZOMBIE_POGO)
	{
		aZombieRect.mX += 25;
	}
	// 舞王比其它僵尸多走一点(40px)再开始吃, 让它停得靠左一些; 伴舞的吃脑判定保持原版,
	// 它们跟停后脑子在身后, 靠脑子够大的判定箱照样吃得到. 其它僵尸不受影响.
	if (mApp->IsCustomIZombieLevel() && theZombie->mZombieType == ZOMBIE_DANCER)
	{
		aZombieRect.mX += 40;
	}

	if (aZombieRect.mX > 20)
		return nullptr;

	GridItem* aBrain = mBoard->GetGridItemAt(GRIDITEM_IZOMBIE_BRAIN, 0, theZombie->mRow);
	return (aBrain && aBrain->mGridItemState != GRIDITEM_STATE_BRAIN_SQUISHED) ? aBrain : nullptr;
}

//0x42B8B0
void Challenge::IZombieScoreBrain(GridItem* theBrain)
{
	int aWinningScore = IZombieGetWinningScore(mApp->mGameMode);
	mBoard->mChallenge->mChallengePoints += 100;
	mBoard->mChallenge->mChallengeScore++;
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, aWinningScore, mBoard->mChallenge->mChallengeScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);

	if (mBoard->mChallenge->mChallengeScore == aWinningScore)
	{
		if (mApp->IsEndlessIZombie(mApp->mGameMode))
		{
			PuzzlePhaseComplete(0, theBrain->mGridY);
		}
		else
		{
			mBoard->mChallenge->SpawnLevelAward(0, theBrain->mGridY);
		}
	}

	if (mBoard->mChallenge->mChallengeScore != aWinningScore || !PuzzleIsAwardStage())
	{
		mBoard->DropLootPiece(theBrain->mPosX + 40, theBrain->mPosY - 50, 12);
	}
}

//0x42B970
bool Challenge::IZombieEatBrain(Zombie* theZombie)
{
	GridItem* aBrain = IZombieGetBrainTarget(theZombie);
	if (aBrain == nullptr)
		return false;

	theZombie->StartEating();
	aBrain->mGridItemCounter--;
	if (aBrain->mGridItemCounter <= 0)
	{
		mApp->PlaySample(Sexy::SOUND_GULP);
		aBrain->GridItemDie();
		IZombieScoreBrain(aBrain);
	}
	return true;
}

//0x42B9D0
void Challenge::IZombiePlantDropRemainingSun(Plant* thePlant)
{
	if (thePlant->mSeedType == SEED_SUNFLOWER)
	{
		int aSunCount = thePlant->mPlantHealth / 40 + 1;
		for (int i = 0; i < aSunCount; i++)
		{
			mBoard->AddCoin(thePlant->mX + 5 * i, thePlant->mY, COIN_SUN, COIN_MOTION_FROM_PLANT);
		}
	}
}

//0x42BA30
void Challenge::IZombieSquishBrain(GridItem* theBrain)
{
	theBrain->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, theBrain->mGridY, 0);
	theBrain->mGridItemState = GRIDITEM_STATE_BRAIN_SQUISHED;
	theBrain->mGridItemCounter = 500;
	theBrain->mApp->PlayFoley(FOLEY_SQUISH);
	IZombieScoreBrain(theBrain);
}

//0x42BAC0
int Challenge::SquirrelCountUncaught()
{
	int aCount = 0;

	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_SQUIRREL &&
			aGridItem->mGridItemState != GRIDITEM_STATE_SQUIRREL_CAUGHT &&
			aGridItem->mGridItemState != GRIDITEM_STATE_SQUIRREL_ZOMBIE)
		{
			aCount++;
		}
	}

	return aCount;
}

//0x42BB10
void Challenge::SquirrelStart()
{
	int aPicksCount = 0;
	TodWeightedGridArray aPicks[MAX_GRID_SIZE_X * (MAX_GRID_SIZE_Y - 1)];
	for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y - 1; aRow++)
		{
			aPicks[aPicksCount].mX = aCol;
			aPicks[aPicksCount].mY = aRow;
			aPicks[aPicksCount].mWeight = 1;
			aPicksCount++;
		}
	}
	
	for (int aCount = MAX_SQUIRRELS; aCount > 0; aCount--)
	{
		TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, 45);
		aGrid->mWeight = 0;

		GridItem* aSquirrel = mBoard->mGridItems.DataArrayAlloc();
		aSquirrel->mGridItemType = GRIDITEM_SQUIRREL;
		aSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_WAITING;
		aSquirrel->mGridX = aGrid->mX;
		aSquirrel->mGridY = aGrid->mY;
		aSquirrel->mGridItemCounter = RandRangeInt(100, 400);
		aSquirrel->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, aSquirrel->mGridY, 1);
	}

	for (int i = 0; i < aPicksCount; i++)
	{
		if (aPicks[i].mX < 4)
		{
			aPicks[i].mWeight = 0;
		}
	}

	TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, 45);
	GridItem* aSquirrel = mBoard->mGridItems.DataArrayAlloc();
	aSquirrel->mGridItemType = GRIDITEM_SQUIRREL;
	aSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_ZOMBIE;
	aSquirrel->mGridX = aGrid->mX;
	aSquirrel->mGridY = aGrid->mY;
	aSquirrel->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, aGrid->mY, 1);
}

//0x42BCB0
void Challenge::SquirrelChew(GridItem* theSquirrel)
{
	theSquirrel->mGridItemCounter = RandRangeInt(100, 400);

	Plant* aPlant = mBoard->GetTopPlantAt(theSquirrel->mGridX, theSquirrel->mGridY, TOPPLANT_EATING_ORDER);
	if (aPlant)
	{
		float aPosX = mBoard->GridToPixelX(theSquirrel->mGridX, theSquirrel->mGridY);
		float aPosY = mBoard->GridToPixelY(theSquirrel->mGridX, theSquirrel->mGridY);
		mApp->AddTodParticle(aPosX + 40, aPosY + 40, aPlant->mRenderOrder + 1, PARTICLE_WALLNUT_EAT_SMALL);

		if (aPlant->mEatenFlashCountdown <= 25)
			aPlant->mEatenFlashCountdown = 25;
	}
}

void Challenge::SquirrelPeek(GridItem* theSquirrel)
{
	theSquirrel->mGridItemCounter = 50;
	theSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_PEEKING;
}

//0x42BE10
void Challenge::SquirrelFound(GridItem* theSquirrel)
{
	if (theSquirrel->mGridItemState == GRIDITEM_STATE_SQUIRREL_ZOMBIE)
	{
		Zombie* aZombie = mBoard->AddZombieInRow(ZOMBIE_NORMAL, theSquirrel->mGridY, 0);
		aZombie->mPosX = mBoard->GridToPixelX(theSquirrel->mGridX, theSquirrel->mGridY);
		theSquirrel->GridItemDie();
		mBoard->DisplayAdvice(_S("[ADVICE_SQUIRREL_ZOMBIE]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	else
	{
		TodWeightedGridArray aPicks[4];
		int aPickCount = 0;
		for (int i = 0; i < 4; i++)
		{
			int aGridX = theSquirrel->mGridX;
			int aGridY = theSquirrel->mGridY;
			switch (i)
			{
			case 0: aGridX--; break;
			case 1: aGridX++; break;
			case 2: aGridY--; break;
			case 3: aGridY++; break;
			}

			if (!mBoard->GetGridItemAt(GRIDITEM_SQUIRREL, aGridX, aGridY) && mBoard->GetTopPlantAt(aGridX, aGridY, TOPPLANT_EATING_ORDER))
			{
				aPicks[aPickCount].mX = aGridX;
				aPicks[aPickCount].mY = aGridY;
				aPicks[aPickCount].mWeight = 1;
				aPickCount++;
			}
		}
		
		if (aPickCount > 0)
		{
			TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, aPickCount);

			theSquirrel->mGridItemState =
				aGrid->mX < theSquirrel->mGridX ? GRIDITEM_STATE_SQUIRREL_RUNNING_LEFT :
				aGrid->mX >= theSquirrel->mGridX ? GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT :
				aGrid->mY < theSquirrel->mGridY ? GRIDITEM_STATE_SQUIRREL_RUNNING_UP : GRIDITEM_STATE_SQUIRREL_RUNNING_DOWN;

			theSquirrel->mGridX = aGrid->mX;
			theSquirrel->mGridY = aGrid->mY;
			theSquirrel->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, aGrid->mY, 1);
		}
		else
		{
			theSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_CAUGHT;
			theSquirrel->mGridItemCounter = 100;

			int aSquirrelsRemaining = SquirrelCountUncaught();
			if (aSquirrelsRemaining)
			{
				SexyString aMessage = mApp->Pluralize(aSquirrelsRemaining, _S("[ADVICE_SQUIRRELS_ONE_LEFT]"), _S("[ADVICE_SQUIRRELS_LEFT]"));
				mBoard->DisplayAdvice(aMessage, MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
			}
			else
			{
				mBoard->ClearAdvice(ADVICE_NONE);
				SpawnLevelAward(theSquirrel->mGridX, theSquirrel->mGridY);
			}
		}
	}
}

//0x42C1B0
void Challenge::SquirrelUpdateOne(GridItem* theSquirrel)
{
	int& aCounter = theSquirrel->mGridItemCounter;
	if (aCounter > 0)
		aCounter--;

	GridItemState& aState = theSquirrel->mGridItemState;
	if (aState == GRIDITEM_STATE_SQUIRREL_WAITING || aState == GRIDITEM_STATE_SQUIRREL_ZOMBIE)
	{
		if (!mBoard->GetTopPlantAt(theSquirrel->mGridX, theSquirrel->mGridY, TOPPLANT_EATING_ORDER))
		{
			SquirrelFound(theSquirrel);
		}
		if (aCounter == 0)
		{
			if (Rand(2) && aState != GRIDITEM_STATE_SQUIRREL_ZOMBIE)
			{
				SquirrelPeek(theSquirrel);
			}
			else
			{
				SquirrelChew(theSquirrel);
			}
		}
	}

	if (aState >= GRIDITEM_STATE_SQUIRREL_PEEKING && aState <= GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT && aCounter == 0)
	{
		aState = GRIDITEM_STATE_SQUIRREL_WAITING;
		aCounter = RandRangeInt(100, 400);
	}
	if (aState == GRIDITEM_STATE_SQUIRREL_CAUGHT && aCounter == 0)
	{
		theSquirrel->GridItemDie();
	}
}

//0x42C2C0
void Challenge::SquirrelUpdate()
{
	GridItem* aGridItem=0x0;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_SQUIRREL)
		{
			SquirrelUpdateOne(aGridItem);
		}
	}

	mChallengeScore = MAX_SQUIRRELS - SquirrelCountUncaught();
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, MAX_SQUIRRELS, mChallengeScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);
}

//0x42C340
void Challenge::UpdateRain()
{
	mRainCounter--;
	if (mRainCounter < 0 && !mBoard->mCutScene->IsBeforePreloading())
	{
		float aPosX = RandRangeFloat(40.0f, 740.0f);
		float aPosY = RandRangeFloat(90.0f, 240.0f);
		Reanimation* aSplashReanim = mApp->AddReanimation(aPosX, aPosY, RENDER_LAYER_GROUND, REANIM_RAIN_SPLASH);
		aSplashReanim->mColorOverride = Color(255, 255, 255, RandRangeInt(100, 200));
		float aScale = RandRangeFloat(0.7f, 1.2f);
		aSplashReanim->OverrideScale(aScale, aScale);

		aPosX = RandRangeFloat(40.0f, 740.0f);
		aPosY = RandRangeFloat(290.0f, 410.0f);
		Reanimation* aCircleReanim = mApp->AddReanimation(aPosX, aPosY, RENDER_LAYER_GROUND, REANIM_RAIN_CIRCLE);
		aCircleReanim->mColorOverride = Color(255, 255, 255, RandRangeInt(50, 150));
		aScale = RandRangeFloat(0.7f, 1.1f);
		aCircleReanim->OverrideScale(aScale, aScale);

		aPosX = RandRangeFloat(40.0f, 740.0f);
		aPosY = RandRangeFloat(450.0f, 580.0f);
		Reanimation* aRainReanim = mApp->AddReanimation(aPosX, aPosY, RENDER_LAYER_GROUND, REANIM_RAIN_SPLASH);
		aSplashReanim->mColorOverride = Color(255, 255, 255, RandRangeInt(100, 200));
		aScale = RandRangeFloat(0.7f, 1.2f);
		aSplashReanim->OverrideScale(aScale, aScale);
		
        mRainCounter = RandRangeInt(10, 20);
	}
}

//0x42C5C0
void Challenge::LastStandUpdate()
{
	if (mBoard->mNextSurvivalStageCounter == 0 && mChallengeState == STATECHALLENGE_NORMAL && mBoard->mStoreButton->mBtnNoDraw)
	{
		GameButton* aButton = mBoard->mStoreButton;
		aButton->mBtnNoDraw = false;
		aButton->mDisabled = false;

		if (mSurvivalStage == 0)
		{
			aButton->SetLabel(_S("[START_ONSLAUGHT]"));
			aButton->Resize(300 + mApp->mDDInterface->mWideScreenOffsetX, 559 + mApp->mDDInterface->mWideScreenOffsetY, 210, 46);
		}
		else
		{
			aButton->SetLabel(_S("[CONTINUE_ONSLAUGHT]"));
			aButton->Resize(270 + mApp->mDDInterface->mWideScreenOffsetX, 559 + mApp->mDDInterface->mWideScreenOffsetY, 257, 46);
		}
	}

	if (mChallengeState == STATECHALLENGE_LAST_STAND_ONSLAUGHT && mApp->mGameScene == SCENE_PLAYING)
		mChallengeStateCounter++;
}

//0x42C6F0
void Challenge::LastStandCompletedStage()
{
	mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
	mChallengeState = STATECHALLENGE_NORMAL;
	mBoard->mSeedBank->RefreshAllPackets();
	
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant->mState == STATE_CHOMPER_DIGESTING || aPlant->mState == STATE_COBCANNON_ARMING || 
			aPlant->mState == STATE_MAGNETSHROOM_SUCKING || aPlant->mState == STATE_MAGNETSHROOM_CHARGING)
		{
			aPlant->mStateCountdown = min(aPlant->mStateCountdown, 200);
		}
	}

	SexyString aFlagStr = mApp->Pluralize(mBoard->GetSurvivalFlagsCompleted(), _S("[ONE_FLAG]"), _S("[COUNT_FLAGS]"));
	SexyString aMsg = TodReplaceString(_S("[SUCCESSFULLY_DEFENDED]"), _S("{FLAGS}"), aFlagStr);
	mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_BIG_MIDDLE_FAST, ADVICE_NONE);

	mSurvivalStage++;
	mBoard->mLevelComplete = false;
	mBoard->InitZombieWaves();
}

//0x42C9B0
void Challenge::WhackAZombieUpdate()
{
	if (mBoard->mSunMoney > 0 && mBoard->mTutorialState == TUTORIAL_OFF)
	{
		mBoard->SetTutorialState(TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED);
		mBoard->mTutorialTimer = 1500;
	}
	if (mBoard->mTutorialState == TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED && mBoard->mTutorialTimer == 0)
	{
		mBoard->SetTutorialState(TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED);
		mBoard->mTutorialTimer = 400;
	}
	if (mBoard->mTutorialState == TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED && mBoard->mTutorialTimer == 0)
	{
		mBoard->SetTutorialState(TUTORIAL_WHACK_A_ZOMBIE_COMPLETED);
	}
}

bool Challenge::TreeOfWisdomMouseOn(int theX, int theY)
{
	HitResult aHitResult;
	mBoard->MouseHitTest(theX, theY, &aHitResult);
	return (aHitResult.mObjectType == OBJECT_TYPE_TREE_OF_WISDOM && mBoard->mCursorObject->mCursorType == CURSOR_TYPE_TREE_FOOD);
}

int Challenge::TreeOfWisdomGetSize()
{
	return mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()];
}

//0x42CA30
void Challenge::TreeOfWisdomDraw(Graphics* g)
{
	g->PushState();
	g->mTransX += WIDESCREEN_OFFSETX;
	g->mTransY += WIDESCREEN_OFFSETY;
	bool aMouseOn = TreeOfWisdomMouseOn(mApp->mWidgetManager->mLastMouseX - mBoard->mX - mApp->mDDInterface->mWideScreenOffsetX, mApp->mWidgetManager->mLastMouseY - mBoard->mY - mApp->mDDInterface->mWideScreenOffsetY);

	Reanimation* aReanimTree = mApp->ReanimationGet(mReanimChallenge);
	aReanimTree->mEnableExtraOverlayDraw = false;
	aReanimTree->DrawRenderGroup(g, 1);  // 绘制背景
	for (int i = 0; i < 6; i++)
	{
		mApp->ReanimationGet(mReanimClouds[i])->DrawRenderGroup(g, 0);
	}

	int aHeight = TreeOfWisdomGetSize();
	if (aMouseOn)
	{
		aReanimTree->mExtraOverlayColor = Color(255, 255, 255, aHeight < 18 ? 128 : 48);
		aReanimTree->mEnableExtraOverlayDraw = true;
	}
	else
	{
		aReanimTree->mEnableExtraOverlayDraw = false;
	}
	aReanimTree->DrawRenderGroup(g, 2);  // 绘制树干

	aReanimTree->mEnableExtraOverlayDraw = false;
	aReanimTree->DrawRenderGroup(g, 3);  // 绘制土地

	if (aMouseOn)
	{
		aReanimTree->mExtraOverlayColor = Color(255, 255, 255, 32);
		aReanimTree->mEnableExtraOverlayDraw = true;
	}
	else
	{
		aReanimTree->mEnableExtraOverlayDraw = false;
	}
	aReanimTree->DrawRenderGroup(g, 4);  // 绘制根部
	g->PopState();

	if (mChallengeState == STATECHALLENGE_TREE_GIVE_WISDOM || mChallengeState == STATECHALLENGE_TREE_BABBLING)
	{
		int aPosX, aPosY;
		if (aHeight < 7)
		{
			aPosX = 400;
			aPosY = 152;
		}
		else if (aHeight < 12)
		{
			aPosX = 395;
			aPosY = 60;
		}
		else
		{
			aPosX = 390;
			aPosY = 40;
		}

		g->DrawImage(Sexy::IMAGE_STORE_SPEECHBUBBLE2, aPosX, aPosY);
		SexyString aText = StrFormat(_S("[TREE_OF_WISDOM_%d]"), mTreeOfWisdomTalkIndex);
		TodDrawStringWrapped(g, aText, Rect(aPosX + 25, aPosY + 6, 233, 144), Sexy::FONT_BRIANNETOD16, Color::Black, DS_ALIGN_CENTER_VERTICAL_MIDDLE);
	}

	int aCurSize = aHeight;
	float aScale = 1.0f;
	if (mChallengeState == STATECHALLENGE_TREE_JUST_GREW)
	{
		if (mChallengeStateCounter > 30)
		{
			aCurSize--;
		}
		aScale = TodAnimateCurveFloat(55, 20, mChallengeStateCounter, 1.0f, 1.2f, CURVE_BOUNCE);
	}
	if (aCurSize >= 50)
	{
		SexyString aSizeStr = TodReplaceNumberString(_S("[TREE_OF_WISDOM_HIEGHT]"), _S("{HEIGHT}"), aCurSize);
		float aStrWidth = Sexy::FONT_HOUSEOFTERROR16->StringWidth(aSizeStr) * aScale;
		float aStrHeight = Sexy::FONT_HOUSEOFTERROR16->mAscent * aScale;

		SexyTransform2D aMatrix;
		TodScaleTransformMatrix(aMatrix, 400.0f - aStrWidth * 0.5f + g->mTransX, 20.0f + aStrHeight * 0.5f + g->mTransY, aScale, aScale);
		TodDrawStringMatrix(g, Sexy::FONT_HOUSEOFTERROR16, aMatrix, aSizeStr, Color(255, 255, 255));
	}
}

//0x42CEE0
void Challenge::TreeOfWisdomInit()
{
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TREEOFWISDOM, true);
	Reanimation* aReanimTree = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_TREEOFWISDOM);
	for (int i = 0; i < aReanimTree->mDefinition->mTracks.count; i++)
	{
		aReanimTree->mTrackInstances[i].mIgnoreClipRect = true;
	}
	aReanimTree->mIsAttachment = true;
	aReanimTree->AssignRenderGroupToPrefix("bg", 1);
	aReanimTree->AssignRenderGroupToPrefix("tree", 2);
	aReanimTree->AssignRenderGroupToPrefix("grass", 3);
	aReanimTree->AssignRenderGroupToPrefix("overlay", 4);
	aReanimTree->AssignRenderGroupToPrefix("leaf", 4);
	aReanimTree->AssignRenderGroupToPrefix("bunch", 4);
	aReanimTree->SetTruncateDisappearingFrames(nullptr, false);
	mReanimChallenge = mApp->ReanimationGetID(aReanimTree);

	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = max(1, mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()]);

	int aTreeSize = ClampInt(TreeOfWisdomGetSize(), 1, 51);
	aReanimTree->PlayReanim(StrFormat("anim_grow%d", aTreeSize).c_str(), REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
	if (aTreeSize == 1 && mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_FOOD] < PURCHASE_COUNT_OFFSET)
	{
		aReanimTree->mFrameCount += aReanimTree->mFrameStart;
		aReanimTree->mFrameStart = 0;
	}
	else
	{
		aReanimTree->mAnimTime = 0.99f;
	}

	for (int i = 0; i < 6; i++)
	{
		Reanimation* aReanimCloud = mApp->AddReanimation(0, 0, 0, REANIM_TREEOFWISDOM_CLOUDS);
		aReanimCloud->PlayReanim(StrFormat("Cloud%d", i + 1).c_str(), REANIM_PLAY_ONCE_AND_HOLD, 0, 0);
		mReanimClouds[i] = mApp->ReanimationGetID(aReanimCloud);

		int aCloudCounter = RandRangeInt(-6000, 2000);
		mCloudsCounter[i] = aCloudCounter;
		if (aCloudCounter < 0)
		{
			aReanimCloud->mAnimTime = -aCloudCounter / 6000.0f;
			aReanimCloud->mAnimRate = 0.2f;
			mCloudsCounter[i] = 0;
		}
		else
		{
			aReanimCloud->mAnimRate = 0;
		}
	}

	mChallengeState = STATECHALLENGE_TREE_WAITING_TO_BABBLE;
	mChallengeStateCounter = RandRangeInt(700, 1500);
}

//0x42D1F0
void Challenge::TreeOfWisdomGrow()
{
	if (mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] != INT_MAX)
	{
		mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()]++;
	}
	int aTreeSize = TreeOfWisdomGetSize();
	mApp->ReanimationGet(mReanimChallenge)->PlayReanim(StrFormat("anim_grow%d", ClampInt(aTreeSize, 1, 51)).c_str(), REANIM_PLAY_ONCE_AND_HOLD, 0, 8.0f);
	mApp->PlayFoley(FOLEY_PLANTGROW);

	if (aTreeSize > 1)
	{
		mChallengeState = STATECHALLENGE_TREE_JUST_GREW;
		mChallengeStateCounter = 120;
	}
	else
	{
		mChallengeState = STATECHALLENGE_NORMAL;
	}

	if (aTreeSize == 100) // @Patoke: add achievement
		ReportAchievement::GiveAchievement(mApp, AchievementId::ToweringWisdom, true);
}

//0x42D360
void Challenge::TreeOfWisdomFertilize()
{
	GridItem* aTreeFood = mBoard->mGridItems.DataArrayAlloc();
	aTreeFood->mPosX = 340.0f;
	aTreeFood->mPosY = 300.0f;
	aTreeFood->mGridItemType = GRIDITEM_ZEN_TOOL;
	aTreeFood->mGridX = 0;
	aTreeFood->mGridY = 0;
	aTreeFood->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_ABOVE_UI, 0, 0);
	Reanimation* aReanim = mApp->AddReanimation(340.0f, 300.0f, 0, REANIM_TREEOFWISDOM_TREEFOOD);
	aReanim->mLoopType = REANIM_PLAY_ONCE_AND_HOLD;
	aTreeFood->mGridItemReanimID = mApp->ReanimationGetID(aReanim);
	aTreeFood->mGridItemState = GRIDITEM_STATE_ZEN_TOOL_FERTILIZER;

	mApp->PlayFoley(FOLEY_FERTILIZER);
	mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_FOOD]--;
	mChallengeState = STATECHALLENGE_NORMAL;
	mBoard->ClearCursor();
}

//0x42D480
void Challenge::TreeOfWisdomBabble()
{
	mChallengeState = STATECHALLENGE_TREE_BABBLING;
	mChallengeStateCounter = 400;

	int aTreeSize = TreeOfWisdomGetSize();
	int aBabbleHit = RandRangeInt(0, 2);
	if (aTreeSize <= 1)
	{
		mTreeOfWisdomTalkIndex = 600;
	}
	else if (aBabbleHit == 0 && aTreeSize >= 5)
	{
		mTreeOfWisdomTalkIndex = 500;
	}
	else if (aBabbleHit == 1)
	{
		mTreeOfWisdomTalkIndex = RandRangeInt(101, 110);
	}
	else
	{
		mTreeOfWisdomTalkIndex = Rand(4) + (aTreeSize < 12 ? 201 : aTreeSize < 50 ? 301 : 401);
	}
}

//0x42D530
void Challenge::TreeOfWisdomGiveWisdom()
{
	mChallengeState = STATECHALLENGE_TREE_GIVE_WISDOM;
	mChallengeStateCounter = 1000;

	int aTreeSize = TreeOfWisdomGetSize();
	if (aTreeSize == 100)
	{
		mTreeOfWisdomTalkIndex = 800;
	}
	else if (aTreeSize == 500)
	{
		mTreeOfWisdomTalkIndex = 900;
	}
	else if (aTreeSize == 1000)
	{
		mTreeOfWisdomTalkIndex = 1000;
	}
	else if (aTreeSize > 1000)
	{
		mTreeOfWisdomTalkIndex = 1100;
	}
	else
	{
		mTreeOfWisdomTalkIndex = ClampInt(aTreeSize - 1, 1, 49);
	}
}

//0x42D5C0
void Challenge::TreeOfWisdomSayRepeat()
{
	int aTreeSize = TreeOfWisdomGetSize();
	if (aTreeSize >= 100 && Rand(47) == 0)
	{
		mTreeOfWisdomTalkIndex = 800;
	}
	else if (aTreeSize >= 500 && Rand(47) == 0)
	{
		mTreeOfWisdomTalkIndex = 900;
	}
	else if (aTreeSize >= 1000 && Rand(47) == 0)
	{
		mTreeOfWisdomTalkIndex = 1000;
	}
	else
	{
		mTreeOfWisdomTalkIndex = RandRangeInt(2, ClampInt(aTreeSize, 3, 49));
	}

	mChallengeStateCounter = 600;
}

void Challenge::TreeOfWisdomToolUpdate(GridItem* theZenTool)
{
	Reanimation* aReanim = mApp->ReanimationTryToGet(theZenTool->mGridItemReanimID);
	if (aReanim && aReanim->mLoopCount > 0)
	{
		TreeOfWisdomGrow();
		theZenTool->GridItemDie();
	}
}

//0x42D680
void Challenge::TreeOfWisdomUpdate()
{
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		TreeOfWisdomToolUpdate(aGridItem);
	}

	if (mApp->mGameScene == SCENE_PLAYING && mChallengeStateCounter > 0)
	{
		mChallengeStateCounter--;
	}
	if (mChallengeStateCounter == 0)
	{
		if (mChallengeState == STATECHALLENGE_TREE_JUST_GREW)
		{
			TreeOfWisdomGiveWisdom();
		}
		else if (mChallengeState == STATECHALLENGE_TREE_WAITING_TO_BABBLE)
		{
			TreeOfWisdomBabble();
		}
		else if (mChallengeState == STATECHALLENGE_TREE_BABBLING || mChallengeState == STATECHALLENGE_TREE_GIVE_WISDOM)
		{
			if (mTreeOfWisdomTalkIndex == 500)
			{
				TreeOfWisdomSayRepeat();
			}
			else
			{
				mChallengeState = STATECHALLENGE_TREE_WAITING_TO_BABBLE;
				mChallengeStateCounter = RandRangeInt(700, 1000);
			}
		}
	}

	for (int i = 5; i >= 0; i--)
	{
		Reanimation* aReanimCloud = mApp->ReanimationGet(mReanimClouds[i]);
		if (mCloudsCounter[i] > 0)
		{
			mCloudsCounter[i]--;
			if (mCloudsCounter[i] == 0)
			{
				aReanimCloud->mLoopCount = 0;
				aReanimCloud->mAnimTime = 0.0f;
				aReanimCloud->mAnimRate = 0.2f;
			}
		}
		else if (aReanimCloud->mLoopCount > 0)
		{
			mCloudsCounter[i] = RandRangeInt(2000, 4000);
		}

		aReanimCloud->Update();
	}
}

//0x42D7E0
void Challenge::TreeOfWisdomLeave()
{
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_ZEN_TOOL)
		{
			TreeOfWisdomGrow();
			aGridItem->GridItemDie();
		}
	}
}

//0x42D830
void Challenge::TreeOfWisdomNextGarden()
{
	TreeOfWisdomLeave();
	mApp->KillBoard();
	mApp->PreNewGame(GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
}

//0x42D8C0
void Challenge::TreeOfWisdomOpenStore()
{
	TreeOfWisdomLeave();
	StoreScreen* aStore = mApp->ShowStoreScreen();
	aStore->mBackButton->SetLabel(_S("[STORE_BACK_TO_GAME]"));
	aStore->mPage = STORE_PAGE_ZEN2;
	aStore->WaitForResult(true);
	mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_ZEN_GARDEN);
}

//0x42D9A0
void Challenge::TreeOfWisdomTool(int theMouseX, int theMouseY)
{
	if (TreeOfWisdomMouseOn(theMouseX, theMouseY))
	{
		TreeOfWisdomFertilize();
	}

	mBoard->ClearCursor();
}

//0x42D9E0
bool Challenge::TreeOfWisdomHitTest(int theX, int theY, HitResult* theHitResult)
{
	Rect aTreeRect;
	int aTreeSize = TreeOfWisdomGetSize();
	if (aTreeSize <= 1)			aTreeRect = Rect(310, 275, 175, 175);
	else if (aTreeSize < 7)		aTreeRect = Rect(290, 255, 205, 195);
	else if (aTreeSize < 12)	aTreeRect = Rect(290, 215, 205, 225);
	else						aTreeRect = Rect(280, 155, 225, 305);

	if (aTreeRect.Contains(theX, theY))
	{
		theHitResult->mObject = nullptr;
		theHitResult->mObjectType = OBJECT_TYPE_TREE_OF_WISDOM;
		return true;
	}
	else
	{
		theHitResult->mObject = nullptr;
		theHitResult->mObjectType = OBJECT_TYPE_NONE;
		return false;
	}
}

//0x42DA90
bool Challenge::TreeOfWisdomCanFeed()
{
	if (mChallengeState == STATECHALLENGE_TREE_JUST_GREW)
		return false;
	
	GridItem* aGridItem = nullptr;
	while (mBoard->IterateGridItems(aGridItem))
	{
		if (aGridItem->mGridItemType == GRIDITEM_ZEN_TOOL)
		{
			return false;
		}
	}

	return true;
}
#ifdef _MOBILE_MINIGAMES
void Challenge::HeatWaveUpdate()
{
	if (mBoard->mMainCounter % 750 == 0 && mBoard->mMainCounter > 1500)
	{
		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mSeedType == SeedType::SEED_PEASHOOTER)
			{
				PlantState prevState = aPlant->mState;

				if (aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED)
					aPlant->mState = PlantState::STATE_HEAT_WAVE_EXHAUSTED_2;

				Reanimation* aBodyReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
				Reanimation* aHeadReanim = mApp->ReanimationTryToGet(aPlant->mHeadReanimID);
				if (aBodyReanim && aHeadReanim && prevState != aPlant->mState)
				{
					bool isExhausted = aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED || aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED_2;

					if (isExhausted)
					{
						if (!aBodyReanim->IsAnimPlaying("anim_exhausted"))
						{
							aBodyReanim->StartBlend(20);
							aBodyReanim->SetFramesForLayer("anim_exhausted");
							aBodyReanim->StartBlend(20);
							aBodyReanim->SetFramesForLayer("anim_idle");
							aHeadReanim->StartBlend(20);
							aHeadReanim->SetFramesForLayer("anim_head_idle");
						}

						aHeadReanim->SetImageOverride("idle_mouth", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_MOUTH_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_MOUTH_EXHAUSTED2);
						aHeadReanim->SetImageOverride("anim_face", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_HEAD_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_HEAD_EXHAUSTED2);
						aHeadReanim->SetImageOverride("anim_sprout", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_SPROUT_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_SPROUT_EXHAUSTED2);
						aBodyReanim->SetImageOverride("frontleaf_tip_left", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_LEFTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_LEFTTIP_EXHAUSTED2);
						aBodyReanim->SetImageOverride("frontleaf_right_tip", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_RIGHTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_RIGHTTIP_EXHAUSTED2);
						aBodyReanim->SetImageOverride("frontleaf", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_EXHAUSTED2);
						aBodyReanim->SetImageOverride("stalk_top", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_STALK_TOP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_STALK_TOP_EXHAUSTED2);
						aBodyReanim->SetImageOverride("stalk_bottom", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_STALK_BOTTOM_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_STALK_BOTTOM_EXHAUSTED2);
						aBodyReanim->SetImageOverride("backleaf_right_tip", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_RIGHTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_RIGHTTIP_EXHAUSTED2);
						aBodyReanim->SetImageOverride("backleaf_left_tip", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_LEFTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_LEFTTIP_EXHAUSTED2);
						aBodyReanim->SetImageOverride("backleaf", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_EXHAUSTED2);


					}

					const char* animTrack = "anim_head_idle";
					if (isExhausted)
					{
						animTrack = aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? "anim_head_tired" : "anim_head_exhausted";
						if (!aHeadReanim->IsAnimPlaying(animTrack))
						{
							aPlant->EndBlink();
							aHeadReanim->StartBlend(20);
							aHeadReanim->SetFramesForLayer(animTrack);
						}
					}

				}

			}
		}
	}

	if (mBoard->mMainCounter % 1500 == 0 && mBoard->mMainCounter != 0)
	{
		const int MAX_TARGETS = 4;

		vector<Plant*> validPeashooters;
		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant)) {
			if (aPlant->mSeedType == SeedType::SEED_PEASHOOTER &&
				aPlant->mState != PlantState::STATE_HEAT_WAVE_EXHAUSTED &&
				aPlant->mState != PlantState::STATE_HEAT_WAVE_EXHAUSTED_2) {
				validPeashooters.push_back(aPlant);
			}
		}

		int curveValue = TodAnimateCurve(0, 9000, mBoard->mMainCounter, 0, 3, TodCurves::CURVE_LINEAR);
		int targetCount = 1 + Rand(curveValue + 1); 
		targetCount = min(targetCount, MAX_TARGETS);
		targetCount = min(targetCount, (int)validPeashooters.size());

		shuffle(validPeashooters.begin(), validPeashooters.end(), default_random_engine(random_device{}()));
		vector<Plant*> selectedPeashooters(validPeashooters.begin(), validPeashooters.begin() + targetCount);

		for (Plant* aPlant : selectedPeashooters) 
		{
			PlantState prevState = aPlant->mState;

			if (aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED)
				aPlant->mState = PlantState::STATE_HEAT_WAVE_EXHAUSTED_2;
			else if (aPlant->mState == PlantState::STATE_NOTREADY)
				aPlant->mState = PlantState::STATE_HEAT_WAVE_EXHAUSTED;

			Reanimation* aBodyReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
			Reanimation* aHeadReanim = mApp->ReanimationTryToGet(aPlant->mHeadReanimID);
			if (aBodyReanim && aHeadReanim && prevState != aPlant->mState)
			{
				bool isExhausted = aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED || aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED_2;

				if (isExhausted)
				{
					if (!aBodyReanim->IsAnimPlaying("anim_exhausted"))
					{
						aBodyReanim->StartBlend(20);
						aBodyReanim->SetFramesForLayer("anim_exhausted");
					}

					aHeadReanim->SetImageOverride("idle_mouth", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_MOUTH_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_MOUTH_EXHAUSTED2);
					aHeadReanim->SetImageOverride("anim_face", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_HEAD_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_HEAD_EXHAUSTED2);
					aHeadReanim->SetImageOverride("anim_sprout", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_SPROUT_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_SPROUT_EXHAUSTED2);
					aBodyReanim->SetImageOverride("frontleaf_tip_left", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_LEFTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_LEFTTIP_EXHAUSTED2);
					aBodyReanim->SetImageOverride("frontleaf_right_tip", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_RIGHTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_RIGHTTIP_EXHAUSTED2);
					aBodyReanim->SetImageOverride("frontleaf", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_EXHAUSTED2);
					aBodyReanim->SetImageOverride("stalk_top", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_STALK_TOP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_STALK_TOP_EXHAUSTED2);
					aBodyReanim->SetImageOverride("stalk_bottom", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_STALK_BOTTOM_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_STALK_BOTTOM_EXHAUSTED2);
					aBodyReanim->SetImageOverride("backleaf_right_tip", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_RIGHTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_RIGHTTIP_EXHAUSTED2);
					aBodyReanim->SetImageOverride("backleaf_left_tip", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_LEFTTIP_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_LEFTTIP_EXHAUSTED2);
					aBodyReanim->SetImageOverride("backleaf", aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_EXHAUSTED : Sexy::IMAGE_REANIM_PEASHOOTER_BACKLEAF_EXHAUSTED2);
				}

				const char* animTrack = "anim_head_idle";
				if (isExhausted)
				{
					animTrack = aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED ? "anim_head_tired" : "anim_head_exhausted";
					if (!aHeadReanim->IsAnimPlaying(animTrack))
					{
						aPlant->EndBlink();
						aHeadReanim->StartBlend(20);
						aHeadReanim->SetFramesForLayer(animTrack);
					}
				}
			}
		}
	}

	bool shoutAllowed = false;
	{
		Plant* aPlant = nullptr;
		while (mBoard->IteratePlants(aPlant))
		{
			if (aPlant->mSeedType == SeedType::SEED_PEASHOOTER && (aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED || aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED_2))
			{
				shoutAllowed = true;
				break;
			}
		}
	}

	shoutAllowed = shoutAllowed && mChallengeStateCounter == 2000;

	if (shoutAllowed)
	{
		float rms = mApp->mVoiceVolume / SHOUT_THRESHOLD;

		bool isVolumeMet = rms >= 0.8f;

		if (shoutAllowed && isVolumeMet && mShoutingCounter < 100)
		{
			if (mShoutingCounter < 0)
				mShoutingCounter = 1;
			else
				mShoutingCounter++;
		}

		if (mShoutingCounter == 100)
		{
			mShoutingCounter = -1;
			mChallengeStateCounter = 0;
			mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);

			Plant* aPlant = nullptr;
			while (mBoard->IteratePlants(aPlant))
			{
				if (aPlant->mSeedType == SeedType::SEED_PEASHOOTER && (aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED || aPlant->mState == PlantState::STATE_HEAT_WAVE_EXHAUSTED_2))
				{
					aPlant->mState = PlantState::STATE_HEAT_WAVE_POWERED;
					aPlant->mPoweredCounter = 1500;

					Reanimation* aBodyReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
					Reanimation* aHeadReanim = mApp->ReanimationTryToGet(aPlant->mHeadReanimID);

					if (aBodyReanim && aHeadReanim)
					{
						aPlant->EndBlink();

						aBodyReanim->StartBlend(20);
						aBodyReanim->SetFramesForLayer("anim_idle");
						aHeadReanim->StartBlend(20);
						aHeadReanim->SetFramesForLayer("anim_head_idle");
					
						aHeadReanim->SetImageOverride("idle_mouth", Sexy::IMAGE_REANIM_PEASHOOTER_MOUTH_POWERED);
						aHeadReanim->SetImageOverride("anim_face", Sexy::IMAGE_REANIM_PEASHOOTER_HEAD_POWERED);
						aHeadReanim->SetImageOverride("anim_sprout", Sexy::IMAGE_REANIM_PEASHOOTER_SPROUT_POWERED);
						aBodyReanim->SetImageOverride("frontleaf_tip_left", nullptr);
						aBodyReanim->SetImageOverride("frontleaf_right_tip", nullptr);
						aBodyReanim->SetImageOverride("frontleaf", nullptr);
						aBodyReanim->SetImageOverride("stalk_top", nullptr);
						aBodyReanim->SetImageOverride("stalk_bottom", nullptr);
						aBodyReanim->SetImageOverride("backleaf_right_tip", nullptr);
						aBodyReanim->SetImageOverride("backleaf_left_tip", nullptr);
						aBodyReanim->SetImageOverride("backleaf", nullptr);
					}
				}
			}
		}

		if (mShoutingCounter > 0 && rms < 0.8f && !mApp->mWidgetManager->mKeyDown[GetKeyCodeFromName("q")])
		{
			mShoutingCounter--;
			if (mBoard->mMainCounter % 2 == 1 && mBoard->mMainCounter != 0)
				mShoutingCounter--;
		}

	}
	else
	{
		if (mChallengeStateCounter < 2000)
			mChallengeStateCounter++;
	}
}
#endif
void Challenge::MouseDownButterAZombie(int theX, int theY)
{
	Zombie* aZombie = nullptr;
	Zombie* aTopZombie = nullptr;
	while (mBoard->IterateZombies(aZombie)) {
		if (!aZombie->IsDeadOrDying() && aZombie->mButteredCounter == 0 && aZombie->EffectedByDamage(1U)) {
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetCircleRectOverlap(theX, theY, 45, aZombieRect)) {
				if (aTopZombie == nullptr || aZombie->mRenderOrder >= aTopZombie->mRenderOrder) {
					aTopZombie = aZombie;
				}
			}
		}
	}

	if (aTopZombie) {
		mApp->PlayFoley(FOLEY_BUTTER);
		aTopZombie->ApplyButter();
	}
}
