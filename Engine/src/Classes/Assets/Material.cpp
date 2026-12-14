#include <Interface/AssetManager.h>

#include "Material.h"

namespace Refraction::Assets {
	Material::Material() {
		Engine::AssetManager::Try([&](const Common::Shared<Engine::AssetManager>& assetManager) {
			mDiffuse = assetManager->GetAsset<Image>("Basic.png");
			mSpecular = assetManager->GetAsset<Image>("Basic.png");
			mShader = assetManager->GetAsset<Shader>("gbufferShader");
		});
	}

	void Material::Activate() const {
		if (const auto diff = mDiffuse.lock(); diff && !diff->mTexture.expired()) {
			diff->mTexture.lock()->Activate(0);
		}
		if (const auto spec = mSpecular.lock(); spec && !spec->mTexture.expired()) {
			spec->mTexture.lock()->Activate(1);
		}
		//mNormal->Activate(2);

		const auto activeShaderRef = !Shader::Override.expired() ? Shader::Override : mShader;
		if (const auto shader = activeShaderRef.lock()) {
			shader->Activate();
			shader->SetUniformInt(RFCT_TEXTURE_TYPE_DIFFUSE, 0);
			shader->SetUniformInt(RFCT_TEXTURE_TYPE_SPECULAR, 1);
		}
	}
}
