#pragma once

#include <Platform/RHI/AFramebuffer.h>
namespace Refraction::Engine::Platform {
	class OpenGLFramebuffer : public AFramebuffer {
	public:
		explicit OpenGLFramebuffer(const FramebufferSpecification& spec);
		~OpenGLFramebuffer() override;

		bool Regenerate(int width, int height) override;
		void Bind() override;
		void BindDrawBuffers(const std::vector<uint32_t>& colorAttachmentIndices) override;
		void BindForRead(uint32_t colorAttachmentIndex = 0) override;
		void Unbind() override;
		void ClearColorAttachment(uint32_t attachmentIndex, const Math::Vector4& clearColor) override;

		[[nodiscard]] Common::Ref<ATexture> GetColorAttachment(const uint32_t index = 0) const override { return index < mColorAttachments.size() ? mColorAttachments[index] : Common::Ref<ATexture>{}; }
		[[nodiscard]] Common::Ref<ATexture> GetDepthAttachment() const override { return mDepthAttachment; }
	private:
		void Cleanup();
		unsigned int mID = 0;

		std::vector<unsigned int> mDrawBuffers;
	};
}
