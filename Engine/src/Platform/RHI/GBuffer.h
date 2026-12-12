#pragma once

#include <Core/Common.h>
#include <Classes/Assets/Image.h>
#include <Platform/RHI/AFramebuffer.h>
#include <Platform/RHI/ATexture.h>

namespace Refraction::Engine::Platform {
	class GBuffer : public Singleton<GBuffer> {
	public:
		static void SetShaderTextureIDs();

		GBuffer() = default;
		~GBuffer() = default;

		// Initialises framebuffers
		bool Init(int viewWidth, int viewHeight);
		// Regenerates the framebuffers for a new viewport size
		bool Regenerate(int viewWidth, int viewHeight);

		Common::Ref<Assets::Image> GetLastRenderedFrame();
		Common::Ref<ATexture> GetLightingOutput() const { return mMainFBO ? mMainFBO->GetColorAttachment(4) : Common::Ref<ATexture>{}; }
		Common::Ref<ATexture> GetCFAAEdgeMask() const { return mCFAAFBO ? mCFAAFBO->GetColorAttachment(4) : Common::Ref<ATexture>{}; }

		void StartFrame() const;
		void BindGeometryPass() const;
		void BindCFAAEdgePass() const;
		void BindCFAAGeometryPass() const;
		void BindLightingPass() const;
		void BindPostProcessPass() const;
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
