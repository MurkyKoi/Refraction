#include <Classes/ClassSerialiser.h>
#include <Interface/AssetManager.h>

#include "Image.h"

namespace Refraction::Assets {
	nlohmann::json ImageMetadata::Serialise() {
		return Utilities::ClassSerialiser::AppendJSON(AssetMetadata::Serialise(), [&](nlohmann::json& json) {
			json["Width"] = Width;
			json["Height"] = Height;
			json["Channels"] = Channels;
		});
	}

	void ImageMetadata::Deserialise(const std::string data) {
		AssetMetadata::Deserialise(data);
		Utilities::ClassSerialiser::TryParseJSON(data, [&](nlohmann::json& json) {
			if(json.contains("Width")) Width = json.at("Width").get<int>();
			if (json.contains("Height")) Height = json.at("Height").get<int>();
			if (json.contains("Channels")) Channels = json.at("Channels").get<int>();
		});
	}

	Image::~Image() = default;

	void Image::OnLoadAsset(const Common::Shared<AssetMetadata> metadata) {
		const auto meta = Common::AsA<ImageMetadata>(metadata);
		if (!meta) {
			Log::SError("Metadata cast failed");
			return;
		}

		SetState(AssetState::LoadingCPU);
		const UUIDValue uuid = GetUUID();
		const auto assetPath = meta->AssetPath;

		const auto managerRef = Engine::AssetManager::GetInstance();
		if (const auto assetManager = managerRef.lock()) {
			assetManager->EnqueueCPUJob([managerRef, uuid, meta, assetPath] {
				// Load image data into memory
				auto cpuData = Engine::Platform::ATexture::GetDataFromPath(assetPath);
				const auto mgr = managerRef.lock();
				if (!mgr) return;

				if (!cpuData.IsValid()) {
					if (const auto self = mgr->GetAsset<Image>(uuid).lock()) self->SetState(AssetState::Failed);
					return;
				}

				// Upload data to GPU
				mgr->EnqueueGPUUpload([managerRef, uuid, meta, data = std::move(cpuData)]() mutable {
					const auto mainMgr = managerRef.lock();
					if (!mainMgr) return;
					const auto self = mainMgr->GetAsset<Image>(uuid).lock();
					if (!self) return;

					self->SetState(AssetState::UploadingGPU);
					meta->Width = data.Width;
					meta->Height = data.Height;
					meta->Channels = data.Channels;

					self->mTexture = Engine::Platform::ATexture::MakeTexture();
					self->mTexture.lock()->Upload(std::move(data));
					if (self->mTexture.expired()) {
						Log::Assets.Error("Failed to upload texture from path {}", meta->AssetPath.string());
						self->SetState(AssetState::Failed);
						return;
					}
					self->SetState(AssetState::Ready);
				});
			});
		}
	}
}
