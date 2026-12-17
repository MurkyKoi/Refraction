#include <Classes/ClassSerialiser.h>

#include "AssetManager.h"

namespace Refraction::Engine {

	AssetManager::AssetManager(std::filesystem::path projectPath) : mProjectPath(std::move(projectPath)) {}
	AssetManager::~AssetManager() {}

	void AssetManager::RegisterAllAssets() {
		Log::Assets.Info("Registering all assets in project...");
		RecursiveRegisterAssets(mProjectPath / "Assets");
	}

	Common::Ref<Assets::Asset> AssetManager::RegisterAsset(const std::filesystem::path& metadataPath) {
		const auto pathStr = metadataPath.string();
		if (!(std::filesystem::exists(metadataPath) && std::filesystem::is_regular_file(metadataPath) && metadataPath.has_extension() && metadataPath.extension() == RFCT_ASSET_METADATA_EXTENSION)) {
			Log::Assets.Error("Invalid metadata file at path " + pathStr);
			return {};
		}

		const auto meta = LoadMetadata(metadataPath);
		auto asset = Utilities::ClassSerialiser::DeserialiseAsset(meta);
		if (const auto& uuid = meta->AssetUUID; !mAssetMap.contains(uuid)) {
			mAssetMap[uuid] = asset;
			return asset;
		} else {
			const auto existing = mAssetMap.at(uuid);
			Log::Assets.Warn("Asset with UUID " + uuid.AsString() + " already exists (" + std::string(existing->GetSerialisedType()) + "), returning existing asset");
			return existing;
		}
	}

	void AssetManager::UnloadAll() {
		// Count items because why not
		auto volatileCount = 0;
		for (const auto &asset: mAssetMap | std::views::values) {
			if (asset->IsVolatile()) volatileCount++;
		}
		Log::Assets.Info("Unloading {} assets ({} volatile)", mAssetMap.size(), volatileCount);
		Log::Assets.Info("Unloading {} metadata files", mMetadataMap.size());

		// Unload assets
		for (auto it = mAssetMap.begin(); it != mAssetMap.end(); ) {
			auto& [uuid, asset] = *it;
			asset.reset();
			it = mAssetMap.erase(it);
		}

		for (auto it = mMetadataMap.begin(); it != mMetadataMap.end(); ) {
			auto& [uuid, meta] = *it;
			meta.reset();
			it = mMetadataMap.erase(it);
		}
	}

	bool AssetManager::IsValidAsset(const std::filesystem::path &assetPath) const {
		if (const auto metaPathOpt = GetMetadataPath(assetPath); !metaPathOpt) return false;
		return true;
	}

	std::optional<std::filesystem::path> AssetManager::GetMetadataPath(std::filesystem::path assetPath) const {
		const auto assetFilename = assetPath.filename().string();
		const bool isRelativeName = assetPath.string().find(mProjectPath.string()) == std::string::npos;
		if (isRelativeName) assetPath = mProjectPath / "Assets" / assetPath;

		// Check if any sibling metadata files match
		if (std::filesystem::exists(assetPath.parent_path())) {
			for (const auto files = FileHandling::GetFilesOfExtInFolder(assetPath.parent_path(), RFCT_ASSET_METADATA_EXTENSION); auto& file : files) {
				if (file.path().stem().string() == assetFilename) return std::make_optional(file.path());
			}
		}

		// Traverse entire Assets folder if assetPath is relative
		if (isRelativeName && std::filesystem::exists(mProjectPath / "Assets")) {
			for (const auto& entry : std::filesystem::recursive_directory_iterator(mProjectPath / "Assets")) {
				if (entry.is_regular_file() && entry.path().extension() == RFCT_ASSET_METADATA_EXTENSION && entry.path().stem().string() == assetFilename) {
					return std::make_optional(entry.path());
				}
			}
		}

		return std::nullopt;
	}

	void AssetManager::RecursiveRegisterAssets(const std::filesystem::path& folder) {
		for (const auto metaFiles = FileHandling::GetFilesOfExtInFolder(folder, RFCT_ASSET_METADATA_EXTENSION); auto& metaFile : metaFiles) {
			RegisterAsset(metaFile);
		}
		for (const auto folders = FileHandling::GetFoldersInFolder(folder); auto& child : folders) {
			RecursiveRegisterAssets(child);
		}
	}

	Common::Shared<Assets::AssetMetadata> AssetManager::RecursiveFindMetadataByUUID(const std::filesystem::path& folder, const UUIDValue uuid) {
		for (const auto metaFiles = FileHandling::GetFilesOfExtInFolder(folder, RFCT_ASSET_METADATA_EXTENSION); auto& metaFile : metaFiles) {
			auto dataStr = FileHandling::ReadFile(metaFile);
			auto meta = Assets::AssetMetadata::CastedDeserialise(dataStr);
			// Return result
			// TODO: Optimise by only doing CastedDeserialise after testing UUID
			if (meta->AssetUUID.AsInt() == uuid) return meta;
		}
		// Continue searching
		for (const auto folders = FileHandling::GetFoldersInFolder(folder); auto& child : folders) {
			RecursiveFindMetadataByUUID(child, uuid);
		}
		return nullptr;
	}

	Common::Shared<Assets::AssetMetadata> AssetManager::LoadMetadata(const std::filesystem::path& metadataPath) {
		if (!std::filesystem::exists(metadataPath)) {
			Log::Assets.Error("Could not find metadata file at path " + metadataPath.string());
			return nullptr;
		}
		const auto dataStr = FileHandling::ReadFile(metadataPath);

		// TODO: Optimise by checking if UUID already exists in map before doing CastedDeserialise
		auto meta = Assets::AssetMetadata::CastedDeserialise(dataStr);

		// Save in memory
		mMetadataMap[meta->AssetUUID] = meta;
		return meta;
	}
}
