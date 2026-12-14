#include <glad/glad.h>

#include "OpenGLTexture.h"

namespace Refraction::Engine::Platform {
	static void GetFormatParams(const int channels, GLenum& format, int& internalFormat, TextureFormat& texFormat) {
		if (channels == 1) {
			format = GL_RED;
			internalFormat = GL_R8;
			texFormat = TextureFormat::R8;
		} else if (channels == 2) {
			format = GL_RG;
			internalFormat = GL_RG8;
			texFormat = TextureFormat::RGB8; // Should probably add an RG8 format later
		} else if (channels == 3) {
			format = GL_RGB;
			internalFormat = GL_RGB8;
			texFormat = TextureFormat::RGB8;
		} else if (channels == 4) {
			format = GL_RGBA;
			internalFormat = GL_RGBA8;
			texFormat = TextureFormat::RGBA8;
		}
	}

	Common::Shared<ATexture> OpenGLTexture::GetFromPath(const std::filesystem::path& path) {
		Log::Render.Info("Creating texture from path " + path.string());
		const auto data = GetDataFromPath(path);

		// placeholder, Upload() will generate a valid structure
		TextureStructure tempStruct{};

		auto newTex = Common::NewShared<OpenGLTexture>(tempStruct);
		newTex->Upload(data);

		return newTex;
	}

	Common::Shared<ATexture> OpenGLTexture::GetFromID(unsigned int id) {
		if (!glIsTexture(id)) return nullptr;

		auto newTexture = Common::NewShared<OpenGLTexture>(id);
		return newTexture;
	}

	OpenGLTexture::OpenGLTexture(const TextureStructure& texStruct) {
		OpenGLTexture::Generate();
		OpenGLTexture::Regenerate(texStruct);
		mUploaded = true;
	}

	OpenGLTexture::OpenGLTexture(const unsigned int id) {
		if (!glIsTexture(id)) throw Common::RuntimeError("Failed to create reference to texture, ID {} is invalid", std::to_string(id));
		mBufferID = id;
		mUploaded = true;
	}

	void OpenGLTexture::Generate() {
		if (HasBufferID()) {
			Log::SWarn("Attempt to generate a new BufferID for a texture with an existing ID");
			return;
		}
		glGenTextures(1, &mBufferID);
	}

	void OpenGLTexture::Upload(const TextureCPUData& data) {
		if (!data.IsValid()) return;
		if (!HasBufferID()) Generate();

		GLenum format = GL_RGB;
		auto internalFormat = GL_RGB8;
		auto texFormat = TextureFormat::RGB8;
		GetFormatParams(data.Channels, format, internalFormat, texFormat);

		const auto texStruct = TextureStructure{
			.Width = data.Width,
			.Height = data.Height,
			.Format = texFormat,
			.Filtering = TextureFiltering::POINT,
			.MipmapMode = TextureMipmapMode::BILINEAR,
		};
		Regenerate(texStruct);
		Activate(0);

		// Change alignment for textures with dimensions not divisible by 4
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, data.Width, data.Height, 0, format, GL_UNSIGNED_BYTE, data.Pixels.data());
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

		// Swizzle grayscale textures so RGB are equal
		if (data.Channels == 1) {
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_G, GL_RED);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_RED);
		}

		glGenerateMipmap(GL_TEXTURE_2D);

		// Enable wrapping (repeat)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

		mUploaded = true;
	}

	void OpenGLTexture::Activate(const unsigned int unitOffset) {
		if (!HasBufferID() || !mUploaded) return;
		glActiveTexture(GL_TEXTURE0 + unitOffset);
		glBindTexture(GL_TEXTURE_2D, mBufferID);
	}

	void OpenGLTexture::Regenerate(const TextureStructure& texStruct) {
		if (!HasBufferID()) return;
		GLint iFmt;
		GLenum fmt, type;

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
		case TextureFormat::RG16F:
			iFmt = GL_RG16F;
			fmt = GL_RG;
			type = GL_FLOAT;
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
		if (!HasBufferID()) return;
		glDeleteTextures(1, &mBufferID);
		mBufferID = 0;
		mUploaded = false;
	}

	void* OpenGLTexture::GetBufferID() const {
		return reinterpret_cast<void*>(static_cast<uintptr_t>(mBufferID));
	}

	Math::Vector2 OpenGLTexture::GetSize() {
		if (!HasBufferID()) return {0, 0};
		int w, h;
		glBindTexture(GL_TEXTURE_2D, mBufferID);
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
		return {w, h};
	}

	bool OpenGLTexture::HasBufferID() {
		return mBufferID != 0;
	}
}

