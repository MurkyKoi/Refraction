#include <Settings.h>
#include <Classes/Assets/Shader.h>
#include <Interface/AssetManager.h>

#include "GBuffer.h"

namespace Refraction::Engine::Platform {
	void GBuffer::SetShaderTextureIDs() {
		Common::Ref<Assets::Shader> gbufferWeak;
		Common::Ref<Assets::Shader> cfaaEdgeWeak;
		Common::Ref<Assets::Shader> cfaaGeomWeak;
		Common::Ref<Assets::Shader> lightingWeak;
		Common::Ref<Assets::Shader> fxaaWeak;

		AssetManager::Try([&](const Common::Shared<AssetManager>& assetManager) {
			gbufferWeak = assetManager->GetAsset<Assets::Shader>("gbufferShader");
			cfaaEdgeWeak = assetManager->GetAsset<Assets::Shader>("CFAAEdgePass");
			cfaaGeomWeak = assetManager->GetAsset<Assets::Shader>("CFAAGeomPass");
			lightingWeak = assetManager->GetAsset<Assets::Shader>("lightingShader");
			fxaaWeak = assetManager->GetAsset<Assets::Shader>("FXAAPostProcess");
		});

		// GBuffer samplers
		if (const auto shader = gbufferWeak.lock()) {
			shader->Activate();
			shader->SetUniformInt("tDiffuse", 0);
			shader->SetUniformInt("tSpecular", 1);
		}

		// CFAA Edge pass samplers
		if (const auto shader = cfaaEdgeWeak.lock()) {
			shader->Activate();
			shader->SetUniformInt("gNormal", 1);
			shader->SetUniformInt("gDepth", 4);
		}

		// CFAA Geometry pass samplers
		if (const auto shader = cfaaGeomWeak.lock()) {
			shader->Activate();
			shader->SetUniformInt("tDiffuse", 0);
			shader->SetUniformInt("tSpecular", 1);
			shader->SetUniformInt("gCFAAEdge", 2);
		}

		// Lighting shader samplers
		if (const auto shader = lightingWeak.lock()) {
			shader->Activate();
			// Native resolution GBuffer (units 0-4)
			shader->SetUniformInt("gDiffuse", 0);
			shader->SetUniformInt("gNormal", 1);
			shader->SetUniformInt("gPosition", 2);
			shader->SetUniformInt("gSMR", 3);
			shader->SetUniformInt("gDepth", 4);
			// CFAA GBuffer + data (units 5-9)
			shader->SetUniformInt("gCFAADiffuse", 5);
			shader->SetUniformInt("gCFAANormal", 6);
			shader->SetUniformInt("gCFAASMR", 7);
			shader->SetUniformInt("gCFAADepth", 8);
			shader->SetUniformInt("gCFAAData", 9);
		}

		if (const auto shader = fxaaWeak.lock()) {
			shader->Activate();
			shader->SetUniformInt("tScreen", 0);
			shader->SetUniformInt("gCFAAData", 9);
		}
	}

	bool GBuffer::Init(const int viewWidth, const int viewHeight) {
		const auto& graphicsSettings = Settings::CurrentSettings->Graphics;
		const auto scale = graphicsSettings.CFAAEnabled ? graphicsSettings.CFAAScale : 1;

		const FramebufferSpecification mainSpec{
			.Width = viewWidth,
			.Height = viewHeight,
			.Attachments = {
				{ .Format = TextureFormat::RGB8 }, // Diffuse
				{ .Format = TextureFormat::RGBA16F }, // Normal
				{ .Format = TextureFormat::RGBA16F }, // Position
				{ .Format = TextureFormat::RGB8 }, // SMR
				{ .Format = TextureFormat::RGBA16F, .Filtering = TextureFiltering::BILINEAR }, // Final output
				{ .Format = TextureFormat::RGB8, .Filtering = TextureFiltering::BILINEAR }, // Post-process output
				{ .Format = TextureFormat::NONE } // Depth
			}
		};

		mMainFBO = AFramebuffer::CreateFramebuffer(mainSpec);
		if (!mMainFBO) return false;

		if (graphicsSettings.CFAAEnabled) {
			const FramebufferSpecification cfaaSpec{
				.Width = viewWidth * scale,
				.Height = viewHeight * scale,
				.Attachments = {
					{ .Format = TextureFormat::RGB8 }, // CFAA Diffuse
					{ .Format = TextureFormat::RGBA16F }, // CFAA Normal
					{ .Format = TextureFormat::RGB8 }, // CFAA SMR
					{ .Format = TextureFormat::RGB8 }, // CFAA Data
					{ .Format = TextureFormat::NONE } // Depth
				}
			};

			mCFAAFBO = AFramebuffer::CreateFramebuffer(cfaaSpec);
			if (!mCFAAFBO) return false;
		}

		return true;
	}

	bool GBuffer::Regenerate(const int viewWidth, const int viewHeight) {
		const auto& graphicsSettings = Settings::CurrentSettings->Graphics;
		const auto scale = graphicsSettings.CFAAEnabled ? graphicsSettings.CFAAScale : 1;

		if (!mMainFBO) { if (!Init(viewWidth, viewHeight)) return false;
		} else if (!mMainFBO->Regenerate(viewWidth, viewHeight)) return false;

		if (graphicsSettings.CFAAEnabled) {
			if (!mCFAAFBO) {
				const FramebufferSpecification cfaaSpec{
					.Width = viewWidth * scale,
					.Height = viewHeight * scale,
					.Attachments = {
						{ .Format = TextureFormat::RGB8 }, // CFAA Diffuse
						{ .Format = TextureFormat::RGBA16F }, // CFAA Normal
						{ .Format = TextureFormat::RGB8 }, // CFAA SMR
						{ .Format = TextureFormat::RGB8 }, // CFAA Data
						{ .Format = TextureFormat::NONE } // Depth
					}
				};
				mCFAAFBO = AFramebuffer::CreateFramebuffer(cfaaSpec);
				if (!mCFAAFBO) return false;
			} else if (!mCFAAFBO->Regenerate(viewWidth * scale, viewHeight * scale)) return false;
		} else mCFAAFBO.reset();

		// Cache new mMainFBO->mFinal
		if (mFinalImageUUID) GetLastRenderedFrame();

		return true;
	}

	Common::Ref<Assets::Image> GBuffer::GetLastRenderedFrame() {
		Common::Ref<Assets::Image> imgWeak;
		AssetManager::Try([&](const Common::Shared<AssetManager>& manager) {
			if (!mFinalImageUUID) {
				// Generate new image
				imgWeak = manager->MakeVolatile<Assets::Image>();
				if (const auto img = imgWeak.lock()) {
					mFinalImageUUID = img->GetUUID();
				}
			} else {
				// Get existing image (or regenerate if invalid)
				imgWeak = manager->GetAsset<Assets::Image>(mFinalImageUUID);
				if (imgWeak.expired()) {
					imgWeak = manager->MakeVolatile<Assets::Image>();
					if (const auto img = imgWeak.lock()) {
						mFinalImageUUID = img->GetUUID();
					}
				}
			}
		});
		// Update texture
		if (auto img = imgWeak.lock(); img && mMainFBO) {
			img->mTexture = mMainFBO->GetColorAttachment(4);
			return img;
		}
		return {};
	}

	void GBuffer::StartFrame() const {
		if (!mMainFBO) return;
		// Clear mFinal
		mMainFBO->ClearColorAttachment(4, { 0.0f, 0.0f, 0.0f, 1.0f });

		/*
		// Clear mCFAAData as it may otherwise leave residue such as when using wireframe mode
		if (mCFAAFBO) {
			mCFAAFBO->ClearColorAttachment(4, { 0.0f, 0.0f, 0.0f, 1.0f });
		}
		*/
	}

	void GBuffer::BindGeometryPass() const {
		if (!mMainFBO) return;
		mMainFBO->Bind();
		mMainFBO->BindDrawBuffers({ 0, 1, 2, 3 });
	}

	void GBuffer::BindCFAAEdgePass() const {
		if (!mCFAAFBO) return;
		mCFAAFBO->Bind();
		mCFAAFBO->BindDrawBuffers({ 3 });
	}

	void GBuffer::BindCFAAGeometryPass() const {
		if (!mCFAAFBO) return;
		mCFAAFBO->Bind();
		mCFAAFBO->ClearColorAttachment(1, { 2.0f, 2.0f, 0.0f, 0.0f }); // Clear normal buffer with sentinel value for lighting pass check
		mCFAAFBO->BindDrawBuffers({ 0, 1, 2 });
		if (const auto edgeMask = mCFAAFBO->GetColorAttachment(3).lock()) {
			edgeMask->Activate(2);
		}
	}


	void GBuffer::BindLightingPass() const {
		if (!mMainFBO) return;
		mMainFBO->Bind();
		mMainFBO->BindDrawBuffers({ 4 });
		BindTextures();
	}

	void GBuffer::BindPostProcessPass() const {
		if (!mMainFBO) return;
		mMainFBO->Bind();
		mMainFBO->BindDrawBuffers({ 5 });
		if (const auto litTex = mMainFBO->GetColorAttachment(4).lock()) litTex->Activate(0);
		if (mCFAAFBO) {
			if (const auto edgeMask = mCFAAFBO->GetColorAttachment(3).lock()) edgeMask->Activate(9);
		}
	}

	void GBuffer::BindFinalPass() const {
		if (!mMainFBO) return;
		mMainFBO->Unbind();
		const bool usePost = Settings::CurrentSettings->Graphics.CFAAEnabled && !Settings::CurrentSettings->Graphics.WireframeEnabled;
		mMainFBO->BindForRead(usePost ? 5 : 4); // Use post-process output if post-processing
	}

	void GBuffer::BindCFAATexturesForSampling() const {
		if (!mCFAAFBO) return;
		// Bind color attachments 0-2 to texture units 5-7
		for (uint32_t i = 0; i < 3; ++i) {
			if (const auto tex = mCFAAFBO->GetColorAttachment(i).lock()) {
				tex->Activate(i + 5);
			}
		}
		// Bind depth attachment to texture unit 8
		if (const auto depth = mCFAAFBO->GetDepthAttachment().lock()) { depth->Activate(8); }
		// Bind CFAAData to texture unit 9
		if (const auto edgeMask = mCFAAFBO->GetColorAttachment(3).lock()) {
			edgeMask->Activate(9);
		}
	}

	void GBuffer::BindTextures() const {
		if (!mMainFBO) return;
		// Bind color attachments 0-3 to units 0-3
		for (uint32_t i = 0; i < 4; ++i) {
			if (const auto tex = mMainFBO->GetColorAttachment(i).lock()) {
				tex->Activate(i);
			}
		}
		// Bind depth attachment to unit 4
		if (const auto depth = mMainFBO->GetDepthAttachment().lock()) {
			depth->Activate(4);
		}
	}

	void GBuffer::Cleanup() {
		mMainFBO.reset();
		mCFAAFBO.reset();
	}
}
