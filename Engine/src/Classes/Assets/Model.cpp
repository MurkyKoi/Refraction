#include <algorithm>
#include <atomic>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <Classes/ClassSerialiser.h>
#include <Interface/AssetImporter.h>
#include <Interface/AssetManager.h>

#include "Model.h"

namespace Refraction::Assets {
	namespace {
		struct MaterialCPUData {
			std::vector<std::string> DiffusePaths;
			std::vector<std::string> SpecularPaths;
		};
		struct MeshCPUData {
			std::vector<Engine::sVertex> Vertices;
			std::vector<unsigned int> Indices;
			unsigned int MaterialIndex = 0;
		};

		struct ModelCPUData {
			std::vector<MaterialCPUData> Materials;
			std::vector<MeshCPUData> Meshes;
			int TotalVertices = 0;
			int TotalPolygons = 0;
		};
	}

	static void ExtractTextureNames(const aiMaterial* mat, const aiTextureType type, std::vector<std::string>& outNames) {
		for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
			aiString str;
			mat->GetTexture(type, i, &str);
			outNames.emplace_back(str.C_Str());
		}
	}

	static void ProcessNodeCPU(const aiNode* node, const aiScene* scene, ModelCPUData& outData) {
		for (unsigned int i = 0; i < node->mNumMeshes; i++) {
			const aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
			MeshCPUData meshData;
			meshData.MaterialIndex = mesh->mMaterialIndex;
			meshData.Vertices.reserve(mesh->mNumVertices);

			for (unsigned int v = 0; v < mesh->mNumVertices; v++) {
				Engine::sVertex vertex;
				vertex.pos = Math::Vector3(mesh->mVertices[v].x, mesh->mVertices[v].y, mesh->mVertices[v].z);
				vertex.normal = mesh->HasNormals() ? Math::Vector3(mesh->mNormals[v].x, mesh->mNormals[v].y, mesh->mNormals[v].z) : Math::Vector3(0.0f, 1.0f, 0.0f);
				vertex.texCoord = mesh->HasTextureCoords(0) ? Math::Vector2(mesh->mTextureCoords[0][v].x, mesh->mTextureCoords[0][v].y) : Math::Vector2(0.0f);
				meshData.Vertices.push_back(vertex);
			}

			for (unsigned int f = 0; f < mesh->mNumFaces; f++) {
				const aiFace& face = mesh->mFaces[f];
				for (unsigned int j = 0; j < face.mNumIndices; j++) meshData.Indices.push_back(face.mIndices[j]);
			}

			outData.TotalVertices += static_cast<int>(meshData.Vertices.size());
			outData.TotalPolygons += static_cast<int>(mesh->mNumFaces);
			outData.Meshes.push_back(std::move(meshData));
		}

		for (unsigned int i = 0; i < node->mNumChildren; i++) ProcessNodeCPU(node->mChildren[i], scene, outData);
	}

	nlohmann::json ModelMetadata::Serialise() {
		return Utilities::ClassSerialiser::AppendJSON(AssetMetadata::Serialise(), [&](nlohmann::json& json) {
			json["VertexCount"] = VertexCount;
			json["PolyCount"] = PolyCount;
		});
	}

	void ModelMetadata::Deserialise(const std::string data) {
		AssetMetadata::Deserialise(data);
		Utilities::ClassSerialiser::TryParseJSON(data, [&](nlohmann::json& json) {
			if (json.contains("VertexCount")) VertexCount = json.at("VertexCount").get<int>();
			if (json.contains("PolyCount")) PolyCount = json.at("PolyCount").get<int>();
		});
	}

	void Model::OnLoadAsset(const Common::Shared<AssetMetadata> metadata) {
		const auto meta = Common::AsA<ModelMetadata>(metadata);
		if (!meta) {
			Log::SError("Metadata cast failed");
			return;
		}

		SetState(AssetState::LoadingCPU);
		const UUIDValue uuid = GetUUID();
		const auto assetPath = meta->AssetPath;
		const auto importSourceDir = assetPath.parent_path();

		const auto managerRef = Engine::AssetManager::GetInstance();
		if (const auto assetManager = managerRef.lock()) {
			assetManager->EnqueueCPUJob([managerRef, uuid, meta, importSourceDir, assetPath] {
				const auto mgr = managerRef.lock();
				if (!mgr) return;

				Log::Project.Info("Loading model {}", assetPath.filename().string());

				// Parse scene to get geometry and materials
				Assimp::Importer importer;
				const aiScene* scene = importer.ReadFile(assetPath.string(), aiProcess_Triangulate | aiProcess_FlipUVs);
				if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
					Log::Assets.Error("MODEL LOAD FAILED | {}", importer.GetErrorString());
					Engine::AssetManager::Try([uuid](const Common::Shared<Engine::AssetManager>& mgr) {
						if (const auto self = mgr->GetAsset<Model>(uuid).lock()) self->SetState(AssetState::Failed);
					});
					return;
				}

				ModelCPUData cpuData;
				cpuData.Materials.resize(scene->mNumMaterials);
				for (unsigned int i = 0; i < scene->mNumMaterials; i++) {
					ExtractTextureNames(scene->mMaterials[i], aiTextureType_DIFFUSE, cpuData.Materials[i].DiffusePaths);
					ExtractTextureNames(scene->mMaterials[i], aiTextureType_SPECULAR, cpuData.Materials[i].SpecularPaths);
				}
				ProcessNodeCPU(scene->mRootNode, scene, cpuData);

				// Upload data to GPU
				mgr->EnqueueGPUUpload([managerRef, uuid, meta, importSourceDir, data = std::move(cpuData)]() mutable {
					const auto mainMgr = managerRef.lock();
					if (!mainMgr) return;
					const auto self = mainMgr->GetAsset<Model>(uuid).lock();
					if (!self) return;

					self->SetState(AssetState::UploadingGPU);
					meta->VertexCount = data.TotalVertices;
					meta->PolyCount = data.TotalPolygons;

					auto resolveTexList = [&](const std::vector<std::string>& relPaths) -> std::vector<Common::Ref<Image>> {
						std::vector<Common::Ref<Image>> result;
						for (const auto& rel : relPaths) {
							const auto fullPath = importSourceDir / rel;
							auto tex = mainMgr->GetAsset<Image>(fullPath);
							if (tex.expired() && std::filesystem::exists(fullPath)) {
								if (const UUIDValue importedUUID = Engine::AssetImporter::Import(fullPath)) tex = mainMgr->GetAsset<Image>(importedUUID);
							}
							if (!tex.expired()) result.push_back(tex);
						}
						return result;
					};

					// Load materials
					if (!data.Materials.empty()) {
						for (const auto& matData : data.Materials) {
							auto matWeak = mainMgr->MakeVolatile<Material>();
							if (const auto mat = matWeak.lock()) {
								if (auto diff = resolveTexList(matData.DiffusePaths); !diff.empty()) mat->mDiffuse = diff[0];
								else Log::SWarn("Imported material does not associate with any diffuse textures, using default texture.");
								if (auto spec = resolveTexList(matData.SpecularPaths); !spec.empty()) mat->mSpecular = spec[0];
								else Log::SWarn("Imported material does not associate with any specular textures, using default texture.");
							}
							self->mMaterials.push_back(matWeak);
						}
					} else self->mMaterials.push_back(mainMgr->MakeVolatile<Material>());

					// Check if there are any fragments to upload
					const size_t totalFragments = data.Meshes.size();
					if (totalFragments == 0) {
						self->SetState(AssetState::Ready);
						return;
					}

					auto remainingFragments = std::make_shared<std::atomic<size_t>>(totalFragments);
					for (auto& meshData : data.Meshes) {
						const auto& matRef = self->mMaterials[std::min<size_t>(meshData.MaterialIndex, self->mMaterials.size() - 1)];
						auto fragment = Engine::Platform::AMeshFragment::MakeMeshFragment(meshData.Vertices, meshData.Indices, matRef, false);
						self->mFragments.push_back(fragment);

						// Queue each fragment individually to avoid going over the upload frame time budget
						mainMgr->EnqueueGPUUpload([uuid, fragment, remainingFragments] {
							if (fragment) fragment->Upload();
							if (remainingFragments->fetch_sub(1, std::memory_order_acq_rel) == 1) {
								Engine::AssetManager::Try([uuid](const Common::Shared<Engine::AssetManager>& m) {
									if (const auto model = m->GetAsset<Model>(uuid).lock()) model->SetState(AssetState::Ready);
								});
							}
						});
					}
				});
			});
		}
	}

	// TODO: Save material files with mesh
	void Model::OnSave() {
		Asset::OnSave();
	}
}

