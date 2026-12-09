#include "../Plant.h"
#include "../Zombie.h"
#include "../../LawnApp.h"
#include "ReanimationLawn.h"
#include "../../Sexy.TodLib/TodDebug.h"
#include "../../SexyAppFramework/Color.h"
#include "../../Sexy.TodLib/Reanimator.h"
#include "../../SexyAppFramework/MemoryImage.h"
#include "../../Resources.h"
#include "../../Sexy.TodLib/FilterEffect.h"
#include "../../Sexy.TodLib/Attachment.h"
#include "../../Sexy.TodLib/EffectSystem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <stdarg.h>
#include <time.h>
#include <math.h>

//0x46EF00
void ReanimatorCache::UpdateReanimationForVariation(Reanimation* theReanim, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation)
{
	if (theDrawVariation >= DrawVariation::VARIATION_MARIGOLD_WHITE && theDrawVariation <= DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN)
	{
		int aVariationIndex = (int)theDrawVariation - (int)DrawVariation::VARIATION_MARIGOLD_WHITE;
		Color MARIGOLD_VARIATIONS[] = {
			Color(255, 255, 255),
			Color(230, 30, 195),
			Color(250, 125, 5),
			Color(255, 145, 215),
			Color(160, 255, 245),
			Color(230, 30, 30),
			Color(5, 130, 255),
			Color(195, 55, 235),
			Color(235, 210, 255),
			Color(255, 245, 55),
			Color(180, 255, 105)
		};

		TOD_ASSERT(aVariationIndex >= 0 && aVariationIndex < LENGTH(MARIGOLD_VARIATIONS));
		theReanim->GetTrackInstanceByName("Marigold_petals")->mTrackColor = MARIGOLD_VARIATIONS[aVariationIndex];
	}
	else
	{
		switch (theDrawVariation)
		{
		/*case DrawVariation::VARIATION_IMITATER:
		{
			theReanim->mFilterEffect = FilterEffect::FILTER_EFFECT_WASHED_OUT;
			break;
		}	
		case DrawVariation::VARIATION_IMITATER_LESS:
		{
			theReanim->mFilterEffect = FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT;
			break;
		}*/
		case DrawVariation::VARIATION_ZEN_GARDEN:
			theReanim->SetFramesForLayer("anim_zengarden");
			break;
		case DrawVariation::VARIATION_ZEN_GARDEN_WATER:
			theReanim->SetFramesForLayer("anim_waterplants");
			break;
		case DrawVariation::VARIATION_AQUARIUM:
			theReanim->SetFramesForLayer("anim_idle_aquarium");
			break;
		case DrawVariation::VARIATION_SPROUT_NO_FLOWER:
			theReanim->SetFramesForLayer("anim_idle_noflower");
			break;
		case DrawVariation::VARIATION_PUMPKINSHELL_FRONT:
			theReanim->AssignRenderGroupToPrefix("Pumpkin_back", RENDER_GROUP_HIDDEN);
			break;
		case DrawVariation::VARIATION_PUMPKINSHELL_BACK:
			theReanim->AssignRenderGroupToPrefix("Pumpkin_front", RENDER_GROUP_HIDDEN);
			break;
		case DrawVariation::VARIATION_NORMAL_DEGRADE1:
		case DrawVariation::VARIATION_NORMAL_DEGRADE2:
		{
			if (theReanim->mReanimationType == REANIM_WALLNUT)
			{
				if (theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 || theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE2) {
					Image* aOverride = theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 ? IMAGE_REANIM_WALLNUT_CRACKED1 : IMAGE_REANIM_WALLNUT_CRACKED2;
					theReanim->SetImageOverride("anim_face", aOverride);
				}
			}
			else if (theReanim->mReanimationType == REANIM_TALLNUT)
			{
				if (theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 || theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE2) {
					Image* aOverride = theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 ? IMAGE_REANIM_TALLNUT_CRACKED1 : IMAGE_REANIM_TALLNUT_CRACKED2;
					theReanim->SetImageOverride("anim_idle", aOverride);
				}
			}
			else if (theReanim->mReanimationType == REANIM_PUMPKIN)
			{
				if (theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 || theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE2) {
					Image* aOverride = theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 ? IMAGE_REANIM_PUMPKIN_DAMAGE1 : IMAGE_REANIM_PUMPKIN_DAMAGE3;
					theReanim->SetImageOverride("Pumpkin_front", aOverride);
				}
			}
			else if (theReanim->mReanimationType == REANIM_GARLIC)
			{
				if (theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 || theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE2) {
					Image* aOverride = theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1 ? IMAGE_REANIM_GARLIC_BODY2 : IMAGE_REANIM_GARLIC_BODY3;
					theReanim->SetImageOverride("anim_face", aOverride);
				}
			}
			else if (theReanim->mReanimationType == REANIM_SPIKEROCK)
			{
				if (theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE1)
				{
					theReanim->AssignRenderGroupToTrack("bigspike2", RENDER_GROUP_HIDDEN);
					theReanim->AssignRenderGroupToTrack("bigspike3", RENDER_GROUP_HIDDEN);
				}
				if (theDrawVariation == DrawVariation::VARIATION_NORMAL_DEGRADE2)
				{
					theReanim->AssignRenderGroupToTrack("bigspike1", RENDER_GROUP_HIDDEN);
					theReanim->AssignRenderGroupToTrack("bigspike2", RENDER_GROUP_HIDDEN);
					theReanim->AssignRenderGroupToTrack("bigspike3", RENDER_GROUP_HIDDEN);
				}
			}
			break;
		}
		case DrawVariation::VARIATION_KERNELPULT_WITH_BUTTER:
		case DrawVariation::VARIATION_SUNSHROOM_BIG:
			break;
		case DrawVariation::VARIATION_PUMPKINSHELL_FRONT_DEGRADE1:
		case DrawVariation::VARIATION_PUMPKINSHELL_FRONT_DEGRADE2:
		{
			theReanim->AssignRenderGroupToPrefix("Pumpkin_back", RENDER_GROUP_HIDDEN);
			Image* aOverride = theDrawVariation == DrawVariation::VARIATION_PUMPKINSHELL_FRONT_DEGRADE1 ? IMAGE_REANIM_PUMPKIN_DAMAGE1 : IMAGE_REANIM_PUMPKIN_DAMAGE3;
			theReanim->SetImageOverride("Pumpkin_front", aOverride);
			break;
		}
		default:
			TOD_ASSERT(false);
			break;
		}
	}
}

//0x46F100
void ReanimatorCache::DrawReanimatorFrame(Graphics* g, float thePosX, float thePosY, ReanimationType theReanimationType, const char* theTrackName, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation, unsigned int theDrawBitVariation)
{
	Reanimation aReanim;
	aReanim.ReanimationInitializeType(thePosX, thePosY, theReanimationType);

	if (theTrackName != nullptr && aReanim.TrackExists(theTrackName))
	{
		aReanim.SetFramesForLayer(theTrackName);
	}

	if (theReanimationType == ReanimationType::REANIM_KERNELPULT && theDrawVariation != DrawVariation::VARIATION_KERNELPULT_WITH_BUTTER)
	{
		aReanim.AssignRenderGroupToTrack("Cornpult_butter", RENDER_GROUP_HIDDEN);
	}
	else if (theReanimationType == ReanimationType::REANIM_SUNFLOWER)
	{
		aReanim.mAnimTime = 0.15f;
	}
	aReanim.AssignRenderGroupToTrack("anim_waterline", RENDER_GROUP_HIDDEN);

	if (g->GetColorizeImages())
	{
		aReanim.mColorOverride = g->GetColor();
	}
	aReanim.OverrideScale(g->mScaleX, g->mScaleY);
	
	if (theDrawVariation != DrawVariation::VARIATION_NORMAL)
	{
		UpdateReanimationForVariation(&aReanim, theDrawVariation);
	}

	if (theFilterVariation != DrawFilterVariation::FILTERVARIATION_NONE)
	{
		switch (theFilterVariation)
		{
		case DrawFilterVariation::FILTERVARIATION_WASHED_OUT:
			aReanim.mFilterEffect = FilterEffect::FILTER_EFFECT_WASHED_OUT;
			break;
		case DrawFilterVariation::FILTERVARIATION_LESS_WASHED_OUT:
			aReanim.mFilterEffect = FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT;
			break;
		case DrawFilterVariation::FILTERVARIATION_WHITE:
			aReanim.mFilterEffect = FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT;
			break;
		}
	}

	if (TestBit(theDrawBitVariation, (int)DrawBitVariation::BITVARIATION_IZOMBIE))
	{
		g->SetColorizeImages(true);
		aReanim.mFilterEffect = FilterEffect::FILTER_EFFECT_WHITE;

		float aOffsetX = g->mTransX, aOffsetY = g->mTransY;
		g->mTransX = aOffsetX + 4;
		g->mTransY = aOffsetY + 4;
		g->SetColor(Color(122, 86, 58));
		aReanim.Draw(g);

		g->mTransX = aOffsetX + 2;
		g->mTransY = aOffsetY + 2;
		g->SetColor(Color(171, 135, 107));
		aReanim.Draw(g);

		g->mTransX = aOffsetX - 2;
		g->mTransY = aOffsetY - 2;
		g->SetColor(Color(171, 135, 107));
		aReanim.Draw(g);

		g->mTransX = aOffsetX;
		g->mTransY = aOffsetY;
		g->SetColor(Color(255, 201, 160));
		aReanim.mFilterEffect = FilterEffect::FILTER_EFFECT_NONE;
		aReanim.Draw(g);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
		g->SetColorizeImages(false);
	}
	else
	{
		aReanim.Draw(g);
	}
}

//0x46F280
// ============================================================================
// 离屏缓存诊断 / 回读能力 / 纹理创建降级
//
// 背景(2026-11 用户现场): 4K(3840x2160) 机器的 GetDisplayScale() = 3.6。旧实现把缓存
// 纹理尺寸放大了两次(逻辑尺寸 x 倍率 x 倍率), 蹦极卡 200x810 变成 2592x10497 (~108MB),
// 在部分显卡/显存上 SDL_CreateTexture 直接失败, 于是 g_SDLCacheBroken 被永久置真:
// 蹦极卡空白、倭瓜压扁图返回 nullptr 不显示。
// 现在:
//   - 缓存纹理只放大一次(逻辑尺寸 x 倍率), 绘制时再缩回, 视觉与旧版一致, 显存降为 1/倍率;
//   - 创建失败会逐级减半倍率重试, 失败原因写进安装目录 cache_diag.txt(追加式, 保留最近 3 次启动);
//   - 回读失败不再返回空白图/空指针: 缓存图直接返回渲染好的 TARGET 纹理(绘制方按 SDL3Image 绘制),
//     压扁图用“静态快照纹理 + 绘制时纵向压缩”兜底;
//   - 启动时 LawnApp::MakeWindow 做一次 清屏->回读 探测, 失败则自动尝试其它渲染后端。
// ============================================================================
static bool g_SDLCacheBroken = false;             // 回读不可用(纹理兜底)
static bool g_CacheTexturesUnavailable = false;   // TARGET 纹理完全创建不出来(仅记录)
static int  g_CacheTextureFailureCount = 0;
static int  g_CacheReadbackFailureCount = 0;
static int  g_CacheReadbackOkCount = 0;

// ---- cache_diag.txt (追加式, 最多保留最近 3 次启动) ----
static FILE* g_CacheDiagFile = nullptr;
static bool  g_CacheDiagSessionBegun = false;
static const char* const CACHE_DIAG_PATH = "cache_diag.txt";

static void CacheDiagRotate()
{
	FILE* aFile = fopen(CACHE_DIAG_PATH, "rb");
	if (aFile == nullptr) return;
	fseek(aFile, 0, SEEK_END);
	long aSize = ftell(aFile);
	fseek(aFile, 0, SEEK_SET);
	if (aSize <= 0) { fclose(aFile); remove(CACHE_DIAG_PATH); return; }
	if (aSize > 1024 * 1024) { fclose(aFile); remove(CACHE_DIAG_PATH); return; }
	std::string aContent;
	aContent.resize((size_t)aSize);
	size_t aRead = fread(&aContent[0], 1, (size_t)aSize, aFile);
	fclose(aFile);
	aContent.resize(aRead);
	const std::string aMarker = "\n===== PvZ CacheDiag session";
	size_t aSecondLast = std::string::npos;
	size_t aLast = std::string::npos;
	size_t aPos = 0;
	while ((aPos = aContent.find(aMarker, aPos)) != std::string::npos)
	{
		aSecondLast = aLast;
		aLast = aPos;
		aPos += aMarker.size();
	}
	// 已有 3 段以上时丢掉最旧的, 只保留最近 2 段(本次启动写完正好 3 段)
	if (aSecondLast != std::string::npos)
		aContent = aContent.substr(aSecondLast + 1);
	FILE* aOut = fopen(CACHE_DIAG_PATH, "wb");
	if (aOut != nullptr)
	{
		fwrite(aContent.data(), 1, aContent.size(), aOut);
		fclose(aOut);
	}
}

namespace CacheDiag
{
	void Log(const char* theFormat, ...)
	{
		if (g_CacheDiagFile == nullptr)
			g_CacheDiagFile = fopen(CACHE_DIAG_PATH, "a");
		char aBuffer[1024];
		va_list aArgs;
		va_start(aArgs, theFormat);
		vsnprintf(aBuffer, sizeof(aBuffer), theFormat, aArgs);
		va_end(aArgs);
		if (g_CacheDiagFile != nullptr)
		{
			fprintf(g_CacheDiagFile, "%s\n", aBuffer);
			fflush(g_CacheDiagFile);
		}
		// 控制台/logcat 一行摘要(Windows GUI 程序控制台不可见, 调试器下可见)
		printf("[CacheDiag] %s\n", aBuffer);
	}

	void SessionBegin()
	{
		if (g_CacheDiagSessionBegun) return;
		g_CacheDiagSessionBegun = true;
		CacheDiagRotate();
		char aVersion[64] = "(none)";
		FILE* aVersionFile = fopen("version.txt", "rb");
		if (aVersionFile != nullptr)
		{
			if (fgets(aVersion, sizeof(aVersion), aVersionFile) != nullptr)
			{
				size_t aLen = strlen(aVersion);
				while (aLen > 0 && (aVersion[aLen - 1] == '\n' || aVersion[aLen - 1] == '\r'))
					aVersion[--aLen] = '\0';
			}
			fclose(aVersionFile);
		}
		time_t aNow = time(nullptr);
		struct tm* aLocal = localtime(&aNow);
		char aTime[64] = "?";
		if (aLocal != nullptr) strftime(aTime, sizeof(aTime), "%Y-%m-%d %H:%M:%S", aLocal);
		CacheDiag::Log("===== PvZ CacheDiag session %s =====", aTime);
		CacheDiag::Log("build=%s %s mode=%s version=%s sdl=%d.%d.%d",
			__DATE__, __TIME__,
#ifdef _DEBUG
			"Debug",
#else
			"Release",
#endif
			aVersion, SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
	}
}

static bool CacheDiagEnvFlag(const char* theName)
{
	const char* aValue = getenv(theName);
	return aValue != nullptr && aValue[0] != '\0' && strcmp(aValue, "0") != 0;
}

// 测试用: PVZ_FORCE_DISPLAY_SCALE=3.6 可在任意机器上模拟 4K/高 DPI 现场
static float GetForcedDisplayScale()
{
	static int sInit = 0;
	static float sValue = 0.0f;
	if (!sInit)
	{
		sInit = 1;
		const char* aEnv = getenv("PVZ_FORCE_DISPLAY_SCALE");
		if (aEnv != nullptr && aEnv[0] != '\0')
		{
			float aValue = (float)atof(aEnv);
			if (aValue > 0.1f) sValue = aValue;
		}
	}
	return sValue;
}

// 缓存图与绘制共用的“显示器倍率”。注意: 所有缓存图生成尺寸、以及绘制时除以倍率的地方
// 必须使用同一个值(不要各自去读 displayMode), 否则高 DPI 机器上尺寸/偏移会错位。
float ReanimatorCacheGetDisplayScale()
{
	float aForced = GetForcedDisplayScale();
	if (aForced > 0.0f) return aForced;
	SDL_DisplayID display = SDL_GetPrimaryDisplay();
	const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);
	if (mode == nullptr || mode->h <= 0)
		return 1.0f;
	return (float)mode->h / 600.0f;
}

static int g_RendererMaxTextureSize = -1;
static int GetRendererMaxTextureSize()
{
	if (g_RendererMaxTextureSize >= 0) return g_RendererMaxTextureSize;
	const char* aEnv = getenv("PVZ_FORCE_MAX_TEX_SIZE");
	if (aEnv != nullptr && aEnv[0] != '\0')
	{
		int aValue = atoi(aEnv);
		g_RendererMaxTextureSize = aValue > 0 ? aValue : 0;
		return g_RendererMaxTextureSize;
	}
	g_RendererMaxTextureSize = 0;
	if (LawnApp::mSDLRenderer != nullptr)
	{
		SDL_PropertiesID aProps = SDL_GetRendererProperties(LawnApp::mSDLRenderer);
		if (aProps != 0)
		{
			Sint64 aValue = SDL_GetNumberProperty(aProps, SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0);
			if (aValue > 0 && aValue < 4 * 1024 * 1024) g_RendererMaxTextureSize = (int)aValue;
		}
	}
	return g_RendererMaxTextureSize;
}

void ReanimatorCacheResetRendererInfo()
{
	g_RendererMaxTextureSize = -1;
}

// 启动探测: 用一张小 TARGET 纹理做 清屏->回读, 判断当前渲染器能否回读纹理。
bool ReanimatorCacheProbeReadback(SDL_Renderer* theRenderer, char* theOutDetail, int theDetailSize)
{
	if (theOutDetail != nullptr && theDetailSize > 0) theOutDetail[0] = '\0';
	if (theRenderer == nullptr)
	{
		if (theOutDetail != nullptr) snprintf(theOutDetail, theDetailSize, "renderer=null");
		return false;
	}
	const int PROBE_SIZE = 16;
	SDL_Texture* aTexture = SDL_CreateTexture(theRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, PROBE_SIZE, PROBE_SIZE);
	if (aTexture == nullptr)
	{
		if (theOutDetail != nullptr)
			snprintf(theOutDetail, theDetailSize, "CreateTexture(16x16 TARGET) failed: %s", SDL_GetError());
		return false;
	}
	SDL_Texture* aOldTarget = SDL_GetRenderTarget(theRenderer);
	bool aOk = false;
	if (!SDL_SetRenderTarget(theRenderer, aTexture))
	{
		if (theOutDetail != nullptr)
			snprintf(theOutDetail, theDetailSize, "SetRenderTarget failed: %s", SDL_GetError());
	}
	else
	{
		SDL_SetRenderDrawColor(theRenderer, 37, 91, 163, 201);
		SDL_RenderClear(theRenderer);
		SDL_Surface* aSurface = SDL_RenderReadPixels(theRenderer, nullptr);
		if (aSurface == nullptr)
		{
			if (theOutDetail != nullptr)
				snprintf(theOutDetail, theDetailSize, "ReadPixels failed: %s", SDL_GetError());
		}
		else
		{
			Uint8 aR = 0, aG = 0, aB = 0, aA = 0;
			bool aReadPixel = aSurface->w >= PROBE_SIZE && aSurface->h >= PROBE_SIZE &&
				SDL_ReadSurfacePixel(aSurface, PROBE_SIZE / 2, PROBE_SIZE / 2, &aR, &aG, &aB, &aA);
			bool aColorOk = aReadPixel && abs((int)aR - 37) <= 3 && abs((int)aG - 91) <= 3 &&
				abs((int)aB - 163) <= 3 && abs((int)aA - 201) <= 3;
			aOk = aColorOk;
			if (theOutDetail != nullptr)
			{
				const char* aFormatName = SDL_GetPixelFormatName(aSurface->format);
				snprintf(theOutDetail, theDetailSize, "surface=%dx%d fmt=%s pitch=%d pixel=%d,%d,%d,%d expected=37,91,163,201 %s",
					aSurface->w, aSurface->h, aFormatName ? aFormatName : "?", aSurface->pitch,
					(int)aR, (int)aG, (int)aB, (int)aA, aOk ? "OK" : "MISMATCH");
			}
			SDL_DestroySurface(aSurface);
		}
		SDL_SetRenderTarget(theRenderer, aOldTarget);
	}
	SDL_DestroyTexture(aTexture);
	return aOk;
}

void ReanimatorCacheSetReadbackUsable(bool theUsable, const char* theReason)
{
	g_SDLCacheBroken = !theUsable;
	if (theUsable)
	{
		CacheDiag::Log("[readback] usable: %s", theReason ? theReason : "(no reason)");
	}
	else
	{
		g_CacheReadbackFailureCount++;
		CacheDiag::Log("[readback] UNAVAILABLE: %s -> 缓存图改为直接返回 TARGET 纹理, 压扁图改用纹理纵向压缩兜底",
			theReason ? theReason : "(no reason)");
	}
}

bool ReanimatorCacheIsReadbackUsable()
{
	return !g_SDLCacheBroken;
}

// 创建离屏 TARGET 纹理: 逻辑尺寸 theWidth x theHeight, 实际纹理 = 逻辑 x 内容倍率。
// 内容倍率 = 显示器倍率(上限受 GPU 最大纹理尺寸和 4x 超采样限制); 创建失败逐级减半重试,
// 这样高 DPI/大纹理机器也不会一次失败就永久禁用缓存。theOutScale 返回实际倍率。
MemoryImage* ReanimatorCache::MakeBlankSDL3Image(int theWidth, int theHeight, float* theOutScale)
{
	if (theWidth < 1) theWidth = 1;
	if (theHeight < 1) theHeight = 1;
	if (theOutScale != nullptr) *theOutScale = 0.0f;

	float aTryScale = ReanimatorCacheGetDisplayScale();
	if (aTryScale < 1.0f) aTryScale = 1.0f;
	int aMaxDim = theWidth > theHeight ? theWidth : theHeight;
	int aMaxTextureSize = GetRendererMaxTextureSize();
	if (aMaxTextureSize > 0)
	{
		float aByLimit = (float)aMaxTextureSize / (float)aMaxDim;
		if (aTryScale > aByLimit) aTryScale = aByLimit;
	}
	if (aTryScale > 4.0f) aTryScale = 4.0f;
	if (aTryScale < 0.5f) aTryScale = 0.5f;
	if (aTryScale < ReanimatorCacheGetDisplayScale() - 0.001f)
	{
		CacheDiag::Log("[tex] 倍率受限: 逻辑=%dx%d 显示器倍率=%.3f -> 实际倍率=%.3f (max_tex=%d)",
			theWidth, theHeight, ReanimatorCacheGetDisplayScale(), aTryScale, aMaxTextureSize);
	}

	bool aForceFail = CacheDiagEnvFlag("PVZ_FORCE_TEX_FAIL");
	for (int aAttempt = 0; aAttempt < 5; aAttempt++)
	{
		int aTexW = (int)(theWidth * aTryScale + 0.5f);
		int aTexH = (int)(theHeight * aTryScale + 0.5f);
		if (aTexW < 1) aTexW = 1;
		if (aTexH < 1) aTexH = 1;
		SDL3Image* aImage = new SDL3Image(LawnApp::mSDLRenderer);
		aImage->mWidth = aTexW;
		aImage->mHeight = aTexH;
		aImage->mCacheContentScale = aTryScale;
		SDL_Texture* aTexture = nullptr;
		if (!aForceFail)
			aTexture = SDL_CreateTexture(LawnApp::mSDLRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, aTexW, aTexH);
		if (aTexture != nullptr)
		{
			SDL_SetTextureBlendMode(aTexture, SDL_BLENDMODE_BLEND);
			aImage->mD3DData = aTexture;
			// TARGET textures are NOT guaranteed to be zero-initialised: on the
			// Android GLES2 backend the allocation reuses driver memory that still
			// contains a previously freed texture / framebuffer snapshot.  Cache
			// images are drawn from their full texture rect, so any pixel the
			// renderer below does not cover shows that stale memory as noise,
			// stripes or fragments of the previous HUD/frame (the "HUD drawn
			// twice / ghost cards" bug seen after relaunching the game).
			// Clear once right after creation so untouched pixels stay transparent.
			{
				SDL_Texture* aOldTarget = SDL_GetRenderTarget(LawnApp::mSDLRenderer);
				SDL_SetRenderTarget(LawnApp::mSDLRenderer, aTexture);
				SDL_SetRenderViewport(LawnApp::mSDLRenderer, nullptr);
				SDL_SetRenderScale(LawnApp::mSDLRenderer, 1.0f, 1.0f);
				SDL_SetRenderDrawBlendMode(LawnApp::mSDLRenderer, SDL_BLENDMODE_NONE);
				SDL_SetRenderDrawColor(LawnApp::mSDLRenderer, 0, 0, 0, 0);
				SDL_RenderClear(LawnApp::mSDLRenderer);
				SDL_SetRenderDrawBlendMode(LawnApp::mSDLRenderer, SDL_BLENDMODE_BLEND);
				SDL_SetRenderTarget(LawnApp::mSDLRenderer, aOldTarget);
			}
			if (aAttempt > 0)
				CacheDiag::Log("[tex] created at reduced scale logical=%dx%d tex=%dx%d scale=%.3f (display=%.3f, max_tex=%d)",
					theWidth, theHeight, aTexW, aTexH, aTryScale, ReanimatorCacheGetDisplayScale(), aMaxTextureSize);
			if (theOutScale != nullptr) *theOutScale = aTryScale;
			return aImage;
		}
		CacheDiag::Log("[tex] CreateTexture FAILED logical=%dx%d tex=%dx%d scale=%.3f max_tex=%d%s err=%s",
			theWidth, theHeight, aTexW, aTexH, aTryScale, aMaxTextureSize,
			aForceFail ? " (PVZ_FORCE_TEX_FAIL)" : "", SDL_GetError());
		delete aImage;
		g_CacheTextureFailureCount++;
		float aNextScale = aTryScale * 0.5f;
		if (aNextScale < 0.5f) aNextScale = 0.5f;
		if (aNextScale >= aTryScale - 0.0001f) break;
		aTryScale = aNextScale;
	}
	g_CacheTexturesUnavailable = true;
	CacheDiag::Log("[tex] 所有倍率创建 TARGET 纹理都失败, 该缓存图无法离屏渲染 (累计失败 %d 次)", g_CacheTextureFailureCount);
	return nullptr;
}

// 把渲染好的 TARGET 纹理回读成 MemoryImage。回读失败时不再返回空白图, 而是把纹理原样
// 返回(它是 SDL3Image 子类, 绘制方按 MemoryImage* 使用即可, 走 SDL3Image::GetTexture);
// 同时置回读不可用, 后续不再逐个尝试回读。
MemoryImage* ReanimatorCache::ConvertSDL3ImageToMemoryImage(MemoryImage* theImage)
{
	if (theImage == nullptr) return nullptr;
	if (theImage->mD3DData == nullptr)
	{
		CacheDiag::Log("[readback] skip: image has no texture (tex creation failed earlier)");
		return theImage;
	}
	if (g_SDLCacheBroken)
	{
		// 已确认回读不可用(启动探测失败/之前某次失败): 直接用 TARGET 纹理绘制, 不再逐个尝试
		return theImage;
	}
	SDL_Texture* aOldRenderTarget = SDL_GetRenderTarget(LawnApp::mSDLRenderer);
	SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)theImage->mD3DData);

	SDL_Surface* aSurface = SDL_RenderReadPixels(LawnApp::mSDLRenderer, NULL);
	SDL_Surface* aConverted = nullptr;
	if (aSurface != nullptr && aSurface->pixels != nullptr && aSurface->format != SDL_PIXELFORMAT_ARGB8888)
	{
		// 不同后端可能回读成 ABGR/RGBA/XRGB 等格式, 统一转成 ARGB8888 再按行拷贝
		aConverted = SDL_ConvertSurface(aSurface, SDL_PIXELFORMAT_ARGB8888);
	}
	SDL_Surface* aReadSurface = aConverted != nullptr ? aConverted : aSurface;

	if (aReadSurface == nullptr || aReadSurface->pixels == nullptr || aReadSurface->pitch < theImage->mWidth * 4)
	{
		const char* aError = SDL_GetError();
		SDL_SetRenderTarget(LawnApp::mSDLRenderer, aOldRenderTarget);
		if (aSurface != nullptr) SDL_DestroySurface(aSurface);
		if (aConverted != nullptr) SDL_DestroySurface(aConverted);
		g_CacheReadbackFailureCount++;
		if (!g_SDLCacheBroken)
		{
			g_SDLCacheBroken = true;
			CacheDiag::Log("[readback] FAILED tex=%dx%d fmt=%s err=%s -> 改用 TARGET 纹理直接绘制(压扁图纹理压缩兜底)",
				theImage->mWidth, theImage->mHeight,
				(aSurface != nullptr && aSurface->format != 0) ? SDL_GetPixelFormatName(aSurface->format) : "?", aError);
		}
		else
		{
			CacheDiag::Log("[readback] FAILED (2+) tex=%dx%d err=%s", theImage->mWidth, theImage->mHeight, aError);
		}
		return theImage;   // 保留纹理, 交给调用方直接绘制
	}

	MemoryImage* aImage = new MemoryImage();
	int aBitsCount = theImage->mWidth * theImage->mHeight;
	aImage->mWidth = theImage->mWidth;
	aImage->mHeight = theImage->mHeight;
	aImage->mBits = new ulong[aBitsCount + 1];
	aImage->mHasTrans = true;
	aImage->mHasAlpha = true;
	memset(aImage->mBits, 0, aBitsCount * sizeof(ulong));
	aImage->mBits[aBitsCount] = Sexy::MEMORYCHECK_ID;
	uint8_t* aSrcBytes = static_cast<uint8_t*>(aReadSurface->pixels);
	for (int y = 0; y < theImage->mHeight; ++y)
	{
		memcpy(aImage->mBits + y * theImage->mWidth, aSrcBytes + y * aReadSurface->pitch, theImage->mWidth * 4);
	}

	SDL_SetRenderTarget(LawnApp::mSDLRenderer, aOldRenderTarget);
	SDL_DestroySurface(aSurface);
	if (aConverted != nullptr) SDL_DestroySurface(aConverted);

	g_CacheReadbackOkCount++;
	delete theImage; // gonna dispose the SDL3Image
	return aImage;
}

void ReanimatorCache::GetPlantImageSize(SeedType theSeedType, int& theOffsetX, int& theOffsetY, int& theWidth, int& theHeight)
{
	theOffsetX = -20;
	theOffsetY = -20;
	theWidth = 120;
	theHeight = 120;

	if (theSeedType == SeedType::SEED_TALLNUT)
	{
		theOffsetY = -40;
		theHeight += 40;
	}
	else if (theSeedType == SeedType::SEED_MELONPULT || theSeedType == SeedType::SEED_WINTERMELON)
	{
		theOffsetX = -40;
		theWidth += 40;

		if (theSeedType == SeedType::SEED_WINTERMELON) {
			theOffsetY -= 10;
			theHeight += 10;
		}
	}
	else if (theSeedType == SeedType::SEED_COBCANNON)
	{
		theWidth += 80;
	}
}

//0x46F330
MemoryImage* ReanimatorCache::MakeCachedMowerFrame(LawnMowerType theMowerType)
{
	MemoryImage* aImage;
	// 纹理尺寸 = 逻辑尺寸 x 实际倍率(见 MakeBlankSDL3Image); 内容也按这个倍率渲染,
	// 绘制时 DrawCachedMower 再按 显示器倍率/实际倍率 补偿缩放, 视觉不变。
	float scale = 0.0f;
	aImage = MakeBlankSDL3Image(90, 100, &scale);
	mLastCacheScale = scale;
	if (aImage == nullptr)
		return nullptr;

	switch (theMowerType)
	{
	case LawnMowerType::LAWNMOWER_LAWN:
	{
		SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)aImage->mD3DData);
		SDL_SetRenderDrawColor(LawnApp::mSDLRenderer, 0, 0, 0, SDL_ALPHA_TRANSPARENT);
		SDL_RenderClear(LawnApp::mSDLRenderer);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.85f * scale;
		aMemoryGraphics.mScaleY = 0.85f * scale;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f * scale, 0.0f, ReanimationType::REANIM_LAWNMOWER, "anim_normal", DrawVariation::VARIATION_NORMAL);
		break;
	}
	case LawnMowerType::LAWNMOWER_POOL:
	{
		SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)aImage->mD3DData);
		SDL_SetRenderDrawColor(LawnApp::mSDLRenderer, 0, 0, 0, SDL_ALPHA_TRANSPARENT);
		SDL_RenderClear(LawnApp::mSDLRenderer);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.8f * scale;
		aMemoryGraphics.mScaleY = 0.8f * scale;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f * scale, 25.0f * scale, ReanimationType::REANIM_POOL_CLEANER, nullptr, DrawVariation::VARIATION_NORMAL);
		break;
	}
	case LawnMowerType::LAWNMOWER_ROOF:
	{
		SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)aImage->mD3DData);
		SDL_SetRenderDrawColor(LawnApp::mSDLRenderer, 0, 0, 0, SDL_ALPHA_TRANSPARENT);
		SDL_RenderClear(LawnApp::mSDLRenderer);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.85f * scale;
		aMemoryGraphics.mScaleY = 0.85f * scale;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f * scale, 0.0f , ReanimationType::REANIM_ROOF_CLEANER, nullptr, DrawVariation::VARIATION_NORMAL);
		break;
	}
	case LawnMowerType::LAWNMOWER_SUPER_MOWER:
	{
		SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)aImage->mD3DData);
		SDL_SetRenderDrawColor(LawnApp::mSDLRenderer, 0, 0, 0, SDL_ALPHA_TRANSPARENT);
		SDL_RenderClear(LawnApp::mSDLRenderer);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.85f * scale;
		aMemoryGraphics.mScaleY = 0.85f * scale;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f * scale, 0.0f, ReanimationType::REANIM_LAWNMOWER, "anim_tricked", DrawVariation::VARIATION_NORMAL);
		break;
	}
	default:
		TOD_ASSERT(false);
		break;
	}

	SDL_SetRenderTarget(LawnApp::mSDLRenderer, nullptr);
	return ConvertSDL3ImageToMemoryImage(aImage);
}

//0x46F550
MemoryImage* ReanimatorCache::MakeCachedPlantFrame(SeedType theSeedType, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation, unsigned int theDrawBitVariation)
{
	int aOffsetX, aOffsetY, aWidth, aHeight;
	GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);

	float scale = 0.0f;
	MemoryImage* aMemoryImage = MakeBlankSDL3Image(aWidth, aHeight, &scale);
	mLastCacheScale = scale;
	if (aMemoryImage == nullptr)
		return nullptr;

	aOffsetX *= scale;
	aOffsetY *= scale;

	if (aMemoryImage->mD3DData != nullptr)
	{
		SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)aMemoryImage->mD3DData);
		SDL_SetRenderDrawColor(LawnApp::mSDLRenderer, 0, 0, 0, SDL_ALPHA_TRANSPARENT);
		SDL_RenderClear(LawnApp::mSDLRenderer);
	}

	Graphics aMemoryGraphics(aMemoryImage);
	aMemoryGraphics.SetLinearBlend(true);

	aMemoryGraphics.mScaleX *= scale;
	aMemoryGraphics.mScaleY *= scale;

	PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);
	TOD_ASSERT(aPlantDef.mReanimationType != ReanimationType::REANIM_NONE);

	if (theSeedType == SeedType::SEED_POTATOMINE)
	{
		aMemoryGraphics.mScaleX *= 0.85f;
		aMemoryGraphics.mScaleY *= 0.85f;
		DrawReanimatorFrame(&aMemoryGraphics, -(int)(aOffsetX - 12.0f * scale), -(int)(aOffsetY - 12.0f * scale), aPlantDef.mReanimationType, "anim_armed", theDrawVariation, theFilterVariation, theDrawBitVariation);
	}
	else if (theSeedType == SeedType::SEED_INSTANT_COFFEE)
	{
		aMemoryGraphics.mScaleX *= 0.8f;
		aMemoryGraphics.mScaleY *= 0.8f;
		DrawReanimatorFrame(&aMemoryGraphics, -(int)(aOffsetX - 12.0f * scale), -(int)(aOffsetY - 12.0f * scale), aPlantDef.mReanimationType, "anim_idle", theDrawVariation, theFilterVariation, theDrawBitVariation);
	}
	else if (theSeedType == SeedType::SEED_EXPLODE_O_NUT)
	{
		aMemoryGraphics.SetColorizeImages(true);
		aMemoryGraphics.SetColor(Color(255, 64, 64));
		DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_idle", theDrawVariation, theFilterVariation, theDrawBitVariation);
	}
	else if (theDrawVariation == DrawVariation::VARIATION_SUNSHROOM_BIG)
	{
		DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_bigidle", theDrawVariation, theFilterVariation, theDrawBitVariation);
	}
	else
	{
		DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_idle", theDrawVariation, theFilterVariation, theDrawBitVariation);

		if (theSeedType == SeedType::SEED_PEASHOOTER || theSeedType == SeedType::SEED_SNOWPEA || theSeedType == SeedType::SEED_REPEATER ||
			theSeedType == SeedType::SEED_LEFTPEATER || theSeedType == SeedType::SEED_GATLINGPEA)
		{
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle", theDrawVariation, theFilterVariation, theDrawBitVariation);
		}
		else if (theSeedType == SeedType::SEED_SPLITPEA)
		{
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle", theDrawVariation, theFilterVariation, theDrawBitVariation);
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_splitpea_idle", theDrawVariation, theFilterVariation, theDrawBitVariation);
		}
		else if (theSeedType == SeedType::SEED_THREEPEATER)
		{
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle1", theDrawVariation, theFilterVariation, theDrawBitVariation);
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle3", theDrawVariation, theFilterVariation, theDrawBitVariation);
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle2", theDrawVariation, theFilterVariation, theDrawBitVariation);
		}
	}

	SDL_SetRenderTarget(LawnApp::mSDLRenderer, nullptr);
	return ConvertSDL3ImageToMemoryImage(aMemoryImage);
}

//0x46F8A0
MemoryImage* ReanimatorCache::MakeCachedZombieFrame(ZombieType theZombieType)
{
	int maxWidth = 200;
	int maxHeight = 210;

	if (theZombieType == ZombieType::ZOMBIE_ZAMBONI)	maxWidth = 300;
	if (theZombieType == ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE)	maxWidth = 250;
	if (theZombieType == ZombieType::ZOMBIE_BUNGEE) maxHeight = 810;

	float scale = 0.0f;
	MemoryImage* aMemoryImage = MakeBlankSDL3Image(maxWidth, maxHeight, &scale);
	mLastCacheScale = scale;
	if (aMemoryImage == nullptr)
		return nullptr;

	SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)aMemoryImage->mD3DData);
	Graphics aMemoryGraphics(aMemoryImage);
	aMemoryGraphics.SetLinearBlend(true);

	ZombieType aUseZombieType = theZombieType;
	if (theZombieType == ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE)
	{
		aUseZombieType = ZombieType::ZOMBIE_POLEVAULTER;
	}
	ZombieDefinition& aZombieDef = GetZombieDefinition(aUseZombieType);
	TOD_ASSERT(aZombieDef.mReanimationType != ReanimationType::REANIM_NONE);

	float aPosX = 40.0f * scale, aPosY = 40.0f * scale;
	if (theZombieType == ZombieType::ZOMBIE_PEA_HEAD || theZombieType == ZombieType::ZOMBIE_GATLING_HEAD || theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
	{
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aReanim.OverrideScale(scale, scale);
		aReanim.mIsAttachment = true;
		aReanim.SetFramesForLayer("anim_idle");
		Zombie::SetupReanimLayers(&aReanim, aUseZombieType);
		aReanim.AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);

		ReanimatorTrackInstance* aTrackInstance = aReanim.GetTrackInstanceByName("anim_head1");
		aTrackInstance->mImageOverride = IMAGE_BLANK;

		ReanimationType aHeadType;

		if (theZombieType == ZombieType::ZOMBIE_PEA_HEAD)	aHeadType = ReanimationType::REANIM_PEASHOOTER;
		else if (theZombieType == ZombieType::ZOMBIE_GATLING_HEAD)	aHeadType = ReanimationType::REANIM_GATLINGPEA;
		else if (theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)	aHeadType = ReanimationType::REANIM_SQUASH;

		Reanimation* aHeadReanim = gEffectSystem->mReanimationHolder->AllocReanimation(0.0f, 0.0f, 0, aHeadType);
		aHeadReanim->OverrideScale(scale, scale);
		if (theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD) aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		else aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);

		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aReanim.mFrameBasePose = 0;

		if (theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD) TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -15.0f, 0.2f, -0.75f, 0.75f);
		else TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);

		SexyTransform2D aOverlayMatrix;
		aReanim.GetAttachmentOverlayMatrix(aReanim.FindTrackIndex("anim_head1"), aOverlayMatrix);
		AttachmentUpdateAndSetMatrix(aTrackInstance->mAttachmentID, aOverlayMatrix);

		aReanim.Draw(&aMemoryGraphics);
	}
	else if (theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD || theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)
	{
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aReanim.OverrideScale(scale, scale);
		aReanim.mIsAttachment = true;
		aReanim.SetFramesForLayer("anim_idle");
		Zombie::SetupReanimLayers(&aReanim, aUseZombieType);
		aReanim.AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToPrefix("anim_head", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToPrefix("Zombie_zombotany_tie", RENDER_GROUP_NORMAL);

		ReanimatorTrackInstance* aTrackInstance = aReanim.GetTrackInstanceByName("Zombie_zombotany_body");
		aTrackInstance->mImageOverride = IMAGE_BLANK;

		ReanimationType aHeadType;

		if (theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD)	aHeadType = ReanimationType::REANIM_WALLNUT;
		else if (theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD)	aHeadType = ReanimationType::REANIM_TALLNUT;
		else if (theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)	aHeadType = ReanimationType::REANIM_JALAPENO;

		Reanimation* aHeadReanim = gEffectSystem->mReanimationHolder->AllocReanimation(0.0f, 0.0f, 0, aHeadType);
		aHeadReanim->OverrideScale(scale, scale);
		aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);

		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aReanim.mFrameBasePose = 0;

		if (theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD) TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 50.0f, 0.0f, 0.2f, -0.8f, 0.8f);
		else if (theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD) TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 37.0f, 0.0f, 0.2f, -0.8f, 0.8f);
		else if (theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD) TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -5.0f, 0.2f, -1.0f, 1.0f);

		SexyTransform2D aOverlayMatrix;
		aReanim.GetAttachmentOverlayMatrix(aReanim.FindTrackIndex("Zombie_zombotany_body"), aOverlayMatrix);
		AttachmentUpdateAndSetMatrix(aTrackInstance->mAttachmentID, aOverlayMatrix);

		aReanim.Draw(&aMemoryGraphics);
	}
	else if (theZombieType >= ZombieType::ZOMBIE_SNOW_PEA_HEAD && theZombieType <= ZombieType::ZOMBIE_STARFRUIT_HEAD)
	{
		// 新增植物僵尸卡: 与实体共用植物头挂载逻辑, 再缓存整张僵尸快照.
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aReanim.OverrideScale(scale, scale);
		aReanim.mIsAttachment = true;
		aReanim.SetFramesForLayer("anim_idle");
		Zombie::SetupReanimLayers(&aReanim, aUseZombieType);
		Reanimation* aHeadReanim = Zombie::AttachPlantZombieHead(&aReanim, aUseZombieType, scale);

		ReanimatorTrackInstance* aTrackInstance = aReanim.GetTrackInstanceByName("anim_head1");
		if (aTrackInstance != nullptr)
		{
			SexyTransform2D aOverlayMatrix;
			aReanim.GetAttachmentOverlayMatrix(aReanim.FindTrackIndex("anim_head1"), aOverlayMatrix);
			AttachmentUpdateAndSetMatrix(aTrackInstance->mAttachmentID, aOverlayMatrix);
		}
		// 三线射手的三个头是"挂在头部动画上的附件", 只更新头的矩阵还不够, 还要让头部动画
		// 把自己的镜像矩阵传播给这三个头, 否则缓存/预览图里三个头会朝反方向(未镜像).
		if (aHeadReanim != nullptr)
			aHeadReanim->Update();

		aReanim.Draw(&aMemoryGraphics);
	}
	else if (aZombieDef.mReanimationType == ReanimationType::REANIM_ZOMBIE)
	{
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aReanim.SetFramesForLayer("anim_idle");
		aReanim.OverrideScale(scale, scale);
		Zombie::SetupReanimLayers(&aReanim, aUseZombieType);

		if (theZombieType == ZombieType::ZOMBIE_DOOR)
		{
			aReanim.AssignRenderGroupToTrack("anim_screendoor", RENDER_GROUP_NORMAL);
			aReanim.AssignRenderGroupToTrack("Zombie_outerarm_screendoor", RENDER_GROUP_NORMAL);
		}
		else if (theZombieType == ZombieType::ZOMBIE_FLAG)
		{
			Reanimation aReanimFlag;
			aReanimFlag.OverrideScale(scale, scale);
			aReanimFlag.ReanimationInitializeType(aPosX, aPosY, ReanimationType::REANIM_FLAG);
			aReanimFlag.SetFramesForLayer("Zombie_flag");
			aReanimFlag.Draw(&aMemoryGraphics);
		}

		if (theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE) 
		{
			aReanim.AssignRenderGroupToTrack("anim_cone", RENDER_GROUP_HELMET);
		}
		else if (theZombieType == ZombieType::ZOMBIE_PAIL) 
		{
			aReanim.AssignRenderGroupToTrack("anim_bucket", RENDER_GROUP_HELMET);
		}

		aReanim.Draw(&aMemoryGraphics);

		if (theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || theZombieType == ZombieType::ZOMBIE_PAIL)
		{
			aReanim.mOverlayMatrix.m02 -= 2;
			aReanim.DrawRenderGroup(&aMemoryGraphics, RENDER_GROUP_HELMET);
		}
	}
	else if (aZombieDef.mReanimationType == ReanimationType::REANIM_BOSS)
	{
		Reanimation aReanim;
		aReanim.OverrideScale(scale, scale);
		aReanim.ReanimationInitializeType(-524.0f * scale, -88.0f * scale, aZombieDef.mReanimationType);
		aReanim.SetFramesForLayer("anim_head_idle");
		Reanimation aReanimDriver;
		aReanimDriver.OverrideScale(scale, scale);
		aReanimDriver.ReanimationInitializeType(46.0f * scale, 22.0f * scale, ReanimationType::REANIM_BOSS_DRIVER);
		aReanimDriver.SetFramesForLayer("anim_idle");

		aReanim.Draw(&aMemoryGraphics);
		aReanimDriver.Draw(&aMemoryGraphics);
		aReanim.AssignRenderGroupToTrack("boss_body1", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToTrack("boss_neck", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToTrack("boss_head2", RENDER_GROUP_HIDDEN);
		aReanim.Draw(&aMemoryGraphics);
	}
	else if (theZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		Reanimation aReanim;
		aReanim.OverrideScale(scale, scale);
		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		Reanimation aPropellerReanim;
		aPropellerReanim.OverrideScale(scale, scale);
		aPropellerReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aPropellerReanim.SetFramesForLayer("Propeller");
		aPropellerReanim.mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;

		aReanim.Draw(&aMemoryGraphics);
		aPropellerReanim.Draw(&aMemoryGraphics);
	}
	else if (theZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		// 卡图只画本体(绳索省略)。本体必须画在 810 高框的“靠下区域”: 上游的布局是
		// 把 210 高的本体子图贴在 (810-210)*scale 处、内部再偏移 (40*scale, 40*scale),
		// 即本体内容的图像坐标 = 640*scale + scale*local。卡槽的 y-=180、幽灵预览的
		// aOffsetY-=600、图鉴的 mTransY-=300 都是按这个布局调的, 不要改成“顶部区域”。
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(aPosX, 640.0f * scale, aZombieDef.mReanimationType);
		aReanim.OverrideScale(scale, scale);
		aReanim.Draw(&aMemoryGraphics);
	}
#ifdef _HAS_NEW_DANCERS
	else if (theZombieType == ZombieType::ZOMBIE_DANCER)
	{
		Reanimation aReanim;
		aReanim.OverrideScale(0.79872f * scale, 0.79872f * scale);
		aPosX += 8 * scale;
		aPosY += 32 * scale;

		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aReanim.PlayReanim("anim_moonwalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
		aReanim.Draw(&aMemoryGraphics);
	}
	else if (theZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		Reanimation aReanim;
		aReanim.OverrideScale(0.79872f * scale, 0.79872f * scale);
		aPosX += 8 * scale;
		aPosY += 32 * scale;

		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aReanim.PlayReanim("anim_armraise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
		aReanim.mAnimTime = 0.5f;
		aReanim.Draw(&aMemoryGraphics);
	}
#endif
	else if (theZombieType == ZombieType::ZOMBIE_BOBSLED)
	{
		{
			TodDrawImageScaledF(&aMemoryGraphics, IMAGE_ZOMBIE_BOBSLED_INSIDE, -55 * scale, 80 * scale, scale, scale);
		}

		{
			Reanimation aReanim;
			aReanim.OverrideScale(scale, scale);
			aPosX = 40.0f * scale;
			aPosY = 30.0f * scale;
			aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
			aReanim.PlayReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
			aReanim.mAnimTime = 1.0f;
			aReanim.Draw(&aMemoryGraphics);
		}

		{
			Reanimation aReanim;
			aReanim.OverrideScale(scale, scale);
			aPosX = 90.0f * scale;
			aPosY = 30.0f * scale;
			aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
			aReanim.PlayReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
			aReanim.mAnimTime = 1.0f;
			aReanim.Draw(&aMemoryGraphics);
		}

		{
			Reanimation aReanim;
			aReanim.OverrideScale(scale, scale);
			aPosX = 140.0f * scale;
			aPosY = 30.0f * scale;
			aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
			aReanim.PlayReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
			aReanim.mAnimTime = 1.0f;
			aReanim.Draw(&aMemoryGraphics);
		}

		{
			Reanimation aReanim;
			aReanim.OverrideScale(scale, scale);
			aPosX = 190.0f * scale;
			aPosY = 30.0f * scale;
			aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
			aReanim.PlayReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
			aReanim.mAnimTime = 1.0f;
			aReanim.Draw(&aMemoryGraphics);
		}

		{
			TodDrawImageScaledF(&aMemoryGraphics, IMAGE_ZOMBIE_BOBSLED1, -55 * scale, 80 * scale, scale, scale);
		}
	}
	else
	{
		const char* aTrackName = "anim_idle";
		if (theZombieType == ZombieType::ZOMBIE_POGO)
		{
			aTrackName = "anim_pogo";
		}
		else if (theZombieType == ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE)
		{
			aTrackName = "anim_idle";
			aPosX += 50 * scale;
		}
		else if (theZombieType == ZombieType::ZOMBIE_POLEVAULTER)
		{
			aTrackName = "anim_walk";
		}
		else if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR)
		{
			aPosY = 60.0f * scale;
		}
		else if (theZombieType == ZombieType::ZOMBIE_ZAMBONI)
		{
			aPosX += 50 * scale;
		}

		aMemoryGraphics.mScaleX *= scale;
		aMemoryGraphics.mScaleY *= scale;

		DrawReanimatorFrame(&aMemoryGraphics, aPosX, aPosY, aZombieDef.mReanimationType, aTrackName, DrawVariation::VARIATION_NORMAL, DrawFilterVariation::FILTERVARIATION_NONE, DrawBitVariation::BITVARIATION_NONE);
	}

	SDL_SetRenderTarget(LawnApp::mSDLRenderer, nullptr);

	int aCacheTexW = aMemoryImage->mWidth;
	int aCacheTexH = aMemoryImage->mHeight;
	MemoryImage* aConvertedZombie = ConvertSDL3ImageToMemoryImage(aMemoryImage);
	// 蹦极卡图尺寸最容易在高 DPI 机器上出问题, 单独记录一条便于远程诊断
	if (theZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		CacheDiag::Log("[img] zombie=bungee(20) logical=%dx%d tex=%dx%d scale=%.3f readback=%s",
			maxWidth, maxHeight, aCacheTexW, aCacheTexH, scale,
			(aConvertedZombie != nullptr && aConvertedZombie->mBits != nullptr) ? "bits" : "texture-fallback");
	}
	return aConvertedZombie;
}

MemoryImage* ReanimatorCache::GetZombieImage(ZombieType theZombieType)
{
	if (theZombieType < 0 || theZombieType >= ZombieType::NUM_CACHED_ZOMBIE_TYPES)
		return nullptr;
	if (mZombieImages[theZombieType] == nullptr && mZombieImageScales[theZombieType] >= 0.0f)
	{
		mZombieImages[theZombieType] = MakeCachedZombieFrame(theZombieType);
		mZombieImageScales[theZombieType] = mZombieImages[theZombieType] != nullptr ? mLastCacheScale : -1.0f;
	}
	return mZombieImages[theZombieType];
}

// 求图像非透明内容的包围盒(像素任一通道非 0 即视为内容)
static bool GetImageContentBounds(MemoryImage* theImage, int& theLeft, int& theTop, int& theRight, int& theBottom)
{
	if (theImage == nullptr || theImage->mBits == nullptr)
		return false;
	int w = theImage->mWidth;
	int h = theImage->mHeight;
	theLeft = w;
	theTop = h;
	theRight = -1;
	theBottom = -1;
	for (int y = 0; y < h; y++)
	{
		ulong* aRow = theImage->mBits + y * w;
		for (int x = 0; x < w; x++)
		{
			if (aRow[x] != 0)
			{
				if (x < theLeft) theLeft = x;
				if (x > theRight) theRight = x;
				if (y < theTop) theTop = y;
				if (y > theBottom) theBottom = y;
			}
		}
	}
	return theRight >= 0;
}

// 倭瓜压扁用: 把僵尸的实时身体动画(当前防具/朝向/体型)以"逻辑坐标=像素"渲染进 512x512 画布
// (矩阵只加画布半宽平移, 不乘显示器缩放), 再在像素空间以脚底为轴纵向压到 1/4。
// 返回的图可直接用僵尸原生的 g 变换在 (-256,-256) 处绘制——与活着时的渲染逐点重合,
// 即图案底部与活着时僵尸的底部对齐, 水平位置也完全一致。
// 回读不可用时返回“未压扁的静态快照纹理”(SDL3Image), 由 Zombie::Draw 用纵向压缩的
// 绘制矩形画出压扁效果(静态快照, 不是缩放活体动画), 保证异常机器上也能看到压扁图案。
MemoryImage* ReanimatorCache::MakeSquishedZombieFrame(Zombie* theZombie)
{
	const int CANVAS = 512;
	const int HALF = CANVAS / 2;

	float scale = 0.0f;
	MemoryImage* aMemoryImage = MakeBlankSDL3Image(CANVAS, CANVAS, &scale);
	mLastCacheScale = scale;
	if (aMemoryImage == nullptr)
	{
		CacheDiag::Log("[squish] 512x512 TARGET 纹理创建失败, 无法生成压扁图");
		return nullptr;
	}

	SDL_SetRenderTarget(LawnApp::mSDLRenderer, (SDL_Texture*)aMemoryImage->mD3DData);
	SDL_SetRenderDrawColor(LawnApp::mSDLRenderer, 0, 0, 0, SDL_ALPHA_TRANSPARENT);
	SDL_RenderClear(LawnApp::mSDLRenderer);

	// 僵尸局部坐标里脚底中心是 (30,120) (见 Zombie::UpdateReanim 的缩放补偿公式),
	// 所以快照里脚底 y = m12 + 120*m11。回读兜底时以这一行为轴做纵向压缩。
	int aFeetY = HALF + 120;
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(theZombie->mBodyReanimID);
	if (aBodyReanim != nullptr)
	{
		Graphics aMemoryGraphics(aMemoryImage);
		aMemoryGraphics.SetLinearBlend(true);

		// 平移矩阵(+半宽)使整个动画落进画布; 缩放/镜像(m00/m11)与补偿(m02/m12)全部原样保留
		SexyTransform2D aOldOverlay = aBodyReanim->mOverlayMatrix;
		aBodyReanim->mOverlayMatrix.m02 = aOldOverlay.m02 + HALF;
		aBodyReanim->mOverlayMatrix.m12 = aOldOverlay.m12 + HALF;
		aBodyReanim->Update();
		aFeetY = (int)(aBodyReanim->mOverlayMatrix.m12 + 120.0f * aBodyReanim->mOverlayMatrix.m11 + 0.5f);

		// 依次绘制各渲染组: 本体/头盔/头盔遮挡/护盾/护盾遮挡(与 Zombie::DrawReanim 一致,
		// 但不用其中的裁剪与颜色逻辑, 避免离屏渲染时整图被裁掉)
		aBodyReanim->DrawRenderGroup(&aMemoryGraphics, RENDER_GROUP_NORMAL);

		if (theZombie->mHelmType != HelmType::HELMTYPE_NONE && theZombie->mHelmType != HelmType::HELMTYPE_WALLNUT && theZombie->mHelmType != HelmType::HELMTYPE_TALLNUT)
			aBodyReanim->DrawRenderGroup(&aMemoryGraphics, RENDER_GROUP_HELMET);

		if (theZombie->mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE || theZombie->mHelmType == HelmType::HELMTYPE_BUCKET || theZombie->mHelmType == HelmType::HELMTYPE_FOOTBALL ||
			theZombie->mHelmType == HelmType::HELMTYPE_DIGGER || theZombie->mHelmType == HelmType::HELMTYPE_BLACK_FOOTBALL)
			aBodyReanim->DrawRenderGroup(&aMemoryGraphics, RENDER_GROUP_OVER_HELMET);

		if (theZombie->mShieldType != ShieldType::SHIELDTYPE_NONE)
			aBodyReanim->DrawRenderGroup(&aMemoryGraphics, RENDER_GROUP_SHIELD);

		if (theZombie->mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER || theZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR ||
			theZombie->mShieldType == ShieldType::SHIELDTYPE_TRASHCAN || theZombie->mShieldType == ShieldType::SHIELDTYPE_LADDER)
			aBodyReanim->DrawRenderGroup(&aMemoryGraphics, RENDER_GROUP_OVER_SHIELD);

		aBodyReanim->mOverlayMatrix = aOldOverlay;
		aBodyReanim->Update();
	}

	SDL_SetRenderTarget(LawnApp::mSDLRenderer, nullptr);
	MemoryImage* aFull = ConvertSDL3ImageToMemoryImage(aMemoryImage);
	if (aFull == nullptr)
		return nullptr;

	if (aFull->mBits == nullptr)
	{
		// 回读不可用: 保留 TARGET 纹理, 标记为“绘制时纵向压缩”的静态快照
		SDL3Image* aTexture = dynamic_cast<SDL3Image*>(aFull);
		if (aTexture != nullptr)
		{
			aTexture->mCacheSquishDrawFallback = true;
			aTexture->mCacheSquishFeetY = aFeetY;
			CacheDiag::Log("[squish] 回读不可用 -> 返回静态快照纹理 tex=%dx%d scale=%.3f feet=%d, 绘制时纵向压缩到 1/4",
				aTexture->mWidth, aTexture->mHeight, scale, aFeetY);
		}
		return aFull;
	}

	// 纹理按显示器缩放放大过, 裁回 512x512 逻辑区域(左上角)
	MemoryImage* aLogical = aFull;
	if (aFull->mWidth > CANVAS || aFull->mHeight > CANVAS)
	{
		aLogical = new MemoryImage();
		aLogical->Create(CANVAS, CANVAS);
		aLogical->mHasTrans = true;
		aLogical->mHasAlpha = true;
		ulong* aDst = aLogical->GetBits();
		for (int y = 0; y < CANVAS; y++)
			memcpy(aDst + y * CANVAS, aFull->mBits + y * aFull->mWidth, CANVAS * sizeof(ulong));
		delete aFull;
	}

	// 以内容包围盒底边(脚底)为轴, 像素空间纵向压到 1/4 (上方内容平均采样压向脚底)
	int aL, aT, aR, aB;
	if (!GetImageContentBounds(aLogical, aL, aT, aR, aB))
	{
		CacheDiag::Log("[squish] 快照没有内容(scale=%.3f tex=%dx%d)", scale, aLogical->mWidth, aLogical->mHeight);
		return aLogical;
	}
	CacheDiag::Log("[squish] ok tex=%dx%d scale=%.3f content=(%d,%d,%d,%d) feet_expected=%d",
		aLogical->mWidth, aLogical->mHeight, scale, aL, aT, aR, aB, aFeetY);

	MemoryImage* aSquashed = new MemoryImage();
	aSquashed->Create(CANVAS, CANVAS);
	aSquashed->mHasTrans = true;
	aSquashed->mHasAlpha = true;
	ulong* aDst = aSquashed->GetBits();
	memset(aDst, 0, CANVAS * CANVAS * sizeof(ulong));
	int aSquashTop = aB - (aB - aT) / 4;
	for (int y = aSquashTop; y <= aB; y++)
	{
		int aSrcBase = aT + (y - aSquashTop) * 4;
		ulong* aDstRow = aDst + y * CANVAS;
		for (int x = 0; x < CANVAS; x++)
		{
			unsigned int aSumA = 0, aSumR = 0, aSumG = 0, aSumB = 0;
			for (int k = 0; k < 4; k++)
			{
				int aSrcY = min(aSrcBase + k, aB);
				unsigned long aPixel = aLogical->mBits[aSrcY * CANVAS + x];
				aSumA += (aPixel >> 24) & 0xFF;
				aSumR += (aPixel >> 16) & 0xFF;
				aSumG += (aPixel >> 8) & 0xFF;
				aSumB += aPixel & 0xFF;
			}
			aDstRow[x] = ((aSumA / 4) << 24) | ((aSumR / 4) << 16) | ((aSumG / 4) << 8) | (aSumB / 4);
		}
	}
	delete aLogical;
	return aSquashed;
}

//0x46FDC0
void ReanimatorCache::ReanimatorCacheInitialize()
{
	mApp = (LawnApp*)gSexyAppBase;
	mLastCacheScale = 0.0f;
	for (int i = 0; i < SeedType::NUM_SEED_TYPES; i++)
	{
		mPlantImages[i] = nullptr;
		mPlantImageScales[i] = 0.0f;
	}
	for (int i = 0; i < LawnMowerType::NUM_MOWER_TYPES; i++)
	{
		mLawnMowers[i] = nullptr;
		mLawnMowerScales[i] = 0.0f;
	}
	for (int i = 0; i < ZombieType::NUM_CACHED_ZOMBIE_TYPES; i++)
	{
		mZombieImages[i] = nullptr;
		mZombieImageScales[i] = 0.0f;
	}
}

//0x46FED0
void ReanimatorCache::ReanimatorCacheDispose()
{
	for (int i = 0; i < SeedType::NUM_SEED_TYPES; i++)
	{
		delete mPlantImages[i];
		mPlantImages[i] = nullptr;
		mPlantImageScales[i] = 0.0f;
	}
	while (mImageVariationList.mSize != 0)
	{
		ReanimCacheImageVariation aImageVariation = mImageVariationList.RemoveHead();
		if (aImageVariation.mImage != nullptr)
			delete aImageVariation.mImage;
	}
	for (int i = 0; i < LawnMowerType::NUM_MOWER_TYPES; i++)
	{
		delete mLawnMowers[i];
		mLawnMowers[i] = nullptr;
		mLawnMowerScales[i] = 0.0f;
	}
	for (int i = 0; i < ZombieType::NUM_CACHED_ZOMBIE_TYPES; i++)
	{
		delete mZombieImages[i];
		mZombieImages[i] = nullptr;
		mZombieImageScales[i] = 0.0f;
	}
}

// 缓存图是“内容倍率 x 逻辑尺寸”的纹理/位图, 而绘制方的坐标按当前显示器倍率缩放过;
// 两者不一致(高 DPI 机器上纹理过大被迫降倍率时)时, 只补偿绘制缩放, 不补偿位置偏移,
// 这样内容在屏幕上的位置和大小都与正常机器逐像素一致。
static void GetCacheDrawScale(Graphics* g, float theCachedScale, float& theScaleX, float& theScaleY)
{
	theScaleX = g->mScaleX;
	theScaleY = g->mScaleY;
	if (theCachedScale > 0.0f)
	{
		float aDisplayScale = ReanimatorCacheGetDisplayScale();
		if (fabsf(theCachedScale - aDisplayScale) > 0.001f)
		{
			float aMul = aDisplayScale / theCachedScale;
			theScaleX *= aMul;
			theScaleY *= aMul;
		}
	}
}

//0x46FFB0
void ReanimatorCache::DrawCachedPlant(Graphics* g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation, DrawFilterVariation theFilterVariation, unsigned int theDrawBitVariation)
{
	TOD_ASSERT(theSeedType >= 0 && theSeedType < SeedType::NUM_SEED_TYPES);

	MemoryImage* aImage = nullptr;
	float aCachedScale = 0.0f;
	if (theDrawVariation != DrawVariation::VARIATION_NORMAL)
	{
		for (TodListNode<ReanimCacheImageVariation>* aNode = mImageVariationList.mHead; aNode != nullptr; aNode = aNode->mNext)
		{
			ReanimCacheImageVariation& aImageVariation = aNode->mValue;
			if (aImageVariation.mSeedType == theSeedType && aImageVariation.mDrawVariation == theDrawVariation && aImageVariation.mFilterVariation == theFilterVariation &&
				aImageVariation.mDrawBitVariation == theDrawBitVariation)
			{
				aImage = aImageVariation.mImage;
				aCachedScale = aImageVariation.mScale;
				break;
			}
		}

		if (aImage == nullptr)
		{
			aImage = MakeCachedPlantFrame(theSeedType, theDrawVariation, theFilterVariation, theDrawBitVariation);
			aCachedScale = aImage != nullptr ? mLastCacheScale : -1.0f;
			ReanimCacheImageVariation aNewImageVariation;
			aNewImageVariation.mSeedType = theSeedType;
			aNewImageVariation.mDrawVariation = theDrawVariation;
			aNewImageVariation.mFilterVariation = theFilterVariation;
			aNewImageVariation.mDrawBitVariation = theDrawBitVariation;
			aNewImageVariation.mImage = aImage;
			aNewImageVariation.mScale = aCachedScale;
			mImageVariationList.AddHead(aNewImageVariation);
		}
	}
	else if (theFilterVariation != DrawFilterVariation::FILTERVARIATION_NONE)
	{
		for (TodListNode<ReanimCacheImageVariation>* aNode = mImageVariationList.mHead; aNode != nullptr; aNode = aNode->mNext)
		{
			ReanimCacheImageVariation& aImageVariation = aNode->mValue;
			if (aImageVariation.mSeedType == theSeedType && aImageVariation.mDrawVariation == DrawVariation::VARIATION_NORMAL && aImageVariation.mFilterVariation == theFilterVariation &&
				aImageVariation.mDrawBitVariation == theDrawBitVariation)
			{
				aImage = aImageVariation.mImage;
				aCachedScale = aImageVariation.mScale;
				break;
			}
		}

		if (aImage == nullptr)
		{
			aImage = MakeCachedPlantFrame(theSeedType, DrawVariation::VARIATION_NORMAL, theFilterVariation, theDrawBitVariation);
			aCachedScale = aImage != nullptr ? mLastCacheScale : -1.0f;
			ReanimCacheImageVariation aNewImageVariation;
			aNewImageVariation.mSeedType = theSeedType;
			aNewImageVariation.mDrawVariation = DrawVariation::VARIATION_NORMAL;
			aNewImageVariation.mFilterVariation = theFilterVariation;
			aNewImageVariation.mDrawBitVariation = theDrawBitVariation;
			aNewImageVariation.mImage = aImage;
			aNewImageVariation.mScale = aCachedScale;
			mImageVariationList.AddHead(aNewImageVariation);
		}
	}
	else if (theDrawBitVariation != DrawBitVariation::BITVARIATION_NONE)
	{
		for (TodListNode<ReanimCacheImageVariation>* aNode = mImageVariationList.mHead; aNode != nullptr; aNode = aNode->mNext)
		{
			ReanimCacheImageVariation& aImageVariation = aNode->mValue;
			if (aImageVariation.mSeedType == theSeedType && aImageVariation.mDrawVariation == DrawVariation::VARIATION_NORMAL && 
				aImageVariation.mFilterVariation == DrawFilterVariation::FILTERVARIATION_NONE && aImageVariation.mDrawBitVariation == theDrawBitVariation)
			{
				aImage = aImageVariation.mImage;
				aCachedScale = aImageVariation.mScale;
				break;
			}
		}

		if (aImage == nullptr)
		{
			aImage = MakeCachedPlantFrame(theSeedType, DrawVariation::VARIATION_NORMAL, theFilterVariation, theDrawBitVariation);
			aCachedScale = aImage != nullptr ? mLastCacheScale : -1.0f;
			ReanimCacheImageVariation aNewImageVariation;
			aNewImageVariation.mSeedType = theSeedType;
			aNewImageVariation.mDrawVariation = DrawVariation::VARIATION_NORMAL;
			aNewImageVariation.mFilterVariation = DrawFilterVariation::FILTERVARIATION_NONE;
			aNewImageVariation.mDrawBitVariation = theDrawBitVariation;
			aNewImageVariation.mImage = aImage;
			aNewImageVariation.mScale = aCachedScale;
			mImageVariationList.AddHead(aNewImageVariation);
		}
	}
	else
	{
		aImage = mPlantImages[(int)theSeedType];
		aCachedScale = mPlantImageScales[(int)theSeedType];
		if (aImage == nullptr && aCachedScale >= 0.0f)
		{
			aImage = MakeCachedPlantFrame(theSeedType, DrawVariation::VARIATION_NORMAL, DrawFilterVariation::FILTERVARIATION_NONE);
			aCachedScale = aImage != nullptr ? mLastCacheScale : -1.0f;
			mPlantImages[(int)theSeedType] = aImage;
			mPlantImageScales[(int)theSeedType] = aCachedScale;
		}
	}

	if (aImage == nullptr)
		return;

	int aOffsetX, aOffsetY, aWidth, aHeight;
	GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);

	float aDrawScaleX, aDrawScaleY;
	GetCacheDrawScale(g, aCachedScale, aDrawScaleX, aDrawScaleY);
	// 位置偏移仍然用原 g 缩放(见 GetCacheDrawScale 注释: 只补偿绘制缩放)
	TodDrawImageScaledF(g, aImage, thePosX + (aOffsetX * g->mScaleX), thePosY + (aOffsetY * g->mScaleY), aDrawScaleX, aDrawScaleY);
}

//0x470110
void ReanimatorCache::DrawCachedMower(Graphics* g, float thePosX, float thePosY, LawnMowerType theMowerType, DrawFilterVariation theFilterVariation)
{
	TOD_ASSERT(theMowerType >= 0 && theMowerType < LawnMowerType::NUM_MOWER_TYPES);

	if (mLawnMowers[(int)theMowerType] == nullptr)
	{
		if (mLawnMowerScales[(int)theMowerType] < 0.0f)
			return;
		mLawnMowers[(int)theMowerType] = MakeCachedMowerFrame(theMowerType);
		mLawnMowerScales[(int)theMowerType] = mLawnMowers[(int)theMowerType] != nullptr ? mLastCacheScale : -1.0f;
	}
	if (mLawnMowers[(int)theMowerType] == nullptr)
		return;
	float aDrawScaleX, aDrawScaleY;
	GetCacheDrawScale(g, mLawnMowerScales[(int)theMowerType], aDrawScaleX, aDrawScaleY);
	TodDrawImageScaledF(g, mLawnMowers[(int)theMowerType], thePosX - 20.0f, thePosY, aDrawScaleX, aDrawScaleY);
}

//0x470170
void ReanimatorCache::DrawCachedZombie(Graphics* g, float thePosX, float thePosY, ZombieType theZombieType, DrawFilterVariation theFilterVariation)
{
	TOD_ASSERT(theZombieType >= 0 && theZombieType < ZombieType::NUM_CACHED_ZOMBIE_TYPES);

	if (mZombieImages[(int)theZombieType] == nullptr)
	{
		if (mZombieImageScales[(int)theZombieType] < 0.0f)
			return;
		mZombieImages[(int)theZombieType] = MakeCachedZombieFrame(theZombieType);
		mZombieImageScales[(int)theZombieType] = mZombieImages[(int)theZombieType] != nullptr ? mLastCacheScale : -1.0f;
	}
	if (mZombieImages[(int)theZombieType] == nullptr)
		return;
	float aDrawScaleX, aDrawScaleY;
	GetCacheDrawScale(g, mZombieImageScales[(int)theZombieType], aDrawScaleX, aDrawScaleY);
	TodDrawImageScaledF(g, mZombieImages[(int)theZombieType], thePosX, thePosY, aDrawScaleX, aDrawScaleY);
}

