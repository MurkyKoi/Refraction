#include <format>

#include <imgui/imgui.h>

#include <Core/Time.h>
#include <Classes/Components/Mesh.h>
#include <Rendering/RenderLayer.h>
#include <EditorState.h>

#include "StatsPanel.h"

#include <Core/Profiler.h>

constexpr int ImGuiImpl_DeltaHistoryMax = 300;

namespace Refraction::Editor::GUI {
	void StatsPanel::Init() {
		mDeltaHistory.resize(ImGuiImpl_DeltaHistoryMax);
	}

	void StatsPanel::OnDraw() {
		double renderDelta = 1 / 60;
		if (const auto profiler = Engine::Profiler::GetInstance(); !profiler.expired()) {
			const auto lProfiler = profiler.lock();
			renderDelta = lProfiler->GetRenderDeltaTime();
		}

		mDeltaHistory.push_back(static_cast<float>(renderDelta) * 1000);
		if (mDeltaHistory.size() > ImGuiImpl_DeltaHistoryMax) {
			mDeltaHistory.pop_front();
			mDeltaHistory.shrink_to_fit();
		}

		const auto& project = EditorState::Temp.ProjectInstance;

		float values[ImGuiImpl_DeltaHistoryMax] = {};
		auto average = 0.0f;
		for (auto i = 0; i < mDeltaHistory.size(); i++) {
			values[i] = mDeltaHistory[i];
			average += mDeltaHistory[i];
		}
		average /= static_cast<float>(mDeltaHistory.size());

		if (!EditorState::Temp.PanelStatisticsVisible) return;
		ImGui::SetNextWindowSizeConstraints({ 150, 50 }, { FLT_MAX, FLT_MAX });
		ImGui::Begin("Stats", &EditorState::Temp.PanelStatisticsVisible);

		const auto scene = project->GetActiveScene();
		const auto& camera = Objects::Camera::ActiveCamera;
		const auto& settings = Settings::CurrentSettings;
		const bool cfaaEnabled = settings->Graphics.CFAAEnabled;
		Math::Vector2 viewportPos, viewportSize;
		mViewportRect.ToVector2(viewportPos, viewportSize);
		if (ImGui::TreeNodeEx("Rendering", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::PlotLines("FPS", values, ImGuiImpl_DeltaHistoryMax, 0, std::format("Avg {:.3f}ms", average).c_str(), 0, 100.0f, ImVec2(0, 80.0f));
			ImGui::Text(std::format("Elapsed: {:.3f}s", Time::GetSessionSec()));
			ImGui::Text(std::format("Viewport Resolution: {}", viewportSize.ToString({.AsInt = true, .Pretty = false})));
			ImGui::Text(std::format("CFAA: {}", cfaaEnabled ? "Active" : "Inactive"));
			if (!cfaaEnabled) ImGui::BeginDisabled();
			ImGui::Text(std::format("CFAA Resolution: {}", (viewportSize * settings->Graphics.CFAAScale).ToString({.AsInt = true, .Pretty = false})));
			if (!cfaaEnabled) ImGui::EndDisabled();
			ImGui::TreePop();
		}
		if (ImGui::TreeNode("Input")) {
			std::string inputStateStr;
			switch (mWindow->mInputState) {
			case Engine::Platform::WindowInputState::NONE: inputStateStr = "None"; break;
			case Engine::Platform::WindowInputState::GUI: inputStateStr = "GUI"; break;
			case Engine::Platform::WindowInputState::VIEWPORT: inputStateStr = "Viewport"; break;
			}
			ImGui::Text(std::format("Mouse focus: {}", inputStateStr));
			ImGui::TreePop();
		}
		if (!camera) {
			ImGui::BeginDisabled();
			ImGui::SetNextItemOpen(false);
		}
		if (ImGui::TreeNode("Camera")) {
			ImGui::Text(std::format("Camera frustum: {}", camera->mFrustum.ToString({ .AsInt = false, .Pretty = false })));
			ImGui::Text(std::format("Camera speed: {}", Settings::CurrentSettings->Controls.CameraSpeed));
			ImGui::Text(std::format("Camera grid index: {}", camera->mTransform.mSpatialPosition.GridIndex.ToString({ .AsInt = true, .Pretty = false })));
			ImGui::Text(std::format("Camera cell position: {}", camera->mTransform.mSpatialPosition.CellPosition.ToString({ .AsInt = false, .Pretty = false })));
			ImGui::Text(std::format("Camera world position: {}", camera->mTransform.GetWorldPosition().ToString({ .AsInt = false, .Pretty = false })));
			ImGui::Text(std::format("Camera forward vector: {}", camera->mTransform.GetForwardVector().ToString({ .AsInt = false, .Pretty = false })));
			ImGui::TreePop();
		}
		if (!camera) ImGui::EndDisabled();
		if (scene.expired()) {
			ImGui::BeginDisabled();
			ImGui::SetNextItemOpen(false);
		}
		if (ImGui::TreeNode("Scene")) {
			ImGui::Text(std::format("Mesh count: {}", Components::Mesh::FrameMeshCount));
			ImGui::Text(std::format("Vertex count: {}", Components::Mesh::FrameVertexCount));
			ImGui::TreePop();
		}
		if (scene.expired()) ImGui::EndDisabled();

		ImGui::End();
	}

	void StatsPanel::OnEvent(const Common::Shared<Events::Event> event) {
		if (const auto e = Common::AsA<Events::ViewportResizedEvent>(event)) {
			mViewportRect = e->mViewportRect;
		}
	}
}
