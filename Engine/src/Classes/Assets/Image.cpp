#include <Core/JobHandler.h>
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
		const auto assetPath = meta->AssetPath;

		Engine::AssetManager::LoadAsync<Image>(GetUUID(),
			[assetPath] { return Engine::Platform::ATexture::GetDataFromPath(assetPath); },
			[meta](Engine::AssetManager&, Image& self, Engine::Platform::TextureCPUData&& data) {
				if (!data.IsValid()) {
					self.SetState(AssetState::Failed);
					return;
				}

				self.SetState(AssetState::UploadingGPU);
				meta->Width = data.Width;
				meta->Height = data.Height;
				meta->Channels = data.Channels;

				self.mTexture = Engine::Platform::ATexture::MakeTexture();
				if (const auto tex = self.mTexture.lock()) tex->Upload(std::move(data));
				self.SetState(self.mTexture.expired() ? AssetState::Failed : AssetState::Ready);
			}
		);
	}
}
