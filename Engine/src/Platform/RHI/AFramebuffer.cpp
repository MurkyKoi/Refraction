#include <Platform/RHI/ARenderingAPI.h>
#include <Platform/RHI/OpenGL/OpenGLFramebuffer.h>

#include "AFramebuffer.h"

namespace Refraction::Engine::Platform {
	Common::Shared<AFramebuffer> AFramebuffer::CreateFramebuffer(const FramebufferSpecification& spec) {
		switch (ARenderingAPI::GetAPI()) {
			case RenderingAPI::NONE: default:
				Log::Render.Warn("Attempt to create Framebuffer without an active API");
				return nullptr;
			case RenderingAPI::OPENGL:
				return Common::NewShared<OpenGLFramebuffer>(spec);
			case RenderingAPI::VULKAN:
				Log::Render.Warn("Attempt to create Framebuffer with Vulkan. Not implemented yet.");
				return nullptr;
		}
	}
}
