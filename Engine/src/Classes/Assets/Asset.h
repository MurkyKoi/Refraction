#pragma once

#include <atomic>
#include <string>

#include <json.hpp>

#include <Core/Common.h>
#include <Core/UUID.h>

#include "Classes/ISerialisable.h"

#define RFCT_ASSET_METADATA_EXTENSION ".rfmeta"

namespace Refraction::Assets {
	enum class MetadataType {
		Asset,
		Image,
		Model,
		Shader,
		COUNT
	};

	constexpr const char* MetadataTypeName[] = {
		"Asset",
		"Image",
		"Model",
		"Shader"
	};

	struct AssetMetadata {
		UUID AssetUUID = UUID::Null();
		MetadataType MetaType = MetadataType::Asset;
		std::filesystem::path SourcePath = ""; // Path to the original source file
		std::filesystem::path AssetPath = ""; // Path to the actual asset file in the project
		std::string AssetType;
		uintmax_t FileSize = 0;

		// Returns a deserialised (derived) AssetMetadata object
		static Common::Shared<AssetMetadata> CastedDeserialise(const std::string &data);

		AssetMetadata() = default;
		virtual ~AssetMetadata() = default;

		// Returns path to the metadata file
		[[nodiscard]] std::filesystem::path GetPath() const;

		// Serialises metadata into a string
		virtual nlohmann::json Serialise();
		// Loads metadata from the given string
		virtual void Deserialise(std::string data);
	};

	enum class AssetState : uint8_t {
		Unloaded = 0,
		LoadingCPU,
		UploadingGPU,
		Ready,
		Failed
	};
	
	class Asset : public Engine::ISerialisable {
	public:
		Asset() = default;
		~Asset() override;

		// Loads asset of the provided UUID from disk
		void LoadAsset(UUIDValue uuid);
		// Saves asset changes to disk
		void Save();
		// Initialises the asset as a volatile asset (no data on disk)
		// Note: Will reset the data of the asset in memory
		void MakeVolatile();

		std::string_view GetSerialisedType() override { return "Asset"; }
		std::string_view GetDisplayName() { return mDisplayName; }
		virtual MetadataType GetMetadataType() { return MetadataType::Asset; }

		[[nodiscard]] bool IsVolatile() const { return mVolatile; }
		[[nodiscard]] UUIDValue GetUUID() const { return mUUID; }
		[[nodiscard]] AssetState GetState() const noexcept { return mState.load(std::memory_order_acquire); }
		[[nodiscard]] bool IsReady() const noexcept { return GetState() == AssetState::Ready; }
		void SetState(const AssetState state) noexcept { mState.store(state, std::memory_order_release); }

	protected:
		std::string mDisplayName;
		// Asset does not have a location on disk if true
		bool mVolatile = false;

		// DERIVED METHOD: Load data into memory based on the provided metadata
		virtual void OnLoadAsset(Common::Shared<AssetMetadata> metadata) {}
		// DERIVED METHOD: Re-initialise asset when made volatile
		virtual void OnMakeVolatile() {}
		// DERIVED METHOD: Save any changes to disk
		virtual void OnSave() {}
	private:
		UUIDValue mUUID = 0;
		std::atomic<AssetState> mState{ AssetState::Unloaded }; // Atomic state as loading can be done asynchronously
	};
}