#include <format>

#include <imgui/imgui.h>

#include <Classes/ClassHeaders.h>
#include <EditorState.h>

#include "PropertiesPanel.h"

#include <IconFontDefinitions/Lucide.h>

namespace Refraction::Editor::GUI {
	static void DrawReadOnlyLabeledString(const std::string& label, const std::string_view textID, std::string value) {
		ImGui::Text(label.c_str()); ImGui::SameLine();
		ImGui::InputText(textID.data(), value.data(), value.size(), ImGuiInputTextFlags_ReadOnly, nullptr, nullptr);
	}

	static bool ResetRotationCache = false;
	static UUIDValue LastSelectedUUID = 0;
	static void DrawTransformControls(Math::Transform& transform, std::string uid) {
		if (ImGui::TreeNodeEx(std::format("Transform##{}", uid).c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
			constexpr ImGuiSliderFlags flags = ImGuiSliderFlags_ColorMarkers;

			auto& voxelPos = transform.Position.VoxelPosition;
			int guiPos[3] = { static_cast<int>(voxelPos.x), static_cast<int>(voxelPos.y), static_cast<int>(voxelPos.z) };
			ImGui::Text("Voxel Position");
			ImGui::DragInt3(std::format("##VoxelPosition_{}", uid).c_str(), guiPos, 0.01f, 0, 0, "%d", flags);
			voxelPos.x = guiPos[0];
			voxelPos.y = guiPos[1];
			voxelPos.z = guiPos[2];
			auto& cellPos = transform.Position.VoxelOffset;
			float guiPosF[3] = { cellPos.x, cellPos.y, cellPos.z };
			ImGui::Text("Voxel Offset");
			ImGui::DragFloat3(std::format("##VoxelOffset_{}", uid).c_str(), guiPosF, 0.01f, 0, 0, "%.3f", flags);
			cellPos.x = guiPosF[0];
			cellPos.y = guiPosF[1];
			cellPos.z = guiPosF[2];

			ImGui::Text("Rotation");
			static auto rotation = Math::Vector3();

			float guiRot[3] = { rotation.x, rotation.y, rotation.z };
			if (ImGui::DragFloat3(std::format("##Rotation_{}", uid).c_str(), guiRot, 1.00f, 0, 0, "%.3f", flags)) {
				rotation.x = guiRot[0];
				rotation.y = guiRot[1];
				rotation.z = guiRot[2];
				transform.Orientation = Math::Quaternion::FromEulerAngles(rotation);
			} else if (!ImGui::IsItemActive() || ResetRotationCache) {
				rotation = transform.Orientation.ToEulerAngles();
				ResetRotationCache = false;
			}
			auto& scale = transform.Scale;
			float guiScale[3] = { scale.x, scale.y, scale.z };
			ImGui::Text("Scale");
			ImGui::DragFloat3(std::format("##Scale_{}", uid).c_str(), guiScale, 0.01f, 0, 0, "%.3f", flags);
			scale.x = guiScale[0];
			scale.y = guiScale[1];
			scale.z = guiScale[2];

			ImGui::TreePop();
		}

	}

	static void DrawComponentProperties(const Common::Shared<Components::AComponent>& component) {
		auto uuidStr = component->GetUUID().AsString();
		const std::string compFullTypeName = typeid(component).name();
		const auto compTypeName = compFullTypeName.substr(compFullTypeName.find_last_of(':') + 1);
		DrawReadOnlyLabeledString("Type", std::format("##Type_{}", uuidStr).c_str(), compTypeName);
		DrawReadOnlyLabeledString("UUID", std::format("##UUID_{}", uuidStr).c_str(), uuidStr);

		if (const auto asMesh = Common::AsA<Components::Mesh>(component)) {
			const auto model = asMesh->mModel.lock();
			std::string pathStr;
			if (model) {
				Common::Ref<Assets::ModelMetadata> metaWeak;
				Engine::AssetManager::Try([&](const Common::Shared<Engine::AssetManager>& manager) {
					metaWeak = manager->FetchMetadata<Assets::ModelMetadata>(model->GetUUID());
				});
				if (const auto meta = metaWeak.lock()) pathStr = meta->AssetPath.string();
			}

			DrawReadOnlyLabeledString("Mesh Path", std::format("##MeshPath_{}", uuidStr).c_str(), pathStr);
			ImGui::Spacing();
			DrawTransformControls(asMesh->mTransform, "Mesh");
		} else if (const auto asPhysics = Common::AsA<Components::APhysics>(component)) {
			constexpr ImGuiSliderFlags flags = ImGuiSliderFlags_ColorMarkers;
			if (ImGui::TreeNode("Linear Velocity")) {
				auto& linearVel = asPhysics->mLinearVelocity;
				float guiLinearVel[3] = { linearVel.x, linearVel.y, linearVel.z };
				ImGui::DragFloat3(std::format("##RigidPhysicsLinear").c_str(), guiLinearVel, 0.01f, 0, 0, "%.3f", flags);
				linearVel.x = guiLinearVel[0];
				linearVel.y = guiLinearVel[1];
				linearVel.z = guiLinearVel[2];
				ImGui::TreePop();
			}
			if (ImGui::TreeNode("Angular Velocity")) {
				auto& angularVel = asPhysics->mAngularVelocity;
				float guiAngularVel[3] = { angularVel.x, angularVel.y, angularVel.z };
				ImGui::DragFloat3(std::format("##RigidPhysicsAngular").c_str(), guiAngularVel, 0.01f, 0, 0, "%.3f", flags);
				angularVel.x = guiAngularVel[0];
				angularVel.y = guiAngularVel[1];
				angularVel.z = guiAngularVel[2];
				ImGui::TreePop();
			}
		} else if (const auto asBillboard = Common::AsA<Components::Billboard>(component)) {
			ImGui::Checkbox("Render on top", &asBillboard->mRenderOnTop);
			ImGui::Spacing();
			DrawTransformControls(asBillboard->mTransform, "Billboard");
		}
		ImGui::Separator();
	}

	void PropertiesPanel::OnDraw() {
		if (!EditorState::Temp.PanelPropertiesVisible) return;

		const auto& project = EditorState::Temp.ProjectInstance;
		if(!project->IsLoaded()) ImGui::BeginDisabled();

		ImGui::SetNextWindowSizeConstraints({ 150, 50 }, { FLT_MAX, FLT_MAX });
		ImGui::Begin("Properties", &EditorState::Temp.PanelPropertiesVisible);
		if (EditorState::Temp.SimulatingGame) ImGui::BeginDisabled();

		if (auto& obj = EditorState::Temp.SelectedObject; !obj) {
			ImGui::Text("No object selected");
			ResetRotationCache = true;
		} else {
			const auto uuid = obj->GetUUID();
			if (uuid.AsInt() != LastSelectedUUID) {
				LastSelectedUUID = uuid.AsInt();
				ResetRotationCache = true;
			}
			auto uuidStr = uuid.AsString();

			// Basic information
			DrawReadOnlyLabeledString("Name", std::format("##Name_{}", uuidStr).c_str(), obj->mInstanceName);
			const std::string objFullTypeName = typeid(obj).name();
			const auto objTypeName = objFullTypeName.substr(objFullTypeName.find_last_of(':') + 1);
			DrawReadOnlyLabeledString("Type", std::format("##Type_{}", uuidStr).c_str(), objTypeName);
			DrawReadOnlyLabeledString("UUID", std::format("##UUID_{}", uuidStr).c_str(), uuidStr);
			ImGui::Separator();

			DrawTransformControls(obj->mTransform, "Object");

			ImGui::Separator();

			if (ImGui::Button("+ Add")) ImGui::OpenPopup("ComponentAddPopup");
			if (ImGui::CollapsingHeader(std::format("Components ({})", obj->GetComponents()->size()).c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
				for (const auto& comp : *obj->GetComponents()) {
					if (ImGui::TreeNode(comp->GetDisplayName())) {
						DrawComponentProperties(comp);
						ImGui::TreePop();
					}
					if (!comp->mRequired) {
						ImGui::SameLine();
						if (ImGui::Button(std::format("{}##{}", ICON_LC_TRASH, comp->GetUUID().AsString()).c_str())) {
							obj->RemoveChild(comp->GetUUID());
						}
					}
				}
			}
			//ImGui::SameLine(0, 1.0f);

			if (ImGui::BeginPopup("ComponentAddPopup")) {
				if (!obj->GetComponent<Components::Mesh>() && ImGui::Button("MeshComponent")) {
					obj->AddComponent<Components::Mesh>();
				}
				if (!obj->GetComponent<Components::APhysics>() && ImGui::Button("PhysicsComponent")) {
					obj->AddComponent<Components::APhysics>();
				}
				if (!obj->GetComponent<Components::Billboard>() && ImGui::Button("BillboardComponent")) {
					obj->AddComponent<Components::Billboard>();
				}

				ImGui::EndPopup();
			}
		}

		if (EditorState::Temp.SimulatingGame) ImGui::EndDisabled();
		ImGui::End();

		if(!project->IsLoaded()) ImGui::EndDisabled();
	}
}
