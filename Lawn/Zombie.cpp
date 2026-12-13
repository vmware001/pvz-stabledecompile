#include "Plant.h"
#include "Board.h"
#include "Zombie.h"
#include "Cutscene.h"
#include "GridItem.h"
#include "LawnMower.h"
#include "Challenge.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "System/Music.h"
#include "Widget/AlmanacDialog.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/TodDebug.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/Attachment.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "Widget/AchievementsScreen.h"
#include "../Sexy.TodLib/EffectSystem.h"
#include "../SexyAppFramework/SDL3Font.h"

#include <set>
#include "../Sexy.TodLib/Definition.h"
#include "System/ReanimationLawn.h"
#include "../SexyAppFramework/WidgetManager.h"

// 植物血量(在 Plant.cpp): 由本文件的全局绘制 pass 在鼠标指着的植物上画, 保证在最顶层.
extern void ToolkitDrawPlantHealth(Plant* thePlant, Graphics* g);
// 同一格可能叠多株植物: 返回这株植物血量标签在板内的包围盒, 供全局 pass 做互相避让(不再重叠).
extern bool ToolkitGetPlantHealthLabelRect(Plant* thePlant, int& theLeft, int& theTop, int& theRight, int& theBottom);

static bool IsNewPlantZombieType(ZombieType theType);

ZombieDefinition gZombieDefs[NUM_ZOMBIE_TYPES] = {  //0x69DA80
    { ZOMBIE_NORMAL,            REANIM_ZOMBIE,              1,      1,      1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_FLAG,              REANIM_ZOMBIE,              1,      1,      1,      0,      _S("FLAG_ZOMBIE") },
    { ZOMBIE_TRAFFIC_CONE,      REANIM_ZOMBIE,              2,      3,      1,      4000,   _S("CONEHEAD_ZOMBIE") },
    { ZOMBIE_POLEVAULTER,       REANIM_POLEVAULTER,         2,      6,      5,      2000,   _S("POLE_VAULTING_ZOMBIE") },
    { ZOMBIE_PAIL,              REANIM_ZOMBIE,              4,      8,      1,      3000,   _S("BUCKETHEAD_ZOMBIE") },
    { ZOMBIE_NEWSPAPER,         REANIM_ZOMBIE_NEWSPAPER,    2,      11,     1,      1000,   _S("NEWSPAPER_ZOMBIE") },
    { ZOMBIE_DOOR,              REANIM_ZOMBIE,              4,      13,     5,      3500,   _S("SCREEN_DOOR_ZOMBIE") },
    { ZOMBIE_FOOTBALL,          REANIM_ZOMBIE_FOOTBALL,     7,      16,     5,      2000,   _S("FOOTBALL_ZOMBIE") },
    { ZOMBIE_DANCER,            REANIM_DANCER,              5,      18,     5,      1000,   _S("DANCING_ZOMBIE") },
    { ZOMBIE_BACKUP_DANCER,     REANIM_BACKUP_DANCER,       1,      18,     1,      0,      _S("BACKUP_DANCER") },
    { ZOMBIE_DUCKY_TUBE,        REANIM_ZOMBIE,              1,      21,     5,      0,      _S("DUCKY_TUBE_ZOMBIE") },
    { ZOMBIE_SNORKEL,           REANIM_SNORKEL,             3,      23,     10,     2000,   _S("SNORKEL_ZOMBIE") },
    { ZOMBIE_ZAMBONI,           REANIM_ZOMBIE_ZAMBONI,      7,      26,     10,     2000,   _S("ZOMBONI") },
    { ZOMBIE_BOBSLED,           REANIM_BOBSLED,             3,      26,     10,     2000,   _S("ZOMBIE_BOBSLED_TEAM") },
    { ZOMBIE_DOLPHIN_RIDER,     REANIM_ZOMBIE_DOLPHINRIDER, 3,      28,     10,     1500,   _S("DOLPHIN_RIDER_ZOMBIE") },
    { ZOMBIE_JACK_IN_THE_BOX,   REANIM_JACKINTHEBOX,        3,      31,     10,     1000,   _S("JACK_IN_THE_BOX_ZOMBIE") },
    { ZOMBIE_BALLOON,           REANIM_BALLOON,             2,      33,     10,     2000,   _S("BALLOON_ZOMBIE") },
    { ZOMBIE_DIGGER,            REANIM_DIGGER,              4,      36,     10,     1000,   _S("DIGGER_ZOMBIE") },
    { ZOMBIE_POGO,              REANIM_POGO,                4,      38,     10,     1000,   _S("POGO_ZOMBIE") },
    { ZOMBIE_YETI,              REANIM_YETI,                4,      40,     1,      1,      _S("ZOMBIE_YETI") },
    { ZOMBIE_BUNGEE,            REANIM_BUNGEE,              3,      41,     10,     1000,   _S("BUNGEE_ZOMBIE") },
    { ZOMBIE_LADDER,            REANIM_LADDER,              4,      43,     10,     1000,   _S("LADDER_ZOMBIE") },
    { ZOMBIE_CATAPULT,          REANIM_CATAPULT,            5,      46,     10,     1500,   _S("CATAPULT_ZOMBIE") },
    { ZOMBIE_GARGANTUAR,        REANIM_GARGANTUAR,          10,     48,     15,     1500,   _S("GARGANTUAR") },
    { ZOMBIE_IMP,               REANIM_IMP,                 10,     48,     1,      0,      _S("IMP") },
    { ZOMBIE_BOSS,              REANIM_BOSS,                10,     50,     1,      0,      _S("BOSS") },
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    { ZOMBIE_DOG_WALKER,        REANIM_NONE,                2,      11,     1,      4000,   _S("DOG_WALKING_ZOMBIE") },
    { ZOMBIE_DOG,               REANIM_NONE,                2,      11,     1,      0,      _S("DOG_ZOMBIE") },
    { ZOMBIE_PROPELLER,         REANIM_NONE,                2,      33,     10,     8000,   _S("PROPELLER_ZOMBIE") },
#endif
    { ZOMBIE_PEA_HEAD,          REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_WALLNUT_HEAD,      REANIM_ZOMBIE_ZOMBOTANY,              4,      99,     1,      3000,   _S("ZOMBIE") },
    { ZOMBIE_JALAPENO_HEAD,     REANIM_ZOMBIE_ZOMBOTANY,              3,      99,     10,     1000,   _S("ZOMBIE") },
    { ZOMBIE_GATLING_HEAD,      REANIM_ZOMBIE,              3,      99,     10,     2000,   _S("ZOMBIE") },
    { ZOMBIE_SQUASH_HEAD,       REANIM_ZOMBIE,              3,      99,     10,     2000,   _S("ZOMBIE") },
    { ZOMBIE_TALLNUT_HEAD,      REANIM_ZOMBIE_ZOMBOTANY,              4,      99,     10,     2000,   _S("ZOMBIE") },
    { ZOMBIE_REDEYE_GARGANTUAR, REANIM_GARGANTUAR,          10,     48,     15,     6000,   _S("REDEYED_GARGANTUAR") },
    // 2026-12-09 新增植物僵尸(仅 IZE Plant Zombies 模式)
    { ZOMBIE_SNOW_PEA_HEAD,     REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_REPEATER_HEAD,     REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_FUMESHROOM_HEAD,   REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_THREEPEATER_HEAD,  REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_KERNELPULT_HEAD,   REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_UMBRELLA_HEAD,     REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_MELONPULT_HEAD,    REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_GLOOMSHROOM_HEAD,  REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_CABBAGEPULT_HEAD,  REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_STARFRUIT_HEAD,    REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
#ifdef _HAS_NEW_GIGA_ZOMBIES
    { ZOMBIE_BLACK_FOOTBALL,    REANIM_ZOMBIE_BLACKFOOTBALL,7,      16,     5,      2000,   _S("BLACK_FOOTBALL_ZOMBIE") },
    { ZOMBIE_TRASHCAN,          REANIM_ZOMBIE,              4,      13,     5,      3500,   _S("TRASHCAN_ZOMBIE") },
#endif
};

static ZombieType gBossZombieList[] = {  //0x69DE1C
    ZombieType::ZOMBIE_TRAFFIC_CONE,
    ZombieType::ZOMBIE_PAIL,
    ZombieType::ZOMBIE_FOOTBALL,
    ZombieType::ZOMBIE_POLEVAULTER,
    ZombieType::ZOMBIE_JACK_IN_THE_BOX,
    ZombieType::ZOMBIE_LADDER,
    ZombieType::ZOMBIE_ZAMBONI,
    ZombieType::ZOMBIE_CATAPULT,
    ZombieType::ZOMBIE_POGO,
    ZombieType::ZOMBIE_NEWSPAPER,
    ZombieType::ZOMBIE_DOOR,
    ZombieType::ZOMBIE_GARGANTUAR
};

ZombieDefinition& GetZombieDefinition(ZombieType theZombieType)
{
    TOD_ASSERT(theZombieType >= 0 && theZombieType < NUM_ZOMBIE_TYPES);
    TOD_ASSERT(gZombieDefs[theZombieType].mZombieType == theZombieType);

    return gZombieDefs[theZombieType];
}

//0x522510
Zombie::Zombie()
{
}

//0x522580
void Zombie::ZombieInitialize(int theRow, ZombieType theType, bool theVariant, Zombie* theParentZombie, int theFromWave)
{
    TOD_ASSERT(theType >= 0 && theType <= ZombieType::NUM_ZOMBIE_TYPES);

    mFromWave = theFromWave;
    mRow = theRow;
    mPosX = 780 + Rand(ZOMBIE_START_RANDOM_OFFSET);
    mPosY = GetPosYBasedOnRow(theRow);
    mVelX = 0.0f;
    mVelZ = 0.0f;
    mWidth = 120;
    mHeight = 120;
    mFrame = 0;
    mPrevFrame = 0;
    mZombieType = theType;
    mVariant = theVariant;
    mIsEating = false;
    mJustGotShotCounter = 0;
    mHelmetJustGotShotCounter = 0;
    mShieldJustGotShotCounter = 0;
    mShieldRecoilCounter = 0;
    mHelmetRecoilCounter = 0;
    mChilledCounter = 0;
    mIceTrapCounter = 0;
    mButteredCounter = 0;
    mMindControlled = false;
    mBlowingAway = false;
    mHasHead = true;
    mHasArm = true;
    mHasObject = false;
    mInPool = false;
    mOnHighGround = false;
    mHelmType = HelmType::HELMTYPE_NONE;
    mShieldType = ShieldType::SHIELDTYPE_NONE;
    mYuckyFace = false;
    mYuckyFaceCounter = 0;
    mAnimCounter = 0;
    mGroanCounter = RandRangeInt(300, 400);
    mAnimTicksPerFrame = 12;
    mAnimFrames = 12;
    mZombieAge = 0;
    mTargetCol = -1;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    mSquished = false;
    mNoSquishSound = false;
    mSquishedCountdown = 0;
    mSquishedImage = nullptr;
    mPoolNightDrown = false;
    mPoolNightDancerEmptyRows = 0;
    mPhaseCounter = 0;
    mHitUmbrella = false;
    mDroppedLoot = false;
    mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    mZombieRect = Rect(36, 0, 42, 115);
    mZombieAttackRect = Rect(50, 0, 20, 115);
    mPlayingSong = false;
    mZombieFade = -1;
    mFlatTires = false;
    mScaleZombie = 1.0f;
    mUseLadderCol = -1;
    mShieldHealth = 0;
    mHelmHealth = 0;
    mAltitude = 0.0f;
    mFlyingHealth = 0;
    mOriginalAnimRate = 0.0f;
    mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
    mSummonCounter = 0;
    mBossStompCounter = -1;
    mBossBungeeCounter = -1;
    mBossHeadCounter = -1;
    mBodyReanimID = ReanimationID::REANIMATIONID_NULL;
    mTargetPlantID = PlantID::PLANTID_NULL;
    mBossMode = 0;
    mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
    mTargetRow = -1;
    mFireballRow = -1;
    mIsFireBall = false;
    mMoweredReanimID = ReanimationID::REANIMATIONID_NULL;
    mLastPortalX = -1;
    mZamboniFall = false;
    mYampolineCounter = 0;
    mYampolineVelX = 0;
    mYampolineZ = 0;
    mYampolineVelZ = 0;
    mButterFilterEffect = FilterEffect::FILTER_EFFECT_NONE;
    for (int i = 0; i < MAX_ZOMBIE_FOLLOWERS; i++)
    {
        mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
    }
    if (mBoard && mBoard->IsFlagWave(mFromWave))
    {
        mPosX += 40.0f;
    }
    PickRandomSpeed();
    mBodyHealth = 270;
    mHeadParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    mSquashHeadColumn = -1;
    mSquashHeadZombieID = ZombieID::ZOMBIEID_NULL;
    mSquashHeadLandX = -1;

    mIsAllergicToNuts = false;
    mZombatarTidbitID = ReanimationID::REANIMATIONID_NULL;
    mZombatarHairID = ReanimationID::REANIMATIONID_NULL;
    mZombatarHairLineID = ReanimationID::REANIMATIONID_NULL;
    mZombatarEyeWearID = ReanimationID::REANIMATIONID_NULL;
    mZombatarEyeWearLineID = ReanimationID::REANIMATIONID_NULL;
    mZombatarAccessoryID = ReanimationID::REANIMATIONID_NULL;
    mZombatarHatID = ReanimationID::REANIMATIONID_NULL;
    mZombatarHatLineID = ReanimationID::REANIMATIONID_NULL;

    const ZombieDefinition& aZombieDef = GetZombieDefinition(mZombieType);
    RenderLayer aRenderLayer = RenderLayer::RENDER_LAYER_ZOMBIE;
    int aRenderOffset = 4;
    if (aZombieDef.mReanimationType != ReanimationType::REANIM_NONE)
    {
        LoadReanim(aZombieDef.mReanimationType);
    }

    switch (theType)
    {
    case ZombieType::ZOMBIE_NORMAL:  //0x5227E9
    {
        LoadPlainZombieReanim();
        mIsAllergicToNuts = RandRangeInt(0, 1000) == 0;
        break;
    }

    case ZombieType::ZOMBIE_DUCKY_TUBE:  //0x5227F8
        LoadPlainZombieReanim();
        break;

    case ZombieType::ZOMBIE_TRAFFIC_CONE:  //0x52280B
        LoadPlainZombieReanim();
        mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
        mHelmHealth = 370;
        AttachHelmet();
        break;

    case ZombieType::ZOMBIE_PAIL:  //0x5228A4
        LoadPlainZombieReanim();
        mHelmType = HelmType::HELMTYPE_BUCKET;
        mHelmHealth = 1100;
        AttachHelmet();
        break;

    case ZombieType::ZOMBIE_DOOR:  //0x522939
#ifdef _HAS_NEW_GIGA_ZOMBIES
    case ZombieType::ZOMBIE_TRASHCAN:
#endif
        mShieldType = ShieldType::SHIELDTYPE_DOOR;
        mShieldHealth = 1100;
#ifdef _HAS_NEW_GIGA_ZOMBIES
        if (mZombieType == ZombieType::ZOMBIE_TRASHCAN)
        {
            mShieldType = ShieldType::SHIELDTYPE_TRASHCAN;
            mShieldHealth = 2200;

            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_TRASHCAN1);
        }
#endif
        LoadPlainZombieReanim();
        AttachShield();
        break;

    case ZombieType::ZOMBIE_YETI:  //0x522963
        mBodyHealth = 1350;
        mPhaseCounter = RandRangeInt(1500, 2000);
        mHasObject = true;
        mZombieAttackRect = Rect(20, 0, 50, 115);
        break;

    case ZombieType::ZOMBIE_LADDER:  //0x52299B
        mBodyHealth = 500;
        mShieldHealth = 500;
        mShieldType = ShieldType::SHIELDTYPE_LADDER;
        mZombieAttackRect = Rect(10, 0, 50, 115);
        if (IsOnBoard())
        {
            mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
            StartWalkAnim(0);
        }
        AttachShield();
        break;

    case ZombieType::ZOMBIE_BUNGEE:  //0x522A10
    {
        mBodyHealth = 450;
        mAnimFrames = 4;
        mAltitude = BUNGEE_ZOMBIE_HEIGHT + RandRangeInt(0, 150);
        mVelX = 0.0f;

        if (IsOnBoard())
        {
            PickBungeeZombieTarget(-1);
            
            if (mDead)
            {
                return;
            }

            mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING;
        }
        else
        {
            mZombiePhase = ZombiePhase::PHASE_BUNGEE_CUTSCENE;
            mPhaseCounter = RandRangeInt(0, 200);
        }

        PlayZombieReanim("anim_drop", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_lower2", RENDER_GROUP_ARMS);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_hand2", RENDER_GROUP_ARMS);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_lower2", RENDER_GROUP_ARMS);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_hand2", RENDER_GROUP_ARMS);
        aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

        aRenderLayer = RenderLayer::RENDER_LAYER_GRAVE_STONE;
        aRenderOffset = 7;
        mZombieRect = Rect(-20, 22, 110, 94);
        mZombieAttackRect = Rect(0, 0, 0, 0);
        mVariant = false;
        break;
    }
    
    case ZombieType::ZOMBIE_FOOTBALL: //0x522B6E
#ifdef _HAS_NEW_GIGA_ZOMBIES
    case ZombieType::ZOMBIE_BLACK_FOOTBALL: 
#endif
    {
        mZombieRect = Rect(50, 0, 57, 115);
        mHelmType = HelmType::HELMTYPE_FOOTBALL;
        mHelmHealth = 1400;
        mAnimTicksPerFrame = 6;
#ifdef _HAS_NEW_GIGA_ZOMBIES
        if (mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL)
        {
            mHelmHealth = 2800;
            mHelmType = HelmType::HELMTYPE_BLACK_FOOTBALL;
        }
#endif

        mVariant = false;
        AttachHelmet();
        break;
    }

    case ZombieType::ZOMBIE_DIGGER:  //0x522BCC
    {
        mHelmType = HelmType::HELMTYPE_DIGGER;
        mHelmHealth = 100;
        mVariant = false;
        mHasObject = true;
        mZombieRect = Rect(50, 0, 28, 115);
        
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);
        
        if (!IsOnBoard())
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_CUTSCENE;
        }
        else
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING;
            AddAttachedParticle(60, 100, ParticleEffect::PARTICLE_DIGGER_TUNNEL);
            aRenderOffset = 7;
            PlayZombieReanim("anim_dig", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
            PickRandomSpeed();
        }

        AttachHelmet();

        break;
    }

    case ZombieType::ZOMBIE_POLEVAULTER:  //0x522CB4
        mBodyHealth = 500;
        mAnimTicksPerFrame = 6;
        mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT;
        mHasObject = true;
        mVariant = false;
        mPosX = WIDE_BOARD_WIDTH + 70 + Rand(10);
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_run", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
        }
        if (mApp->IsWallnutBowlingLevel())
        {
            mZombieAttackRect = Rect(-229, 0, 270, 115);
        }
        else
        {
            mZombieAttackRect = Rect(-29, 0, 70, 115);
        }
        break;

    case ZombieType::ZOMBIE_DOLPHIN_RIDER:  //0x522D5C
        mBodyHealth = 500;
        mAnimTicksPerFrame = 6;
        mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;
        mVariant = false;
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
        }
        SetupWaterTrack("Zombie_dolphinrider_whitewater");
        SetupWaterTrack("Zombie_dolphinrider_whitewater2");
        SetupWaterTrack("Zombie_dolphinrider_dolphininwater");
        break;

    case ZombieType::ZOMBIE_GARGANTUAR:
    case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:  //0x523D10
    {
        mWidth = 180;
        mHeight = 180;
        mBodyHealth = 3000;
        mAnimFrames = 24;
        mAnimTicksPerFrame = 8;
        mPosX = WIDE_BOARD_WIDTH + 45 + Rand(10);
        mZombieRect = Rect(-17, -38, 125, 154);
        mZombieAttackRect = Rect(-30, -38, 89, 154);
        mVariant = false;
        aRenderOffset = 8;
        mHasObject = true;

        int aPoleHit = Rand(100);
        int aPoleVariant;
        if (!IsOnBoard() || mBoard->mLevel == 48)
        {
            aPoleVariant = 0;
        }
        else
        {
            aPoleVariant = aPoleHit < 10 ? 2 : aPoleHit < 35 ? 1 : 0;
        }

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aPoleVariant == 2)
        {
            aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_ZOMBIE);
        }
        else if (aPoleVariant == 1)
        {
            aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_DUCKXING);
        }

        if (mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD_REDEYE);
            mBodyHealth = 6000;
        }

        break;
    }

    case ZombieType::ZOMBIE_ZAMBONI:  //0x522DD3
        mBodyHealth = 1350;
        mAnimFrames = 2;
        mAnimTicksPerFrame = 8;
        mPosX = WIDE_BOARD_WIDTH + Rand(10);
        aRenderOffset = 8;
        PlayZombieReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        mZombieRect = Rect(0, -13, 153, 140);
        mZombieAttackRect = Rect(10, -13, 133, 140);
        mVariant = false;
        break;

    case ZombieType::ZOMBIE_CATAPULT:  //0x522E82
        mBodyHealth = 850;
        mPosX = WIDE_BOARD_WIDTH + 25 + Rand(10);
        mSummonCounter = 20;
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 5.5f);
        }
        else
        {
            PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 8.0f);
        }
        mZombieRect = Rect(0, -13, 153, 140);
        mZombieAttackRect = Rect(10, -13, 133, 140);
        mVariant = false;
        break;

    case ZombieType::ZOMBIE_SNORKEL:  //0x522F43
        mZombieRect = Rect(12, 0, 62, 115);
        // = Rect(-5, 0, 55, 115);
        SetupWaterTrack("Zombie_snorkle_whitewater");
        SetupWaterTrack("Zombie_snorkle_whitewater2");
        mVariant = false;
        mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
        break;

    case ZombieType::ZOMBIE_JACK_IN_THE_BOX:  //0x522FBC
    {
        mBodyHealth = 500;
        mAnimTicksPerFrame = 6;

        int aDistance = 450 + Rand(300);
        if (Rand(20) == 0)  // 早爆的概率
        {
            aDistance /= 3;
        }
        mPhaseCounter = (int)(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
        mZombieAttackRect = Rect(20, 0, 50, 115);

        if (mApp->IsScaryPotterLevel())
        {
            mPhaseCounter = 10;
        }
        if (IsOnBoard())
        {
            mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING;
        }

        break;
    }

    case ZombieType::ZOMBIE_BOBSLED:  //0x523071
    {
        aRenderOffset = 3;

        if (mBoard && theParentZombie)
        {
            int aPosition = 0;
            while (aPosition < NUM_BOBSLED_FOLLOWERS && theParentZombie->mFollowerZombieID[aPosition] != ZombieID::ZOMBIEID_NULL)
            {
                aPosition++;
            }
            TOD_ASSERT(aPosition < 3);
            theParentZombie->mFollowerZombieID[aPosition] = mBoard->ZombieGetID(this);
            mRelatedZombieID = mBoard->ZombieGetID(theParentZombie);

            mPosX = theParentZombie->mPosX + (aPosition + 1) * 50;
            if (aPosition == 0)
            {
                aRenderOffset = 1;
                mAltitude = 9.0f;
            }
            else if (aPosition == 1)
            {
                aRenderOffset = 2;
                mAltitude = -7.0f;
            }
            else
            {
                aRenderOffset = 0;
                mAltitude = 9.0f;
            }
        }
        else
        {
            mPosX = WIDE_BOARD_WIDTH + 80;
            mZombieRect = Rect(-50, 0, 275, 115);
            mHelmType = HelmType::HELMTYPE_BOBSLED;
            mHelmHealth = 300;
            mAltitude = -10.0f;
        }

        mVelX = 0.6f;
        mZombiePhase = ZombiePhase::PHASE_BOBSLED_SLIDING;
        mPhaseCounter = 500;
        mVariant = false;

        /*if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
        {
            PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
            mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
            mAltitude = 18.0f;
        }
        else*/ if (IsOnBoard())
        {
            PlayZombieReanim("anim_push", ReanimLoopType::REANIM_LOOP, 0, 30.0f);
        }
        else
        {
            PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
            mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
            mAltitude = 18.0f;
            mZombiePhase = ZombiePhase::PHASE_BOBSLED_BOARDING;
        }

        break;
    }

    case ZombieType::ZOMBIE_FLAG:  //0x5231E8
    {
        mHasObject = true;
        LoadPlainZombieReanim();

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        Reanimation* aFlagReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FLAG);
        aFlagReanim->PlayReanim("Zombie_flag", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aFlagReanim);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_flaghand");
        if (aTrackInstance)
        {
            aTrackInstance->mRenderInBack = true;
            AttachReanim(aTrackInstance->mAttachmentID, aFlagReanim, 0.0f, 0.0f);
        }
        
        mPosX = WIDE_BOARD_WIDTH;
        break;
    }

    case ZombieType::ZOMBIE_POGO:  //0x5232A6
        mPosY -= 16;
        mVariant = false;
        mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;
        mPhaseCounter = Rand(POGO_BOUNCE_TIME) + 1;
        if (mApp->IsIZombieLevel())
            mPhaseCounter = 0;
        mHasObject = true;
        mBodyHealth = 500;
        mZombieAttackRect = Rect(10, 0, 30, 115);
        PlayZombieReanim("anim_pogo", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 40.0f);
        mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
        break;

    case ZombieType::ZOMBIE_NEWSPAPER:  //0x52333D
        mZombieAttackRect = Rect(20, 0, 50, 115);
        mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_READING;
        mShieldType = ShieldType::SHIELDTYPE_NEWSPAPER;
        mShieldHealth = 150;
        mVariant = false;
        AttachShield();
        break;

    case ZombieType::ZOMBIE_BALLOON:  //0x523397
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

        mAltitude = 25.0f;
        if (!IsOnBoard())
            mPosY -= 55;
        else
            mPosY -= 25.0f;

        if (IsOnBoard())
        {
            mZombiePhase = ZombiePhase::PHASE_BALLOON_FLYING;
            PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aBodyReanim->mAnimRate);
        }
        else
        {
            float aAnimRate = RandRangeFloat(8.0f, 10.0f);
            SetAnimRate(aAnimRate);
        }

        Reanimation* aPropellerReanim = mApp->AddReanimation(0.0f, 0.0f, 0, aZombieDef.mReanimationType);
        aPropellerReanim->SetFramesForLayer("Propeller");
        aPropellerReanim->mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;
        aPropellerReanim->AttachToAnotherReanimation(aBodyReanim, "hat");

        mFlyingHealth = 20;
        if (mApp->IsCustomIZombieLevel())
        {
            // 新增 IZE 关卡中气球僵尸本体 3 个豌豆(60 血)即可打死。
            mBodyHealth = 60;
            mFlyingHealth = 20;
        }
        mZombieRect = Rect(36, 30, 42, 115);
        mZombieAttackRect = Rect(20, 30, 50, 115);
        mVariant = false;
        break;
    }

    case ZombieType::ZOMBIE_DANCER:  //0x5234DF
        if (!IsOnBoard())
        {
            PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        }
        else
        {
            mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_IN;
            mVelX = 0.5f;
            // 开局滑步固定为 2 格: 滑步由 anim_moonwalk 的 _ground 轨道驱动,
            // 实测每逻辑帧平均约 0.66px, 242 帧恰好滑动 160px(2 个格子).
            mPhaseCounter = 242 + Rand(8);
            PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
        }
        mBodyHealth = 500;
        mVariant = false;
        break;

    case ZombieType::ZOMBIE_BACKUP_DANCER:  //0x523541
        if (!IsOnBoard())
        {
            PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        }
        mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
        mVariant = false;
        break;

    case ZombieType::ZOMBIE_IMP:  //0x523576
        if (!IsOnBoard())
        {
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            if (aBodyReanim && aBodyReanim->TrackExists("anim_idle"))
            {
                PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
            }
        }
        if (mApp->IsIZombieLevel())
        {
            mBodyHealth = 70;
        }
        break;
    
    case ZombieType::ZOMBIE_BOSS:  //0x5235BE
        mPosX = 0.0f;
        mPosY = 0.0f;
        mZombieRect = Rect(700, 80, 90, 430);
        mZombieAttackRect = Rect(0, 0, 0, 0);
        aRenderLayer = RenderLayer::RENDER_LAYER_TOP;
        mBodyHealth = mApp->IsAdventureMode() ? 40000 : 60000;
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
            mSummonCounter = 500;
            mBossHeadCounter = 5000;
            mZombiePhase = ZombiePhase::PHASE_BOSS_ENTER;
        }
        else
        {
            PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        }
        BossSetupReanim();
        break;
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    case ZombieType::ZOMBIE_DOG_WALKER:
    {
        mPosX = WIDE_BOARD_WIDTH + 30 + Rand(10);
        mZombiePhase = ZombiePhase::PHASE_WALKING_DOG;
        Zombie* aDog = mBoard->mZombies.DataArrayAlloc();;
        mRelatedZombieID = mBoard->ZombieGetID(aDog);
        aDog->ZombieInitialize(mRow, ZombieType::ZOMBIE_DOG, false, this, theFromWave);
        aDog->mPosX = mPosX - 30;
        aDog->mVelX = mVelX;
        aDog->mRelatedZombieID = mBoard->ZombieGetID(this);
        mFollowerZombieID[0] = mRelatedZombieID;
        mAnimCounter = Rand(mAnimFrames * mAnimTicksPerFrame);
        aDog->mAnimCounter = mAnimCounter;
        mVariant = false;
        break;
    }

    case ZombieType::ZOMBIE_DOG:
    {
        mZombiePhase = ZombiePhase::PHASE_DOG_LEASHED;
        mVariant = false;
        mZombieRect.mX -= 50;
        mZombieRect.mWidth += 50;
        mZombieRect.mY += 50;
        mZombieRect.mHeight -= 50;
        mZombieAttackRect.mX -= 50;
        mZombieAttackRect.mWidth += 50;
        mZombieAttackRect.mY += 50;
        mZombieAttackRect.mHeight -= 50;
        mAnimCounter = Rand(mAnimFrames * mAnimTicksPerFrame);
        break;
    }

    case ZombieType::ZOMBIE_PROPELLER:  
    {
        mAltitude = 25.0f;
        mPosY -= 30;

        mZombiePhase = ZombiePhase::PHASE_PROPELLER_FLYING;
        mVelX *= 1.84f;

        mFlyingHealth = 60;
        mAnimTicksPerFrame = 3;
        mAnimCounter = Rand(mAnimFrames * mAnimTicksPerFrame);
        mVariant = false;
        break;
    }
#endif

    case ZombieType::ZOMBIE_PEA_HEAD:  //0x52369B
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (IsOnBoard())
        {
            aBodyReanim->SetFramesForLayer("anim_walk2");
        }

        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        aTrackInstance->mImageOverride = IMAGE_BLANK;
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_PEASHOOTER);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);

        mPhaseCounter = 150;
        mVariant = false;
        break;
    }
    
    case ZombieType::ZOMBIE_WALLNUT_HEAD:  //0x523719
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_zombotany_tie", RENDER_GROUP_NORMAL);


        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_zombotany_body");
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_WALLNUT);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 50.0f, 0.0f, 0.2f, -0.8f, 0.8f);

        mHelmType = HelmType::HELMTYPE_WALLNUT;
        mHelmHealth = 1100;
        mVariant = false;
        break;
    }

    case ZombieType::ZOMBIE_TALLNUT_HEAD:  //0x523842
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_zombotany_tie", RENDER_GROUP_NORMAL);


        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_zombotany_body");
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TALLNUT);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 37.0f, 0.0f, 0.2f, -0.8f, 0.8f);

        mHelmType = HelmType::HELMTYPE_TALLNUT;
        mHelmHealth = 2200;
        mVariant = false;
        mPosX += 30.0f;
        break;
    }

    case ZombieType::ZOMBIE_JALAPENO_HEAD:  //0x523977
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_zombotany_tie", RENDER_GROUP_NORMAL);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_zombotany_body");
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_JALAPENO);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -5.0f, 0.2f, -1.0f, 1.0f);

        mVariant = false;
        mBodyHealth = 500;
        if (mApp->IsCustomIZombieLevel())
            mPhaseCounter = 1000;
        else
        {
            int aDistance = 275 + Rand(175);
            mPhaseCounter = (int)(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
        }
        break;
    }

    case ZombieType::ZOMBIE_GATLING_HEAD:  //0x523ABA
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (IsOnBoard())
        {
            aBodyReanim->SetFramesForLayer("anim_walk2");
        }

        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        aTrackInstance->mImageOverride = IMAGE_BLANK;
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_GATLINGPEA);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);

        mPhaseCounter = 150;
        mVariant = false;
        // 2026-12-12 用户要求: 机枪豌豆僵尸只在植物僵尸模式(94)里改成 17 颗豌豆(500 血);
        // 原版 War and Peas 2 等模式里保持普通僵尸的 270 血.
        if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES)
            mBodyHealth = 500;
        break;
    }

    case ZombieType::ZOMBIE_SQUASH_HEAD:  //0x523BE7
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (IsOnBoard())
        {
            aBodyReanim->SetFramesForLayer("anim_walk2");
        }

        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        aTrackInstance->mImageOverride = IMAGE_BLANK;
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SQUASH);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -15.0f, 0.2f, -0.75f, 0.75f);

        mZombiePhase = ZombiePhase::PHASE_SQUASH_PRE_LAUNCH;
        mVariant = false;
        break;
    }

    // 2026-12-09 新增植物僵尸: 原版植物头动画 + 原版僵尸身体。
    case ZombieType::ZOMBIE_SNOW_PEA_HEAD:
        SetupPlantZombieHead();
        mBodyHealth = mBodyMaxHealth = 500;  // 2026-12-12 用户要求: 17 颗豌豆(撑杆僵尸血量)
        mPhaseCounter = 150;
        break;
    case ZombieType::ZOMBIE_REPEATER_HEAD:
        SetupPlantZombieHead();
        mBodyHealth = mBodyMaxHealth = 500;  // 同上: 17 颗豌豆
        mPhaseCounter = 150;
        break;
    case ZombieType::ZOMBIE_FUMESHROOM_HEAD:
        SetupPlantZombieHead();
        mBodyHealth = mBodyMaxHealth = 270;
        mPhaseCounter = 150;
        break;
    case ZombieType::ZOMBIE_THREEPEATER_HEAD:
        SetupPlantZombieHead();
        mBodyHealth = mBodyMaxHealth = 500;  // 撑杆僵尸血量: 17 颗豌豆
        mPhaseCounter = 150;
        break;
    case ZombieType::ZOMBIE_KERNELPULT_HEAD:
        SetupPlantZombieHead();
        // 2026-12-12 用户要求: 玉米投手僵尸血条显示 28 颗豌豆(与西瓜投手/保护伞僵尸、原版路障僵尸一致):
        // 本体 270 + 隐形路障护甲 370 -> (270+370-89)/20 向上取整 = 28.
        mBodyHealth = mBodyMaxHealth = 270;
        mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
        mHelmHealth = mHelmMaxHealth = 370;
        AttachHelmet();
        ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
        mPhaseCounter = 300;
        break;
    case ZombieType::ZOMBIE_UMBRELLA_HEAD:
        SetupPlantZombieHead();
        // 2026-12-10: 不能把 270+370 直接塞进本体血量(body=640 时临界值 640/3-1=212,
        // 工具血条显示 (640-212)/20 -> 22 颗豌豆, 和原版路障的 28 颗不一致).
        // 改成原版路障结构: 本体 270 + 路障护甲 370; 临界值按 bodyMax=270 算(=89),
        // 显示 (270+370-89)/20 -> 28 颗豌豆. 路障只作为隐形护甲, 贴图隐藏, 保留植物头.
        mBodyHealth = mBodyMaxHealth = 270;
        mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
        mHelmHealth = mHelmMaxHealth = 370;
        AttachHelmet();
        // AttachHelmet 会把 anim_cone 放进 RENDER_GROUP_OVER_HELMET/HELMET, 这里再整体隐藏,
        // 这样只有护甲血量和扣血顺序生效, 画面上仍然只有保护伞植物头.
        ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
        break;
    case ZombieType::ZOMBIE_MELONPULT_HEAD:
        SetupPlantZombieHead();
        // 与路障/保护伞僵尸相同：本体270 + 隐形路障护甲370，显示28颗豌豆。
        mBodyHealth = mBodyMaxHealth = 270;
        mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
        mHelmHealth = mHelmMaxHealth = 370;
        AttachHelmet();
        ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
        mPhaseCounter = 300;
        break;
    case ZombieType::ZOMBIE_GLOOMSHROOM_HEAD:
        SetupPlantZombieHead();
        mBodyHealth = mBodyMaxHealth = 500;  // 撑杆僵尸血量
        mPhaseCounter = 200;
        break;
    case ZombieType::ZOMBIE_CABBAGEPULT_HEAD:
        SetupPlantZombieHead();
        // 2026-12-12 用户要求: 卷心菜投手僵尸血条显示 28 颗豌豆, 与玉米投手/西瓜投手僵尸相同结构.
        mBodyHealth = mBodyMaxHealth = 270;
        mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
        mHelmHealth = mHelmMaxHealth = 370;
        AttachHelmet();
        ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
        mPhaseCounter = 300;
        break;
    case ZombieType::ZOMBIE_STARFRUIT_HEAD:
        SetupPlantZombieHead();
        mBodyHealth = mBodyMaxHealth = 500;  // 撑杆僵尸血量
        mPhaseCounter = 150;
        break;
    }

    if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
    {
        float aAnimRate = RandRangeFloat(8.0f, 10.0f);
        PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 0, aAnimRate);

        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIQUARIUM;
        mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
        mPhaseCounter = 200;
        mBodyHealth = 200;
        mSummonCounter = RandRangeInt(200, 400);
    }

    if (mApp->IsLittleTroubleLevel() && (IsOnBoard() || theFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE))
    {
        mScaleZombie = 0.5f;
        mBodyHealth /= 4;
        mHelmHealth /= 4;
        mShieldHealth /= 4;
        mFlyingHealth /= 4;
    }

    UpdateAnimSpeed();
    if (mVariant)
    {
        ReanimShowPrefix("anim_tongue", RENDER_GROUP_NORMAL);
    }

    mBodyMaxHealth = mBodyHealth;
    mHelmMaxHealth = mHelmHealth;
    mShieldMaxHealth = mShieldHealth;
    mFlyingMaxHealth = mFlyingHealth;
    mDead = false;
    mX = (int)mPosX;
    mY = (int)mPosY;
    mRenderOrder = Board::MakeRenderOrder(aRenderLayer, mRow, aRenderOffset);

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (mZombieType == ZombieType::ZOMBIE_DOG_WALKER) {
        Zombie* aDog = mBoard->ZombieTryToGet(mRelatedZombieID);
        if (aDog) {
            aDog->mRenderOrder = mRenderOrder - 1;
        }
    }
#endif

    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {
        mBodyMaxHealth = 300;
    }

    if (IsOnBoard())
    {
        PlayZombieAppearSound();
        StartZombieSound();
    }

    UpdateReanim();
}

//0x524040
void Zombie::SetupDoorArms(Reanimation* aReanim, bool theShow)
{
    int aArmGroup = RENDER_GROUP_NORMAL;
    int aDoorGroup = RENDER_GROUP_HIDDEN;
    if (theShow)
    {
        aArmGroup = RENDER_GROUP_HIDDEN;
        aDoorGroup = RENDER_GROUP_NORMAL;
    }

    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_hand", aArmGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_lower", aArmGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_upper", aArmGroup);
    aReanim->AssignRenderGroupToPrefix("anim_innerarm", aArmGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_screendoor", theShow ? RENDER_GROUP_OVER_SHIELD : RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor", aDoorGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor_hand", aDoorGroup);
}

//0x5240B0
void Zombie::SetupReanimLayers(Reanimation* aReanim, ZombieType theZombieType)
{
    aReanim->AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("anim_screendoor", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_flaghand", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_zombotany_tie", RENDER_GROUP_HIDDEN);
    if (theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD || theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)
    {
        ReanimatorTrackInstance* aTrackInstance = aReanim->GetTrackInstanceByName("Zombie_zombotany_body");
        if (aTrackInstance)
        {
            aTrackInstance->mForceDontRender = true;
        }
    }
    SetupDoorArms(aReanim, false);

    if (theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE)
    {
        aReanim->AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_NORMAL);
        aReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    }
    else if (theZombieType == ZombieType::ZOMBIE_PAIL)
    {
        aReanim->AssignRenderGroupToPrefix("anim_bucket", RENDER_GROUP_NORMAL);
        aReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    }
    else if (theZombieType == ZombieType::ZOMBIE_DOOR 
#ifdef _HAS_NEW_GIGA_ZOMBIES
        || theZombieType == ZombieType::ZOMBIE_TRASHCAN
#endif
        )
    {
        SetupDoorArms(aReanim, true);
    }
    else if (theZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        aReanim->AssignRenderGroupToPrefix("Zombie_paper_paper", RENDER_GROUP_HIDDEN);
    }
    else if (theZombieType == ZombieType::ZOMBIE_FLAG)
    {
        aReanim->AssignRenderGroupToPrefix("anim_innerarm", RENDER_GROUP_HIDDEN);
        aReanim->AssignRenderGroupToTrack("Zombie_flaghand", RENDER_GROUP_NORMAL);
        aReanim->AssignRenderGroupToTrack("Zombie_innerarm_screendoor", RENDER_GROUP_NORMAL);
    }
    else if (theZombieType == ZombieType::ZOMBIE_DUCKY_TUBE)
    {
        aReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_NORMAL);
    }
}

//0x524210
void Zombie::ShowDoorArms(bool theShow)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim)
    {
        SetupDoorArms(aBodyReanim, theShow);
        if (!mHasArm)
        {
            ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
            ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
        }
    }
}

//0x524280
void Zombie::ReanimIgnoreClipRect(const char* theTrackName, bool theIgnoreClipRect)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;

    for (int i = 0; i < aBodyReanim->mDefinition->mTracks.count; i++)
    {
        if (stricmp(aBodyReanim->mDefinition->mTracks.tracks[i].mName, theTrackName) == 0)
        {
            aBodyReanim->mTrackInstances[i].mIgnoreClipRect = theIgnoreClipRect;
        }
    }
}

//0x524310
void Zombie::ReanimReenableClipping()
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;

    for (int i = 0; i < aBodyReanim->mDefinition->mTracks.count; i++)
    {
        aBodyReanim->mTrackInstances[i].mIgnoreClipRect = false;
    }
}

//0x524370
void Zombie::LoadPlainZombieReanim()
{
    mZombieAttackRect = Rect(20, 0, 50, 115);
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;

    SetupReanimLayers(aBodyReanim, mZombieType);
    if (mBoard)
    {
        EnableMustache(mBoard->mMustacheMode);
        EnableFuture(mBoard->mFutureMode);
    }

    if ((mBoard && mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL) && (mApp->mGameScene == GameScenes::SCENE_PLAYING || mApp->mGameMode == GameMode::GAMEMODE_INTRO || mApp->mGameMode == GameMode::GAMEMODE_UPSELL) || mZombieType == ZombieType::ZOMBIE_DUCKY_TUBE)
    {
        ReanimShowPrefix("zombie_duckytube", RENDER_GROUP_NORMAL);
        ReanimIgnoreClipRect("Zombie_duckytube", true);
        ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
        ReanimIgnoreClipRect("Zombie_innerarm3", true);
        SetupWaterTrack("Zombie_whitewater");
        SetupWaterTrack("Zombie_whitewater2");
    }
}

//0x524470
Reanimation* Zombie::LoadReanim(ReanimationType theReanimationType)
{
    Reanimation* aBodyReanim = mApp->AddReanimation(0.0f, 0.0f, 0, theReanimationType);
    mBodyReanimID = mApp->ReanimationGetID(aBodyReanim);
    aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
    aBodyReanim->mIsAttachment = true;

    if (!IsOnBoard())
    {
        if (Rand(4) > 0 && aBodyReanim->TrackExists("anim_idle2"))
        {
            float aRanimRate = RandRangeFloat(12.0f, 24.0f);
            PlayZombieReanim("anim_idle2", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
        }
        else if (aBodyReanim->TrackExists("anim_idle"))
        {
            float aRanimRate = RandRangeFloat(12.0f, 18.0f);
            PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
        }

        aBodyReanim->mAnimTime = RandRangeFloat(0.0f, 0.99f);
    }
    else
    {
        StartWalkAnim(0);
    }

    return aBodyReanim;
}

//0x524590
int Zombie::CountBungeesTargetingSunFlowers()
{
    int aCount = 0;

    Zombie* aZombie = nullptr;
    while (mBoard->IterateZombies(aZombie))
    {
        if (!aZombie->IsDeadOrDying() && aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie->mTargetCol != -1)
        {
            Plant* aPlant = mBoard->GetTopPlantAt(aZombie->mTargetCol, aZombie->mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
            if (aPlant && aPlant->MakesSun())
            {
                aCount++;
            }
        }
    }

    return aCount;
}

//0x5246A0
void Zombie::PickBungeeZombieTarget(int theColumn)
{
    bool aAllowSunFlowerTarget = true;
    if (CountBungeesTargetingSunFlowers() == mBoard->CountSunFlowers() - 1)
    {
        aAllowSunFlowerTarget = false;
    }

    TodWeightedGridArray aPicks[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
    int aPickCount = 0;

    for (int x = 0; x < MAX_GRID_SIZE_X; x++)
    {
        if (theColumn == -1 || theColumn == x)  // 限制仅能在 theColumn 列寻找目标，除非 theColumn 为 -1
        {
            for (int y = 0; y < MAX_GRID_SIZE_Y; y++)
            {
                int aWeight = 1;
                if (mBoard->GetGraveStoneAt(x, y) || mBoard->mGridSquareType[x][y] == GridSquareType::GRIDSQUARE_DIRT)
                {
                    continue;
                }

                Plant* aPlant = mBoard->GetTopPlantAt(x, y, PlantPriority::TOPPLANT_BUNGEE_ORDER);
                if (aPlant)
                {
                    if (!aAllowSunFlowerTarget && aPlant->MakesSun())
                    {
                        continue;
                    }

                    if (aPlant->mSeedType == SeedType::SEED_GRAVEBUSTER || aPlant->mSeedType == SeedType::SEED_COBCANNON)
                    {
                        continue;
                    }

                    aWeight = 10000;
                }

                if (!mBoard->BungeeIsTargetingCell(x, y))
                {
                    aPicks[aPickCount].mX = x;
                    aPicks[aPickCount].mY = y;
                    aPicks[aPickCount].mWeight = aWeight;
                    aPickCount++;
                }
            }
        }
    }

    if (aPickCount == 0)
    {
        DieNoLoot();
        return;
    }

    TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, aPickCount);
    mTargetCol = aGrid->mX;
    SetRow(aGrid->mY);
    mPosX = mBoard->GridToPixelX(mTargetCol, mRow);
    mPosY = GetPosYBasedOnRow(mRow);
}

//0x524970
void Zombie::BungeeDropZombie(Zombie* theDroppedZombie, int theGridX, int theGridY)
{
    mTargetCol = theGridX;
    SetRow(theGridY);
    mPosX = mBoard->GridToPixelX(mTargetCol, mRow);
    mPosY = GetPosYBasedOnRow(mRow);
    PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
    mRelatedZombieID = mBoard->ZombieGetID(theDroppedZombie);

    theDroppedZombie->mPosX = mPosX - 15.0f;
    theDroppedZombie->SetRow(theGridY);
    theDroppedZombie->mPosY = GetPosYBasedOnRow(theGridY);
    theDroppedZombie->mZombieHeight = ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED;
    theDroppedZombie->PlayZombieReanim("anim_pogo", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    theDroppedZombie->mRenderOrder = mRenderOrder + 1;
}

//0x524A70
// 2026-12-12 用户要求: 下面这些植物僵尸的"行走速度"减半(攻击/射击速度不变, 仍按各自相位/动画计时).
// 当前名单: 大喷菇/寒冰射手/双发射手/三线射手/杨桃/西瓜投手/火爆辣椒/忧郁蘑菇僵尸.
// 2026-12-12 追加: 卷心菜投手/玉米投手僵尸速度恢复正常并移除(血量改为 28 颗豌豆);
// 2026-12-12 第二轮追加: 豌豆射手僵尸/机枪豌豆僵尸也按用户要求改回原来的速度, 已从本列表移除.
// 整个减速规则只在"IZE 植物僵尸"模式(94)里生效(见 PickRandomSpeed), 原版 War and Peas 2
// 里的机枪豌豆/豌豆/火爆辣椒僵尸等保持原速.
static bool IsPlantZombieWithHalfWalkSpeed(ZombieType theType)
{
    switch (theType)
    {
    case ZombieType::ZOMBIE_FUMESHROOM_HEAD:
    case ZombieType::ZOMBIE_SNOW_PEA_HEAD:
    case ZombieType::ZOMBIE_REPEATER_HEAD:
    case ZombieType::ZOMBIE_THREEPEATER_HEAD:
    case ZombieType::ZOMBIE_STARFRUIT_HEAD:
    case ZombieType::ZOMBIE_MELONPULT_HEAD:
    case ZombieType::ZOMBIE_JALAPENO_HEAD:
    case ZombieType::ZOMBIE_GLOOMSHROOM_HEAD:
        return true;
    default:
        return false;
    }
}

void Zombie::PickRandomSpeed()
{
    if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
    {
        mVelX = 0.3f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
    {
        mVelX = 0.2f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING)
    {
        if (mApp->IsIZombieLevel())
        {
            mVelX = 0.23f;
        }
        else
        {
            mVelX = 0.12f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_IMP && mApp->IsIZombieLevel())
    {
        mVelX = 0.9f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_YETI_RUNNING)
    {
        mVelX = 0.8f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        mVelX = 0.4f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || 
        mZombieType == ZombieType::ZOMBIE_POGO && IsBouncingPogo() || mZombieType == ZombieType::ZOMBIE_FLAG)
    {
        mVelX = 0.45f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT || 
        mZombieType == ZombieType::ZOMBIE_FOOTBALL || mZombieType == ZombieType::ZOMBIE_SNORKEL || mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX
#ifdef _HAS_NEW_GIGA_ZOMBIES
        || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
        )
    {
        mVelX = RandRangeFloat(0.66f, 0.68f);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING || mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
    {
        mVelX = RandRangeFloat(0.79f, 0.81f);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN)
    {
        mVelX = RandRangeFloat(0.89f, 0.91f);
    }
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    else if (mZombiePhase == ZombiePhase::PHASE_DOG_FREE)
    {
        mVelX = RandRangeFloat(0.89f, 0.91f) * 2;
    }
#endif
    else
    {
        mVelX = RandRangeFloat(0.23f, 0.37f);
        if (mVelX < 0.3f)
        {
            mAnimTicksPerFrame = 12;
        }
        else
        {
            mAnimTicksPerFrame = 15;
        }
    }

    // 2026-12-12 用户要求: 指定的植物僵尸行走速度减半(在 UpdateAnimSpeed 之前改, 让走路动画也跟着变慢;
    // 射击/攻击的相位计数与 PlayShooting 速率不受 mVelX 影响, 因此攻击速度保持不变).
    // 2026-12-12 追加: 减速只在本改版新增的"IZE 植物僵尸"模式(94)生效, 原版 War and Peas /
    // War and Peas 2 等模式里的同种僵尸(机枪豌豆/豌豆/火爆辣椒等)保持原速.
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES &&
        IsPlantZombieWithHalfWalkSpeed(mZombieType))
        mVelX *= 0.5f;

    UpdateAnimSpeed();
}

Zombie* Zombie::FindBungeeCharmedTarget(Board* theBoard, int theColumn, int theRow)
{
    if (theBoard == nullptr || theColumn < 0 || theColumn >= MAX_GRID_SIZE_X ||
        theRow < 0 || theRow >= MAX_GRID_SIZE_Y)
        return nullptr;

    Zombie* aZombie = nullptr;
    while (theBoard->IterateZombies(aZombie))
    {
        if (!aZombie->mMindControlled || aZombie->mDead || aZombie->IsDeadOrDying() ||
            aZombie->mSquished || aZombie->mRow != theRow ||
            aZombie->mZombieHeight != ZombieHeight::HEIGHT_ZOMBIE_NORMAL ||
            aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE || aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
            continue;
        if (theBoard->PixelToGridXKeepOnBoard(aZombie->mPosX + 40.0f, aZombie->mPosY) == theColumn)
            return aZombie;
    }
    return nullptr;
}

bool Zombie::BungeeReleaseCharmedTarget()
{
    if (mZombieType != ZombieType::ZOMBIE_BUNGEE || mBoard == nullptr || !mApp->IsIZombieLevel())
        return false;
    Zombie* aTarget = mBoard->ZombieTryToGet(mRelatedZombieID);
    if (aTarget == nullptr || aTarget->mDead || !aTarget->mMindControlled ||
        aTarget->mZombieHeight != ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
        return false;
    // The target retains its original world position and render order while carried.
    aTarget->mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    return true;
}

//0x524C70
void Zombie::BungeeStealTarget()
{
    PlayZombieReanim("anim_grab", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

    if (mApp->IsIZombieLevel() && !mMindControlled)
    {
        Zombie* aTarget = FindBungeeCharmedTarget(mBoard, mTargetCol, mRow);
        if (aTarget != nullptr)
        {
            mRelatedZombieID = mBoard->ZombieGetID(aTarget);
            aTarget->mZombieHeight = ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED;
            mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
            return;
        }
    }

    Plant* aPlant = mBoard->GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
    if (aPlant && !aPlant->NotOnGround())
    {
        TOD_ASSERT(aPlant->mSeedType != SeedType::SEED_GRAVEBUSTER);

        if (aPlant->mSeedType != SeedType::SEED_COBCANNON && aPlant->mSeedType != SeedType::SEED_GRAVEBUSTER)
        {
            mTargetPlantID = (PlantID)mBoard->mPlants.DataArrayGetID(aPlant);
            aPlant->mOnBungeeState = PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE;
            mApp->RemoveReanimation(aPlant->mLightReanimID);
            mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);

            GridItem* aLadder = mBoard->GetLadderAt(aPlant->mPlantCol, aPlant->mRow);
            if (aLadder)
            {
                aLadder->GridItemDie();
            }
        }
    }
}

//0x524D70
void Zombie::BungeeLiftTarget()
{
    PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);

    if (mApp->IsIZombieLevel() && mBoard->ZombieTryToGet(mRelatedZombieID) != nullptr)
    {
        mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
        return;
    }

    Plant* aPlant = mBoard->mPlants.DataArrayTryToGet((unsigned int)mTargetPlantID);
    if (aPlant == nullptr)
        return;

    Zombie* aZombie = nullptr;
    while (mBoard->IterateZombies(aZombie))
    {
        if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie != this && aZombie->mTargetPlantID == mTargetPlantID)
        {
            aZombie->mTargetPlantID = PlantID::PLANTID_NULL;  // 修复类似于 IZ 蹦极刷阳光的 Bug
        }
    }

    aPlant->mOnBungeeState = PlantOnBungeeState::RISING_WITH_BUNGEE;
    mApp->PlayFoley(FoleyType::FOLEY_FLOOP);

    Reanimation* aPlantReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
    if (aPlantReanim)
    {
        aPlantReanim->mAnimRate = 0.1f;
    }

    if (aPlant->mSeedType == SeedType::SEED_CATTAIL && mBoard->GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN))
    {
        mBoard->NewPlant(mTargetCol, mRow, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
    }

    if (mApp->IsIZombieLevel())
    {
        mBoard->mChallenge->IZombiePlantDropRemainingSun(aPlant);
    }
}
//0x524EF0
void Zombie::BungeeLanding()
{
    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING && mAltitude < 1500.0f && !mApp->IsFinalBossLevel())
    {
        mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
        mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING;
    }

    if (mAltitude > 40.0f)
        return;
    
    Plant* aPlant = mBoard->FindUmbrellaPlant(mTargetCol, mRow);
    if (aPlant)
    {
        mApp->PlaySample(SOUND_BOING);
        mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);

        aPlant->DoSpecial();

        mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1);
        mHitUmbrella = true;

        return;
    }

    if (mAltitude > 0.0f)
        return;

    mAltitude = 0.0f;
    Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
    if (aZombie)  // 存在关联的僵尸时，释放空投的僵尸
    {
        aZombie->mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
        aZombie->StartWalkAnim(0);

        mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
        mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
        PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
    }
    else  // 不存在关联的僵尸时，开始偷取植物
    {
        mZombiePhase = ZombiePhase::PHASE_BUNGEE_AT_BOTTOM;
        mPhaseCounter = 300;
        PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 5, 24.0f);
        mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 0.5f;
    }
}

//0x525180
void Zombie::UpdateZombieBungee()
{
    if (IsDeadOrDying() || IsImmobilizied())
        return;

    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING)
    {
        float aOldAltitude = mAltitude;
        mAltitude -= 8.0f;
        if (mAltitude <= BUNGEE_ZOMBIE_HEIGHT - 404.0f && aOldAltitude > BUNGEE_ZOMBIE_HEIGHT - 404.0f && mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
        {
            mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);  // 靶子扎地的音效
        }

        BungeeLanding();
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM)
    {
        if (mPhaseCounter <= 0)
        {
            BungeeStealTarget();
            mZombiePhase = ZombiePhase::PHASE_BUNGEE_GRABBING;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            BungeeLiftTarget();
            mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY)
    {
        if (mPhaseCounter <= 0)
        {
            DieWithLoot();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
    {
        mAltitude += 8.0f;
        if (mAltitude >= 600.0f)
        {
            if (mApp->IsIZombieLevel())
            {
                Zombie* aTarget = mBoard->ZombieTryToGet(mRelatedZombieID);
                if (aTarget != nullptr && aTarget->mMindControlled && !aTarget->mDead)
                {
                    mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
                    aTarget->DieNoLoot();
                }
            }
            DieNoLoot();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_CUTSCENE)
    {
        mAltitude = TodAnimateCurve(200, 0, mPhaseCounter, 40, 0, TodCurves::CURVE_SIN_WAVE);
        if (mPhaseCounter <= 0)
        {
            mPhaseCounter = 200;
        }
    }

    mX = (int)mPosX;
    mY = (int)mPosY;
}

//0x525350
void Zombie::PogoBreak(unsigned int theDamageFlags)
{
    if (!mHasObject)
        return;

    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        //ZombieDrawPosition aDrawPos;
        //GetDrawPos(aDrawPos);

        float aPosX, aPosY;
        GetTrackPosition("Zombie_pogo_stick", aPosX, aPosY);
        TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_POGO);
        if (aParticle)
        {
            Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
            if (aBodyReanim)
            {
                aParticle->OverrideExtraAdditiveDraw(nullptr, aBodyReanim->mEnableExtraAdditiveDraw);
                aParticle->OverrideExtraAdditiveColor(nullptr, aBodyReanim->mExtraAdditiveColor);
            }

            for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
            {
                TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
                aEmitter->mSystemCenter.y += mAltitude;
                aEmitter->mSystemCenter.y -= 30.0f;
                aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
            }
            
            OverrideParticleColor(aParticle);
            OverrideParticleScale(aParticle);
        }
    }

    TOD_ASSERT(mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED && !mDead);

    mZombieHeight = ZombieHeight::HEIGHT_FALLING;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    StartWalkAnim(0);
    mZombieRect = Rect(36, 17, 42, 115);
    mZombieAttackRect = Rect(20, 17, 50, 115);
    mShieldHealth = 0;
    mShieldType = ShieldType::SHIELDTYPE_NONE;
    mHasObject = false;
}

//0x525460
bool Zombie::IsBouncingPogo()
{
    return mZombiePhase >= ZombiePhase::PHASE_POGO_BOUNCING && mZombiePhase <= ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7;
}

//0x525480
void Zombie::UpdateZombiePogo()
{
    if (IsDeadOrDying() || IsImmobilizied() || !IsBouncingPogo() || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY)
        return;

    float aHeight = 40.0f;
    if (mZombiePhase >= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1 && mZombiePhase <= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_6)
    {
        aHeight = 50.0f + 20.0f * (mZombiePhase - ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2)
    {
        aHeight = 90.0f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7)
    {
        aHeight = 170.0f;
    }
    mAltitude = TodAnimateCurveFloat(POGO_BOUNCE_TIME, 0, mPhaseCounter, 9.0f, aHeight + 9.0f, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
    mFrame = ClampInt(3 - mAltitude / 3, 0, 3);

    if (mPhaseCounter == 7)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->mAnimTime = 0.0f;
        aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    }
    if (IsOnBoard() && mPhaseCounter == 5)
    {
        mApp->PlayFoley(FoleyType::FOLEY_POGO_ZOMBIE);
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND)
    {
        mAltitude += HIGH_GROUND_HEIGHT;
        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
    {
        mOnHighGround = false;
        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    }
    else if (mOnHighGround)
    {
        mAltitude += HIGH_GROUND_HEIGHT;
    }

    if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2 && mPhaseCounter == 70)
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
        if (aPlant && (aPlant->mSeedType == SeedType::SEED_TALLNUT /*|| aPlant->mState == PlantState::STATE_CACTUS_HIGH*/ || aPlant->mSeedType == SeedType::SEED_GIANT_WALLNUT))
        {
            mApp->PlayFoley(FoleyType::FOLEY_BONK);
            mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

            mShieldType = ShieldType::SHIELDTYPE_NONE;
            PogoBreak(0U);
            return;
        }
    }

    if (mApp->IsIZombieLevel() && mBoard && mBoard->mChallenge->IZombieGetBrainTarget(this))
    {
        mShieldType = ShieldType::SHIELDTYPE_NONE;
        PogoBreak(0U);
        return;
    }

    if (mPhaseCounter != 0)
        return;

    Plant* aPlant = nullptr;
    if (IsOnBoard())
    {
        aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
    }
    if (aPlant == nullptr)
    {
        mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;

        PickRandomSpeed();
        mPhaseCounter = POGO_BOUNCE_TIME;
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1)
    {
        mZombiePhase = ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2;
        mVelX = (mX - aPlant->mX + 60) / (float)POGO_BOUNCE_TIME;  // Speed ​​= jump distance / jump time
        mPhaseCounter = POGO_BOUNCE_TIME;
    }
    else
    {
        mZombiePhase = ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1;
        mVelX = 0.0f;
        mPhaseCounter = POGO_BOUNCE_TIME;
    }
}

//0x525730
void Zombie::ZombieCatapultFire(Plant* thePlant)
{
    float aOriginX = mPosX + 113.0f;
    float aOriginY = mPosY - 44.0f;
    int aTargetX, aTargetY;
    if (thePlant)
    {
        aTargetX = thePlant->mX;
        aTargetY = thePlant->mY;
    }
    else
    {
        aTargetX = mPosX - 300.0f;
        aTargetY = 0.0f;
    }

    mApp->PlayFoley(FoleyType::FOLEY_BASKETBALL);

    Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_BASKETBALL);
    float aRangeX = aOriginX - aTargetX - 20.0f;
    float aRangeY = aTargetY - aOriginY;
    if (aRangeX < 40.0f)
    {
        aRangeX = 40.0f;
    }
    aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
    aProjectile->mVelX = -aRangeX / 120.0f;
    aProjectile->mVelY = 0.0f;
    aProjectile->mVelZ = aRangeY / 120.0f - 7.0f;
    aProjectile->mAccZ = 0.115f;
}

//0x525890
Plant* Zombie::FindCatapultTarget()
{
    Plant* aTarget = nullptr;

    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mRow == mRow && mX >= aPlant->mX + 100 && !aPlant->NotOnGround() && !aPlant->IsSpiky()
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
            && aPlant->mSeedType != SeedType::SEED_YAMPOLINE
#endif
            )
        {
            if (aTarget == nullptr || aPlant->mPlantCol < aTarget->mPlantCol)
            {
                aTarget = mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_CATAPULT_ORDER);
            }
        }
    }

    return aTarget;
}

//0x5259D0
void Zombie::UpdateZombieCatapult()
{
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL)
    {
        if (mPosX <= 650 && FindCatapultTarget() && mSummonCounter > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
            mPhaseCounter = 300;
            PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.545f))
        {
            Plant* aPlant = FindCatapultTarget();
            ZombieCatapultFire(aPlant);
        }
        if (aBodyReanim->mLoopCount > 0)
        {
            mSummonCounter--;
            if (mSummonCounter == 4)
            {
                ReanimShowTrack("Zombie_catapult_basketball", RENDER_GROUP_HIDDEN);
            }
            else if (mSummonCounter == 3)
            {
                ReanimShowTrack("Zombie_catapult_basketball2", RENDER_GROUP_HIDDEN);
            }
            else if (mSummonCounter == 2)
            {
                ReanimShowTrack("Zombie_catapult_basketball3", RENDER_GROUP_HIDDEN);
            }
            else if (mSummonCounter == 1)
            {
                ReanimShowTrack("Zombie_catapult_basketball4", RENDER_GROUP_HIDDEN);
            }

            if (mSummonCounter == 0)
            {
                ReanimShowTrack("Zombie_catapult_basketball", RENDER_GROUP_HIDDEN);
                ReanimShowTrack("Zombie_catapult_basketball2", RENDER_GROUP_HIDDEN);
                ReanimShowTrack("Zombie_catapult_basketball3", RENDER_GROUP_HIDDEN);
                ReanimShowTrack("Zombie_catapult_basketball4", RENDER_GROUP_HIDDEN);
                aBodyReanim->SetImageOverride("Zombie_catapult_pole", GetBodyDamageIndex() == 2
                    ? IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE
                    : IMAGE_REANIM_ZOMBIE_CATAPULT_POLE);
                PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
                mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            }
            else
            {
                PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
                mZombiePhase = ZombiePhase::PHASE_CATAPULT_RELOADING;
            }
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING && mPhaseCounter == 0)
    {
        Plant* aPlant = FindCatapultTarget();
        if (aPlant)
        {
            mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
            mPhaseCounter = 300;
            PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
        }
        else
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
        }
    }
}

//0x525B60
void Zombie::LandFlyer(unsigned int theDamageFlags)
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY) && (mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_BALLOON_SWING))
    {
        mApp->PlaySample(SOUND_BALLOON_POP);
        mZombiePhase = ZombiePhase::PHASE_BALLOON_POPPING;
        PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
    }

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY) && (mZombiePhase == ZombiePhase::PHASE_PROPELLER_FLYING))
    {
        mZombiePhase = ZombiePhase::PHASE_PROPELLER_WALKING;
        PickRandomSpeed();
        mAnimTicksPerFrame = 12;

    }
#endif

    //if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
    //{
        //DieWithLoot();
    //
    //else
    {

        bool aIsPoolSquare =
            mBoard->IsPoolSquare(mBoard->PixelToGridX(mX + 75, mY), mRow) &&
            mBoard->IsPoolSquare(mBoard->PixelToGridX(mX + 45, mY), mRow) &&
            mX < 680;
        if (aIsPoolSquare) {
            mZombieHeight = ZombieHeight::HEIGHT_IN_TO_POOL;
        }
        else {
            mZombieHeight = ZombieHeight::HEIGHT_FALLING;
        }
    }
}

//0x525BE0
void Zombie::UpdateZombieFlyer()
{
    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY && mPosX < 720.0f && (mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || mZombiePhase == ZombiePhase::PHASE_PROPELLER_FLYING
#endif
        ))
    {
        mAltitude -= 0.1f;
        if (mAltitude < -35.0f)
        {
            LandFlyer(0U);
        }
    }

    /*if (mZombiePhase == ZombiePhase::PHASE_BALLOON_SWING) 
    {
        bool aJumpEnds = false;
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BALLOON_FLYING;
            PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, aBodyReanim->mAnimRate);
        }
        else if (aBodyReanim->mAnimTime >= 0.39f && aBodyReanim->mAnimTime <= 0.61f)
        {
            mPosX -= aBodyReanim->mAnimTime * 0.1f * 55.0f;
            if (aBodyReanim->mAnimTime >= 0.5f && aBodyReanim->mAnimTime <= 0.61f)
            {
                Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);

                if (aPlant && aPlant->mState == PlantState::STATE_CACTUS_HIGH)
                {
                    LandFlyer(0U);
                }
            }
        }
    } 
    else if (mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING) 
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
        if (aPlant && (aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mState == PlantState::STATE_CACTUS_HIGH || aPlant->mSeedType == SeedType::SEED_GIANT_WALLNUT))
        {
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            mZombiePhase = ZombiePhase::PHASE_BALLOON_SWING;
            PlayZombieReanim("anim_swing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
        }
    }*/

    if (mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BALLOON_WALKING;
            StartWalkAnim(0);
        }
    }

    if (mApp->IsIZombieLevel() && (mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_BALLOON_SWING
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || mZombiePhase == ZombiePhase::PHASE_PROPELLER_FLYING
#endif
        ) && mBoard->mChallenge->IZombieGetBrainTarget(this))
    {
        LandFlyer(0U);
    }
}

//0x525CE0
void Zombie::UpdateZombieNewspaper()
{
    if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MAD;
            if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead)
            {
                mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RARRGH);
            }

            StartWalkAnim(20);
            aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_PAPER_MADHEAD);
        }
    }
}

//0x525DC0
void Zombie::UpdateZombiePolevaulter()
{
    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT && mHasHead && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
        if (aPlant)
        {
            if (mBoard->GetLadderAt(aPlant->mPlantCol, aPlant->mRow))
            {
                float aPlantX = mBoard->GridToPixelX(aPlant->mPlantCol, aPlant->mRow) + 40;
                if (aPlantX > mPosX && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL && mUseLadderCol != aPlant->mPlantCol)
                {
                    mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
                    mUseLadderCol = aPlant->mPlantCol;
                }
                return;
            }

            mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_IN_VAULT;
            PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            float aAnimDuration = aBodyReanim->mFrameCount / aBodyReanim->mAnimRate * 100.0f;
            int aJumpDistance = mX - aPlant->mX - 80;
            if (mApp->IsWallnutBowlingLevel())
            {
                aJumpDistance = 0;
            }
            mVelX = aJumpDistance / aAnimDuration;
            mHasObject = false;
        }

        if (mApp->IsIZombieLevel() && mBoard->mChallenge->IZombieGetBrainTarget(this))
        {
            mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
            StartWalkAnim(0);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

        bool aJumpEnds = false;
        if (aBodyReanim->mAnimTime > 0.6f && aBodyReanim->mAnimTime <= 0.7f)
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant && (aPlant->mSeedType == SeedType::SEED_TALLNUT /*|| aPlant->mState == PlantState::STATE_CACTUS_HIGH*/ || aPlant->mSeedType == SeedType::SEED_GIANT_WALLNUT) &&
                !mBoard->GetLadderAt(aPlant->mPlantCol, aPlant->mRow))
            {
                mApp->PlayFoley(FoleyType::FOLEY_BONK);
                aJumpEnds = true;
                mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

                mZombieHeight = ZombieHeight::HEIGHT_FALLING;
                mPosX = aPlant->mX;
                mPosY -= 30.0f;
            }
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            aJumpEnds = true;
            mPosX -= 150.0f;
        }
        if (aBodyReanim->ShouldTriggerTimedEvent(0.2f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);
        }
        if (aBodyReanim->ShouldTriggerTimedEvent(0.4f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
        }

        if (aJumpEnds)
        {
            mX = (int)mPosX;
            mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
            mZombieAttackRect = Rect(50, 0, 20, 115);
            StartWalkAnim(0);
        }
        else
        {
            float aOldPosX = mPosX;
            mPosX -= 150.0f * aBodyReanim->mAnimTime;
            mPosY = GetPosYBasedOnRow(mRow);
            mPosX = aOldPosX;
        }
    }
}

//0x526190
bool Zombie::IsTanglekelpTarget()
{
    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mSeedType == SeedType::SEED_TANGLEKELP && aPlant->mTargetZombieID == mBoard->ZombieGetID(this))
        {
            return true;
        }
    }

    return false;
}

//0x5261E0
void Zombie::UpdateZombieDolphinRider()
{
    if (IsTangleKelpTarget())
        return;

    bool aBackwards = IsWalkingBackwards();
    if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING && !aBackwards)
    {
        if (mX > 700 && mX <= 720 && mBoard->StageHasPool() && mRow >= 2 && mRow <= 3)
        {
            mZombieAttackRect = Rect(50, 0, 20, 115);
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_INTO_POOL;
            PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
        }
        else
        {
            mZombieAttackRect = Rect(30, 0, 30, 115);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.56f))
        {
            Reanimation* aSplashReanim = mApp->AddReanimation(mX - 83, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
            aSplashReanim->OverrideScale(1.2f, 0.8f);
            mApp->AddTodParticle(mX - 46, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mPosX -= 70.0f;
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_RIDING;
            mInPool = true;
            mZombieAttackRect = Rect(-29, 0, 70, 115);
            PlayZombieReanim("anim_ride", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING)
    {
        if (mX <= 10 && mBoard->StageHasPool() && mRow >= 2 && mRow <= 3)
        {
            mAltitude = -40.0f;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;
            
            PoolSplash(false);
            PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
            return;
        }

        if (mHasHead && !IsTanglekelpTarget())
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant)
            {
                mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_BEFORE_JUMPING);
                mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);

                mVelX = aPlant && aPlant->mSeedType == SEED_COBCANNON ? 1 : 0.5f;
                mZombiePhase = ZombiePhase::PHASE_DOLPHIN_IN_JUMP;
                mPhaseCounter = DOLPHIN_JUMP_TIME;
                PlayZombieReanim("anim_dolphinjump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 10.0f);
            }
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        mAltitude = TodAnimateCurveFloat(DOLPHIN_JUMP_TIME, 0, mPhaseCounter, 0.0f, 10.0f, TodCurves::CURVE_LINEAR);
        
        bool aJumpEnds = false;
        if (aBodyReanim->ShouldTriggerTimedEvent(0.3f))
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant && (aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mState == PlantState::STATE_CACTUS_HIGH))
            {
                mApp->PlayFoley(FoleyType::FOLEY_BONK);
                aJumpEnds = true;
                mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

                mZombieHeight = ZombieHeight::HEIGHT_FALLING;
                mPosX = aPlant->mX + 25.0f;
                mAltitude = 30.0f;
            }
        }
        else if (aBodyReanim->ShouldTriggerTimedEvent(0.49f))
        {
            Reanimation* aSplashReanim = mApp->AddReanimation(mX - 63, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
            aSplashReanim->OverrideScale(1.2f, 0.8f);
            mApp->AddTodParticle(mX - 26, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
            mVelX = 0.0f;
        }
        else if (aBodyReanim->mLoopCount > 0)
        {
            aJumpEnds = true;
            //mPosX -= 94.0f;
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant && aPlant->mSeedType == SEED_COBCANNON)
                mPosX -= mX - aPlant->mX + 56;
            else
                mPosX -= 94.0f;
            mAltitude = 0.0f;
        }

        if (aJumpEnds)
        {
            mZombieAttackRect = Rect(30, 0, 30, 115);
            mZombieRect = Rect(20, 0, 42, 115);
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL;
            StartWalkAnim(0);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
    {
        if ((mX <= 10 && !aBackwards) || (mX > 680 && aBackwards) && mBoard->StageHasPool() && mRow >= 2 && mRow <= 3)
        {
            mAltitude = -40.0f;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN;
            
            PoolSplash(false);
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
        }
    }
}

//0x526720
void Zombie::UpdateZombieSnorkel()
{
    bool aBackwards = IsWalkingBackwards();
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING && !aBackwards)
    {
        if (mX > 700 && mX <= 720 && mBoard->StageHasPool() && mRow >= 2 && mRow <= 3)
        {
            mVelX = 0.2f;
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_INTO_POOL;
            PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
        }
        else if (mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_UP_TO_EAT_ON_LAND;
            PlayZombieReanim("anim_uptoeatground", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);          
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        mAltitude = TodAnimateCurveFloat(0, 1000, aBodyReanim->mAnimTime * 1000, 0.0f, 10.0f, TodCurves::CURVE_LINEAR);

        if (aBodyReanim->ShouldTriggerTimedEvent(0.83f))
        {
            Reanimation* aSplashReanim = mApp->AddReanimation(mX - 47, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
            aSplashReanim->OverrideScale(1.2f, 0.8f);
            mApp->AddTodParticle(mX - 10, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
            mZombieAttackRect = Rect(-5, 0, 55, 115);
            mInPool = true;
            PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
    {
        if (!mHasHead)
        {
            TakeDamage(1800, 9U);
        }
        else if (mX <= 25 && !aBackwards && mBoard->StageHasPool() && mRow >= 2 && mRow <= 3)
        {
            mAltitude = -90.0f;
            mPosX -= 15.0f;
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
            mZombieAttackRect = Rect(50, 0, 20, 115);
            
            PoolSplash(false);
            StartWalkAnim(0);
        }
        else if (mX > 640 && aBackwards && mBoard->StageHasPool() && mRow >= 2 && mRow <= 3)
        {
            mAltitude = -90.0f;
            mPosX += 15.0f;
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
            mZombieAttackRect = Rect(50, 0, 20, 115);

            PoolSplash(false);
            StartWalkAnim(0);
        }
        else if (mIsEating)
        {
            if (mInPool)
            {
                mZombiePhase = ZombiePhase::PHASE_SNORKEL_UP_TO_EAT;
                PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
            }
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (!mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
            PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
        }
        else if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL;
            PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT_ON_LAND)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (!mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT_ON_LAND;
            PlayZombieReanim("anim_uptoeatground", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, -24.0f);
        }
        else if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_EATING_ON_LAND;
            PlayZombieReanim("anim_eatground", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL)
    {
        if (!mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
            PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_EATING_ON_LAND)
    {
        if (!mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT_ON_LAND;
            PlayZombieReanim("anim_uptoeatground", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, -24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
            PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 0.0f);
            PickRandomSpeed();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT_ON_LAND)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 0.0f);
            PickRandomSpeed();
        }
    }
}

//0x526AE0
void Zombie::UpdateZombieJackInTheBox()
{
    if ((gPvzToolkitBridge.flags & TK_CHEAT_JACK_NO_EXPLODE) && mZombiePhase != ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING)
        return;
    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING)
    {
        if (mPhaseCounter <= 0 && mHasHead)
        {
            mPhaseCounter = 110;
            mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING;

            StopZombieSound();
            mApp->PlaySample(SOUND_BOING);
            PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 28.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING)
    {
        if (mPhaseCounter == 80)
        {
            mApp->PlayFoley(FoleyType::FOLEY_JACK_SURPRISE);
        }

        if (mPhaseCounter <= 0)
        {
            mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);

            int aPosX = mX + mWidth / 2;
            int aPosY = mY + mHeight / 2;
            if (mMindControlled)
            {
                mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, JackInTheBoxZombieRadius, 1, true, 127);
            }
            else
            {
                mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, JackInTheBoxZombieRadius, 1, true, 255);
                mBoard->KillAllPlantsInRadius(aPosX, aPosY, JackInTheBoxPlantRadius);
            }

            mApp->AddTodParticle(aPosX, aPosY, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0), ParticleEffect::PARTICLE_JACKEXPLODE);
            mBoard->ShakeBoard(4, -6);
            DieNoLoot();

            if (mApp->IsScaryPotterLevel())
            {
                mBoard->mChallenge->ScaryPotterJackExplode(aPosX, aPosY);
            }
        }
    }
}

//0x526D10
void Zombie::UpdateZombieGargantuar()
{
    if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.64f))
        {
            Zombie* aZombieTarget = FindZombieTarget();
            Plant* aPlant = (!aZombieTarget && !mMindControlled) ? FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW) : nullptr;
            int aTargetColumn = aZombieTarget ? mBoard->PixelToGridXKeepOnBoard(aZombieTarget->mX + 40, aZombieTarget->mY) :
                (aPlant ? aPlant->mPlantCol : -1);
            bool aHitZombie = false;
            if (aTargetColumn != -1)
            {
                int aDamage = mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ? 1800 : 1000;
                unsigned int aDamageRangeFlags = 13U | (mMindControlled ? 0U : (1U << DamageRangeFlags::DAMAGES_ONLY_MINDCONTROLLED));
                Zombie* aZombie = nullptr;
                while (mBoard->IterateZombies(aZombie))
                {
                    if (aZombie->mRow == mRow && mBoard->PixelToGridXKeepOnBoard(aZombie->mX + 40, aZombie->mY) == aTargetColumn &&
                        aZombie->EffectedByDamage(aDamageRangeFlags))
                    {
                        // 只有这一击足以打死时才压扁, 否则只结算伤害(血量高于锤击伤害的僵尸不会被一击压扁)
                        int aTotalHealth = aZombie->mBodyHealth;
                        if (aZombie->mShieldHealth > 0)
                            aTotalHealth += aZombie->mShieldHealth;
                        if (aZombie->mHelmHealth > 0)
                            aTotalHealth += aZombie->mHelmHealth;
                        if (aZombie->IsFlying() && aZombie->mFlyingHealth > 0)
                            aTotalHealth += aZombie->mFlyingHealth;
                        unsigned int aZombieDamageFlags = aTotalHealth <= aDamage ? (1U << DamageFlags::DAMAGE_SQUISH_ON_HIT) : 0U;
                        aZombie->TakeDamage(aDamage, aZombieDamageFlags);
                        aHitZombie = true;
                    }
                }
            }

            if (!aHitZombie && !mMindControlled)
            {
                if (aPlant)
                {
                    if (aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
                    {
                        TakeDamage(20, 32U);
                        mJustGotShotCounter = max(mJustGotShotCounter, 25);
                        aPlant->SpikeRockTakeDamage();
                    }
                    /*else if (aPlant->mSeedType == SeedType::SEED_WALLNUT || aPlant->mSeedType == SeedType::SEED_TALLNUT)
                    {
                        const int DAMAGE = 2000;
                        if (aPlant->mPlantHealth - DAMAGE <= 0) {
                            aPlant->mPlantHealth = max(aPlant->mPlantHealth - DAMAGE, 1);
                            aPlant->AnimateNuts();
                            mBoard->mPlantsEaten++;
                            aPlant->Squish();
                        }
                        else {
                            aPlant->mPlantHealth = max(aPlant->mPlantHealth - DAMAGE, 1);
                            aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);
                        }
                    }*/
                    else
                    {
                        SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
                    }
                }

                // 2026-12-11 坟墓模式: 巨人(白眼/红眼)一锤把墓碑砸碎.
                // 这一锤如果已经砸到植物, 就不再顺带砸掉旁边格子里的墓碑(一锤只打一个目标).
                if (aPlant == nullptr)
                {
                    GridItem* aGraveStone = FindGraveStoneTarget();
                    if (aGraveStone != nullptr)
                    {
                        aGraveStone->BreakGraveStone(true);
                    }
                }

                if (mApp->IsScaryPotterLevel())
                {
                    int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
                    GridItem* aScaryPot = mBoard->GetScaryPotAt(aGridX, mRow);
                    if (aScaryPot)
                    {
                        mBoard->mChallenge->ScaryPotterOpenPot(aScaryPot);
                    }
                }

                if (mApp->IsIZombieLevel())
                {
                    GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
                    if (aBrain)
                    {
                        mBoard->mChallenge->IZombieSquishBrain(aBrain);
                    }
                }
            }

            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
            mBoard->ShakeBoard(0, 3);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            StartWalkAnim(20);
        }

        return;
    }
    
    float aThrowingDistance = mPosX - 360.0f;
    if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.74f))
        {
            mHasObject = false;
            ReanimShowPrefix("Zombie_imp", RENDER_GROUP_HIDDEN);
            ReanimShowTrack("Zombie_gargantuar_whiterope", RENDER_GROUP_HIDDEN);
            mApp->PlayFoley(FoleyType::FOLEY_SWING);

            Zombie* aZombieImp = mBoard->AddZombie(ZombieType::ZOMBIE_IMP, mFromWave);
            if (aZombieImp == nullptr)
                return;
            
            float aMinThrowDistance = 40.0f;
            if (mBoard->StageHasRoof())
            {
                aThrowingDistance -= 180.0f;
                aMinThrowDistance = -140.0f;
            }
            if (aThrowingDistance < aMinThrowDistance)
            {
                aThrowingDistance = aMinThrowDistance;
            }
            else if (aThrowingDistance > 140.0f)
            {
                aThrowingDistance -= RandRangeFloat(0.0f, 100.0f);
            }

            aZombieImp->mPosX = mPosX - 133.0f;
            aZombieImp->mPosY = GetPosYBasedOnRow(mRow);
            aZombieImp->SetRow(mRow);
            aZombieImp->mVariant = false;
            aZombieImp->mAltitude = 88.0f;
            aZombieImp->mRenderOrder = mRenderOrder + 1;
            aZombieImp->mZombiePhase = ZombiePhase::PHASE_IMP_GETTING_THROWN;

            aZombieImp->mScaleZombie = mScaleZombie;
            aZombieImp->mBodyHealth *= mScaleZombie * mScaleZombie;
            aZombieImp->mBodyMaxHealth *= mScaleZombie * mScaleZombie;

            if (mMindControlled)
            {
                aZombieImp->mPosX = mPosX + mWidth;
                aZombieImp->StartMindControlled();
                aZombieImp->mVelX = -3.0f;
            }
            else
            {
                aZombieImp->mVelX = 3.0f;
            }

            aZombieImp->mJustGotShotCounter = mJustGotShotCounter;

            aZombieImp->mChilledCounter = mChilledCounter;
            aZombieImp->mVelZ = 0.5f * (aThrowingDistance / aZombieImp->mVelX) * THOWN_ZOMBIE_GRAVITY;
            aZombieImp->PlayZombieReanim("anim_thrown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
            aZombieImp->UpdateReanim();
            mApp->PlayFoley(FoleyType::FOLEY_IMP);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            StartWalkAnim(20);
        }

        return;
    }

    if (IsImmobilizied() || !mHasHead)
        return;
    
    if (mHasObject && mBodyHealth < mBodyMaxHealth / 2 && aThrowingDistance > 40.0f)
    {
        mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_THROWING;
        PlayZombieReanim("anim_throw", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
        return;
    }

    bool doSmash = FindZombieTarget() != nullptr;
    if (!doSmash && !mMindControlled)
    {
        if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW))
        {
            doSmash = true;
        }
        else if (FindGraveStoneTarget() != nullptr)
        {
            // 2026-12-11 坟墓模式: 墓碑挡在路上时停步把它砸碎.
            doSmash = true;
        }
        else if (mApp->IsScaryPotterLevel())
        {
            int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
            if (mBoard->GetScaryPotAt(aGridX, mRow))
            {
                doSmash = true;
            }
        }
        else if (mApp->IsIZombieLevel())
        {
            if (mBoard->mChallenge->IZombieGetBrainTarget(this))
            {
                doSmash = true;
            }
        }
    }

    if (doSmash)
    {
        mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_SMASHING;
        mApp->PlayFoley(FoleyType::FOLEY_LOW_GROAN);
        PlayZombieReanim("anim_smash", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
    }
}

//0x5272E0
void Zombie::UpdateZombieImp()
{
    if (mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN)
    {
        float aAccZ = -THOWN_ZOMBIE_GRAVITY;
        mAltitude += mVelZ + 0.5f * aAccZ;
        mVelZ += aAccZ;
        mPosX -= mVelX;

        float aDiffY = GetPosYBasedOnRow(mRow) - mPosY;
        mPosY += aDiffY;
        mAltitude += aDiffY;
        if (mAltitude <= 0.0f)
        {
            mAltitude = 0.0f;
            mZombiePhase = ZombiePhase::PHASE_IMP_LANDING;
            PlayZombieReanim("anim_land", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_IMP_LANDING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            StartWalkAnim(0);
        }
    }
}

//0x5273D0
void Zombie::UpdateZombiePeaHead()
{
    if (!mHasHead)
        return;

    if (mPhaseCounter == 35)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 35.0f);
    }
    else if (mPhaseCounter == 0)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
        mApp->PlayFoley(FoleyType::FOLEY_THROW);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("anim_head1");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);

        float aOriginX = mPosX + aTransform.mTransX - 9.0f;
        float aOriginY = mPosY + aTransform.mTransY + 6.0f - mAltitude;

        if (mMindControlled)  // 魅惑修复
        {
            aOriginX += 90.0f * mScaleZombie;
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_PEA);
            if (mMindControlled) {
                aProjectile->mOverrideColor = ZOMBIE_MINDCONTROLLED_COLOR;
                aProjectile->mExtraAdditiveColor = aProjectile->mOverrideColor;
                aProjectile->mEnableExtraAdditiveDraw = true;
                aProjectile->mIsCharmedProjectile = true;
            }
            else if (mChilledCounter > 0 || mIceTrapCounter > 0) {
                aProjectile->mOverrideColor = Color(75, 75, 255);
                aProjectile->mExtraAdditiveColor = aProjectile->mOverrideColor;
                aProjectile->mEnableExtraAdditiveDraw = true;
            }
            aProjectile->mDamageRangeFlags = 1;
        }
        else
        {
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
            if (mChilledCounter > 0 || mIceTrapCounter > 0) {
                aProjectile->mOverrideColor = Color(75, 75, 255);
                aProjectile->mExtraAdditiveColor = aProjectile->mOverrideColor;
                aProjectile->mEnableExtraAdditiveDraw = true;
            }
            aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
        }

        mPhaseCounter = 150;
    }
}

void Zombie::BurnRow(int theRow)  // 此函数专用于在定义了 DO_FIX_BUGS 时修复火爆辣椒僵尸的 Bug
{
    Zombie* aZombie = nullptr;
    while (mBoard->IterateZombies(aZombie))
    {
        if ((aZombie->mZombieType == ZombieType::ZOMBIE_BOSS || aZombie->mRow == theRow) && aZombie->EffectedByDamage(127))
        {
            aZombie->RemoveColdEffects();
            aZombie->ApplyBurn();
        }
    }

    GridItem* aGridItem = nullptr;
    while (mBoard->IterateGridItems(aGridItem))
    {
        if (aGridItem->mGridY == theRow && aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
        {
            aGridItem->GridItemDie();
        }
    }

    Zombie* aBossZombie = mBoard->GetBossZombie();
    if (aBossZombie && aBossZombie->mFireballRow == theRow)
    {
        aBossZombie->BossDestroyIceballInRow(theRow);
    }
}

//0x5275C0
void Zombie::UpdateZombieJalapenoHead()
{
    if (!mHasHead)
        return;

    if (mPhaseCounter <= 100 && mHasHead)
    {
        Reanimation* aSpecialHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim && aSpecialHeadReanim)
        {
            ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_zombotany_body");
            Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(aTrackInstance->mAttachmentID);
            aAttachment->mShakeOffsetX = RandRangeFloat(-1.0f, 1.0f);
            aAttachment->mShakeOffsetY = RandRangeFloat(-1.0f, 1.0f);

            if (mPhaseCounter == 100)
            {
                aSpecialHeadReanim->SetFramesForLayer("anim_explode");
                aSpecialHeadReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
                mApp->PlayFoley(FoleyType::FOLEY_REVERSE_EXPLOSION);
            }
        }
    }

    if (mPhaseCounter == 0)
    {
        mApp->PlayFoley(FoleyType::FOLEY_JALAPENO_IGNITE);
        mApp->PlayFoley(FoleyType::FOLEY_JUICY);
        mBoard->DoFwoosh(mRow);
        mBoard->ShakeBoard(3, -4);
        
        if (mMindControlled)
        {
            BurnRow(mRow);
        }
        else
        {
            // 新增 IZE 关卡中，未魅惑辣椒也会烧掉同一行的魅惑僵尸。
            if (mApp->IsCustomIZombieLevel())
            {
                Zombie* aCharmedZombie = nullptr;
                while (mBoard->IterateZombies(aCharmedZombie))
                {
                    if ((aCharmedZombie->mZombieType == ZombieType::ZOMBIE_BOSS || aCharmedZombie->mRow == mRow) &&
                        aCharmedZombie->EffectedByDamage(255U))
                    {
                        aCharmedZombie->RemoveColdEffects();
                        aCharmedZombie->ApplyBurn();
                    }
                }
            }

            Plant* aPlant = nullptr;
            while (mBoard->IteratePlants(aPlant))
            {
                //Rect aPlantRect = aPlant->GetPlantRect();
                if (aPlant->mRow == mRow && !aPlant->NotOnGround())
                {
                    // IZE: 烧毁向日葵也要像被啃/被打一样掉阳光(按剩余血量折算出应有的阳光数)
                    if (mApp->IsIZombieLevel() && aPlant->mSeedType == SeedType::SEED_SUNFLOWER && aPlant->mPlantHealth > 0)
                    {
                        int aSunCount = aPlant->mPlantHealth / 40 + 1;
                        for (int i = 0; i < aSunCount; i++)
                            mBoard->AddCoin(aPlant->mX, aPlant->mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
                    }
                    mBoard->mPlantsEaten++;
                    aPlant->ApplyBurn();
                }
            }
        }
        DieNoLoot();

    }
}

//0x527750
void Zombie::UpdateZombieGatlingHead()
{
    if (!mHasHead)
        return;

    if (mPhaseCounter == 100)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 38.0f);
    }
    else if (mPhaseCounter == 18 || mPhaseCounter == 35 || mPhaseCounter == 51 || mPhaseCounter == 68)
    {
        mApp->PlayFoley(FoleyType::FOLEY_THROW);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("anim_head1");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);

        float aOriginX = mPosX + aTransform.mTransX - 9.0f;
        float aOriginY = mPosY + aTransform.mTransY + 6.0f - mAltitude;

        if (mMindControlled)  // 魅惑修复
        {
            aOriginX += 90.0f * mScaleZombie;
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_PEA);
            aProjectile->mOverrideColor = ZOMBIE_MINDCONTROLLED_COLOR;
            aProjectile->mExtraAdditiveColor = aProjectile->mOverrideColor;
            aProjectile->mEnableExtraAdditiveDraw = true;
            aProjectile->mIsCharmedProjectile = true;
            aProjectile->mDamageRangeFlags = 1;
        }
        else
        {
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
            if (mChilledCounter > 0 || mIceTrapCounter > 0) {
                aProjectile->mOverrideColor = Color(75, 75, 255);
                aProjectile->mExtraAdditiveColor = aProjectile->mOverrideColor;
                aProjectile->mEnableExtraAdditiveDraw = true;
            }
            aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
        }
    }
    else if (mPhaseCounter == 0)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
        mPhaseCounter = 150;
    }
}

//0x527AA0
void Zombie::UpdateZombieSquashHead()
{
    // 泳池黑夜: 在水路里时本体整体向下偏移(mBodyY, 即下沉的 -mAltitude), 头顶的倭瓜必须用同一个偏移,
    // 否则起跳时会比本体高出一截/瞬移. 陆地行与其它模式 mBodyY 为 0, 位置保持原样.
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aBodyYOffset = 0.0f;
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
        aBodyYOffset = aDrawPos.mBodyY;

    if (mHasHead && mIsEating && mZombiePhase == ZombiePhase::PHASE_SQUASH_PRE_LAUNCH)
    {
        StopEating();
        PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
        mHasHead = false;

        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_jumpup", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
        aHeadReanim->mRenderOrder = mRenderOrder + 1;
        aHeadReanim->SetPosition(mPosX + 6.0f, mPosY - 21.0f + aBodyYOffset);

        if (mMindControlled)
        {
            aHeadReanim->mColorOverride = ZOMBIE_MINDCONTROLLED_COLOR;
            aHeadReanim->mExtraAdditiveColor = aHeadReanim->mColorOverride;
            aHeadReanim->mEnableExtraAdditiveDraw = true;
        }
        else if (mChilledCounter > 0 || mIceTrapCounter > 0)
        {
            aHeadReanim->mColorOverride = Color(75, 75, 255);
            aHeadReanim->mExtraAdditiveColor = aHeadReanim->mColorOverride;
            aHeadReanim->mEnableExtraAdditiveDraw = true;
        }
        else
        {
            aHeadReanim->mColorOverride = Color::White;
            aHeadReanim->mExtraAdditiveColor = aHeadReanim->mColorOverride;
            aHeadReanim->mEnableExtraAdditiveDraw = false;
        }

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        AttachmentDetach(aTrackInstance->mAttachmentID);
        aHeadReanim->OverrideScale(0.75f, 0.75f);
        aHeadReanim->mOffsetX = 80;
        aHeadReanim->mOverlayMatrix.m00 = -0.75;
        aHeadReanim->mOverlayMatrix.m10 = 0.0f;
        aHeadReanim->mOverlayMatrix.m01 = 0.0f;

        mZombiePhase = ZombiePhase::PHASE_SQUASH_RISING;
        mPhaseCounter = 95;
        mSquashHeadZombieID = ZombieID::ZOMBIEID_NULL;
        mSquashHeadLandX = -1;
    }

    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING)
    {
        int aDestX = mBoard->GridToPixelX(mBoard->PixelToGridXKeepOnBoard(mX, mY), mRow);
        if (mSquashHeadColumn == -1)
        {
            Plant* aPlant = mMindControlled ? nullptr : FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
            Zombie* aZombieTarget = FindZombieTarget();
            if (aZombieTarget)
            {
                mSquashHeadColumn = mBoard->PixelToGridXKeepOnBoard(aZombieTarget->ZombieTargetLeadX(0.0f), mY);
                mSquashHeadZombieID = mBoard->ZombieGetID(aZombieTarget);
            }
            else if (aPlant)
                mSquashHeadColumn = aPlant->mPlantCol;
            else if (!mMindControlled && mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES)
            {
                GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
                if (aBrain != nullptr)
                {
                    mSquashHeadColumn = 0;
                    // 脑子位于第一格左侧，落点与脑子的绘制位置对齐。
                    mSquashHeadLandX = (int)aBrain->mPosX;
                }
            }
            else if (mMindControlled)
                mSquashHeadColumn = mBoard->PixelToGridXKeepOnBoard(aDestX + 90.0f * mScaleZombie, mY);
        }

        // 被锁定的僵尸在起跳期间仍在移动: 预判它到达落点那一刻的位置, 落点一次算准, 下落时不再左右平移
        Zombie* aTrackedZombie = mSquashHeadZombieID != ZombieID::ZOMBIEID_NULL ? mBoard->ZombieTryToGet(mSquashHeadZombieID) : nullptr;
        if (aTrackedZombie && (aTrackedZombie->IsDeadOrDying() || aTrackedZombie->mSquished))
            aTrackedZombie = nullptr;
        if (aTrackedZombie)
        {
            // mPhaseCounter: 起跳剩余帧; 落下开始到命中约 8 帧
            int aFramesToImpact = mPhaseCounter + 8;
            aDestX = (int)aTrackedZombie->ZombieTargetLeadX((float)aFramesToImpact);
            mSquashHeadLandX = aDestX;
            mSquashHeadColumn = mBoard->PixelToGridXKeepOnBoard((float)aDestX, mY);
        }
        else if (mSquashHeadLandX != -1)
        {
            aDestX = mSquashHeadLandX;
        }
        else if (mSquashHeadColumn != -1)
        {
            aDestX = mBoard->GridToPixelX(mSquashHeadColumn, mRow);
            mSquashHeadLandX = aDestX;
        }

        // 只有锁定僵尸时, 落点整体左移半格(40px): 头部图案中心相对僵尸偏右; 砸植物的落点保持原样
        int aAimOffsetX = mSquashHeadZombieID != ZombieID::ZOMBIEID_NULL ? -40 : 0;
        int aPosX = TodAnimateCurve(50, 20, mPhaseCounter, 0, aDestX - 20 - mPosX + aAimOffsetX, TodCurves::CURVE_EASE_IN_OUT);
        int aPosY = TodAnimateCurve(50, 20, mPhaseCounter, 0, -20, TodCurves::CURVE_EASE_IN_OUT);

        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->SetPosition(mPosX + aPosX + 6.0f, mPosY + aPosY - 21.0f + aBodyYOffset);

        if (mPhaseCounter == 0)
        {
            aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->PlayReanim("anim_jumpdown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 60.0f);
            mZombiePhase = ZombiePhase::PHASE_SQUASH_FALLING;
            mPhaseCounter = 10;
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING)
    {
        int aPosY = TodAnimateCurve(10, 0, mPhaseCounter, -20, 74, TodCurves::CURVE_LINEAR);
        // 落点已由起跳阶段预判固定, 下落是一条垂直线
        int aDestX = mSquashHeadLandX != -1
            ? mSquashHeadLandX
            : mBoard->GridToPixelX(mBoard->PixelToGridXKeepOnBoard(mX, mY), mRow);
        if (mSquashHeadLandX == -1)
        {
            if (mSquashHeadColumn != -1)
                aDestX = mBoard->GridToPixelX(mSquashHeadColumn, mRow);
            else if (mMindControlled)
                aDestX += 90.0f * mScaleZombie;
        }

        // 命中判定仍按目标实时所在列, 预判误差不会导致砸空
        Zombie* aTrackedZombie = mSquashHeadZombieID != ZombieID::ZOMBIEID_NULL ? mBoard->ZombieTryToGet(mSquashHeadZombieID) : nullptr;
        if (aTrackedZombie && !aTrackedZombie->IsDeadOrDying() && !aTrackedZombie->mSquished)
            mSquashHeadColumn = mBoard->PixelToGridXKeepOnBoard(aTrackedZombie->ZombieTargetLeadX(0.0f), mY);

        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);

        // 只有锁定僵尸时落点左移半格, 与起跳终点保持一致; 砸植物的落点不变
        int aAimOffsetX = mSquashHeadZombieID != ZombieID::ZOMBIEID_NULL ? -40 : 0;
        float squashX = mPosX + 6.0f + aDestX - 20 - mPosX + aAimOffsetX;
        aHeadReanim->SetPosition(squashX, mPosY - 21.0f + aPosY + aBodyYOffset);
        
        if (mPhaseCounter == 2)
        {
            int aTargetColumn = mSquashHeadColumn == -1 ? mBoard->PixelToGridXKeepOnBoard(aDestX + 40, mY) : mSquashHeadColumn;
            unsigned int aDamageRangeFlags = 13U | (mMindControlled ? 0U : (1U << DamageRangeFlags::DAMAGES_ONLY_MINDCONTROLLED));
            bool aHasZombieTarget = false;
            if (!mMindControlled)
            {
                Zombie* aZombie = nullptr;
                while (mBoard->IterateZombies(aZombie))
                {
                    if (aZombie->mRow == mRow && mBoard->PixelToGridXKeepOnBoard(aZombie->ZombieTargetLeadX(0.0f), aZombie->mY) == aTargetColumn && aZombie->EffectedByDamage(aDamageRangeFlags))
                    {
                        aHasZombieTarget = true;
                        break;
                    }
                }
            }

            if (mMindControlled || aHasZombieTarget)
            {
                Zombie* aZombie = nullptr;
                while (mBoard->IterateZombies(aZombie))
                {
                    if (aZombie->mRow == mRow && mBoard->PixelToGridXKeepOnBoard(aZombie->ZombieTargetLeadX(0.0f), aZombie->mY) == aTargetColumn && aZombie->EffectedByDamage(aDamageRangeFlags))
                        aZombie->TakeDamage(1800, 18U | (1U << DamageFlags::DAMAGE_SQUISH_ON_HIT));
                }
            }
            else
            {
                SquishAllInSquare(aTargetColumn, mRow, ZombieAttackType::ATTACKTYPE_CHEW);

                if (!mMindControlled && mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_PLANT_ZOMBIES && aTargetColumn == 0)
                {
                    GridItem* aBrain = mBoard->GetGridItemAt(GridItemType::GRIDITEM_IZOMBIE_BRAIN, 0, mRow);
                    if (aBrain != nullptr && !aBrain->mDead &&
                        aBrain->mGridItemState != GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED &&
                        mSquashHeadLandX == (int)aBrain->mPosX)
                    {
                        mBoard->mChallenge->IZombieSquishBrain(aBrain);
                    }
                }

                // 2026-12-11 坟墓模式: 倭瓜僵尸砸下来时同样能砸毁墓碑.
                if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
                {
                    GridItem* aGraveStone = mBoard->GetGraveStoneAt(aTargetColumn, mRow);
                    if (aGraveStone != nullptr)
                    {
                        // 复用冰车的整碑碎裂与碎裂声；落地撞击声由下方原有逻辑播放。
                        aGraveStone->BreakGraveStone(true, true);
                    }
                }
            }
        }

        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SQUASH_DONE_FALLING;
            mPhaseCounter = 100;
            mSquashHeadZombieID = ZombieID::ZOMBIEID_NULL;
            mSquashHeadLandX = -1;

            mBoard->ShakeBoard(1, 4);
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);

            // 泳池黑夜: 参考植物倭瓜砸进水里 —— 溅水花 + 落水音, 倭瓜直接没入水里消失(不再像砸在平地上)
            if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
                mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
            {
                mApp->AddReanimation(mX - 11.0f, mY + 20.0f, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
                mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
                mApp->PlaySample(SOUND_ZOMBIESPLASH);

                Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
                if (aHeadReanim != nullptr)
                    aHeadReanim->ReanimationDie();
                mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;

                TakeDamage(1800, 9U);
                return;
            }
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING)
    {

        if (mPhaseCounter == 0)
        {
            Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
            if (aHeadReanim)
                aHeadReanim->ReanimationDie();
            mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;

            TakeDamage(1800, 9U);
        }
    }
}

//0x527F20
void Zombie::BobsledCrash()
{
    mAltitude = 0.0f;
    mZombieRect = Rect(36, 0, 42, 115);
    mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
    mPhaseCounter = BOBSLED_CRASH_TIME;
    StartWalkAnim(0);

    Reanimation* aLeaderReanim = mApp->ReanimationGet(mBodyReanimID);
    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {
        Zombie* aFollowerZombie = mBoard->ZombieGet(mFollowerZombieID[i]);
        aFollowerZombie->mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
        aFollowerZombie->mPhaseCounter = BOBSLED_CRASH_TIME;
        aFollowerZombie->mPosY = GetPosYBasedOnRow(mRow);
        aFollowerZombie->mAltitude = 0.0f;
        aFollowerZombie->StartWalkAnim(0);

        Reanimation* aFollowerReanim = mApp->ReanimationGet(aFollowerZombie->mBodyReanimID);
        if (aFollowerReanim)
        {
            aFollowerZombie->mVelX = mVelX;
            aFollowerReanim->mAnimTime = RandRangeFloat(0.0f, 1.0f);
            aFollowerReanim->mAnimRate = aLeaderReanim->mAnimRate;
        }
    }
}

//0x528050
void Zombie::UpdateZombieBobsled()
{
    if (!IsOnBoard())
        return;

    if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
    {
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            if (GetBobsledPosition() == 0)
            {
                for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
                {
                    Zombie* aZombie = mBoard->ZombieGet(mFollowerZombieID[i]);
                    aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
                    mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
                    aZombie->PickRandomSpeed();
                }
                PickRandomSpeed();
            }
        }
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING)
    {
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BOBSLED_BOARDING;
            PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
        }
    }
    else
    {
        if (mZombiePhase != ZombiePhase::PHASE_BOBSLED_BOARDING)
            return;

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aCounter = aBodyReanim->mAnimTime * 50.0f;
        int aPosition = GetBobsledPosition();
        if (aPosition == 1 || aPosition == 3)
        {
            mAltitude = TodAnimateCurveFloat(0, 50, aCounter, 8.0f, 18.0f, TodCurves::CURVE_LINEAR);
        }
        else
        {
            mAltitude = TodAnimateCurveFloat(0, 50, aCounter, -9.0f, 18.0f, TodCurves::CURVE_LINEAR);
        }
    }

    if (!(gPvzToolkitBridge.flags & TK_CHEAT_NO_ICE_TRAIL))
        mBoard->mIceTimer[mRow] = max(500, mBoard->mIceTimer[mRow]);
    if (mPosX + 10.0f < mBoard->mIceMinX[mRow] && GetBobsledPosition() == 0)
    {
        TakeDamage(6, 8U);
    }
}

//0x528240
void Zombie::DiggerLoseAxe()
{
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE;
        mPhaseCounter = 200;
        SetAnimRate(0.0f);
        UpdateAnimSpeed();
        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, nullptr);
        StopZombieSound();
    }

    mHasObject = false;
    ReanimShowTrack("Zombie_digger_pickaxe", RENDER_GROUP_HIDDEN);
    ReanimShowTrack("Zombie_digger_dirt", RENDER_GROUP_HIDDEN);
}

//0x528310
void Zombie::UpdateZombieDigger()
{
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        if (mPosX < 10.0f)
        {
            mAltitude = -120.0f;
            mZombiePhase = ZombiePhase::PHASE_DIGGER_RISING;
            mPhaseCounter = 130;
            PlayZombieReanim("anim_drill", ReanimLoopType::REANIM_LOOP, 0, 20.0f);

            mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
            mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
            AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, nullptr);
            StopZombieSound();

            mApp->AddTodParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
            Reanimation* aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1, ReanimationType::REANIM_DIGGER_DIRT);
            aDirtReanim->mAnimRate = 24.0f;
            mBoard->mDiggerHasReachLeftSide = true;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING)
    {
        if (mPhaseCounter > 40)
        {
            mAltitude = TodAnimateCurve(130, 40, mPhaseCounter, -120, 20, TodCurves::CURVE_EASE_OUT);
        }
        else
        {
            mAltitude = TodAnimateCurve(30, 0, mPhaseCounter, 20, 0, TodCurves::CURVE_EASE_IN);
        }
        
        if (mPhaseCounter == 30)
        {
            PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
        }
        
        if (mPhaseCounter == 0)
        {
            mAltitude = 0.0f;
            mZombiePhase = ZombiePhase::PHASE_DIGGER_STUNNED;
            PlayZombieReanim("anim_dizzy", ReanimLoopType::REANIM_LOOP, 10, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE)
    {
        if (mPhaseCounter == 150)
        {
            AddAttachedReanim(23, 93, ReanimationType::REANIM_ZOMBIE_SURPRISE);
        }

        if (mPhaseCounter == 0)
        {
            mAltitude = -120.f;
            mZombiePhase = ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE;
            mPhaseCounter = 130;
            PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);

            mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
            mApp->AddTodParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
            Reanimation* aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1, ReanimationType::REANIM_DIGGER_DIRT);
            aDirtReanim->mAnimRate = 24.0f;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE)
    {
        if (mPhaseCounter > 40)
        {
            mAltitude = TodAnimateCurve(130, 40, mPhaseCounter, -120, 20, TodCurves::CURVE_EASE_OUT);
        }
        else
        {
            mAltitude = TodAnimateCurve(30, 0, mPhaseCounter, 20, 0, TodCurves::CURVE_EASE_IN);
        }
        
        if (mPhaseCounter == 30)
        {
            PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
        }
        
        if (mPhaseCounter == 0)
        {
            mAltitude = 0.0f;
            mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE;
            StartWalkAnim(20);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 1)
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING;
            StartWalkAnim(20);
        }
    }
}

// 泳池黑夜: 当前舞王小队是否还有成员在这一行。
// 只把"被大蒜换行清空"的行排除出边缘等待; 伴舞被击杀而空出的行仍按原规则等待补召唤。
static bool IZombiePoolNightDancerTeamInRow(Zombie* theLeader, int theRow)
{
    if (theLeader == nullptr)
        return false;
    if (!theLeader->IsDeadOrDying() && theLeader->mRow == theRow)
        return true;

    for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
    {
        Zombie* aBackup = theLeader->mBoard->ZombieTryToGet(theLeader->mFollowerZombieID[i]);
        if (aBackup != nullptr && !aBackup->IsDeadOrDying() && aBackup->mRow == theRow)
            return true;
    }
    return false;
}

// 某个缺失/垂死伴舞的槽位是否会按原版规则补到指定行。
// 大蒜空行随后出现待补召唤时也必须恢复等待, 不能在补召唤延迟期间提前离场。
static bool IZombiePoolNightDancerTeamFull(Zombie* theLeader);

// 泳池黑夜: 竖直(上/下)方向是否已有伴舞在场。
// 竖直方向共用同一个编号(1/2 里当前可用的那个); 舞王换行后竖直方向可能翻转,
// 但已经在场的那只不换编号、不重复召唤, 只有真的缺了才按当前行可用的方向补。
static bool IZombiePoolNightDancerVerticalAlive(Zombie* theLeader)
{
    for (int i = 0; i < 2; i++)
    {
        Zombie* aBackup = theLeader->mBoard->ZombieTryToGet(theLeader->mFollowerZombieID[i]);
        if (aBackup != nullptr && !aBackup->IsDeadOrDying())
            return true;
    }
    return false;
}

static bool IZombiePoolNightDancerWillSummonInRow(Zombie* theLeader, int theRow)
{
    // 队伍已满(本行可用槽位都用完)时不会再有补召唤, 不能把它算作"还会来人",
    // 否则舞王会以为还有伴舞要来而一直停在左侧.
    if (IZombiePoolNightDancerTeamFull(theLeader))
        return false;

    bool aVerticalAlive = IZombiePoolNightDancerVerticalAlive(theLeader);

    for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
    {
        Zombie* aBackup = theLeader->mBoard->ZombieTryToGet(theLeader->mFollowerZombieID[i]);
        if (aBackup != nullptr && !aBackup->IsDeadOrDying())
            continue;

        // 竖直编号已有成员时不会再补竖直方向, 预测必须与 SummonBackupDancers 一致.
        if ((i == 0 || i == 1) && aVerticalAlive)
            continue;

        int aSummonRow = theLeader->mRow;
        if (i == 0)
            aSummonRow--;
        else if (i == 1)
            aSummonRow++;
        if (aSummonRow != theRow)
            continue;

        if ((i == 0 || i == 1) &&
            !theLeader->mBoard->RowCanHaveZombieType(aSummonRow, ZombieType::ZOMBIE_BACKUP_DANCER, theLeader->mFromWave))
            continue;
        if (i == 2 && theLeader->mX < 100)
            continue;
        if (i == 3 && theLeader->mMindControlled && theLeader->mX > 700)
            continue;
        return true;
    }
    return false;
}

// 泳池黑夜: 舞王当前行理论上能有多少个伴舞。
// 相邻行是水路/越界时, 那个槽位永远召唤不出来(SummonBackupDancer 会被 RowCanHaveZombieType 拒绝),
// 所以可用数量 = 同行前后两个 + 可用的相邻行; 泳池陆地行通常是 3(一侧是水路)而不是 4.
static int IZombiePoolNightDancerSlotCapacity(Zombie* theLeader)
{
    int aCapacity = 2;
    if (theLeader->mBoard->RowCanHaveZombieType(theLeader->mRow - 1, ZombieType::ZOMBIE_BACKUP_DANCER, theLeader->mFromWave))
        aCapacity++;
    if (theLeader->mBoard->RowCanHaveZombieType(theLeader->mRow + 1, ZombieType::ZOMBIE_BACKUP_DANCER, theLeader->mFromWave))
        aCapacity++;
    return aCapacity;
}

// 泳池黑夜: 当前还活着的伴舞数量(召唤中未死亡的也算).
static int IZombiePoolNightDancerAliveBackupCount(Zombie* theLeader)
{
    int aCount = 0;
    for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
    {
        Zombie* aBackup = theLeader->mBoard->ZombieTryToGet(theLeader->mFollowerZombieID[i]);
        if (aBackup != nullptr && !aBackup->IsDeadOrDying())
            aCount++;
    }
    return aCount;
}

// 泳池黑夜: 队伍已经达到本行可用槽位上限。
// 大蒜换行后槽位映射会变(原来读作水路的相邻行可能变成陆地行), 不加这条会多补出第 4 只伴舞。
static bool IZombiePoolNightDancerTeamFull(Zombie* theLeader)
{
    return IZombiePoolNightDancerAliveBackupCount(theLeader) >= IZombiePoolNightDancerSlotCapacity(theLeader);
}

//0x528760
ZombieID Zombie::SummonBackupDancer(int theRow, int thePosX)
{
    if (!mBoard->RowCanHaveZombieType(theRow, ZombieType::ZOMBIE_BACKUP_DANCER, mFromWave))
        return ZombieID::ZOMBIEID_NULL;

    Zombie* aZombie = mBoard->AddZombie(ZombieType::ZOMBIE_BACKUP_DANCER, mFromWave);
    if (aZombie == nullptr)
        return ZombieID::ZOMBIEID_NULL;

    aZombie->mPosX = thePosX;
    aZombie->mPosY = GetPosYBasedOnRow(theRow);
    aZombie->SetRow(theRow);
    aZombie->mX = (int)aZombie->mPosX;
    aZombie->mY = (int)aZombie->mPosY;

    aZombie->mAltitude = ZOMBIE_BACKUP_DANCER_RISE_HEIGHT;
    aZombie->mZombiePhase = ZombiePhase::PHASE_DANCER_RISING;
    aZombie->mPhaseCounter = 150;
    aZombie->mRelatedZombieID = mBoard->ZombieGetID(this);
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
    {
        // 这行已有新伴舞负责, 取消此前因大蒜清空而留下的跳过标记。
        mPoolNightDancerEmptyRows &= ~(1U << theRow);
    }

    aZombie->SetAnimRate(0.0f);
    aZombie->mMindControlled = mMindControlled;

    int aParticleX = (int)aZombie->mPosX + 60;
    int aParticleY = (int)aZombie->mPosY + 110;
    if (aZombie->IsOnHighGround())
    {
        aParticleY -= HIGH_GROUND_HEIGHT;
    }
    int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
    mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_DANCER_RISE);
    mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);

    return mBoard->ZombieGetID(aZombie);
}

//0x528970
void Zombie::SummonBackupDancers()
{
    if (!mHasHead)
        return;

    // 泳池黑夜: 队伍固定为"左 / 右 / 竖直方向"三只(竖直方向 = 当前行唯一可用的相邻陆地行).
    // 编号不随舞王换行改变: 左/右永远在舞王左右, 竖直方向共用同一个编号;
    // 缺失时按缺失的那个方向补, 竖直方向若已翻转则补到当前行可用的那一侧.
    bool aIsPoolNight = mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT;
    int aCapacity = aIsPoolNight ? IZombiePoolNightDancerSlotCapacity(this) : NUM_BACKUP_DANCERS;
    int aExisting = aIsPoolNight ? IZombiePoolNightDancerAliveBackupCount(this) : 0;
    bool aVerticalAlive = aIsPoolNight ? IZombiePoolNightDancerVerticalAlive(this) : true;

    for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
        if (aZombie == nullptr || aZombie && aZombie->IsDeadOrDying())
        {
            if (aIsPoolNight && aExisting >= aCapacity)
                break;

            if (aIsPoolNight && (i == 0 || i == 1) && aVerticalAlive)
                continue;

            int aRow, aPosX;
            switch (i)
            {
            case 0:     aRow = mRow - 1;    aPosX = mPosX;          break;
            case 1:     aRow = mRow + 1;    aPosX = mPosX;          break;
            case 2:     aRow = mRow;        aPosX = mPosX - 100;    break;
            case 3:     aRow = mRow;        aPosX = mPosX + 100;    break;
            default:    TOD_ASSERT();                               break;
            }

            mFollowerZombieID[i] = SummonBackupDancer(aRow, aPosX);
            if (aIsPoolNight && mFollowerZombieID[i] != ZombieID::ZOMBIEID_NULL)
            {
                aExisting++;
                if (i == 0 || i == 1)
                    aVerticalAlive = true;
            }
        }
    }
}

//0x528A50
bool Zombie::NeedsMoreBackupDancers()
{
    // 泳池黑夜: 队伍已满(本行可用槽位都占满)时不再补召唤, 否则大蒜换行后会多出第 4 只.
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && IZombiePoolNightDancerTeamFull(this))
        return false;

    for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
        if (aZombie == nullptr)
        {
            if (i == 0 && !mBoard->RowCanHaveZombieType(mRow - 1, ZombieType::ZOMBIE_BACKUP_DANCER, mFromWave))
            {
                continue;
            }

            if (i == 1 && !mBoard->RowCanHaveZombieType(mRow + 1, ZombieType::ZOMBIE_BACKUP_DANCER, mFromWave))
            {
                continue;
            }

            if (i == 2 && mX < 100)
            {
                continue;
            }

            if (i == 3 && mMindControlled && mX > 700)
            {
                continue;
            }

            return true;
        }
    }

    return false;
}

//0x528B00
void Zombie::PlayZombieReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;

    aBodyReanim->PlayReanim(theTrackName, theLoopType, theBlendTime, theAnimRate);
    if (theAnimRate != 0.0f)
    {
        mOriginalAnimRate = theAnimRate;
    }
    UpdateAnimSpeed();
}

//0x528B80
//0x528B80
// GOTY @Patoke: 0x539210
void Zombie::UpdateZombieBackupDancer()
{
    if (mIsEating)
        return;

    if (mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
    {
        mAltitude = TodAnimateCurve(150, 0, mPhaseCounter, ZOMBIE_BACKUP_DANCER_RISE_HEIGHT, 0, TodCurves::CURVE_LINEAR);

        if (mPhaseCounter != 0)
            return;

        if (IsOnHighGround())
        {
            mAltitude = HIGH_GROUND_HEIGHT;
        }
    }

    ZombiePhase aDancerPhase = GetDancerPhase();
    if (aDancerPhase != mZombiePhase)
    {
        switch (aDancerPhase)
        {
        case ZombiePhase::PHASE_DANCER_DANCING_LEFT:
        {
            mZombiePhase = aDancerPhase;
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
            break;
        }
        case ZombiePhase::PHASE_DANCER_WALK_TO_RAISE:
            mZombiePhase = aDancerPhase;
            PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
            mApp->ReanimationTryToGet(mBodyReanimID)->mAnimTime = 0.6f;
            break;
        case ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1:
        case ZombiePhase::PHASE_DANCER_RAISE_LEFT_2:
#ifndef _HAS_NEW_DANCERS
        case ZombiePhase::PHASE_DANCER_RAISE_LEFT_1:
        case ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2:
#endif
            mZombiePhase = aDancerPhase;
            PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
            break;
        default:
            break;
        }
    }
}

//0x528CA0
// GOTY @Patoke: 0x539360
void Zombie::UpdateZombieDancer()
{
    if (mIsEating)
        return;

    if (mSummonCounter > 0)
    {
        mSummonCounter--;
        if (mSummonCounter == 0)
        {
            if (GetDancerFrame() == 12 && mHasHead && mPosX < 700.0f)
            {
                mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT;
                PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
            }
            else
            {
                mSummonCounter = 1;
            }
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
    {
        if (mHasHead && mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS;
            PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
            PickRandomSpeed();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS || mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS && mBoard->CountZombiesOnScreen() <= 15)
            {
                mApp->PlayFoley(FoleyType::FOLEY_DANCER);
            }

            SummonBackupDancers();
            mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD;
            mPhaseCounter = 200;
        }
    }
    else
    {
        if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD)
        {
            if (mPhaseCounter != 0)
                return;

            // 召唤收手后先原地定住 10 帧再起步: 位置速度来自当前动画 _ground 轨道的瞬时速度,
            // 如果收手当帧就切走路, 姿势还在 blend 阶段位置就已经在走, 看起来就是整队往左滑
            // 一小段(约 0.2 格). 这里先把走路动画播上(让姿势开始混合), 但相位再保持"收手"状态
            // 10 帧——该状态在原版整队逻辑里速度=0, 队伍不动; 混合完成后再真正切到走路相位.
            Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
            bool aBlendDone = (aBodyReanim == nullptr) || aBodyReanim->mAnimTime < 0.5f;

            if (!aBlendDone)
            {
                PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 18.0f);

                for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
                {
                    Zombie* aDancer = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
                    if (aDancer && !aDancer->IsDeadOrDying() && !aDancer->IsImmobilizied() && !aDancer->mIsEating)
                    {
                        aDancer->PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
                    }
                }

                mPhaseCounter = 10;
                return;
            }

            // 混合完成: 正式切到走路相位, 舞王和伴舞同时开始移动
            for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
            {
                Zombie* aDancer = mBoard->ZombieTryToGet(mFollowerZombieID[i]);

                if (aDancer && !aDancer->IsDeadOrDying() && !aDancer->IsImmobilizied() && !aDancer->mIsEating)
                {
                    aDancer->mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
                }
            }

            mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
        }

        ZombiePhase aDancerPhase = GetDancerPhase();
        if (aDancerPhase != mZombiePhase)
        {
            switch (aDancerPhase)
            {
            case ZombiePhase::PHASE_DANCER_DANCING_LEFT:
            {
                mZombiePhase = aDancerPhase;
                PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
                break;
            }
            case ZombiePhase::PHASE_DANCER_WALK_TO_RAISE:
                mZombiePhase = aDancerPhase;
                PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
                mApp->ReanimationTryToGet(mBodyReanimID)->mAnimTime = 0.6f;
                break;
            
            case ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1:
            case ZombiePhase::PHASE_DANCER_RAISE_LEFT_2:
#ifndef _HAS_NEW_DANCERS
            case ZombiePhase::PHASE_DANCER_RAISE_LEFT_1:
            case ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2:
#endif
                mZombiePhase = aDancerPhase;
                PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
                break;
            default:
                break;
            }
        }

        if (mHasHead && mSummonCounter == 0 && NeedsMoreBackupDancers())
        {
            mSummonCounter = 100;
        }
    }
}

//0x528EC0
void Zombie::UpdateZombieRiseFromGrave()
{
    if (mInPool)
    {
        mAltitude = TodAnimateCurve(50, 0, mPhaseCounter, -150, -40, TodCurves::CURVE_LINEAR) * mScaleZombie;
    }
    else
    {
        mAltitude = TodAnimateCurve(50, 0, mPhaseCounter, -200, 0, TodCurves::CURVE_LINEAR);
    }

    if (mPhaseCounter == 0)
    {
        UpdateAnimSpeed();
        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;

        if (IsOnHighGround())
        {
            mAltitude = HIGH_GROUND_HEIGHT;
        }

        if (mInPool)
        {
            ReanimIgnoreClipRect("Zombie_duckytube", true);
            ReanimIgnoreClipRect("Zombie_whitewater", true);
            ReanimIgnoreClipRect("Zombie_whitewater2", true);
            ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
            ReanimIgnoreClipRect("Zombie_innerarm3", true);
        }
    }
}

void Zombie::DragUnder()
{
    mZombieHeight = ZombieHeight::HEIGHT_DRAGGED_UNDER;
    StopEating();
    //DropHelm(0U);
    //DropShield(0U);
    DropFlag();
    ReanimReenableClipping();
}


//0x528F70
bool Zombie::ZombiquariumFindClosestBrain()
{
    if (mBoard->HasLevelAwardDropped() || mBodyHealth > 150)
        return false;

    GridItem* aBrainClosest = nullptr;
    float aDistanceClosest = 0.0f;
    GridItem* aGridItem = nullptr;
    while (mBoard->IterateGridItems(aGridItem))
    {
        if (aGridItem->mGridItemType == GridItemType::GRIDITEM_BRAIN && aGridItem->mGridItemCounter >= 15)
        {
            float aDistance = Distance2D(aGridItem->mPosX + 15.0f, aGridItem->mPosY + 15.0f, mPosX + 50.0f, mPosY + 40.0f);
            if (aBrainClosest == nullptr || aDistance < aDistanceClosest)
            {
                aDistanceClosest = aDistance;
                aBrainClosest = aGridItem;
            }
        }
    }

    if (aBrainClosest)
    {
        if (aDistanceClosest < 50.0f)
        {
            aBrainClosest->GridItemDie();
            mApp->PlayFoley(FoleyType::FOLEY_SLURP);

            mBodyHealth += 200;
            if (mBodyHealth > mBodyMaxHealth)
            {
                mBodyHealth = mBodyMaxHealth;
            }

            PlayZombieReanim("anim_aquarium_bite", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BITE;
            mPhaseCounter = 200;
            return false;
        }

        float aRangeY = aBrainClosest->mPosY + 15.0f - (mPosY + 40.0f);
        float aRangeX = aBrainClosest->mPosX + 15.0f - (mPosX + 50.0f);
        mVelZ = atan2(aRangeY, aRangeX);
        if (mVelZ < 0.0f)
        {
            mVelZ += PI * 2;
        }

        mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
        return true;
    }

    return false;
}

//0x5291E0
void Zombie::UpdateZombiquarium()
{
    if (IsDeadOrDying())
        return;

    float& num2 = mVelX;
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE)
    {
        if (aBodyReanim->mLoopCount > 0)
        {
            float aAnimRate = RandRangeFloat(8.0f, 10.0f);
            PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 20, aAnimRate);

            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
            mPhaseCounter = 100;
        }
    }
    else if (!ZombiquariumFindClosestBrain() && mPhaseCounter == 0)
    {
        int aPhaseHit = Rand(7);
        if (aPhaseHit <= 4)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
            mVelZ = RandRangeFloat(0.0f, PI * 2);
            mPhaseCounter = RandRangeInt(300, 1000);
            aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
        }
        //else if (aPhaseHit == 4)
        //{
        //    mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
        //    mVelZ = PI * 1.5f;
        //    mPhaseCounter = RandRangeInt(300, 1000);
        //    aBodyReanim->mAnimRate = RandRangeFloat(8.0f, 10.0f);
        //}
        else if (aPhaseHit == 5)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
            mVelZ = 0.0f;
            mPhaseCounter = RandRangeInt(300, 1000);
            aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
        }
        else
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
            mVelZ = PI;
            mPhaseCounter = RandRangeInt(300, 1000);
            aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
        }
    }

    float aVelX = cos(mVelZ);
    float aVelY = sin(mVelZ);
    bool aIsOutOfBounds = false;
    if (mPosX < 0.0f && aVelX < 0.0f)
    {
        aIsOutOfBounds = true;
    }
    else if (mPosX > 680.0f && aVelX > 0.0f)
    {
        aIsOutOfBounds = true;
    }
    else if (mPosY < 100.0f && aVelY < 0.0f)
    {
        aIsOutOfBounds = true;
    }
    else if (mPosY > 400.0f && aVelY > 0.0f)
    {
        aIsOutOfBounds = true;
    }

    float aMaxSpeed = 0.5f;
    if (aIsOutOfBounds)
    {
        aMaxSpeed = mVelX * 0.3f;
        mPhaseCounter = min(100, mPhaseCounter);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL)
    {
        aMaxSpeed = 0.5f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH)
    {
        if (mPosX < 200.0f && aVelX < 0.0f)
        {
            mVelZ = 0.0f;
        }

        if (mPosX > 550.0f || aVelX > 0.0f)
        {
            mVelZ = PI;
        }

        aMaxSpeed = 0.3f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT || mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE)
    {
        aMaxSpeed = 0.05f;
    }

    mVelX = min(aMaxSpeed, mVelX + 0.01f);
    aVelX *= mVelX;
    aVelY *= mVelX;
    mPosX += aVelX;
    mPosY += aVelY;

    if (!mBoard->HasLevelAwardDropped())
    {
        if (mSummonCounter > 0)
        {
            mSummonCounter--;
            if (mSummonCounter <= 100)
            {
                int aFlashCountdown = TodAnimateCurve(100, 0, mSummonCounter, 0, 30, TodCurves::CURVE_LINEAR);
                mJustGotShotCounter = max(mJustGotShotCounter, aFlashCountdown);
            }

            if (mSummonCounter == 0)
            {
                mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
                mBoard->AddCoin(mX + 50, mY + 40, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
                mSummonCounter = RandRangeInt(1000, 1500);
            }
        }

        if (mZombieAge % 100 == 0)
        {
            TakeDamage(10, 8U);
            if (IsDeadOrDying())
            {
                mApp->PlaySample(SOUND_ZOMBAQUARIUM_DIE);
            }
        }
    }
}

//0x5295F0
void Zombie::UpdateZombiePool()
{
    if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
    {
        mAltitude++;
        if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
        {
            mAltitude++;
        }

        if (mAltitude >= 0.0f)
        {
            mAltitude = 0.0f;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
            mInPool = false;
        }
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL)
    {
        mAltitude--;
        int aDepth = -40 * mScaleZombie;
        if (mZombieType == ZombieType::ZOMBIE_BALLOON 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
            || mZombieType == ZombieType::ZOMBIE_PROPELLER
#endif
            )
        {
            if (mAltitude <= aDepth / 2) {
                if (mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING || mZombiePhase == ZombiePhase::PHASE_BALLOON_WALKING 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
                    || mZombiePhase == ZombiePhase::PHASE_PROPELLER_WALKING
#endif
                    ) {
                    PoolSplash(true);
                    DieWithLoot();
                }
            }
        }
        else if (mAltitude <= aDepth)
        {
            mAltitude = aDepth;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
            // 泳池黑夜: 巨人可以放在水里, 可能刚入水就开始抡锤子/投小鬼(甚至砸第一个植物时还在下沉).
            // 入水结束这里如果无条件切走路动作, 会把正在播的砸击动画打断: 表现为"先抡起锤子,
            // 突然又恢复成没举锤的样子, 然后原地滑步"(相位还是 SMASHING, 位置被 ZombieNotWalking 卡住).
            // 只在确实处于走路状态时才切回走路动画.
            if (!ZombieNotWalking())
            {
                StartWalkAnim(0);
            }
        }
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
    {
        mAltitude--;
    }
}

// 泳池黑夜: Challenge 放进水路后拖下水的僵尸(矿工/投篮车/冰车/巨人/舞王), 从水面开始强制下沉.
// 只做"下沉 + 沉到足够深后消失", 不再执行任何类型逻辑(否则矿工会继续挖、冰车继续开、巨人继续相位).
// 由 mPoolNightDrown 标记驱动, 与其它模式/缠绕水草造成的 HEIGHT_DRAGGED_UNDER 完全分开.
void Zombie::UpdatePoolNightDrown()
{
    StopEating();
    mVelX = 0.0f;
    mInPool = true;
    if (mZombiePhase != ZombiePhase::PHASE_ZOMBIE_NORMAL)
    {
        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
        // 矿工默认在播"挖掘"动作(该动作里身体大部分帧是隐藏的), 下沉过程会看不见人; 换成走路动作才能看到它沉下去
        if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
        }
    }
    if (mZombieHeight != ZombieHeight::HEIGHT_DRAGGED_UNDER)
    {
        mZombieHeight = ZombieHeight::HEIGHT_DRAGGED_UNDER;
    }

    mAltitude--;
    if (mAltitude <= -150.0f)
    {
        PoolSplash(false);
        DieWithLoot();
    }
}

//0x5296E0
void Zombie::UpdateZombieHighGround()
{
    if (mZombieType == ZombieType::ZOMBIE_POGO)
        return;

    if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND)
    {
        mAltitude++;
        if (mAltitude >= HIGH_GROUND_HEIGHT)
        {
            mAltitude = HIGH_GROUND_HEIGHT;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
        }
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
    {
        mAltitude--;
        if (mAltitude <= 0.0f)
        {
            mAltitude = 0.0f;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
            mOnHighGround = false;
        }
    }
}

//0x529770
void Zombie::UpdateZombieFalling()
{
    mAltitude--;
    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
    {
        mAltitude--;
    }

    int aGroundHeight = 0;
    if (IsOnHighGround())
    {
        aGroundHeight = HIGH_GROUND_HEIGHT;
    }
    if (mAltitude <= aGroundHeight)
    {
        mAltitude = aGroundHeight;
        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    }
}

//0x5297F0
void Zombie::OverrideParticleScale(TodParticleSystem* aParticle)
{
    if (aParticle)
    {
        aParticle->OverrideScale(nullptr, mScaleZombie);
    }
}

//0x529810
void Zombie::OverrideParticleColor(TodParticleSystem* aParticle)
{
    if (aParticle)
    {
        if (mMindControlled)
        {
            aParticle->OverrideColor(nullptr, ZOMBIE_MINDCONTROLLED_COLOR);
            aParticle->OverrideExtraAdditiveDraw(nullptr, true);
        }
        else if (mChilledCounter > 0 || mIceTrapCounter > 0)
        {
            aParticle->OverrideColor(nullptr, Color(75, 75, 255, 255));
            aParticle->OverrideExtraAdditiveDraw(nullptr, true);
        }
    }
}

//0x529870
void Zombie::DropFlag()
{
    if (mZombieType != ZombieType::ZOMBIE_FLAG || !mHasObject)
        return;

    mApp->RemoveReanimation(mSpecialHeadReanimID);
    ReanimShowPrefix("anim_innerarm", RENDER_GROUP_NORMAL);
    ReanimShowTrack("Zombie_flaghand", RENDER_GROUP_HIDDEN);
    ReanimShowTrack("Zombie_innerarm_screendoor", RENDER_GROUP_HIDDEN);
    mHasObject = false;

    float aFlagPosX, aFlagPosY;
    GetTrackPosition("Zombie_flaghand", aFlagPosX, aFlagPosY);
    TodParticleSystem* aParticle = mApp->AddTodParticle(aFlagPosX + 6.0f - 16.75f, aFlagPosY - 45.0f - 18.025f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_FLAG);
    if (aParticle)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim)
        {
            aParticle->OverrideExtraAdditiveDraw(nullptr, aBodyReanim->mEnableExtraAdditiveDraw);
            aParticle->OverrideExtraAdditiveColor(nullptr, aBodyReanim->mExtraAdditiveColor);
        }

        for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
        {
            TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
            aEmitter->mSystemCenter.y += 63.025f;
            aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
        }


        if (GetBodyDamageIndex() == 2) {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIE_FLAGPOLE3);
        }
        else {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIE_FLAGPOLE1);
        }
        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);
    }
}

//0x529970
void Zombie::DropPole()
{
    if (mZombieType != ZombieType::ZOMBIE_POLEVAULTER)
        return;

    //ReanimShowPrefix("Zombie_polevaulter_innerarm", RENDER_GROUP_HIDDEN);
    //ReanimShowPrefix("Zombie_polevaulter_innerhand", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("Zombie_polevaulter_pole", RENDER_GROUP_HIDDEN);

    mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
    mZombieAttackRect = Rect(50, 0, 20, 115);
}

bool Zombie::CanLoseBodyParts()
{
    return 
        mZombieType != ZombieType::ZOMBIE_ZAMBONI && 
        mZombieType != ZombieType::ZOMBIE_BUNGEE &&
        mZombieType != ZombieType::ZOMBIE_CATAPULT && 
        mZombieType != ZombieType::ZOMBIE_GARGANTUAR && 
        mZombieType != ZombieType::ZOMBIE_REDEYE_GARGANTUAR && 
        mZombieType != ZombieType::ZOMBIE_BOSS && 
        mZombieHeight != ZombieHeight::HEIGHT_ZOMBIQUARIUM && 
        !IsFlying() && 
        !IsBobsledTeamWithSled() 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        && mZombieType != ZombieType::ZOMBIE_DOG
#endif
        ;
}

void Zombie::SetupReanimForLostHead()
{
    ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
}

//0x529A30
void Zombie::DropHead(unsigned int theDamageFlags)
{
    if (!CanLoseBodyParts() || !mHasHead)
        return;

    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
        mButterFilterEffect = FilterEffect::FILTER_EFFECT_NONE;
        UpdateAnimSpeed();
    }

    mHasHead = false;
    SetupReanimForLostHead();
    if (TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        return;
    }

    if (Zombie::IsZombotany(mZombieType) && mSpecialHeadReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aHeadReanim)
            aHeadReanim->ReanimationDie();

        mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
        return;
    }

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("anim_head1", aPosX, aPosY);
    }

    ParticleEffect aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEAD;
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
    {
        aEffect = ParticleEffect::PARTICLE_MOWERED_ZOMBIE_HEAD;
    }
    else if (mInPool)
    {
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEAD_POOL;
    }
    if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        aRenderOrder = mRenderOrder - 1;
    }
    if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER_HEAD;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        PogoBreak(0U);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_POGO_HEAD;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        ReanimShowPrefix("anim_hat", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("hat", RENDER_GROUP_HIDDEN);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_BALLOON_HEAD;
    }
    else if (mZombieType == ZombieType::ZOMBIE_FLAG)
    {
        DropFlag();
    }
    /*else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
    {
        DropJackInTheBox();
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        DiggerLoseAxe();
        DropDiggerAxe();
    }*/

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, aEffect);
    OverrideParticleColor(aParticle);
    OverrideParticleScale(aParticle);
    mHeadParticleID = mApp->ParticleGetID(aParticle);
    if (aParticle)
    {
        for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
        {
            TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
            if (mZombieType == ZombieType::ZOMBIE_POGO)
            {
                aEmitter->mSystemCenter.y += mAltitude;
            }
            aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
        }

        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim)
        {
            bool aExtraAdditiveDraw = false;
            Color aExtraAdditiveColor = Color::White;
            if (mMindControlled)
            {
                aExtraAdditiveColor = ZOMBIE_MINDCONTROLLED_COLOR;
                aExtraAdditiveDraw = true;
            }
            if (mChilledCounter > 0 || mIceTrapCounter > 0)
            {
                aExtraAdditiveColor = Color(75, 75, 255);
                aExtraAdditiveDraw = true;
            }
            
            aParticle->OverrideExtraAdditiveDraw(nullptr, aExtraAdditiveDraw);
            aParticle->OverrideExtraAdditiveColor(nullptr, aExtraAdditiveColor);
        }
       
        if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            // @Patoke: added new assets
            ReanimShowPrefix("Zombie_disco_chops", RENDER_GROUP_HIDDEN);
            ReanimShowPrefix("Zombie_disco_glasses", RENDER_GROUP_HIDDEN);
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDANCERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
        {
            // @Patoke: added new assets
            ReanimShowPrefix("Zombie_disco_chops", RENDER_GROUP_HIDDEN);
            ReanimShowPrefix("Zombie_backup_stash", RENDER_GROUP_HIDDEN);
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEBACKUPDANCERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEBOBSLEDHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_LADDER)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIELADDERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_IMP)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEIMPHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_FOOTBALL 
        #ifdef _HAS_NEW_GIGA_ZOMBIES
            || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
        #endif
            )
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEFOOTBALLHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEPOLEVAULTERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
        {
            aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_SNORKLE_HEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDIGGERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDOLPHINRIDERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_YETI)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEYETIHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEJACKBOXHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
        {
            aParticle->OverrideImage("Head", mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD ? IMAGE_ZOMBIENEWSPAPERMADHEAD : IMAGE_ZOMBIENEWSPAPERHEAD);
        }
    }

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (mBoard->mMustacheMode && aBodyReanim->TrackExists("Zombie_mustache"))
    {
        ReanimShowPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);

        TodParticleSystem* aMustacheParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_MUSTACHE);
        OverrideParticleColor(aMustacheParticle);
        OverrideParticleScale(aMustacheParticle);

        Image* aMustacheImage = aBodyReanim->GetImageOverride("Zombie_mustache");
        if (aMustacheParticle && aMustacheImage)
        {
            aMustacheParticle->OverrideExtraAdditiveDraw(nullptr, aBodyReanim->mEnableExtraAdditiveDraw);
            aMustacheParticle->OverrideExtraAdditiveColor(nullptr, aBodyReanim->mExtraAdditiveColor);
            aMustacheParticle->OverrideImage(nullptr, aMustacheImage);
        }
    }
    if (mBoard->mFutureMode)
    {
        Image* aHeadImage = aBodyReanim->GetImageOverride("anim_head1");
        int aFrame = -1;
        if (aHeadImage)
        {
            if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1)
            {
                aFrame = 0;
            }
            else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2)
            {
                aFrame = 1;
            }
            else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3)
            {
                aFrame = 2;
            }
            else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4)
            {
                aFrame = 3;
            }
        }

        if (aFrame != -1)
        {
            TodParticleSystem* aSunglassParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_SUNGLASS);
            OverrideParticleColor(aSunglassParticle);
            OverrideParticleScale(aSunglassParticle);
            if (aSunglassParticle)
            {
                aSunglassParticle->OverrideExtraAdditiveDraw(nullptr, aBodyReanim->mEnableExtraAdditiveDraw);
                aSunglassParticle->OverrideExtraAdditiveColor(nullptr, aBodyReanim->mExtraAdditiveColor);
                aSunglassParticle->OverrideFrame(nullptr, aFrame);
            }
        }
    }
    if (mBoard->mPinataMode && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_MOWERED)
    {
        TodParticleSystem* aPinataParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_PINATA);
        //OverrideParticleColor(aParticle);
        //OverrideParticleScale(aParticle);
    }

    mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}

void Zombie::SetupReanimForLostArm(unsigned int theDamageFlags)
{
    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_FOOTBALL:
#ifdef _HAS_NEW_GIGA_ZOMBIES
    case ZombieType::ZOMBIE_BLACK_FOOTBALL:
#endif
        ReanimShowPrefix("Zombie_football_leftarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_football_leftarm_hand", RENDER_GROUP_HIDDEN);
        break;
    case ZombieType::ZOMBIE_NEWSPAPER:
        ReanimShowTrack("Zombie_paper_hands", RENDER_GROUP_HIDDEN);
        ReanimShowTrack("Zombie_paper_leftarm_lower", RENDER_GROUP_HIDDEN);
        break;
    case ZombieType::ZOMBIE_POLEVAULTER:
        ReanimShowTrack("Zombie_polevaulter_outerarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowTrack("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
        break;
#ifdef _HAS_NEW_DANCERS
    case ZombieType::ZOMBIE_DANCER:
        ReanimShowTrack("Zombie_disco_outerarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowTrack("Zombie_disco_outerhand_point", RENDER_GROUP_HIDDEN);
        break;
    case ZombieType::ZOMBIE_BACKUP_DANCER:
        ReanimShowTrack("Zombie_disco_outerarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowTrack("Zombie_disco_outerhand", RENDER_GROUP_HIDDEN);
        break;
#endif
    default:
        ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
        break;
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + 45.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mBodyY + 78.0f;
    if (IsWalkingBackwards())
    {
        aPosX += 36.0f;
    }

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        switch (mZombieType)
        {
        case ZombieType::ZOMBIE_FOOTBALL:
#ifdef _HAS_NEW_GIGA_ZOMBIES
        case ZombieType::ZOMBIE_BLACK_FOOTBALL:
#endif
            GetTrackPosition("Zombie_football_leftarm_hand", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_football_leftarm_upper", IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_NEWSPAPER:
            GetTrackPosition("Zombie_paper_leftarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_paper_leftarm_upper", IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_POLEVAULTER:
            GetTrackPosition("Zombie_polevaulter_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_polevaulter_outerarm_upper", IMAGE_REANIM_ZOMBIE_POLEVAULTER_OUTERARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_BALLOON:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_BALLOON_OUTERARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_IMP:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_imp_outerarm_upper", IMAGE_REANIM_ZOMBIE_IMP_ARM1_BONE);
            break;
        case ZombieType::ZOMBIE_DIGGER:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_digger_outerarm_upper", IMAGE_REANIM_ZOMBIE_DIGGER_OUTERARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_BOBSLED:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
            GetTrackPosition("Zombie_jackbox_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_jackbox_outerarm_lower", IMAGE_REANIM_ZOMBIE_JACKBOX_OUTERARM_LOWER2);
            break;
        case ZombieType::ZOMBIE_SNORKEL:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_snorkle_outerarm_upper", IMAGE_REANIM_ZOMBIE_SNORKLE_OUTERARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_DOLPHIN_RIDER:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_DOLPHINRIDER_OUTERARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_POGO:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_POGO_OUTERARM_UPPER2);
            aBodyReanim->SetImageOverride("Zombie_pogo_stickhands", IMAGE_REANIM_ZOMBIE_POGO_STICKHANDS2);
            aBodyReanim->SetImageOverride("Zombie_pogo_stick", IMAGE_REANIM_ZOMBIE_POGO_STICKDAMAGE2);
            aBodyReanim->SetImageOverride("Zombie_pogo_stick2", IMAGE_REANIM_ZOMBIE_POGO_STICK2DAMAGE2);
            break;
        case ZombieType::ZOMBIE_FLAG:
        {
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2);

            Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
            if (aHeadReanim)
            {
                aHeadReanim->SetImageOverride("Zombie_flag", IMAGE_REANIM_ZOMBIE_FLAG3);
            }
            break;
        }
        case ZombieType::ZOMBIE_DANCER:
#ifdef _HAS_NEW_DANCERS
            // @Patoke: updated for new assets
            GetTrackPosition("Zombie_disco_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_disco_outerarm_upper", IMAGE_REANIM_ZOMBIE_DISCO_OUTERARM_UPPER2); // @Patoke: GOTY assets have different name
#else
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_Jackson_outerarm_upper", IMAGE_REANIM_ZOMBIE_JACKSON_OUTERARM_UPPER2);
#endif
            break;
        case ZombieType::ZOMBIE_BACKUP_DANCER:
#ifdef _HAS_NEW_DANCERS
            // @Patoke: updated for new assets
            GetTrackPosition("Zombie_disco_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_disco_outerarm_upper", IMAGE_REANIM_ZOMBIE_BACKUP_OUTERARM_UPPER2); // @Patoke: added call
#else
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
#endif
            break;
        case ZombieType::ZOMBIE_LADDER:
            GetTrackPosition("Zombie_outerarm_hand", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_ladder_outerarm_upper", IMAGE_REANIM_ZOMBIE_LADDER_OUTERARM_UPPER2);
            break;
        case ZombieType::ZOMBIE_YETI:
            GetTrackPosition("Zombie_outerarm_hand", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_yeti_outerarm_upper", IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_UPPER2);
            break;
        default:
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2);
            break;
        }
    }

    if (!mInPool && !TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        ParticleEffect aEffect = ParticleEffect::PARTICLE_ZOMBIE_ARM;
        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
        {
            aEffect = ParticleEffect::PARTICLE_MOWERED_ZOMBIE_ARM;
        }

        TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, aEffect);
        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);

        if (aParticle)
        {
            for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
            {
                TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
                aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
            }

            if (aBodyReanim)
            {
                bool aExtraAdditiveDraw = false;
                Color aExtraAdditiveColor = Color::White;
                if (mMindControlled)
                {
                    aExtraAdditiveColor = ZOMBIE_MINDCONTROLLED_COLOR;
                    aExtraAdditiveDraw = true;
                }
                if (mChilledCounter > 0 || mIceTrapCounter > 0)
                {
                    aExtraAdditiveColor = Color(75, 75, 255);
                    aExtraAdditiveDraw = true;
                }

                aParticle->OverrideExtraAdditiveDraw(nullptr, aExtraAdditiveDraw);
                aParticle->OverrideExtraAdditiveColor(nullptr, aExtraAdditiveColor);
            }

            switch (mZombieType)
            {
            case ZombieType::ZOMBIE_SNORKEL:
                aParticle->OverrideImage(nullptr, IMAGE_ZOMBIESNORKLEARM);
                break;
            case ZombieType::ZOMBIE_FOOTBALL:
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_HAND);
                break;
            case ZombieType::ZOMBIE_NEWSPAPER:
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_LOWER);
                break;
                // @Patoke: add cases
            case ZombieType::ZOMBIE_DANCER:
#ifdef _HAS_NEW_DANCERS
                ReanimShowTrack("Zombie_disco_outerarm_lower", RENDER_GROUP_HIDDEN);
                ReanimShowTrack("Zombie_disco_outerhand_point", RENDER_GROUP_HIDDEN);
                ReanimShowTrack("Zombie_disco_outerhand", RENDER_GROUP_HIDDEN);
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_DISCO_OUTERARM_HAND);
#else
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_JACKSON_OUTERARM_HAND);
#endif
                break;
            case ZombieType::ZOMBIE_BACKUP_DANCER:
#ifdef _HAS_NEW_DANCERS
                ReanimShowTrack("Zombie_disco_outerarm_lower", RENDER_GROUP_HIDDEN);
                ReanimShowTrack("Zombie_disco_outerhand", RENDER_GROUP_HIDDEN);
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BACKUP_INNERARM_HAND);
#else
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_DANCER_INNERARM_HAND);
#endif
                break;
            case ZombieType::ZOMBIE_BOBSLED:
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_HAND);
                break;
            case ZombieType::ZOMBIE_IMP:
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_IMP_ARM2);
                break;
            case ZombieType::ZOMBIE_YETI:
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_HAND);
                break;
            case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
                aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEJACKBOXARM);
                break;
            case ZombieType::ZOMBIE_DIGGER:
                aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDIGGERARM);
                break;
            case ZombieType::ZOMBIE_POLEVAULTER:
            case ZombieType::ZOMBIE_BALLOON:
            case ZombieType::ZOMBIE_DOLPHIN_RIDER:
            case ZombieType::ZOMBIE_POGO:
            case ZombieType::ZOMBIE_LADDER:
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND);
                break;
            }
        }
    }
}

//0x529EF0
void Zombie::DropArm(unsigned int theDamageFlags)
{
    if (!CanLoseBodyParts())
    {
        return;
    }
    if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_TRASHCAN || mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER || mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        return;
    }
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_READING
        )
    {
        return;
    }
    if (!mHasArm)
    {
        return;
    }

    mHasArm = false;
    SetupReanimForLostArm(theDamageFlags);
    mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}

//0x52A470
void Zombie::UpdateDamageStates(unsigned int theDamageFlags)
{
    if (mSquished)
        return; // 倭瓜压扁: 不掉头/掉臂/播放倒下动画

    if (!CanLoseBodyParts())
        return;

    if (mHasArm && mBodyHealth < 2 * mBodyMaxHealth / 3 && mBodyHealth > 0)
    {
        DropArm(theDamageFlags);
    }

    if (mHasHead && mBodyHealth < mBodyMaxHealth / 3)
    {
        DropHead(theDamageFlags);
        DropLoot();
        StopZombieSound();

        if (mBoard->HasLevelAwardDropped())
        {
            PlayDeathAnim(theDamageFlags);
        }

        if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
        {
            DieNoLoot();
        }
    }
}

//0x52A580
float Zombie::ZombieTargetLeadX(float theTime)
{
    float aSpeed = mVelX;
    if (mChilledCounter > 0)
    {
        aSpeed *= CHILLED_SPEED_FACTOR;
    }
    if (IsWalkingBackwards())
    {
        aSpeed = -aSpeed;
    }
    if (ZombieNotWalking())
    {
        aSpeed = 0.0f;
    }

    Rect aZombieRect = GetZombieRect();
    float aCurrentPosX = aZombieRect.mX + aZombieRect.mWidth / 2;
    float aDisplacementX = aSpeed * theTime;
    return aCurrentPosX - aDisplacementX;
}

//0x52A610
bool Zombie::ZombieNotWalking()
{
    if (mIsEating || IsImmobilizied())
    {
        return true;
    }

    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING || 
        mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING ||
        mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING || 
        mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING ||
        mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING || 
        mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
        mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING || 
        mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
        mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED || 
        mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM ||
        mZombieType == ZombieType::ZOMBIE_BUNGEE || 
        mZombieType == ZombieType::ZOMBIE_BOSS ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_WALK_TO_RAISE ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_2 ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2)
    {
        return true;
    }

    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        Zombie* aLeader = nullptr;
        if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            aLeader = this;
        }
        else
        {
            aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        }

        if (aLeader)
        {
            if (aLeader->IsImmobilizied() || aLeader->mIsEating ||
                aLeader->mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS ||
                aLeader->mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
                aLeader->mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD)
            {
                return true;
            }


            for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
            {
                Zombie* aDancer = mBoard->ZombieTryToGet(aLeader->mFollowerZombieID[i]);
                if (aDancer && !aDancer->IsDeadOrDying() && (aDancer->IsImmobilizied() || aDancer->mIsEating || aDancer->mZombiePhase == ZombiePhase::PHASE_DANCER_RISING))
                {
                    return true;
                }
            }
        }
    }

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (mZombieType == ZombieType::ZOMBIE_DOG_WALKER || mZombieType == ZombieType::ZOMBIE_DOG)
    {
        Zombie* aLeader = nullptr;
        if (mZombieType == ZombieType::ZOMBIE_DOG_WALKER)
        {
            aLeader = this;
        }
        else
        {
            aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        }

        if (aLeader && !aLeader->IsDeadOrDying())
        {
            if (aLeader->IsImmobilizied() || aLeader->mIsEating)
            {
                return true;
            }

            Zombie* aDog = mBoard->ZombieTryToGet(aLeader->mFollowerZombieID[0]);
            if (aDog && (aDog->IsImmobilizied() || aDog->mIsEating))
            {
                return true;
            }
        }
    }
#endif

    return false;
}

//0x52A7B0
void Zombie::UpdateZamboni()
{
    if (mPosX > 400.0f && !mFlatTires)
    {
        mVelX = TodAnimateCurveFloat(700, 300, mPosX, 0.25f, 0.05f, TodCurves::CURVE_LINEAR);
    }
    else if (mFlatTires && mVelX > 0.0005f)
    {
        mVelX -= 0.0005f;
    }

    int anIceX = mPosX + 118;
    if (mBoard->StageHasRoof())
    {
        anIceX = max(anIceX, 500);
    }
    else
    {
        anIceX = max(anIceX, 25);
    }
    if (anIceX < mBoard->mIceMinX[mRow])
    {
        mBoard->mIceMinX[mRow] = anIceX;
    }
    if (anIceX < 800)
    {
        mBoard->mIceTimer[mRow] = 3000;
        if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
        {
            mBoard->mIceTimer[mRow] = INT_MAX;
        }
    }

    // 2026-12-11 坟墓模式: 冰车碾到墓碑时把墓碑撞断, 并对自己造成伤害.
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE && !mFlatTires && !IsDeadOrDying())
    {
        GridItem* aGraveStone = FindGraveStoneTarget();
        if (aGraveStone != nullptr)
        {
            ZamboniBreakGraveStone(aGraveStone);
        }
    }
}

// 冰车/投篮车碾过被魅惑的僵尸: 车身与僵尸重叠约半格时才压扁, 在此之前魅惑僵尸照常啃车
void Zombie::CrushCharmedZombies()
{
    const int VEHICLE_CRUSH_OVERLAP = 40;

    if (mMindControlled || IsDeadOrDying() || mSquished)
        return;

    Rect aVehicleRect = GetZombieRect();
    Zombie* aZombie = nullptr;
    while (mBoard->IterateZombies(aZombie))
    {
        if (aZombie->mRow != mRow || !aZombie->mMindControlled || aZombie->mSquished || aZombie->IsDeadOrDying())
            continue;

        Rect aZombieRect = aZombie->GetZombieRect();
        int aOverlapX = min(aVehicleRect.mX + aVehicleRect.mWidth, aZombieRect.mX + aZombieRect.mWidth) - max(aVehicleRect.mX, aZombieRect.mX);
        if (aOverlapX < VEHICLE_CRUSH_OVERLAP)
            continue;

        aZombie->mNoSquishSound = true;
        aZombie->TakeDamage(1800, 18U | (1U << DamageFlags::DAMAGE_SQUISH_ON_HIT));
        aZombie->mNoSquishSound = false;
        if (!aZombie->mSquished)
            continue;

        // 额外播放小推车压过的效果: 碾过的音效 + 尘土/云团, 压扁尸体仍由 Squish 生成, 不替换
        mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
        Reanimation* aPuffReanim = mApp->AddReanimation(aZombie->mPosX - 73.0f, aZombie->mPosY - 56.0f, aZombie->mRenderOrder + 2, ReanimationType::REANIM_PUFF);
        aPuffReanim->SetFramesForLayer("anim_puff");
        mApp->AddTodParticle(aZombie->mPosX + 110.0f, aZombie->mPosY, aZombie->mRenderOrder + 1, ParticleEffect::PARTICLE_MOWER_CLOUD);
    }
}

//0x52A8E0
void Zombie::UpdateYeti()
{
    if (mMindControlled || !mHasHead || IsDeadOrDying())
        return;

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL && mPhaseCounter == 0)
    {
        mZombiePhase = ZombiePhase::PHASE_YETI_RUNNING;
        mHasObject = false;
        PickRandomSpeed();
    }
}

//0x52A930
void Zombie::UpdateLadder()
{
    if (mMindControlled || !mHasHead || IsDeadOrDying())
        return;

    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
    {
        if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER))
        {
            StopEating();
            mZombiePhase = ZombiePhase::PHASE_LADDER_PLACING;
            PlayZombieReanim("anim_placeladder", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER);
            if (aPlant)
            {
                mBoard->AddALadder(aPlant->mPlantCol, aPlant->mRow);
                mApp->PlaySample(SOUND_LADDER_ZOMBIE);
                mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
                mUseLadderCol = aPlant->mPlantCol;
                DetachShield();
            }
            else
            {
                mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
                StartWalkAnim(0);
            }
        }
    }
}

// 本行或上下相邻行是否还有没被吃掉的脑子(IZE).
// 舞王需要管这三行(否则会把上下两行的脑子漏掉); 伴舞不做任何脑子检测, 只跟着舞王.
// 泳池黑夜: 水路行的脑子不归舞王管。若某陆地行是被大蒜换行清空的,
// 该行剩下的脑子不再把整队卡在左侧; 伴舞被击杀造成的空行没有这个标记, 仍然等待补召唤。
static bool IZombieHasBrainNearRow(Board* theBoard, Zombie* theLeader)
{
    int aLeaderRow = theLeader->mRow;
    bool aIsPoolNight = theBoard->mApp != nullptr &&
        theBoard->mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT;
    for (int aRow = aLeaderRow - 1; aRow <= aLeaderRow + 1; aRow++)
    {
        if (aRow < 0 || aRow >= MAX_GRID_SIZE_Y)
            continue;
        if (aIsPoolNight && theBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_POOL)
            continue;
        if (aIsPoolNight && (theLeader->mPoolNightDancerEmptyRows & (1U << aRow)) != 0 &&
            !IZombiePoolNightDancerTeamInRow(theLeader, aRow) &&
            !IZombiePoolNightDancerWillSummonInRow(theLeader, aRow))
            continue;

        GridItem* aBrain = theBoard->GetGridItemAt(GRIDITEM_IZOMBIE_BRAIN, 0, aRow);
        if (aBrain != nullptr && aBrain->mGridItemState != GRIDITEM_STATE_BRAIN_SQUISHED)
            return true;
    }

    return false;
}

//0x52AA40
void Zombie::UpdateZombieWalking()
{
    if (ZombieNotWalking())
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
    {
        float aDestY = 290.0f;
        float aPosOffsetX = 0.0f;

        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            aDestY += 30.0f;
        }
        else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
        {
            aPosOffsetX += 35.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
        {
            aDestY += 15.0f;
        }

        if (mBoard->StageHasPool())
        {
            if (mZombieType == ZombieType::ZOMBIE_FOOTBALL
#ifdef _HAS_NEW_GIGA_ZOMBIES
                || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
                )
            {
                aPosOffsetX -= 10.0f;
            }
            else
            {
                aPosOffsetX -= 80.0f;
            }
        }

        mPosY = TodAnimateCurveFloat(0, 1500, mBoard->mCutScene->mCutsceneTime, GetPosYBasedOnRow(mRow), aDestY, TodCurves::CURVE_LINEAR);
        if (aBodyReanim)
        {
            aBodyReanim->mOffsetX = TodAnimateCurveFloat(1500, 9500, mBoard->mCutScene->mCutsceneTime, 0, aPosOffsetX, TodCurves::CURVE_LINEAR);
        }
        if (mBoard->mCutScene->mCutsceneTime < 1500) return;
    }

    if (aBodyReanim)
    {
        float aSpeed;
        if (IsBouncingPogo() || mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
            mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        {
            aSpeed = mVelX;
            if (IsMovingAtChilledSpeed() && mZombiePhase != PHASE_POGO_FORWARD_BOUNCE_2)
            {
                aSpeed *= CHILLED_SPEED_FACTOR;
            }
        }
        else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
            IsBobsledTeamWithSled() || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
        {
            aSpeed = mVelX;
        }
        else if (aBodyReanim->TrackExists("_ground"))
        {
            aSpeed = aBodyReanim->GetTrackVelocity("_ground") * mScaleZombie;
        }
        else
        {
            aSpeed = mVelX;
            if (IsMovingAtChilledSpeed())
            {
                aSpeed *= CHILLED_SPEED_FACTOR;
            }
        }

        if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
        {
            Zombie* aLeader;
            if (mZombieType == ZombieType::ZOMBIE_DANCER)
            {
                aLeader = this;
            }
            else
            {
                aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
            }

            if (aLeader && !aLeader->IsDeadOrDying())
            {
                if (aLeader->IsImmobilizied() || aLeader->mIsEating ||
                    aLeader->mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS ||
                    aLeader->mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
                    aLeader->mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD)
                {
                    aSpeed = 0;
                }

                for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
                {
                    Zombie* aDancer = mBoard->ZombieTryToGet(aLeader->mFollowerZombieID[i]);
                    if (aDancer && aDancer != this && !aDancer->IsDeadOrDying())
                    {
                        if (aDancer->ZombieNotWalking())
                            aSpeed = 0;
                    }
                }
            }
        }

        if (IsWalkingBackwards() || mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
        {
            mPosX += aSpeed;
        }
        else
        {
            float aNewPosX = mPosX - aSpeed;

            // 新增 IZE 关卡的舞王小队:
            //  - 舞王检测本行和上下相邻两行, 这三行任何一行还有脑子就不继续往地图外走(防止漏脑子);
            //  - 伴舞不做任何脑子检测, 只跟着舞王: 舞王停下时原地跟停保持队形, 其它情况正常走.
            if (mApp->IsCustomIZombieLevel() && (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER))
            {
                const float DANCER_EXTRA_LEFT = 40.0f;
                if (mZombieType == ZombieType::ZOMBIE_DANCER)
                {
                    if (IZombieHasBrainNearRow(mBoard, this))
                    {
                        float aDancerStopX = 20.0f - DANCER_EXTRA_LEFT - mZombieAttackRect.mX;
                        if (aNewPosX < aDancerStopX)
                        {
                            aNewPosX = aDancerStopX;
                        }
                    }
                }
                else
                {
                    Zombie* aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
                    if (aLeader != nullptr && !aLeader->IsDeadOrDying() &&
                        IZombieHasBrainNearRow(mBoard, aLeader))
                    {
                        float aLeaderStopX = 20.0f - DANCER_EXTRA_LEFT - aLeader->mZombieAttackRect.mX;
                        if (aLeader->mPosX <= aLeaderStopX)
                        {
                            // 舞王已停在边缘等脑子: 已经在队形位置上的伴舞原地跟停,
                            // 掉队的伴舞继续往前走, 直到回到默认队形间距再停
                            // (以前是一律原地停, 掉队的伴舞永远走不到自己那行的脑子, 关卡会卡死).
                            float aFollowerStopX = aLeaderStopX;
                            ZombieID aMyZombieID = mBoard->ZombieGetID(this);
                            for (int aDancerIdx = 0; aDancerIdx < NUM_BACKUP_DANCERS; aDancerIdx++)
                            {
                                if (aLeader->mFollowerZombieID[aDancerIdx] == aMyZombieID)
                                {
                                    if (aDancerIdx == 2)
                                        aFollowerStopX -= 100.0f;   // 队伍最前面的伴舞
                                    else if (aDancerIdx == 3)
                                        aFollowerStopX += 100.0f;   // 队伍最后面的伴舞
                                    break;
                                }
                            }
                            if (aNewPosX < aFollowerStopX)
                                aNewPosX = aFollowerStopX;
                        }
                    }
                }
            }
            mPosX = aNewPosX;
        }

        if ((mZombieType == ZombieType::ZOMBIE_FOOTBALL
#ifdef _HAS_NEW_GIGA_ZOMBIES
            || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
            ) && mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
        {
            if (aBodyReanim->ShouldTriggerTimedEvent(0.03f))
            {
                mApp->AddTodParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
            if (aBodyReanim->ShouldTriggerTimedEvent(0.61f))
            {
                mApp->AddTodParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
        }
        if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
        {
            if (aBodyReanim->ShouldTriggerTimedEvent(0.16f))
            {
                mApp->AddTodParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
            if (aBodyReanim->ShouldTriggerTimedEvent(0.67f))
            {
                mApp->AddTodParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
        }
    }
    else
    {
        bool doWalk = false;
        if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
            mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
            mZombieType == ZombieType::ZOMBIE_DANCER ||
            mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER ||
            mZombieType == ZombieType::ZOMBIE_BOBSLED ||
            mZombieType == ZombieType::ZOMBIE_POGO ||
            mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER ||
            mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            doWalk = true;
        }
        else if (mZombieType == ZombieType::ZOMBIE_SNORKEL && mInPool)
        {
            doWalk = true;
        }
        else if (mFrame >= 0 && mFrame <= 2)
        {
            doWalk = true;
        }
        else if (mFrame >= 6 && mFrame <= 8)
        {
            doWalk = true;
        }

        if (doWalk)
        {
            float aSpeed = mVelX;
            if (IsMovingAtChilledSpeed())
            {
                aSpeed *= CHILLED_SPEED_FACTOR;
            }

            if (IsWalkingBackwards())
            {
                mPosX += aSpeed;
            }
            else
            {
                mPosX -= aSpeed;
            }
        }
    }
    
}

Plant* Zombie::IsStandingOnSpikeweed()
{
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        return nullptr;

    Rect aZombieRect = GetZombieRect();

    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mRow == mRow && aPlant->IsSpiky() && !aPlant->NotOnGround() && (!mOnHighGround || aPlant->IsOnHighGround()))
        {
            Rect aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
            if (GetRectOverlap(aPlantAttackRect, aZombieRect) > 0)
            {
                return aPlant;
            }
        }
    }

    return nullptr;
}

void Zombie::CheckForZombieStep()
{
    if ((mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT) && !mFlatTires)
    {
        CheckSquish(ZombieAttackType::ATTACKTYPE_DRIVE_OVER);
    }
}

//0x52AD30
void Zombie::UpdateZombiePosition()
{
    if (mZombieType == ZombieType::ZOMBIE_BUNGEE || mZombieType == ZombieType::ZOMBIE_BOSS || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
        return;

    // 泳池黑夜: 被 Challenge 放进水路后拖下水的僵尸原地沉没, 不再走动(否则冰车/巨人等会继续前进)
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
        mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER && mPoolNightDrown)
        return;

    UpdateZombieWalking();
    CheckForZombieStep();

    if (mBlowingAway)
    {
        mPosX += 10.0f;
        if (mX > 850)
        {
            DieWithLoot();
            return;
        }
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
    {
        float aDesiredY = GetPosYBasedOnRow(mRow);
        if (mPosY < aDesiredY)
        {
            mPosY += min(aDesiredY - mPosY, 1.0f);
        }
        else if (mPosY > aDesiredY)
        {
            mPosY -= min(mPosY - aDesiredY, 1.0f);
        }
    }
}

//0x52AE40
bool Zombie::IsOnBoard()
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE || mFromWave == Zombie::ZOMBIE_WAVE_UI)
    {
        return false;
    }

    TOD_ASSERT(mBoard);
    return true;
}

void Zombie::UpdateBurn()
{
    mPhaseCounter--;
    if (mPhaseCounter == 0)
    {
        DieWithLoot();
    }
}

//0x52AE60
void Zombie::Update()
{
	if (gPvzToolkitBridge.flags & TK_CHEAT_STOP_ZOMBIES)
		return;
    // A captured zombie is drawn and carried by its bungee, so it cannot walk or attack.
    if (mMindControlled && mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED && mApp->IsIZombieLevel())
        return;
    TOD_ASSERT(!mDead);

    mZombieAge++;
    bool doUpdate = false;
    if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        doUpdate = true;
    }
    else if (IsOnBoard() && mBoard->mCutScene->ShouldRunUpsellBoard())
    {
        doUpdate = true;
    }
    else if (mApp->mGameScene == GameScenes::SCENE_PLAYING || !IsOnBoard() || mFromWave == Zombie::ZOMBIE_WAVE_WINNER)
    {
        doUpdate = true;
    }

    if (doUpdate)
    {
        // 泳池黑夜: 被 Challenge 放进水路后拖下水的僵尸(矿工/投篮车/冰车/巨人/舞王)只保留强制下沉+最终消失,
        // 直接拦截在最前面, 类型逻辑/走路/索敌/相位全部不执行(用标记驱动, 不依赖 mZombieHeight 是否被改回).
        if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && mPoolNightDrown)
        {
            UpdatePoolNightDrown();
            mX = (int)mPosX;
            mY = (int)mPosY;
            AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY);
            UpdateReanim();
            return;
        }
        if (mSquished)
        {
            // 倭瓜压扁动画: 原地停留, 倒计时结束后移除(战利品已在死亡流程掉落)
            if (--mSquishedCountdown <= 0)
            {
                mSquished = false;
                ReleaseSquishedImage(mSquishedImage);
                DieWithLoot();
            }
            mX = (int)mPosX;
            mY = (int)mPosY;
            return;
        }
        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
        {
            UpdateBurn();
        }
        else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
        {
            UpdateMowered();
        }
        else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
        {
            UpdateDeath();
            UpdateZombieWalking();
        }
        else
        {
            bool aCustomIZombieMode = mApp->IsCustomIZombieLevel();
            if (mPhaseCounter > 0 && ((aCustomIZombieMode && mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD) || !IsImmobilizied()))
            {
                // 新增 IZE 关卡的寒冰减速也影响行动计时。
                if (!aCustomIZombieMode || !IsMovingAtChilledSpeed() || mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
                    mZombieAge % 2 == 1 || mZombieAge <= 0)
                {
                    mPhaseCounter--;
                }

            }

            if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
            {
               // if (mBoard->mCutScene->ShowZombieWalking())
                {
                    UpdateZombieChimney();
                    UpdateZombieWalking();
                    
                }
            }
            else if (IsOnBoard())
            {
                UpdatePlaying();
            }

            if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
            {
                UpdateZombieBungee();
            }
            if (mZombieType == ZombieType::ZOMBIE_POGO)
            {
                UpdateZombiePogo();
            }

            Animate();
        }

        mJustGotShotCounter--;
        if (mHelmetJustGotShotCounter > 0)
        {
            mHelmetJustGotShotCounter--;
        }
        if (mShieldJustGotShotCounter > 0)
        {
            mShieldJustGotShotCounter--;
        }
        if (mShieldRecoilCounter > 0)
        {
            mShieldRecoilCounter--;
        }
        if (mHelmetRecoilCounter > 0)
        {
            mHelmetRecoilCounter--;
        }
        if (mZombieFade > 0)
        {
            mZombieFade--;
            if (mZombieFade == 0)
            {
                DieNoLoot();
            }
        }

        mX = (int)mPosX;
        mY = (int)mPosY;

        AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY);
        UpdateReanim();
    }
}

//0x52B010
void Zombie::UpdateClimbingLadder()
{
    float aDistOffGround = mAltitude;
    if (mOnHighGround)
    {
        aDistOffGround -= HIGH_GROUND_HEIGHT;
    }
    int aLadderOriginX = mBoard->PixelToGridXKeepOnBoard(mX + 5 + aDistOffGround * 0.5f, mY);
    if (mBoard->GetLadderAt(aLadderOriginX, mRow) == nullptr)
    {
        mZombieHeight = ZombieHeight::HEIGHT_FALLING;
        return;
    }

    mAltitude += 0.8f;
    if (mVelX < 0.5f)
    {
        mPosX -= 0.5f;
    }

    float aTargetHeight = 90.0f;
    if (mOnHighGround)
    {
        aTargetHeight += HIGH_GROUND_HEIGHT;
    }
    if (mAltitude >= aTargetHeight)
    {
        mZombieHeight = ZombieHeight::HEIGHT_FALLING;
    }
}

//0x52B110
void Zombie::UpdateActions()
{
    // 泳池黑夜: 被 Challenge 放进水路后拖下水的僵尸只保留下沉与消失, 不再执行类型专有动作
    // (冰车继续铺冰/投篮车发球/矿工挖掘/巨人舞王继续相位等). 原版缠绕水草的拖拽不属于这种情况.
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
        mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER &&
        (mPoolNightDrown || mAltitude >= -2.0f))
    {
        StopEating();
        mVelX = 0.0f;
        UpdateZombiePool();
        return;
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER)
    {
        UpdateClimbingLadder();
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {
        UpdateZombiquarium();
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || mInPool)
    {
        UpdateZombiePool();
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND || mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
    {
        UpdateZombieHighGround();
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_FALLING)
    {
        UpdateZombieFalling();
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY)
    {
        UpdateZombieChimney();
    }

    if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        UpdateZombiePolevaulter();
    }
    if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        UpdateZombieCatapult();
    }
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        UpdateZombieDolphinRider();
    }
    if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        UpdateZombieSnorkel();
    }
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        UpdateZombieFlyer();
    }
    if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        UpdateZombieNewspaper();
    }
    if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        UpdateZombieDigger();
    }
    if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
    {
        UpdateZombieJackInTheBox();
    }
    if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        UpdateZombieGargantuar();
    }
    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        UpdateZombieBobsled();
    }
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        UpdateZamboni();
    }
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        CrushCharmedZombies();
    }
    if (mZombieType == ZombieType::ZOMBIE_LADDER)
    {
        UpdateLadder();
    }
    if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        UpdateYeti();
    }
    if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        UpdateZombieDancer();
    }
    if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        UpdateZombieBackupDancer();
    }
    if (mZombieType == ZombieType::ZOMBIE_IMP)
    {
        UpdateZombieImp();
    }
    if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD)
    {
        UpdateZombiePeaHead();
    }
    if (mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)
    {
        UpdateZombieJalapenoHead();
    }
    if (mZombieType == ZombieType::ZOMBIE_GATLING_HEAD)
    {
        UpdateZombieGatlingHead();
    }
    if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
    {
        UpdateZombieSquashHead();
    }
    if (IsNewPlantZombieType(mZombieType))
    {
        UpdateZombiePlantHead();
    }

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (mZombieType == ZombieType::ZOMBIE_DOG_WALKER)
    {
        UpdateZombieDogWalker();
    }
    if (mZombieType == ZombieType::ZOMBIE_DOG)
    {
        UpdateZombieDog();
    }
#endif
}

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
void Zombie::UpdateZombieDogWalker() {

    if (mZombiePhase == ZombiePhase::PHASE_WALKING_DOG) {
        Zombie* aDog = mBoard->ZombieTryToGet(mRelatedZombieID);

        if (!aDog || mYampolineCounter > 0 || aDog && (aDog->IsDeadOrDying() || aDog->mYampolineCounter > 0))
        {
            mZombiePhase = ZombiePhase::PHASE_WALKING_WITHOUT_DOG;
            mRelatedZombieID = ZombieID::ZOMBIEID_NULL;

            if (aDog)
            {
                aDog->mZombiePhase = ZombiePhase::PHASE_DOG_FREE;
                aDog->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
            }
        }
    }

}
#endif
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
void Zombie::UpdateZombieDog() {

    if (mZombiePhase == ZombiePhase::PHASE_DOG_LEASHED) {
        Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);

        if (!aZombie || mYampolineCounter > 0 || aZombie && (aZombie->IsDeadOrDying() || aZombie->mYampolineCounter > 0 || !aZombie->mHasArm))
        {
            mZombiePhase = ZombiePhase::PHASE_DOG_FREE;
            mAnimTicksPerFrame = 1;
            mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
            PickRandomSpeed();

            if (aZombie)
            {
                aZombie->mZombiePhase = ZombiePhase::PHASE_WALKING_WITHOUT_DOG;
                aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
            }
        }
    }
}
#endif

//0x52B280
void Zombie::CheckForBoardEdge()
{
    if (IsWalkingBackwards() && mPosX > 850.0f)
    {
        DieNoLoot();
        return;
    }

    int aEdgeX = BOARD_EDGE;
    if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        aEdgeX = -150;
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT || mZombieType == ZombieType::ZOMBIE_FOOTBALL || mZombieType == ZombieType::ZOMBIE_ZAMBONI 
#ifdef _HAS_NEW_GIGA_ZOMBIES
        || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
        )
    {
        aEdgeX = -175;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        aEdgeX = -130;
    }

    if (mX <= aEdgeX && mHasHead)
    {
        if (mApp->IsIZombieLevel())
        {
            DieNoLoot();
        }
        else
        {
            mBoard->ZombiesWon(this);
        }
    }
    if (mX <= aEdgeX + 70 && !mHasHead)
    {
        TakeDamage(1800, 9U);
    }
}

//0x52B340
void Zombie::UpdatePlaying()
{
    TOD_ASSERT(mBodyHealth > 0 || mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING);

    mGroanCounter--;
    int aZombiesCount = mBoard->mZombies.mSize;
    if (mGroanCounter == 0 && Rand(aZombiesCount) == 0 && mHasHead && mZombieType != ZombieType::ZOMBIE_BOSS && !mBoard->HasLevelAwardDropped())
    {
        float aPitch = 0.0f;
        if (mApp->IsLittleTroubleLevel())
        {
            aPitch = RandRangeFloat(40.0f, 50.0f);
        }

        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            mApp->PlayFoley(FoleyType::FOLEY_LOW_GROAN);
        }
        else if (mVariant)
        {
            mApp->PlayFoleyPitch(FoleyType::FOLEY_BRAINS, aPitch);
        }
        else if (mApp->mSukhbirMode)
        {
            mApp->PlayFoleyPitch(FoleyType::FOLEY_SUKHBIR, aPitch);
        }
        else
        {
            mApp->PlayFoleyPitch(FoleyType::FOLEY_GROAN, aPitch);
        }

        mGroanCounter = Rand(1000) + 500;
    }

    if (mIceTrapCounter > 0)
    {
        mIceTrapCounter--;
        if (mIceTrapCounter == 0)
        {
            RemoveIceTrap();
            AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
        }
    }
    if (mChilledCounter > 0)
    {
        mChilledCounter--;
        if (mChilledCounter == 0)
        {
            UpdateAnimSpeed();
        }
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter--;
        if (mButteredCounter == 0)
        {
            RemoveButter();
        }
    }
    if (mYampolineCounter > 0)
    {
        mPosX -= mYampolineVelX;
        mYampolineZ += mYampolineVelZ;
        mYampolineZ = max(mYampolineZ, 0);
        mPosY = GetPosYBasedOnRow(mRow) - mYampolineZ;
        mYampolineVelZ -= 0.08f;

        mYampolineCounter--;
        if (mYampolineCounter >= 30  && mYampolineCounter <= 40 && !IsWalkingBackwards())
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant && (aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mState == PlantState::STATE_CACTUS_HIGH) && !mBoard->GetLadderAt(aPlant->mPlantCol, aPlant->mRow))
            {
                mApp->PlayFoley(FoleyType::FOLEY_BONK);
                mYampolineCounter = 0;
                mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);
                mZombieHeight = ZombieHeight::HEIGHT_FALLING;
                mPosX = aPlant->mX;
                mPosY = GetPosYBasedOnRow(mRow) - 30.0f;
            }
        }
        if (mYampolineCounter == 0) {
            mYampolineVelX = 0;
            mYampolineZ = 0;
            mYampolineVelZ = 0;

            UpdateAnimSpeed();
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE)
    {
        UpdateZombieRiseFromGrave();
        return;
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER && mIceTrapCounter > 0)
    {
        UpdateZombiePool();
    }

    if (!IsImmobilizied())
    {
        UpdateActions();
        UpdateZombiePosition();
        CheckIfPreyCaught();
        CheckForPool();
        CheckForHighGround();
        CheckForBoardEdge();
    }

    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        UpdateBoss();
    }

    if (!IsDeadOrDying() && mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
    {
        bool isDying = !mHasHead;
        if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        {
            if (mBodyHealth < 200)
            {
                isDying = true;
            }
        }

        if (isDying)
        {
            int aDamage = 1;
            if (mZombieType == ZombieType::ZOMBIE_YETI)
            {
                aDamage = 10;
            }
            if (mBodyMaxHealth >= 500)
            {
                aDamage = 3;
            }

            if (Rand(5) == 0)
            {
                TakeDamage(aDamage, 9U);
            }
        }
    }
}

//0x52B560
bool Zombie::HasYuckyFaceImage()
{
    //if (mBoard->mFutureMode)
    //   return false;

    return 
        !mBoard->mFutureMode && (mZombieType == ZombieType::ZOMBIE_NORMAL ||
            mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE ||
            mZombieType == ZombieType::ZOMBIE_PAIL ||
            mZombieType == ZombieType::ZOMBIE_FLAG ||
            mZombieType == ZombieType::ZOMBIE_DOOR ||
#ifdef _HAS_NEW_GIGA_ZOMBIES
            mZombieType == ZombieType::ZOMBIE_TRASHCAN ||
#endif
            mZombieType == ZombieType::ZOMBIE_DUCKY_TUBE) ||
        mZombieType == ZombieType::ZOMBIE_DANCER || 
        mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || 
        mZombieType == ZombieType::ZOMBIE_NEWSPAPER || 
        mZombieType == ZombieType::ZOMBIE_POLEVAULTER;
}

//0x52B5B0
void Zombie::ShowYuckyFace(bool theShow)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;

    if (HasYuckyFaceImage())
    {
        if (theShow)
        {
            aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_HEAD_GROSSOUT);
            aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_HIDDEN);
            aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_HIDDEN);
            aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_HIDDEN);
        }
        else if (mHasHead)
        {
            aBodyReanim->SetImageOverride("anim_head1", nullptr);
            aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_NORMAL);
            aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_NORMAL);
            if (mVariant)
            {
                aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_NORMAL);
            }
        }
    }
}

//0x52B6A0
void Zombie::UpdateYuckyFace()
{
    mYuckyFaceCounter++;
    /*if (mYuckyFaceCounter > 20 && mYuckyFaceCounter < 170 && !HasYuckyFaceImage())
    {
        StopEating();
        mYuckyFaceCounter = 170;
        if (mBoard->CountZombiesOnScreen() <= 5 && mHasHead)
        {
            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
        else if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead && Rand(2) == 0)
        {
            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
    }*/

    if (mYuckyFaceCounter > 270)
    {
        ShowYuckyFace(false);
        mYuckyFace = false;
        mYuckyFaceCounter = 0;
        return;
    }

    if (mYuckyFaceCounter == 70)
    {
        StopEating();
        ShowYuckyFace(true);
        if (mBoard->CountZombiesOnScreen() <= 5 && mHasHead)
        {
            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
        else if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead && Rand(2) == 0)
        {
            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
    }
    if (mYuckyFaceCounter == 170)
    {
        StartWalkAnim(20);
        int aOldRow = mRow;

        bool aCanGoUp = true;
        bool aCanGoDown = true;
        bool aIsPool = mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL;
        if (!mBoard->RowCanHaveZombies(mRow - 1))
        {
            aCanGoUp = false;
        }
        else if (mBoard->mPlantRow[mRow - 1] == PlantRowType::PLANTROW_POOL && !aIsPool)
        {
            aCanGoUp = false;
        }
        else if (mBoard->mPlantRow[mRow - 1] != PlantRowType::PLANTROW_POOL && aIsPool)
        {
            aCanGoUp = false;
        }
        if (!mBoard->RowCanHaveZombies(mRow + 1))
        {
            aCanGoDown = false;
        }
        else if (mBoard->mPlantRow[mRow + 1] == PlantRowType::PLANTROW_POOL && !aIsPool)
        {
            aCanGoDown = false;
        }
        else if (mBoard->mPlantRow[mRow + 1] != PlantRowType::PLANTROW_POOL && aIsPool)
        {
            aCanGoDown = false;
        }

        if (aCanGoDown && !aCanGoUp)
        {
            SetRow(mRow + 1);
        }
        else if (!aCanGoDown && aCanGoUp)
        {
            SetRow(mRow - 1);
        }
        else if (aCanGoDown && aCanGoUp)
        {
            SetRow((Rand(2) == 0) ? (mRow + 1) : (mRow - 1));
        }
        else
        {
            TOD_ASSERT();
        }

        if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && mRow != aOldRow &&
            (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER))
        {
            Zombie* aLeader = mZombieType == ZombieType::ZOMBIE_DANCER ? this : mBoard->ZombieTryToGet(mRelatedZombieID);
            if (aLeader != nullptr)
            {
                // 记录真正因大蒜换行而清空的行; 换入/重新有成员的行恢复正常脑子检测。
                aLeader->mPoolNightDancerEmptyRows &= ~(1U << mRow);
                if (IZombiePoolNightDancerTeamInRow(aLeader, aOldRow))
                    aLeader->mPoolNightDancerEmptyRows &= ~(1U << aOldRow);
                else
                    aLeader->mPoolNightDancerEmptyRows |= 1U << aOldRow;
            }
        }
    }
}

//0x52B940
void Zombie::AnimateChewSound()
{
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
        return;

    Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
    if (aPlant)
    {
        if (aPlant->mSeedType == SeedType::SEED_HYPNOSHROOM && !aPlant->mIsAsleep)
        {
            mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
            aPlant->Die();

            StartMindControlled();
            mApp->AddTodParticle(mPosX + 60.0f, mPosY + 40.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MIND_CONTROL);
            TrySpawnLevelAward();

            mVelX = 0.17f;
            mAnimTicksPerFrame = 18;
            UpdateAnimSpeed();
        }
        else if (aPlant->mSeedType == SeedType::SEED_GARLIC)
        {
            if (!mYuckyFace)
            {
                mYuckyFace = true;
                mYuckyFaceCounter = 0;
                UpdateAnimSpeed();
                mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
            }
        }
        else
        {
            if (aPlant->mSeedType == SeedType::SEED_WALLNUT || aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL || 
                aPlant->mSeedType == SeedType::SEED_EXPLODE_O_NUT || aPlant->mSeedType == SeedType::SEED_GIANT_WALLNUT)
            {
                mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
            }
            else
            {
                mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
            }
        }
    }
    else
    {
        if (mMindControlled)
        {
            mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
        }
        else
        {
            mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
        }
    }
}

//0x52BB40
void Zombie::AnimateChewEffect()
{
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
        return;

    if (mApp->IsIZombieLevel())
    {
        GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
        if (aBrain)
        {
            aBrain->mTransparentCounter = max(aBrain->mTransparentCounter, 25);
            return;
        }
    }

    Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
    if (aPlant)
    {
        if (aPlant->mSeedType == SeedType::SEED_WALLNUT || aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mSeedType == SeedType::SEED_GIANT_WALLNUT)
        {
            if (mIsAllergicToNuts)
            {
                mBodyHealth = 0;
                PlayDeathAnim(0U);
            }
            int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
            ZombieDrawPosition aDrawPos;
            GetDrawPos(aDrawPos);

            float aPosX = mPosX + 37.0f;
            float aPosY = mPosY + 40.0f + aDrawPos.mBodyY;

            if (mApp->IsLittleTroubleLevel() && !mInPool)
            {
                aPosY += 40;
            }

            if (mZombieType == ZombieType::ZOMBIE_SNORKEL || mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
            {
                aPosX -= 7.0f;
                aPosY += 70.0f;
            }
            else if (IsWalkingBackwards())
            {
                aPosX += 47.0f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
            {
                aPosY += 47.0f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_IMP)
            {
                aPosX += 24.0f;
                aPosY += 40.0f;
            }

            mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL);
        }
        else if (aPlant->mSeedType == SeedType::SEED_EXPLODE_O_NUT)
        {
            int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
            ZombieDrawPosition aDrawPos;
            GetDrawPos(aDrawPos);

            float aPosX = mPosX + 37.0f;
            float aPosY = mPosY + 40.0f + aDrawPos.mBodyY;

            if (mApp->IsLittleTroubleLevel() && !mInPool)
            {
                aPosY += 40;
            }

            if (mZombieType == ZombieType::ZOMBIE_SNORKEL || mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
            {
                aPosX -= 7.0f;
                aPosY += 70.0f;
            }
            else if (IsWalkingBackwards())
            {
                aPosX += 47.0f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
            {
                aPosY += 47.0f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_IMP)
            {
                aPosX += 24.0f;
                aPosY += 40.0f;
            }

            TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL);
            aParticle->OverrideColor(nullptr, Color(255, 64, 64));
        }

        aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);
    }

    Zombie* aZombie = FindZombieTarget();
    if (aZombie)
    {
        if (aZombie->mShieldType != ShieldType::SHIELDTYPE_NONE && aZombie->mShieldHealth > 0) {
            aZombie->mShieldJustGotShotCounter = max(aZombie->mShieldJustGotShotCounter, 25);
            aZombie->mShieldRecoilCounter = max(aZombie->mShieldRecoilCounter, 12);
            if (aZombie->mJustGotShotCounter < 0) {
                aZombie->mJustGotShotCounter = 0;
            }
            if (aZombie->mHelmetJustGotShotCounter < 0) {
                aZombie->mHelmetJustGotShotCounter = 0;
            }
        }
        else if (aZombie->mHelmType != HelmType::HELMTYPE_NONE && aZombie->mHelmHealth > 0) {
            aZombie->mHelmetJustGotShotCounter = max(aZombie->mHelmetJustGotShotCounter, 25);
            aZombie->mHelmetRecoilCounter = max(aZombie->mHelmetRecoilCounter, 12);
            if (aZombie->mJustGotShotCounter < 0) {
                aZombie->mJustGotShotCounter = 0;
            }
            if (aZombie->mShieldJustGotShotCounter < 0) {
                aZombie->mShieldJustGotShotCounter = 0;
            }
        }
        else {
            aZombie->mJustGotShotCounter = max(aZombie->mJustGotShotCounter, 25);
            if (aZombie->mHelmetJustGotShotCounter < 0) {
                aZombie->mHelmetJustGotShotCounter = 0;
            }
            if (aZombie->mShieldJustGotShotCounter < 0) {
                aZombie->mShieldJustGotShotCounter = 0;
            }
        }
    }
}

//0x52BCA0
void Zombie::Animate()
{
    mPrevFrame = mFrame;
    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING || 
        mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || 
        IsImmobilizied())
        return;
    
    mAnimCounter++;
    if (mYuckyFace)
    {
        UpdateYuckyFace();
    }

    if (mIsEating && mHasHead)
    {
        int aFrameLength = 6;
        if (mChilledCounter > 0)
        {
            aFrameLength = 12;
        }
        if (mAnimCounter >= mAnimFrames * aFrameLength)
        {
            mAnimCounter = aFrameLength;
        }
        mFrame = mAnimCounter / aFrameLength;

        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim)
        {
            float aLeftHandTime = 0.14f;
            float aRightHandTime = 0.68f;
            if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
            {
                aLeftHandTime = 0.38f;
                aRightHandTime = 0.8f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER || mZombieType == ZombieType::ZOMBIE_LADDER)
            {
                aLeftHandTime = 0.42f;
                aRightHandTime = 0.42f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
            {
                aLeftHandTime = 0.53f;
                aRightHandTime = 0.53f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
            {
                aLeftHandTime = 0.33f;
                aRightHandTime = 0.83f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_IMP)
            {
                aLeftHandTime = 0.33f;
                aRightHandTime = 0.79f;
            }

            if (aBodyReanim->ShouldTriggerTimedEvent(aLeftHandTime) || aBodyReanim->ShouldTriggerTimedEvent(aRightHandTime))
            {
                AnimateChewSound();
                AnimateChewEffect();
            }
        }
        else
        {
            int frameMult = 6 / aFrameLength;
            if (mAnimCounter == 4 * frameMult)
            {
                AnimateChewSound();
            }
            if (mAnimCounter == 7 * frameMult && !mMindControlled)
            {
                AnimateChewEffect();
            }
        }
    }
    else
    {
        if (mAnimCounter >= mAnimFrames * mAnimTicksPerFrame)
        {
            mAnimCounter = 0;
        }
        mFrame = mAnimCounter / mAnimTicksPerFrame;
    }
}

//0x52BE80
void Zombie::DrawZombie(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
    // 此函数仅 0.1.1 内测版有效，0.9.9 内测版及正式版中正常不会调用

    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_NORMAL:
    case ZombieType::ZOMBIE_FLAG:
    case ZombieType::ZOMBIE_TRAFFIC_CONE:
    case ZombieType::ZOMBIE_PAIL:
    case ZombieType::ZOMBIE_NEWSPAPER:
    case ZombieType::ZOMBIE_DOOR:
    case ZombieType::ZOMBIE_FOOTBALL:
    case ZombieType::ZOMBIE_DOLPHIN_RIDER:
    case ZombieType::ZOMBIE_LADDER:
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    case ZombieType::ZOMBIE_DOG_WALKER:
#endif
        DrawZombieWithParts(g, theDrawPos);
        break;
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    case ZombieType::ZOMBIE_DOG:
        DrawZombiePart(g, IMAGE_ZOMBIEDOG, mFrame, mIsEating ? ZombieParts::PART_HEAD : ZombieParts::PART_BODY, theDrawPos);
        break;

    case ZombieType::ZOMBIE_PROPELLER:
    {
        if (mZombiePhase == ZombiePhase::PHASE_PROPELLER_FLYING)
            DrawZombiePart(g, IMAGE_PROPELLERZOMBIE, mFrame, ZombieParts::PART_BODY, theDrawPos);
        else 
            DrawZombieWithParts(g, theDrawPos);
        break;
    }
#endif

    //case ZombieType::ZOMBIE_POLEVAULTER:
    //case ZombieType::ZOMBIE_DANCER:
    //case ZombieType::ZOMBIE_BACKUP_DANCER:
    //case ZombieType::ZOMBIE_DUCKY_TUBE:
    //case ZombieType::ZOMBIE_SNORKEL:
    //case ZombieType::ZOMBIE_ZAMBONI:
    //case ZombieType::ZOMBIE_BOBSLED:
    //case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
    //case ZombieType::ZOMBIE_BALLOON:
    //case ZombieType::ZOMBIE_DIGGER:
    //case ZombieType::ZOMBIE_POGO:
    //case ZombieType::ZOMBIE_YETI:
    //case ZombieType::ZOMBIE_BUNGEE:
    //case ZombieType::ZOMBIE_CATAPULT:
    //case ZombieType::ZOMBIE_GARGANTUAR:
    //case ZombieType::ZOMBIE_IMP:
    //case ZombieType::ZOMBIE_BOSS:
    //    TOD_ASSERT();
    //    break;

    default:
        TOD_ASSERT();
        break;
    }
}

//0x52BEE0
bool Zombie::IsWalkingBackwards()
{
    if (mMindControlled)
        return true;

    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {
        if (mVelZ < 1.5707964f || mVelZ > 4.712389f)
        {
            return mVelZ != 0;
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING)
        {
            return true;
        }
        else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
        {
            return mHasObject;
        }

        return false;
    }

    return mZombieType == ZombieType::ZOMBIE_YETI && !mHasObject;
}

//0x52BF60
void Zombie::DrawZombiePart(Graphics* g, Image* theImage, int theFrame, int theRow, const ZombieDrawPosition& theDrawPos)
{
    // 此函数仅 0.1.1 内测版有效，0.9.9 内测版及正式版中正常不会调用

    int aCelWidth = theImage->GetCelWidth();
    int aCelHeight = theImage->GetCelHeight();
    float anOffsetX = theDrawPos.mImageOffsetX;
    float anOffsetY = theDrawPos.mImageOffsetY + theDrawPos.mBodyY;
    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT)
    {
        anOffsetX -= 120.0f;
        anOffsetY -= 120.0f;
    }
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        anOffsetY += 50.0f;
    }
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        anOffsetY -= 19.0f;
    }

    float aDrawHeight = aCelHeight;
    if (theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        aDrawHeight = ClampFloat(aCelHeight - theDrawPos.mClipHeight, 0.0f, aCelHeight);
    }

    int anAlpha = 255;
    if (mZombieFade >= 0)
    {
        anAlpha = ClampInt(255 * mZombieFade / 10, 0, 255);
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, anAlpha));
    }

    bool aMirror = false;
    /*if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN || mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_LEFT)
    {
        int aFrame = GetDancerFrame();
        if (!mIsEating && (aFrame == 12 || aFrame == 13 || aFrame == 14 || aFrame == 18 || aFrame == 19 || aFrame == 20))
        {
            aMirror = true;
            anOffsetX -= 30.0f;
        }
    }*/

    if (aMirror)
    {
        anOffsetX = -anOffsetX;
    }

    Rect aSrcRect(theFrame * aCelWidth, theRow * aCelHeight, aCelWidth, aDrawHeight);
    Rect aDestRect(anOffsetX, anOffsetY, aCelWidth, aDrawHeight);
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        if (mMindControlled)
        {
            aMirror = true;
        }

        g->SetColorizeImages(true);
        g->SetColor(Color::Black);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
    }
    else if (mMindControlled)
    {
        aMirror = true;
        g->SetColorizeImages(true);
        Color aMincontrolledColor = ZOMBIE_MINDCONTROLLED_COLOR;
        aMincontrolledColor.mAlpha = anAlpha;
        g->SetColor(aMincontrolledColor);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);

        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }
    else if (mChilledCounter > 0 || mIceTrapCounter > 0)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color(75, 75, 255, anAlpha));
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);

        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }
    else
    {
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
    }

    if (mJustGotShotCounter > 0)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);
        int aGrayness = mJustGotShotCounter * 10;
        g->SetColor(Color(aGrayness, aGrayness, aGrayness, 255));
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }

    g->SetColorizeImages(false);
}

void Zombie::DrawZombieHead(Graphics* g, const ZombieDrawPosition& theDrawPos, int theFrame)
{
    // 此函数仅 0.1.1 内测版有效，0.9.9 内测版及正式版中正常不会调用

    
    if (mYuckyFace)
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD_YUCKY, theDrawPos);
        return;
    }

    if (mIsEating)
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD_EATING, theDrawPos);

        if (mHelmHealth == 0)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, 5, ZombieParts::PART_HAIR, theDrawPos);
        }
    }
    else
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD, theDrawPos);

        if (mVariant)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, theFrame, ZombieParts::PART_TONGUE, theDrawPos);
        }

        if (mHelmHealth == 0)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, theFrame, ZombieParts::PART_HAIR, theDrawPos);
        }
    }
}

void Zombie::DrawZombieWithParts(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
    // 此函数仅 0.1.1 内测版有效，0.9.9 内测版及正式版中正常不会调用

    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
        return;

    int aFrame = mIsEating ? 0 : mFrame;
    DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PART_BODY, theDrawPos);

    if (mHasArm && mBodyReanimID == ReanimationID::REANIMATIONID_NULL)
    {
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        if (mZombiePhase == ZombiePhase::PHASE_WALKING_DOG && mHasHead)
        {
            ZombieDrawPosition theDrawPosLeash = theDrawPos;
            theDrawPosLeash.mImageOffsetX -= 14.0f;
            theDrawPosLeash.mImageOffsetY += 10.0f;
            DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PART_ARM_LEASH, theDrawPosLeash);
        }
        else
#endif
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PART_ARM, theDrawPos);
        }
    }

    if (mHasHead && mBodyReanimID == ReanimationID::REANIMATIONID_NULL)
    {
        DrawZombieHead(g, theDrawPos, aFrame);
    }
}

//0x52C310
void Zombie::UpdateReanim()
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr || aBodyReanim->mDead)
        return;

    if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        if (GetBodyDamageIndex() == 2 || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
        {
            Reanimation* aReanim = mApp->ReanimationGet(mBodyReanimID);
            Image* aPoleImage = aReanim->GetCurrentTrackImage("Zombie_catapult_pole");
            if (aPoleImage == IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_WITHBALL && mSummonCounter != 0)
            {
                aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE_WITHBALL);
            }
            else
            {
                aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE);
            }
        }
        else if (mSummonCounter == 0)
        {
            aBodyReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE);
        }
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float anOffsetX = aDrawPos.mImageOffsetX + 15.0f;
    float anOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY - 28.0f + 20.0f;
    if ((mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT) && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZAMBONI_FLAT)
        {
            float aShakeRange = TodAnimateCurveFloatTime(0.7f, 1.0f, aBodyReanim->mAnimTime, 0.0f, 1.0f, TodCurves::CURVE_EASE_OUT);
            anOffsetX += RandRangeFloat(-aShakeRange, aShakeRange);
            anOffsetY += RandRangeFloat(-aShakeRange, aShakeRange);
        }
        else if (mBodyHealth < 200)
        {
            anOffsetX += RandRangeFloat(-1.0f, 1.0f);
            anOffsetY += RandRangeFloat(-1.0f, 1.0f);
        }
    }
    if ((mZombieType == ZombieType::ZOMBIE_FOOTBALL 
#ifdef _HAS_NEW_GIGA_ZOMBIES
        || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
        ) && mScaleZombie < 1.0f)
    {
        anOffsetY += 20.0f - mScaleZombie * 20.0f;
    }

    bool anOpposite = false;
    if (IsWalkingBackwards())
    {
        anOpposite = true;
    }
    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        anOpposite = false;

        if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN  
#ifndef _HAS_NEW_DANCERS
            || mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 || mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2
#endif
            )
        {
            if (!mIsEating)
            {
                anOpposite = true;
            }
        }

        if (mMindControlled)
        {
            anOpposite = !anOpposite;
        }
    }
    if (anOpposite)
    {
        anOffsetX += 90.0f * mScaleZombie;
    }

    aBodyReanim->mOverlayMatrix.m10 = 0.0f;
    aBodyReanim->mOverlayMatrix.m20 = 0.0f;
    aBodyReanim->mOverlayMatrix.m11 = 0.0f;
    aBodyReanim->mOverlayMatrix.m21 = 0.0f;
    float scaleMultiplier = 1.0f;
#ifdef _HAS_NEW_DANCERS
    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER) scaleMultiplier = 0.79872f;
#endif
    float totalScale = mScaleZombie * scaleMultiplier;
    aBodyReanim->OverrideScale(totalScale, totalScale);
    aBodyReanim->SetPosition(anOffsetX + 30.0f - totalScale * 30.0f, anOffsetY + 120.0f - totalScale * 120.0f);
    if (anOpposite)
    {
        aBodyReanim->mOverlayMatrix.m00 = -totalScale;
    }

    Reanimation* aMoweredReanim = mApp->ReanimationTryToGet(mMoweredReanimID);
    if (aMoweredReanim)
    {
        aMoweredReanim->Update();

        SexyTransform2D aOverlayMatrix;
        aMoweredReanim->GetAttachmentOverlayMatrix(0, aOverlayMatrix);
        aOverlayMatrix.m00 *= aBodyReanim->mOverlayMatrix.m00;
        aOverlayMatrix.m10 *= aBodyReanim->mOverlayMatrix.m00;
        aOverlayMatrix.m01 *= aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m11 *= aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m02 *= aBodyReanim->mOverlayMatrix.m00;
        aOverlayMatrix.m12 *= aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m02 += aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m12 += aBodyReanim->mOverlayMatrix.m12;
        aBodyReanim->mOverlayMatrix = aOverlayMatrix;
    }

    aBodyReanim->Update();
    aBodyReanim->PropogateColorToAttachments();
}

//0x52C6D0
void Zombie::DrawBobsledReanim(Graphics* g, const ZombieDrawPosition& theDrawPos, bool theBeforeZombie)
{
    /*if (!IsOnBoard() && mFromWave != Zombie::ZOMBIE_WAVE_CUTSCENE) return;*/
    
    int aPosition = GetBobsledPosition();
    bool aDrawFront = false;
    bool aDrawBack = false;
    Zombie* aZombieLeader;
    /*if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
    {
        aZombieLeader = this;
    }
    else*/
    {
        if (aPosition == -1)
        {
            return;
        }
        if (aPosition == 0)
        {
            aZombieLeader = this;
        }
        else
        {
            aZombieLeader = mBoard->ZombieGet(mRelatedZombieID);
        }
    }

    //if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
    //{
    //    if (theBeforeZombie)  // 选卡界面中，依次绘制雪橇背面、僵尸本体和雪橇正面
    //    {
    //        aDrawBack = true;
    //    }
    //    else
    //    {
    //        aDrawFront = true;
    //    }
    //}
    //else 
    if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
    {
        if (aPosition == 0 && !theBeforeZombie)  // 雪橇损坏后，在绘制领头僵尸结束后绘制雪橇背面和雪橇正面
        {
            aDrawFront = true;
            aDrawBack = true;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        if (aPosition == 2 && theBeforeZombie)  // 推行雪橇时或雪橇化为灰烬后，在绘制第 2 只僵尸之前绘制雪橇背面和雪橇正面
        {
            aDrawFront = true;
            aDrawBack = true;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mAnimTime < 0.5f)  // 起跳在空中时，绘制第 2 只僵尸之前绘制雪橇背面和雪橇正面
        {
            if (aPosition == 2 && theBeforeZombie)
            {
                aDrawFront = true;
                aDrawBack = true;
            }
        }
        else if (aPosition == 0 && !theBeforeZombie)  // 进入雪橇后，绘制领头僵尸之后绘制雪橇正面
        {
            aDrawFront = true;
        }
        else if (aPosition == 3 && theBeforeZombie)  // 进入雪橇后，绘制末尾僵尸之前绘制雪橇背面
        {
            aDrawBack = true;
        }
    }

    float aOffsetX = aZombieLeader->mPosX + theDrawPos.mImageOffsetX - mPosX - 76.0f;
    float aOffsetY = 15.0f;
    int aBobsledDamageStatus;
    if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
    {
        aBobsledDamageStatus = 3;
        int aAlpha = TodAnimateCurve(30, 0, mPhaseCounter, 255, 0, TodCurves::CURVE_LINEAR);
        aOffsetX += (BOBSLED_CRASH_TIME - mPhaseCounter) * mVelX / ZOMBIE_LIMP_SPEED_FACTOR;  // 还原至雪橇损坏时的位置
        aOffsetX -= TodAnimateCurveFloat(BOBSLED_CRASH_TIME, 0, mPhaseCounter, 0.0f, 50.0f, TodCurves::CURVE_EASE_OUT);  // 计算雪橇惯性产生的横向位移
        aOffsetY += TodAnimateCurveFloat(BOBSLED_CRASH_TIME, 75, mPhaseCounter, 5.0f, 10.0f, TodCurves::CURVE_LINEAR);
        if (aAlpha != 255)
        {
            g->SetColorizeImages(true);
            g->SetColor(Color(255, 255, 255, aAlpha));
        }
    }
    else
    {
        aBobsledDamageStatus = aZombieLeader->GetHelmDamageIndex();
    }
   
    Image* aImage;
    if (aBobsledDamageStatus == 0)
    {
        aImage = IMAGE_ZOMBIE_BOBSLED1;
    }
    else if (aBobsledDamageStatus == 1)
    {
        aImage = IMAGE_ZOMBIE_BOBSLED2;
    }
    else if (aBobsledDamageStatus == 2)
    {
        aImage = IMAGE_ZOMBIE_BOBSLED3;
    }
    else
    {
        aImage = IMAGE_ZOMBIE_BOBSLED4;
    }

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color::Black);
    }

    if (aDrawBack && aBobsledDamageStatus != 3)
    {
        g->DrawImageF(IMAGE_ZOMBIE_BOBSLED_INSIDE, aOffsetX, aOffsetY);
    }
    if (aDrawFront)
    {
        g->DrawImageF(aImage, aOffsetX, aOffsetY);
    }

    if (aZombieLeader->mHelmetJustGotShotCounter > 0)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);
        int aGrayness = aZombieLeader->mHelmetJustGotShotCounter * 10;
        g->SetColor(Color(aGrayness, aGrayness, aGrayness, 255));

        if (aDrawBack && aBobsledDamageStatus != 3)
        {
            g->DrawImageF(IMAGE_ZOMBIE_BOBSLED_INSIDE, aOffsetX, aOffsetY);
        }
        if (aDrawFront)
        {
            g->DrawImageF(aImage, aOffsetX, aOffsetY);
        }

        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }

    g->SetColorizeImages(false);
}

//0x52CA90
void Zombie::DrawBungeeReanim(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    float anOffsetY = theDrawPos.mBodyY + theDrawPos.mImageOffsetY + 14.0f;
    DrawBungeeCord(g, -22, anOffsetY);
    aBodyReanim->Draw(g);

    Zombie* aDroppedZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
    if (aDroppedZombie)
    {
        g->PushState();
        g->mTransY -= mAltitude;
        g->mTransX += aDroppedZombie->mPosX - mPosX;
        //aDropGraphics.Translate(aDroppedZombie->mPosX - mPosX, -mAltitude);
        ZombieDrawPosition aDroppedDrawPos;
        aDroppedZombie->GetDrawPos(aDroppedDrawPos);
        aDroppedZombie->DrawReanim(g, aDroppedDrawPos, RENDER_GROUP_NORMAL);
        g->PopState();
    }
    else
    {
        Plant* aPlant = mBoard->mPlants.DataArrayTryToGet((unsigned int)mTargetPlantID);
        if (aPlant)
        {
            g->PushState();
            g->mTransY += 30.0f - mAltitude;
            if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
            {
                if (aPlant->mSeedType == SeedType::SEED_SPIKEWEED || aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
                {
                    g->mTransY -= 34.0f;
                }
            }
            if (aPlant->mPlantCol <= 4 && mBoard->StageHasRoof())
            {
                g->mTransY += 10;
            }

            aPlant->Draw(g);
            g->PopState();
        }
    }

    aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_ARMS);
}

//0x52CCA0
void Zombie::DrawBungeeTarget(Graphics* g)
{
    if (!IsOnBoard() || mApp->IsFinalBossLevel())
        return;
    
    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY || mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
        return;
    
    if (mRelatedZombieID != ReanimationID::REANIMATIONID_NULL)
        return;
    
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aTargetX = mX + 10.0f;
    float aTargetY = mY + 60.0f + aDrawPos.mBodyY + aDrawPos.mImageOffsetY;
    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING)
    {
        aTargetX += TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, (int)mAltitude, 30.0f, 0.0f, TodCurves::CURVE_LINEAR);
        aTargetY += TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, (int)mAltitude, -600.0f, 0.0f, TodCurves::CURVE_LINEAR);
    }

    g->DrawImageF(IMAGE_BUNGEETARGET, aTargetX, aTargetY + mAltitude);
}

//0x52CDF0
// GOTY @Patoke: 0x53D710
void Zombie::DrawDancerReanim(Graphics* g)
{
    Color aSpotLightColor;
    bool aDrawSpotLight = false;
    if (mZombiePhase != ZombiePhase::PHASE_DANCER_DANCING_IN && mZombiePhase != ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS &&
        mZombiePhase != ZombiePhase::PHASE_ZOMBIE_NORMAL && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON)
    {
        aDrawSpotLight = true;

        switch (mZombieAge >= 700 ? mZombieAge / 100 * 7 % 5 : 0)
        {
        case 0:
            aSpotLightColor = Color(250, 250, 160);
            break;
        case 1:
            aSpotLightColor = Color(114, 234, 170);
            break;
        case 2:
            aSpotLightColor = Color(216, 126, 202);
            break;
        case 3:
            aSpotLightColor = Color(90, 110, 140);
            break;
        case 4:
            aSpotLightColor = Color(240, 90, 130);
            break;
        }

        g->SetColorizeImages(true);
        g->SetColor(aSpotLightColor);
        TodDrawImageScaledF(g, IMAGE_SPOTLIGHT2, -30.0f, 60.0f, 4.0f, 4.0f);
        g->SetColorizeImages(false);
    }

    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->Draw(g);

    if (aDrawSpotLight)
    {
        g->SetColorizeImages(true);
        g->SetColor(aSpotLightColor);
        TodDrawImageScaledF(g, IMAGE_SPOTLIGHT, -30.0f, -480.0f - 31, 4.0f, 4.2f);
        g->SetColorizeImages(false);
    }
}

//0x52D020
void Zombie::DrawReanim(Graphics* g, const ZombieDrawPosition& theDrawPos, int theBaseRenderGroup)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
    {
        TodTrace("Missing zombie reanimation");
        return;
    }

    g->PushState();
    if (theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        float aDrawHeight = 120.0f - theDrawPos.mClipHeight + 71.0f;
        g->SetClipRect(theDrawPos.mImageOffsetX - 200.0f, theDrawPos.mImageOffsetY + theDrawPos.mBodyY - 78.0f, 520, aDrawHeight);
    }

    int aFadeAlpha = 255;
    if (mZombieFade >= 0)
    {
        aFadeAlpha = ClampInt(255 * mZombieFade / 10, 0, 255);
    }

    Color aColorOverride(255, 255, 255, aFadeAlpha);
    Color aExtraAdditiveColor = Color::Black;
    bool aEnableExtraAdditiveDraw = false;
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        aColorOverride = Color(0, 0, 0, aFadeAlpha);
        aExtraAdditiveColor = Color::Black;
        aEnableExtraAdditiveDraw = false;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOSS && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
    {
        int aGrayness = TodAnimateCurve(0, 39, mBoard->mMainCounter % 40, 155, 255, TodCurves::CURVE_BOUNCE);
        if (mChilledCounter > 0 || mIceTrapCounter > 0)
        {
            int aColdColor = TodAnimateCurve(0, 39, mBoard->mMainCounter % 40, 65, 75, TodCurves::CURVE_BOUNCE);
            aColorOverride = Color(aColdColor, aColdColor, aGrayness, aFadeAlpha);
        }
        else
        {
            aColorOverride = Color(aGrayness, aGrayness, aGrayness, aFadeAlpha);
        }

        aExtraAdditiveColor = Color::Black;
        aEnableExtraAdditiveDraw = false;
    }
    else if (mMindControlled)
    {
        aColorOverride = ZOMBIE_MINDCONTROLLED_COLOR;
        aColorOverride.mAlpha = aFadeAlpha;
        aExtraAdditiveColor = aColorOverride;
        aEnableExtraAdditiveDraw = true;
    }
    else if (mChilledCounter > 0 || mIceTrapCounter > 0)
    {
        aColorOverride = Color(75, 75, 255, aFadeAlpha);
        aExtraAdditiveColor = aColorOverride;
        aEnableExtraAdditiveDraw = true;
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM && mBodyHealth < 100)
    {
        aColorOverride = Color(100, 150, 25, aFadeAlpha);
        aExtraAdditiveColor = aColorOverride;
        aEnableExtraAdditiveDraw = true;
    }

    /*if (mYuckyFaceCounter > 0)
    {
        float mYuckPercent = TodAnimateCurveFloatTime(170, 270, mYuckyFaceCounter, 1, 0, CURVE_LINEAR);
        aColorOverride.mRed = 100 * mYuckPercent + aColorOverride.mRed * (1 - mYuckPercent);
        aColorOverride.mGreen = 150 * mYuckPercent + aColorOverride.mGreen * (1 - mYuckPercent);
        aColorOverride.mBlue = 25 * mYuckPercent + aColorOverride.mBlue * (1 - mYuckPercent);
        aExtraAdditiveColor = aColorOverride;
        aExtraAdditiveColor.mAlpha = 255 * mYuckPercent;
        aEnableExtraAdditiveDraw = true;
    }*/

    if (mJustGotShotCounter > 0 && !IsBobsledTeamWithSled())
    {
        int aGrayness = mJustGotShotCounter * 10;
        Color aHighlightColor(aGrayness, aGrayness, aGrayness, 255);
        aHighlightColor = ColorAdd(aHighlightColor, aExtraAdditiveColor);
        aExtraAdditiveColor = aHighlightColor;
        aEnableExtraAdditiveDraw = true;
    }

    aBodyReanim->mColorOverride = aColorOverride;
    aBodyReanim->mExtraAdditiveColor = aExtraAdditiveColor;
    aBodyReanim->mEnableExtraAdditiveDraw = aEnableExtraAdditiveDraw;

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        DrawBobsledReanim(g, theDrawPos, true);
        aBodyReanim->DrawRenderGroup(g, theBaseRenderGroup);
        DrawBobsledReanim(g, theDrawPos, false);
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        DrawBungeeReanim(g, theDrawPos);
    }
    else if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        DrawDancerReanim(g);
    }
    else
    {
        aBodyReanim->DrawRenderGroup(g, theBaseRenderGroup);
    }

    if (mHelmType != HelmType::HELMTYPE_NONE && mHelmType != HelmType::HELMTYPE_WALLNUT && mHelmType != HelmType::HELMTYPE_TALLNUT)
    {
        if (mMindControlled)
        {
            aBodyReanim->mColorOverride = ZOMBIE_MINDCONTROLLED_COLOR;
            aBodyReanim->mColorOverride.mAlpha = aFadeAlpha;
            aBodyReanim->mExtraAdditiveColor = aBodyReanim->mColorOverride;
            aEnableExtraAdditiveDraw = true;
        }
        else if (mChilledCounter > 0 || mIceTrapCounter > 0) {
            aBodyReanim->mColorOverride = Color(75, 75, 255, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = aBodyReanim->mColorOverride;
            aBodyReanim->mEnableExtraAdditiveDraw = true;
        }
        else {
            aBodyReanim->mColorOverride = Color(255, 255, 255, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = Color::Black;
            aBodyReanim->mEnableExtraAdditiveDraw = false;
        }

        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED) {
            aBodyReanim->mColorOverride = Color(0, 0, 0, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = Color::Black;
            aBodyReanim->mEnableExtraAdditiveDraw = false;
        }
        else if (mHelmetJustGotShotCounter > 0) {
            int aGrayness = mHelmetJustGotShotCounter * 10;
            Color aHighlightColor(aGrayness, aGrayness, aGrayness, 255);
            aBodyReanim->mExtraAdditiveColor = ColorAdd(aHighlightColor, aBodyReanim->mExtraAdditiveColor);
            aBodyReanim->mEnableExtraAdditiveDraw = true;
        }

        g->PushState();
        if (aBodyReanim->mReanimationType == ReanimationType::REANIM_ZOMBIE)
            g->mTransX -= 2; // Some dude offseted the helmet by like 2px to the right in Console!!!!!
        float aHelmetHitOffset = 0.0f;
        if (mHelmetRecoilCounter > 0)
        {
            aHelmetHitOffset = TodAnimateCurveFloat(12, 0, mHelmetRecoilCounter, 3.0f, 0.0f, TodCurves::CURVE_LINEAR);
        }
        g->mTransX += aHelmetHitOffset;
        aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_HELMET);
        g->PopState();
    }

    if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE || mHelmType == HelmType::HELMTYPE_BUCKET || mHelmType == HelmType::HELMTYPE_FOOTBALL || mHelmType == HelmType::HELMTYPE_DIGGER ||
        mHelmType == HelmType::HELMTYPE_BLACK_FOOTBALL)
    {
        aBodyReanim->mColorOverride = aColorOverride;
        aBodyReanim->mExtraAdditiveColor = aExtraAdditiveColor;
        aBodyReanim->mEnableExtraAdditiveDraw = aEnableExtraAdditiveDraw;
        aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_OVER_HELMET);
    }

    if (mShieldType != ShieldType::SHIELDTYPE_NONE)
    {
        if (mMindControlled)
        {
            aBodyReanim->mColorOverride = ZOMBIE_MINDCONTROLLED_COLOR;
            aBodyReanim->mColorOverride.mAlpha = aFadeAlpha;
            aBodyReanim->mExtraAdditiveColor = aBodyReanim->mColorOverride;
            aEnableExtraAdditiveDraw = true;
        }
        else if (mChilledCounter > 0 || mIceTrapCounter > 0) {
            aBodyReanim->mColorOverride = Color(75, 75, 255, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = aBodyReanim->mColorOverride;
            aBodyReanim->mEnableExtraAdditiveDraw = true;
        }
        else {
            aBodyReanim->mColorOverride = Color(255, 255, 255, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = Color::Black;
            aBodyReanim->mEnableExtraAdditiveDraw = false;
        }

        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
        {
            aBodyReanim->mColorOverride = Color(0, 0, 0, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = Color::Black;
            aBodyReanim->mEnableExtraAdditiveDraw = false;
        }
        else if (mShieldJustGotShotCounter > 0)
        {
            int aGrayness = mShieldJustGotShotCounter * 10;
            Color aHighlightColor(aGrayness, aGrayness, aGrayness, 255);
            aBodyReanim->mExtraAdditiveColor = ColorAdd(aHighlightColor, aBodyReanim->mExtraAdditiveColor);
            aBodyReanim->mEnableExtraAdditiveDraw = true;
        }

        float aShieldHitOffset = 0.0f;
        if (mShieldRecoilCounter > 0)
        {
            aShieldHitOffset = TodAnimateCurveFloat(12, 0, mShieldRecoilCounter, 3.0f, 0.0f, TodCurves::CURVE_LINEAR);
        }

        g->PushState();
        g->mTransX += aShieldHitOffset;
        aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_SHIELD);
        g->PopState();
    }

    if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER || mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_TRASHCAN || mShieldType == ShieldType::SHIELDTYPE_LADDER)
    {
        aBodyReanim->mColorOverride = aColorOverride;
        aBodyReanim->mExtraAdditiveColor = aExtraAdditiveColor;
        aBodyReanim->mEnableExtraAdditiveDraw = aEnableExtraAdditiveDraw;
        aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_OVER_SHIELD);
    }

    g->ClearClipRect();
    g->PopState();
}

//0x52D6D0
int Zombie::GetHelmDamageIndex()
{
    if (mHelmHealth < mHelmMaxHealth / 3)
    {
        return 2;
    }

    if (mHelmHealth < mHelmMaxHealth * 2 / 3)
    {
        return 1;
    }

    return 0;
}

//0x52D710
int Zombie::GetBodyDamageIndex()
{
    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        if (mBodyHealth < mBodyMaxHealth / 2)
        {
            return 2;
        }

        if (mBodyHealth < mBodyMaxHealth * 4 / 5)
        {
            return 1;
        }

        return 0;
    }
    else
    {
        if (mBodyHealth < mBodyMaxHealth / 3)
        {
            return 2;
        }

        if (mBodyHealth < mBodyMaxHealth * 2 / 3)
        {
            return 1;
        }

        return 0;
    }
}

//0x52D780
int Zombie::GetShieldDamageIndex()
{
    if (mShieldHealth < mShieldMaxHealth / 3)
    {
        return 2;
    }

    if (mShieldHealth < mShieldMaxHealth * 2 / 3)
    {
        return 1;
    }

    return 0;
}

//0x52D7C0
void Zombie::DrawBungeeCord(Graphics* g, int theOffsetX, int theOffsetY)
{
    int aCordCelHeight = IMAGE_BUNGEECORD->GetCelHeight() * mScaleZombie;
    float aPosX, aPosY;
    GetTrackPosition("Zombie_bungi_body", aPosX, aPosY);

    g->PushState();
    g->SetColorizeImages(true);
    g->SetColor(Color::White);
    g->SetLinearBlend(false);

    bool aSetClip = false;
    if (IsOnBoard() && mApp->IsFinalBossLevel())
    {
        Zombie* aBoss = mBoard->GetBossZombie();

        int aClipAmount = 55;
        if (aBoss->mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE)
        {
            Reanimation* aBossReanim = mApp->ReanimationGet(aBoss->mBodyReanimID);
            aClipAmount = TodAnimateCurveFloatTime(0.0f, 0.2f, aBossReanim->mAnimTime, 55.0f, 0.0f, TodCurves::CURVE_LINEAR);
        }
        else if (aBoss->mZombiePhase == ZombiePhase::PHASE_BOSS_IDLE)
        {
            aClipAmount = 0;
        }

        if (mTargetCol > aBoss->mTargetCol)
        {
            g->SetClipRect(Rect(-g->mTransX, aClipAmount - g->mTransY, BOARD_WIDTH, BOARD_HEIGHT));
            aSetClip = true;
        }
    }


    const bool IS_CHILLED = mChilledCounter > 0 || mIceTrapCounter > 0;

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED){
        g->SetColor(Color::Black);
    }
    else if (mMindControlled) {
        g->SetColor(ZOMBIE_MINDCONTROLLED_COLOR);
    }
    else if (IS_CHILLED) {
        g->SetColor(Color(75, 75, 255));
    }

    if (mJustGotShotCounter > 0)
    {   
        int aGrayness = mJustGotShotCounter * 10;
        Color aHighlightColor(aGrayness, aGrayness, aGrayness, 255);
        g->mColor = ColorAdd(aHighlightColor, g->mColor);
    }

    for (float y = aPosY - aCordCelHeight; y > -aCordCelHeight - mApp->mDDInterface->mWideScreenOffsetY; y -= aCordCelHeight)
    {
        TodDrawImageScaledF(g, IMAGE_BUNGEECORD, theOffsetX + 61.0f - 4.0f / mScaleZombie, y - mPosY + 1, mScaleZombie, mScaleZombie);
    }


    if (mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED && (mMindControlled || IS_CHILLED || mJustGotShotCounter > 0)) {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        for (float y = aPosY - aCordCelHeight; y > -aCordCelHeight - mApp->mDDInterface->mWideScreenOffsetY; y -= aCordCelHeight)
        {
            TodDrawImageScaledF(g, IMAGE_BUNGEECORD, theOffsetX + 61.0f - 4.0f / mScaleZombie, y - mPosY + 1, mScaleZombie, mScaleZombie);
        }
    }

/*if (aSetClip)
    {
        g->ClearClipRect();
    }*/

    g->PopState();
}

//0x52D9E0
// 泳池黑夜: 这些僵尸的 reanim 里没有原版 anim_swim 轨道, 水里只能播走路动画,
// 这里在水路时给它们放慢动画 + 加一点上下浮动, 看起来更接近"踩水/游泳".
static bool IZombieIsPoolNightDuckyTubeType(ZombieType theZombieType)
{
    return theZombieType == ZombieType::ZOMBIE_NEWSPAPER ||
        theZombieType == ZombieType::ZOMBIE_YETI ||
        theZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX ||
        theZombieType == ZombieType::ZOMBIE_BACKUP_DANCER ||
        theZombieType == ZombieType::ZOMBIE_LADDER ||
        theZombieType == ZombieType::ZOMBIE_FOOTBALL ||
        theZombieType == ZombieType::ZOMBIE_IMP;
}

void Zombie::GetDrawPos(ZombieDrawPosition& theDrawPos)
{
    theDrawPos.mImageOffsetX = mPosX - mX;
    theDrawPos.mImageOffsetY = mPosY - mY;

    if (mIsEating)
    {
        theDrawPos.mHeadX = 47;
        theDrawPos.mHeadY = 4;
    }
    else
    {
        switch (mFrame)
        {
        case 0:
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 2;
            break;
        case 1:
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 1;
            break;
        case 2:
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 2;
            break;
        case 3:
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 4;
            break;
        case 4:
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 5;
            break;
        case 5:
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 4;
            break;
        case 6:
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 2;
            break;
        case 7:
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 1;
            break;
        case 8:
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 2;
            break;
        case 9:
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 4;
            break;
        case 10:
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 5;
            break;
        default:
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 4;
            break;
        }
    }

    theDrawPos.mArmY = theDrawPos.mHeadY / 2;

    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_FOOTBALL:
#ifdef _HAS_NEW_GIGA_ZOMBIES
    case ZombieType::ZOMBIE_BLACK_FOOTBALL:
#endif
        theDrawPos.mImageOffsetY -= 16.0f;
        break;
    case ZombieType::ZOMBIE_YETI:
        theDrawPos.mImageOffsetY -= 20.0f;
        break;
    case ZombieType::ZOMBIE_CATAPULT:
        theDrawPos.mImageOffsetX -= 25.0f;
        theDrawPos.mImageOffsetY -= 18.0f;
        break;
    case ZombieType::ZOMBIE_POGO:
        theDrawPos.mImageOffsetY += 16.0f;
        break;
    case ZombieType::ZOMBIE_BALLOON:
        theDrawPos.mImageOffsetY += 17.0f;
        break;
    case ZombieType::ZOMBIE_POLEVAULTER:
        theDrawPos.mImageOffsetX -= 6.0f;
        theDrawPos.mImageOffsetY -= 11.0f;
        break;
    case ZombieType::ZOMBIE_ZAMBONI:
        theDrawPos.mImageOffsetX += 68.0f;
        theDrawPos.mImageOffsetY -= 23.0f;
        break;
    case ZombieType::ZOMBIE_GARGANTUAR:
    case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
        theDrawPos.mImageOffsetY -= 8.0f;
        break;
    case ZombieType::ZOMBIE_BOBSLED:
        theDrawPos.mImageOffsetY -= 12.0f;
        break;
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    case ZombieType::ZOMBIE_DOG:
        theDrawPos.mImageOffsetY += 50.0f;
        break;
#endif
    }

    if (mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE)
    {
        theDrawPos.mBodyY = -mAltitude;

        if (mInPool)
        {
            theDrawPos.mClipHeight = theDrawPos.mBodyY;
        }
        else
        {
            float aHeightLimit = min(mPhaseCounter, 40.0f);
            theDrawPos.mClipHeight = theDrawPos.mBodyY + aHeightLimit;
        }

        if (IsOnHighGround())
        {
            theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
        }

        return;
    }
    
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_dolphinrider_dolphininwater");
        const bool isDolphinClipped = !aTrackInstance->mIgnoreClipRect;

        if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL)
        {
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

            if (aBodyReanim->mAnimTime >= 0.56f && aBodyReanim->mAnimTime <= 0.65f)  // 跳上海豚的起跳过程
            {
                theDrawPos.mClipHeight = 0.0f;
            }
            else if (aBodyReanim->mAnimTime >= 0.75f)  // 跳上海豚的下落过程
            {
                theDrawPos.mClipHeight = -mAltitude - 10.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING && isDolphinClipped && mInPool)
        {
            theDrawPos.mImageOffsetX += 70.0f;  // 额外 70 像素的横坐标偏移用于弥补跳上海豚后的 mPosX -= 70.0f

            if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
            {
                theDrawPos.mClipHeight = -mAltitude - 15.0f;
            }
            else
            {
                theDrawPos.mClipHeight = -mAltitude - 10.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
        {
            theDrawPos.mImageOffsetX += 70.0f + mAltitude;

            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            if (aBodyReanim->mAnimTime <= 0.06f)  // 起跳出水之前
            {
                theDrawPos.mClipHeight = -mAltitude - 10.0f;
            }
            else if (aBodyReanim->mAnimTime >= 0.5f && aBodyReanim->mAnimTime <= 0.76f) // 起跳过程中（脱离水面后至重新入水前）
            {
                theDrawPos.mClipHeight = -13.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING && mInPool)
        {
            theDrawPos.mImageOffsetY += 50.0f;  // 额外 50 像素的横坐标偏移用于弥补跳跃过程中前进的距离

            if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING && mInPool)
            {
                theDrawPos.mClipHeight = -mAltitude + 44.0f;
            }
            else if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
            {
                theDrawPos.mClipHeight = -mAltitude + 36.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING && mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
        {
            theDrawPos.mClipHeight = -mAltitude;
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN && mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
        {
            theDrawPos.mClipHeight = -mAltitude;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;

        if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
        {
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            if (aBodyReanim->mAnimTime >= 0.8f)  // 入水后
            {
                theDrawPos.mClipHeight = -10.0f;
            }
        }
        else if (mInPool)
        {
            theDrawPos.mClipHeight = -mAltitude - 5.0f;
            theDrawPos.mClipHeight += 20.0f - 20.0f * mScaleZombie;
        }
    }
    else if (mInPool)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = -mAltitude - 7.0f;
        theDrawPos.mClipHeight += 10.0f - 10.0f * mScaleZombie;

        if (mIsEating)
        {
            theDrawPos.mClipHeight += 7.0f;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = -mAltitude;

        if (IsOnHighGround())
        {
            theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE)
    {
        theDrawPos.mBodyY = -mAltitude;

        if (mPhaseCounter > 20)
        {
            theDrawPos.mClipHeight = -mAltitude;
        }
        else
        {
            theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mImageOffsetX -= 18.0f;

        if (IsOnHighGround())
        {
            theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
        }

        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
    }
    else
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
    }

    // 泳池黑夜: 水路里的"贴图游泳圈"僵尸加一点上下浮动(原版没有 anim_swim, 只能靠这种方式接近踩水)
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && mInPool && IZombieIsPoolNightDuckyTubeType(mZombieType))
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim != nullptr)
        {
            theDrawPos.mImageOffsetY += sinf(aBodyReanim->mAnimTime * 12.5663706f) * 3.0f;
        }
    }
}

//0x52DF90
int Zombie::GetDancerFrame()
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_UI || IsImmobilizied())
        return 0;

    int aFrameLength = 20;
    int aFramesCount = 23;
    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
    {
        aFramesCount = 11;
        aFrameLength = 10;
    }

    if (mBoard)
    {
        return (mBoard->mMainCounter % (aFrameLength * aFramesCount)) / aFrameLength;  // 修复“女仆秘籍”
    }
    else
    {
        return (mApp->mAppCounter % (aFrameLength * aFramesCount)) / aFrameLength;
    }

}

//0x52DFE0
// GOTY @Patoke: 0x53E900
ZombiePhase Zombie::GetDancerPhase()
{
    int aFrame = GetDancerFrame();

    return
        aFrame <= 11 || aFrame > 21 ? ZombiePhase::PHASE_DANCER_DANCING_LEFT :
        aFrame <= 12 ? ZombiePhase::PHASE_DANCER_WALK_TO_RAISE : 
        aFrame <= 15 ? ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 :
        aFrame <= 18 ? ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 :
        aFrame <= 21 ? ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2 :
        ZombiePhase::PHASE_DANCER_RAISE_LEFT_2;
}

//0x52E020
void Zombie::DrawIceTrap(Graphics* g, const ZombieDrawPosition& theDrawPos, bool theFront)
{
    if (mInPool || mZombieType == ZombieType::ZOMBIE_BOSS)
        return;

    float aOffsetX = 46.0f;
    float aOffsetY = theDrawPos.mBodyY + 92.0f;
    float aScale = 1.0f;
    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_POGO:
        aOffsetX -= 10.0f;
        aOffsetY += 20.0f;
        break;
    case ZombieType::ZOMBIE_GARGANTUAR:
    case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
        aOffsetX -= 20.0f;
        aOffsetY -= 7.0f;
        aScale = 1.6f;
        break;
    case ZombieType::ZOMBIE_BUNGEE:
        aOffsetX -= 45.0f;
        aOffsetY -= 23.0f;
        aScale = 1.2f;
        break;
    case ZombieType::ZOMBIE_DIGGER:
        aOffsetX -= 27.0f;
        break;
    case ZombieType::ZOMBIE_CATAPULT:
        aOffsetX += 32.0f;
        break;
    case ZombieType::ZOMBIE_BALLOON:
        aOffsetX -= 9.0f;
        aOffsetY += 27.0f;
        break;
    }

    TodDrawImageScaledF(g, theFront ? IMAGE_ICETRAP : IMAGE_ICETRAP2, aOffsetX, aOffsetY, aScale, aScale);
}

//0x52E150
void Zombie::DrawButter(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
    float aOffsetX = mPosX + theDrawPos.mImageOffsetX + theDrawPos.mHeadX + 11.0f;
    float aOffsetY = mPosY + theDrawPos.mImageOffsetY + theDrawPos.mHeadY + theDrawPos.mBodyY + 21.0f;
    float aScale = 1.0f;
    if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING)
    {
        GetTrackPosition("anim_head_look", aOffsetX, aOffsetY);
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        GetTrackPosition("Zombie_catapult_driver_head", aOffsetX, aOffsetY);
    }
    else if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("anim_head1", aOffsetX, aOffsetY);
    }
    aOffsetX -= mPosX + 29.0f;
    aOffsetY -= mPosY + 36.0f;

    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_POGO:
        aOffsetY -= 5.0f;
        break;
    case ZombieType::ZOMBIE_GARGANTUAR:
    case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
        aOffsetX -= 5.0f;
        aOffsetY -= 15.0f;
        aScale = 1.2f;
        break;
    case ZombieType::ZOMBIE_SQUASH_HEAD:
        aOffsetX += 6.0f;
        aOffsetY -= 9.0f;
        break;
    case ZombieType::ZOMBIE_WALLNUT_HEAD:
        aOffsetX -= 6.0f;
        aOffsetY -= 1.0f;
        break;
    case ZombieType::ZOMBIE_TALLNUT_HEAD:
        aOffsetX -= 24.0f;
        aOffsetY -= 39.0f;
        break;
    }

    Image* aImage = IMAGE_REANIM_CORNPULT_BUTTER_SPLAT;

    if (mButterFilterEffect != FilterEffect::FILTER_EFFECT_NONE) {
        aImage = FilterEffectGetImage(aImage, FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT);
    }

    TodDrawImageScaledF(g, aImage, aOffsetX, aOffsetY, aScale, aScale);
}

// ============================================================================
// PvZ Toolkit 修改器: "显示植物和僵尸血量" (TK_CHEAT_SHOW_HEALTH) - 僵尸侧
// 仅在桥接标志位打开时使用下面的增强版血条; 只打开原版 mShowHealthBar 时
// 仍然走原来的绘制代码, 外观与行为完全不变.
// ============================================================================
namespace
{
    // 僵尸血量以一颗豌豆的伤害为单位: 1 颗豌豆 = 20 点伤害.
    // 显示"还需要打多少颗豌豆": 向上取整, 因为哪怕只差 1 点血也要再打一颗豌豆.
    const int TOOLKIT_PEA_DAMAGE = 20;

    int ToolkitHealthToPeas(int theHealth)
    {
        if (theHealth <= 0)
            return 0;

        return (theHealth + TOOLKIT_PEA_DAMAGE - 1) / TOOLKIT_PEA_DAMAGE;
    }

    // 僵尸的"临界值": 本体血量低于 mBodyMaxHealth/3 时断头并进入垂死状态, 之后血量会自己掉光,
    // 玩家不需要再打掉这段血, 所以显示时不计入。
    // 断头判定是 mBodyHealth < mBodyMaxHealth/3 (整数除法), 因此临界值 = bodyMax/3 - 1:
    //   普通僵尸 bodyMax=270 -> 89;  IZE 小鬼 bodyMax=70 -> 22。
    // 不能掉头的僵尸(巨人/冰车/蹦极/投篮车/气球等)没有临界值。
    int ToolkitZombieCriticalHealth(Zombie* theZombie)
    {
        if (theZombie == nullptr || !theZombie->CanLoseBodyParts())
            return 0;

        int aCritical = theZombie->mBodyMaxHealth / 3 - 1;
        return aCritical > 0 ? aCritical : 0;
    }

    // 原始血条偏移(与原版 HEALTH_POSX/HEALTH_POSY 完全一致), 屏幕位置由全局绘制 pass 统一计算.
    void ToolkitGetZombieHealthPos(Zombie* theZombie, int& thePosX, int& thePosY)
    {
        float aScale = theZombie->mScaleZombie;
        int aPosY = (theZombie->mHelmType != HelmType::HELMTYPE_NONE || theZombie->mZombieType == ZombieType::ZOMBIE_FOOTBALL
#ifdef _HAS_NEW_GIGA_ZOMBIES
            || theZombie->mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
            || theZombie->mZombieType == ZombieType::ZOMBIE_DANCER ? -30 : -15) - theZombie->mAltitude + (int)((1.0f - aScale) * 120);
        int aPosX = theZombie->IsWalkingBackwards() ? -25 + 80 : 25;
        if (theZombie->mZombiePhase == ZombiePhase::PHASE_BALLOON_WALKING || theZombie->mZombieType == ZombieType::ZOMBIE_IMP)
            aPosY += 40;
        if (theZombie->mZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombie->mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
            aPosY -= 60;
        if (theZombie->mInPool && theZombie->mZombieType == ZombieType::ZOMBIE_SNORKEL)
        {
            aPosY += 40;
            aPosX -= 20;

            if (theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL ||
                theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT)
                aPosY += 40;

            if (theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL ||
                theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL ||
                theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
                aPosY += 20;
        }

        thePosX = aPosX;
        thePosY = aPosY;
    }

    // 与 ToolkitDrawZombieHealth 内部完全一致的显示文本(全局布局测宽用).
    // 2026-12-09: 血量标签附加状态(冰冻剩余时间 / 舞王下次召唤时间), 单位秒(游戏逻辑 100 帧/秒).
    // 2026-12-10: 新增寒冰减速(CHI)和黄油定身(BTR)剩余时间; 普通僵尸和魅惑僵尸都走这里,
    //   不做魅惑判断。FRZ 是 mIceTrapCounter 的完全冻结，CHI 是冰豌豆等的减速，二者可同时显示。
    //   黄油定身用 mButteredCounter(ApplyButter 里设为 400 帧 = 4 秒).
    SexyString ToolkitGetZombieStatusText(Zombie* theZombie)
    {
        SexyString aStatusText;
        if (theZombie == nullptr)
            return aStatusText;

        if (theZombie->mIceTrapCounter > 0)
            aStatusText += StrFormat(_S("  FRZ %.1fs"), theZombie->mIceTrapCounter / 100.0f);

        if (theZombie->mChilledCounter > 0)
            aStatusText += StrFormat(_S("  CHI %.1fs"), theZombie->mChilledCounter / 100.0f);

        if (theZombie->mButteredCounter > 0)
            aStatusText += StrFormat(_S("  BTR %.1fs"), theZombie->mButteredCounter / 100.0f);

        if (theZombie->mZombieType == ZombieType::ZOMBIE_DANCER && theZombie->mSummonCounter > 0)
            aStatusText += StrFormat(_S("  SUM %.1fs"), theZombie->mSummonCounter / 100.0f);

        if (theZombie->mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD && theZombie->mPhaseCounter > 0)
            aStatusText += StrFormat(_S("  EXP %.1fs"), theZombie->mPhaseCounter / 100.0f);

        return aStatusText;
    }

    // 血量文字字体: 系统 Arial(SDL3_ttf). 首次使用时创建, 不改变 Board 内存布局/存档偏移.
    // 打开失败(缺字体/Android stub)时回退到游戏内置字体, 行为与原版一致.
    SDL3Font* gToolkitHealthFont = nullptr;

    Font* ToolkitGetHealthFont()
    {
        if (gToolkitHealthFont == nullptr)
        {
            SDL3Font* aFont = new SDL3Font("C:\\Windows\\Fonts\\arial.ttf", 10, true);
            if (aFont->mFont == nullptr)
            {
                delete aFont;
                return Sexy::FONT_BRIANNETOD12;
            }
            aFont->SetActive(true);
            gToolkitHealthFont = aFont;
        }
        return gToolkitHealthFont;
    }

    // SDL3Font 直接画到 renderer, 不认 Graphics 的平移; 内置 ImageFont 由 TodDrawString 处理平移.
    void ToolkitDrawHealthText(Graphics* g, const SexyString& theText,
        int thePosX, int thePosY, DrawStringJustification theJustification, const Color& theColor)
    {
        Font* aFont = ToolkitGetHealthFont();
        if (dynamic_cast<SDL3Font*>(aFont) == nullptr)
        {
            TodDrawString(g, theText, thePosX, thePosY, aFont, theColor, theJustification);
            return;
        }

        int aWidth = aFont->StringWidth(theText);
        float aDrawX = (float)thePosX;
        if (theJustification == DrawStringJustification::DS_ALIGN_CENTER)
            aDrawX -= aWidth / 2.0f;
        else if (theJustification == DrawStringJustification::DS_ALIGN_RIGHT)
            aDrawX -= aWidth;
        aFont->DrawString(g, (int)(aDrawX + g->mTransX), (int)(thePosY + g->mTransY),
            theText, theColor, Rect(0, 0, BOARD_WIDTH + 400, BOARD_HEIGHT + 400));
    }

    void ToolkitGetZombieHealthDisplayText(Zombie* theZombie, bool& theDead, bool& theShieldRow, SexyString& theText)
    {
        theDead = theZombie->IsDeadOrDying() || !theZombie->mHasHead ||
            theZombie->mBodyHealth <= ToolkitZombieCriticalHealth(theZombie);
        theShieldRow = false;
        if (theDead)
        {
            theText = _S("0");
            return;
        }

        bool aHasHelm = theZombie->mHelmType != HelmType::HELMTYPE_NONE;
        bool aHasShield = theZombie->mShieldType != ShieldType::SHIELDTYPE_NONE;
        bool aHasFlying = theZombie->IsFlying() && theZombie->mFlyingHealth > 0;
        int aCriticalHealth = ToolkitZombieCriticalHealth(theZombie);

        int aFlyingHealth = aHasFlying ? theZombie->mFlyingHealth : 0;
        int aFlyingMaxHealth = aHasFlying ? theZombie->mFlyingMaxHealth : 0;
        int aShieldHealth = (aHasShield ? theZombie->mShieldHealth : 0) + aFlyingHealth;
        int aShieldMaxHealth = (aHasShield ? theZombie->mShieldMaxHealth : 0) + aFlyingMaxHealth;
        theShieldRow = (aHasShield || aHasFlying) && aShieldMaxHealth > 0;

        int aBodyRowHealth = theZombie->mBodyHealth;
        if (aHasHelm)
        {
            aBodyRowHealth += theZombie->mHelmHealth;
            if (!theShieldRow)
                aBodyRowHealth += aFlyingHealth;
        }
        aBodyRowHealth -= aCriticalHealth;
        if (aBodyRowHealth < 0)
            aBodyRowHealth = 0;

        if (theShieldRow)
            theText = StrFormat(_S("%d/%d"), ToolkitHealthToPeas(aBodyRowHealth), ToolkitHealthToPeas(aShieldHealth));
        else
            theText = StrFormat(_S("%d"), ToolkitHealthToPeas(aBodyRowHealth));

        theText += ToolkitGetZombieStatusText(theZombie);
    }

    float ToolkitHealthPercent(int theHealth, int theMaxHealth)
    {
        if (theMaxHealth <= 0)
            return 0.0f;

        float aPercent = (float)theHealth / (float)theMaxHealth;
        if (aPercent < 0.0f)
            return 0.0f;
        if (aPercent > 1.0f)
            return 1.0f;
        return aPercent;
    }

    // 3 阶段配色: > 2/3 绿, > 1/3 黄, 其余红.
    Color ToolkitHealthStageColor(float thePercent)
    {
        if (thePercent > 2.0f / 3.0f)
            return Color(75, 255, 75);
        if (thePercent > 1.0f / 3.0f)
            return Color(255, 255, 75);
        return Color(255, 75, 75);
    }

    // 白字黑描边；系统 Arial 通过 SDL3_ttf 纹理绘制并补偿 Graphics 平移。
    void ToolkitDrawOutlinedText(Graphics* g, const SexyString& theText,
        int thePosX, int thePosY, DrawStringJustification theJustification)
    {
        ToolkitDrawHealthText(g, theText, thePosX - 1, thePosY, theJustification, Color::Black);
        ToolkitDrawHealthText(g, theText, thePosX + 1, thePosY, theJustification, Color::Black);
        ToolkitDrawHealthText(g, theText, thePosX, thePosY - 1, theJustification, Color::Black);
        ToolkitDrawHealthText(g, theText, thePosX, thePosY + 1, theJustification, Color::Black);
        ToolkitDrawHealthText(g, theText, thePosX, thePosY, theJustification, Color::White);
    }

    // 50x5 血条: 暗红底 + 阶段色填充 + 黑色边框.
    void ToolkitDrawHealthBar(Graphics* g, int thePosX, int thePosY, float thePercent, const Color& theFillColor)
    {
        g->SetColor(Color(110, 25, 25));
        g->FillRect(thePosX, thePosY, 50, 5);

        if (thePercent > 0.0f)
        {
            g->SetColor(theFillColor);
            g->FillRect(thePosX, thePosY, (int)(50 * thePercent), 5);
        }

        g->SetColor(Color::Black);
        g->DrawRect(thePosX, thePosY, 50, 5);
    }

    // 增强版僵尸血条:
    // - 一类防具(头盔): 只画一行总血量(本体+头盔, 有飞行血时并入), 颜色按头盔剩余比例分 3 阶段;
    // - 二类防具(铁门/报纸/梯子等): 画本体行 + 防具行两行, 各自按剩余比例填充和分阶段配色;
    // - 同时有一类+二类防具: 总血量一行 + 防具单独一行;
    // - 没有防具时只画本体一行; 气球等的飞行血算作防具行.
    // 数字单位是豌豆伤害(向上取整), 并扣掉"临界值"(断头后自动掉的那段血, 玩家不用打),
    // 两行时合并成 "本体/防具" 画在上面一行的上方, 避免两行数字互相遮挡.
    void ToolkitDrawZombieHealth(Graphics* g, Zombie* theZombie, int thePosX, int thePosY, bool theTextBelow)
    {
        bool aHasHelm = theZombie->mHelmType != HelmType::HELMTYPE_NONE;
        bool aHasShield = theZombie->mShieldType != ShieldType::SHIELDTYPE_NONE;
        bool aHasFlying = theZombie->IsFlying() && theZombie->mFlyingHealth > 0;

        int aCriticalHealth = ToolkitZombieCriticalHealth(theZombie);

        int aFlyingHealth = aHasFlying ? theZombie->mFlyingHealth : 0;
        int aFlyingMaxHealth = aHasFlying ? theZombie->mFlyingMaxHealth : 0;
        int aShieldHealth = (aHasShield ? theZombie->mShieldHealth : 0) + aFlyingHealth;
        int aShieldMaxHealth = (aHasShield ? theZombie->mShieldMaxHealth : 0) + aFlyingMaxHealth;
        bool aDrawShieldRow = (aHasShield || aHasFlying) && aShieldMaxHealth > 0;

        int aBodyRowHealth = theZombie->mBodyHealth;
        int aBodyRowMaxHealth = theZombie->mBodyMaxHealth;
        Color aBodyRowColor = ToolkitHealthStageColor(ToolkitHealthPercent(aBodyRowHealth, aBodyRowMaxHealth));

        if (aHasHelm)
        {
            // 一类防具: 一行显示本体 + 头盔的总血量; 没有防具行时把飞行血也算进这一行.
            aBodyRowHealth += theZombie->mHelmHealth;
            aBodyRowMaxHealth += theZombie->mHelmMaxHealth;
            if (!aDrawShieldRow)
            {
                aBodyRowHealth += aFlyingHealth;
                aBodyRowMaxHealth += aFlyingMaxHealth;
            }

            float aHelmPercent = theZombie->mHelmMaxHealth > 0 ? theZombie->mHelmHealth / (float)theZombie->mHelmMaxHealth : 1.0f;
            aBodyRowColor = ToolkitHealthStageColor(aHelmPercent);
        }

        // 临界值不算: 断头后自动掉血的那段不计入玩家要打掉的血量.
        aBodyRowHealth -= aCriticalHealth;
        aBodyRowMaxHealth -= aCriticalHealth;
        if (aBodyRowHealth < 0)
            aBodyRowHealth = 0;
        if (aBodyRowMaxHealth <= 0)
            aBodyRowMaxHealth = 1;

        float aBodyRowPercent = ToolkitHealthPercent(aBodyRowHealth, aBodyRowMaxHealth);

        if (!aDrawShieldRow)
        {
            ToolkitDrawHealthBar(g, thePosX, thePosY, aBodyRowPercent, aBodyRowColor);
            // TodDrawString 的 Y 是基线, 字形画在 Y 上方; 让数字紧贴血条(间隙约 2px).
            Font* aFont = ToolkitGetHealthFont();
            int aTextY = theTextBelow ? thePosY + 6 + aFont->GetAscent() : thePosY - 2;
            SexyString aHealthText = StrFormat(_S("%d"), ToolkitHealthToPeas(aBodyRowHealth));
            aHealthText += ToolkitGetZombieStatusText(theZombie);
            ToolkitDrawOutlinedText(g, aHealthText, thePosX + 25, aTextY, DrawStringJustification::DS_ALIGN_CENTER);
            return;
        }

        // 两行: 本体(或总血量)行沿用原版 HEALTH_POSY, 防具行放在它上方 6px.
        float aShieldPercent = ToolkitHealthPercent(aShieldHealth, aShieldMaxHealth);
        Color aShieldColor = ToolkitHealthStageColor(aShieldPercent);

        ToolkitDrawHealthBar(g, thePosX, thePosY, aBodyRowPercent, aBodyRowColor);
        ToolkitDrawHealthBar(g, thePosX, thePosY - 6, aShieldPercent, aShieldColor);
        Font* aFont = ToolkitGetHealthFont();
        int aTextY = theTextBelow ? thePosY + 6 + aFont->GetAscent() : thePosY - 9;
        SexyString aHealthText = StrFormat(_S("%d/%d"), ToolkitHealthToPeas(aBodyRowHealth), ToolkitHealthToPeas(aShieldHealth));
        aHealthText += ToolkitGetZombieStatusText(theZombie);
        ToolkitDrawOutlinedText(g, aHealthText,
            thePosX + 25, aTextY, DrawStringJustification::DS_ALIGN_CENTER);
    }

    // 断头/死亡阶段: 血量已经归零, 但僵尸本体还在播放倒地动画. 此时按用户要求显示 0,
    // 不再显示死亡前的剩余血量.
    void ToolkitDrawZombieHealthDead(Graphics* g, int thePosX, int thePosY, bool theTextBelow)
    {
        g->SetColor(Color(110, 25, 25));
        g->FillRect(thePosX, thePosY, 50, 5);
        g->SetColor(Color::Black);
        g->DrawRect(thePosX, thePosY, 50, 5);
        Font* aFont = ToolkitGetHealthFont();
        int aTextY = theTextBelow ? thePosY + 6 + aFont->GetAscent() : thePosY - 3;
        ToolkitDrawOutlinedText(g, _S("0"), thePosX + 25, aTextY, DrawStringJustification::DS_ALIGN_CENTER);
    }
}

// 植物血量(Plant.cpp)复用同一套字体/描边绘制, 保持植物与僵尸标签风格一致.
Font* ToolkitGetZombieHealthFont()
{
    return ToolkitGetHealthFont();
}

void ToolkitDrawZombieHealthString(Graphics* g, const SexyString& theText, int thePosX, int thePosY,
    DrawStringJustification theJustification, const Color& theColor)
{
    ToolkitDrawHealthText(g, theText, thePosX, thePosY, theJustification, theColor);
}

//0x52E2E0
void Zombie::Draw(Graphics* g)
{
    if (mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
        return;

    if (mSquished)
    {
        // 倭瓜压扁动画: 图案已在快照时按脚底压扁, 用与活着时相同的 g 变换在 (-256,-256) 绘制,
        // 与活着的僵尸逐点重合(底部对齐), 结束前淡出
        g->PushState();
        g->SetLinearBlend(true);
        if (mSquishedCountdown < 60)
        {
            int anAlpha = ClampInt(255 * mSquishedCountdown / 10, 0, 255);
            g->SetColorizeImages(true);
            g->SetColor(Color(255, 255, 255, anAlpha));
        }
        if (mSquishedImage != nullptr)
        {
            SDL3Image* aSquishTexture = dynamic_cast<SDL3Image*>(mSquishedImage);
            if (aSquishTexture != nullptr && aSquishTexture->mCacheSquishDrawFallback)
            {
                // 纹理回读不可用的兜底: 这张是“未压扁”的静态快照纹理, 绘制时以快照里的
                // 脚底为轴纵向压缩到 1/4(只缩放这张静态纹理, 不是缩放活体动画)。
                const int CANVAS = 512;
                int aFeetY = aSquishTexture->mCacheSquishFeetY;
                int aDestY = (int)(0.75f * (float)aFeetY - 256.0f + 0.5f);
                g->DrawImage(mSquishedImage, Rect(-256, aDestY, CANVAS, CANVAS / 4), Rect(0, 0, CANVAS, CANVAS));
            }
            else
            {
                g->DrawImage(mSquishedImage, -256.0f, -256.0f);
            }
        }
        g->PopState();
        return;
    }


    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);

    if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON && !SetupDrawZombieWon(g))
        return;

    if (mIceTrapCounter > 0)
    {
        DrawIceTrap(g, aDrawPos, false);
    }
    if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || mFromWave == Zombie::ZOMBIE_WAVE_UI)
    {
        if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
        {
            DrawReanim(g, aDrawPos, RENDER_GROUP_NORMAL);
        }
        else
        {
            DrawZombie(g, aDrawPos);
        }
    }
    if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT)
    {
        DrawIZombiePoolNightDuckyTube(g);
    }
    if (mIceTrapCounter > 0)
    {
        DrawIceTrap(g, aDrawPos, true);
    }
    if (mButteredCounter > 0)
    {
        DrawButter(g, aDrawPos);
    }

    if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
    {
        g->PushState();
        MakeParentGraphicsFrame(g);
        g->mTransY += aDrawPos.mBodyY;

        if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
        {
            float aDrawHeight = 120.0f - aDrawPos.mClipHeight + 21.0f;
            g->ClipRect(mX + aDrawPos.mImageOffsetX - 400.0f, mY + aDrawPos.mImageOffsetY - 28.0f, 920, aDrawHeight);
        }

        AttachmentDraw(mAttachmentID, g, false);
        g->PopState();
    }

    g->ClearClipRect();

    bool aToolkitShowHealth = (gPvzToolkitBridge.flags & TK_CHEAT_SHOW_HEALTH) != 0;
    // 修改器"显示血量"移到 Board::Draw 末尾统一绘制(最顶层 + 全局避让, 不会被别的僵尸图层盖住),
    // 这里只保留原版 mShowHealthBar 的绘制, 且 TK 打开时不再重复画原版血条.
    if (!aToolkitShowHealth && mZombieType != ZombieType::ZOMBIE_BOSS && IsOnBoard() &&
        mApp->mShowHealthBar && mHasHead && !IsDeadOrDying() &&
        !mApp->IsWhackAZombieLevel() &&
        (EffectedByDamage(1U) || EffectedByDamage(2U) || EffectedByDamage(4U) || EffectedByDamage(8U) || EffectedByDamage(129U) && mMindControlled)
        ) {

        int HEALTH_POSX = 0;
        int HEALTH_POSY = 0;
        ToolkitGetZombieHealthPos(this, HEALTH_POSX, HEALTH_POSY);

        // ---- 原版 mShowHealthBar 血条(未开启 TK_CHEAT_SHOW_HEALTH 时保持原样) ----
        g->SetColor(Color(255, 75, 75));
        g->FillRect(HEALTH_POSX, HEALTH_POSY, 50, 5);

        g->SetColor(Color(255, 255, 75));

        float HP_OFFSET = mBodyMaxHealth / 3.0f;
        if (!CanLoseBodyParts()) HP_OFFSET = 0;

        float HPpercent = (mBodyHealth + mHelmHealth - HP_OFFSET) / (float)(mBodyMaxHealth + mHelmMaxHealth - HP_OFFSET);
        g->FillRect(HEALTH_POSX, HEALTH_POSY, (int)(50 * HPpercent), 5);

        g->SetColor(Color::Black);
        g->DrawRect(HEALTH_POSX, HEALTH_POSY, 50, 5);

        if (mShieldHealth > 0 || mFlyingHealth > 0 && IsFlying())
        {
            g->SetColor(Color(255, 75, 75));
            g->FillRect(HEALTH_POSX, HEALTH_POSY - 5, 50, 5);

            g->SetColor(Color(75, 75, 255));
            float ShieldPercent = (mShieldHealth + mFlyingHealth) / (float)(mShieldMaxHealth + mFlyingMaxHealth);
            g->FillRect(HEALTH_POSX, HEALTH_POSY - 5, (int)(50 * ShieldPercent), 5);

            g->SetColor(Color::Black);
            g->DrawRect(HEALTH_POSX, HEALTH_POSY - 5, 50, 5);
        }
    }
    if (mZombatarTidbitID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarTidbitID);
        aReanim->Draw(g);
    }
    if (mZombatarHairID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarHairID);
        aReanim->Draw(g);
    }
    if (mZombatarHairLineID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarHairLineID);
        aReanim->Draw(g);
    }
    if (mZombatarEyeWearID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarEyeWearID);
        aReanim->Draw(g);
    }
    if (mZombatarEyeWearLineID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarEyeWearLineID);
        aReanim->Draw(g);
    }
    if (mZombatarAccessoryID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarAccessoryID);
        aReanim->Draw(g);
    }
    if (mZombatarHatID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarHatID);
        aReanim->Draw(g);
    }
    if (mZombatarHatLineID != REANIMATIONID_NULL)
    {
        Reanimation* aReanim = mApp->ReanimationTryToGet(mZombatarHatLineID);
        aReanim->Draw(g);
    }
}

// ============================================================================
// 修改器"显示僵尸血量"的全局绘制 pass (由 Board::Draw 在所有游戏对象之后调用一次):
// 1. 画在最顶层, 不会被别的僵尸/植物/粒子的图层覆盖;
// 2. 统一做避让: 每个"血条+数字"矩形与已放置的矩形都不重叠(优先上下错开, 再左右平移).
// ============================================================================
namespace
{
    struct ToolkitHealthRect
    {
        int mLeft;
        int mTop;
        int mRight;
        int mBottom;
    };

    bool ToolkitHealthRectsOverlap(const ToolkitHealthRect& theA, const ToolkitHealthRect& theB)
    {
        return theA.mLeft < theB.mRight && theB.mLeft < theA.mRight &&
            theA.mTop < theB.mBottom && theB.mTop < theA.mBottom;
    }

    void ToolkitMakeHealthRect(int theX, int theY, bool theDead, bool theShieldRow, bool theTextBelow,
        int theTextWidth, int theFontAscent, int theFontHeight, ToolkitHealthRect& theRect)
    {
        bool aTwoRows = !theDead && theShieldRow;
        int aBarTop = theY - (aTwoRows ? 6 : 0);
        int aBarBottom = theY + 5;

        int aTextLeft = theX + 25 - (theTextWidth + 1) / 2 - 1;
        int aTextRight = theX + 25 + (theTextWidth + 1) / 2 + 1;

        theRect.mLeft = theX < aTextLeft ? theX : aTextLeft;
        theRect.mRight = theX + 50 > aTextRight ? theX + 50 : aTextRight;

        if (theTextBelow)
        {
            theRect.mTop = aBarTop;
            theRect.mBottom = theY + 6 + theFontHeight;
        }
        else
        {
            int aTextBaseline = theY - (aTwoRows ? 10 : 3);
            theRect.mTop = aTextBaseline - theFontAscent;
            theRect.mBottom = aBarBottom;
        }
    }

    // ---- 植物血量标签的避让 ----------------------------------------------------
    // 同一格叠了多株植物时(同格叠种), 每株的首选锚点可能完全一样(例如两株豌豆射手都在左上角),
    // 直接画就会出现"两株血量重叠". 这里和僵尸标签共用同一张 aPlaced 占位表:
    // 首选位置被占用就按 下 -> 上 -> 左右 的顺序错开, 直到找到不重叠的位置.
    // 所有尝试都有固定上限, 极端拥挤时返回 false(调用方不画这一株), 不会出现无限循环/越界.
    // 容差: 植物标签的四个角锚点(主体左上/南瓜右上/花盆左下/睡莲右下)历史上血条就有 4px 的
    // 贴边重叠, 这种贴边不算"挡住", 否则单格四层(睡莲+花盆+主体+南瓜)也会被无谓地全部挤走;
    // 只有两个方向都真的压在一起才挪位, 同一种植物的第 2/3/... 株仍然会被完整错开.
    const int TOOLKIT_PLANT_LABEL_OVERLAP_TOLERANCE = 6;

    bool ToolkitPlantLabelRectsConflict(const ToolkitHealthRect& theA, const ToolkitHealthRect& theB)
    {
        int aOverlapX = (theA.mRight < theB.mRight ? theA.mRight : theB.mRight) -
            (theA.mLeft > theB.mLeft ? theA.mLeft : theB.mLeft);
        int aOverlapY = (theA.mBottom < theB.mBottom ? theA.mBottom : theB.mBottom) -
            (theA.mTop > theB.mTop ? theA.mTop : theB.mTop);
        return aOverlapX > TOOLKIT_PLANT_LABEL_OVERLAP_TOLERANCE &&
            aOverlapY > TOOLKIT_PLANT_LABEL_OVERLAP_TOLERANCE;
    }

    bool ToolkitTryPlacePlantHealthRect(int theBaseLeft, int theBaseTop, int theBaseRight, int theBaseBottom,
        int theOffsetX, int theOffsetY, const ToolkitHealthRect* thePlaced, int thePlacedCount,
        ToolkitHealthRect& theResult)
    {
        ToolkitHealthRect aRect;
        aRect.mLeft = theBaseLeft + theOffsetX;
        aRect.mTop = theBaseTop + theOffsetY;
        aRect.mRight = theBaseRight + theOffsetX;
        aRect.mBottom = theBaseBottom + theOffsetY;

        if (aRect.mLeft < 0 || aRect.mRight > BOARD_WIDTH || aRect.mTop < 0 || aRect.mBottom > BOARD_HEIGHT)
            return false;

        for (int k = 0; k < thePlacedCount; k++)
        {
            if (ToolkitPlantLabelRectsConflict(aRect, thePlaced[k]))
                return false;
        }

        theResult = aRect;
        return true;
    }

    bool ToolkitPlacePlantHealthRect(const ToolkitHealthRect& thePreferredRect,
        const ToolkitHealthRect* thePlaced, int thePlacedCount,
        int& theOffsetX, int& theOffsetY, ToolkitHealthRect& theResult)
    {
        int aWidth = thePreferredRect.mRight - thePreferredRect.mLeft;
        int aHeight = thePreferredRect.mBottom - thePreferredRect.mTop;
        if (aWidth <= 0 || aHeight <= 0)
            return false;

        const int aStepY = aHeight + 3;     // 一个标签的高度 + 间隙
        const int aStepX = aWidth + 8;      // 一个标签的宽度 + 间隙
        const int MAX_STEP_DOWN = 14;
        const int MAX_STEP_UP = 10;
        const int MAX_STEP_SIDE = 3;

        for (int aStep = 0; aStep <= MAX_STEP_DOWN; aStep++)
        {
            if (ToolkitTryPlacePlantHealthRect(thePreferredRect.mLeft, thePreferredRect.mTop,
                thePreferredRect.mRight, thePreferredRect.mBottom, 0, aStep * aStepY, thePlaced, thePlacedCount, theResult))
            {
                theOffsetX = 0;
                theOffsetY = aStep * aStepY;
                return true;
            }
        }

        for (int aStep = 1; aStep <= MAX_STEP_UP; aStep++)
        {
            if (ToolkitTryPlacePlantHealthRect(thePreferredRect.mLeft, thePreferredRect.mTop,
                thePreferredRect.mRight, thePreferredRect.mBottom, 0, -aStep * aStepY, thePlaced, thePlacedCount, theResult))
            {
                theOffsetX = 0;
                theOffsetY = -aStep * aStepY;
                return true;
            }
        }

        for (int aSide = 1; aSide <= MAX_STEP_SIDE; aSide++)
        {
            for (int aSign = -1; aSign <= 1; aSign += 2)
            {
                for (int aStep = 0; aStep <= MAX_STEP_DOWN; aStep++)
                {
                    int aOffsetX = aSign * aSide * aStepX;
                    int aOffsetY = aStep * aStepY;
                    if (ToolkitTryPlacePlantHealthRect(thePreferredRect.mLeft, thePreferredRect.mTop,
                        thePreferredRect.mRight, thePreferredRect.mBottom, aOffsetX, aOffsetY,
                        thePlaced, thePlacedCount, theResult))
                    {
                        theOffsetX = aOffsetX;
                        theOffsetY = aOffsetY;
                        return true;
                    }
                }
            }
        }

        return false;
    }
}

void ToolkitDrawAllZombieHealth(Graphics* g, Board* theBoard)
{
    if (g == nullptr || theBoard == nullptr || theBoard->mApp == nullptr)
        return;
    if ((gPvzToolkitBridge.flags & TK_CHEAT_SHOW_HEALTH) == 0)
        return;
    if (theBoard->mApp->mGameScene != GameScenes::SCENE_PLAYING)
        return;
    if (theBoard->mApp->IsWhackAZombieLevel())
        return;
    // 用户要求: 血量只在鼠标指着僵尸/植物时显示(指到僵尸身体任意位置都算),
    // 指在植物上时同时显示该植物和该格的僵尸; 多个僵尸重叠在鼠标下时按"头顶往下叠"的规则显示.
    WidgetManager* aWidgetManager = theBoard->mApp->mWidgetManager;
    if (aWidgetManager == nullptr)
        return;
    int aMouseX = aWidgetManager->mLastMouseX - theBoard->mX - theBoard->mApp->mDDInterface->mWideScreenOffsetX;
    int aMouseY = aWidgetManager->mLastMouseY - theBoard->mY - theBoard->mApp->mDDInterface->mWideScreenOffsetY;

    struct ToolkitHoverCell
    {
        int mRow;
        int mCol;
    };
    const int MAX_HOVER_CELLS = 8;
    // 2026-12-10 修复: 旧代码 aHoverPlants 只有 MAX_HOVER_CELLS(8) 个元素, 但循环条件只限制
    // "不同格子数 < 8", 每棵符合条件(鼠标指到的)植物都会 aHoverPlantCount++ 写入数组.
    // 同一格叠了 9 株及以上植物时, 第 9 株就会写越界, 覆盖同栈上的格子计数/指针, 表现为
    // 鼠标一指过去游戏直接退出(栈破坏 / GS 安全检查, 不是普通崩溃). 这里按数组真实容量封顶.
    const int MAX_HOVER_PLANTS = 64;
    ToolkitHoverCell aHoverCells[MAX_HOVER_CELLS];
    int aHoverCellCount = 0;
    Plant* aHoverPlants[MAX_HOVER_PLANTS];
    int aHoverPlantCount = 0;
    Plant* aHoverPlant = nullptr;
    // 注意: 这里必须遍历完所有植物(不再按格子数提前 break), 否则叠在同一格时后面的植物和格子
    // 都收集不到; 上限只作用在写入数组的两处.
    while (theBoard->IteratePlants(aHoverPlant))
    {
        if (aHoverPlant == nullptr)
            break;
        if (aHoverPlant->mDead || aHoverPlant->mSquished || aHoverPlant->mPlantCol < 0)
            continue;
        if (!aHoverPlant->GetPlantRect().Contains(aMouseX, aMouseY))
            continue;

        bool aExists = false;
        for (int h = 0; h < aHoverCellCount; h++)
        {
            if (aHoverCells[h].mRow == aHoverPlant->mRow && aHoverCells[h].mCol == aHoverPlant->mPlantCol)
            {
                aExists = true;
                break;
            }
        }
        if (!aExists && aHoverCellCount < MAX_HOVER_CELLS)
        {
            aHoverCells[aHoverCellCount].mRow = aHoverPlant->mRow;
            aHoverCells[aHoverCellCount].mCol = aHoverPlant->mPlantCol;
            aHoverCellCount++;
        }
        if (aHoverPlantCount < MAX_HOVER_PLANTS)
            aHoverPlants[aHoverPlantCount++] = aHoverPlant;
    }

    const int aLawnTop = 104;       // 卡槽下沿, 再往上会盖住卡槽
    const int aLawnBottom = 580;    // 底部进度条上沿
    const int aStepY = 26;          // 单行/两行血条+数字的总高度都 <= 26, 相邻两层不重叠
    const int aStepX = 54;          // 左右平移一步超过血条宽度
    const int MAX_LABELS = 512;
    // 占位表同时存放僵尸标签和植物标签(植物最多 MAX_HOVER_PLANTS 个).
    const int MAX_SLOTS = MAX_LABELS + MAX_HOVER_PLANTS;

    struct ToolkitHealthLabel
    {
        Zombie* mZombie;
        int mX;
        int mY;
        int mTextWidth;
        bool mDead;
        bool mShieldRow;
        int mSortRow;
        int mSortX;
        int mRenderOrder;
    };

    ToolkitHealthLabel aLabels[MAX_LABELS];
    int aLabelCount = 0;

    Font* aFont = ToolkitGetHealthFont();
    int aFontAscent = aFont->GetAscent();
    int aFontHeight = aFont->GetHeight();

    Zombie* aZombie = nullptr;
    while (aLabelCount < MAX_LABELS && theBoard->IterateZombies(aZombie))
    {
        if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS || !aZombie->IsOnBoard())
            continue;
        if (aZombie->mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
            continue;
        // 压扁的尸体在 Zombie::Draw 里提前 return(只画压扁快照), 不显示血量.
        if (aZombie->mSquished)
            continue;
        if (aZombie->mX < -75 || aZombie->mX > 825)
            continue;
        if (!(aZombie->EffectedByDamage(1U) || aZombie->EffectedByDamage(2U) || aZombie->EffectedByDamage(4U) ||
            aZombie->EffectedByDamage(8U) || (aZombie->EffectedByDamage(129U) && aZombie->mMindControlled)))
            continue;
        // 只显示鼠标指着的僵尸: 指到身体任意位置, 或者鼠标指在它所在格的植物上.
        // 判定范围比攻击框稍微放大一点, 指到身体边缘/头顶也算指中(用户要求整只僵尸都算).
        Rect aBodyRect = aZombie->GetZombieRect();
        Rect aHoverRect(aBodyRect.mX - 12, aBodyRect.mY - 12, aBodyRect.mWidth + 24, aBodyRect.mHeight + 24);
        bool aHovered = aHoverRect.Contains(aMouseX, aMouseY);
        if (!aHovered && aHoverCellCount > 0)
        {
            int aZombieCol = theBoard->PixelToGridXKeepOnBoard((int)(aZombie->mX + 20.0f), (int)aZombie->mY);
            for (int h = 0; h < aHoverCellCount; h++)
            {
                if (aHoverCells[h].mRow == aZombie->mRow && aHoverCells[h].mCol == aZombieCol)
                {
                    aHovered = true;
                    break;
                }
            }
        }
        if (!aHovered)
            continue;

        int aPosX = 0;
        int aPosY = 0;
        ToolkitGetZombieHealthPos(aZombie, aPosX, aPosY);

        bool aDead = false;
        bool aShieldRow = false;
        SexyString aText;
        ToolkitGetZombieHealthDisplayText(aZombie, aDead, aShieldRow, aText);

        ToolkitHealthLabel& aLabel = aLabels[aLabelCount++];
        aLabel.mZombie = aZombie;
        aLabel.mX = aZombie->mX + aPosX;
        aLabel.mY = aZombie->mY + aPosY;
        aLabel.mTextWidth = aFont->StringWidth(aText);
        aLabel.mDead = aDead;
        aLabel.mShieldRow = aShieldRow;
        aLabel.mSortRow = aZombie->mRow;
        aLabel.mSortX = aZombie->mX;
        aLabel.mRenderOrder = aZombie->mRenderOrder;
    }

    // 排序方式与 Board::DrawGameObjects 一致(先 mZPos 再对象地址); 下面绘制占位时从最后绘制的僵尸开始,
    // 也就是"画在最顶层的僵尸"优先占位: 它的血量放在自己头顶, 同格/重叠的其它僵尸依次往下叠.
    for (int i = 1; i < aLabelCount; i++)
    {
        ToolkitHealthLabel aKey = aLabels[i];
        int j = i - 1;
        while (j >= 0 && (aLabels[j].mRenderOrder > aKey.mRenderOrder ||
            (aLabels[j].mRenderOrder == aKey.mRenderOrder && aLabels[j].mZombie > aKey.mZombie)))
        {
            aLabels[j + 1] = aLabels[j];
            j--;
        }
        aLabels[j + 1] = aKey;
    }

    ToolkitHealthRect aPlaced[MAX_SLOTS];
    int aPlacedCount = 0;

    g->PushState();
    g->ClearClipRect();
    g->SetLinearBlend(true);

    // 从"最后绘制(最顶层)"的僵尸开始占位: 顶层僵尸的血量优先放在它自己的头顶;
    // 同一格/位置重叠时, 其它僵尸的血量从头顶位置依次往下叠, 保证顶层僵尸的血量显示在最上方.
    for (int i = aLabelCount - 1; i >= 0; i--)
    {
        ToolkitHealthLabel& aLabel = aLabels[i];

        int aHalfText = (aLabel.mTextWidth + 1) / 2 + 1;
        int aHalfWidth = aHalfText > 26 ? aHalfText : 26;
        int aCenterX = aLabel.mX + 25;
        aCenterX = ClampInt(aCenterX, 2 + aHalfWidth, 798 - aHalfWidth);
        int aX = aCenterX - 25;
        int aBaseY = ClampInt(aLabel.mY, aLawnTop + 8, aLawnBottom - 8);

        bool aPlacedOk = false;
        int aDrawX = aX;
        int aDrawY = aBaseY;

        // 1. 优先僵尸头顶位置; 被占用时就一路往下让(从头往下方写).
        for (int aStep = 0; aStep <= 20 && !aPlacedOk; aStep++)
        {
            int aY = aBaseY + aStep * aStepY;
            ToolkitHealthRect aRect;
            ToolkitMakeHealthRect(aX, aY, aLabel.mDead, aLabel.mShieldRow, false,
                aLabel.mTextWidth, aFontAscent, aFontHeight, aRect);
            if (aRect.mTop < aLawnTop || aRect.mBottom > aLawnBottom)
                continue;

            bool aOverlapped = false;
            for (int k = 0; k < aPlacedCount; k++)
            {
                if (ToolkitHealthRectsOverlap(aRect, aPlaced[k]))
                {
                    aOverlapped = true;
                    break;
                }
            }
            if (aOverlapped)
                continue;

            aPlaced[aPlacedCount++] = aRect;
            aDrawX = aX;
            aDrawY = aY;
            aPlacedOk = true;
        }

        // 2. 已经贴到屏幕底部放不下时, 再往上让(尽量保持可见).
        for (int aStep = 1; aStep <= 20 && !aPlacedOk; aStep++)
        {
            int aY = aBaseY - aStep * aStepY;
            ToolkitHealthRect aRect;
            ToolkitMakeHealthRect(aX, aY, aLabel.mDead, aLabel.mShieldRow, false,
                aLabel.mTextWidth, aFontAscent, aFontHeight, aRect);
            if (aRect.mTop < aLawnTop || aRect.mBottom > aLawnBottom)
                continue;

            bool aOverlapped = false;
            for (int k = 0; k < aPlacedCount; k++)
            {
                if (ToolkitHealthRectsOverlap(aRect, aPlaced[k]))
                {
                    aOverlapped = true;
                    break;
                }
            }
            if (aOverlapped)
                continue;

            aPlaced[aPlacedCount++] = aRect;
            aDrawX = aX;
            aDrawY = aY;
            aPlacedOk = true;
        }

        // 3. 极端拥挤时最后才左右平移, 仍然优先往下叠.
        for (int aDxIndex = 1; aDxIndex <= 3 && !aPlacedOk; aDxIndex++)
        {
            for (int aSign = -1; aSign <= 1 && !aPlacedOk; aSign += 2)
            {
                int aShiftedX = ClampInt(aLabel.mX + 25 + aSign * aDxIndex * aStepX, 2 + aHalfWidth, 798 - aHalfWidth) - 25;
                for (int aStep = 0; aStep <= 20 && !aPlacedOk; aStep++)
                {
                    int aY = aBaseY + aStep * aStepY;
                    ToolkitHealthRect aRect;
                    ToolkitMakeHealthRect(aShiftedX, aY, aLabel.mDead, aLabel.mShieldRow, false,
                        aLabel.mTextWidth, aFontAscent, aFontHeight, aRect);
                    if (aRect.mTop < aLawnTop || aRect.mBottom > aLawnBottom)
                        continue;

                    bool aOverlapped = false;
                    for (int k = 0; k < aPlacedCount; k++)
                    {
                        if (ToolkitHealthRectsOverlap(aRect, aPlaced[k]))
                        {
                            aOverlapped = true;
                            break;
                        }
                    }
                    if (aOverlapped)
                        continue;

                    aPlaced[aPlacedCount++] = aRect;
                    aDrawX = aShiftedX;
                    aDrawY = aY;
                    aPlacedOk = true;
                }
            }
        }

        if (!aPlacedOk)
            continue;

        if (aLabel.mDead)
            ToolkitDrawZombieHealthDead(g, aDrawX, aDrawY, false);
        else
            ToolkitDrawZombieHealth(g, aLabel.mZombie, aDrawX, aDrawY, false);
    }

    // 鼠标指着的植物: 血量数字/血条也画在这个最顶层 pass 里(跟随鼠标, 不会被僵尸或粒子盖住).
    // 同一格叠了多株植物时, 每株的首选锚点可能重合(例如两株豌豆射手都是左上角), 这里用
    // 和僵尸标签共用的 aPlaced 占位表逐株避让: 后来的标签自动往下/往上/左右错开,
    // 保证同格多株的血条和数字都能看清, 而不是叠在一起.
    for (int i = 0; i < aHoverPlantCount; i++)
    {
        Plant* aPlant = aHoverPlants[i];
        if (aPlant == nullptr)
            continue;

        int aLeft = 0;
        int aTop = 0;
        int aRight = 0;
        int aBottom = 0;
        if (!ToolkitGetPlantHealthLabelRect(aPlant, aLeft, aTop, aRight, aBottom))
            continue;

        ToolkitHealthRect aPreferredRect;
        aPreferredRect.mLeft = aLeft;
        aPreferredRect.mTop = aTop;
        aPreferredRect.mRight = aRight;
        aPreferredRect.mBottom = aBottom;

        int aOffsetX = 0;
        int aOffsetY = 0;
        ToolkitHealthRect aFinalRect;
        if (!ToolkitPlacePlantHealthRect(aPreferredRect, aPlaced, aPlacedCount, aOffsetX, aOffsetY, aFinalRect))
            continue;   // 极端拥挤时放不下: 宁可不画这一株, 也不让标签重叠或画到板外

        if (aPlacedCount < MAX_SLOTS)
            aPlaced[aPlacedCount++] = aFinalRect;

        g->PushState();
        g->Translate(aPlant->mX + aOffsetX, aPlant->mY + aOffsetY);
        ToolkitDrawPlantHealth(aPlant, g);
        g->PopState();
    }

    g->PopState();
}

// ============================================================================
// 2026-12-08: 修改器作弊提示 — 游戏左下角小红点
//  - 除"自动收集/显示血量"外的作弊生效时常驻显示;
//  - 一次性作弊(指定下一关阵型、直接过关、命令队列里的操作)显示 1 秒.
// ============================================================================
unsigned int gPvzToolkitCheatDotUntilTick = 0;
unsigned int gPvzToolkitCheatDotOffUntilTick = 0;
unsigned int gPvzToolkitCheatDotRequestSeq = 0;

bool ToolkitShouldDrawCheatDot()
{
    unsigned int aNow = GetTickCount();
    // 指定下一关阵型: 只在"新设置"的瞬间算一次一次性作弊
    static int sLastNextFormation = -1;
    if (gIZombieNextFormation >= 0 && gIZombieNextFormation != sLastNextFormation)
        gPvzToolkitCheatDotRequestSeq++;
    sLastNextFormation = gIZombieNextFormation;

    // 修改器启动默认打开的项不算作弊触发: 自动收集 / 显示血量 / 允许后台运行 / 显示隐藏页面
    const unsigned int aExemptFlags = TK_CHEAT_AUTO_COLLECT | TK_CHEAT_SHOW_HEALTH |
        TK_CHEAT_BACKGROUND | TK_CHEAT_UNLOCK_LIMBO;
    bool aContinuous = (gPvzToolkitBridge.flags & ~aExemptFlags) != 0;

    // 一次性作弊(指定下一关/过关/改阳光等桥接命令):
    //  - 当前没有常驻作弊 -> 红点亮 1 秒;
    //  - 当前已有常驻作弊 -> 红点熄灭 1 秒后再重新亮起.
    static unsigned int sLastRequestSeq = 0;
    if (gPvzToolkitCheatDotRequestSeq != sLastRequestSeq)
    {
        sLastRequestSeq = gPvzToolkitCheatDotRequestSeq;
        if (aContinuous)
            gPvzToolkitCheatDotOffUntilTick = aNow + 1000;
        else
            gPvzToolkitCheatDotUntilTick = aNow + 1000;
    }

    if (aContinuous)
        return aNow >= gPvzToolkitCheatDotOffUntilTick;
    return aNow < gPvzToolkitCheatDotUntilTick;
}

// ============================================================================
// 泳池黑夜: 给没有 Zombie_duckytube 轨道的僵尸补画鸭子救生圈
// (IZ_POOL_NIGHT_DUCKYTUBE_BEGIN / 回滚时整段删除即可恢复原状)
//
// 普通僵尸的 reanim(REANIM_ZOMBIE)自带 Zombie_duckytube 轨道: 入水后 GetDrawPos 会用水面
// 裁剪把下半身裁掉, 游泳圈正好卡在水面, 看起来像套着救生圈在游. 下面这些僵尸用自己的
// reanim, 没有这条轨道, 放进水路就会以陆地走路姿态站在水面上. 这里用现成的
// IMAGE_REANIM_ZOMBIE_DUCKYTUBE 贴图给它们补一个"游泳圈":
//   - 以本体 reanim 的一条躯干轨道为基准, 跟随它"当前姿态的绝对位置"(不是动作首帧),
//     所以走路/吃东西/跳舞换动作时游泳圈都不会和腰错位;
//   - 基准点取本体 reanim 的最终变换(含 mScaleZombie / 镜像 / 入水时的 mBodyY);
//   - 画在 DrawReanim 之后并清掉水面裁剪, 下半圈可以压在水面下, 与本体被裁掉的下半身衔接;
//   - 颜色/淡出沿用本体 reanim 的 mColorOverride, 冰冻/魅惑/死亡淡出时与身体同色.
// 只在这个模式(调用点已有模式判断)且在水路里绘制; 陆地行、其它模式完全不进这个函数.
// ============================================================================
namespace
{
struct IZombiePoolNightDuckyTubeDef
{
    ZombieType  mZombieType;
    const char* mAnchorTrack;   // 本体躯干轨道(游泳圈相对它固定), 用来跟随步伐起伏
    float       mOffsetX;       // 游泳圈贴图中心相对该轨道变换原点的偏移(本体 reanim 单位)
    float       mOffsetY;
    float       mScale;         // 贴图缩放(原版 Zombie_duckytube 轨道里就是 0.8)
};

// 每种僵尸单独标定: 把游泳圈中心放在"骨架腰胯"相对躯干轨道的位置上,
// 水平方向与本体中轴对齐, 竖直方向让游泳圈下半圈略微沉到水面线下(和原版一致).
const IZombiePoolNightDuckyTubeDef gIZombiePoolNightDuckyTubeDefs[] =
{
    // 读报僵尸: 上半身(大衣)更宽, 圈压在报纸/大衣下摆
    { ZombieType::ZOMBIE_NEWSPAPER,        "Zombie_paper_body",       2.2f,  32.6f, 0.8f },
    // 雪人僵尸: 体型明显更大, 圈放大到 1.0; 跟随它自己的大躯干轨道
    { ZombieType::ZOMBIE_YETI,             "Zombie_yeti_body",       39.7f,  41.8f, 1.0f },
    // 小丑僵尸: 胸前有盒子, 圈压到腰上
    { ZombieType::ZOMBIE_JACK_IN_THE_BOX,  "Zombie_jackbox_body2",   -1.2f,  10.8f, 0.8f },
    // 伴舞僵尸: 本体在 UpdateReanim 里额外缩放到 0.79872, 贴图缩放会再乘上本体缩放
    { ZombieType::ZOMBIE_BACKUP_DANCER,    "Zombie_disco_upperbody", 13.3f,  74.0f, 0.8f },
    // 扶梯僵尸: 背着梯子, 圈套在腰上; 梯子下半截被水面裁掉, 游泳圈压在梯子前面
    { ZombieType::ZOMBIE_LADDER,           "Zombie_ladder_body2",     4.5f,   2.0f, 0.8f },
    // 橄榄球僵尸: 体型宽(肩甲+护具), 圈放大到 1.4; GetDrawPos 里整体上移 16px 已含在本体变换里
    { ZombieType::ZOMBIE_FOOTBALL,         "zombie_football_upperbody",  46.5f, 57.0f, 1.4f },
};
}

// 泳池黑夜: 给没有 duckytube 轨道的僵尸补一个游泳圈(原先只支持小鬼僵尸)
void Zombie::DrawIZombiePoolNightDuckyTube(Graphics* g)
{
    // 这些僵尸的 reanim 里没有 Zombie_duckytube 轨道(只有 REANIM_ZOMBIE 才有),
    // 所以用游泳圈贴图兜底; 只在水路里显示(陆地行/其它模式不画).
    if (!IsOnBoard() || mSquished || IsDeadOrDying())
        return;
    if (!mInPool && (mBoard == nullptr || mBoard->mPlantRow[mRow] != PlantRowType::PLANTROW_POOL))
        return;
    if (mPoolNightDrown)   // 被 Challenge 拖下水沉底的僵尸不加游泳圈
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr || aBodyReanim->mOverlayMatrix.m11 <= 0.0f)
        return;

    // 先算出游泳圈贴图中心在本体绘制坐标系里的位置, 以及贴图缩放
    float aBodyScaleX = aBodyReanim->mOverlayMatrix.m00;
    float aBodyScaleY = aBodyReanim->mOverlayMatrix.m11;
    float aCenterX;
    float aCenterY;
    float aDrawScale;
    if (mZombieType == ZombieType::ZOMBIE_IMP)
    {
        // 小鬼僵尸: 原有实现, 参数与跟随方式保持不变(避免影响已交付的效果)
        const float aLocalCenterX = 47.0f;
        const float aLocalCenterY = 82.0f;
        float aBobX = 0.0f;
        float aBobY = 0.0f;
        const char* aAnchorTrackName = "Zombie_imp_body2";
        if (aBodyReanim->TrackExists(aAnchorTrackName))
        {
            int aTrackIndex = aBodyReanim->FindTrackIndex(aAnchorTrackName);
            ReanimatorTransform aCurrentTransform;
            aBodyReanim->GetCurrentTransform(aTrackIndex, &aCurrentTransform);
            SexyTransform2D aBasePoseMatrix;
            aBodyReanim->GetTrackBasePoseMatrix(aTrackIndex, aBasePoseMatrix);
            aBobX = ClampFloat(aCurrentTransform.mTransX - aBasePoseMatrix.m02, -6.0f, 6.0f);
            aBobY = ClampFloat(aCurrentTransform.mTransY - aBasePoseMatrix.m12, -8.0f, 8.0f);
        }

        aDrawScale = 0.8f * 0.86f * aBodyScaleY;   // 调大一点, 避免僵尸身体穿出游泳圈
        aCenterX = aBodyReanim->mOverlayMatrix.m02 + aBodyScaleX * (aLocalCenterX + aBobX * 0.8f);
        aCenterY = aBodyReanim->mOverlayMatrix.m12 + aBodyScaleY * (aLocalCenterY + aBobY);
    }
    else
    {
        const IZombiePoolNightDuckyTubeDef* aDef = nullptr;
        for (int i = 0; i < (int)(sizeof(gIZombiePoolNightDuckyTubeDefs) / sizeof(gIZombiePoolNightDuckyTubeDefs[0])); i++)
        {
            if (gIZombiePoolNightDuckyTubeDefs[i].mZombieType == mZombieType)
            {
                aDef = &gIZombiePoolNightDuckyTubeDefs[i];
                break;
            }
        }
        if (aDef == nullptr)
            return;
        if (!aBodyReanim->TrackExists(aDef->mAnchorTrack))
            return;

        // 跟随躯干轨道当前姿态的绝对位置: 换动作(走/吃/跳舞/跑)时游泳圈都贴在腰上,
        // 不会像"相对首帧位移"那样因为基准动作变化而整体错位.
        ReanimatorTransform aAnchorTransform;
        aBodyReanim->GetCurrentTransform(aBodyReanim->FindTrackIndex(aDef->mAnchorTrack), &aAnchorTransform);
        float aAnchorX = aBodyReanim->mOverlayMatrix.m02 + aBodyScaleX * aAnchorTransform.mTransX;
        float aAnchorY = aBodyReanim->mOverlayMatrix.m12 + aBodyScaleY * aAnchorTransform.mTransY;

        aDrawScale = aDef->mScale * aBodyScaleY;
        aCenterX = aAnchorX + aBodyScaleX * aDef->mOffsetX;
        aCenterY = aAnchorY + aBodyScaleY * aDef->mOffsetY;
    }

    // 游泳圈贴图没有在 Resources 里静态登记, 按 reanim 定义里的资源名加载一次并缓存
    static Image* sDuckyTubeImage = nullptr;
    static bool sDuckyTubeImageTried = false;
    if (!sDuckyTubeImageTried)
    {
        sDuckyTubeImageTried = true;
        Image* aLoadedImage = nullptr;
        if (DefinitionLoadImage(&aLoadedImage, _S("IMAGE_REANIM_ZOMBIE_DUCKYTUBE")))
            sDuckyTubeImage = aLoadedImage;
    }
    Image* aTubeImage = sDuckyTubeImage;
    if (aTubeImage == nullptr)
        return;

    float aDrawWidth = aTubeImage->mWidth * aDrawScale;
    float aDrawHeight = aTubeImage->mHeight * aDrawScale;
    Rect aSrcRect(0, 0, aTubeImage->mWidth, aTubeImage->mHeight);
    Rect aDestRect(
        FloatRoundToInt(aCenterX - aDrawWidth * 0.5f),
        FloatRoundToInt(aCenterY - aDrawHeight * 0.5f),
        FloatRoundToInt(aDrawWidth),
        FloatRoundToInt(aDrawHeight));

    g->PushState();
    g->ClearClipRect();
    g->SetColorizeImages(true);                       // 与本体同色(冰冻/魅惑/死亡淡出)
    g->SetColor(aBodyReanim->mColorOverride);
    if (aBodyScaleX < 0.0f)
    {
        g->DrawImageMirror(aTubeImage, aDestRect, aSrcRect, true);
    }
    else
    {
        g->DrawImage(aTubeImage, aDestRect, aSrcRect);
    }
    g->PopState();
}

//0x52E4C0
bool Zombie::CanTargetPlant(Plant* thePlant, ZombieAttackType theAttackType)
{
    if (mApp->IsWallnutBowlingLevel() && theAttackType != ZombieAttackType::ATTACKTYPE_VAULT)
        return false;

    if (thePlant->mBurnedCounter != -1)
        return false;

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (thePlant->mSeedType == SeedType::SEED_STINGER)
        return false;
#endif

    if (thePlant->NotOnGround() || thePlant->mSeedType == SeedType::SEED_TANGLEKELP)
        return false;

    if (!mInPool && !IsFlying() && mBoard->IsPoolSquare(thePlant->mPlantCol, thePlant->mRow))
        return false;

    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        return  thePlant->mSeedType == SeedType::SEED_POTATOMINE && thePlant->mState == PlantState::STATE_NOTREADY && !mBoard->GetFlowerPotAt(thePlant->mPlantCol, mRow);
    }

    if (thePlant->IsSpiky() 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || thePlant->mSeedType == SeedType::SEED_YAMPOLINE
#endif
        )
    {
        return 
            mZombieType == ZombieType::ZOMBIE_GARGANTUAR || 
            mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR || 
            mZombieType == ZombieType::ZOMBIE_ZAMBONI || 
            mZombieType == ZombieType::ZOMBIE_CATAPULT ||
            mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING ||
            mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING ||
            mBoard->IsPoolSquare(thePlant->mPlantCol, thePlant->mRow) || 
            mBoard->GetFlowerPotAt(thePlant->mPlantCol, thePlant->mRow);  // 扶梯僵尸给花盆上的地刺/地刺王搭梯的原理
    }

    if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER)
    {
        if (thePlant->mSeedType == SeedType::SEED_CHERRYBOMB || thePlant->mSeedType == SeedType::SEED_JALAPENO || 
            thePlant->mSeedType == SeedType::SEED_BLOVER || thePlant->mSeedType == SeedType::SEED_SQUASH 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
            || thePlant->mSeedType == SeedType::SEED_CHERRYHOVERBOMB || thePlant->mSeedType == SeedType::SEED_NUKECUMBER
#endif
            )
        {
            return false;
        }
        if (thePlant->mSeedType == SeedType::SEED_DOOMSHROOM || thePlant->mSeedType == SeedType::SEED_ICESHROOM )
        {
            return thePlant->mIsAsleep;
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING || mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING)
    {
        bool aPlaceLadder = false;
        if (thePlant->mSeedType == SeedType::SEED_WALLNUT || thePlant->mSeedType == SeedType::SEED_TALLNUT || thePlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
        {
            aPlaceLadder = true;
        }

        if (mBoard->GetLadderAt(thePlant->mPlantCol, thePlant->mRow))
        {
            aPlaceLadder = false;
        }

        if ((theAttackType == ZombieAttackType::ATTACKTYPE_CHEW && aPlaceLadder) || (theAttackType == ZombieAttackType::ATTACKTYPE_LADDER && !aPlaceLadder))
        {
            return false;
        }
    }

    if (theAttackType == ZombieAttackType::ATTACKTYPE_CHEW)
    {
        Plant* aTopPlant = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_EATING_ORDER);
        if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType))
        {
            return false;
        }
    }

    if (theAttackType == ZombieAttackType::ATTACKTYPE_VAULT)
    {
        Plant* aTopPlant = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
        if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType) && !mBoard->GetLadderAt(aTopPlant->mPlantCol, aTopPlant->mRow))
        {
            return false;
        }
    }

    return true;
}

//0x52E780
Plant* Zombie::FindPlantTarget(ZombieAttackType theAttackType)
{
    if (mMindControlled)
        return nullptr;

    Rect aAttackRect = GetZombieAttackRect();

    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mRow == mRow)
        {
            Rect aPlantRect = aPlant->GetPlantRect();
            if (GetRectOverlap(aAttackRect, aPlantRect) >= 20 && CanTargetPlant(aPlant, theAttackType))
            {
                return aPlant;
            }
        }
    }

    return nullptr;
}

// 2026-12-11 坟墓模式: 找到攻击范围内的墓碑(巨人砸碎 / 冰车撞断).
// 只有坟墓模式里的墓碑会被处理, 其它模式(夜晚生存关的装饰性墓碑等)保持原版行为.
GridItem* Zombie::FindGraveStoneTarget()
{
    if (mMindControlled || mApp->mGameMode != GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
        return nullptr;

    Rect aAttackRect = GetZombieAttackRect();

    GridItem* aGridItem = nullptr;
    while (mBoard->IterateGridItems(aGridItem))
    {
        if (aGridItem->mDead || aGridItem->mGridItemType != GridItemType::GRIDITEM_GRAVESTONE ||
            aGridItem->mGridY != mRow || !aGridItem->GraveStoneIsIntact())
            continue;

        Rect aGraveRect = mBoard->GetGraveStoneRect(aGridItem);
        if (GetRectOverlap(aAttackRect, aGraveRect) >= 20)
            return aGridItem;
    }

    return nullptr;
}

//0x52E840
Zombie* Zombie::FindZombieTarget()
{
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
        return nullptr;

    Rect aAttackRect = GetZombieAttackRect();

    Zombie* aZombie = nullptr;
    while (mBoard->IterateZombies(aZombie))
    {
        if (mMindControlled != aZombie->mMindControlled && 
            !aZombie->IsFlying() && 
            aZombie->mZombiePhase != ZombiePhase::PHASE_DIGGER_TUNNELING && 
            aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_DIVING && 
            aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING && 
            aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_RISING && 
            aZombie->mZombieHeight != ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED && 
            !aZombie->IsDeadOrDying() && 
            !aZombie->mSquished &&
            aZombie->mRow == mRow)
        {
            if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS && aZombie->mZombiePhase != ZombiePhase::PHASE_BOSS_IDLE) {
                continue;
            }

            Rect aZombieRect = aZombie->GetZombieRect();
            int aOverlap = GetRectOverlap(aAttackRect, aZombieRect);
            if (aOverlap >= 20 || (aOverlap > 0 && aZombie->mIsEating))
            {
                return aZombie;
            }
        }
    }

    return nullptr;
}

//0x52E920
void Zombie::SquishAllInSquare(int theX, int theY, ZombieAttackType theAttackType)
{
    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mRow == theY && aPlant->mPlantCol == theX && !aPlant->mSquished)
        {
            if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER && aPlant->IsSpiky())
            {
                continue;
            }

            if (aPlant->mSeedType == SeedType::SEED_COBCANNON)
            {
                Plant* aNextPlant = mBoard->GetTopPlantAt(theX + 1, theY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
                if (aNextPlant && !aNextPlant->mSquished)
                {
                    SquishAllInSquare(theX + 1, theY, theAttackType);
                }
            }

            if (aPlant->mSeedType != SeedType::SEED_SPIKEROCK 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
                && aPlant->mSeedType != SeedType::SEED_STINGER
#endif
                )
            {
                mBoard->mPlantsEaten++;
                aPlant->Squish();

                int theNextGrid = theX + (IsWalkingBackwards() ? 1 : -1);

                Plant* aNextPlant = mBoard->GetTopPlantAt(theNextGrid, theY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
                if (aNextPlant && aNextPlant == aPlant && !aNextPlant->mSquished && aNextPlant->mSeedType == SeedType::SEED_COBCANNON) 
                {
                    SquishAllInSquare(theNextGrid, theY, theAttackType);
                }
            }
        }
    }
}

// 2026-12-11 坟墓模式: 冰车撞断墓碑.
// 每撞断一个墓碑扣 680 点血，扣血结果低于 199 时设为 199；
// 若撞击前已低于 199，则撞碎墓碑后立即爆炸。
void Zombie::ZamboniBreakGraveStone(GridItem* theGraveStone)
{
    if (theGraveStone == nullptr || theGraveStone->mDead)
        return;

    theGraveStone->BreakGraveStone(true, true);

    if (mDead || IsDeadOrDying() || mZombiePhase == ZombiePhase::PHASE_ZAMBONI_FLAT)
        return;

    if (mBodyHealth < 199)
    {
        mBodyHealth = 0;
        mApp->PlayFoley(FoleyType::FOLEY_THUMP);
        ZamboniDeath(0U);
        return;
    }

    const int aGraveDamage = 680;
    int aHealthAfterDamage = mBodyHealth - aGraveDamage;
    if (aHealthAfterDamage < 199)
    {
        aHealthAfterDamage = 199;
    }

    int anOldDamageIndex = GetBodyDamageIndex();
    mBodyHealth = aHealthAfterDamage;
    mJustGotShotCounter = 25;
    mApp->PlayFoley(FoleyType::FOLEY_THUMP);

    if (mBodyHealth > 0)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim != nullptr && anOldDamageIndex != GetBodyDamageIndex())
        {
            if (GetBodyDamageIndex() == 1)
            {
                aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE1);
                aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE1);
            }
            else if (GetBodyDamageIndex() == 2)
            {
                aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
                aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
                if (mZombiePhase != ZombiePhase::PHASE_ZAMBONI_FLAT)
                    AddAttachedParticle(27, 72, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            }
        }
    }

    if (mBodyHealth <= 0)
    {
        ZamboniDeath(0U);
    }
}

//0x52E9A0
void Zombie::ZamboniDeath(unsigned int theDamageFlags)
{
    if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE))
    {
        if (mZombiePhase == ZombiePhase::PHASE_ZAMBONI_FLAT)
        {
            mPhaseCounter = 280;
        }
        else
        {
            mVelX = 0.0f;
            mFlatTires = true;
            mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
            mApp->AddTodParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
            if (Rand(4) == 0 && mPosX < 600.0f)
            {
                PlayZombieReanim("anim_wheelie2", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 10.0f);
                mPhaseCounter = 280;
            }
            else
            {
                Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
                TodParticleSystem* aParticle = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
                if (aParticle)
                {
                    aBodyReanim->AttachParticleToTrack("zombie_zamboni_1", aParticle, 35.0f, 85.0f);
                }

                mPhaseCounter = 280;
                PlayZombieReanim("anim_wheelie1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
            }
        }
    }
    else
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
        DieWithLoot();
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
    }
}

//0x52EC00
void Zombie::CatapultDeath(unsigned int theDamageFlags)
{
    if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE))
    {
        mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
        mApp->AddTodParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
        mVelX = 0.0f;

        AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
        mPhaseCounter = 280;
        PlayZombieReanim("anim_bounce", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
    }
    else
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
        DieWithLoot();
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
    }
}

//0x52EDB0
void Zombie::CheckSquish(ZombieAttackType theAttackType)
{
    Rect aAttackRect = GetZombieAttackRect();

    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mRow == mRow)
        {
            Rect aPlantRect = aPlant->GetPlantRect();
            if (GetRectOverlap(aAttackRect, aPlantRect) >= 20 && CanTargetPlant(aPlant, theAttackType) && !aPlant->IsSpiky())
            {
                SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, theAttackType);
                break;
            }
        }
    }

    if (mApp->IsIZombieLevel())
    {
        GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
        if (aBrain)
        {
            mBoard->mChallenge->IZombieSquishBrain(aBrain);
        }
    }
}

//0x52EEF0
bool Zombie::IsImmobilizied()
{
    return mIceTrapCounter > 0 || mButteredCounter > 0 || mYampolineCounter > 0;
}

//0x52EF10
bool Zombie::IsMovingAtChilledSpeed()
{
    if (mChilledCounter > 0)
        return true;

    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        Zombie* aLeader;
        if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            aLeader = this;
        }
        else
        {
            aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        }

        if (aLeader && !aLeader->IsDeadOrDying())
        {
            if (aLeader->mChilledCounter > 0)
            {
                return true;
            }

            for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
            {
                Zombie* aDancer = mBoard->ZombieTryToGet(aLeader->mFollowerZombieID[i]);
                if (aDancer && !aDancer->IsDeadOrDying() && aDancer->mChilledCounter > 0)
                {
                    return true;
                }
            }
        }
    }

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (mZombieType == ZombieType::ZOMBIE_DOG_WALKER || mZombieType == ZombieType::ZOMBIE_DOG)
    {
        Zombie* aLeader;
        if (mZombieType == ZombieType::ZOMBIE_DOG_WALKER)
        {
            aLeader = this;
        }
        else
        {
            aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        }

        if (aLeader && !aLeader->IsDeadOrDying())
        {
            if (aLeader->mChilledCounter > 0)
            {
                return true;
            }

            Zombie* aDog = mBoard->ZombieTryToGet(aLeader->mFollowerZombieID[0]);
            if (aDog && !aDog->IsDeadOrDying() && aDog->mChilledCounter > 0)
            {
                return true;
            }
        }
    }
#endif

    return false;
}

//0x52EFD0
void Zombie::SetAnimRate(float theAnimRate)
{
    mOriginalAnimRate = theAnimRate;
    ApplyAnimRate(theAnimRate);
}

//0x52EFF0
void Zombie::ApplyAnimRate(float theAnimRate)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        float aRate = IsMovingAtChilledSpeed() && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING ? theAnimRate * 0.5f : theAnimRate;

        // 泳池黑夜: 水路里没有原版 anim_swim 的僵尸放慢动作, 配合浮动看起来像在划水而不是走路
        if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && mInPool && IZombieIsPoolNightDuckyTubeType(mZombieType))
            aRate *= 0.55f;

        aBodyReanim->mAnimRate = aRate;
    }
}

//0x52F050
void Zombie::UpdateAnimSpeed()
{
    if (!IsOnBoard())
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;

    if (IsImmobilizied() || (mYuckyFace && mYuckyFaceCounter < 170))
    {
        ApplyAnimRate(0.0f);
       /* if (mZombieType == ZombieType::ZOMBIE_FLAG && mHasObject) {
            Reanimation* aFlagReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
            if (aFlagReanim) {
                aFlagReanim->mAnimRate = 0.0f;
            }
        }*/
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT || mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT || IsDeadOrDying())
    {
        ApplyAnimRate(mOriginalAnimRate);
        return;
    }

    if (mIsEating)
    {
        if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER || mZombieType == ZombieType::ZOMBIE_BALLOON || mZombieType == ZombieType::ZOMBIE_IMP || 
            mZombieType == ZombieType::ZOMBIE_DIGGER || mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX || mZombieType == ZombieType::ZOMBIE_SNORKEL || 
            mZombieType == ZombieType::ZOMBIE_YETI)
        {
            ApplyAnimRate(20.0f);
        }
        else
        {
            ApplyAnimRate(36.0f);
        }
    }
    else 
    {
        if (ZombieNotWalking() || IsBobsledTeamWithSled() || mZombieType == ZombieType::ZOMBIE_CATAPULT ||
            mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL ||
            mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
        {
            ApplyAnimRate(mOriginalAnimRate);
        }
        else if (aBodyReanim->TrackExists("_ground"))
        {
            ReanimatorTrack* aTrack = &aBodyReanim->mDefinition->mTracks.tracks[aBodyReanim->FindTrackIndex("_ground")];
            float aDistance = aTrack->mTransforms.mTransforms[aBodyReanim->mFrameStart + aBodyReanim->mFrameCount - 1].mTransX - aTrack->mTransforms.mTransforms[aBodyReanim->mFrameStart].mTransX;
            if (aDistance >= 1e-6f)
            {
                float aOneOverSpeed = aBodyReanim->mFrameCount / aDistance;
                float aAnimRate = mVelX * aOneOverSpeed * 47.0f / mScaleZombie;
                ApplyAnimRate(aAnimRate);
            }

           /* if (mZombieType == ZombieType::ZOMBIE_FLAG && mHasObject) {
                Reanimation* aFlagReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
                if (aFlagReanim && aFlagReanim->mAnimRate == 0.0f) {
                    aFlagReanim->mAnimRate = 15.0f;
                }
            }*/
        }
    }
}

void Zombie::ConvertToNormalZombie()
{
    StopZombieSound();
    mPosY = GetPosYBasedOnRow(mRow);
    mX = (int)mPosX;
    mY = (int)mPosY;

    mZombieType = ZombieType::ZOMBIE_NORMAL;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    mZombieAttackRect = Rect(50, 0, 20, 115);

    mAnimFrames = 12;
    mAnimTicksPerFrame = 12;
    mPhaseCounter = 0;

    PickRandomSpeed();
}

//0x52F250
void Zombie::StartEating()
{
    if (mIsEating)
        return;

    mIsEating = true;

    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || mZombiePhase == ZombiePhase::PHASE_SQUASH_PRE_LAUNCH)
        return;

    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING)
    {
        PlayZombieReanim("anim_laddereat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD)
    {
        PlayZombieReanim("anim_eat_nopaper", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
    }
    else
    {
        if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
        {

        }
        else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
        {
            if (mInPool)
            {
                PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
            }
            else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING)
            {
                PlayZombieReanim("anim_landeat_dolphin", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
            }
            else
            {
                PlayZombieReanim("anim_landeat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
            }
        }
        else
        {
            PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
        }

        if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_TRASHCAN)
        {
            ShowDoorArms(false);
        }
    }
}

//0x52F2E0
void Zombie::StartWalkAnim(int theBlendTime)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;

    PickRandomSpeed();
    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING)
    {
        PlayZombieReanim("anim_ladderwalk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD)
    {
        PlayZombieReanim("anim_walk_nopaper", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else if (mInPool && mZombieHeight != ZombieHeight::HEIGHT_IN_TO_POOL && mZombieHeight != ZombieHeight::HEIGHT_OUT_OF_POOL && aBodyReanim->TrackExists("anim_swim")
        // 泳池黑夜: 铁门僵尸的 reanim 在 anim_swim 里没有门(anim_screendoor)与门臂的帧, 一旦切到游泳动画门就整个消失.
        // 这个模式下它需要正常顶着门走路, 所以保持陆地上的行走动画(水管里腿被水面裁掉, 看起来同样是在水里走).
        && !(mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && mZombieType == ZombieType::ZOMBIE_DOOR))
    {
        PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else if ((mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL) && mBoard->mDanceMode)
    {
        PlayZombieReanim("anim_dance", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN)
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
        }
        else
        {
            PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
    }
    else
    {
        int aWalkAnimVariant = Rand(2);
        if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD || mZombieType == ZombieType::ZOMBIE_GATLING_HEAD)
        {
            aWalkAnimVariant = 0;
        }
        if (mZombieType == ZombieType::ZOMBIE_FLAG)
        {
            aWalkAnimVariant = 0;
        }

        if (aWalkAnimVariant == 0 && aBodyReanim->TrackExists("anim_walk2"))
        {
            PlayZombieReanim("anim_walk2", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
        }
        else if (aBodyReanim->TrackExists("anim_walk"))
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
        }
    }
}

//0x52F440
void Zombie::StopEating()
{
    if (!mIsEating)
        return;

    mIsEating = false;
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || mZombieType == ZombieType::ZOMBIE_SNORKEL)
        return;

    if (aBodyReanim)
    {
        StartWalkAnim(20);
    }

    if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_TRASHCAN)
    {
        ShowDoorArms(true);
    }

    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        Zombie* aLeader = nullptr;
        if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            aLeader = this;
        }
        else
        {
            aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        }
    }

    UpdateAnimSpeed();
}

//0x52F4C0
void Zombie::CheckIfPreyCaught()
{
    if (mZombieType == ZombieType::ZOMBIE_BUNGEE ||
        mZombieType == ZombieType::ZOMBIE_GARGANTUAR ||
        mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ||
        mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
        mZombieType == ZombieType::ZOMBIE_CATAPULT ||
        mZombieType == ZombieType::ZOMBIE_BOSS || 
        IsBouncingPogo() || 
        IsBobsledTeamWithSled() ||
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_IMP_LANDING || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD || 
        /*mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN || */
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        /*mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING ||*/
        mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING || 
        mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED || 
        mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER || 
        mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || 
        mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL || 
        IsTangleKelpTarget() || 
        mZombieHeight == ZombieHeight::HEIGHT_FALLING || 
        !mHasHead || 
        IsFlying() ||
        mYampolineCounter > 0 ||
        mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || mZombiePhase == ZombiePhase::PHASE_WALKING_DOG
#endif
        )
        return;
    
    int aTicksBetweenEats = TICKS_BETWEEN_EATS;
    if (mChilledCounter > 0)
    {
        aTicksBetweenEats *= 2;
    }
    if (mZombieAge % aTicksBetweenEats != 0)
    {
        return;
    }

    Zombie* aZombie = FindZombieTarget();
    if (aZombie)
    {
        EatZombie(aZombie);
        return;
    }

    if (!mMindControlled)
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
        if (aPlant)
        {
            EatPlant(aPlant);
            return;
        }

        // 2026-12-11 坟墓模式: 墓碑按"植物"处理, 僵尸也会停下来啃墓碑(血量 600, 普通植物 2 倍).
        if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
        {
            GridItem* aGraveStone = FindGraveStoneTarget();
            if (aGraveStone != nullptr && aGraveStone->GraveStoneIsIntact())
            {
                EatGraveStone(aGraveStone);
                return;
            }
        }
    }
    
    if (mApp->IsIZombieLevel() && mBoard->mChallenge->IZombieEatBrain(this))
    {
        return;
    }

    if (mIsEating)
    {
        StopEating();
    }
}

//0x52F6D0
void Zombie::PoolSplash(bool theInToPoolSound)
{
    float aOffsetX = 23.0f;
    float aOffsetY = 78.0f;
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
    {
        aOffsetX -= 37.0f;
        aOffsetY -= -8.0f;
    }

    mApp->AddReanimation(mX + aOffsetX, mY + aOffsetY, mRenderOrder + 1, ReanimationType::REANIM_SPLASH)->OverrideScale(0.8f, 0.8f);
    mApp->AddTodParticle(mX + aOffsetX + 37.0f, mY + aOffsetY + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
    mApp->AddTodParticle(mX + aOffsetX + 37.0f, mY + aOffsetY + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_POOL_SPLASH);

    if (theInToPoolSound)
    {
        mApp->PlayFoley(FoleyType::FOLEY_ZOMBIESPLASH);
    }
    else
    {
        mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
    }
}

// 2026-12-09: 新增植物僵尸公共逻辑
static bool IsNewPlantZombieType(ZombieType theType)
{
    return theType == ZombieType::ZOMBIE_SNOW_PEA_HEAD || theType == ZombieType::ZOMBIE_REPEATER_HEAD ||
        theType == ZombieType::ZOMBIE_FUMESHROOM_HEAD || theType == ZombieType::ZOMBIE_THREEPEATER_HEAD ||
        theType == ZombieType::ZOMBIE_KERNELPULT_HEAD || theType == ZombieType::ZOMBIE_UMBRELLA_HEAD ||
        theType == ZombieType::ZOMBIE_MELONPULT_HEAD || theType == ZombieType::ZOMBIE_GLOOMSHROOM_HEAD ||
        theType == ZombieType::ZOMBIE_CABBAGEPULT_HEAD || theType == ZombieType::ZOMBIE_STARFRUIT_HEAD;
}

static bool IsZombiePultHeadType(ZombieType theType)
{
    return theType == ZombieType::ZOMBIE_CABBAGEPULT_HEAD ||
        theType == ZombieType::ZOMBIE_KERNELPULT_HEAD ||
        theType == ZombieType::ZOMBIE_MELONPULT_HEAD;
}

Reanimation* Zombie::AttachPlantZombieHead(Reanimation* theBodyReanim, ZombieType theZombieType, float theReanimScale)
{
    if (theBodyReanim == nullptr)
        return nullptr;

    ReanimationType aHeadType = ReanimationType::REANIM_NONE;
    const char* aIdleTrack = "anim_idle";
    float aOffsetX = 55.0f;
    float aOffsetY = -5.0f;
    float aScale = 0.85f;
    switch (theZombieType)
    {
    case ZombieType::ZOMBIE_SNOW_PEA_HEAD:
        aHeadType = ReanimationType::REANIM_SNOWPEA;
        aIdleTrack = "anim_head_idle";
        aOffsetX = 65.0f;
        aScale = 1.0f;  // 与原版豌豆射手僵尸一致
        break;
    case ZombieType::ZOMBIE_REPEATER_HEAD:
        aHeadType = ReanimationType::REANIM_REPEATER;
        aIdleTrack = "anim_head_idle";
        aOffsetX = 65.0f;
        aScale = 1.0f;
        break;
    case ZombieType::ZOMBIE_FUMESHROOM_HEAD:
        aHeadType = ReanimationType::REANIM_FUMESHROOM;
        break;
    case ZombieType::ZOMBIE_THREEPEATER_HEAD:
        aHeadType = ReanimationType::REANIM_THREEPEATER;
        aOffsetX = 52.0f;
        aOffsetY = -14.0f;  // 茎底部再上提一点, 让植物的根/茎和僵尸脖子连上(默认 -5 会悬空)
        aScale = 0.85f;
        break;
    case ZombieType::ZOMBIE_KERNELPULT_HEAD:
        aHeadType = ReanimationType::REANIM_KERNELPULT;
        aOffsetY = -10.0f;
        aScale = 0.82f;
        break;
    case ZombieType::ZOMBIE_UMBRELLA_HEAD:
        aHeadType = ReanimationType::REANIM_UMBRELLALEAF;
        aOffsetX = 48.0f;
        aOffsetY = -8.0f;
        aScale = 0.78f;
        break;
    case ZombieType::ZOMBIE_MELONPULT_HEAD:
        aHeadType = ReanimationType::REANIM_MELONPULT;
        aOffsetY = -12.0f;
        aScale = 0.82f;
        break;
    case ZombieType::ZOMBIE_GLOOMSHROOM_HEAD:
        aHeadType = ReanimationType::REANIM_GLOOMSHROOM;
        aOffsetY = -14.0f;  // 蘑菇底部上提, 盖住僵尸脖子断口(默认 -5 会露出缝隙)
        break;
    case ZombieType::ZOMBIE_CABBAGEPULT_HEAD:
        aHeadType = ReanimationType::REANIM_CABBAGEPULT;
        aOffsetY = -10.0f;
        aScale = 0.82f;
        break;
    case ZombieType::ZOMBIE_STARFRUIT_HEAD:
        aHeadType = ReanimationType::REANIM_STARFRUIT;
        aScale = 0.9f;
        break;
    default:
        return nullptr;
    }

    theBodyReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    theBodyReanim->AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);
    ReanimatorTrackInstance* aTrackInstance = theBodyReanim->GetTrackInstanceByName("anim_head1");
    if (aTrackInstance == nullptr)
        return nullptr;
    aTrackInstance->mImageOverride = IMAGE_BLANK;

    Reanimation* aHeadReanim = gEffectSystem->mReanimationHolder->AllocReanimation(0.0f, 0.0f, 0, aHeadType);
    if (aHeadReanim == nullptr)
        return nullptr;
    aHeadReanim->OverrideScale(theReanimScale, theReanimScale);
    // 投手待机动画在原版用 reanim 自身 FPS(12.0f)播放; 通用 15.0f 会让篮子摆动偏快.
    float aIdleRate = 15.0f;
    if (IsZombiePultHeadType(theZombieType) && aHeadReanim->mDefinition != nullptr)
        aIdleRate = aHeadReanim->mDefinition->mFPS;
    aHeadReanim->PlayReanim(aIdleTrack, ReanimLoopType::REANIM_LOOP, 0, aIdleRate);
    if (theZombieType == ZombieType::ZOMBIE_KERNELPULT_HEAD)
    {
        // 与原版玉米投手待命状态一致: 篮子里只显示玉米粒, 不显示黄油.
        aHeadReanim->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_HIDDEN);
    }

    // 三线射手和原版植物一样：一个茎动画加三个独立头部，不能只画一个头。
    if (theZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD)
    {
        const char* aPlantTracks[3] = { "anim_head1", "anim_head2", "anim_head3" };
        const char* aIdleTracks[3] = { "anim_head_idle1", "anim_head_idle2", "anim_head_idle3" };
        for (int i = 0; i < 3; i++)
        {
            Reanimation* aThreeHead = gEffectSystem->mReanimationHolder->AllocReanimation(0.0f, 0.0f, 0, aHeadType);
            if (aThreeHead != nullptr)
            {
                aThreeHead->OverrideScale(theReanimScale, theReanimScale);
                aThreeHead->SetFramesForLayer(aIdleTracks[i]);
                aThreeHead->mLoopType = ReanimLoopType::REANIM_LOOP;
                aThreeHead->mAnimRate = 15.0f;
                aThreeHead->AttachToAnotherReanimation(aHeadReanim, aPlantTracks[i]);
            }
        }
    }

    AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
    theBodyReanim->mFrameBasePose = 0;
    if (aAttachEffect != nullptr)
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, aOffsetX, aOffsetY, 0.2f, -aScale, aScale);
    return aHeadReanim;
}

void Zombie::SetupPlantZombieHead()
{
    LoadPlainZombieReanim();
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
        return;
    if (IsOnBoard())
        aBodyReanim->SetFramesForLayer("anim_walk2");

    Reanimation* aHeadReanim = AttachPlantZombieHead(aBodyReanim, mZombieType);
    if (aHeadReanim != nullptr)
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
    mVariant = false;
}

void Zombie::DamagePlant(Plant* thePlant, int theDamage)
{
    if (thePlant == nullptr || thePlant->mDead || thePlant->mPlantHealth <= 0)
        return;

    // IZE: 和远程子弹/啃食一致, 向日葵被打掉血也要掉阳光(每 40 点一个阶段)
    if (gLawnApp != nullptr && gLawnApp->IsIZombieLevel() && thePlant->mSeedType == SeedType::SEED_SUNFLOWER)
    {
        int aHealthAfter = thePlant->mPlantHealth - theDamage;
        if (aHealthAfter / 40 < thePlant->mPlantHealth / 40 || aHealthAfter <= 0)
            mBoard->AddCoin(thePlant->mX, thePlant->mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
    }

    thePlant->mPlantHealth -= theDamage;
    thePlant->mEatenFlashCountdown = max(thePlant->mEatenFlashCountdown, 25);
    if (thePlant->mPlantHealth <= 0)
        thePlant->Die();
}

// 大喷菇僵尸: FumeCloud 粒子是按"植物朝右"定义的方向性云雾(X 场朝正方向).
// 直接镜像已有粒子没用: 之后新生成的粒子还是朝右, 而且 X 场每帧仍会把粒子往右推.
// 所以复制一份粒子定义, 把发射器 X 偏移和 X 场方向取反, 专门给僵尸朝左喷用, 不影响植物自己的 FumeCloud.
static TodParticleDefinition gFumeCloudLeftDefinition;
static bool gFumeCloudLeftDefinitionReady = false;

static void MirrorFloatTrackValuesX(FloatParameterTrack& theTrack)
{
    if (theTrack.mNodes == nullptr || theTrack.mCountNodes <= 0)
        return;
    FloatParameterTrackNode* aNewNodes = new FloatParameterTrackNode[theTrack.mCountNodes];
    memcpy(aNewNodes, theTrack.mNodes, sizeof(FloatParameterTrackNode) * theTrack.mCountNodes);
    for (int i = 0; i < theTrack.mCountNodes; i++)
    {
        float aLow = aNewNodes[i].mLowValue;
        aNewNodes[i].mLowValue = -aNewNodes[i].mHighValue;
        aNewNodes[i].mHighValue = -aLow;
    }
    theTrack.mNodes = aNewNodes;
}

TodParticleDefinition* GetFumeCloudLeftDefinition()
{
    if (gFumeCloudLeftDefinitionReady)
        return &gFumeCloudLeftDefinition;
    gFumeCloudLeftDefinitionReady = true;

    int aIndex = (int)ParticleEffect::PARTICLE_FUMECLOUD;
    if (gParticleDefArray == nullptr || aIndex < 0 || aIndex >= gParticleDefCount)
        return nullptr;

    TodParticleDefinition* aSource = &gParticleDefArray[aIndex];
    gFumeCloudLeftDefinition.mEmitterDefCount = aSource->mEmitterDefCount;
    gFumeCloudLeftDefinition.mEmitterDefs = new TodEmitterDefinition[aSource->mEmitterDefCount];
    memcpy(gFumeCloudLeftDefinition.mEmitterDefs, aSource->mEmitterDefs, sizeof(TodEmitterDefinition) * aSource->mEmitterDefCount);

    for (int i = 0; i < aSource->mEmitterDefCount; i++)
    {
        TodEmitterDefinition* aEmitter = &gFumeCloudLeftDefinition.mEmitterDefs[i];
        MirrorFloatTrackValuesX(aEmitter->mEmitterOffsetX);
        MirrorFloatTrackValuesX(aEmitter->mEmitterBoxX);
        if (aEmitter->mParticleFieldCount > 0 && aEmitter->mParticleFields != nullptr)
        {
            ParticleField* aFields = new ParticleField[aEmitter->mParticleFieldCount];
            memcpy(aFields, aEmitter->mParticleFields, sizeof(ParticleField) * aEmitter->mParticleFieldCount);
            for (int f = 0; f < aEmitter->mParticleFieldCount; f++)
            {
                if (aFields[f].mFieldType == ParticleFieldType::FIELD_POSITION ||
                    aFields[f].mFieldType == ParticleFieldType::FIELD_VELOCITY)
                {
                    MirrorFloatTrackValuesX(aFields[f].mX);
                }
            }
            aEmitter->mParticleFields = aFields;
        }
    }
    return &gFumeCloudLeftDefinition;
}

void Zombie::UpdateZombiePlantHead()
{
    if (!mHasHead)
        return;

    Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
    // 被寒冰减速时, 头部动画也放慢一半(和身体动画一致)
    auto ChilledRate = [&](float theRate) { return mChilledCounter > 0 ? theRate * 0.5f : theRate; };
    auto PlayIdle = [&]()
    {
        if (aHeadReanim == nullptr)
            return;
        const char* aIdle = (mZombieType == ZombieType::ZOMBIE_SNOW_PEA_HEAD ||
            mZombieType == ZombieType::ZOMBIE_REPEATER_HEAD) ? "anim_head_idle" : "anim_idle";
        // 投手(卷心菜/玉米/西瓜)的待机动画在原版按 reanim 定义 FPS(12.0f)播放,
        // 见 Plant::UpdateShooting 的 PlayIdleAnim(aBodyReanim->mDefinition->mFPS);
        // 这里不能和射手共用 15.0f, 否则篮子待机摆动明显偏快.
        float aIdleRate = 15.0f;
        if (IsZombiePultHeadType(mZombieType) && aHeadReanim->mDefinition != nullptr)
            aIdleRate = aHeadReanim->mDefinition->mFPS;
        if (aHeadReanim->TrackExists(aIdle))
            aHeadReanim->PlayReanim(aIdle, ReanimLoopType::REANIM_LOOP, 20, ChilledRate(aIdleRate));
    };

    // 叶子保护伞僵尸: 不攻击; 每次挡完子弹后把伞合上(只播一次开伞/合伞)
    if (mZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD)
    {
        UmbrellaReanimUpdateReverse(aHeadReanim);
        if (aHeadReanim != nullptr && aHeadReanim->IsAnimPlaying("anim_block") && aHeadReanim->mLoopCount > 0)
            PlayIdle();
        return;
    }

    // 正在啃植物时也要继续射击/投掷(与原版植物僵尸一致): 身体播啃食动画, 头部照常射击

    auto PlayShooting = [&](float theRate)
    {
        if (aHeadReanim == nullptr)
            return;
        const char* aTrack = mZombieType == ZombieType::ZOMBIE_STARFRUIT_HEAD ? "anim_shoot" : "anim_shooting";
        if (aHeadReanim->TrackExists(aTrack))
            aHeadReanim->PlayReanim(aTrack, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, ChilledRate(theRate));
    };

    // 出弹口跟随僵尸头骨的实时位置，不再从身体固定坐标凭空生成。
    float aOriginX = mPosX + 22.0f;
    float aOriginY = mPosY + 15.0f - mAltitude;
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim != nullptr)
    {
        int aTrackIndex = aBodyReanim->FindTrackIndex("anim_head1");
        if (aTrackIndex >= 0)
        {
            ReanimatorTransform aTransform;
            aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
            aOriginX = mPosX + aTransform.mTransX - 9.0f;
            aOriginY = mPosY + aTransform.mTransY + 6.0f - mAltitude;
        }
    }

    // 魅惑后改用植物侧子弹/投掷物(朝右打僵尸), 并沿用原版豌豆僵尸的魅惑配色; 未魅惑保持僵尸侧攻击不变.
    auto ApplyCharmedProjectileColor = [&](Projectile* theProjectile)
    {
        if (theProjectile == nullptr)
            return;
        theProjectile->mOverrideColor = ZOMBIE_MINDCONTROLLED_COLOR;
        theProjectile->mExtraAdditiveColor = theProjectile->mOverrideColor;
        theProjectile->mEnableExtraAdditiveDraw = true;
        theProjectile->mIsCharmedProjectile = true;
    };
    // 投手投掷口: 用植物头自身的动画矩阵变换原版 Plant::Fire 的投掷点, 投掷口跟着头部动作走.
    auto GetPultOrigin = [&](ProjectileType theType, float& theOutX, float& theOutY)
    {
        theOutX = aOriginX;
        theOutY = aOriginY;
        if (aHeadReanim == nullptr)
            return;

        float aPultX = 5.0f;      // 卷心菜投手
        float aPultY = -12.0f;
        if (mZombieType == ZombieType::ZOMBIE_KERNELPULT_HEAD)
        {
            aPultX = 19.0f;
            aPultY = -37.0f;
            if (theType == ProjectileType::PROJECTILE_BUTTER ||
                theType == ProjectileType::PROJECTILE_ZOMBIE_BUTTER)
            {
                aPultX = 12.0f;
                aPultY = -56.0f;
            }
        }
        else if (mZombieType == ZombieType::ZOMBIE_MELONPULT_HEAD)
        {
            aPultX = 25.0f;
            aPultY = -46.0f;
        }

        const SexyTransform2D& aHeadMatrix = aHeadReanim->mOverlayMatrix;
        theOutX = mPosX + aHeadMatrix.m02 + aPultX * aHeadMatrix.m00 + aPultY * aHeadMatrix.m01;
        theOutY = mPosY + aHeadMatrix.m12 + aPultX * aHeadMatrix.m10 + aPultY * aHeadMatrix.m11;
    };
    auto SpawnStraight = [&](ProjectileType theZombieType, ProjectileType thePlantType)
    {
        if (mMindControlled)
        {
            // 僵尸掉头朝右: 出弹口从左侧嘴巴换到右侧(原版豌豆僵尸用 90*mScaleZombie 做这个偏移).
            float aCharmedOriginX = aOriginX + 90.0f * mScaleZombie;
            Projectile* aProjectile = mBoard->AddProjectile(aCharmedOriginX, aOriginY, mRenderOrder, mRow, thePlantType);
            if (aProjectile != nullptr)
            {
                aProjectile->mDamageRangeFlags = 1;  // DAMAGES_GROUND: 只打未魅惑僵尸
                ApplyCharmedProjectileColor(aProjectile);
            }
        }
        else
        {
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, theZombieType);
            if (aProjectile != nullptr)
            {
                aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
                aProjectile->mDamageRangeFlags = 0;
            }
        }
        mApp->PlayFoley(FoleyType::FOLEY_THROW);
    };

    auto DamageFume = [&]() -> bool
    {
        bool aHit = false;
        Plant* aPlant = nullptr;
        while (mBoard->IteratePlants(aPlant))
        {
            if (aPlant->mDead || aPlant->mRow != mRow || aPlant->mPlantHealth <= 0)
                continue;
            float aPlantCenterX = aPlant->mX + 40.0f;
            if (aPlantCenterX >= mPosX - 340.0f && aPlantCenterX <= mPosX + 60.0f)
            {
                DamagePlant(aPlant, 20);
                aHit = true;
            }
        }
        return aHit;
    };
    auto DamageGloom = [&]() -> bool
    {
        bool aHit = false;
        Plant* aPlant = nullptr;
        while (mBoard->IteratePlants(aPlant))
        {
            if (aPlant->mDead || aPlant->mPlantHealth <= 0 || abs(aPlant->mRow - mRow) > 1)
                continue;
            if (fabsf((aPlant->mX + 40.0f) - (mPosX + 40.0f)) <= 120.0f)
            {
                DamagePlant(aPlant, 20);
                aHit = true;
            }
        }
        return aHit;
    };
    // 魅惑后改为对僵尸造成同类范围伤害(只打未魅惑僵尸, 不伤植物).
    auto DamageFumeZombies = [&]() -> bool
    {
        bool aHit = false;
        // 未魅惑射程 [p-340,p+60] 关于身体中心 p+60 镜像为 [p+60,p+460]。
        float aFumeCenterX = mPosX + 120.0f;
        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            if (aZombie == this || aZombie->IsDeadOrDying() || !aZombie->EffectedByDamage(9U))
                continue;
            int aRowDiff = aZombie->mZombieType == ZombieType::ZOMBIE_BOSS ? 0 : (aZombie->mRow - mRow);
            if (aRowDiff != 0)
                continue;
            float aZombieCenterX = aZombie->ZombieTargetLeadX(0.0f);
            // 魅惑后朝右, 与未魅惑朝左的范围完全镜像
            if (aZombieCenterX >= aFumeCenterX - 60.0f && aZombieCenterX <= aFumeCenterX + 340.0f)
            {
                aZombie->TakeDamage(20, 2U);  // 与原版大喷菇一致: 20 伤害, 穿过护盾
                aHit = true;
            }
        }
        return aHit;
    };
    // 2026-12-10: 未魅惑的大喷菇僵尸除了喷植物, 也要喷到左向范围内的魅惑僵尸.
    // 129 = DAMAGES_GROUND | DAMAGES_ONLY_MINDCONTROLLED, 只对魅惑僵尸成立.
    auto DamageFumeCharmedZombies = [&]() -> bool
    {
        bool aHit = false;
        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            if (aZombie == this || !aZombie->mMindControlled || aZombie->IsDeadOrDying() ||
                !aZombie->EffectedByDamage(129U))
                continue;
            if (aZombie->mRow != mRow)
                continue;
            float aZombieCenterX = aZombie->ZombieTargetLeadX(0.0f);
            // 未魅惑朝左: 范围和 DamageFume() 的植物范围完全一致(mPosX-340 .. mPosX+60).
            if (aZombieCenterX >= mPosX - 340.0f && aZombieCenterX <= mPosX + 60.0f)
            {
                aZombie->TakeDamage(20, 2U);  // 与原版大喷菇一致: 20 伤害, 穿过护盾
                aHit = true;
            }
        }
        return aHit;
    };
    auto DamageGloomZombies = [&]() -> bool
    {
        bool aHit = false;
        // 圆心40关于身体中心p+60镜像为80；+90只是枪口镜像，不能用作范围圆心。
        float aGloomCenterX = mPosX + 80.0f;
        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            if (aZombie == this || aZombie->IsDeadOrDying() || !aZombie->EffectedByDamage(9U))
                continue;
            int aRowDiff = aZombie->mZombieType == ZombieType::ZOMBIE_BOSS ? 0 : (aZombie->mRow - mRow);
            if (aRowDiff < -1 || aRowDiff > 1)
                continue;
            if (fabsf(aZombie->ZombieTargetLeadX(0.0f) - aGloomCenterX) <= 120.0f)
            {
                aZombie->TakeDamage(20, 2U);  // 与原版忧郁蘑菇一致: 20 伤害, 穿过护盾
                aHit = true;
            }
        }
        return aHit;
    };
    // 未魅惑忧郁菇也要伤害范围内的魅惑僵尸；与植物共用未魅惑圆心和三行范围。
    auto DamageGloomCharmedZombies = [&]() -> bool
    {
        bool aHit = false;
        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            if (aZombie == this || !aZombie->mMindControlled || aZombie->IsDeadOrDying() ||
                !aZombie->EffectedByDamage(129U))
                continue;
            int aRowDiff = aZombie->mZombieType == ZombieType::ZOMBIE_BOSS ? 0 : (aZombie->mRow - mRow);
            if (aRowDiff < -1 || aRowDiff > 1)
                continue;
            if (fabsf(aZombie->ZombieTargetLeadX(0.0f) - (mPosX + 40.0f)) <= 120.0f)
            {
                aZombie->TakeDamage(20, 2U);
                aHit = true;
            }
        }
        return aHit;
    };

    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_SNOW_PEA_HEAD:
        if (mPhaseCounter == 35) PlayShooting(35.0f);
        if (mPhaseCounter == 1) SpawnStraight(ProjectileType::PROJECTILE_ZOMBIE_SNOW_PEA, ProjectileType::PROJECTILE_SNOWPEA);
        if (mPhaseCounter == 0) { PlayIdle(); mPhaseCounter = 150; }
        break;

    case ZombieType::ZOMBIE_REPEATER_HEAD:
        if (mPhaseCounter == 60 || mPhaseCounter == 35) PlayShooting(45.0f);
        if (mPhaseCounter == 26 || mPhaseCounter == 1) SpawnStraight(ProjectileType::PROJECTILE_ZOMBIE_PEA, ProjectileType::PROJECTILE_PEA);
        if (mPhaseCounter == 0) { PlayIdle(); mPhaseCounter = 150; }
        break;

    case ZombieType::ZOMBIE_THREEPEATER_HEAD:
        if (mPhaseCounter == 1)
        {
            float aCharmedOriginX = aOriginX + (mMindControlled ? 90.0f * mScaleZombie : 0.0f);
            ProjectileType aType = mMindControlled ? ProjectileType::PROJECTILE_PEA : ProjectileType::PROJECTILE_ZOMBIE_PEA;
            for (int aRow = mRow - 1; aRow <= mRow + 1; aRow++)
            {
                if (!mBoard->RowCanHaveZombies(aRow))
                    continue;
                float aRowOriginY = aOriginY + (aRow - mRow) * 100.0f;
                Projectile* aProjectile = mBoard->AddProjectile(aCharmedOriginX, aRowOriginY, mRenderOrder, aRow, aType);
                if (aProjectile != nullptr)
                {
                    if (mMindControlled)
                    {
                        aProjectile->mDamageRangeFlags = 1;
                        ApplyCharmedProjectileColor(aProjectile);
                    }
                    else
                    {
                        aProjectile->mDamageRangeFlags = 0;
                        aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
                    }
                }
            }
            mApp->PlayFoley(FoleyType::FOLEY_THROW);
        }
        if (mPhaseCounter == 0) { PlayIdle(); mPhaseCounter = 150; }
        break;

    case ZombieType::ZOMBIE_STARFRUIT_HEAD:
        if (mPhaseCounter == 40) PlayShooting(28.0f);
        if (mPhaseCounter == 1)
        {
            const float aAngleX = cos(DEG_TO_RAD(30.0f)) * 3.33f;
            const float aAngleY = sin(DEG_TO_RAD(30.0f)) * 3.33f;
            float aCharmedOriginX = aOriginX + (mMindControlled ? 90.0f * mScaleZombie : 0.0f);
            // 2026-12-10 方向规则(和原版杨桃左右镜像一致, 不能改错):
            //   未魅惑(朝左) = 左上、左下、上、下、右
            //   魅惑  (朝右) = 右上、右下、上、下、左
            // 即"直线那一发永远朝身后, 两条斜线朝身前".
            float aFacingX = mMindControlled ? 1.0f : -1.0f;
            ProjectileType aType = mMindControlled ? ProjectileType::PROJECTILE_STAR : ProjectileType::PROJECTILE_ZOMBIE_STAR;
            for (int i = 0; i < 5; i++)
            {
                Projectile* aProjectile = mBoard->AddProjectile(aCharmedOriginX, aOriginY, mRenderOrder, mRow, aType);
                if (aProjectile == nullptr)
                    continue;
                aProjectile->mTargetZombieID = mBoard->ZombieGetID(this);
                if (mMindControlled)
                {
                    aProjectile->mDamageRangeFlags = 1;
                    ApplyCharmedProjectileColor(aProjectile);
                }
                else
                {
                    aProjectile->mDamageRangeFlags = 0;
                }
                // 不论是否魅惑, 僵尸星标都从植物头发出, 必须校正 shadow 差,
                // 否则 Projectile::CheckForCollision 的 >90 规则会让星标全程不参与碰撞.
                aProjectile->mShadowY = aProjectile->mPosY + 57.0f;
                aProjectile->mMotionType = ProjectileMotion::MOTION_STAR;
                switch (i)
                {
                case 0: aProjectile->mVelX = -3.33f * aFacingX;     aProjectile->mVelY = 0.0f;     break;  // 身后直线
                case 1: aProjectile->mVelX = 0.0f;                  aProjectile->mVelY = 3.33f;    break;  // 下
                case 2: aProjectile->mVelX = 0.0f;                  aProjectile->mVelY = -3.33f;   break;  // 上
                case 3: aProjectile->mVelX = aAngleX * aFacingX;    aProjectile->mVelY = aAngleY;  break;  // 身前下斜
                case 4: aProjectile->mVelX = aAngleX * aFacingX;    aProjectile->mVelY = -aAngleY; break;  // 身前上斜
                }
            }
            mApp->PlayFoley(FoleyType::FOLEY_THROW);
        }
        if (mPhaseCounter == 0) { PlayIdle(); mPhaseCounter = 150; }
        break;

    case ZombieType::ZOMBIE_CABBAGEPULT_HEAD:
    case ZombieType::ZOMBIE_KERNELPULT_HEAD:
    case ZombieType::ZOMBIE_MELONPULT_HEAD:
    {
        // 与 Plant::UpdateShooting 一致：投掷动作完整播完才回待机，不能发射后立即收篮/收手。
        if (aHeadReanim != nullptr &&
            aHeadReanim->IsAnimPlaying("anim_shooting") && aHeadReanim->mLoopCount > 0)
        {
            PlayIdle();
        }
        if (mPhaseCounter == 36)
        {
            // 原版三种投手 (Plant::FindTargetAndFire 的 body-anim 分支) 都在 body 上播放
            // "anim_shooting", 速率统一 35.0f; 卷心菜/玉米/西瓜的差别只在 mShootingCounter
            // (32/30/36), 动画速率本身没有区别, 所以三种都保持 35.0f.
            // 待机使用定义 FPS，射击播放完毕再切待机；寒冰由 ChilledRate 同步减速。
            PlayShooting(35.0f);
        }
        if (mPhaseCounter == 1)
        {
            if (mMindControlled)
            {
                // 魅惑后改用植物侧投掷物朝右打僵尸; 玉米黄油仍保持 1/4 概率.
                ProjectileType aType = ProjectileType::PROJECTILE_CABBAGE;
                if (mZombieType == ZombieType::ZOMBIE_KERNELPULT_HEAD)
                    aType = Rand(4) == 0 ? ProjectileType::PROJECTILE_BUTTER : ProjectileType::PROJECTILE_KERNEL;
                else if (mZombieType == ZombieType::ZOMBIE_MELONPULT_HEAD)
                    aType = ProjectileType::PROJECTILE_MELON;

                float aLobOriginX;
                float aLobOriginY;
                GetPultOrigin(aType, aLobOriginX, aLobOriginY);

                // 魅惑后朝右，只锁定投掷口右前方的非魅惑僵尸(按 50 帧后的预判位置瞄准)。
                // 至少预留 70px：原版落点偏移为 30px，最小水平射程为 40px；
                // 贴身目标的预判位置若在投掷口左侧，就不能选它来触发向后投掷或过冲打空。
                Zombie* aTargetZombie = nullptr;
                float aBestDistance = 99999.0f;
                Zombie* aZombie = nullptr;
                while (mBoard->IterateZombies(aZombie))
                {
                    if (aZombie == this || aZombie->mMindControlled || !aZombie->mHasHead || aZombie->IsDeadOrDying())
                        continue;
                    if (aZombie->mRow != mRow || !aZombie->EffectedByDamage(1U))
                        continue;
                    float aDistance = aZombie->ZombieTargetLeadX(50.0f) - aLobOriginX;
                    if (aDistance >= 70.0f && aDistance < aBestDistance)
                    {
                        aBestDistance = aDistance;
                        aTargetZombie = aZombie;
                    }
                }

                float aTargetX;
                float aTargetY;
                if (aTargetZombie != nullptr)
                {
                    Rect aZombieRect = aTargetZombie->GetZombieRect();
                    aTargetX = aTargetZombie->ZombieTargetLeadX(50.0f);
                    aTargetY = (float)aZombieRect.mY;
                }
                else
                {
                    // 没有目标时向前固定 320px + 随机偏移(-40..40) 空投, 和未魅惑的空投对称.
                    float aThrowDistance = 320.0f + (float)RandRangeInt(-40, 40);
                    aTargetX = mPosX + aThrowDistance;
                    int aTargetGridX = mBoard->PixelToGridXKeepOnBoard((int)aTargetX, 0);
                    aTargetY = (float)mBoard->GridToPixelY(aTargetGridX, mRow) + 67.0f;
                }

                // 完全沿用原版 Plant::Fire() 的投手重力参数，但魅惑后始终向右投掷。
                // 即使贴身目标的 50 帧预判落点移动到投掷口左侧，也不能因此转身向后。
                float aDirectionX = 1.0f;
                float aRangeX = aTargetX - aLobOriginX - 30.0f;
                float aRangeY = aTargetY - aLobOriginY;
                if (aRangeX < 40.0f)
                    aRangeX = 40.0f;
                Projectile* aProjectile = mBoard->AddProjectile(aLobOriginX, aLobOriginY, mRenderOrder, mRow, aType);
                if (aProjectile != nullptr)
                {
                    aProjectile->mProjectileAge = 0;
                    aProjectile->mDamageRangeFlags = 1;  // DAMAGES_GROUND: 只打未魅惑僵尸
                    aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
                    aProjectile->mVelX = aDirectionX * aRangeX / 120.0f;
                    aProjectile->mVelY = 0.0f;
                    aProjectile->mVelZ = aRangeY / 120.0f - 7.0f;
                    aProjectile->mAccZ = 0.115f;
                    ApplyCharmedProjectileColor(aProjectile);
                }
                mApp->PlayFoley(FoleyType::FOLEY_THROW);
            }
            else
            {
            // 优先锁定本行最近的魅惑僵尸; 没有魅惑目标时才按原最左植物/空投规则.
            Zombie* aTargetMindControlled = nullptr;
            float aBestMindDistance = 99999.0f;
            Zombie* aMindCandidate = nullptr;
            while (mBoard->IterateZombies(aMindCandidate))
            {
                if (aMindCandidate == this || !aMindCandidate->mMindControlled || !aMindCandidate->mHasHead ||
                    aMindCandidate->IsDeadOrDying() || aMindCandidate->mRow != mRow ||
                    !aMindCandidate->EffectedByDamage(129U))
                    continue;
                float aDistance = mPosX - aMindCandidate->ZombieTargetLeadX(0.0f);
                if (aDistance >= 0.0f && aDistance < aBestMindDistance)
                {
                    aBestMindDistance = aDistance;
                    aTargetMindControlled = aMindCandidate;
                }
            }

            // 与原版投手一致: 优先打最靠左(离脑子最近)的植物, 跳过地刺/地刺王
            Plant* aTargetPlant = nullptr;
            float aBestX = 99999.0f;
            Plant* aPlant = nullptr;
            while (mBoard->IteratePlants(aPlant))
            {
                if (aPlant->mDead || aPlant->mRow != mRow || aPlant->mPlantHealth <= 0)
                    continue;
                if (aPlant->mSeedType == SeedType::SEED_SPIKEWEED || aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
                    continue;
                if (aPlant->mX < mPosX && aPlant->mX < aBestX)
                {
                    aBestX = aPlant->mX;
                    aTargetPlant = aPlant;
                }
            }

            ProjectileType aType = ProjectileType::PROJECTILE_ZOMBIE_CABBAGE;
            if (mZombieType == ZombieType::ZOMBIE_KERNELPULT_HEAD)
                aType = Rand(4) == 0 ? ProjectileType::PROJECTILE_ZOMBIE_BUTTER : ProjectileType::PROJECTILE_ZOMBIE_KERNEL;
            else if (mZombieType == ZombieType::ZOMBIE_MELONPULT_HEAD)
                aType = ProjectileType::PROJECTILE_ZOMBIE_MELON;

            // 投掷口放在"植物头"自己的投掷位置上(和原版植物 Fire() 的坐标一致),
            // 而不是僵尸嘴边; 头的动画(举起/投掷)会带着这个点一起动.
            float aLobOriginX = aOriginX;
            float aLobOriginY = aOriginY;
            if (aHeadReanim != nullptr)
            {
                float aPultX = 5.0f;      // 卷心菜投手
                float aPultY = -12.0f;
                if (mZombieType == ZombieType::ZOMBIE_KERNELPULT_HEAD)
                {
                    aPultX = 19.0f;
                    aPultY = -37.0f;
                    if (aType == ProjectileType::PROJECTILE_ZOMBIE_BUTTER)
                    {
                        aPultX = 12.0f;
                        aPultY = -56.0f;
                    }
                }
                else if (mZombieType == ZombieType::ZOMBIE_MELONPULT_HEAD)
                {
                    aPultX = 25.0f;
                    aPultY = -46.0f;
                }

                const SexyTransform2D& aHeadMatrix = aHeadReanim->mOverlayMatrix;
                aLobOriginX = mPosX + aHeadMatrix.m02 + aPultX * aHeadMatrix.m00 + aPultY * aHeadMatrix.m01;
                aLobOriginY = mPosY + aHeadMatrix.m12 + aPultX * aHeadMatrix.m10 + aPultY * aHeadMatrix.m11;
            }

            // 无论前方是否有植物都要投掷(与原版豌豆僵尸一致): 没有目标时朝前方固定距离(相对僵尸位置)扔.
            float aTargetX;
            float aTargetY;
            float aShadowY;
            if (aTargetMindControlled != nullptr)
            {
                Rect aZombieRect = aTargetMindControlled->GetZombieRect();
                aTargetX = aTargetMindControlled->ZombieTargetLeadX(50.0f);
                aTargetY = (float)aZombieRect.mY;
                aShadowY = aTargetMindControlled->mPosY + 97.0f;
            }
            else if (aTargetPlant != nullptr)
            {
                Rect aPlantRect = aTargetPlant->GetPlantRect();
                aTargetX = aTargetPlant->mX + 40.0f;
                aTargetY = (float)aPlantRect.mY;
                aShadowY = aTargetPlant->mY + 67.0f;
            }
            else
            {
                // 前方没有可投植物时不再索敌脑子: 朝僵尸前方固定 320px + 随机偏移(-40..40) 空投.
                // 用 RandRangeInt 而不是固定值, 避免每发都落在同一个点上.
                float aThrowDistance = 320.0f + (float)RandRangeInt(-40, 40);
                aTargetX = mPosX - aThrowDistance;
                // 即使目标已经超出地图左缘也保留完整相对距离, 不缩短、不夹到固定点.
                int aTargetGridX = mBoard->PixelToGridXKeepOnBoard((int)aTargetX, 0);
                // 无植物时目标就是本行地面线, 不能用格顶, 否则碎裂粒子会悬空约一格.
                aTargetY = (float)mBoard->GridToPixelY(aTargetGridX, mRow) + 67.0f;
                aShadowY = aTargetY;
            }

            // 普通投掷采用原版 Plant::Fire() 的 120 帧重力参数; 僵尸朝左, 水平速度取反.
            // 植物已经贴在僵尸脸上时不再高抛, 用 8 帧直线把投掷物直接砸到目标上.
            // 原版植物朝右使用 target-origin-30; 镜像朝左时该偏移也必须反号.
            float aRangeX = aLobOriginX - aTargetX + 30.0f;
            float aRangeY = aTargetY - aLobOriginY;
            if (aRangeX < 40.0f)
                aRangeX = 40.0f;
            bool aDirectSmash = aTargetPlant != nullptr && aLobOriginX - aTargetX <= 100.0f;
            Projectile* aProjectile = mBoard->AddProjectile(aLobOriginX, aLobOriginY, mRenderOrder, mRow, aType);
            if (aProjectile != nullptr)
            {
                // 目标ID协议: 发射时把选定的植物 PlantID 借用现成的 mTargetZombieID 保存,
                // Projectile.cpp 的落地碰撞只认这个ID, 防止下降途中误打第二列植物.
                // 无目标时写 ZOMBIEID_NULL(投掷物纯空投, 不伤害任何植物).
                aProjectile->mTargetZombieID = aTargetMindControlled != nullptr
                    ? (ZombieID)mBoard->mZombies.DataArrayGetID(aTargetMindControlled)
                    : (aTargetPlant != nullptr
                    ? (ZombieID)mBoard->mPlants.DataArrayGetID(aTargetPlant)
                    : ZombieID::ZOMBIEID_NULL);
                aProjectile->mHitTorchwoodGridX = aTargetMindControlled != nullptr ? 1 : -1;
                aProjectile->mProjectileAge = 0;
                aProjectile->mCobTargetX = aTargetX;
                aProjectile->mCobTargetRow = mRow;
                aProjectile->mShadowY = aShadowY;
                if (aDirectSmash)
                {
                    aProjectile->mVelX = (aTargetX - 30.0f - aLobOriginX) / 8.0f;
                    aProjectile->mVelY = aRangeY / 8.0f;
                    aProjectile->mVelZ = 0.0f;
                    aProjectile->mAccZ = 0.0f;
                    aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
                }
                else
                {
                    aProjectile->mVelX = -aRangeX / 120.0f;
                    aProjectile->mVelY = 0.0f;
                    aProjectile->mVelZ = aRangeY / 120.0f - 7.0f;
                    aProjectile->mAccZ = 0.115f;
                    aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
                }
            }
                mApp->PlayFoley(FoleyType::FOLEY_THROW);
            }
        }
        if (mPhaseCounter == 0) { mPhaseCounter = 300; }
        break;
    }

    case ZombieType::ZOMBIE_FUMESHROOM_HEAD:
        if (mPhaseCounter == 50) PlayShooting(35.0f);
        if (mPhaseCounter == 35)
        {
            // 未魅惑: 从左侧嘴部(朝左)喷出, 用一份 X 方向取反的 FumeCloud 定义.
            // 魅惑后: 出烟口换到右侧, 用原版朝右的 FumeCloud, 云雾朝右飘向僵尸.
            float aFx = aOriginX + (mMindControlled ? 90.0f * mScaleZombie : 0.0f);
            float aFy = aOriginY + 16.0f;
            int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
            if (mMindControlled)
            {
                mApp->AddTodParticle(aFx, aFy, aRenderOrder, ParticleEffect::PARTICLE_FUMECLOUD);
            }
            else
            {
                TodParticleDefinition* aFumeDef = GetFumeCloudLeftDefinition();
                TodParticleSystem* aFume = nullptr;
                if (aFumeDef != nullptr && gEffectSystem != nullptr && gEffectSystem->mParticleHolder != nullptr)
                    aFume = gEffectSystem->mParticleHolder->AllocParticleSystemFromDef(aFx, aFy, aRenderOrder, aFumeDef, ParticleEffect::PARTICLE_FUMECLOUD);
                if (aFume == nullptr)
                    mApp->AddTodParticle(aFx, aFy, aRenderOrder, ParticleEffect::PARTICLE_FUMECLOUD);
            }
        }
        if (mPhaseCounter == 1)
        {
            // 2026-12-10: 未魅惑时除伤害植物外, 同时伤害左向范围内的魅惑僵尸(不影响魅惑后打普通僵尸的逻辑).
            bool aHit;
            if (mMindControlled)
            {
                aHit = DamageFumeZombies();
            }
            else
            {
                bool aHitPlants = DamageFume();
                bool aHitCharmedZombies = DamageFumeCharmedZombies();
                aHit = aHitPlants || aHitCharmedZombies;
            }
            if (aHit) mApp->PlayFoley(FoleyType::FOLEY_FUME);
        }
        if (mPhaseCounter == 0) { PlayIdle(); mPhaseCounter = 150; }
        break;

    case ZombieType::ZOMBIE_GLOOMSHROOM_HEAD:
        // 初始 mPhaseCounter=200, 首次更新时已经自减到 199, 所以这里用 199 触发射击动画
        if (mPhaseCounter == 199)
        {
            PlayShooting(14.0f);
        }
        if (mPhaseCounter == 136 || mPhaseCounter == 108 || mPhaseCounter == 80 || mPhaseCounter == 52)
        {
            // 烟雾和伤害共用圆心：未魅惑40，按身体中心p+60镜像后为80。
            float aGloomCenterX = mPosX + (mMindControlled ? 80.0f : 40.0f);
            mApp->AddTodParticle(aGloomCenterX, mPosY + 40.0f, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0), ParticleEffect::PARTICLE_GLOOMCLOUD);
        }
        if (mPhaseCounter == 126 || mPhaseCounter == 98 || mPhaseCounter == 70 || mPhaseCounter == 42)
        {
            // 魅惑后同一范围改为伤害僵尸(不伤植物); GloomCloud 本身是四周扩散的, 无需镜像.
            if (mMindControlled)
            {
                if (DamageGloomZombies())
                    mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
            }
            else
            {
                bool aHitPlants = DamageGloom();
                bool aHitCharmedZombies = DamageGloomCharmedZombies();
                if (aHitPlants || aHitCharmedZombies)
                    mApp->PlayFoley(FoleyType::FOLEY_SPLAT);  // 命中植物或魅惑僵尸都播放普通受击音效
            }
        }
        if (mPhaseCounter == 0) { PlayIdle(); mPhaseCounter = 200; }
        break;

    default:
        break;
    }
}

//0x52F870
// IZE 泳池黑夜: 这些僵尸原本被判定为"不能进泳池", 于是 mInPool 一直是 false,
// 而 CanTargetPlant 会用 "!mInPool && 水上植物" 直接拒绝锁定 -> 表现为无视水路上的植物.
// 在这个模式下允许它们入水, 它们就能正常啃水上的植物.
bool Zombie::ZombieTypeCanGoInPoolInIZombiePoolNight(ZombieType theZombieType)
{
    // 矿工/跳跳/冰车/投篮车/舞王/扶梯/橄榄球/读报/雪人/小丑/伴舞一律按"水路非法"处理(直接淹死)
    // 巨人/红眼巨人(2026-12-02 用户要求): 允许入水 -> CheckForPool 会把它们沉进水里
    // (mInPool + HEIGHT_IN_TO_POOL, 水面裁掉下半身), 而不是站在水面上走.
    return theZombieType == ZombieType::ZOMBIE_IMP ||
        theZombieType == ZombieType::ZOMBIE_POLEVAULTER ||
        theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD ||
        theZombieType == ZombieType::ZOMBIE_DOOR ||
        theZombieType == ZombieType::ZOMBIE_GARGANTUAR ||
        theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR;
}

void Zombie::CheckForPool()
{
    bool aCanGoInPool = Zombie::ZombieTypeCanGoInPool(mZombieType);
    if (!aCanGoInPool && mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT &&
        Zombie::ZombieTypeCanGoInPoolInIZombiePoolNight(mZombieType))
    {
        aCanGoInPool = true;
    }
    if (!aCanGoInPool || IsFlying())
    {
        return;
    }
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        return;
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
    {
        return;
    }

    bool aIsPoolSquare = 
        mBoard->IsPoolSquare(mBoard->PixelToGridX(mX + 75, mY), mRow) && 
        mBoard->IsPoolSquare(mBoard->PixelToGridX(mX + 45, mY), mRow) && 
        mX < 680;

    if (!mInPool && aIsPoolSquare)
    {
        if (mBoard->mIceTrapCounter > 0)
        {
            mIceTrapCounter = mBoard->mIceTrapCounter;
            ApplyChill(true);
        }
        else
        {
            mZombieHeight = ZombieHeight::HEIGHT_IN_TO_POOL;
            mInPool = true;

            if (mZombieType != ZombieType::ZOMBIE_BALLOON 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
                && mZombieType != ZombieType::ZOMBIE_PROPELLER
#endif
                )
            {
                PoolSplash(true);
            }
        }
    }
    else if (mInPool && !aIsPoolSquare)
    {
        mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
        StartWalkAnim(0);
        PoolSplash(false);
    }
}

//0x52F9C0
bool Zombie::IsOnHighGround()
{
    return IsOnBoard() && mBoard->mGridSquareType[mBoard->PixelToGridXKeepOnBoard(mX + 75, mY)][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
}

//0x52FA20
void Zombie::CheckForHighGround()
{
    if (mZombieHeight != ZombieHeight::HEIGHT_ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_BUNGEE)
        return;

    bool aIsHighGround = IsOnHighGround();
    if (!mOnHighGround && aIsHighGround)
    {
        mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
        mOnHighGround = true;
    }
    else if (mOnHighGround && !aIsHighGround)
    {
        mZombieHeight = ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND;
    }
}

//0x52FA60
void Zombie::StartMindControlled()
{
    BungeeReleaseCharmedTarget();
    mApp->PlaySample(SOUND_MINDCONTROLLED);
    mMindControlled = true;
    mLastPortalX = -1;

    if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        ReportAchievement::GiveAchievement(mApp, AchievementId::DiscoIsUndead, true);

        for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
        {
            mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        Zombie* aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        if (aLeader)
        {
            ZombieID aId = mBoard->ZombieGetID(this);
            for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
            {
                if (aLeader->mFollowerZombieID[i] == aId)
                {
                    aLeader->mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
                    break;
                }
            }
        }

        mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    }
    else
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
        if (aZombie)
        {
            aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
            mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        Rect aZombieRect = GetZombieRect();
        int aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
        int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 4;

        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
        Coin* mCoin = mBoard->AddCoin(aCenterX - 20, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 30, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 40, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 50, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
    }
}

//0x52FB40
void Zombie::EatPlant(Plant* thePlant)
{
    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
    {
        mPhaseCounter = 1;
        return;
    }

    if (mYuckyFace)
        return;

    if (mBoard->GetLadderAt(thePlant->mPlantCol, thePlant->mRow) && mZombieType != ZombieType::ZOMBIE_DIGGER)  // 矿工僵尸无视梯子
    {
        StopEating();

        if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL && mUseLadderCol != thePlant->mPlantCol)
        {
            mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
            mUseLadderCol = thePlant->mPlantCol;
        }

        return;
    }

    StartEating();

    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_PRE_LAUNCH)
        return;

    if (thePlant->mSeedType == SeedType::SEED_JALAPENO || 
        thePlant->mSeedType == SeedType::SEED_CHERRYBOMB || 
        thePlant->mSeedType == SeedType::SEED_DOOMSHROOM ||
        thePlant->mSeedType == SeedType::SEED_ICESHROOM || 
        thePlant->mSeedType == SeedType::SEED_HYPNOSHROOM || 
        thePlant->mState == PlantState::STATE_FLOWERPOT_INVULNERABLE ||
        thePlant->mState == PlantState::STATE_LILYPAD_INVULNERABLE || 
        thePlant->mState == PlantState::STATE_SQUASH_LOOK || 
        thePlant->mState == PlantState::STATE_SQUASH_PRE_LAUNCH 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || thePlant->mSeedType == SeedType::SEED_CHERRYHOVERBOMB ||
        thePlant->mSeedType == SeedType::SEED_TIMESTOPPER
#endif
        )
    {
        if (!thePlant->mIsAsleep)
        {
            return;
        }
    }
    if (thePlant->mSeedType == SeedType::SEED_POTATOMINE && thePlant->mState != PlantState::STATE_NOTREADY)
    {
        return;
    }

    bool triggered = false;
    if (thePlant->mSeedType == SeedType::SEED_BLOVER)
    {
        triggered = true;
    }
    if (thePlant->mSeedType == SeedType::SEED_ICESHROOM  && !thePlant->mIsAsleep)
    {
        triggered = true;
    }
    if (triggered)
    {
        thePlant->DoSpecial();
        return;
    }

    if (mChilledCounter > 0 && mZombieAge % 2 == 1)
        return;

    if (mApp->IsIZombieLevel() && thePlant->mSeedType == SeedType::SEED_SUNFLOWER)
    {
        int aStageBeforeChew = thePlant->mPlantHealth / 40;
        int aStageAfterChew = (thePlant->mPlantHealth - DAMAGE_PER_EAT) / 40;
        if (aStageAfterChew < aStageBeforeChew || thePlant->mPlantHealth - DAMAGE_PER_EAT <= 0)  // 若本次啃食令植物血量下降了至少 1 个阶段
        {
            mBoard->AddCoin(thePlant->mX, thePlant->mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
        }
    }

    int aChewDamage = DAMAGE_PER_EAT;
    if (gPvzToolkitBridge.flags & TK_CHEAT_PLANT_INVINCIBLE)
        aChewDamage = 0;
    else if (gPvzToolkitBridge.flags & TK_CHEAT_PLANT_WEAK)
        aChewDamage *= 3;

    thePlant->mPlantHealth -= aChewDamage;
    thePlant->mRecentlyEatenCountdown = 50;
    if (mApp->IsIZombieLevel() && mJustGotShotCounter < -500)
    {
        if (thePlant->mSeedType == SeedType::SEED_WALLNUT || thePlant->mSeedType == SeedType::SEED_TALLNUT || thePlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
        {
            thePlant->mPlantHealth -= aChewDamage;
        }
    }

    if (thePlant->mPlantHealth <= 0)
    {
        if (thePlant->mSeedType == SeedType::SEED_EXPLODE_O_NUT)
        {
            thePlant->DoSpecial();
            return;
        }

        mApp->PlaySample(SOUND_GULP);

        mBoard->mPlantsEaten++;
        thePlant->Die();
        mBoard->mChallenge->ZombieAtePlant(this, thePlant);

        if (mBoard->mLevel >= 2 && mBoard->mLevel <= 4 && mApp->IsFirstTimeAdventureMode())
        {
            if (thePlant->mPlantCol > 4 && mBoard->mPlants.mSize < 15 && thePlant->mSeedType == SeedType::SEED_PEASHOOTER)
            {
                mBoard->DisplayAdvice(_S("[ADVICE_PEASHOOTER_DIED]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_PEASHOOTER_DIED);
            }
        }
    }
}

// 2026-12-11 坟墓模式: 僵尸啃食墓碑(墓碑血量 = 普通植物 300 的 2 倍 = 600, 见 GridItem::GRAVE_STONE_MAX_HEALTH).
void Zombie::EatGraveStone(GridItem* theGraveStone)
{
    if (theGraveStone == nullptr || theGraveStone->mDead)
        return;

    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
    {
        mPhaseCounter = 1;
        return;
    }

    if (mYuckyFace)
        return;

    StartEating();

    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_PRE_LAUNCH)
        return;

    if (mChilledCounter > 0 && mZombieAge % 2 == 1)
        return;

    int aChewDamage = DAMAGE_PER_EAT;
    if (gPvzToolkitBridge.flags & TK_CHEAT_PLANT_INVINCIBLE)
        aChewDamage = 0;
    else if (gPvzToolkitBridge.flags & TK_CHEAT_PLANT_WEAK)
        aChewDamage *= 3;

    if (mZombieAge % 40 == 0)
    {
        mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
    }

    theGraveStone->GraveStoneDamage(aChewDamage);
}

//0x52FE10
void Zombie::EatZombie(Zombie* theZombie)
{
    if (theZombie->mShieldType != ShieldType::SHIELDTYPE_NONE && theZombie->mShieldHealth > 0) {
        theZombie->TakeShieldDamage(DAMAGE_PER_EAT, 9U);
    } else if (theZombie->mHelmType != HelmType::HELMTYPE_NONE && theZombie->mHelmHealth > 0) {
        theZombie->TakeHelmDamage(DAMAGE_PER_EAT, 9U);
    }
    else {
        theZombie->TakeDamage(DAMAGE_PER_EAT, 9U);
    }
    //theZombie->TakeDamage(DAMAGE_PER_EAT, 9U);
    StartEating();
    if (theZombie->mBodyHealth <= 0) {
        mApp->PlaySample(SOUND_GULP);
    }
}

//0x52FE50
bool Zombie::TrySpawnLevelAward()
{
    if (!IsOnBoard() || mBoard->HasLevelAwardDropped() || mBoard->mLevelComplete || mDroppedLoot)
    {
        return false;
    }

    if (mApp->IsFinalBossLevel())
    {
        if (mZombieType != ZombieType::ZOMBIE_BOSS)
        {
            return false;
        }
        else
        {
            bool defeatedBosses = true;

            Zombie* aZombie = nullptr;
            while (mBoard->IterateZombies(aZombie))
            {
                if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS && !aZombie->IsDeadOrDying()) {
                    defeatedBosses = false;
                    break;
                }
            }

            if (!defeatedBosses)
                return false;
        }
    }
    else if (mApp->IsScaryPotterLevel())
    {
        if (!mBoard->mChallenge->ScaryPotterIsCompleted())
        {
            return false;
        }
    }
    else if (mApp->IsContinuousChallenge() || mBoard->mCurrentWave < mBoard->mNumWaves || mBoard->AreEnemyZombiesOnScreen())
    {
        return false;
    }
    
    if (mApp->IsWhackAZombieLevel() && mBoard->mZombieCountDown > 0)
    {
        return false;
    }

    mBoard->mLevelAwardSpawned = true;
    mApp->mBoardResult = BoardResult::BOARDRESULT_WON;

    Rect aZombieRect = GetZombieRect();
    int aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
    int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 2;

    if (!mBoard->IsSurvivalStageWithRepick() && !mBoard->IsLastStandStageWithRepick())
    {
        mBoard->RemoveAllZombies();
    }

    CoinType aCoinType;
    if (mApp->IsScaryPotterLevel() && !mBoard->IsFinalScaryPotterStage())
    {
        aCoinType = CoinType::COIN_NONE;
        mBoard->mChallenge->PuzzlePhaseComplete(mBoard->PixelToGridXKeepOnBoard(mPosX + 75, mPosY), mRow);
    }
    else if (mApp->IsAdventureMode() && mBoard->mLevel <= 50)
    {
        if (mBoard->mLevel < mApp->mPlayerInfo->GetLevel())
        {
            aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
        }
        else if (mBoard->mLevel == 9 || mBoard->mLevel == 19 || mBoard->mLevel == 29 || mBoard->mLevel == 39 || mBoard->mLevel == 49)
        {
            aCoinType = CoinType::COIN_NOTE;
        }
        else if (mBoard->mLevel == 50)
        {
            aCoinType = mApp->HasFinishedAdventure() ? CoinType::COIN_AWARD_MONEY_BAG : CoinType::COIN_AWARD_SILVER_SUNFLOWER;
            if (!mApp->HasFinishedAdventure()) ReportAchievement::GiveAchievement(mApp, AchievementId::HomeSecurity, true);
        }
        else if (mApp->HasFinishedAdventure())
        {
            aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
        }
        else if (mBoard->mLevel == 4)
        {
            aCoinType = CoinType::COIN_SHOVEL;
        }
        else if (mBoard->mLevel == 14)
        {
            aCoinType = CoinType::COIN_ALMANAC;
        }
        else if (mBoard->mLevel == 24)
        {
            aCoinType = CoinType::COIN_CARKEYS;
        }
        else if (mBoard->mLevel == 34)
        {
            aCoinType = CoinType::COIN_TACO;
        }
        else if (mBoard->mLevel == 44)
        {
            aCoinType = CoinType::COIN_WATERING_CAN;
        }
        else
        {
            aCoinType = CoinType::COIN_FINAL_SEED_PACKET;
        }
    }
    else if (mBoard->IsSurvivalStageWithRepick())
    {
        aCoinType = CoinType::COIN_NONE;
        mBoard->FadeOutLevel();
    }
    else if (mBoard->IsLastStandStageWithRepick() || mApp->IsLastStandEndless(mApp->mGameMode))
    {
        aCoinType = CoinType::COIN_NONE;
        mBoard->FadeOutLevel();
        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
        for (int i = 0; i < 10; i++)
        {
            mBoard->AddCoin(aCenterX + i * 5, aCenterY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
        }
    }
    else if (!mApp->IsAdventureMode())
    {
        if (mApp->HasBeatenChallenge(mApp->mGameMode))
        {
            aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
        }
        else if (mApp->TrophiesNeedForGoldSunflower() == 1)
        {
            aCoinType = CoinType::COIN_AWARD_GOLD_SUNFLOWER;
            ReportAchievement::GiveAchievement(mApp, AchievementId::NovelPeasPrize, false);
        }
        else
        {
            aCoinType = CoinType::COIN_TROPHY;
        }
    }
    else
    {
        aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
    }

    CoinMotion aCoinMotion = CoinMotion::COIN_MOTION_COIN;
    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        aCoinMotion = CoinMotion::COIN_MOTION_FROM_BOSS;
    }

    if (aCoinType != CoinType::COIN_NONE)
    {
        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
        mBoard->AddCoin(aCenterX, aCenterY, aCoinType, aCoinMotion);
    }

    
    if (mApp->IsAdventureMode() && mApp->mPlayerInfo->GetLevel() % 5 != 0) 
    {
        if (mBoard->StageIsDayWithPool() && !mBoard->mPeaShooterUsed) {
            ReportAchievement::GiveAchievement(mApp, AchievementId::DontPea, true);
        }
        if (mBoard->StageHasRoof() && !mBoard->HasConveyorBeltSeedBank() && !mBoard->mCatapultPlantsUsed) 
        {
            ReportAchievement::GiveAchievement(mApp, AchievementId::Grounded, true);
        }
        if (mBoard->StageIsNight() && !mBoard->mMushroomsUsed) 
        {
            ReportAchievement::GiveAchievement(mApp, AchievementId::NoFungusAmongUs, true);
        }
        if (mBoard->StageIsDayWithoutPool() && mBoard->mMushroomAndCoffeeBeansOnly)
        {
            ReportAchievement::GiveAchievement(mApp, AchievementId::GoodMorning, true);
        }
#ifdef _HAS_UNUSED_ACHIEVEMENTS
        if (mBoard->mSpawnedDiggerZombie && !mBoard->mDiggerHasReachLeftSide) 
        {
            ReportAchievement::GiveAchievement(mApp, AchievementId::FaceToFace, true);
        }
        if (!mBoard->mHadPlantedNuts && mBoard->mLevel > 3) 
        {
            ReportAchievement::GiveAchievement(mApp, AchievementId::MayNotContainNuts, true);
        }
#endif
    }
    else {
        int aNumTrophies = mApp->GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
        if (aNumTrophies == 20) 
        {
            ReportAchievement::GiveAchievement(mApp, AchievementId::BeyondTheGrave, true);
        }
    }

    mDroppedLoot = true;
    return true;
}

//0x530170
void Zombie::DropLoot()
{
    if (!IsOnBoard())
        return;

    AlmanacPlayerDefeatedZombie(mZombieType);
    if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        mBoard->mKilledYeti = true;
    }

    TrySpawnLevelAward();

    if (mDroppedLoot || mBoard->HasLevelAwardDropped() || !mBoard->CanDropLoot() || mZombieType == ZombieType::ZOMBIE_YETI && mMindControlled)
        return;

    mDroppedLoot = true;
    int aZombieValue = GetZombieDefinition(mZombieType).mZombieValue;
    if (mApp->IsLittleTroubleLevel() && Rand(4) != 0)
    {
        return;
    }
    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || mApp->IsIZombieLevel())
    {
        return;
    }

    Rect aZombieRect = GetZombieRect();
    int aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
    int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 4;
    if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
        mBoard->AddCoin(aCenterX - 20, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 30, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 40, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 50, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
    }
    else
    {
        mBoard->DropLootPiece(aCenterX, aCenterY, aZombieValue);
    }
}

//0x5302F0
void Zombie::DieWithLoot()
{
    DieNoLoot();
    DropLoot();
}

// 压扁快照所有权登记表: MakeSquishedZombieFrame 生成的图必须经由此表释放.
// 这样即使僵尸对象被异常回收/复用导致 mSquishedImage 变成野指针, 也不会执行非法 delete.
static std::set<MemoryImage*> gSquishedImages;

void Zombie::RegisterSquishedImage(MemoryImage* theImage)
{
	if (theImage != nullptr)
		gSquishedImages.insert(theImage);
}

void Zombie::ReleaseSquishedImage(MemoryImage*& theImage)
{
	if (theImage == nullptr)
		return;

	if (gSquishedImages.erase(theImage) != 0)
		delete theImage;
	theImage = nullptr;
}

// 倭瓜击杀的动画表现(不改动伤害结算): 取消倒下死亡动画, 改为压扁图案停留后消失
void Zombie::Squish(){
	if (mDead || mSquished)
		return;

	// 泳池黑夜: 水路(泳池行)里的僵尸被砸扁/砸死时不显示压扁尸体, 改为"砸进水里":
	// 播放水花与落水音, 尸体不再绘制, 短暂停留后从水里消失.
	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_POOL_NIGHT && mBoard != nullptr &&
		mRow >= 0 && mRow < MAX_GRID_SIZE_Y && mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
	{
		PoolSplash(false);
		StopEating();
		StopZombieSound();

		mSquished = true;
		mSquishedCountdown = 30;
		ReleaseSquishedImage(mSquishedImage);
		mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
		return;
	}

	mSquished = true;
	mSquishedCountdown = 500;
	// 尸体默认渲染在植物层之下(墓碑层); 但尸体水平跨约两格, 任何一格是地刺/地刺王时,
	// 它们会盖住尸体, 此时抬到僵尸层最底(仍在行走僵尸之前), 保证压扁图案可见
	RenderLayer aCorpseLayer = RenderLayer::RENDER_LAYER_GRAVE_STONE;
	int aCorpseLayerOffset = 8;
	int aGridX = mBoard->PixelToGridXKeepOnBoard(mPosX, mPosY);
	for (int aCol = aGridX - 1; aCol <= aGridX + 2; aCol++)
	{
		PlantsOnLawn aPlantsOnLawn;
		mBoard->GetPlantsOnLawn(aCol, mRow, &aPlantsOnLawn);
		if (aPlantsOnLawn.mNormalPlant != nullptr &&
			(aPlantsOnLawn.mNormalPlant->mSeedType == SeedType::SEED_SPIKEWEED || aPlantsOnLawn.mNormalPlant->mSeedType == SeedType::SEED_SPIKEROCK))
		{
			aCorpseLayer = RenderLayer::RENDER_LAYER_ZOMBIE;
			aCorpseLayerOffset = 0;
			break;
		}
	}
	mRenderOrder = Board::MakeRenderOrder(aCorpseLayer, mRow, aCorpseLayerOffset);
	StopEating();
	StopZombieSound();
	if (!mNoSquishSound)
		mApp->PlayFoley(FoleyType::FOLEY_THUMP);

	// 捕获实时姿态快照(含当前防具/朝向/体型)作为压扁图案, 再冻结阶段
	ReleaseSquishedImage(mSquishedImage);
	if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
	{
		mSquishedImage = mApp->mReanimatorCache->MakeSquishedZombieFrame(this);
		RegisterSquishedImage(mSquishedImage);
	}
	mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
}

//0x530310
void Zombie::BobsledDie()
{
    if (!IsBobsledTeamWithSled() || !IsOnBoard())
        return;

    Zombie* aLeaderZombie;
    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
    {
        aLeaderZombie = this;
    }
    else
    {
        aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
    }

    if (!aLeaderZombie->mDead)
    {
        aLeaderZombie->DieNoLoot();
    }
    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {
        Zombie* aZombie = mBoard->ZombieGet(aLeaderZombie->mFollowerZombieID[i]);
        if (!aZombie->mDead)
        {
            aZombie->DieNoLoot();
        }
    }
}

//0x5303A0
void Zombie::BobsledBurn()
{
    if (!IsBobsledTeamWithSled())
        return;

    Zombie* aLeaderZombie;
    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
    {
        aLeaderZombie = this;
    }
    else
    {
        aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
    }

    aLeaderZombie->ApplyBurn();
    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {
        mBoard->ZombieGet(aLeaderZombie->mFollowerZombieID[i])->DieNoLoot();
    }
}

//0x530410
void Zombie::BungeeDropPlant()
{
    if (mPhaseCounter > 0) 
    {
        mTargetPlantID = PlantID::PLANTID_NULL;
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING)
    {
        Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(mTargetPlantID);
        if (aPlant)
        {
            if (aPlant->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
            {
                aPlant->mOnBungeeState = PlantOnBungeeState::NOT_ON_BUNGEE;
            }
            else if (aPlant->mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE)
            {
                aPlant->Die();
            }

            mTargetPlantID = PlantID::PLANTID_NULL;
        }
    }
}

//0x530480
void Zombie::BungeeDie()
{
    BungeeDropPlant();
    BungeeReleaseCharmedTarget();

    if (mBoard)  // 原版没有这个判断，因为 mBoard 为空时 DataArrayTryToGet() 不会实际用到 mBoard，此处为了确保安全就加上了这个判断
    {
        Plant* aPlant = mBoard->mPlants.DataArrayTryToGet((unsigned int)mTargetPlantID);
        if (aPlant)
        {
            mBoard->mPlantsEaten++;
            aPlant->Die();
        }
    }

    Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
    if (aZombie && !aZombie->mDead)
    {
        aZombie->DieNoLoot();
    }
}

//0x530510
void Zombie::DieNoLoot()
{
    if (IsOnBoard() && !mApp->GetDialog(DIALOG_ALMANAC) && mApp->ChallengeHasScores(mApp->mGameMode) && (mApp->IsScaryPotterLevel() || mApp->IsSurvivalMode() || mApp->IsLastStandEndless(mApp->mGameMode))) {
        int points = ((mBodyMaxHealth + mHelmMaxHealth + mShieldMaxHealth + mFlyingMaxHealth - mBodyMaxHealth / 3) / 20 + 1) * 10;
        if (mHasObject && (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)) {
            points += 100;
        }
        mBoard->mChallenge->mChallengePoints += points;
    }

    StopZombieSound();
    AttachmentDie(mAttachmentID);
    mApp->RemoveReanimation(mBodyReanimID);
    mApp->RemoveReanimation(mMoweredReanimID);
    mApp->RemoveReanimation(mSpecialHeadReanimID);

    mDead = true;
    TrySpawnLevelAward();
    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        BobsledDie();
    }
    if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        BungeeDie();
    }
    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        BossDie();
    }

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (!IsOnBoard() && mZombieType == ZombieType::ZOMBIE_DOG_WALKER) 
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
        if (aZombie) aZombie->DieNoLoot();
    }
#endif

#ifdef _DS_MINIGAMES
    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HEAT_WAVE)
    {
        int shooters = 0;
        int nuts = 0;
        int pads = 0;
        if (IsOnBoard())
        {
            shooters = 4 - min(mBoard->CountPlantByType(SeedType::SEED_PEASHOOTER), 4);
            nuts = 2 - min(mBoard->CountPlantByType(SeedType::SEED_WALLNUT), 2);
            pads = 4 - min(mBoard->CountPlantByType(SeedType::SEED_LILYPAD), 4);

            Coin* aCoin = nullptr;
            while (mBoard->IterateCoins(aCoin)) {
                if (aCoin->mType != CoinType::COIN_USABLE_SEED_PACKET) continue;

                if (aCoin->mUsableSeedType == SeedType::SEED_PEASHOOTER) shooters--;
                if (aCoin->mUsableSeedType == SeedType::SEED_WALLNUT) nuts--;
                if (aCoin->mUsableSeedType == SeedType::SEED_LILYPAD) pads--;
            }
        }
        Rect aZombieRect = GetZombieRect();
        int aCenterX = aZombieRect.mX + 20;
        int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 4;

        int s = shooters;
        while (s-- > 0) {
            Coin* aCoin = mBoard->AddCoin(aCenterX - 10 - s * 10, aCenterY, CoinType::COIN_USABLE_SEED_PACKET, CoinMotion::COIN_MOTION_FROM_PLANT);
            aCoin->mUsableSeedType = SeedType::SEED_PEASHOOTER;
        }
        int n = nuts;
        while (n-- > 0) {
            Coin* aCoin = mBoard->AddCoin(aCenterX - 10 - n * 10 - shooters * 10, aCenterY, CoinType::COIN_USABLE_SEED_PACKET, CoinMotion::COIN_MOTION_FROM_PLANT);
            aCoin->mUsableSeedType = SeedType::SEED_WALLNUT;
        }
        int p = pads;
        while (p-- > 0) {
            Coin* aCoin = mBoard->AddCoin(aCenterX - 10 - p * 10 - shooters * 10 - nuts * 10, aCenterY, CoinType::COIN_USABLE_SEED_PACKET, CoinMotion::COIN_MOTION_FROM_PLANT);
            aCoin->mUsableSeedType = SeedType::SEED_LILYPAD;
        }
    }
#endif
}

//0x530640
void Zombie::PlayZombieAppearSound()
{
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_APPEARS);
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        mApp->PlayFoley(FoleyType::FOLEY_BALLOONINFLATE);
    }
    else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);
    }
}

//0x530770
void Zombie::StartZombieSound()
{
    if (mPlayingSong)
        return;

    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING && mHasHead)
    {
        mApp->PlayFoley(FoleyType::FOLEY_JACKINTHEBOX);
        mPlayingSong = true;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        mApp->PlayFoley(FoleyType::FOLEY_DIGGER);
        mPlayingSong = true;
    }
}

//0x530850
void Zombie::StopZombieSound()
{
    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        bool aStopSound = false;

        if (mBoard)
        {
            Zombie* aZombie = nullptr;
            while (mBoard->IterateZombies(aZombie))
            {
                if (aZombie->mHasHead && !aZombie->IsDeadOrDying() && aZombie->IsOnBoard() && 
                    (aZombie->mZombieType == ZombieType::ZOMBIE_DANCER || aZombie->mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER))
                {
                    aStopSound = true;
                    break;
                }
            }
        }

        if (aStopSound)
        {
            mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DANCER);
        }
    }

    if (mPlayingSong)
    {
        mPlayingSong = false;

        if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
        {
            mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_JACKINTHEBOX);
        }
        else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DIGGER);
        }
    }
}

//0x530950
void Zombie::ApplyChill(bool theIsIceTrap)
{
    if (!CanBeChilled())
        return;

    if (mChilledCounter == 0)
    {
        mApp->PlayFoley(FoleyType::FOLEY_FROZEN);
        mJustGotShotCounter = 25;
        mHelmetJustGotShotCounter = 25;
        mShieldJustGotShotCounter = 25;
    }

    int aChillTime = 1000;
    if (theIsIceTrap)
    {
        aChillTime = 2000;
    }
    mChilledCounter = max(aChillTime, mChilledCounter);
    UpdateAnimSpeed();
}

//0x530A00
void Zombie::DropShield(unsigned int theDamageFlags)
{
    if (mShieldType == ShieldType::SHIELDTYPE_NONE)
        return;

    //ZombieDrawPosition aDrawPos;
    //GetDrawPos(aDrawPos);

    TodParticleSystem* aParticle = NULL;

    int aShieldDamageIndex = GetShieldDamageIndex();
    if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
    {
        DetachShield();
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
        {
            float aPosX, aPosY;
            GetTrackPosition("anim_screendoor", aPosX, aPosY);
            aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_DOOR);
            OverrideParticleColor(aParticle);
            OverrideParticleScale(aParticle);
            if (aShieldDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_SCREENDOOR1);
            }
            else if (aShieldDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_SCREENDOOR2);
            }
        }
    }
    else if (mShieldType == ShieldType::SHIELDTYPE_TRASHCAN)
    {
        DetachShield();
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
        {
            float aPosX, aPosY;
            GetTrackPosition("anim_screendoor", aPosX, aPosY);
            aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_DOOR);
            OverrideParticleColor(aParticle);
            OverrideParticleScale(aParticle);
            if (aShieldDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_TRASHCAN1);
            }
            else if (aShieldDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_TRASHCAN2);
            }
            else
            {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_TRASHCAN3);
            }
        }
    }
    else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
    {
        StopEating();
        if (mYuckyFace)
        {
            ShowYuckyFace(false);
            mYuckyFace = false;
            mYuckyFaceCounter = 0;
        }

        if (!IsDeadOrDying())
        {
            if (mHasHead)
            {
                mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MADDENING;
                PlayZombieReanim("anim_gasp", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 8.0f);
            }
            DetachShield();
        }

        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
        {
            float aPosX, aPosY;
            GetTrackPosition("Zombie_paper_paper", aPosX, aPosY);
            aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER);
            OverrideParticleColor(aParticle);
            OverrideParticleScale(aParticle);
            if (aShieldDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_PAPER_PAPER1);
            }
            else if (aShieldDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_PAPER_PAPER2);
            }
        }

        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY) && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD))
        {
            if (!IsDeadOrDying() && mHasHead)
            {
                mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RIP);
                AddAttachedReanim(-11, 0, ReanimationType::REANIM_ZOMBIE_SURPRISE);
            }
        }
    }
    else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
    {
        DetachShield();
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
        {
            float aPosX = mPosX + 31.0f;
            float aPosY = mPosY + 80.0f;
            aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_LADDER);
            OverrideParticleColor(aParticle);
            OverrideParticleScale(aParticle);
            if (aShieldDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_LADDER_1);
            }
            else if (aShieldDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE1);
            }
        }
    }

    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        if (aParticle)
        {
            Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
            if (aBodyReanim)
            {
                bool aExtraAdditiveDraw = false;
                Color aExtraAdditiveColor = Color::White;
                if (mMindControlled)
                {
                    aExtraAdditiveColor = ZOMBIE_MINDCONTROLLED_COLOR;
                    aExtraAdditiveDraw = true;
                }
                if (mChilledCounter > 0 || mIceTrapCounter > 0)
                {
                    aExtraAdditiveColor = Color(75, 75, 255);
                    aExtraAdditiveDraw = true;
                }

                aParticle->OverrideExtraAdditiveDraw(nullptr, aExtraAdditiveDraw);
                aParticle->OverrideExtraAdditiveColor(nullptr, aExtraAdditiveColor);
            }

            for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
            {
                TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
                aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
            }
        }
    }

    mShieldType = ShieldType::SHIELDTYPE_NONE;
}

//0x530BC0
int Zombie::TakeShieldDamage(int theDamage, unsigned int theDamageFlags)
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        mShieldJustGotShotCounter = 25;
        if (mJustGotShotCounter < 0)
        {
            mJustGotShotCounter = 0;
        }
    }

    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH) && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY))
    {
        mShieldRecoilCounter = 12;
        if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_TRASHCAN || mShieldType == ShieldType::SHIELDTYPE_LADDER)
        {
            mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
        }
    }

    int aDamageIndexBeforeDamage = GetShieldDamageIndex();
    int aDamageActual = min(mShieldHealth, theDamage);
    int aDamageRemaining = theDamage - aDamageActual;
    mShieldHealth -= aDamageActual;
    if (mShieldHealth == 0)
    {
        DropShield(theDamageFlags);
        return aDamageRemaining;
    }

    int aDamageIndexAfterDamage = GetShieldDamageIndex();
    if (aDamageIndexAfterDamage != aDamageIndexBeforeDamage)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 1)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR2);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 2)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR3);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_TRASHCAN && aDamageIndexAfterDamage == 1)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_TRASHCAN2);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_TRASHCAN && aDamageIndexAfterDamage == 2)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_TRASHCAN3);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 1)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER2);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 2)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER3);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 1)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE1);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 2)
        {
            if (aBodyReanim != nullptr)
                aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE2);
        }
    }

    return aDamageRemaining;
}

//0x530E30
void Zombie::DropHelm(unsigned int theDamageFlags)
{
    if (mHelmType == HelmType::HELMTYPE_NONE)
        return;

    // 植物投手和保护伞僵尸的路障只是隐形护甲，用于血量显示和扣血顺序，
    // 破甲时不能真的飞出一个路障贴图, 也不再恢复僵尸头发, 保持只有植物头.
    if (mZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD || mZombieType == ZombieType::ZOMBIE_MELONPULT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_CABBAGEPULT_HEAD || mZombieType == ZombieType::ZOMBIE_KERNELPULT_HEAD)
    {
        ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
        mHelmType = HelmType::HELMTYPE_NONE;
        return;
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 14.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 18.0f;

    int aHelmetDamageIndex = GetHelmDamageIndex();
    ParticleEffect aEffect = ParticleEffect::PARTICLE_NONE;
    if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE)
    {
        GetTrackPosition("anim_cone", aPosX, aPosY);
        ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_TRAFFIC_CONE;
    }
    else if (mHelmType == HelmType::HELMTYPE_BUCKET)
    {
        GetTrackPosition("anim_bucket", aPosX, aPosY);
        ReanimShowPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_PAIL;
    }
    else if (mHelmType == HelmType::HELMTYPE_FOOTBALL || mHelmType == HelmType::HELMTYPE_BLACK_FOOTBALL)
    {
        GetTrackPosition("zombie_football_helmet", aPosX, aPosY);
        ReanimShowPrefix("zombie_football_helmet", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_HELMET;
    }
    else if (mHelmType == HelmType::HELMTYPE_DIGGER)
    {
        GetTrackPosition("Zombie_digger_hardhat", aPosX, aPosY);
        ReanimShowTrack("Zombie_digger_hardhat", RENDER_GROUP_HIDDEN);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEADLIGHT;
    }
    else if (mHelmType == HelmType::HELMTYPE_BOBSLED && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        BobsledCrash();
    }

    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY) && aEffect != ParticleEffect::PARTICLE_NONE)
    {
        TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, aEffect);
        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);

        if (aParticle)
        {
            Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
            if (aBodyReanim)
            {
                bool aExtraAdditiveDraw = false;
                Color aExtraAdditiveColor = Color::White;
                if (mMindControlled)
                {
                    aExtraAdditiveColor = ZOMBIE_MINDCONTROLLED_COLOR;
                    aExtraAdditiveDraw = true;
                }
                if (mChilledCounter > 0 || mIceTrapCounter > 0)
                {
                    aExtraAdditiveColor = Color(75, 75, 255);
                    aExtraAdditiveDraw = true;
                }

                aParticle->OverrideExtraAdditiveDraw(nullptr, aExtraAdditiveDraw);
                aParticle->OverrideExtraAdditiveColor(nullptr, aExtraAdditiveColor);
            }

            for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
            {
                TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
                aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
            }
        }

        if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE)
        {
            if (aHelmetDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_CONE1);
            }
            else if (aHelmetDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_CONE2);
            }
        }
        else if (mHelmType == HelmType::HELMTYPE_BUCKET)
        {
            if (aHelmetDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BUCKET1);
            }
            else if (aHelmetDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BUCKET2);
            }
        }
        else if (mHelmType == HelmType::HELMTYPE_FOOTBALL)
        {
            if (aHelmetDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET);
            }
            else if (aHelmetDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2);
            }
        }
        else if (mHelmType == HelmType::HELMTYPE_DIGGER)
        {
            if (aHelmetDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT);
            }
            else if (aHelmetDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT2);
            }
        }
        else if (mHelmType == HelmType::HELMTYPE_BLACK_FOOTBALL)
        {
            if (aHelmetDamageIndex == 0) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BLACK_FOOTBALL_HELMET);
            }
            else if (aHelmetDamageIndex == 1) {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BLACK_FOOTBALL_HELMET2);
            }
            else {
                aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BLACK_FOOTBALL_HELMET3);
            }
        }
    }

    mHelmType = HelmType::HELMTYPE_NONE;
}

//0x530FE0
int Zombie::TakeHelmDamage(int theDamage, unsigned int theDamageFlags)
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        if (mHelmType != HelmType::HELMTYPE_WALLNUT && mHelmType != HelmType::HELMTYPE_TALLNUT)
        {
            mHelmetJustGotShotCounter = 25;

            bool isLobbed = TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_LOBBED);

            if (isLobbed && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH) && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY))
            {
                mHelmetRecoilCounter = 12;
            }

            if (isLobbed && mJustGotShotCounter < 0)
            {
                mJustGotShotCounter = 0;
            }
            else
            {
                mJustGotShotCounter = 25;
            }
        }
        else 
        {
            mJustGotShotCounter = 25;
        }
    }

    int aDamageIndexBeforeDamage = GetHelmDamageIndex();
    int aDamageActual = min(mHelmHealth, theDamage);
    int aDamageRemaining = theDamage - aDamageActual;
    mHelmHealth -= aDamageActual;
    if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_FREEZE))
    {
        ApplyChill(false);
    }

    int aDamageIndexAfterDamage = GetHelmDamageIndex();
    if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 1 && aBodyReanim)
        {
            aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE2);
        }
        else if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 2 && aBodyReanim)
        {
            aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE3);
        }
        else if (mHelmType == HelmType::HELMTYPE_BUCKET && aDamageIndexAfterDamage == 1)
        {
            aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET2);
        }
        else if (mHelmType == HelmType::HELMTYPE_BUCKET && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET3);
        }
        else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT2);
        }
        else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT3);
        }
        else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2);
        }
        else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET3);
        }
        else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 1)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED1);
        }
        else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 2)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED2);
        }
        else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 1)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED1);
        }
        else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 2)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED2);
        }
        else if (mHelmType == HelmType::HELMTYPE_BLACK_FOOTBALL && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_BLACK_FOOTBALL_HELMET2);
        }
        else if (mHelmType == HelmType::HELMTYPE_BLACK_FOOTBALL && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_BLACK_FOOTBALL_HELMET3);
        }
    }

    if (mHelmHealth == 0)
    {
        DropHelm(theDamageFlags);
        return aDamageRemaining;
    }

    return aDamageRemaining;
}

int Zombie::TakeFlyingDamage(int theDamage, unsigned int theDamageFlags)
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        mJustGotShotCounter = 25;
    }

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (mZombiePhase == ZombiePhase::PHASE_PROPELLER_FLYING)
    {
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
        {
            mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
        }
    }
#endif

    int aDamageActual = min(mFlyingHealth, theDamage);
    int aDamageRemaining = theDamage - aDamageActual;
    mFlyingHealth -= aDamageActual;
    if (mFlyingHealth == 0)
    {
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        if (mZombiePhase == ZombiePhase::PHASE_PROPELLER_FLYING)
        {
            DropPropeller(theDamageFlags);
        }
#endif
        LandFlyer(theDamageFlags);
    }

    return aDamageRemaining;
}

//0x5312D0
void Zombie::TakeBodyDamage(int theDamage, unsigned int theDamageFlags)
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        mJustGotShotCounter = 25;
    }

    if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_FREEZE))
    {
        ApplyChill(false);
    }

    int aBodyHealthOrigin = mBodyHealth;
    int aDamageIndexBeforeDamage = GetBodyDamageIndex();
    mBodyHealth -= theDamage;
    int aDamageIndexAfterDamage = GetBodyDamageIndex();
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
        {
            mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
        }

        if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_SPIKE))
        {

            if (mZombiePhase != ZombiePhase::PHASE_ZAMBONI_FLAT)
            {
                aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
                aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
                ZamboniDeath(theDamageFlags);
            }
            else
            {
                aBodyReanim->SetImageOverride(StrFormat("Zombie_zamboni_wheel%d", Rand(2) + 1).c_str(), IMAGE_REANIM_ZOMBIE_ZAMBONI_WHEEL_FLAT);
                mVelX = 0.0f;
                mFlatTires = true;
                mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);

                if (Rand(4) == 0 && mPosX < 600.0f)
                {
                    PlayZombieReanim("anim_wheelie2", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 10.0f);
                    mZamboniFall = true;
                }
                else
                {
                    PlayZombieReanim("anim_wheelie1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
                }
            }
        }
        else if (mBodyHealth <= 0)
        {
            ZamboniDeath(theDamageFlags);
        }
        else if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE1);
                aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE1);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
                aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
                if (mZombiePhase != ZombiePhase::PHASE_ZAMBONI_FLAT)
                    AddAttachedParticle(27, 72, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            }
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_SPIKE) || mBodyHealth <= 0)
        {
            aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
            CatapultDeath(theDamageFlags);
        }
        else if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            }
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_2);
                aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_3);
                aBodyReanim->SetImageOverride("Zombie_gargantuar_outerleg_foot", IMAGE_REANIM_ZOMBIE_GARGANTUAR_FOOT2);
                aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
                if (mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
                {
                    aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2_REDEYE);
                }
                else
                {
                    aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2);
                }
            }
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
        {
            mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
        }

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_innerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE1);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_outerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE2);
                ApplyBossSmokeParticles(true);
            }
        }

        if (aBodyHealthOrigin >= mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION && mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
        {
            mApp->AddTodParticle(770.0f, 260.0f, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0), ParticleEffect::PARTICLE_BOSS_EXPLOSION);
            mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
            ApplyBossSmokeParticles(true);
        }

        if (mBodyHealth <= 0)
        {
            mBodyHealth = 1;
        }
    }
    else
    {
        UpdateDamageStates(theDamageFlags);
    }

    if (mBodyHealth <= 0)
    {
        mBodyHealth = 0;
        PlayDeathAnim(theDamageFlags);
        DropLoot();
    }
}

//0x5317C0
void Zombie::TakeDamage(int theDamage, unsigned int theDamageFlags)
{
	if (gPvzToolkitBridge.flags & TK_CHEAT_ZOMBIE_INVINCIBLE)
		return;
	if (gPvzToolkitBridge.flags & TK_CHEAT_ZOMBIE_WEAK)
		theDamage *= 3;

    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING && !TestBit(theDamageFlags, 18)  || IsDeadOrDying())
        return;

    int aDamageRemaining = theDamage;
    unsigned int aArmorDamageFlags = theDamageFlags;
    if (TestBit(theDamageFlags, DamageFlags::DAMAGE_NO_ARMOR_PARTICLES))
        aArmorDamageFlags |= 1U << DamageFlags::DAMAGE_DOESNT_LEAVE_BODY;

    if (IsFlying())
    {
        aDamageRemaining = TakeFlyingDamage(aDamageRemaining, theDamageFlags);
    }
    bool aCanFlatten = mZombieType != ZombieType::ZOMBIE_GARGANTUAR && mZombieType != ZombieType::ZOMBIE_REDEYE_GARGANTUAR &&
        mZombieType != ZombieType::ZOMBIE_ZAMBONI && mZombieType != ZombieType::ZOMBIE_CATAPULT && mZombieType != ZombieType::ZOMBIE_BOSS &&
        !IsBobsledTeamWithSled() && !IsFlying();
    if (aCanFlatten && TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_SQUISH_ON_HIT) && !mSquished && !IsDeadOrDying())
        Squish();
    if (aDamageRemaining > 0 && mShieldType != ShieldType::SHIELDTYPE_NONE && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD))
    {
        aDamageRemaining = TakeShieldDamage(aDamageRemaining, aArmorDamageFlags);
        if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY))
        {
            aDamageRemaining = theDamage;
        }
    }
    if (aDamageRemaining > 0 && mHelmType != HelmType::HELMTYPE_NONE)
    {
        aDamageRemaining = TakeHelmDamage(aDamageRemaining, aArmorDamageFlags);
    }
    if (aDamageRemaining > 0)
    {
        TakeBodyDamage(aDamageRemaining, theDamageFlags);
    }
}

//0x531880
float Zombie::GetPosYBasedOnRow(int theRow)
{
    if (!IsOnBoard())
        return 0.0f;

    if (IsOnHighGround())
    {
        if (mAltitude < HIGH_GROUND_HEIGHT)
        {
            mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
        }
        mOnHighGround = true;
    }

    float aPosY = mBoard->GetPosYBasedOnRow(mPosX + 40.0f, theRow) - 30.0f;
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        aPosY -= 30.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        aPosY -= 16.0f;
    }

    return aPosY;
}

//0x531930
Zombie::~Zombie()
{
    // 防御性检查: 僵尸对象若被异常回收复用, 字段内容可能是任意值;
    // 这里避免用非法僵尸类型去找音效, 并把压扁快照交给所有权登记表释放.
    if (mZombieType >= 0 && (int)mZombieType < (int)NUM_ZOMBIE_TYPES)
        StopZombieSound();
    AttachmentDie(mAttachmentID);
    ReleaseSquishedImage(mSquishedImage);
}

//0x531990
bool Zombie::CanBeChilled()
{
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || IsBobsledTeamWithSled())
        return false;

    if (IsDeadOrDying())
        return false;

    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
        return false;

    if (mMindControlled && !mApp->IsCustomIZombieLevel())
        return false;

    return
        mZombieType != ZombieType::ZOMBIE_BOSS ||
        mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT ||
        mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT ||
        mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT;
}

//0x531A10
bool Zombie::CanBeFrozen()
{
    if (!CanBeChilled())
        return false;

    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
        IsFlying() ||
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
        mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
        mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING ||
        mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
        mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING ||
        mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING ||
        mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING ||
        IsBouncingPogo() ||
        mYampolineCounter > 0)
        return false;
        
    return mZombieType != ZombieType::ZOMBIE_BUNGEE || mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM;
}

//0x531A80
bool Zombie::EffectedByDamage(unsigned int theDamageRangeFlags)
{
    if (mSquished)
    {
        return false;
    }

    if (!TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_DYING) && IsDeadOrDying())
    {
        return false;
    }

    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_ONLY_MINDCONTROLLED))
    {
        if (!mMindControlled)
        {
            return false;
        }
    }
    else if (mMindControlled)
    {
        return false;
    }

    if (mZombieType == ZombieType::ZOMBIE_BUNGEE && mZombiePhase != ZombiePhase::PHASE_BUNGEE_AT_BOTTOM && mZombiePhase != ZombiePhase::PHASE_BUNGEE_GRABBING)
    {
        return false;  // 蹦极僵尸只有在停留时才会受到攻击
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
    {
        return false;  // 被空投的过程中不会受到攻击
    }

    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_ENTER && aBodyReanim->mAnimTime < 0.5f)
        {
            return false;
        }
        if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_LEAVE && aBodyReanim->mAnimTime > 0.5f)
        {
            return false;
        }

        if (mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT && 
            mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT && 
            mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_SPIT)
        {
            return false;  // 僵王博士只有在低头状态下才会受到攻击
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED && GetBobsledPosition() > 0)
    {
        return false;  // 存在雪橇时，只有领头僵尸会受到攻击
    }

    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
        mYampolineCounter > 0)
    {
        return TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_OFF_GROUND);
    }

#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    if (mZombieType == ZombieType::ZOMBIE_DOG)
    {
        return TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_DOG);
    }
#endif

    if (mZombieType != ZombieType::ZOMBIE_BOBSLED && GetZombieRect().mX > WIDE_BOARD_WIDTH)
    {
        return false;  // 除雪橇僵尸小队外，场外的僵尸不会受到攻击
    }

    bool submerged = mZombieType == ZombieType::ZOMBIE_SNORKEL && mInPool && !mIsEating;
    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_SUBMERGED) && submerged)
    {
        return true;
    }

    bool underground = mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING;
    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_UNDERGROUND) && underground)
    {
        return true;
    }

    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_FLYING) && IsFlying())
    {
        return true;
    }

    return TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_GROUND) && !IsFlying() && !submerged && !underground;
}

void Zombie::SetRow(int theRow)
{
    TOD_ASSERT(theRow >= 0 && theRow <= MAX_GRID_SIZE_Y);

    mRow = theRow;
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, mRow, 4);
}

//0x531C90
void Zombie::RiseFromGrave(int theCol, int theRow)
{
    TOD_ASSERT(mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL);

    mPosX = mBoard->GridToPixelX(theCol, mRow) - 25;
    mPosY = GetPosYBasedOnRow(theRow);
    SetRow(theRow);
    mX = (int)mPosX;
    mY = (int)mPosY;
    mAltitude = CLIP_HEIGHT_OFF;
    mZombiePhase = ZombiePhase::PHASE_RISING_FROM_GRAVE;
    mPhaseCounter = 150;
    
    if (mBoard->StageHasPool())
    {
        mAltitude = -150.0f;
        mInPool = true;
        mPhaseCounter = 50;
        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;

        StartWalkAnim(0);
        ReanimIgnoreClipRect("Zombie_duckytube", false);
        ReanimIgnoreClipRect("Zombie_whitewater", false);
        ReanimIgnoreClipRect("Zombie_whitewater2", false);
        ReanimIgnoreClipRect("Zombie_outerarm_hand", false);
        ReanimIgnoreClipRect("Zombie_innerarm3", false);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        TodParticleSystem* aParticle = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);

        if (mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE && aParticle)
        {
            aBodyReanim->AttachParticleToTrack("anim_cone", aParticle, 37.0f, 20.0f);
        }
        else if (mZombieType == ZombieType::ZOMBIE_PAIL && aParticle)
        {
            aBodyReanim->AttachParticleToTrack("anim_bucket", aParticle, 37.0f, 20.0f);
        }
        else if (aParticle)
        {
            aBodyReanim->AttachParticleToTrack("anim_head1", aParticle, 30.0f, 20.0f);
        }

        TodParticleSystem* aParticle2 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
        if (aParticle2)
        {
            OverrideParticleColor(aParticle2);
            OverrideParticleScale(aParticle2);
            aBodyReanim->AttachParticleToTrack("Zombie_outerarm_upper", aParticle2, 5.0f, 5.0f);
        }

        TodParticleSystem* aParticle3 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
        if (aParticle3)
        {
            OverrideParticleColor(aParticle3);
            OverrideParticleScale(aParticle3);
            aBodyReanim->AttachParticleToTrack("Zombie_duckytube", aParticle3, 77.0f, 20.0f);
        }

        PoolSplash(false);
    }
    else
    {
        int aParticleX = mPosX + 60;
        int aParticleY = mPosY + 110;
        if (IsOnHighGround())
        {
            aParticleY -= HIGH_GROUND_HEIGHT;
        }

        int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
        if (mApp->IsWhackAZombieLevel())
        {
            mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
            mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_WHACK_A_ZOMBIE_RISE);
        }
        else
        {
            mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
            mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_RISE);
        }
    }
}

bool Zombie::IsZombotany(ZombieType theZombieType)
{
    return
        theZombieType == ZombieType::ZOMBIE_PEA_HEAD || 
        theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || 
        theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD || 
        theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD || 
        theZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
        theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD ||
        IsNewPlantZombieType(theZombieType);
}

//0x5320B0
bool Zombie::ZombieTypeCanGoInPool(ZombieType theZombieType)
{
    return 
        theZombieType == ZombieType::ZOMBIE_DUCKY_TUBE || 
        theZombieType == ZombieType::ZOMBIE_NORMAL || 
        theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || 
        theZombieType == ZombieType::ZOMBIE_PAIL || 
        theZombieType == ZombieType::ZOMBIE_FLAG || 
        theZombieType == ZombieType::ZOMBIE_SNORKEL || 
        theZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || 
        theZombieType == ZombieType::ZOMBIE_PEA_HEAD || 
        theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || 
        theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD || 
        theZombieType == ZombieType::ZOMBIE_GATLING_HEAD || 
        theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
        theZombieType == ZombieType::ZOMBIE_BALLOON 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || theZombieType == ZombieType::ZOMBIE_PROPELLER
#endif
        ;
}

bool Zombie::ZombieTypeCanGoOnHighGround(ZombieType theZombieType)
{
    return theZombieType != ZombieType::ZOMBIE_ZAMBONI && theZombieType != ZombieType::ZOMBIE_BOBSLED;
}

//0x5320B0
Rect Zombie::GetZombieRect()
{
    Rect aZombieRect = mZombieRect;
    if (IsWalkingBackwards())
    {
        aZombieRect.mX = mWidth - aZombieRect.mX - aZombieRect.mWidth;
    }

    /*if (mZombieType == ZombieType::ZOMBIE_BOBSLED && mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
    {
        aZombieRect.mY -= 30;
    }*/

    if (mZombiePhase == ZombiePhase::PHASE_ZAMBONI_FLAT && mZamboniFall)
    {
        aZombieRect.mX += 80;
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    aZombieRect.Offset(mX, mY + aDrawPos.mBodyY);
    if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        aZombieRect.mHeight -= aDrawPos.mClipHeight;
    }

    return aZombieRect;
}

//0x532140
Rect Zombie::GetZombieAttackRect()
{
    Rect aAttackRect = mZombieAttackRect;
    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
    {
        aAttackRect = Rect(-40, 0, 100, 115);
    }

    if (IsWalkingBackwards())
    {
        aAttackRect.mX = mWidth - aAttackRect.mX - aAttackRect.mWidth;
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    aAttackRect.Offset(mX, mY + aDrawPos.mBodyY);
    if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        aAttackRect.mHeight -= aDrawPos.mClipHeight;
    }

    return aAttackRect;
}

//0x5321F0
TodParticleSystem* Zombie::AddAttachedParticle(int thePosX, int thePosY, ParticleEffect theEffect)
{
    if (mDead)
        return nullptr;

    if (IsFullOfAttachments(mAttachmentID))
        return nullptr;

    TodParticleSystem* aParticle = mApp->AddTodParticle(mX + thePosX, mY + thePosY, 0, theEffect);
    if (aParticle)
    {
        AttachParticle(mAttachmentID, aParticle, thePosX, thePosY);
    }

    return aParticle;
}

//0x5322C0
Reanimation* Zombie::AddAttachedReanim(int thePosX, int thePosY, ReanimationType theReanimType)
{
    if (mDead)
        return nullptr;

    Reanimation* aReanim = mApp->AddReanimation(mX + thePosX, mY + thePosY, 0, theReanimType);
    if (aReanim)
    {
        AttachReanim(mAttachmentID, aReanim, thePosX, thePosY);
    }

    return aReanim;
}

//0x532350
void Zombie::RemoveIceTrap()
{
    mIceTrapCounter = 0;
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(true);
    }

    UpdateAnimSpeed();
    StartZombieSound();
}

//0x5323C0
void Zombie::HitIceTrap()
{
    bool cold = false;
    if (mChilledCounter > 0 || mIceTrapCounter != 0)
    {
        cold = true;
    }

    ApplyChill(true);
    if (!CanBeFrozen())
        return;
    BungeeReleaseCharmedTarget();
    
    if (mInPool)
    {
        mIceTrapCounter = 300;
    }
    else if (cold)
    {
        mIceTrapCounter = RandRangeInt(300, 400);
    }
    else
    {
        mIceTrapCounter = RandRangeInt(400, 600);
    }

    StopZombieSound();
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(false);
    }
    if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT)
    {
        mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
    }

    TakeDamage(20, 1U);
    UpdateAnimSpeed();
}

//0x5324B0
bool Zombie::IsTangleKelpTarget()
{
    if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
        return true;

    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mSeedType == SeedType::SEED_TANGLEKELP && aPlant->mTargetZombieID == mBoard->ZombieGetID(this))
        {
            return true;
        }
    }

    return false;
}

bool Zombie::IsSquashTarget(Plant* theExcept)
{
    ZombieID anId = mBoard->ZombieGetID(this);

    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant != theExcept && aPlant->mSeedType == SeedType::SEED_SQUASH && aPlant->mTargetZombieID == anId)
        {
            return true;
        }
    }

    return false;
}

bool Zombie::IsFireResistant()
{
    return 
        mZombieType == ZombieType::ZOMBIE_CATAPULT || 
        mZombieType == ZombieType::ZOMBIE_ZAMBONI || 
        mShieldType == ShieldType::SHIELDTYPE_DOOR || 
        mShieldType == ShieldType::SHIELDTYPE_LADDER ||
        mShieldType == ShieldType::SHIELDTYPE_TRASHCAN;
}

//0x532510
void Zombie::BalloonPropellerHatSpin(bool theSpinning)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    ReanimatorTrackInstance* aHatTrackInstance = aBodyReanim->GetTrackInstanceByName("hat");
    Reanimation* aPropellerReanim = FindReanimAttachment(aHatTrackInstance->mAttachmentID);
    if (aPropellerReanim)
    {
        if (theSpinning)
        {
            aPropellerReanim->mAnimRate = aPropellerReanim->mDefinition->mFPS;
        }
        else
        {
            aPropellerReanim->mAnimRate = 0.0f;
        }
    }
}

//0x532570
void Zombie::RemoveButter()
{
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(true);
    }

    if (Zombie::IsZombotany(mZombieType))
    {
        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aHeadReanim)
        {
            if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD && aHeadReanim->IsAnimPlaying("anim_shooting"))
            {
                aHeadReanim->mAnimRate = 35.0f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_GATLING_HEAD && aHeadReanim->IsAnimPlaying("anim_shooting"))
            {
                aHeadReanim->mAnimRate = 38.0f;
            }
            else
            {
                aHeadReanim->mAnimRate = 15.0f;
            }
        }
    }

    mButterFilterEffect = FilterEffect::FILTER_EFFECT_NONE;

    UpdateAnimSpeed();
    StartZombieSound();
}

//0x5326D0
void Zombie::ApplyButter()
{
    if (!mHasHead || !CanBeFrozen())
        return;

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_BOSS || IsTangleKelpTarget() || IsBobsledTeamWithSled() || IsFlying())
        return;

    BungeeReleaseCharmedTarget();
    mButteredCounter = 400;
    Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
    if (aZombie && aZombie->mZombieType != ZombieType::ZOMBIE_DANCER && aZombie->mZombieType != ZombieType::ZOMBIE_BACKUP_DANCER 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        && aZombie->mZombieType != ZombieType::ZOMBIE_DOG_WALKER && aZombie->mZombieType != ZombieType::ZOMBIE_DOG
#endif
        )
    {
        aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
        mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    }

    if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        mAltitude = 0.0f;
        if (mOnHighGround)
        {
            mAltitude += HIGH_GROUND_HEIGHT;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(false);
    }
    else if (Zombie::IsZombotany(mZombieType))
    {
        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aHeadReanim)
        {
            aHeadReanim->mAnimRate = 0.0f;
        }
    }

    UpdateAnimSpeed();
    StopZombieSound();
}

//0x5327E0
void Zombie::MowDown()
{
    if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED || mZombieType == ZombieType::ZOMBIE_BOSS)
        return;

    if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        DieWithLoot();
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        DieWithLoot();
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || 
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || 
        mZombieType == ZombieType::ZOMBIE_GARGANTUAR || 
        mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR || 
        mZombieType == ZombieType::ZOMBIE_BUNGEE || 
        mZombieType == ZombieType::ZOMBIE_DIGGER || 
        mZombieType == ZombieType::ZOMBIE_IMP || 
        mZombieType == ZombieType::ZOMBIE_YETI || 
        mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || 
        IsBobsledTeamWithSled() || 
        IsFlying() || 
        mInPool ||
        mYampolineCounter > 0
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || mZombieType == ZombieType::ZOMBIE_DOG
#endif
        )
    {
        Reanimation* aPuffReanim = mApp->AddReanimation(mPosX - 73.0f, mPosY - 56.0f, mRenderOrder + 2, ReanimationType::REANIM_PUFF);
        aPuffReanim->SetFramesForLayer("anim_puff");
        mApp->AddTodParticle(mPosX + 110.0f, mPosY + 0.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MOWER_CLOUD);

        if (mBoard->mPlantRow[mRow] != PlantRowType::PLANTROW_POOL)
        {
            DropHead(0U);
            DropArm(0U);
            DropHelm(0U);
            DropShield(0U);

            if (mZombieType == ZombieType::ZOMBIE_DIGGER)
            {
                DropDiggerAxe();
            }
        }

        DieWithLoot();
        return;
    }

    if (mIceTrapCounter > 0)
    {
        RemoveIceTrap();
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
    }

    DropShield(0U);
    DropHelm(0U);
    DropFlag();

    if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        PogoBreak(0U);
    }

    Reanimation* aMoweredReanim = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder, ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE);
    aMoweredReanim->mAnimRate = 8.0f;
    aMoweredReanim->mIsAttachment = false;
    aMoweredReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    mMoweredReanimID = mApp->ReanimationGetID(aMoweredReanim);
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_MOWERED;
    DropLoot();
}

//0x532B40
void Zombie::RemoveColdEffects()
{
    if (mIceTrapCounter > 0)
    {
        RemoveIceTrap();
    }

    if (mChilledCounter > 0)
    {
        mChilledCounter = 0;
        UpdateAnimSpeed();
    }
}

//0x532B70
void Zombie::ApplyBurn()
{
    if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
        return;

    BungeeReleaseCharmedTarget();
    int currentHealth = mBodyHealth + mHelmHealth + mShieldHealth + mFlyingHealth;

    if (currentHealth >= 1800 && mZombieType != ZombieType::ZOMBIE_TALLNUT_HEAD || mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        TakeDamage(1800, 18U);
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD && !mHasHead)
    {
        mApp->RemoveReanimation(mSpecialHeadReanimID);
        mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    if (mIceTrapCounter > 0)
    {
        RemoveIceTrap();
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
    }

    AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);
    BungeeDropPlant();

    DropHelm(0U);
    DropShield(0U);

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || 
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED || 
        mInPool || 
        mYampolineCounter > 0)
    {
        DieWithLoot();
        /*TakeFlyingDamage(mFlyingHealth, 0U);
        TakeShieldDamage(mShieldHealth, 0U);
        TakeHelmDamage(mHelmHealth, 0U);
        TakeBodyDamage(mBodyHealth, 0U);*/
    }
    else if (mZombieType == ZOMBIE_BUNGEE || mZombieType == ZOMBIE_YETI || Zombie::IsZombotany(mZombieType) || IsBobsledTeamWithSled() || IsFlying() || !mHasHead 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || mZombieType == ZombieType::ZOMBIE_DOG
#endif
        )
    {
        SetAnimRate(0.0f);
        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aHeadReanim)
        {
            aHeadReanim->mAnimRate = 0.0f;
        }

        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_BURNED;
        mPhaseCounter = 300;
        mJustGotShotCounter = 0;
        DropLoot();

        if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            BalloonPropellerHatSpin(false);
        }
    }
    else
    {
        ReanimationType aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED;
        float aCharredPosX = mPosX + 22.0f;
        float aCharredPosY = mPosY - 10.0f;
        if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            aCharredPosY += 31.0f;
        }
        if (mZombieType == ZombieType::ZOMBIE_IMP)
        {
            aCharredPosX -= 6.0f;
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_IMP;
        }
        if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            if (IsWalkingBackwards())
            {
                aCharredPosX += 14.0f;
            }
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER;
        }
        if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
        {
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI;
            aCharredPosX += 61.0f;
            aCharredPosY -= 16.0f;
        }
        if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
        {
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT;
            aCharredPosX -= 36.0f;
            aCharredPosY -= 20.0f;
        }
        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR;
            aCharredPosX -= 15.0f;
            aCharredPosY -= 10.0f;
        }
        if (mZombieType == ZombieType::ZOMBIE_POGO)
        {
            aCharredPosY += mAltitude;
        }

        if (mOnHighGround)
        {
            aCharredPosY -= HIGH_GROUND_HEIGHT;
        }

        Reanimation* aCharredReanim = mApp->AddReanimation(aCharredPosX, aCharredPosY, mRenderOrder, aReanimType);
        aCharredReanim->mAnimRate *= RandRangeFloat(0.9f, 1.1f);
        if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE)
        {
            aCharredReanim->SetFramesForLayer("anim_crumble_noaxe");
        }
        else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            aCharredReanim->SetFramesForLayer("anim_crumble");
        }
        else if ((mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) && !mHasObject)
        {
            aCharredReanim->SetImageOverride("impblink", IMAGE_BLANK);
            aCharredReanim->SetImageOverride("imphead", IMAGE_BLANK);
        }

        float aScaleZombie = mScaleZombie;

        if (mScaleZombie != 1.0f)
        {
            aCharredReanim->mOverlayMatrix.m00 = aScaleZombie;
            aCharredReanim->mOverlayMatrix.m11 = aScaleZombie;
            aCharredReanim->mOverlayMatrix.m02 += 20.0f - aScaleZombie * 20.0f;
            aCharredReanim->mOverlayMatrix.m12 += 120.0f - aScaleZombie * 120.0f;
            aCharredReanim->OverrideScale(aScaleZombie, aScaleZombie);
        }

        if (IsWalkingBackwards())
        {
            aCharredReanim->OverrideScale(-aScaleZombie, aScaleZombie);
            aCharredReanim->mOverlayMatrix.m02 += 60.0f * aScaleZombie;
        }


        if (mZombieType == ZombieType::ZOMBIE_POGO)
        {
            PogoBreak(0U);
        }

        if (!mInPool)
            DropAllParticles();
        
        DieWithLoot();
    }

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        BobsledBurn();
    }
}

void Zombie::AttachHelmet()
{
    const char* aTrackName;
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE) {
            ReanimShowPrefix("anim_cone", RENDER_GROUP_OVER_HELMET);
            ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
            aTrackName = "anim_cone";
        }
        else if (mHelmType == HelmType::HELMTYPE_BUCKET) {
            ReanimShowPrefix("anim_bucket", RENDER_GROUP_OVER_HELMET);
            ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
            aTrackName = "anim_bucket";
        }
        else if (mHelmType == HelmType::HELMTYPE_FOOTBALL || mHelmType == HelmType::HELMTYPE_BLACK_FOOTBALL) {
            ReanimShowPrefix("zombie_football_helmet", RENDER_GROUP_OVER_HELMET);
            ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
            aTrackName = "zombie_football_helmet";
        }
        else if (mHelmType == HelmType::HELMTYPE_DIGGER) {
            ReanimShowTrack("Zombie_digger_hardhat", RENDER_GROUP_OVER_HELMET);
            aTrackName = "Zombie_digger_hardhat";
        }

        aBodyReanim->AssignRenderGroupToTrack(aTrackName, RENDER_GROUP_HELMET);
    }
}

//0x533000
void Zombie::AttachShield()
{
    const char* aTrackName;
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_TRASHCAN)
        {
            ShowDoorArms(true);
            ReanimShowPrefix("Zombie_outerarm_screendoor", RENDER_GROUP_OVER_SHIELD);
            ReanimShowPrefix("Zombie_innerarm_screendoor_hand", RENDER_GROUP_OVER_SHIELD);
            aTrackName = "anim_screendoor";
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
        {
            ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_OVER_SHIELD);
            aTrackName = "Zombie_paper_paper";
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
        {
            ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_OVER_SHIELD);
            ReanimShowPrefix("Zombie_ladder_innerarm_hand2", RENDER_GROUP_OVER_SHIELD);
            aTrackName = "Zombie_ladder_1";
        }
        else
        {
            TOD_ASSERT();
        }

        aBodyReanim->AssignRenderGroupToTrack(aTrackName, RENDER_GROUP_SHIELD);
    }
}

//0x5330E0
void Zombie::DetachShield()
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_TRASHCAN)
        {
            ShowDoorArms(false);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
        {
            ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_NORMAL);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
        {
            if (mHasArm)  // 修复扶梯僵尸搭梯后断臂重生的 Bug
            {
                ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_NORMAL);
            }

            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            if (mIsEating)
            {
                PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
            }
            else
            {
                StartWalkAnim(0);
            }
        }
        else
        {
            TOD_ASSERT();
        }
    }

    mShieldType = ShieldType::SHIELDTYPE_NONE;
    mShieldHealth = 0;
}

//0x5331C0
void Zombie::ReanimShowPrefix(const char* theTrackPrefix, int theRenderGroup)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        aBodyReanim->AssignRenderGroupToPrefix(theTrackPrefix, theRenderGroup);
    }
}

//0x533200
void Zombie::ReanimShowTrack(const char* theTrackName, int theRenderGroup)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        aBodyReanim->AssignRenderGroupToTrack(theTrackName, theRenderGroup);
    }
}

//0x533240
void Zombie::PlayDeathAnim(unsigned int theDamageFlags)
{
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr || !aBodyReanim->TrackExists("anim_death"))
    {
        DieNoLoot();
        return;
    }
    /*if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER && mZombiePhase != ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
    {
        DieNoLoot();
        return;
    }*/
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL /* || mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING*/)
    {
        DieNoLoot();
        return;
    }

    if (mIceTrapCounter > 0)
    {
        AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
        mIceTrapCounter = 0;
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
    }
    if (mYuckyFace)
    {
        ShowYuckyFace(false);
        mYuckyFace = false;
        mYuckyFaceCounter = 0;
    }

    if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY) && !mSquished)
    {
        if (mZombieType != ZombieType::ZOMBIE_BOSS && mZombieType != ZombieType::ZOMBIE_GARGANTUAR && mZombieType != ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            DieNoLoot();
            return;
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        mAltitude = 0.0f;
    }

    AttachmentReanimTypeDie(mAttachmentID, ReanimationType::REANIM_ZOMBIE_SURPRISE);
    StopEating();

    if (mShieldType != ShieldType::SHIELDTYPE_NONE)
    {
        DropShield(1U);
    }

    int theBlendTime = 20;

    if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER && mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
    {
        DropZombiePole();
        DropPole();
        theBlendTime = 0;
    }

    if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
    {
        mApp->RemoveReanimation(mSpecialHeadReanimID);
    }

    mVelX = 0.0f;
    ZombiePhase mPrevPhase = mZombiePhase;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {
        PlayZombieReanim("anim_aquarium_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 14.0f);
        return;
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER)
    {
        mZombieHeight = ZombieHeight::HEIGHT_FALLING;
    }

    float aDeathAnimRate;
    const char* aDeathTrackName = "anim_death";

    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL 
#ifdef _HAS_NEW_GIGA_ZOMBIES
        || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
        || mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        aDeathAnimRate = 24.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        aDeathAnimRate = 14.0f;
        mApp->PlayFoley(FoleyType::FOLEY_GARGANTUDEATH);
    }
    else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        aDeathAnimRate = 14.0f;

        if (!mInPool) {
            aDeathAnimRate = 24.0f;
            aDeathTrackName = "anim_deathground";
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        aDeathAnimRate = 18.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        aDeathAnimRate = 14.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        aDeathAnimRate = 18.0f;

        BossDie();
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aDeathAnimRate);
    }
    else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        aDeathAnimRate = 14.0f;

        if (mPrevPhase == ZombiePhase::PHASE_DOLPHIN_WALKING) {
            aDeathAnimRate = 24.0f;
            aDeathTrackName = "anim_landdeath_dolphin";
        }
        else if (mPrevPhase == ZombiePhase::PHASE_DOLPHIN_RIDING) {
            aDeathTrackName = "anim_dolphindeath";
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_dolphinrider_dolphininwater");
            aTrackInstance->mIgnoreExtraAdditiveColor = true;
            aTrackInstance->mIgnoreColorOverride = true;
            aTrackInstance->mIgnoreClipRect = false;

        }
        else if (mPrevPhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL) {
            aDeathTrackName = "anim_death";
        }
        else if (mPrevPhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN) {
            aDeathAnimRate = 24.0f;
            aDeathTrackName = "anim_landdeath";
        }
    }
    else
    {
        aDeathAnimRate = RandRangeFloat(24.0f, 30.0f);
    }

    int aDeathAnimHit = Rand(100);
    bool aCanDoSuperLongDeath = mApp->HasFinishedAdventure() || mBoard->mLevel > 5;
    if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        //
    }
    else if (mInPool && aBodyReanim->TrackExists("anim_waterdeath"))
    {
        aDeathTrackName = "anim_waterdeath";
        ReanimIgnoreClipRect("Zombie_duckytube", false);
    }
    else if (aDeathAnimHit == 99 && aBodyReanim->TrackExists("anim_superlongdeath") && aCanDoSuperLongDeath && mChilledCounter == 0 && mBoard->CountZombiesOnScreen() <= 5)
    {
        aDeathAnimRate = 14.0f;
        aDeathTrackName = "anim_superlongdeath";
    }
    else if (aDeathAnimHit > 50 && aBodyReanim->TrackExists("anim_death2"))
    {
        aDeathTrackName = "anim_death2";
    }

    if (mIsAllergicToNuts && mHasHead) 
    {
        aDeathAnimRate = 14.0f;
        aDeathTrackName = "anim_walnutdeath";
    }
   
    PlayZombieReanim(aDeathTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, theBlendTime, aDeathAnimRate);

    ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);

#ifdef _HAS_UNUSED_ACHIEVEMENTS
    if (mZombieType == ZombieType::ZOMBIE_DANCER && mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN) {
        ReportAchievement::GiveAchievement(mApp, AchievementId::BeatIt, true);
    }
#endif
}

//0x5335A0
void Zombie::DoDaisies()
{
    if (IsWalkingBackwards())
        return;

    if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
        return;

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED || mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        return;

    if (mBoard->StageHasRoof())
        return;

    float aOffsetX = 20.0f;
    float aOffsetY = 100.0f;
    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL || mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER 
#ifdef _HAS_NEW_GIGA_ZOMBIES
        || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
        )
    {
        aOffsetX += 160.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        aOffsetY += 120.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        aOffsetY += 30.0f;
        aOffsetX += 110.0f;
    }
    if (mBoard->StageHasGraveStones())
    {
        aOffsetY += 15.0f;
    }

    int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mRow, 5);
    mApp->AddTodParticle(mX + aOffsetX, mY + aOffsetY, aRenderPosition, ParticleEffect::PARTICLE_ZOMBIE_DAISIES);
}

//0x5336B0
void Zombie::UpdateDeath()
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
    {
        DieNoLoot();
        return;
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_FALLING)
    {
        UpdateZombieFalling();
    }
    if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.89f))
        {
            mBoard->ShakeBoard(0, 3);
        }
        else if (aBodyReanim->ShouldTriggerTimedEvent(0.98f))
        {
            mBoard->ShakeBoard(0, 1);
        }
    }

    if (!mInPool)
    {
        float aFallTime;
        switch (mZombieType)
        {
        case ZombieType::ZOMBIE_SNORKEL:
        case ZombieType::ZOMBIE_DOLPHIN_RIDER:
        {
            if (!mInPool)
            {
                aFallTime = 0.77f;
            }
            else
            {
                aFallTime = -1.0f;
            }
            break;
        }
        case ZombieType::ZOMBIE_ZAMBONI:
        case ZombieType::ZOMBIE_BUNGEE:
        case ZombieType::ZOMBIE_CATAPULT:
        case ZombieType::ZOMBIE_IMP:
        case ZombieType::ZOMBIE_BOSS:
            aFallTime = -1.0f;
            break;

        case ZombieType::ZOMBIE_NORMAL:
        case ZombieType::ZOMBIE_FLAG:
        case ZombieType::ZOMBIE_TRAFFIC_CONE:
        case ZombieType::ZOMBIE_PAIL:
        case ZombieType::ZOMBIE_DOOR:
#ifdef _HAS_NEW_GIGA_ZOMBIES
        case ZombieType::ZOMBIE_TRASHCAN:
#endif
        case ZombieType::ZOMBIE_PEA_HEAD:
        case ZombieType::ZOMBIE_WALLNUT_HEAD:
        case ZombieType::ZOMBIE_TALLNUT_HEAD:
        case ZombieType::ZOMBIE_JALAPENO_HEAD:
        case ZombieType::ZOMBIE_GATLING_HEAD:
        case ZombieType::ZOMBIE_SQUASH_HEAD:
        case ZombieType::ZOMBIE_DUCKY_TUBE:
            if (aBodyReanim->IsAnimPlaying("anim_superlongdeath"))
            {
                aFallTime = 0.788f;
            }
            else if (aBodyReanim->IsAnimPlaying("anim_death2"))
            {
                aFallTime = 0.71f;
            }
            else
            {
                aFallTime = 0.77f;
            }
            break;

        case ZombieType::ZOMBIE_POLEVAULTER:
            aFallTime = 0.68f;
            break;

        case ZombieType::ZOMBIE_FOOTBALL:
#ifdef _HAS_NEW_GIGA_ZOMBIES
        case ZombieType::ZOMBIE_BLACK_FOOTBALL:
#endif
            aFallTime = 0.52f;
            break;

        case ZombieType::ZOMBIE_NEWSPAPER:
            aFallTime = 0.63f;
            break;

        case ZombieType::ZOMBIE_DANCER:
        case ZombieType::ZOMBIE_BACKUP_DANCER:
            aFallTime = 0.83f;
            break;

        case ZombieType::ZOMBIE_BOBSLED:
            aFallTime = 0.81f;
            break;

        case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
            aFallTime = 0.64f;
            break;

        case ZombieType::ZOMBIE_BALLOON:
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        case ZombieType::ZOMBIE_PROPELLER:
#endif
            aFallTime = 0.68f;
            break;

        case ZombieType::ZOMBIE_DIGGER:
            aFallTime = 0.85f;
            break;

        case ZombieType::ZOMBIE_POGO:
            aFallTime = 0.84f;
            break;

        case ZombieType::ZOMBIE_YETI:
            aFallTime = 0.68f;
            break;

        case ZombieType::ZOMBIE_LADDER:
            aFallTime = 0.62f;
            break;

        case ZombieType::ZOMBIE_GARGANTUAR:
        case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
            aFallTime = 0.86f;
            break;

        default:
            aFallTime = -1.0f;
            break;
        }

        if (aFallTime > 0 && aBodyReanim->ShouldTriggerTimedEvent(aFallTime))
        {
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_FALLING);
            if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
            {
                mApp->PlayFoley(FoleyType::FOLEY_THUMP);
            }

            if (mBoard->mDaisyMode)
            {
                DoDaisies();
            }
        }
    }
    
    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.1f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.12f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.15f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.19f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.2f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.26f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.3f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.4f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.42f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.5f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.58f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.61f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.71f))
        {
            float aExplosionPosX = RandRangeFloat(600.0f, 750.0f);
            float aExplosionPosY = RandRangeFloat(50.0f, 300.0f);
            mApp->AddTodParticle(aExplosionPosX, aExplosionPosY, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_BOSS_EXPLOSION);
            mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
        }

        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.93f))
        {
            mBoard->ShakeBoard(1, 2);
            mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.99f))
        {
            aHeadReanim->PlayReanim("anim_flag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 30.0f);
        }

        if (aHeadReanim->IsAnimPlaying("anim_flag") && aHeadReanim->mLoopCount > 0)
        {
            aHeadReanim->PlayReanim("anim_flag_loop", ReanimLoopType::REANIM_LOOP, 20, 17.0f);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            DropLoot();
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI && mPhaseCounter > 0)
    {
        mPhaseCounter--;
        if (mPhaseCounter == 0)
        {
            aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
            if (aBodyReanim->IsTrackShowing("anim_wheelie2"))
            {
                mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION2);
            }
            else
            {
                mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
            }

            DieWithLoot();
            mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        mPhaseCounter--;
        if (mPhaseCounter == 0)
        {
            mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
            DieWithLoot();
            mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        }
    }
    else if (mZombieFade == -1 && aBodyReanim->mLoopCount > 0 && mZombieType != ZombieType::ZOMBIE_BOSS)
    {
        mZombieFade = mInPool ? 10 : 100;
    }
}

//0x533F10
void Zombie::UpdateMowered()
{
    Reanimation* aMoweredReanim = mApp->ReanimationTryToGet(mMoweredReanimID);
    if (aMoweredReanim == nullptr || aMoweredReanim->mLoopCount > 0)
    {
        if (!mInPool)
            DropAllParticles(true);
        DieWithLoot();
    }
}

//0x533F70
bool Zombie::HasShadow()
{
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING && mFromWave != Zombie::ZOMBIE_WAVE_CUTSCENE ||
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
        mYampolineCounter > 0)
        return false;

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
        mZombieType == ZombieType::ZOMBIE_CATAPULT ||
        mZombieType == ZombieType::ZOMBIE_BOSS)
        return false;

    if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        if (!IsOnBoard() || mHitUmbrella)
        {
            return false;
        }
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER ||
        mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
        mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
        return false;

    if (mInPool)
        return false;

    if (Zombie::IsOnBoard() && mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM) // Originally: || (I think they mistook && with ||
        return false;

    return mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || mFromWave == Zombie::ZOMBIE_WAVE_UI;
}

//0x534040
bool Zombie::SetupDrawZombieWon(Graphics* g)
{
    if (mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
        return true;

    /*if (!mBoard->mCutScene->ShowZombieWalking())
        return false;*/

    switch (mBoard->mBackground)
    {
    case BackgroundType::BACKGROUND_1_DAY:
    case BackgroundType::BACKGROUND_2_NIGHT:
        g->ClipRect(-123 - mX, -mY, BOARD_WIDTH, BOARD_HEIGHT);
        break;
    case BackgroundType::BACKGROUND_3_POOL:
    case BackgroundType::BACKGROUND_4_FOG:
        g->ClipRect(-172 - mX, -mY, BOARD_WIDTH, BOARD_HEIGHT);
        break;
    case BackgroundType::BACKGROUND_5_ROOF:
    case BackgroundType::BACKGROUND_6_BOSS:
        g->ClipRect(-220 - mX, -mY, BOARD_WIDTH, 187);
        break;
    }

    return true;
}

//0x5340C0
void Zombie::DrawShadow(Graphics* g)
{
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON && !SetupDrawZombieWon(g) || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
        return;

    int aShadowType = 0;
    float aShadowOffsetX = aDrawPos.mImageOffsetX;
    float aShadowOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY;
    float aScale = mScaleZombie;
    aShadowOffsetX += mScaleZombie * 20.0f - 20.0f;
    if (IsOnBoard() && mBoard->StageIsNight())
    {
        aShadowType = 1;
    }

    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL
#ifdef _HAS_NEW_GIGA_ZOMBIES
        || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
        )
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX -= 11.0f * mScaleZombie;
        }
        else
        {
            aShadowOffsetX += 20.0f + 21.0f * mScaleZombie;
        }
        aShadowOffsetY += 16.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 5.0f;
        }
        else
        {
            aShadowOffsetX += 29.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += -5.0f;
        }
        else
        {
            aShadowOffsetX += 36.0f;
        }
        aShadowOffsetY += 11.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 13.0f;
        }
        else
        {
            aShadowOffsetX += 20.0f;
        }
        aShadowOffsetY += 13.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_IMP)
    {
        aScale *= 0.6f;
        aShadowOffsetY += 7.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 13.0f;
        }
        else
        {
            aShadowOffsetX += 25.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        aShadowOffsetY += 5.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 14.0f;
        }
        else
        {
            aShadowOffsetX += 17.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        aShadowOffsetY += 5.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX -= 2.0f;
        }
        else
        {
            aShadowOffsetX += 35.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        aShadowOffsetY += 11.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 15.0f;
        }
        else
        {
            aShadowOffsetX += 19.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        aShadowOffsetY += 20.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 20.0f;
        }
        else
        {
            aShadowOffsetX += 3.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        aScale *= 1.5f;
        aShadowOffsetX += 27.0f;
        aShadowOffsetY += 7.0f;
    }
    else if (mApp->ReanimationTryToGet(mBodyReanimID) != nullptr)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 11.0f;
        }
        else
        {
            aShadowOffsetX += 23.0f;
        }
    }
    else
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX -= 2.0f;
        }
        else
        {
            aShadowOffsetX += 35.f;
        }
    }

    if (mApp->GetDialog(DIALOG_ALMANAC) || !IsOnBoard())
    {
        if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            aShadowOffsetY += 30.0f;
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        aShadowOffsetY += 4.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        aShadowOffsetY += 13.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        aShadowOffsetX -= 12.0f;
        aScale = TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT - 1000, 100, mAltitude, 0.1f, 1.5f, TodCurves::CURVE_LINEAR);
    }
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
    else if (mZombieType == ZombieType::ZOMBIE_DOG)
    {
        aShadowOffsetX -= 50;
        aShadowOffsetY -= 50;
    }
#endif

    if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER || mZombieHeight == ZombieHeight::HEIGHT_FALLING || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || mZombieType == ZombieType::ZOMBIE_BUNGEE || IsBouncingPogo() || IsFlying())
    {
        aShadowOffsetY += mAltitude;
        if (mOnHighGround)
        {
            aShadowOffsetY -= HIGH_GROUND_HEIGHT;
        }
    }

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        aShadowOffsetX += aBodyReanim->mOffsetX;
    }

    if (mInPool)
    {
        TodDrawImageCenterScaledF(g, IMAGE_WHITEWATER_SHADOW, aShadowOffsetX, aShadowOffsetY + 67.0f, aScale, aScale);
    }
    else
    {
        TodDrawImageCenterScaledF(g, (aShadowType == 0 ? IMAGE_PLANTSHADOW : IMAGE_PLANTSHADOW2), aShadowOffsetX, aShadowOffsetY + 92.0f, aScale, aScale);
    }
}

//0x5345F0
void Zombie::GetTrackPosition(const char* theTrackName, float& thePosX, float& thePosY)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr)
    {
        thePosX = mPosX;
        thePosY = mPosY;
        return;
    }

    int aTrackIndex = aBodyReanim->FindTrackIndex(theTrackName);
    SexyTransform2D aMatrix;
    aBodyReanim->GetTrackMatrix(aTrackIndex, aMatrix);
    thePosX = aMatrix.m02 + mPosX;
    thePosY = aMatrix.m12 + mPosY;
}

//0x534680
bool Zombie::IsFlying()
{
    return mZombiePhase == ZombiePhase::PHASE_BALLOON_SWING || mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING 
#ifdef _HAS_BLOOM_AND_DOOM_CONTENTS
        || mZombiePhase == ZombiePhase::PHASE_PROPELLER_FLYING
#endif
        ;
}

//0x5346A0
int Zombie::GetBobsledPosition()
{
    /*if (!IsOnBoard())
        return -1;*/

    if (mZombieType != ZombieType::ZOMBIE_BOBSLED)
    {
        return -1;
    }

    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL && mFollowerZombieID[0] == ZombieID::ZOMBIEID_NULL)
    {
        return -1;
    }

    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
    {
        return 0;
    }

    ZombieID anId = mBoard->ZombieGetID(this);
    Zombie* aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {
        if (aLeaderZombie->mFollowerZombieID[i] == anId)
        {
            return i + 1;
        }
    }

    return -1;

    //TOD_ASSERT();
}

bool Zombie::IsBobsledTeamWithSled()
{
    return GetBobsledPosition() != -1;
}

//0x534700
bool Zombie::IsDeadOrDying()
{
    return 
        mDead || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED;
}

//0x534730
void Zombie::UpdateZombieChimney()
{
    if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
    {
        mAltitude = TodAnimateCurve(4000, 5000, mBoard->mCutScene->mCutsceneTime, 200, 0, TodCurves::CURVE_EASE_IN);
    }
}

//0x534780
void Zombie::WalkIntoHouse()
{
    AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);
    mFromWave = Zombie::ZOMBIE_WAVE_WINNER;
    ReanimReenableClipping();

    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
    {
        mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
        StartWalkAnim(0);
    }

    if (mBoard->mBackground == BackgroundType::BACKGROUND_1_DAY || mBoard->mBackground == BackgroundType::BACKGROUND_2_NIGHT ||
        mBoard->mBackground == BackgroundType::BACKGROUND_3_POOL || mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)
    {
        // float aDestY = 290.0f;
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, 2, 0);

//        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
//        {
//            // aDestY += 30.0f;
//        }
//        else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
//        {
//            mPosX += 35.0f;
//        }
//        else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
//        {
//            // aDestY += 15.0f;
//        }
//
//        if (mBoard->StageHasPool())
//        {
//            if (mZombieType == ZombieType::ZOMBIE_FOOTBALL 
//#ifdef _HAS_NEW_GIGA_ZOMBIES
//                || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
//#endif
//                )
//            {
//                mPosX -= 10.0f;
//            }
//            else
//            {
//                mPosX -= 80.0f;
//            }
//        }

        // mPosY = TodAnimateCurveFloat(0, 1500, mBoard->mCutScene->mCutsceneTime, GetPosYBasedOnRow(mRow), aDestY, TodCurves::CURVE_LINEAR);
    }
    else if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
    {
        mPosX = -180.0f;
        mPosY = 250.0f;
        mZombieHeight = ZombieHeight::HEIGHT_IN_TO_CHIMNEY;
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 0, 2);

        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            mPosY += 5.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_FOOTBALL 
#ifdef _HAS_NEW_GIGA_ZOMBIES
            || mZombieType == ZombieType::ZOMBIE_BLACK_FOOTBALL
#endif
            )
        {
            mPosX -= 14.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
        {
            mPosX -= 28.0f;
        }

        const char* aTrackToPlay = "anim_idle";
        float aChimneyScale = 1.0f;

        if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
            aTrackToPlay = "anim_idle_without_pole";

        if (mZombieType == ZombieType::ZOMBIE_LADDER && mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL)
            aTrackToPlay = "anim_idle_without_ladder";

        if (mZombieType == ZombieType::ZOMBIE_BALLOON && !IsFlying())
            aTrackToPlay = "anim_noidle";
        
        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ||
            mZombieType == ZombieType::ZOMBIE_ZAMBONI)
            aChimneyScale = 0.75f;

        mScaleZombie = min(mScaleZombie, aChimneyScale);

        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim && aBodyReanim->TrackExists(aTrackToPlay))
        {
            PlayZombieReanim(aTrackToPlay, ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        }
    }
}

//0x534920
void Zombie::BossPlayIdle()
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_IDLE;
    mPhaseCounter = RandRangeInt(100, 200);
    PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
}

//0x534960
void Zombie::DrawBossFireBall(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
    g->PushState();
    MakeParentGraphicsFrame(g);

    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim)
    {
        aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_NORMAL);

        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);

        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
        aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_BOSS_FIREBALL_TOP);
    }
    g->PopState();
}

//0x5349E0
void Zombie::DrawBossBackArm(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
    float aImageOffsetX = 0.0f;
    float aImageOffsetY = 0.0f;
    if (mZombiePhase == PHASE_BOSS_DROP_RV)
    {
        aImageOffsetY = (mTargetRow - 1) * 85.0f - mTargetCol * 20.0f;
        aImageOffsetX = mTargetCol * 80.0f;
    }
    else if (mZombiePhase == PHASE_BOSS_BUNGEES_ENTER || mZombiePhase == PHASE_BOSS_BUNGEES_DROP || mZombiePhase == PHASE_BOSS_BUNGEES_LEAVE)
    {
        aImageOffsetX = mTargetCol * 80.0f - 23.0f;
    }

    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->mOverlayMatrix.m02 += aImageOffsetX;
    aBodyReanim->mOverlayMatrix.m12 += aImageOffsetY;
    DrawReanim(g, theDrawPos, RENDER_GROUP_BOSS_BACK_ARM);
    aBodyReanim->mOverlayMatrix.m02 -= aImageOffsetX;
    aBodyReanim->mOverlayMatrix.m12 -= aImageOffsetY;
}

//0x534AC0
void Zombie::BossRVAttack()
{
    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_DROP_RV;
    mBossBungeeCounter = RandRangeInt(4000, 5000);
    mTargetRow = RandRangeInt(0, mBoard->StageHas6Rows() ? 4 : 3);  // 泳池僵王兼容
    mTargetCol = RandRangeInt(0, 2);

    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->SetImageOverride("Boss_RV", nullptr);

    PlayZombieReanim("anim_RV_1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

//0x534B90
void Zombie::BossRVLanding()
{
    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= mTargetCol && aPlant->mPlantCol <= mTargetCol + 2)
        {
            aPlant->Squish();
        }
    }

    mBoard->ShakeBoard(1, 2);
    mApp->PlaySample(SOUND_RVTHROW);

    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->SetImageOverride("Boss_RV", IMAGE_REANIM_ZOMBIE_BOSS_RV2);
   
    mSummonCounter = 500;
    // mBossHeadCounter = 5000;
    if (mBossMode >= 1 && mBossStompCounter == -1)
    {
        mBossStompCounter = 4000;
    }
    if (mBossMode >= 2)
    {
        mBossBungeeCounter = 6500;
    }
}

//0x534C70
void Zombie::BossSpawnAttack()
{
    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_SPAWNING;
    if (mBossMode == 0)
    {
        mSummonCounter = RandRangeInt(450, 550);
    }
    else if (mBossMode == 1)
    {
        mSummonCounter = RandRangeInt(350, 450);
    }
    else if (mBossMode == 2)
    {
        mSummonCounter = RandRangeInt(150, 250);
    }

    mTargetRow = mBoard->PickRowForNewZombie(ZombieType::ZOMBIE_NORMAL, mFromWave);

    const char* aTrackName;
    switch (mTargetRow)
    {
    case 0:     aTrackName = "anim_spawn_1";    break;
    case 1:     aTrackName = "anim_spawn_2";    break;
    case 2:     aTrackName = "anim_spawn_3";    break;
    case 3:     aTrackName = "anim_spawn_4";    break;
    case 4:     aTrackName = "anim_spawn_5";    break;
    default:    aTrackName = "anim_spawn_5";    break;  // 泳池场景放僵尸崩溃的一种妥协的修复方式（不修改动画时）

    }
    PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

//0x534DC0
void Zombie::BossSpawnContact()
{
    ZombieType aZombieType;
    if (mZombieAge < 3500)
    {
        aZombieType = ZombieType::ZOMBIE_NORMAL;
    }
    else if (mZombieAge < 8000)
    {
        aZombieType = ZombieType::ZOMBIE_TRAFFIC_CONE;
    }
    else if (mZombieAge < 12500)
    {
        aZombieType = ZombieType::ZOMBIE_PAIL;
    }
    else
    {
        int aZombieTypeCount = LENGTH(gBossZombieList);
        if (mTargetRow == 0)
        {
            TOD_ASSERT(gBossZombieList[aZombieTypeCount - 1] == ZombieType::ZOMBIE_GARGANTUAR);
            aZombieTypeCount--;
        }

        aZombieType = (ZombieType)TodPickFromArray(gBossZombieList, aZombieTypeCount);
    }

    Zombie* aZombie = mBoard->AddZombieInRow(aZombieType, mTargetRow, 0);
    aZombie->mPosX = 600.0f;
}

bool Zombie::BossIsAbleToStomp()
{
    if (mBossStompCounter != 0)
        return false;

    for (int i = 0; i < 4; i++)
    {
        if (BossCanStompRow(i))
        {
            return true;
        }
    }

    return false;
}

//0x534E30
void Zombie::BossStompAttack()
{
    int aRowsCount = 0;
    int aRowArray[MAX_GRID_SIZE_Y];
    for (int i = 0; i < 4; i++)
    {
        if (BossCanStompRow(i))
        {
            aRowArray[aRowsCount] = i;
            aRowsCount++;
        }
    }

    if (aRowsCount == 0)
        return;

    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_STOMPING;
    mBossStompCounter = RandRangeInt(5500, 6500);

    mTargetRow = TodPickFromArray(aRowArray, aRowsCount);

    const char* aTrackName;
    switch (mTargetRow)
    {
    case 0:     aTrackName = "anim_stomp_1";    break;
    case 1:     aTrackName = "anim_stomp_2";    break;
    case 2:     aTrackName = "anim_stomp_3";    break;
    case 3:     aTrackName = "anim_stomp_4";    break;
    default:    TOD_ASSERT();                   break;
    }
    PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

//0x534F60
bool Zombie::BossCanStompRow(int theRow)
{
    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (!aPlant->NotOnGround() && aPlant->mRow >= theRow && aPlant->mRow <= theRow + 1 && aPlant->mPlantCol >= 5)
        {
            return true;
        }
    }
    return false;
}

//0x534FF0
void Zombie::BossStompContact()
{
    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= 5)
        {
            aPlant->Squish();
        }
    }

    mBoard->ShakeBoard(1, 4);
    mApp->PlayFoley(FoleyType::FOLEY_THUMP);
}

//0x5350C0
void Zombie::BossBungeeAttack()
{
    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_ENTER;
    mBossBungeeCounter = RandRangeInt(4000, 5000);
    mTargetCol = RandRangeInt(0, 2);

    PlayZombieReanim("anim_bungee_1_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
    mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
}

//0x5351F0
void Zombie::BossBungeeSpawn()
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_DROP;

    for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
    {
        Zombie* aZombie = mBoard->AddZombieInRow(ZombieType::ZOMBIE_BUNGEE, 0, 0);
        aZombie->PickBungeeZombieTarget(mTargetCol + i);
        aZombie->mAltitude = aZombie->mPosY - 30.0f;
        mFollowerZombieID[i] = mBoard->ZombieGetID(aZombie);
    }
}

//0x5352B0
void Zombie::BossBungeeLeave()
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE;

    for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
        if (aZombie && aZombie->mButteredCounter > 0)
        {
            aZombie->DieWithLoot();
        }
    }

    PlayZombieReanim("anim_bungee_1_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
}

//0x535340
bool Zombie::BossAreBungeesDone()
{
    int aBungeesRemaining = 0;
    for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
        if (aZombie)
        {
            if (aZombie->mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
            {
                return true;
            }
            aBungeesRemaining++;
        }
    }

    return aBungeesRemaining == 0;
}

//0x5353A0
void Zombie::BossHeadAttack()
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_ENTER;
    mBossHeadCounter = RandRangeInt(4000, 5000);

    PlayZombieReanim("anim_head_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

//0x535440
void Zombie::BossHeadSpit()
{
    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim)
    {
        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_SPIT;
    mFireballRow = RandRangeInt(0, mBoard->StageHas6Rows() ? 5 : 4);  // 泳池僵王兼容
    mIsFireBall = RandRangeInt(0, 1) == 0;
    
    const char* aTrackName;
    switch (mFireballRow)
    {
    case 0:     aTrackName = "anim_head_attack_1";      break;
    case 1:     aTrackName = "anim_head_attack_2";      break;
    case 2:     aTrackName = "anim_head_attack_3";      break;
    case 3:     aTrackName = "anim_head_attack_4";      break;
    case 4:     aTrackName = "anim_head_attack_5";      break;
#ifdef DO_FIX_BUGS
    default:    aTrackName = "anim_head_attack_5";      break;  // 泳池场景吐球的一种妥协的修复方式（不修改动画时）
#else
    default:    TOD_ASSERT();                           break;
#endif
    }
    PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (mIsFireBall)
    {
        aBodyReanim->SetImageOverride("Boss_eyeglow_red", nullptr);
        aBodyReanim->SetImageOverride("Boss_mouthglow_red", nullptr);
    }
    else
    {
        aBodyReanim->SetImageOverride("Boss_eyeglow_red", IMAGE_REANIM_ZOMBIE_BOSS_EYEGLOW_BLUE);
        aBodyReanim->SetImageOverride("Boss_mouthglow_red", IMAGE_REANIM_ZOMBIE_BOSS_MOUTHGLOW_BLUE);
    }

    Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 20, 36.0f);
}

//0x535630
void Zombie::BossDestroyIceballInRow(int theRow)
{
    //if (theRow != mFireballRow)  // 此判断在原版中被移动至调用处进行，故参数的 theRow 亦被删去
    //    return;

    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim && !mIsFireBall)
    {
        float aPosX = aFireBallReanim->mOverlayMatrix.m02 + 80.0f;
        float aPosY = aFireBallReanim->mOverlayMatrix.m12 + 80.0f;
        mApp->AddTodParticle(aPosX, aPosY, 400000, ParticleEffect::PARTICLE_ICEBALL_DEATH);

        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
        mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ICEBALL_TRAIL);
    }
}

//0x5356D0
void Zombie::BossDestroyFireball()
{
    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim && mIsFireBall)
    {
        float aPosX = aFireBallReanim->mOverlayMatrix.m02 + 80.0f;
        float aPosY = aFireBallReanim->mOverlayMatrix.m12 + 40.0f;
        for (int i = 0; i < 6; i++)
        {
            float aAngle = 2 * PI * i / 6 + PI / 2;
            Reanimation* aReanim = mApp->AddReanimation(aPosX + 60.0f * sin(aAngle), aPosY + 60.0f * cos(aAngle), 400000, ReanimationType::REANIM_JALAPENO_FIRE);
            aReanim->mAnimTime = 0.2f;
            aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
            aReanim->mAnimRate = RandRangeFloat(20.0f, 25.0f);
        }

        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
        mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_FIREBALL_TRAIL);
    }
}

//0x535870
void Zombie::BossHeadSpitEffect()
{
    if (mIsFireBall)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
        float aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
        float aFlamePosY = mPosY + aTransform.mTransY + 50.0f;
        mApp->AddTodParticle(aFlamePosX, aFlamePosY, mRenderOrder + 2, ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
    }
    else
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
        float aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
        float aFlamePosY = mPosY + aTransform.mTransY + 50.0f;
        TodParticleSystem* aParticle = mApp->AddTodParticle(aFlamePosX, aFlamePosY, mRenderOrder + 2, ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
        if (aParticle)
        {
            aParticle->OverrideImage(nullptr, IMAGE_ZOMBIE_BOSS_ICEBALL_PARTICLES);
        }
    }

    mApp->PlayFoley(FoleyType::FOLEY_BOSS_BOULDER_ATTACK);
}

//0x535A70
void Zombie::BossHeadSpitContact()
{
    TOD_ASSERT(!mApp->ReanimationTryToGet(mBossFireBallReanimID));

    float aPosY = mBoard->GetPosYBasedOnRow(550.0f, mFireballRow) - 90.0f;
    Reanimation* aFireBallReanim;
    if (mIsFireBall)
    {
        aFireBallReanim = mApp->AddReanimation(455.0f, aPosY, mRenderOrder + 1, ReanimationType::REANIM_BOSS_FIREBALL);
        aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
        aFireBallReanim->mIsAttachment = true;
        aFireBallReanim->AssignRenderGroupToTrack("additive", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
        aFireBallReanim->AssignRenderGroupToTrack("superglow", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
    }
    else
    {
        aFireBallReanim = mApp->AddReanimation(455.0f, aPosY, mRenderOrder + 1, ReanimationType::REANIM_BOSS_ICEBALL);
        aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
        aFireBallReanim->mIsAttachment = true;
        aFireBallReanim->AssignRenderGroupToTrack("ice_highlight", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
    }

    mBossFireBallReanimID = mApp->ReanimationGetID(aFireBallReanim);
    mApp->ReanimationTryToGet(mSpecialHeadReanimID)->PlayReanim("anim_laugh", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

//0x535C60
void Zombie::UpdateBossFireball()
{
    Reanimation* aFireballReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireballReanim == nullptr)
        return;

    float aSpeed = aFireballReanim->GetTrackVelocity("_ground");
    aFireballReanim->mOverlayMatrix.m02 -= aSpeed;
    float aPosX = aFireballReanim->mOverlayMatrix.m02;
    float aPosY = mBoard->GetPosYBasedOnRow(aPosX + 75.0f, mFireballRow) - 90.0f;
    aFireballReanim->mOverlayMatrix.m12 = aPosY;

    if (aPosX < -180.0f)
    {
        BossDestroyIceballInRow(mTargetRow);
        BossDestroyFireball();

        aFireballReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    SquishAllInSquare(mBoard->PixelToGridX(aPosX + 75, aPosY), mFireballRow, ZombieAttackType::ATTACKTYPE_DRIVE_OVER);

    LawnMower* aLawnMower = nullptr;
    while (mBoard->IterateLawnMowers(aLawnMower))
    {
        if (aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED && aLawnMower->mRow == mFireballRow && 
            aLawnMower->mPosX > aPosX && aLawnMower->mPosX < aPosX + 50.0f)
        {
            aLawnMower->SquishMower();
        }
    }

    if (mIsFireBall)
    {
        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aFireballReanim->mLoopCount > 0)
        {
            aFireballReanim->PlayReanim("anim_role", ReanimLoopType::REANIM_LOOP, 0, 2.0f);
            aFireballReanim->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mFireballRow, 0);
        }

        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_LOOP && Rand(10) == 0)
        {
            float aBallPosX = aPosX + 100.0f + RandRangeFloat(0.0f, 20.0f);
            float aBallPosY = mBoard->GetPosYBasedOnRow(aBallPosX - 40.0f, mFireballRow) + 90.0f + RandRangeFloat(-50.0f, 0.0f);
            int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mFireballRow, 6);
            mApp->AddTodParticle(aBallPosX, aBallPosY, aRenderPosition, ParticleEffect::PARTICLE_FIREBALL_TRAIL);
        }
    }
    else
    {
        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aFireballReanim->mLoopCount > 0)
        {
            aFireballReanim->PlayReanim("anim_role", ReanimLoopType::REANIM_LOOP, 0, 2.0f);
            aFireballReanim->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mFireballRow, 0);
        }

        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_LOOP && Rand(10) == 0)
        {
            float aBallPosX = aPosX + 100.0f + RandRangeFloat(0.0f, 20.0f);
            float aBallPosY = mBoard->GetPosYBasedOnRow(aBallPosX - 40.0f, mFireballRow) + 90.0f + RandRangeFloat(-50.0f, 0.0f);
            int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mFireballRow, 6);
            mApp->AddTodParticle(aBallPosX, aBallPosY, aRenderPosition, ParticleEffect::PARTICLE_ICEBALL_TRAIL);
        }
    }

    aFireballReanim->Update();
}

//0x535FB0
void Zombie::BossStartDeath()
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
    PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);

    mApp->AddTodParticle(700.0f, 150.0f, 400000, ParticleEffect::PARTICLE_BOSS_EXPLOSION);
    mApp->PlaySample(SOUND_BOSSEXPLOSION);
    mApp->PlayFoley(FoleyType::FOLEY_GARGANTUDEATH);

    //BossDie();

    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim)
    {
        BossDestroyIceballInRow(mTargetRow);
        BossDestroyFireball();

        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    bool noMoreBoss = true;
    {
        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            Reanimation* aBodyReanim = mApp->ReanimationTryToGet(aZombie->mBodyReanimID);
            if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS && aZombie->mBodyHealth > 1)
            {
                noMoreBoss = false;
                break;
            }
        }
    }

    if (noMoreBoss) {
        //mApp->mMusic->FadeOut(200);

        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            if (aZombie != this && !aZombie->IsDeadOrDying() && !aZombie->mMindControlled && aZombie->mZombieType != ZombieType::ZOMBIE_BOSS)
            {
                // aZombie->DieWithLoot();
                aZombie->ApplyBurn();
            }
        }
    }

    RemoveColdEffects();
}

//0x536080
void Zombie::UpdateBoss()
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.24f) || aBodyReanim->ShouldTriggerTimedEvent(0.79f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
            mBoard->ShakeBoard(1, 4);
        }
        return;
    }

    Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    UpdateBossFireball();
    if (mIceTrapCounter == 0)
    {
        if (mSummonCounter > 0)
        {
            mSummonCounter--;
        }
        if (mBossBungeeCounter > 0)
        {
            mBossBungeeCounter--;
        }
        if (mBossStompCounter > 0)
        {
            mBossStompCounter--;
        }
        if (mBossHeadCounter > 0)
        {
            mBossHeadCounter--;
        }

        if (mChilledCounter > 0)
        {
            aHeadReanim->mAnimRate = 6.0f;
        }
        else if (aHeadReanim->mAnimRate == 0.0f)
        {
            aHeadReanim->mAnimRate = 12.0f;
        }
    }
    else
    {
        aHeadReanim->mAnimRate = 0.0f;
    }

    if (mZombiePhase == ZombiePhase::PHASE_BOSS_ENTER)
    {
        BossPlayIdle();
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_IDLE)
    {
        if (mBodyHealth == 1)
        {
            PlayDeathAnim(0U);
            return;
        }

        if (mPhaseCounter > 0)
            return;

        int aDamageIndex = GetBodyDamageIndex();
        if (aDamageIndex != mBossMode)
        {
            mBossMode = aDamageIndex;
            if (mBossMode == 1)  // 进入一级损伤后，立即释放一次蹦极僵尸
            {
                BossBungeeAttack();
            }
            else  // 进入二级损伤后，立即进行一次砸车
            {
                BossRVAttack();
            }
        }
        else if (BossIsAbleToStomp())
        {
            BossStompAttack();
        }
        else if (mBossHeadCounter == 0)
        {
            BossHeadAttack();
        }
        else if (mBossBungeeCounter == 0)
        {
            if (Rand(mApp->IsAdventureMode() ? 4 : 2) == 0)  // 1/2 概率砸车（冒险模式为 1/4 概率），否则释放蹦极僵尸
            {
                BossRVAttack();
            }
            else
            {
                BossBungeeAttack();
            }
        }
        else if (mSummonCounter == 0)
        {
            BossSpawnAttack();
        }
        else
        {
            mPhaseCounter = RandRangeInt(100, 200);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_SPAWNING)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.6f))
        {
            BossSpawnContact();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_STOMPING)
    {
        float aTrigger = 0.5f;
        if (mTargetRow >= 2)
        {
            aTrigger = 0.55f;
        }
        if (aBodyReanim->ShouldTriggerTimedEvent(aTrigger))
        {
            BossStompContact();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_ENTER)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.4f))
        {
            BossBungeeSpawn();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_DROP)
    {
        if (BossAreBungeesDone())
        {
            BossBungeeLeave();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE)
    {
        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_DROP_RV)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.65f))
        {
            BossRVLanding();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_ENTER)
    {
        if (GetBodyDamageIndex() == 2 && aBodyReanim->ShouldTriggerTimedEvent(0.37f))
        {
            ApplyBossSmokeParticles(true);
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.55f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT;
            PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
            mPhaseCounter = 500;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT)
    {
        if (mBodyHealth == 1)
        {
            BossStartDeath();
        }
        else if (mPhaseCounter == 0)
        {
            BossHeadSpit();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.37f))
        {
            BossHeadSpitEffect();
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.42f))
        {
            BossHeadSpitContact();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
            aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
            mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT;
            PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
            mPhaseCounter = 300;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT)
    {
        if (mBodyHealth == 1)
        {
            BossStartDeath();
        }
        else if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
            PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_LEAVE)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.23f))
        {
            mChilledCounter = 0;
            UpdateAnimSpeed();
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.48f) || aBodyReanim->ShouldTriggerTimedEvent(0.8f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
            mBoard->ShakeBoard(1, 4);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            ApplyBossSmokeParticles(false);
            BossPlayIdle();
        }
    }
    else
    {
        TOD_ASSERT();
    }
}

//0x5366D0
void Zombie::BossDie()
{
    if (!IsOnBoard())
        return;

    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim)
    {
        BossDestroyIceballInRow(mTargetRow);
        BossDestroyFireball();

        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    }
    
    bool noMoreBoss = true;
   {
        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            Reanimation* aBodyReanim = mApp->ReanimationTryToGet(aZombie->mBodyReanimID);
            if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS && aZombie->mBodyHealth > 1)
            {
                noMoreBoss = false;
                break;
            }
        }
    }

    if (noMoreBoss) {
        if (mApp->mMusic->mFadeOutCounter == 0)
            mApp->mMusic->FadeOut(200);

        Zombie* aZombie = nullptr;
        while (mBoard->IterateZombies(aZombie))
        {
            if (aZombie != this && !aZombie->IsDeadOrDying() && !aZombie->mMindControlled && aZombie->mZombieType != ZombieType::ZOMBIE_BOSS)
            {
                // aZombie->DieWithLoot();
                aZombie->ApplyBurn();
            }
        }
    }

    RemoveColdEffects();
}

//0x5367F0
void Zombie::BossSetupReanim()
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_innerleg", RENDER_GROUP_BOSS_BACK_LEG);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_outerleg", RENDER_GROUP_BOSS_FRONT_LEG);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_body2", RENDER_GROUP_BOSS_FRONT_LEG);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_innerarm", RENDER_GROUP_BOSS_BACK_ARM);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_RV", RENDER_GROUP_BOSS_BACK_ARM);

    Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_BOSS_DRIVER);
    aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 18.0f);
    mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);

    ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head2");
    AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 28.0f, -84.0f);
    aBodyReanim->mFrameBasePose = 0;
    aAttachEffect->mOffset.m00 = 1.2f;
    aAttachEffect->mOffset.m11 = 1.2f;
    aAttachEffect->mDontDrawIfParentHidden = true;
}

//0x536940
void Zombie::DrawBossPart(Graphics* g, BossPart theBossPart)
{
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);

    switch (theBossPart)
    {
    case BossPart::BOSS_PART_BACK_LEG:      DrawReanim(g, aDrawPos, RENDER_GROUP_BOSS_BACK_LEG);    break;
    case BossPart::BOSS_PART_FRONT_LEG:     DrawReanim(g, aDrawPos, RENDER_GROUP_BOSS_FRONT_LEG);   break;
    case BossPart::BOSS_PART_MAIN:          DrawReanim(g, aDrawPos, 0);                             break;
    case BossPart::BOSS_PART_BACK_ARM:      DrawBossBackArm(g, aDrawPos);                           break;
    case BossPart::BOSS_PART_FIREBALL:      DrawBossFireBall(g, aDrawPos);                          break;
    default:                                                                                        break;
    }
}

//0x5369E0
bool Zombie::PreloadZombieResources(ZombieType theZombieType)
{
    bool needPreload = false;
    const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);
    if (&gReanimatorDefArray[(int)aZombieDef.mReanimationType].mTracks.tracks == nullptr)
        needPreload = true;
    if (aZombieDef.mReanimationType != ReanimationType::REANIM_NONE)
    {
        ReanimatorEnsureDefinitionLoaded(aZombieDef.mReanimationType, true);
    }

    if (theZombieType == ZombieType::ZOMBIE_FLAG)
    {
        if (&gReanimatorDefArray[(int)ReanimationType::REANIM_FLAG].mTracks.tracks == nullptr)
            needPreload = true;
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_FLAG, true);
    }
    else if (theZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        if (&gReanimatorDefArray[(int)ReanimationType::REANIM_DIGGER_DIRT].mTracks.tracks == nullptr ||
            &gReanimatorDefArray[(int)ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER].mTracks.tracks == nullptr)
            needPreload = true;
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_DIGGER_DIRT, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER, true);
    }
    else if (theZombieType == ZombieType::ZOMBIE_BOSS)
    {
        if (&gReanimatorDefArray[(int)ReanimationType::REANIM_BOSS_DRIVER].mTracks.tracks == nullptr ||
            &gReanimatorDefArray[(int)ReanimationType::REANIM_BOSS_FIREBALL].mTracks.tracks == nullptr ||
            &gReanimatorDefArray[(int)ReanimationType::REANIM_BOSS_ICEBALL].mTracks.tracks == nullptr)
            needPreload = true;
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_DRIVER, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_FIREBALL, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_ICEBALL, true);

        for (int i = 0; i < LENGTH(gBossZombieList); i++)
        {
            const ZombieDefinition& aDef = GetZombieDefinition(gBossZombieList[i]);
            if (&gReanimatorDefArray[(int)aDef.mReanimationType].mTracks.tracks == nullptr)
                needPreload = true;
            ReanimatorEnsureDefinitionLoaded(aDef.mReanimationType, true);
        }
    }
    else if (theZombieType == ZombieType::ZOMBIE_DANCER)
    {
        if (&gReanimatorDefArray[(int)ReanimationType::REANIM_BACKUP_DANCER].mTracks.tracks == nullptr)
            needPreload = true;
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BACKUP_DANCER, true);
    }
    else if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        if (&gReanimatorDefArray[(int)ReanimationType::REANIM_IMP].mTracks.tracks == nullptr ||
            &gReanimatorDefArray[(int)ReanimationType::REANIM_ZOMBIE_CHARRED_IMP].mTracks.tracks == nullptr ||
            &gReanimatorDefArray[(int)ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR].mTracks.tracks == nullptr)
            needPreload = true;
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_IMP, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_IMP, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR, true);
    }
    else if (theZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        if (&gReanimatorDefArray[(int)ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI].mTracks.tracks == nullptr)
            needPreload = true;
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI, true);
    }
    else if (theZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        if (&gReanimatorDefArray[(int)ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT].mTracks.tracks == nullptr)
            needPreload = true;
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT, true);
    }

    if (&gReanimatorDefArray[(int)ReanimationType::REANIM_PUFF].mTracks.tracks == nullptr ||
        &gReanimatorDefArray[(int)ReanimationType::REANIM_ZOMBIE_CHARRED].mTracks.tracks == nullptr ||
        &gReanimatorDefArray[(int)ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE].mTracks.tracks == nullptr)
        needPreload = true;
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFF, true);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED, true);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, true);

    return needPreload;
}

//0x536B00
void Zombie::ApplyBossSmokeParticles(bool theEnable)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head");
    AttachmentDetachCrossFadeParticleType(aTrackInstance->mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);

    if (theEnable)
    {
        TodParticleSystem* aParticle1 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
        TodParticleSystem* aParticle2 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
        if (aParticle1)
        {
            AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle1, 120.0f, 30.0f);
            aAttachEffect->mDontDrawIfParentHidden = true;
            aAttachEffect->mDontPropogateColor = true;
        }
        if (aParticle2)
        {
            AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle2, 205.0f, 58.0f);
            aAttachEffect->mDontDrawIfParentHidden = true;
            aAttachEffect->mDontPropogateColor = true;
        }

        if (mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
        {
            TodParticleSystem* aParticle3 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            if (aParticle3)
            {
                AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle3, 193.0f, 27.0f);
                aAttachEffect->mDontDrawIfParentHidden = true;
                aAttachEffect->mDontPropogateColor = true;
            }
        }
    }
}

//0x536C90
void Zombie::EnableMustache(bool theEnableMustache)
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_UI)
        return;

    if (!mHasHead || Zombie::IsZombotany(mZombieType))
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr || !aBodyReanim->TrackExists("Zombie_mustache"))
        return;

    if (theEnableMustache)
    {
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_NORMAL);

        switch (RandRangeInt(1, 3))
        {
        case 1:     aBodyReanim->SetImageOverride("Zombie_mustache", nullptr);                          break;
        case 2:     aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE2);    break;
        case 3:     aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE3);    break;
        }
    }
    else
    {
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
    }
}

//0x536D90
void Zombie::EnableFuture(bool theEnableFuture)
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_UI || Zombie::IsZombotany(mZombieType))
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == nullptr || aBodyReanim->mReanimationType != ReanimationType::REANIM_ZOMBIE)
        return;

    if (theEnableFuture)
    {
        Image* aImage;
        switch ((unsigned int)mBoard->ZombieGetID(this) % 4)
        {
        case 0:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1;      break;
        case 1:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2;      break;
        case 2:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3;      break;
        case 3:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4;      break;
        default:    TOD_ASSERT();                                       break;
        }
        aBodyReanim->SetImageOverride("anim_head1", aImage);
    }
    else
    {
        aBodyReanim->SetImageOverride("anim_head1", nullptr);
    }
}

void Zombie::EnableDance(bool theEnableDance)
{
    if (!IsOnBoard())
        return;

    if (ZombieNotWalking() || IsDeadOrDying())
        return;
    
    
    if (mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL)
    {
        //StartWalkAnim(0);
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim == nullptr)
            return;

        if (mInPool && mZombieHeight != ZombieHeight::HEIGHT_IN_TO_POOL && mZombieHeight != ZombieHeight::HEIGHT_OUT_OF_POOL && aBodyReanim->TrackExists("anim_swim"))
        {
            //
        }
        else if ((mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL) && mBoard->mDanceMode)
        {
            PlayZombieReanim("anim_dance", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
        }
        else
        {
            int aWalkAnimVariant = Rand(2);
            if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD || mZombieType == ZombieType::ZOMBIE_GATLING_HEAD)
            {
                aWalkAnimVariant = 0;
            }
            if (mZombieType == ZombieType::ZOMBIE_FLAG)
            {
                aWalkAnimVariant = 0;
            }

            if (aWalkAnimVariant == 0 && aBodyReanim->TrackExists("anim_walk2"))
            {
                PlayZombieReanim("anim_walk2", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            }
            else if (aBodyReanim->TrackExists("anim_walk"))
            {
                PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            }
        }
    }
}

//0x536EA0
void Zombie::SetupWaterTrack(const char* theTrackName)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName(theTrackName);
    aTrackInstance->mIgnoreExtraAdditiveColor = true;
    aTrackInstance->mIgnoreColorOverride = true;
    aTrackInstance->mIgnoreClipRect = true;
}


void Zombie::DropZombiePole()
{
    if (mZombieType != ZombieType::ZOMBIE_POLEVAULTER || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_POST_VAULT)   return;

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f - 40;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f - 20;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("Zombie_polevaulter_pole", aPosX, aPosY);
    }

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, PARTICLE_ZOMBIE_HEAD);
    if (aParticle)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim)
        {
            bool aExtraAdditiveDraw = false;
            Color aExtraAdditiveColor = Color::White;
            if (mMindControlled)
            {
                aExtraAdditiveColor = ZOMBIE_MINDCONTROLLED_COLOR;
                aExtraAdditiveDraw = true;
            }
            if (mChilledCounter > 0 || mIceTrapCounter > 0)
            {
                aExtraAdditiveColor = Color(75, 75, 255);
                aExtraAdditiveDraw = true;
            }

            aParticle->OverrideExtraAdditiveDraw(nullptr, aExtraAdditiveDraw);
            aParticle->OverrideExtraAdditiveColor(nullptr, aExtraAdditiveColor);
        }

        for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
        {
            TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
            aEmitter->mSystemCenter.y += 40;
            aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
        }
        

        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);
        aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEPOLE);
    }
}

void Zombie::DropNewsPaperGlasses()
{
    if (mZombieType != ZombieType::ZOMBIE_NEWSPAPER)   return;

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("anim_head1", aPosX, aPosY);
    }

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, PARTICLE_ZOMBIE_NEWSPAPER_HEAD);
    OverrideParticleColor(aParticle);
    OverrideParticleScale(aParticle);
    aParticle->OverrideImage("Head", IMAGE_BLANK);
}

void Zombie::DropBalloonPropeller()
{
    if (mZombieType != ZombieType::ZOMBIE_BALLOON)   return;

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("anim_head1", aPosX, aPosY);
    }

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, PARTICLE_ZOMBIE_BALLOON_HEAD);
    OverrideParticleColor(aParticle);
    OverrideParticleScale(aParticle);
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim && aParticle)
    {
        bool aExtraAdditiveDraw = false;
        Color aExtraAdditiveColor = Color::White;
        if (mMindControlled)
        {
            aExtraAdditiveColor = ZOMBIE_MINDCONTROLLED_COLOR;
            aExtraAdditiveDraw = true;
        }
        if (mChilledCounter > 0 || mIceTrapCounter > 0)
        {
            aExtraAdditiveColor = Color(75, 75, 255);
            aExtraAdditiveDraw = true;
        }

        aParticle->OverrideExtraAdditiveDraw(nullptr, aExtraAdditiveDraw);
        aParticle->OverrideExtraAdditiveColor(nullptr, aExtraAdditiveColor);
    }
    aParticle->OverrideImage("BalloonHead", IMAGE_BLANK);
}

void Zombie::DropPogoGlasses()
{
    if (mZombieType != ZombieType::ZOMBIE_POGO)   return;

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("anim_head1", aPosX, aPosY);
    }

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, PARTICLE_ZOMBIE_POGO_HEAD);
    if (aParticle)
    {
        for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
        {
            TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
            aEmitter->mSystemCenter.y += 21.0f + mAltitude;
            aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie) ;
        }

        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);
        aParticle->OverrideImage("Head", IMAGE_BLANK);
    }
}

void Zombie::DropPropeller(unsigned int theDamageFlags)
{
    if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) return;

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, PARTICLE_ZOMBIE_PAIL);
    OverrideParticleColor(aParticle);
    OverrideParticleScale(aParticle);
    aParticle->OverrideImage(nullptr, IMAGE_PROPELLER);
}

void Zombie::DropJackInTheBox()
{
    if (mZombieType != ZombieType::ZOMBIE_JACK_IN_THE_BOX)   return;

    StopZombieSound();
    PickRandomSpeed();
    //mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    ReanimShowPrefix("Zombie_jackbox_box", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("Zombie_jackbox_handle", RENDER_GROUP_HIDDEN);

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("Zombie_jackbox_box", aPosX, aPosY);
    }

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, PARTICLE_ZOMBIE_HEAD);
    if (aParticle)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim)
        {
            aParticle->OverrideExtraAdditiveDraw(nullptr, aBodyReanim->mEnableExtraAdditiveDraw);
            aParticle->OverrideExtraAdditiveColor(nullptr, aBodyReanim->mExtraAdditiveColor);
        }

        for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
        {
            TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
            aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
        }

        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);
        aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_JACKBOX_BOX);
    }
}

void Zombie::DropDiggerAxe()
{
    if (mZombieType != ZombieType::ZOMBIE_DIGGER)   return;

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("Zombie_digger_pickaxe", aPosX, aPosY);
    }

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, PARTICLE_ZOMBIE_HEAD);
    if (aParticle)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim)
        {
            aParticle->OverrideExtraAdditiveDraw(nullptr, aBodyReanim->mEnableExtraAdditiveDraw);
            aParticle->OverrideExtraAdditiveColor(nullptr, aBodyReanim->mExtraAdditiveColor);
        }

        for (TodListNode<ParticleEmitterID>* aNode = aParticle->mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
        {
            TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
            aEmitter->mSystemCenter.y -= 80 * (1 - mScaleZombie);
        }

        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);
        aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_DIGGER_PICKAXE);
    }
}

void Zombie::DropAllParticles(bool hasBody)
{
    DropJackInTheBox();
    DropDiggerAxe();
    DropZombiePole();
    DropFlag();
    DropShield(0u);
    if (hasBody)    DropArm(0u);
    DropHelm(0u);
    DropBalloonPropeller();
    DropPogoGlasses();
    if (hasBody)    DropHead(0u);
}
