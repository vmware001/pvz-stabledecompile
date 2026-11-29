#ifndef __SDL3IMAGE_H__
#define __SDL3IMAGE_H__

#include <SDL3/SDL.h>
#include "MemoryImage.h"

namespace Sexy
{
	class SDL3Image : public MemoryImage
	{
		public:
			enum SDL_BlendModes {
				NONE = -1,
				BLEND,
				ADD,
				BLEND_PREMUL,
				ADD_PREMUL,
				MOD,
				MUL
			};
			Uint32					GetBlendMode(SDL_BlendModes theDrawMode);
		public:
			SDL_Renderer* mRenderer;
			SDL_Texture* GetTexture(Image* image);
			// ---- 离屏缓存图专用元信息(ReanimatorCache 使用) ----
			// 纹理内容相对逻辑像素的实际渲染倍率(高 DPI 机器上纹理过大时会自动降倍率,
			// 绘制缓存图时按 显示器倍率/该倍率 补偿, 保证视觉尺寸不变)。
			float			mCacheContentScale = 1.0f;
			// 回读不可用时的倭瓜压扁兜底: 本图是“未压扁”的静态快照纹理,
			// 由 Zombie::Draw 用纵向压缩的绘制矩形画出压扁效果(不是缩放活体动画)。
			bool			mCacheSquishDrawFallback = false;
			// 压扁兜底: 纹理中僵尸脚底所在 y(画布像素), 压缩时以该行为轴。
			int				mCacheSquishFeetY = 0;
		public:
			SDL3Image(SDL_Renderer* renderer);
			virtual ~SDL3Image();

			void					SetLinearBlend(SDL_Texture* theTexture, bool blend, bool pixelart);

			virtual bool			PolyFill3D(const Point theVertices[], int theNumVertices, const Rect* theClipRect, const Color& theColor, int theDrawMode, int tx, int ty, bool convex);

			virtual void			FillRect(const Rect& theRect, const Color& theColor, int theDrawMode);
			virtual void			DrawRect(const Rect& theRect, const Color& theColor, int theDrawMode);
			virtual void			ClearRect(const Rect& theRect);
			virtual void			DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor, int theDrawMode);
			virtual void			DrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor, int theDrawMode);
			virtual void			FillScanLines(Span* theSpans, int theSpanCount, const Color& theColor, int theDrawMode);
			virtual void			FillScanLinesWithCoverage(Span* theSpans, int theSpanCount, const Color& theColor, int theDrawMode, const BYTE* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight);
			virtual void			Blt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode, bool blend, bool pixelart);
			virtual void			BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool blend, bool pixelart);
			virtual void			BltRotated(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY, bool blend, bool pixelart);
			virtual void			StretchBlt(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool blend, bool pixelart);
			virtual void			BltMatrix(Image* theImage, float x, float y, const SexyMatrix3& theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect& theSrcRect, bool blend, bool pixelart);
			virtual void			BltTrianglesTex(Image* theTexture, const TriVertex theVertices[][3], int theNumTriangles, const Rect& theClipRect, const Color& theColor, int theDrawMode, float tx, float ty, bool blend, bool pixelart);

			virtual void			BltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode, bool blend, bool pixelart);
			virtual void			StretchBltMirror(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool blend, bool pixelart);
	};
}

#endif