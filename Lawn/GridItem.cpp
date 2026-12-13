#include "Board.h"
#include "GridItem.h"
#include "Challenge.h"
#include "ZenGarden.h"
#include "../LawnApp.h"
#include "SeedPacket.h"
#include "CursorObject.h"
#include "../Resources.h"
#include "MessageWidget.h"
#include "System/ReanimationLawn.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../SexyAppFramework/WidgetManager.h"
#include <cmath>
#include <vector>

using namespace Sexy;

// 修改器"显示血量"的字体与描边文字绘制(定义在 Zombie.cpp).
extern Font* ToolkitGetZombieHealthFont();
extern void ToolkitDrawZombieHealthString(Graphics* g, const SexyString& theText, int thePosX, int thePosY,
    DrawStringJustification theJustification, const Color& theColor);

// 2026-12-11 坟墓模式: 墓碑血量(普通植物 300 的 2 倍)的类外定义.
const int GridItem::GRAVE_STONE_MAX_HEALTH;

//0x44CFA0
GridItem::GridItem()
{
    mApp = (LawnApp*)gSexyAppBase;
    mPosX = 0.0f;
    mPosY = 0.0f;
    mBoard = mApp->mBoard;
    mGoalX = 0.0f;
    mGoalY = 0.0f;
    mGridItemType = GridItemType::GRIDITEM_NONE;
    mGridX = 0;
    mGridY = 0;
    mGridItemCounter = 0;
    mRenderOrder = 0;
    mDead = false;
    mGridItemReanimID = ReanimationID::REANIMATIONID_NULL;
    mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    mZombieType = ZombieType::ZOMBIE_INVALID;
    mSeedType = SeedType::SEED_NONE;
    mScaryPotType = ScaryPotType::SCARYPOT_NONE;
    mHighlighted = false;
    mTransparentCounter = 0;
    mSunCount = 0;
    mMotionTrailCount = 0;
}

//0x44D000
void GridItem::GridItemDie()
{
    mDead = true;
    
    Reanimation* aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
    if (aGridItemReanim)
    {
        aGridItemReanim->ReanimationDie();
        mGridItemReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    TodParticleSystem* aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);
    if (aGridItemParticle)
    {
        aGridItemParticle->ParticleSystemDie();
    }
}

//0x44D070
void GridItem::DrawGridItemOverlay(Graphics* g)
{
    if (mGridItemType == GridItemType::GRIDITEM_STINKY)
    {
        if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !mApp->mZenGarden->IsStinkyHighOnChocolate())
        {
            g->DrawImage(IMAGE_PLANTSPEECHBUBBLE, mPosX + 50.0f, mPosY - 36.0f);
            TodDrawImageScaledF(g, IMAGE_CHOCOLATE, mPosX + 63.0f, mPosY - 28.0f, 0.44f, 0.44f);
        }
    }
}

//0x44D140
void GridItem::DrawGridItem(Graphics* g)
{
    switch (mGridItemType)
    {
    case GridItemType::GRIDITEM_GRAVESTONE:         DrawGraveStone(g);                              return;
    case GridItemType::GRIDITEM_CRATER:             DrawCrater(g);                                  return;
    case GridItemType::GRIDITEM_LADDER:             DrawLadder(g);                                  return;
    case GridItemType::GRIDITEM_PORTAL_CIRCLE:                                                      break;
    case GridItemType::GRIDITEM_PORTAL_SQUARE:                                                      break;
    case GridItemType::GRIDITEM_ZEN_TOOL:                                                           break;
    case GridItemType::GRIDITEM_RAKE:                                                               break;
    case GridItemType::GRIDITEM_BRAIN:              g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);       return;
    case GridItemType::GRIDITEM_SCARY_POT:          DrawScaryPot(g);                                return;
    case GridItemType::GRIDITEM_SQUIRREL:           DrawSquirrel(g);                                return;
    case GridItemType::GRIDITEM_STINKY:             DrawStinky(g);                                  return;
    case GridItemType::GRIDITEM_IZOMBIE_BRAIN:      DrawIZombieBrain(g);                            return;
    default:                                        TOD_ASSERT();                                   break;
    }

    Reanimation* aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
    if (aGridItemReanim)
    {
        aGridItemReanim->Draw(g);
    }

    TodParticleSystem* aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);
    if (aGridItemParticle)
    {
        aGridItemParticle->Draw(g);
    }
}

//0x44D250
void GridItem::DrawIZombieBrain(Graphics* g)
{
    if (mGridItemState == GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED)
    {
        TodDrawImageScaledF(g, IMAGE_BRAIN, mPosX, mPosY + 20.0f, 1.0f, 0.25f);
        return;
    }

    if (mBoard->mAdvice->mDuration > 0 && mBoard->mHelpIndex == AdviceType::ADVICE_I_ZOMBIE_EAT_ALL_BRAINS)
    {
        Color aFlashingColor = GetFlashingColor(mBoard->mMainCounter, 75);
        g->SetColorizeImages(true);
        g->SetColor(aFlashingColor);
    }

    g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);


    if (mTransparentCounter > 0)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, ClampInt(mTransparentCounter * 3, 0, 255)));
        g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
        g->SetColorizeImages(false);
    }

    g->SetColorizeImages(false);
}

// 2026-12-11 坟墓模式: 墓碑贴图(Tombstones.jpg + Tombstones_.png alpha 掩码)是 5 列 x 4 行、
// 每格 86x91 的图集, 但每格墓碑在图格里的位置/大小并不一致(有的顶端是细长的十字架,
// 有的整体更小/更低), 所以路障/铁桶头饰要按当前图格的实际轮廓定位, 才能看起来"戴"在墓碑顶上.
// 下面三个表由 alpha 掩码逐格实测得到(坐标以图格左上角为原点):
//   sGraveCelTop       不透明像素的最高行(墓碑顶端)
//   sGraveCelWideTop   墓碑主体开始的行(忽略十字架等细长顶尖), 头饰底边坐在这一行
//   sGraveCelCenterX   不透明像素的水平中心
static const int sGraveCelTop[4][5] = {
    {  1, 10,  0,  1,  2 },
    { 25, 28, 36, 25, 23 },
    {  1, 10,  0,  1,  2 },
    { 11, 15,  7,  8,  8 },
};
static const int sGraveCelWideTop[4][5] = {
    {  5, 16, 18, 29, 10 },
    { 28, 34, 49, 34, 32 },
    {  5, 16, 18, 29, 10 },
    { 14, 20, 23, 34, 15 },
};
static const int sGraveCelCenterX[4][5] = {
    { 43, 43, 42, 45, 44 },
    { 43, 45, 44, 44, 47 },
    { 43, 43, 42, 45, 44 },
    { 43, 45, 44, 46, 47 },
};

// Match Plant::UpdateGraveBuster: the four-second countdown starts after landing.
static constexpr int GRAVE_BUSTER_TICKS = 400;
static constexpr int GRAVE_BREAK_TICKS = 60;
// Grave items do not otherwise use mGoalX. Keep the break animation in the
// existing serialized fields so the GridItem save layout remains unchanged.
static constexpr float GRAVE_SHATTER_MARKER = -12345.0f;

static int GraveEatenClip(int remaining, int duration, int height)
{
    return TodAnimateCurve(0, duration, ClampInt(duration - remaining, 0, duration),
        0, height - 24, TodCurves::CURVE_LINEAR);
}

struct GraveFragmentSpan
{
    int x, y, width, height, fragment;
};

// Shapes do not change during the animation. Cache the joined strips so the
// trigonometry and crack segmentation are performed only on a cache miss.
static const std::vector<GraveFragmentSpan>& GetGraveFragmentSpans(int width, int height, int seed)
{
    struct Pattern
    {
        int width = -1, height = -1, seed = -1;
        std::vector<GraveFragmentSpan> spans;
    };
    static Pattern patterns[32];
    static unsigned int nextPattern = 0;
    for (const Pattern& pattern : patterns)
        if (pattern.width == width && pattern.height == height && pattern.seed == seed)
            return pattern.spans;

    Pattern& pattern = patterns[nextPattern++ % 32];
    pattern.width = width;
    pattern.height = height;
    pattern.seed = seed;
    pattern.spans.clear();
    if (width <= 0 || height <= 0)
        return pattern.spans;

    const int stripSize = 3;
    const float phaseX = (seed % 29) * 0.21f;
    const float phaseY = (seed % 23) * 0.27f;
    std::vector<int> warpY(width);
    for (int x = 0; x < width; x++)
        warpY[x] = (int)(6.0f * std::sin(x * 0.13f + phaseY) + 3.0f * std::sin(x * 0.34f + phaseX));

    std::vector<size_t> previous, current;
    for (int top = 0; top < height; top += stripSize)
    {
        const int stripHeight = min(stripSize, height - top);
        const int warpX = (int)(7.0f * std::sin(top * 0.105f + phaseX) + 3.0f * std::sin(top * 0.31f + phaseY));
        auto fragmentAt = [&](int x) {
            int col = ClampInt((x + warpX) * 3 / width, 0, 2);
            int row = ClampInt((top + warpY[x]) * 4 / height, 0, 3);
            return row * 3 + col;
        };
        current.clear();
        for (int start = 0; start < width; )
        {
            const int fragment = fragmentAt(start);
            int end = min(start + stripSize, width);
            while (end < width && fragmentAt(end) == fragment)
                end = min(end + stripSize, width);

            // Merge directly adjacent strips when their fragment and bounds match.
            size_t index = pattern.spans.size();
            for (size_t oldIndex : previous)
            {
                GraveFragmentSpan& old = pattern.spans[oldIndex];
                if (old.x == start && old.width == end - start && old.fragment == fragment && old.y + old.height == top)
                {
                    old.height += stripHeight;
                    index = oldIndex;
                    break;
                }
            }
            if (index == pattern.spans.size())
                pattern.spans.push_back({start, top, end - start, stripHeight, fragment});
            current.push_back(index);
            start = end;
        }
        previous.swap(current);
    }
    return pattern.spans;
}

//0x44D3A0
void GridItem::DrawGraveStone(Graphics* g)
{
    if (mGridItemCounter <= 0)
        return;

    int aHeightPosition = TodAnimateCurve(0, 100, mGridItemCounter, 1000, 0, TodCurves::CURVE_EASE_IN_OUT);
    int aGridCelLook = mBoard->mGridCelLook[mGridX][mGridY];
    int aGridCelOffsetX = mBoard->mGridCelOffset[mGridX][mGridY][0];
    int aGridCelOffsetY = mBoard->mGridCelOffset[mGridX][mGridY][1];
    int aCelWidth = IMAGE_TOMBSTONES->GetCelWidth();
    int aCelHeight = IMAGE_TOMBSTONES->GetCelHeight();
    int aGraveCol = aGridCelLook % 5;
    int aGraveRow;
    if (mGridY == 0)
    {
        aGraveRow = 1;
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_GRAVESTONE_SPECIAL)
    {
        aGraveRow = 0;
    }
    else
    {
        aGraveRow = 2 + aGridCelLook % 2;
    }

    int aVisibleHeight = TodAnimateCurve(0, 1000, aHeightPosition, aCelHeight, 0, TodCurves::CURVE_EASE_IN_OUT);
    int aExtraBottomClip = TodAnimateCurve(0, 50, aHeightPosition, 0, 14, TodCurves::CURVE_EASE_IN_OUT);
    int aVisibleHeightDirt = TodAnimateCurve(500, 1000, aHeightPosition, aCelHeight, 0, TodCurves::CURVE_EASE_IN_OUT);
    int aExtraTopClip = 0;
    Plant* aPlant = mBoard->GetTopPlantAt(mGridX, mGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
    if (aPlant && aPlant->mState == PlantState::STATE_GRAVEBUSTER_EATING)
    {
        aExtraTopClip = TodAnimateCurveFloat(400, 0, aPlant->mStateCountdown, 10.0f, 40.0f, TodCurves::CURVE_LINEAR);
    }

    // 2026-12-11 坟墓模式: 墓碑被摧毁时的"被啃食"动画 —— 顶端逐渐被啃掉, 最后碎成土块.
    // 用墓碑吞噬者吃墓碑的动画节奏(啃掉顶部 + 碎石飞溅); 带墓碑吞噬者时动画更慢更完整.
    const bool aShattering = mGridItemState == GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN &&
        mGoalX == GRAVE_SHATTER_MARKER;
    if (mGridItemState == GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN && !aShattering)
    {
        int duration = mGridItemReanimID == ReanimationID::REANIMATIONID_NULL ? GRAVE_BREAK_TICKS : GRAVE_BUSTER_TICKS;
        aExtraTopClip = GraveEatenClip(mSunCount, duration, aCelHeight);
    }

    Rect aSrcRect(aCelWidth * aGraveCol, aCelHeight * aGraveRow + aExtraTopClip, aCelWidth, aVisibleHeight - aExtraBottomClip - aExtraTopClip);
    Rect aSrcRectDirt(aCelWidth * aGraveCol, aCelHeight * aGraveRow, aCelWidth, aVisibleHeightDirt);
    int x = mBoard->GridToPixelX(mGridX, mGridY) + aGridCelOffsetX - 4;
    int y = mBoard->GridToPixelY(mGridX, mGridY) + aCelHeight + aGridCelOffsetY - 9;

    // 2026-12-11 坟墓模式: 墓碑使用魅惑僵尸的紫色(先正片叠底, 再额外叠加一次);
    // 路障/铁桶坟墓会在墓碑顶部再顶一个路障/铁桶头饰.
    bool aGraveModeCharmed = mApp != nullptr && mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE &&
        (mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE ||
         mZombieType == ZombieType::ZOMBIE_PAIL);
    int aGraveTopY = y - aVisibleHeight + aExtraTopClip;

    Color anOldColor = g->GetColor();
    bool anOldColorize = g->GetColorizeImages();
    int anOldDrawMode = g->GetDrawMode();

    if (aGraveModeCharmed)
    {
        g->SetColorizeImages(true);
        g->SetColor(ZOMBIE_MINDCONTROLLED_COLOR);
    }
    if (aShattering)
    {
        // Draw pieces cut from the complete, currently visible grave sprite.
        // Every piece begins in its original place and moves away at impact.
        const int aElapsed = GRAVE_BREAK_TICKS - ClampInt(mSunCount, 0, GRAVE_BREAK_TICKS);
        const int aAlpha = ClampInt((GRAVE_BREAK_TICKS - aElapsed) * 255 / 30, 0, 255);
        g->SetColorizeImages(true);
        const Color aTint = aGraveModeCharmed ? ZOMBIE_MINDCONTROLLED_COLOR : Color::White;
        g->SetColor(Color(aTint.mRed, aTint.mGreen, aTint.mBlue, aAlpha));
        const int aHeight = max(0, aSrcRect.mHeight);
        const int aSeed = mGridX * 37 + mGridY * 71 + aGridCelLook * 19;
        // Shared boundaries keep the original image whole before the pieces move.
        const std::vector<GraveFragmentSpan>& aSpans = GetGraveFragmentSpans(aCelWidth, aHeight, aSeed);
        for (const GraveFragmentSpan& aSpan : aSpans)
        {
            const int aRow = aSpan.fragment / 3;
            const int aCol = aSpan.fragment % 3;
            const int aVariation = (aSeed + aSpan.fragment * 13) % 7 - 3;
            const int aDriftX = ((aCol - 1) * 5 + aVariation) * aElapsed / 10;
            const int aDriftY = -(5 - aRow + (aVariation > 0 ? 1 : 0)) * aElapsed / 6 +
                aElapsed * aElapsed / 100;
            Rect aPiece(aSrcRect.mX + aSpan.x, aSrcRect.mY + aSpan.y, aSpan.width, aSpan.height);
            g->DrawImage(IMAGE_TOMBSTONES, x + aSpan.x + aDriftX, aGraveTopY + aSpan.y + aDriftY, aPiece);
            if (aGraveModeCharmed)
            {
                g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
                g->DrawImage(IMAGE_TOMBSTONES, x + aSpan.x + aDriftX, aGraveTopY + aSpan.y + aDriftY, aPiece);
                g->SetDrawMode(anOldDrawMode);
            }
        }
        g->SetColorizeImages(anOldColorize);
        g->SetColor(anOldColor);
    }
    else
    {
        g->DrawImage(IMAGE_TOMBSTONES, x, aGraveTopY, aSrcRect);
    }
    if (aGraveModeCharmed && !aShattering)
    {
        // 与魅惑僵尸完全一致的"正片叠底 + 额外叠加"紫色.
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->DrawImage(IMAGE_TOMBSTONES, x, aGraveTopY, aSrcRect);
        g->SetDrawMode(anOldDrawMode);
        g->SetColorizeImages(anOldColorize);
        g->SetColor(anOldColor);
    }
    g->DrawImage(IMAGE_TOMBSTONE_MOUNDS, x, y - aVisibleHeightDirt, aSrcRectDirt);

    if (aGraveModeCharmed && !aShattering && mZombieType != ZombieType::ZOMBIE_NORMAL && aExtraTopClip <= 0)
    {
        Image* aHelmetImage = mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE ?
            IMAGE_REANIM_ZOMBIE_CONE1 : IMAGE_REANIM_ZOMBIE_BUCKET1;
        const float aHelmetScale = 0.8f;
        // 头饰图片里"与墓碑顶端接触"的位置(路障底座 / 铁桶桶底)及该处的水平中心(图片像素).
        const bool aIsCone = mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE;
        const float aHelmetAnchorX = aIsCone ? 34.0f : 30.0f;
        const float aHelmetAnchorY = aIsCone ? 53.0f : 47.0f;
        // 头饰底边略微压进墓碑顶部, 看起来是"套/戴"在墓碑上.
        const float aHelmetSink = 5.0f;

        int aVisibleBottomRow = aVisibleHeight - aExtraBottomClip - 1;
        int aStoneTopRow = sGraveCelTop[aGraveRow][aGraveCol];
        if (aVisibleBottomRow >= aStoneTopRow)
        {
            // 墓碑还没完全升出地面时, 头饰先坐在露出来的墓碑尖顶上;
            // 完全升好后落到墓碑主体顶部(带十字架的墓碑不会出现帽子悬在十字架尖端的情况).
            int aContactRow = sGraveCelWideTop[aGraveRow][aGraveCol];
            if (aContactRow > aVisibleBottomRow)
                aContactRow = aStoneTopRow;

            float aHelmetX = (float)(x + sGraveCelCenterX[aGraveRow][aGraveCol]) - aHelmetAnchorX * aHelmetScale;
            float aHelmetY = (float)(aGraveTopY + aContactRow) + aHelmetSink - aHelmetAnchorY * aHelmetScale;
            // 2026-12-11 用户要求: 头饰加上紫色, 且要和"魅惑的路障/铁桶僵尸"头顶的颜色一致.
            // 魅惑僵尸的 reanim 画法是: 贴图先用 ZOMBIE_MINDCONTROLLED_COLOR 正片叠底画一遍,
            // 再以同色 ADDITIVE 叠加一遍; 这里用完全相同的两次绘制, 颜色与魅惑僵尸的头饰一致.
            g->SetColorizeImages(true);
            g->SetColor(ZOMBIE_MINDCONTROLLED_COLOR);
            TodDrawImageScaledF(g, aHelmetImage, aHelmetX, aHelmetY, aHelmetScale, aHelmetScale);
            g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
            TodDrawImageScaledF(g, aHelmetImage, aHelmetX, aHelmetY, aHelmetScale, aHelmetScale);
            g->SetDrawMode(anOldDrawMode);
            g->SetColorizeImages(anOldColorize);
            g->SetColor(anOldColor);
        }
    }

    // 2026-12-12 用户要求: 墓碑既然按植物处理, 修改器"显示血量"打开时也要显示墓碑血量;
    // 但只在鼠标指到这个墓碑上时才显示(和植物血量一样是"悬停才显示"的效果).
    bool aGraveHovered = false;
    if (mApp != nullptr && mApp->mWidgetManager != nullptr)
    {
        int aMouseX = mApp->mWidgetManager->mLastMouseX - mBoard->mX - mApp->mDDInterface->mWideScreenOffsetX;
        int aMouseY = mApp->mWidgetManager->mLastMouseY - mBoard->mY - mApp->mDDInterface->mWideScreenOffsetY;
        Rect aGraveRect = mBoard->GetGraveStoneRect(this);
        aGraveHovered = aMouseX >= aGraveRect.mX && aMouseX < aGraveRect.mX + aGraveRect.mWidth &&
            aMouseY >= aGraveRect.mY && aMouseY < aGraveRect.mY + aGraveRect.mHeight;
    }
    if (aGraveModeCharmed && aGraveHovered && (gPvzToolkitBridge.flags & TK_CHEAT_SHOW_HEALTH) != 0 &&
        mGridItemState != GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN)
    {
        int aHealth = GraveStoneGetHealth();
        if (aHealth < 0)
            aHealth = 0;
        if (aHealth > GRAVE_STONE_MAX_HEALTH)
            aHealth = GRAVE_STONE_MAX_HEALTH;
        float aPercent = (float)aHealth / (float)GRAVE_STONE_MAX_HEALTH;

        Color aFillColor(75, 255, 75);
        if (aPercent <= 1.0f / 3.0f)
            aFillColor = Color(255, 75, 75);
        else if (aPercent <= 2.0f / 3.0f)
            aFillColor = Color(255, 255, 75);

        int aBarX = x + aCelWidth / 2 - 20;
        int aBarY = aGraveTopY - 12;
        g->SetColor(Color(40, 40, 40));
        g->FillRect(aBarX, aBarY, 40, 4);
        g->SetColor(aFillColor);
        g->FillRect(aBarX + 1, aBarY + 1, (int)(38.0f * aPercent), 2);

        g->SetFont(ToolkitGetZombieHealthFont());
        SexyString aHealthText = StrFormat(_S("%d"), aHealth);
        ToolkitDrawZombieHealthString(g, aHealthText, aBarX + 20, aBarY - 2,
            DrawStringJustification::DS_ALIGN_CENTER, Color::Black);
        ToolkitDrawZombieHealthString(g, aHealthText, aBarX + 19, aBarY - 3,
            DrawStringJustification::DS_ALIGN_CENTER, Color::Black);
        ToolkitDrawZombieHealthString(g, aHealthText, aBarX + 21, aBarY - 1,
            DrawStringJustification::DS_ALIGN_CENTER, Color::Black);
        ToolkitDrawZombieHealthString(g, aHealthText, aBarX + 20, aBarY - 2,
            DrawStringJustification::DS_ALIGN_CENTER, Color::White);
    }
}

//0x44D690
void GridItem::DrawStinky(Graphics* g)
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(mGridItemReanimID);
    float aOriginalTime = aStinkyReanim->mAnimTime;
    for (int i = mMotionTrailCount - 1; i >= 0; i--)
    {
        if (i % 2)
        {
            MotionTrailFrame& aFrame = mMotionTrailFrames[i];
            float aDiffX = aFrame.mPosX - mPosX;
            float aDiffY = aFrame.mPosY - mPosY;

            int anAlpha = TodAnimateCurve(0, 11, i, 64, 16, TodCurves::CURVE_LINEAR);
            g->SetColor(Color(255, 255, 255, anAlpha));
            g->SetColorizeImages(true);
            aStinkyReanim->mAnimTime = aFrame.mAnimTime;

            g->mTransX += aDiffX;
            g->mTransY += aDiffY;
            aStinkyReanim->Draw(g);

            g->SetColorizeImages(false);
            g->mTransX -= aDiffX;
            g->mTransY -= aDiffY;
        }
    }
    aStinkyReanim->mAnimTime = aOriginalTime;

    if (mGridItemType == GridItemType::GRIDITEM_STINKY && mHighlighted)
    {
        aStinkyReanim->mEnableExtraAdditiveDraw = true;
        aStinkyReanim->mExtraAdditiveColor = Color(255, 255, 255, 196);
    }
    aStinkyReanim->Draw(g);
    aStinkyReanim->mEnableExtraAdditiveDraw = false;
}

//0x44D860
void GridItem::DrawCrater(Graphics* g)
{
    float aXPos = mBoard->GridToPixelX(mGridX, mGridY) - 8.0f;
    float aYPos = mBoard->GridToPixelY(mGridX, mGridY) + 40.0f;
    if (mGridItemCounter < 25)
    {
        int anAlpha = TodAnimateCurve(25, 0, mGridItemCounter, 255, 0, TodCurves::CURVE_LINEAR);
        g->SetColor(Color(255, 255, 255, anAlpha));
        g->SetColorizeImages(true);
    }

    bool fading = mGridItemCounter < 9000;
    Image* aImage = IMAGE_CRATER;
    int aCelCol = 0;

    if (mBoard->IsPoolSquare(mGridX, mGridY))
    {
        if (mBoard->StageIsNight())
        {
            aImage = IMAGE_CRATER_WATER_NIGHT;
        }
        else
        {
            aImage = IMAGE_CRATER_WATER_DAY;
        }

        if (fading)
        {
            aCelCol = 1;
        }

        float aPos = mGridY * PI + mGridX * PI * 0.25f;
        float aTime = mBoard->mMainCounter * PI * 2.0f / 200.0f;
        aYPos += sin(aPos + aTime) * 2.0f;
    }
    else if (mBoard->StageHasRoof())
    {
        if (mGridX < 5)
        {
            aImage = IMAGE_CRATER_ROOF_LEFT;
            aXPos += 16.0f;
            aYPos += -16.0f;
        }
        else
        {
            aImage = IMAGE_CRATER_ROOF_CENTER;
            aXPos += 18.0f;
            aYPos += -9.0f;
        }

        if (fading)
        {
            aCelCol = 1;
        }
    }
    else if (mBoard->StageIsNight())
    {
        aCelCol = 1;
        if (fading)
        {
            aImage = IMAGE_CRATER_FADING;
        }
    }
    else if (fading)
    {
        aImage = IMAGE_CRATER_FADING;
    }


    TodDrawImageCelF(g, aImage, aXPos, aYPos, aCelCol, 0);
    g->SetColorizeImages(false);
}

//0x44DB00
void GridItem::DrawScaryPot(Graphics* g)
{
    int aImageCol = (int)mGridItemState - (int)GridItemState::GRIDITEM_STATE_SCARY_POT_QUESTION;
    TOD_ASSERT(aImageCol >= 0 && aImageCol < 3);

    int aXPos = mBoard->GridToPixelX(mGridX, mGridY) - 5;
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY) - 15;
    TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW2, aXPos - 5.0f, aYPos + 72.0f, 0, 1.3f, 1.3f);

    g->PushState();
    if (mTransparentCounter > 0 || (gPvzToolkitBridge.flags & TK_CHEAT_SEE_VASE))
    {
        g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 0);

        g->PushState();
        if (mScaryPotType == ScaryPotType::SCARYPOT_SEED)
        {
            g->mScaleX = 0.7f;
            g->mScaleY = 0.7f;
            DrawSeedPacket(g, aXPos + 23.0f, aYPos + 33.0f, mSeedType, SeedType::SEED_NONE, 0.0f, 255, false, false);
        }
        else if (mScaryPotType == ScaryPotType::SCARYPOT_ZOMBIE)
        {
            g->mScaleX = 0.4f;
            g->mScaleY = 0.4f;
            float aOffsetX = 6.0f;
            float aOffsetY = 19.0f;
            if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
            {
                g->mScaleX = 0.4f;
                g->mScaleY = 0.4f;
                aOffsetX = 1.0f;
                aOffsetY = 16.0f;
            }
            if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR)
            {
                g->mScaleX = 0.3f;
                g->mScaleY = 0.3f;
                aOffsetX += 9.0f;
                aOffsetY += 7.0f;
            }

            float scale = ReanimatorCacheGetDisplayScale();

            g->mScaleX /= scale;
            g->mScaleY /= scale;

            mApp->mReanimatorCache->DrawCachedZombie(g, aXPos + aOffsetX, aYPos + aOffsetY, mZombieType);
        }
        else if (mScaryPotType == ScaryPotType::SCARYPOT_SUN)
        {
            int aSuns = mBoard->mChallenge->ScaryPotterCountSunInPot(this);

            Reanimation aReanim;
            aReanim.ReanimationInitializeType(0.0f, 0.0f, ReanimationType::REANIM_SUN);
            aReanim.OverrideScale(0.5f, 0.5f);

            for (int i = 0; i < aSuns; i++)
            {
                float aOffsetX = 42.0f;
                float aOffsetY = 62.0f;
                switch (i)
                {
                case 1:     aOffsetX += 3.0f;       aOffsetY -= 20.0f;          break;
                case 2:     aOffsetX -= 6.0f;       aOffsetY -= 10.0f;          break;
                case 3:     aOffsetX += 6.0f;       aOffsetY -= 5.0f;           break;
                case 4:     aOffsetX += 5.0f;       aOffsetY -= 15.0f;          break;
                }

                aReanim.SetPosition(aXPos + aOffsetX, aYPos + aOffsetY);
                aReanim.Draw(g);
            }
        }
        g->PopState();

        int aAlpha = TodAnimateCurve(0, 50, mTransparentCounter, 255, 58, TodCurves::CURVE_LINEAR);
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, aAlpha));
    }

    g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 1);
    if (!mBoard->mPaused && mHighlighted)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);
        if (mTransparentCounter == 0)
        {
            g->SetColor(Color(255, 255, 255, 196));
        }
        g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 1);
    }

    g->PopState();
}

//0x44DFD0
void GridItem::DrawLadder(Graphics* g)
{
    int aXPos = mBoard->GridToPixelX(mGridX, mGridY);
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY);
    TodDrawImageScaledF(g, IMAGE_REANIM_ZOMBIE_LADDER_5, aXPos + 25.0f, aYPos - 4.0f, 0.8f, 0.8f);
}

void GridItem::DrawSquirrel(Graphics* g)
{
    int aXPos = mBoard->GridToPixelX(mGridX, mGridY);
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY);
    if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_PEEKING)
    {
        aYPos += TodAnimateCurve(50, 0, mGridItemCounter, 0, -40, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_UP)
    {
        aYPos += TodAnimateCurve(50, 0, mGridItemCounter, 100, 0, TodCurves::CURVE_EASE_IN);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_DOWN)
    {
        aYPos += TodAnimateCurve(50, 0, mGridItemCounter, -100, 0, TodCurves::CURVE_EASE_IN);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_LEFT)
    {
        aXPos += TodAnimateCurve(50, 0, mGridItemCounter, 80, 0, TodCurves::CURVE_EASE_IN);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT)
    {
        aXPos += TodAnimateCurve(50, 0, mGridItemCounter, -80, 0, TodCurves::CURVE_EASE_IN);
    }

    if(IMAGE_SQUIRREL!=0) // no need to render nothing
        g->DrawImage(IMAGE_SQUIRREL, aXPos, aYPos);
}

//0x44E090
void GridItem::AddGraveStoneParticles()
{
    int aXOffset = mBoard->mGridCelOffset[mGridX][mGridY][0];
    int aYOffset = mBoard->mGridCelOffset[mGridX][mGridY][1];
    int aXPos = mBoard->GridToPixelX(mGridX, mGridY) + 14 + aXOffset;
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY) + 78 + aYOffset;
    mApp->AddTodParticle(aXPos, aYPos, mRenderOrder + 1, ParticleEffect::PARTICLE_GRAVE_STONE_RISE);
    mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
}

// 2026-12-11 坟墓模式: 墓碑按 "植物" 处理, 血量 = 普通植物 300 x 2 = 600.
// GridItem 结构体不能改大小(存档是结构体裸拷贝), 所以借用墓碑本来用不到的 mSeedType 字段存血量.
int GridItem::GraveStoneGetHealth()
{
    return (int)mSeedType;
}

void GridItem::GraveStoneSetHealth(int theHealth)
{
    mSeedType = (SeedType)theHealth;
}

bool GridItem::GraveStoneIsIntact()
{
    return !mDead && mGridItemType == GridItemType::GRIDITEM_GRAVESTONE &&
        mGridItemState != GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN;
}

// 墓碑开始播放"被啃食/碎裂"动画: 顶端逐渐被啃掉, 定时飞溅土块, 结束后 GridItemDie.
//  - 带墓碑吞噬者(卡片): 动画更长, 并生成墓碑吞噬者的原版啃食动画(REANIM_GRAVE_BUSTER);
//  - 被巨人/冰车/倭瓜/子弹/僵尸啃食摧毁: 用较短的碎裂动画(同样保留"被吃掉"的观感).
void GridItem::GraveStoneStartEaten(bool theWithGraveBusterReanim)
{
    if (mDead || mGridItemType != GridItemType::GRIDITEM_GRAVESTONE ||
        mGridItemState == GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN)
        return;

    mGridItemState = GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN;
    mSunCount = GRAVE_BREAK_TICKS;

    int aXOffset = mBoard->mGridCelOffset[mGridX][mGridY][0];
    int aYOffset = mBoard->mGridCelOffset[mGridX][mGridY][1];
    int aCellX = mBoard->GridToPixelX(mGridX, mGridY) + aXOffset;
    int aCellY = mBoard->GridToPixelY(mGridX, mGridY) + aYOffset;

    if (theWithGraveBusterReanim)
    {
        // Finish emergence before chewing so the stone and its eater share one baseline.
        mGridItemCounter = 100;
        Reanimation* aReanim = mApp->AddReanimation((float)aCellX, (float)(aCellY - 40), mRenderOrder + 3,
            ReanimationType::REANIM_GRAVE_BUSTER);
        if (aReanim != nullptr)
        {
            aReanim->PlayReanim("anim_land", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, RandRangeFloat(10.0f, 15.0f));
            mGridItemReanimID = mApp->ReanimationGetID(aReanim);
            mSunCount = GRAVE_BUSTER_TICKS;
        }
        mApp->PlayFoley(FoleyType::FOLEY_GRAVEBUSTERCHOMP);
    }
    else
    {
        mApp->AddTodParticle(aCellX + 40, aCellY - 30, mRenderOrder + 2, ParticleEffect::PARTICLE_GRAVE_BUSTER);
        mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
    }
}

// 墓碑受到"植物伤害"(僵尸啃食/机枪僵尸子弹/倭瓜等); 血量归零后播放碎裂动画.
void GridItem::GraveStoneDamage(int theDamage)
{
    if (!GraveStoneIsIntact())
        return;

    int aHealth = GraveStoneGetHealth();
    if (aHealth <= 0)
        aHealth = GRAVE_STONE_MAX_HEALTH;
    aHealth -= max(theDamage, 0);
    GraveStoneSetHealth(aHealth);

    if (aHealth <= 0)
    {
        GraveStoneStartEaten(false);
    }
}

// 2026-12-11 坟墓模式: 墓碑被巨人砸碎 / 冰车撞断 / 倭瓜砸毁时, 播放"被啃食"碎裂动画.
void GridItem::BreakGraveStone(bool theShatter, bool theVehicleImpact)
{
    if (!theShatter)
    {
        GraveStoneStartEaten(false);
        return;
    }
    if (!GraveStoneIsIntact())
        return;

    mGridItemState = GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN;
    mSunCount = GRAVE_BREAK_TICKS;
    mGoalX = GRAVE_SHATTER_MARKER;
    int x = mBoard->GridToPixelX(mGridX, mGridY) + mBoard->mGridCelOffset[mGridX][mGridY][0] + 40;
    int y = mBoard->GridToPixelY(mGridX, mGridY) + mBoard->mGridCelOffset[mGridX][mGridY][1] + 40;
    mApp->AddTodParticle(x, y, mRenderOrder + 2, ParticleEffect::PARTICLE_GRAVE_BUSTER_DIE);
    mApp->PlayFoley(theVehicleImpact ? FoleyType::FOLEY_VASE_BREAKING : FoleyType::FOLEY_GRAVESTONE_RUMBLE);
}

//0x44E1B0
void GridItem::OpenPortal()
{
    float aXPos = mGridX * 80.0f - 6.0f;
    float aYPos = mBoard->GridToPixelY(0, mGridY) - 65.0f;
    Reanimation* aPortalReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
    if (aPortalReanim == nullptr)
    {
        ReanimationType aReanimType = ReanimationType::REANIM_PORTAL_CIRCLE;//
        if (mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
        {
            aYPos += 25.0f;
            aXPos -= 4.0f;
            aReanimType = ReanimationType::REANIM_PORTAL_SQUARE;
        }
        aPortalReanim = mApp->AddReanimation(aXPos, aYPos, 0, aReanimType);
        aPortalReanim->mIsAttachment = true;
        mGridItemReanimID = mApp->ReanimationGetID(aPortalReanim);
    }
    else
    {
        aPortalReanim->SetPosition(aXPos, aYPos);
    }

    TodParticleSystem* aPortalParticle = mApp->ParticleTryToGet(mGridItemParticleID);
    if (aPortalParticle)
    {
        aPortalParticle->ParticleSystemDie();
        mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    }

    aPortalReanim->PlayReanim("anim_appear", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_PORTAL);
}

//0x44E360
void GridItem::ClosePortal()
{
    Reanimation* aPortalReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
    if (aPortalReanim)
    {
        aPortalReanim->PlayReanim("anim_dissapear", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f); // Originally: "anim_disappear" (It have a typo on the reanim)
    }

    TodParticleSystem* aPortalParticle = mApp->ParticleTryToGet(mGridItemParticleID);
    if (aPortalParticle)
    {
        aPortalParticle->ParticleSystemDie();
        mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    }

    mGridItemState = GridItemState::GRIDITEM_STATE_PORTAL_CLOSED;
}

bool GridItem::IsOpenPortal()
{
	return mGridItemState != GridItemState::GRIDITEM_STATE_PORTAL_CLOSED && 
		(mGridItemType == GridItemType::GRIDITEM_PORTAL_CIRCLE || mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE);
}

//0x44E400
void GridItem::UpdatePortal()
{
    Reanimation* aPortalReanim = mApp->ReanimationGet(mGridItemReanimID);
    if (mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)
    {
        if (aPortalReanim->mLoopCount > 0)
        {
            GridItemDie();
        }
    }
    else if (aPortalReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aPortalReanim->mLoopCount > 0)
    {
        aPortalReanim->PlayReanim("anim_pulse", ReanimLoopType::REANIM_LOOP, 0, 12.0f);

        ParticleEffect aEffect = ParticleEffect::PARTICLE_PORTAL_CIRCLE;
        float aXPos = mGridX * 80.0f + 13.0f;
        float aYPos = mBoard->GridToPixelY(0, mGridY) - 39.0f;
        if (mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
        {
            aEffect = ParticleEffect::PARTICLE_PORTAL_SQUARE;
            aXPos -= 8.0f;
            aYPos += 15.0f;
        }

        TodParticleSystem* aParticle = mApp->AddTodParticle(aXPos, aYPos, 0, aEffect);
        mGridItemParticleID = mApp->ParticleGetID(aParticle);
    }
}

//0x44E520
void GridItem::UpdateScaryPot()
{
    if (mApp->mTodCheatKeys && mApp->mWidgetManager->mKeyDown[(int)KeyCode::KEYCODE_SHIFT])
    {
        if (mTransparentCounter < 50)
        {
            mTransparentCounter++;
        }
        return;
    }

    Plant* aPlant = nullptr;
    while (mBoard->IteratePlants(aPlant))
    {
        if (aPlant->mSeedType == SeedType::SEED_PLANTERN && !aPlant->NotOnGround() && aPlant->mBurnedCounter == -1)
        {
            int aDiffX = abs(aPlant->mPlantCol - mGridX);
            int aDiffY = abs(aPlant->mRow - mGridY);
            if (max(aDiffX, aDiffY) <= 1)
            {
                if (mTransparentCounter < 50)
                {
                    mTransparentCounter++;
                }
                return;
            }
        }
    }

    if (mTransparentCounter > 0)
    {
        mTransparentCounter--;
    }
}

void GridItem::UpdateBrain()
{
    if (mGridItemState == GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED)
    {
        mGridItemCounter--;
        if (mGridItemCounter <= 0)
        {
            GridItemDie();
        }
    }

    if (mTransparentCounter > 0)
    {
        mTransparentCounter--;
    }
}

//0x44E5E0
void GridItem::Update()
{
    Reanimation* aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
    // The free-standing Grave Buster is already advanced by the effect system.
    if (aGridItemReanim && mGridItemState != GRIDITEM_STATE_GRAVESTONE_EATEN)
    {
        aGridItemReanim->Update();
    }

    TodParticleSystem* aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);
    if (aGridItemParticle)
    {
        aGridItemParticle->Update();
    }

    if (mGridItemType == GridItemType::GRIDITEM_PORTAL_CIRCLE || mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
    {
        UpdatePortal();
    }
    if (mGridItemType == GridItemType::GRIDITEM_SCARY_POT)
    {
        UpdateScaryPot();
    }
    if (mGridItemType == GridItemType::GRIDITEM_RAKE)
    {
        UpdateRake();
    }
    if (mGridItemType == GridItemType::GRIDITEM_IZOMBIE_BRAIN)
    {
        UpdateBrain();
    }

    // 2026-12-11 坟墓模式: 墓碑作为可被啃食的"植物"对象.
    if (mGridItemType == GridItemType::GRIDITEM_GRAVESTONE &&
        mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_GRAVE)
    {
        if (mGridItemState == GridItemState::GRIDITEM_STATE_GRAVESTONE_EATEN)
        {
            if (aGridItemReanim && aGridItemReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD)
            {
                if (aGridItemReanim->mLoopCount > 0)
                    aGridItemReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 10, 12.0f);
                return;
            }
            // 被啃食/碎裂动画: 每 15 帧飞溅一次土块, 播完才真正销毁.
            if (mSunCount > 0)
                mSunCount--;
            if (aGridItemReanim)
            {
                int x = mBoard->GridToPixelX(mGridX, mGridY) + mBoard->mGridCelOffset[mGridX][mGridY][0];
                int y = mBoard->GridToPixelY(mGridX, mGridY) + mBoard->mGridCelOffset[mGridX][mGridY][1];
                int clip = GraveEatenClip(mSunCount, GRAVE_BUSTER_TICKS, IMAGE_TOMBSTONES->GetCelHeight());
                aGridItemReanim->SetPosition((float)x, (float)(y - 40 + clip));
            }
            if (mGoalX != GRAVE_SHATTER_MARKER && mSunCount > 0 && mSunCount % 15 == 0)
            {
                int aXOffset = mBoard->mGridCelOffset[mGridX][mGridY][0];
                int aYOffset = mBoard->mGridCelOffset[mGridX][mGridY][1];
                int aXPos = mBoard->GridToPixelX(mGridX, mGridY) + aXOffset + 40;
                // 2026-12-12 用户反馈"粒子效果显示在上方、错位": 对齐原版墓碑吞噬者的粒子位置(格子中线附近),
                // 即植物 mY + 40(Plant::UpdateGraveBuster 里的 AddAttachedParticle(mX+40, mY+40)).
                int aYPos = mBoard->GridToPixelY(mGridX, mGridY) + aYOffset + 40;
                mApp->AddTodParticle(aXPos, aYPos, mRenderOrder + 2, ParticleEffect::PARTICLE_GRAVE_BUSTER_DIE);
            }
            if (mSunCount <= 0)
            {
                int aXOffset = mBoard->mGridCelOffset[mGridX][mGridY][0];
                int aYOffset = mBoard->mGridCelOffset[mGridX][mGridY][1];
                int aXPos = mBoard->GridToPixelX(mGridX, mGridY) + aXOffset + 40;
                int aYPos = mBoard->GridToPixelY(mGridX, mGridY) + aYOffset + 40;
                mApp->AddTodParticle(aXPos, aYPos, mRenderOrder + 2, ParticleEffect::PARTICLE_GRAVE_BUSTER_DIE);
                GridItemDie();
            }
        }
        else if (GraveStoneGetHealth() <= 0)
        {
            // 刚生成/读档进来的墓碑: 初始化血量(旧存档里该字段是 0).
            GraveStoneSetHealth(GRAVE_STONE_MAX_HEALTH);
        }
    }
}

//0x44E6A0
Zombie* GridItem::RakeFindZombie()
{
    Rect aRakeRect(mPosX, mPosY, 63, 80);

    Zombie* aZombie = nullptr;
    while (mBoard->IterateZombies(aZombie))
    {
        if (!aZombie->IsDeadOrDying() && !aZombie->IsBobsledTeamWithSled() && aZombie->mRow - mGridY == 0 && aZombie->EffectedByDamage(1U))
        {
            Rect aZombieRect = aZombie->GetZombieRect();
            if (GetRectOverlap(aRakeRect, aZombieRect) >= 0)
            {
                return aZombie;
            }
        }
    }

    return nullptr;
}

//0x44E780
void GridItem::UpdateRake()
{
    if (mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING || mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_WAITING)
    {
        if (RakeFindZombie())
        {
            Reanimation* aRakeReanim = mApp->ReanimationGet(mGridItemReanimID);
            aRakeReanim->mAnimRate = 20.0f;
            mGridItemCounter = 200;
            mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_TRIGGERED;
            mApp->PlayFoley(FoleyType::FOLEY_SWING);
        }
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_TRIGGERED)
    {
        Reanimation* aRakeReanim = mApp->ReanimationGet(mGridItemReanimID);
        if (aRakeReanim && aRakeReanim->ShouldTriggerTimedEvent(0.8f))
        {
            Zombie* aZombie = RakeFindZombie();
            if (aZombie)
            {
                aZombie->TakeDamage(1800, 0U);
                mApp->PlayFoley(FoleyType::FOLEY_BONK);
            }
        }

        mGridItemCounter--;
        if (mGridItemCounter == 0)
        {
            GridItemDie();
        }
    }
}
