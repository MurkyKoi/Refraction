#include "PostProcessStack.h"

namespace Refraction::Engine {
	bool PostProcessStack::Init(const int width, const int height) {
		mWidth = width;
		mHeight = height;

		const Platform::FramebufferSpecification spec{
			.Width = width,
			.Height = height,
			.Attachments = {
					{ .Format = Platform::TextureFormat::RGBA16F, .Filtering = Platform::TextureFiltering::BILINEAR }
			}
		};

		mPingFBO = Platform::AFramebuffer::CreateFramebuffer(spec);
		mPongFBO = Platform::AFramebuffer::CreateFramebuffer(spec);
		return mPingFBO && mPongFBO;
	}

	bool PostProcessStack::Resize(const int width, const int height) {
		if (mWidth == width && mHeight == height && mPingFBO && mPongFBO) return true;
		mWidth = width;
		mHeight = height;
		if (!mPingFBO || !mPongFBO) return Init(width, height);
		return mPingFBO->Regenerate(width, height) && mPongFBO->Regenerate(width, height);
	}

	void PostProcessStack::AddEffect(PostProcessEffect effect) {
		mEffects.push_back(std::move(effect));
	}

	PostProcessEffect* PostProcessStack::GetEffect(std::string_view name) {
		const auto it = std::ranges::find_if(mEffects, [&name](const PostProcessEffect& effect) { return effect.Name == name; });
		return it != mEffects.end() ? &(*it) : nullptr;
	}

	Common::Ref<Platform::ATexture> PostProcessStack::Execute(const Common::Ref<Platform::ATexture>& sceneColor,const std::function<void()>& renderFullscreenQuad) {
		Common::Ref<Platform::ATexture> currentInput = sceneColor;
		auto writeToPing = true;

		for (const auto& effect : mEffects) {
			if (effect.IsEnabled && !effect.IsEnabled()) continue;
			const auto shader = effect.Shader.lock();
			const auto inputTex = currentInput.lock();
			if (!shader || !inputTex) continue;

			const auto& targetFBO = writeToPing ? mPingFBO : mPongFBO;
			targetFBO->Bind();
			targetFBO->BindDrawBuffers({ 0 });

			shader->Activate();
			inputTex->Activate(0);
			shader->SetUniformInt("tScreen", 0);

			if (effect.BindUniforms) {
				effect.BindUniforms(shader);
			}

			renderFullscreenQuad();

			currentInput = targetFBO->GetColorAttachment(0);
			writeToPing = !writeToPing;
		}

		mLastOutput = currentInput;
		return mLastOutput;
	}
}
