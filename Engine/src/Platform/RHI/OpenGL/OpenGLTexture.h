#pragma once

#include <Platform/RHI/ATexture.h>

namespace Refraction::Engine::Platform {
	class OpenGLTexture : public ATexture {
	public:
		static Common::Shared<ATexture> GetFromPath(const std::filesystem::path &path);
		static Common::Shared<ATexture> GetFromID(unsigned int id);

		explicit OpenGLTexture(const TextureStructure& texStruct);
		explicit OpenGLTexture(unsigned int id);

		void Generate() override;
		void Upload(const TextureCPUData& data) override;
		void Activate(unsigned int unitOffset) override;
		void Regenerate(const TextureStructure& texStruct) override;
		void Unload() override;
		void* GetBufferID() const override;
		Math::Vector2 GetSize() override;
		bool HasBufferID() override;
	private:
		unsigned int mBufferID = 0;
	};
}



