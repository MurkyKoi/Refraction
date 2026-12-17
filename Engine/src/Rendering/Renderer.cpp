#include <GLAD/glad.h>
#include <GLFW/glfw3.h>

#include <Classes/Components/Mesh.h>
#include "Models/BaseLight.h"
#include "Settings.h"

#include "Renderer.h"

#include <Core/Profiler.h>

static glm::mat4 NativeToGLMMat4(Refraction::Math::Matrix4 m) {
	return {m[0][0], m[0][1], m[0][2], m[0][3], m[1][0], m[1][1], m[1][2], m[1][3], m[2][0], m[2][1], m[2][2], m[2][3], m[3][0], m[3][1], m[3][2], m[3][3]};
}

namespace Refraction::Engine {
	Renderer::Renderer() = default;

	static Math::Matrix4 projectionMatrix;
	static std::chrono::steady_clock::time_point timeRenderLast;
	static std::chrono::steady_clock::time_point timeTickLast;
	static auto defaultProjection = Math::Frustum(1, 1, 90.0f, 0.1f, 1000.0f);
	static auto defaultView = Math::Transform();

	void Renderer::Init() {
		mState = RendererState::INIT;
		Log::Render.Info("Initializing...");

		mViewportRect = Math::Rect(Settings::CurrentSettings->Window.Width, Settings::CurrentSettings->Window.Height);
		mViewportRectLast = mViewportRect;

		glEnable(GL_DEPTH_TEST);
		glDisable(GL_BLEND);

		glfwGetCurrentContext();

		Log::Render.Info("Creating G-Buffer...");
		mGBuffer = Platform::GBuffer::MakeInstance().lock();
		if (!mGBuffer->Init(mViewportRect.w, mViewportRect.h)) throw;

		Log::Render.Info("Creating default uniform buffer object...");
		projectionMatrix = Math::Matrix4::Perspective(defaultProjection);
		const sUBO initData = {
			.viewMatrix = NativeToGLMMat4(defaultView.ToMatrix()),
			.perspectiveMatrix = NativeToGLMMat4(projectionMatrix)
		};
		mUBO = new UniformBufferObject(initData);

		Log::Render.Info("Initialising post-process stack...");
		mPostProcessStack = Common::NewShared<PostProcessStack>();

		mStartTickTime = std::chrono::steady_clock::now();
		mStartRenderTime = std::chrono::steady_clock::now();
		timeTickLast = mStartTickTime;
		timeRenderLast = mStartRenderTime;

		Log::Render.Info("Initialisation complete");
		mState = RendererState::RUNNING;
	}

	static unsigned int quadVAO = 0;
	static unsigned int quadVBO;
	static void renderQuad() {
		if (quadVAO == 0) {
			constexpr float quadVertices[] = {
				// positions        // texture Coords
				-1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
				-1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
				 1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
				 1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
			};
			// setup plane VAO
			glGenVertexArrays(1, &quadVAO);
			glGenBuffers(1, &quadVBO);
			glBindVertexArray(quadVAO);
			glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
			glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
			glEnableVertexAttribArray(0);
			glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), static_cast<void *>(nullptr));
			glEnableVertexAttribArray(1);
			glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));
		}
		glBindVertexArray(quadVAO);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glBindVertexArray(0);
	}

	void Renderer::RenderFrame(const Common::Shared<Project>& projectInstance) {
		const auto timeNow = std::chrono::steady_clock::now();
		mDeltaRenderTime = std::chrono::duration<double>(timeNow - timeRenderLast).count();
		mElapsedRenderTime = std::chrono::duration<double>(timeNow - mStartRenderTime).count();
		timeRenderLast = timeNow;

		if (const auto profiler = Profiler::Get()) {
			profiler->SetRenderDeltaTime(mDeltaRenderTime);
			profiler->SetElapsedTime(mElapsedRenderTime);
		}

		Components::Mesh::FrameMeshCount = 0;
		Components::Mesh::FrameVertexCount = 0;

		// Skip if no project or scene loaded (projects may load asynchronously so this prevents issues) or no active camera
		if (!projectInstance->IsLoaded()) return;
		if (projectInstance->GetActiveScene().expired()) return;
		if (!Objects::Camera::ActiveCamera) return;

		if (mFinalOutput.expired()) {
			mFinalOutput = mGBuffer->GetLastRenderedFrame();
		}

		AssetManager::Try([&](const Common::Shared<AssetManager>& assetManager) {
			const auto& graphicsSettings = Settings::CurrentSettings->Graphics;
			if (mGeomPassShader.expired()) {
				mGeomPassShader = assetManager->GetAsset<Assets::Shader>("gbufferShader");
			}
			if (mLightingPassShader.expired()) {
				mLightingPassShader = assetManager->GetAsset<Assets::Shader>("lightingShader");
				const auto shader = mLightingPassShader.lock();
				shader->Activate();
				shader->SetUniformVec3("ambient", Math::Vector3(0.2f));
				mGBuffer->SetShaderTextureIDs();
			}
			if (graphicsSettings.CFAAEnabled) {
				auto refreshUniforms = false;
				if (mCFAAEdgeShader.expired()) {
					mCFAAEdgeShader = assetManager->GetAsset<Assets::Shader>("CFAAEdgePass");
					refreshUniforms = true;
				}
				if (mCFAAGeomShader.expired()) {
					mCFAAGeomShader = assetManager->GetAsset<Assets::Shader>("CFAAGeomPass");
					refreshUniforms = true;
				}

				if (refreshUniforms) mGBuffer->SetShaderTextureIDs();
			}
			if (mSkyShader.expired()) {
				mSkyShader = assetManager->GetAsset<Assets::Shader>("DefaultSky");
			}

			// CFAA fallback
			if(!mPostProcessStack->GetEffect("CFAA_FXAA_Fallback")) {
				if (const auto fxaaWeak = assetManager->GetAsset<Assets::Shader>("FXAAPostProcess"); !fxaaWeak.expired()) {
					mPostProcessStack->AddEffect({
						.Name = "CFAA_FXAA_Fallback",
						.Shader = fxaaWeak,
						.IsEnabled = [] {
							const auto& gfx = Settings::CurrentSettings->Graphics;
							return gfx.CFAAEnabled && !gfx.WireframeEnabled && gfx.ViewportDataView == 0;
						},
						.BindUniforms = [this](const Common::Shared<Assets::Shader>& shader) {
							if (const auto edgeMask = mGBuffer->GetCFAAEdgeMask().lock()) {
								edgeMask->Activate(1);
								shader->SetUniformInt("gCFAAData", 1);
							}
							shader->SetUniformInt("dataView", Settings::CurrentSettings->Graphics.ViewportDataView);
						}
					});
				}
			}
		});

		UpdateUniformBuffers();

		mGBuffer->StartFrame();

		// Draw scene
		DSPassGeometry(projectInstance);
		DSPassLighting();
		DSPassFinal();
	}

	static auto cfaaLastScale = 1;
	void Renderer::UpdateUniformBuffers() {
		const auto& graphicsSettings = Settings::CurrentSettings->Graphics;
		const auto& camera = Objects::Camera::ActiveCamera;
		if (!camera) return;
		sUBO newData{};
		newData.viewMatrix = NativeToGLMMat4(camera->GetViewMatrix());

		auto gbufferRegen = false;
		if (mViewportRectLast != mViewportRect) {
			if (!mGBuffer->Regenerate(mViewportRect.w, mViewportRect.h)) throw;
			gbufferRegen = true;
			if (!mPostProcessStack->Resize(mViewportRect.w, mViewportRect.h)) throw;
			glViewport(0, 0, mViewportRect.w, mViewportRect.h);
			camera->mFrustum.w = mViewportRect.w;
			camera->mFrustum.h = mViewportRect.h;
			projectionMatrix = Math::Matrix4::Perspective(camera->mFrustum);
			mViewportRectLast = mViewportRect;
		}
		if (const auto& cfaaEnabled = graphicsSettings.CFAAEnabled; mCFAALastState != cfaaEnabled) {
			mCFAALastState = cfaaEnabled;
			// Regenerate GBuffer to rescale GBuffer frames
			if (!mGBuffer->Regenerate(mViewportRect.w, mViewportRect.h)) throw;
			gbufferRegen = true;
		}
		if (const auto& cfaaScale = graphicsSettings.CFAAScale; cfaaLastScale != cfaaScale) {
			cfaaLastScale = cfaaScale;
			// Regenerate GBuffer to rescale GBuffer frames
			if (!mGBuffer->Regenerate(mViewportRect.w, mViewportRect.h)) throw;
			gbufferRegen = true;
			mFinalOutput = mGBuffer->GetLastRenderedFrame();
		}
		if (const auto& wireframeEnabled = graphicsSettings.WireframeEnabled; wireframeEnabled != mWireframeMode) {
			mWireframeMode = wireframeEnabled;
			//mGBuffer->GetLastRenderedFrame(); // Tell GBuffer to switch between post-process output
		}
		if (gbufferRegen) mFinalOutput = mGBuffer->GetLastRenderedFrame();
		newData.perspectiveMatrix = NativeToGLMMat4(projectionMatrix);
		mUBO->UploadNewData(newData);
	}

	void Renderer::Cleanup() {
		mState = RendererState::CLEANUP;

		Log::Render.Info("Cleaning up...");

		glfwTerminate();
	}


	// Deferred Shading

	void Renderer::DSPassGeometry(const Common::Shared<Project>& projectInstance) const {
		const auto& graphicsSettings = Settings::CurrentSettings->Graphics;
		const auto scene = projectInstance->GetActiveScene().lock();
		const bool cfaaActive = graphicsSettings.CFAAEnabled && !graphicsSettings.WireframeEnabled;

		glDisable(GL_SCISSOR_TEST);

		mGBuffer->BindGeometryPass();
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glViewport(0, 0, mViewportRect.w, mViewportRect.h);
		const auto shader = mGeomPassShader.lock();
		shader->Activate();

		if (graphicsSettings.WireframeEnabled) {
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		}

		scene->RenderScene(projectInstance->GetGlobalObjects(), mDeltaRenderTime);

		if (graphicsSettings.WireframeEnabled) {
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		}

		if (cfaaActive) {
			const int upscaledW = mViewportRect.w * graphicsSettings.CFAAScale;
			const int upscaledH = mViewportRect.h * graphicsSettings.CFAAScale;

			// Generate edge mask
			mGBuffer->BindCFAAEdgePass();
			glViewport(0, 0, upscaledW, upscaledH);
			glClear(GL_COLOR_BUFFER_BIT);
			glDisable(GL_DEPTH_TEST);
			glDepthMask(GL_FALSE);

			const auto edgeShader = mCFAAEdgeShader.lock();
			edgeShader->Activate();
			edgeShader->SetUniformInt("CFAAScale", graphicsSettings.CFAAScale);
			edgeShader->SetUniformFloat("viewNear", Objects::Camera::ActiveCamera->mFrustum.zNear);
			edgeShader->SetUniformFloat("viewFar", Objects::Camera::ActiveCamera->mFrustum.zFar);
			mGBuffer->BindTextures();
			renderQuad();

			glDepthMask(GL_TRUE);
			glEnable(GL_DEPTH_TEST);

			// Supersample scene
			mGBuffer->BindCFAAGeometryPass();
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glViewport(0, 0, upscaledW, upscaledH);

			const auto cfaaGeomShader = mCFAAGeomShader.lock();
			cfaaGeomShader->Activate();
			//cfaaGeomShader->SetUniformInt("CFAAScale", graphicsSettings.CFAAScale);

			if (graphicsSettings.WireframeEnabled) {
				glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			}

			// Force meshes to draw with CFAA geometry pass shader
			Assets::Shader::Override = mCFAAGeomShader;
			scene->RenderScene(projectInstance->GetGlobalObjects(), mDeltaRenderTime);
			Assets::Shader::Override.reset();

			if (graphicsSettings.WireframeEnabled) {
				glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			}
		}
	}

	void Renderer::DSPassLighting() const {
		const auto& graphicsSettings = Settings::CurrentSettings->Graphics;
		const bool cfaaActive = graphicsSettings.CFAAEnabled;
		mGBuffer->BindLightingPass();
		glViewport(0, 0, mViewportRect.w, mViewportRect.h);

		const auto lightShader = mLightingPassShader.lock();

		lightShader->Activate();
		//for (auto i = 0; i < mLoadedScene->mLights.size(); i++) {
		//	const auto light = mLoadedScene->mLights[i];
		//	light->UpdateShaderUniforms(i);
		//}
		lightShader->SetUniformVec3("viewPos", Objects::Camera::ActiveCamera->mTransform.GetWorldPosition());
		lightShader->SetUniformInt("dataView", graphicsSettings.ViewportDataView);
		lightShader->SetUniformBool("usingCFAA", cfaaActive);
		lightShader->SetUniformInt("CFAAScale", graphicsSettings.CFAAScale);
		lightShader->SetUniformFloat("viewNear", Objects::Camera::ActiveCamera->mFrustum.zNear);
		lightShader->SetUniformFloat("viewFar", Objects::Camera::ActiveCamera->mFrustum.zFar);

		// Disable depth for sky
		glDisable(GL_DEPTH_TEST);
		glDepthMask(GL_FALSE);

		// Render sky
		const auto skyShader = mSkyShader.lock();
		skyShader->Activate();
		renderQuad();
		// Render grid
		//Assets::Shader::GetShaderByName("EditorGrid")->Activate();
		//renderQuad();

		// Blend subpixel edges with sky
		if (graphicsSettings.ViewportDataView == 0) {
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		}

		// Render lit objects
		lightShader->Activate();
		mGBuffer->BindTextures();
		if (cfaaActive) mGBuffer->BindCFAATexturesForSampling();
		renderQuad();

		glDisable(GL_BLEND);
		glDepthMask(GL_TRUE);
		glEnable(GL_DEPTH_TEST);
	}

	void Renderer::DSPassPostProcess() const {
		glViewport(0, 0, mViewportRect.w, mViewportRect.h);
		glDisable(GL_DEPTH_TEST);
		glDepthMask(GL_FALSE);

		const auto finalTex = mPostProcessStack->Execute(mGBuffer->GetLightingOutput(), renderQuad);
		if (const auto img = mFinalOutput.lock()) {
			img->mTexture = finalTex; // Points to last ping-pong output, or LightingOutput if 0 passes ran
		}

		glDepthMask(GL_TRUE);
		glEnable(GL_DEPTH_TEST);
	}

	void Renderer::DSPassFinal() const {
		mGBuffer->BindFinalPass();

		glBlitFramebuffer(0, 0, mViewportRect.w, mViewportRect.h, 0, 0, mViewportRect.w, mViewportRect.h, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

}
