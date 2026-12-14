#pragma once

#include <filesystem>
#include <map>

#include <Core/Common.h>
#include <Core/UUID.h>
#include <Math/Vector.h>

namespace Refraction::Engine::Platform {
	enum class TextureFormat {
		NONE = 0, // Defaults to depth
		R8,
		RG16F,
		RGB8,
		RGB16F,
		RGB32F,
		RGBA8,
		RGBA16F,
		RGBA32F
	};
	enum class TextureFiltering {
		POINT = 0,
		BILINEAR
	};
	enum class TextureMipmapMode {
		DISABLED = 0,
		POINT,
		BILINEAR
	};

	struct TextureStructure {
		int Width = 1;
		int Height = 1;
		TextureFormat Format = TextureFormat::RGBA8;
		TextureFiltering Filtering = TextureFiltering::POINT;
		TextureMipmapMode MipmapMode = TextureMipmapMode::DISABLED;
	};

	struct TextureCPUData {
		std::vector<uint8_t> Pixels;
		int Width = 0;
		int Height = 0;
		int Channels = 0;

		// Whether the struct contains valid pixels
		[[nodiscard]] bool IsValid() const noexcept { return !Pixels.empty() && Width > 0 && Height > 0; }
	};

	class ATexture : public std::enable_shared_from_this<ATexture> {
	public:
		// Returns a reference to a new empty texture (uses default TextureStructure values)
		static Common::Ref<ATexture> MakeTexture();
		// Returns a reference to a new empty texture
		static Common::Ref<ATexture> MakeTexture(const TextureStructure& texStruct);
		// Returns a reference to a texture made with the given path.
		// NOTE: This is NOT an asynchronous operation. If you don't want the calling thread to freeze, use the AssetWorkerThread instead.
		static Common::Ref<ATexture> FromPath(const std::filesystem::path& path);
		// Returns a reference to a texture with the given ID
		static Common::Ref<ATexture> FromID(unsigned int id);
		// Deletes all textures in texture pool
		static void ClearTexturePool();

		// Returns the TextureCPUData of an image. Used by AssetWorkerThread to asynchronously load textures.
		static TextureCPUData GetDataFromPath(const std::filesystem::path& path);

		ATexture() = default;
		virtual ~ATexture() = default;

		// Creates new texture in memory
		virtual void Generate() = 0;
		// Uploads TextureCPUData to the GPU. Automatically generates a new texture if necessary. Will overwrite any data already on the GPU.
		virtual void Upload(const TextureCPUData& data) = 0;
		// Enables read/write on texture
		virtual void Activate(unsigned int unitOffset) = 0;
		virtual void Regenerate(const TextureStructure& texStruct) = 0;
		// Removes from memory
		virtual void Unload() = 0;
		// Returns the ID/pointer to the texture
		virtual void* GetBufferID() const = 0;
		// Returns the width and height of the texture
		virtual Math::Vector2 GetSize() = 0;
		// Whether this texture has a BufferID
		virtual bool HasBufferID() = 0;
	protected:
		static std::map<uint64_t, Common::Shared<ATexture>> TexturePool;

		TextureStructure mStructure;
		UUID mUUID;
		bool mUploaded = false;
	};
}
