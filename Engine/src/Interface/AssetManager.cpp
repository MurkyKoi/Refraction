#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#include <Classes/ClassSerialiser.h>

#include "AssetManager.h"

namespace Refraction::Engine {
	struct AssetManager::WorkerState {
		std::jthread Thread;
		mutable std::mutex CPUMutex;
		std::condition_variable_any CPUCV;
		std::deque<std::function<void()>> CPUJobs;

		mutable std::mutex UploadMutex;
		std::deque<std::function<void()>> GPUUploadQueue;
	};

	AssetManager::AssetManager(std::filesystem::path projectPath) : mWorker(std::make_unique<WorkerState>()), mProjectPath(std::move(projectPath)) {
		mWorker->Thread = std::jthread([this](const std::stop_token& token) {
			while (!token.stop_requested()) {
				std::function<void()> job;
				{
					std::unique_lock lock(mWorker->CPUMutex);
					mWorker->CPUCV.wait(lock, token, [this] { return !mWorker->CPUJobs.empty(); });
					if (token.stop_requested() && mWorker->CPUJobs.empty()	) return;
					if (mWorker->CPUJobs.empty()) continue;
					job = std::move(mWorker->CPUJobs.front());
					mWorker->CPUJobs.pop_front();
				}
				if (job) job();
			}
		});
	}

	AssetManager::~AssetManager() {
		if (mWorker) {
			mWorker->Thread.request_stop();
			mWorker->CPUCV.notify_all();
		}
	}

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
		// Cancel worker jobs
		{
			std::scoped_lock lock(mWorker->CPUMutex);
			mWorker->CPUJobs.clear();
		}
		{
			std::scoped_lock lock(mWorker->UploadMutex);
			mWorker->GPUUploadQueue.clear();
		}

		// Count items because why not
		int volatileCount = 0;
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

	void AssetManager::EnqueueCPUJob(std::function<void()> job) const {
		{
			std::scoped_lock lock(mWorker->CPUMutex);
			mWorker->CPUJobs.push_back(std::move(job));
		}
		mWorker->CPUCV.notify_one();
	}

	void AssetManager::EnqueueGPUUpload(std::function<void()> uploadTask) const {
		std::scoped_lock lock(mWorker->UploadMutex);
		mWorker->GPUUploadQueue.push_back(std::move(uploadTask));
	}

	void AssetManager::ProcessUploadQueue(const float budgetMs) const {
		const auto startTime = std::chrono::steady_clock::now();
		while (true) {
			std::function<void()> task;
			{
				std::scoped_lock lock(mWorker->UploadMutex);
				if (mWorker->GPUUploadQueue.empty()) break;
				task = std::move(mWorker->GPUUploadQueue.front());
				mWorker->GPUUploadQueue.pop_front();
			}

			if (task) task();

			if (const auto elapsedMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - startTime).count(); elapsedMs >= budgetMs) break;
		}
	}

	size_t AssetManager::GetPendingTaskCount() const {
		std::scoped_lock lock(mWorker->CPUMutex, mWorker->UploadMutex);
		return mWorker->CPUJobs.size() + mWorker->GPUUploadQueue.size();
	}
}
