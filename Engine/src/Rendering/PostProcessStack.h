#pragma once

#include <functional>
#include <string>
#include <vector>

#include <Core/Common.h>
#include <Classes/Assets/Shader.h>
#include <Platform/RHI/AFramebuffer.h>
#include <Platform/RHI/ATexture.h>

namespace Refraction::Engine {
	struct PostProcessEffect {
		std::string_view Name;
		Common::Ref<Assets::Shader> Shader;
		std::function<bool()> IsEnabled;
		std::function<void(const Common::Shared<Assets::Shader>&)> BindUniforms; // Per-effect uniform binding
	};

	class PostProcessStack {
	public:
		bool Init(int width, int height);
		bool Resize(int width, int height);

		// Adds a post-process effect to the stack
		void AddEffect(PostProcessEffect effect);
		// Returns a pointer to a post process effect with the given name
		PostProcessEffect* GetEffect(std::string_view name);

		// Runs all enabled post-process effects and returns the final result
		Common::Ref<Platform::ATexture> Execute(const Common::Ref<Platform::ATexture>& sceneColor, const std::function<void()>& renderFullscreenQuad);

		[[nodiscard]] Common::Ref<Platform::ATexture> GetLastOutput() const { return mLastOutput; }

	private:
		Common::Shared<Platform::AFramebuffer> mPingFBO;
		Common::Shared<Platform::AFramebuffer> mPongFBO;
		Common::Ref<Platform::ATexture> mLastOutput;
		std::vector<PostProcessEffect> mEffects;
		int mWidth = 0;
		int mHeight = 0;
	};
}
