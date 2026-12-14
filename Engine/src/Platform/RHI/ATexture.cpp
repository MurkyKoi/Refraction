#define STB_IMAGE_IMPLEMENTATION
#include "STB/stb_image.h"

#include <Platform/RHI/ARenderingAPI.h>
#include <Platform/RHI/OpenGL/OpenGLTexture.h>

#include "ATexture.h"

namespace Refraction::Engine::Platform {
	Common::Ref<ATexture> ATexture::MakeTexture() {
		switch (ARenderingAPI::GetAPI()) {
			case RenderingAPI::NONE: default:
				Log::Render.Warn("Attempt to create texture without an active API");
				return {};
			case RenderingAPI::OPENGL: {
				auto newTex = Common::NewShared<OpenGLTexture>(TextureStructure{});
				TexturePool[newTex->mUUID.AsInt()] = newTex;
				return newTex;
			}
			case RenderingAPI::VULKAN:
				Log::Render.Warn("Attempt to create texture with Vulkan. Not implemented yet.");
				return {};
		}
	}

	Common::Ref<ATexture> ATexture::MakeTexture(const TextureStructure& texStruct) {
		switch (ARenderingAPI::GetAPI()) {
			case RenderingAPI::NONE: default:
				Log::Render.Warn("Attempt to create texture without an active API");
				return {};
			case RenderingAPI::OPENGL: {
				auto newTex = Common::NewShared<OpenGLTexture>(texStruct);
				TexturePool[newTex->mUUID.AsInt()] = newTex;
				return newTex;
			}
			case RenderingAPI::VULKAN:
				Log::Render.Warn("Attempt to create texture with Vulkan. Not implemented yet.");
				return {};
		}
	}

	Common::Ref<ATexture> ATexture::FromPath(const std::filesystem::path& path) {
		switch (ARenderingAPI::GetAPI()) {
			case RenderingAPI::NONE: default:
				Log::Render.Warn("Attempt to create texture without an active API");
				return {};
			case RenderingAPI::OPENGL: {
				auto newTex = OpenGLTexture::GetFromPath(path);
				TexturePool[newTex->mUUID.AsInt()] = newTex;
				return newTex;
			}
			case RenderingAPI::VULKAN:
				Log::Render.Warn("Attempt to create texture with Vulkan. Not implemented yet.");
				return {};
		}
	}

	Common::Ref<ATexture> ATexture::FromID(const unsigned int id) {
		switch (ARenderingAPI::GetAPI()) {
			case RenderingAPI::NONE: default:
				Log::Render.Warn("Attempt to get texture without an active API");
				return {};
			case RenderingAPI::OPENGL:
				return OpenGLTexture::GetFromID(id);
			case RenderingAPI::VULKAN:
				Log::Render.Warn("Attempt to get texture with Vulkan. Not implemented yet.");
				return {};
		}
	}

	void ATexture::ClearTexturePool() {
		for (auto it = TexturePool.begin(); it != TexturePool.end(); ) {
			auto& [uuid, tex] = *it;
			tex.reset();
			it = TexturePool.erase(it);
		}
	}

	TextureCPUData ATexture::GetDataFromPath(const std::filesystem::path& path) {
		stbi_set_flip_vertically_on_load(true);
		TextureCPUData result;
		if (unsigned char* data = stbi_load(path.string().c_str(), &result.Width, &result.Height, &result.Channels, 0)) {
			const size_t byteSize = static_cast<size_t>(result.Width) * result.Height * result.Channels;
			result.Pixels.assign(data, data + byteSize);
			stbi_image_free(data);
		} else {
			Log::Render.Error("Failed to fetch texture data from path {}: {}", path.string(), stbi_failure_reason());
		}
		return result;
	}

	std::map<uint64_t, Common::Shared<ATexture>> ATexture::TexturePool = {};
}

