#ifndef __REANIMATORCACHE_H__
#define __REANIMATORCACHE_H__

#include "../../ConstEnums.h"
#include "../../Sexy.TodLib/TodList.h"
#include "../../SexyAppFramework/SDL3Image.h"
namespace Sexy
{
    class Graphics;
    class MemoryImage;
};
using namespace Sexy;

class LawnApp;
class ReanimCacheImageVariation
{
public:
    SeedType                mSeedType;
    DrawVariation           mDrawVariation;
    DrawFilterVariation     mFilterVariation;
    unsigned int            mDrawBitVariation;
    MemoryImage*              mImage;
    float                   mScale;             // 该图创建时的内容倍率(绘制时补偿用, 0=按当前显示器倍率)
};
typedef TodList<ReanimCacheImageVariation> ImageVariationList;

// ============================================================================
// 缓存离屏渲染诊断(cache_diag.txt) 与回读能力控制
// 背景: 部分机器(高分辨率/高 DPI/老显卡)上 SDL TARGET 纹理创建或
// SDL_RenderReadPixels 回读会失败, 旧实现一旦失败就永久置 g_SDLCacheBroken,
// 表现为 IZE 卡图空白、倭瓜压扁图不显示。这里把失败原因写入 cache_diag.txt,
// 并在回读不可用时改用纹理回退路径, 保证功能可见。
// ============================================================================
namespace CacheDiag
{
    // 启动时调用一次: 轮转 cache_diag.txt(保留最近 3 次启动)并写入会话头。
    void        SessionBegin();
    // 追加一行到 cache_diag.txt(同时输出到 stdout, Android 上即 logcat 摘要)。
    void        Log(const char* theFormat, ...);
}

// 启动时探测当前渲染器是否支持 TARGET 纹理回读; theOutDetail 返回探测细节
// (surface 格式/pitch/错误信息)。PC 在 LawnApp::MakeWindow 里调用。
bool ReanimatorCacheProbeReadback(SDL_Renderer* theRenderer, char* theOutDetail, int theDetailSize);
// 设置/读取“回读是否可用”。探测失败或 PVZ_FORCE_NO_READBACK=1 时设为 false,
// 之后缓存图不再尝试回读, 直接返回渲染好的 TARGET 纹理(绘制时可见)。
void ReanimatorCacheSetReadbackUsable(bool theUsable, const char* theReason);
bool ReanimatorCacheIsReadbackUsable();
// 渲染器重建后清掉缓存的“渲染器最大纹理尺寸”。
void ReanimatorCacheResetRendererInfo();
// 缓存图生成与绘制共用的“显示器倍率”(支持 PVZ_FORCE_DISPLAY_SCALE 测试覆盖)。
float ReanimatorCacheGetDisplayScale();

class Reanimation;
class Zombie;
class ReanimatorCache
{
public:
    MemoryImage*			mPlantImages[SeedType::NUM_SEED_TYPES];
    ImageVariationList      mImageVariationList;
    MemoryImage*            mLawnMowers[LawnMowerType::NUM_MOWER_TYPES];
    MemoryImage*            mZombieImages[ZombieType::NUM_CACHED_ZOMBIE_TYPES];
    // 每张缓存图创建时的“内容倍率”(相对逻辑像素): 高 DPI 机器上纹理过大时会
    // 自动降倍率重试, 绘制时需要按 显示器倍率/该倍率 补偿缩放, 保证视觉尺寸不变。
    float                   mPlantImageScales[SeedType::NUM_SEED_TYPES];
    float                   mLawnMowerScales[LawnMowerType::NUM_MOWER_TYPES];
    float                   mZombieImageScales[ZombieType::NUM_CACHED_ZOMBIE_TYPES];
    float                   mLastCacheScale;      // 最近一次 MakeCached*Frame 实际使用的倍率
    LawnApp*                mApp;

public:
    //ReanimatorCache() { ReanimatorCacheInitialize(); }
    //~ReanimatorCache() { ReanimatorCacheDispose(); }

    void                    ReanimatorCacheInitialize();
    void                    ReanimatorCacheDispose();
    void                    DrawCachedPlant(Graphics* g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation = DrawFilterVariation::FILTERVARIATION_NONE, unsigned int theBitVariation = 0U);
    void                    DrawCachedMower(Graphics* g, float thePosX, float thePosY, LawnMowerType theMowerType, DrawFilterVariation theFilterVariation = DrawFilterVariation::FILTERVARIATION_NONE);
    void                    DrawCachedZombie(Graphics* g, float thePosX, float thePosY, ZombieType theZombieType, DrawFilterVariation theFilterVariation = DrawFilterVariation::FILTERVARIATION_NONE);
    MemoryImage*            MakeBlankSDL3Image(int theWidth, int theHeight, float* theOutScale = nullptr);
    MemoryImage*            ConvertSDL3ImageToMemoryImage(MemoryImage* theImage);
    MemoryImage*            MakeCachedPlantFrame(SeedType theSeedType, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation = DrawFilterVariation::FILTERVARIATION_NONE, unsigned int theBitVariation = 0U);
    MemoryImage*            MakeCachedMowerFrame(LawnMowerType theMowerType);
    MemoryImage*            MakeCachedZombieFrame(ZombieType theZombieType);
    MemoryImage*            GetZombieImage(ZombieType theZombieType);
    MemoryImage*            MakeSquishedZombieFrame(Zombie* theZombie);
    /*inline*/ void         GetPlantImageSize(SeedType theSeedType, int& theOffsetX, int& theOffsetY, int& theWidth, int& theHeight);
    void                    DrawReanimatorFrame(Graphics* g, float thePosX, float thePosY, ReanimationType theReanimationType, const char* theTrackName, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation = DrawFilterVariation::FILTERVARIATION_NONE, unsigned int theBitVariation = 0U);
    void                    UpdateReanimationForVariation(Reanimation* theReanim, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation = DrawFilterVariation::FILTERVARIATION_NONE);
};

#endif
