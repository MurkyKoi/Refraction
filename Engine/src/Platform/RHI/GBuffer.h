#pragma once

#include <Core/Common.h>
#include <Classes/Assets/Image.h>
#include <Platform/RHI/AFramebuffer.h>
#include <Platform/RHI/ATexture.h>

namespace Refraction::Engine::Platform {
	class GBuffer : public Singleton<GBuffer> {
	public:
		GBuffer() = default;
		~GBuffer() = default;

		Common::Ref<Assets::Image> GetLastRenderedFrame();

		// Initialises the GBuffer textures
		bool Init(int viewWidth, int viewHeight);
		// Regenerates the GBuffer for a new viewport size
		bool Regenerate(int viewWidth, int viewHeight);

		static void SetShaderTextureIDs();

		void StartFrame() const;
		void BindGeometryPass() const;
		void BindCFAAEdgePass() const;
		void BindCFAAGeometryPass() const;
		void BindLightingPass() const;
		void BindFinalPass() const;
		void BindCFAATexturesForSampling() const;
		void BindTextures() const;

	protected:
		Common::Shared<AFramebuffer> mMainFBO;
		Common::Shared<AFramebuffer> mCFAAFBO;
		UUIDValue mFinalImageUUID = 0;

		void Cleanup();
	};
}
