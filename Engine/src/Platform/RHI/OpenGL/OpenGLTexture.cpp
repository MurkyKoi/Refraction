#include <glad/glad.h>

#define STB_IMAGE_IMPLEMENTATION
#include "STB/stb_image.h"

#include "OpenGLTexture.h"

namespace Refraction::Engine::Platform {
	Common::Shared<ATexture> OpenGLTexture::GetFromPath(const std::filesystem::path& path) {
		stbi_set_flip_vertically_on_load(true);
		int w, h, c;
		if (unsigned char* data = stbi_load(path.string().c_str(), &w, &h, &c, 0)) {
			GLenum format = GL_RGB;
			auto internalFormat = GL_RGB8;
			auto texFormat = TextureFormat::RGB8;
			if (c == 1) {
				format = GL_RED;
				internalFormat = GL_R8;
				texFormat = TextureFormat::R8;
			} else if (c == 2) {
				format = GL_RG;
				internalFormat = GL_RG8;
				texFormat = TextureFormat::RGB8; // Should probably add an RG8 format later
			} else if (c == 4) {
				format = GL_RGBA;
				internalFormat = GL_RGBA8;
				texFormat = TextureFormat::RGBA8;
			}

			auto texStruct = TextureStructure{
				.Width = w,
				.Height = h,
				.Format = texFormat,
				.Filtering = TextureFiltering::POINT,
				.MipmapMode = TextureMipmapMode::BILINEAR,
			};
			auto newTex = Common::NewShared<OpenGLTexture>(texStruct);
			newTex->Activate(0);

			// Change alignment for textures with dimensions not divisible by 4
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, GL_UNSIGNED_BYTE, data);
			glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

			// Swizzle grayscale textures so RGB are equal
			if (c == 1) {
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_G, GL_RED);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_RED);
			}

			glGenerateMipmap(GL_TEXTURE_2D);

			// Enable wrapping (repeat)
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
			Log::Render.Info("Created texture from path " + path.string());
			stbi_image_free(data);

			return newTex;
		}
		Log::Render.Error("Failed to create texture from path " + path.string() + ": " + stbi_failure_reason());
		return nullptr;
	}

	Common::Shared<ATexture> OpenGLTexture::GetFromID(unsigned int id) {
		if (!glIsTexture(id)) return nullptr;

		auto newTexture = Common::NewShared<OpenGLTexture>(id);

		return newTexture;
	}

	OpenGLTexture::OpenGLTexture(const TextureStructure& texStruct) {
		OpenGLTexture::Generate();
		OpenGLTexture::Regenerate(texStruct);
	}

	OpenGLTexture::OpenGLTexture(const unsigned int id) {
		if (!glIsTexture(id)) throw Common::RuntimeError("Failed to create reference to texture, ID " + std::to_string(id) + " is invalid");
		mBufferID = id;
	}

	void OpenGLTexture::Generate() {
		glGenTextures(1, &mBufferID);
	}

	void OpenGLTexture::Activate(const unsigned int unitOffset) {
		glActiveTexture(GL_TEXTURE0 + unitOffset);
		glBindTexture(GL_TEXTURE_2D, mBufferID);
	}

	void OpenGLTexture::Regenerate(const TextureStructure& texStruct) {
		GLint iFmt = 0;
		GLenum fmt = 0, type = 0;

		switch (texStruct.Format) {
		default: case TextureFormat::NONE:
				iFmt = GL_DEPTH_COMPONENT24;
				fmt = GL_DEPTH_COMPONENT;
				type = GL_FLOAT;
			break;
		case TextureFormat::R8:
			iFmt = GL_R8;
			fmt = GL_R;
			type = GL_UNSIGNED_BYTE;
			break;
		case TextureFormat::RGB8:
			iFmt = GL_RGB8;
			fmt = GL_RGB;
			type = GL_UNSIGNED_BYTE;
			break;
		case TextureFormat::RGB16F:
			iFmt = GL_RGB16F;
			fmt = GL_RGB;
			type = GL_FLOAT;
			break;
		case TextureFormat::RGB32F:
			iFmt = GL_RGB32F;
			fmt = GL_RGB;
			type = GL_FLOAT;
			break;
		case TextureFormat::RGBA8:
			iFmt = GL_RGBA8;
			fmt = GL_RGBA;
			type = GL_UNSIGNED_BYTE;
			break;
		case TextureFormat::RGBA16F:
			iFmt = GL_RGBA16F;
			fmt = GL_RGBA;
			type = GL_FLOAT;
			break;
		case TextureFormat::RGBA32F:
			iFmt = GL_RGBA32F;
			fmt = GL_RGBA;
			type = GL_FLOAT;
			break;
		}

		glActiveTexture(GL_TEXTURE31);
		glBindTexture(GL_TEXTURE_2D, mBufferID);
		glTexImage2D(GL_TEXTURE_2D, 0, iFmt, texStruct.Width, texStruct.Height, 0, fmt, type, nullptr);

		switch (texStruct.MipmapMode) {
			default: case TextureMipmapMode::DISABLED:
				switch (texStruct.Filtering) {
					default: case TextureFiltering::POINT:
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
						break;
					case TextureFiltering::BILINEAR:
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
						break;
				}
				break;
			case TextureMipmapMode::POINT:
				switch (texStruct.Filtering) {
					default: case TextureFiltering::POINT:
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
						break;
					case TextureFiltering::BILINEAR:
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
						break;
				}
				glGenerateMipmap(GL_TEXTURE_2D);
				break;
			case TextureMipmapMode::BILINEAR:
				switch (texStruct.Filtering) {
					default: case TextureFiltering::POINT:
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
						break;
					case TextureFiltering::BILINEAR:
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
						glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
						break;
				}
				glGenerateMipmap(GL_TEXTURE_2D);
				break;
		}
		mStructure = texStruct;

		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void OpenGLTexture::Unload() {
		if (!glIsTexture(mBufferID)) return;
		glDeleteTextures(1, &mBufferID);
		mBufferID = 0;
	}

	void* OpenGLTexture::GetBufferID() const {
		return reinterpret_cast<void*>(static_cast<uintptr_t>(mBufferID));
	}

	Math::Vector2 OpenGLTexture::GetSize() {
		int w, h;
		glBindTexture(GL_TEXTURE_2D, mBufferID);
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
		return {w, h};
	}
}

