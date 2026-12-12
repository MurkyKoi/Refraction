#pragma once

#include <Core/Common.h>
#include <Classes/Assets/Image.h>
#include <Platform/RHI/ATexture.h>

namespace Refraction::Engine::Platform {
	struct FramebufferAttachmentSpec {
		TextureFormat Format = TextureFormat::RGBA8;
		TextureFiltering Filtering = TextureFiltering::POINT;
		TextureMipmapMode MipmapMode = TextureMipmapMode::DISABLED;
		float ResolutionScale = 1.0f;
	};

	struct FramebufferSpecification {
		int Width = 1280;
		int Height = 720;
		int Samples = 1;
		std::vector<FramebufferAttachmentSpec> Attachments;
		bool SwapchainTarget = false; // Whether the framebuffer is in the swapchain
	};

	class AFramebuffer {
	public:
		// Creates a new framebuffer using the active rendering API
		static Common::Shared<AFramebuffer> CreateFramebuffer(const FramebufferSpecification& spec);
		virtual ~AFramebuffer() = default;

		// Regenerates the framebuffer for a new viewport size
		virtual bool Regenerate(int viewWidth, int viewHeight) = 0;

		virtual void Bind() = 0;
		virtual void BindDrawBuffers(const std::vector<uint32_t>& colorAttachmentIndices) = 0;
		virtual void BindForRead(uint32_t colorAttachmentIndex = 0) = 0;
		virtual void Unbind() = 0;

		// Clears a specific color attachment (great for clearing mFinal without wiping GBuffer!)
		virtual void ClearColorAttachment(uint32_t attachmentIndex, const Math::Vector4& clearColor) = 0;

		[[nodiscard]] virtual Common::Ref<ATexture> GetColorAttachment(uint32_t index = 0) const = 0;
		[[nodiscard]] virtual Common::Ref<ATexture> GetDepthAttachment() const = 0;

		[[nodiscard]] const FramebufferSpecification& GetSpecification() const { return mSpecification; }
	protected:
		FramebufferSpecification mSpecification;
		std::vector<Common::Ref<ATexture>> mColorAttachments;
		Common::Ref<ATexture> mDepthAttachment;
	};
}