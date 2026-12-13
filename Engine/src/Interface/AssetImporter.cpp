#include <fstream>

#include <Classes/ClassHeaders.h>
#include <Interface/Project.h>

#include "AssetImporter.h"

namespace Refraction::Engine {
	UUIDValue AssetImporter::Import(const std::filesystem::path& sourcePath, const std::filesystem::path& targetDir) {
		if (!sourcePath.has_filename()) throw Common::RuntimeError("Cannot import without a filename");
		auto currentProject = Project::GetInstance().lock();
		if (!currentProject) throw Common::RuntimeError("Cannot import without an active project");
		auto assetsRoot = currentProject->GetFilePath().parent_path() / "Assets";

		// Get target directory to import in
		const std::filesystem::path assetFullDir = targetDir.empty() ? sourcePath.has_extension() ? assetsRoot / sourcePath.stem() : assetsRoot : targetDir;
		std::filesystem::create_directories(assetFullDir);

		auto assetManager = AssetManager::GetInstance().lock();
		if (!assetManager) throw Common::RuntimeError("Failed to get AssetManager instance");
		auto dstName = assetFullDir / sourcePath.filename();

		// Check for existing asset
		auto existing = assetManager->GetAsset(dstName, false).lock();
		if (existing) {
			Log::SWarn("There is already an asset at " + dstName.string() + ", returning existing asset");
			return existing->GetUUID();
		}

		// Import
		Log::SInfo("Importing file from " + sourcePath.string() + " to " + dstName.string());
		std::filesystem::copy(sourcePath, dstName);
		if (!std::filesystem::exists(dstName)) throw Common::RuntimeError("Failed to copy asset during import");

		// Make metadata file
		Assets::AssetMetadata meta{};
		meta.MetaType = Assets::MetadataType::Asset;
		meta.AssetUUID = UUID();
		meta.AssetPath = dstName;
		meta.SourcePath = sourcePath;
		if (is_directory(dstName)) {
			for (const auto& file : FileHandling::GetFilesInFolder(dstName)) {
				meta.FileSize += std::filesystem::file_size(file);
			}
		} else meta.FileSize = std::filesystem::file_size(dstName);


		if (auto extension = sourcePath.extension(); extension == ".png" || extension == ".jpg" || extension == ".jpeg") {
			meta.MetaType = Assets::MetadataType::Image;
			meta.AssetType = ClassFactory::FindSerialisedTypeName<Assets::Image>();
		} else if (extension == ".obj" || extension == ".fbx") {
			meta.MetaType = Assets::MetadataType::Model;
			meta.AssetType = ClassFactory::FindSerialisedTypeName<Assets::Model>();
		} else if (extension.empty()) {
			if (auto files = FileHandling::GetFilesInFolder(sourcePath); files.size() == 2) {
				// Assume it's a shader
				if (FileHandling::GetFirstFileOfExtInFolder(sourcePath, ".frag").exists() && FileHandling::GetFirstFileOfExtInFolder(sourcePath, ".vert").exists()) {
					meta.MetaType = Assets::MetadataType::Shader;
					meta.AssetType = ClassFactory::FindSerialisedTypeName<Assets::Shader>();
				}
			}
		}
		// Define as regular asset (this prevents crashing but is a problem)
		if (meta.AssetType.empty()) {
			Log::SWarn("Asset at " + dstName.string() + " not specialised. May experience unexpected behaviour.");
			meta.AssetType = typeid(Assets::Asset).name();
		}

		// Make sure it's a full path before writing to it
		const auto metaPath = assetFullDir / meta.GetPath(); // GetPath is valid because we set AssetPath
		auto serialised = meta.Serialise();
		std::ofstream dataFile(metaPath);
		if (!dataFile.is_open()) throw Common::RuntimeError(std::format("Could not open {} for writing", metaPath.string()));
		dataFile << serialised.dump(RFCT_JSON_INDENT);
		dataFile.close();

		// Import any companion files
		if (meta.MetaType == Assets::MetadataType::Model) {
			const auto sourceDir = sourcePath.parent_path();
			if (const auto mtlSource = sourceDir / (sourcePath.stem().string() + ".mtl"); std::filesystem::exists(mtlSource)) {
				if (const auto mtlDst = assetFullDir / mtlSource.filename(); !std::filesystem::exists(mtlDst)) {
					std::filesystem::copy(mtlSource, mtlDst);
				}
			}

			for (const auto& entry : std::filesystem::directory_iterator(sourceDir)) {
				if (!entry.is_regular_file()) continue;
				if (const auto ext = entry.path().extension(); ext == ".png" || ext == ".jpg" || ext == ".jpeg") {
					Import(entry.path(), assetFullDir);
				}
			}
		}

		// Erase UUID before registering or the deserialisation will cause issues
		meta.AssetUUID.Reset();

		// Register asset
		UUIDValue uuid = 0;
		AssetManager::Try([&](const Common::Shared<AssetManager>& manager) {
			const auto asset = manager->RegisterAsset(metaPath);
			uuid = asset.lock()->GetUUID();
		});
		return uuid;
	}
}
