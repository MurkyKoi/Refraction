#include <Core/Profiler.h>
#include <Rendering/RenderLayer.h>
#include <EditorState.h>
#include <EditorTheme.h>
//#include <EditorNet.h>
#include <EditorGUI/Panels/ExplorerPanel.h>
#include <EditorGUI/Panels/PropertiesPanel.h>
#include <EditorGUI/Panels/ViewportPanel.h>
#include <EditorGUI/Panels/LogPanel.h>
#include <EditorGUI/Panels/StatsPanel.h>
//#include <EditorGUI/Panels/LiveCollabPanel.h>

#include "EditorLayer.h"

namespace Refraction::Editor {
	EditorLayer::EditorLayer(
		const Common::Shared<Events::AEventDispatcher>& eventDispatcher,
		const Common::Shared<Engine::Project>& projectInstance,
		const Common::Shared<Engine::Platform::AWindow>& window,
		const Common::Shared<Platform::AImGuiImpl>& imGuiImpl) : mEventDispatcher(eventDispatcher), mProjectInstance(projectInstance), mWindow(window), mImGuiImpl(imGuiImpl) {
		mTitleBar = Common::NewUnique<GUI::WindowTitleBar>(mEventDispatcher, mWindow, mImGuiImpl);
		mEditorPanels.push_back(Common::NewUnique<GUI::ExplorerPanel>(eventDispatcher, mWindow));
		mEditorPanels.push_back(Common::NewUnique<GUI::PropertiesPanel>(eventDispatcher, mWindow));
		mEditorPanels.push_back(Common::NewUnique<GUI::ViewportPanel>(eventDispatcher, mWindow));
		mEditorPanels.push_back(Common::NewUnique<GUI::LogPanel>(eventDispatcher, mWindow));
		mEditorPanels.push_back(Common::NewUnique<GUI::StatsPanel>(eventDispatcher, mWindow));
		//mEditorPanels.push_back(Common::NewURef<GUI::LiveCollabPanel>(eventDispatcher, mWindow));
	}

	void EditorLayer::OnAttach() {
		if (EditorState::Deserialise()) {
			// Set window rect
			if (EditorState::Persistent.WindowMaximised) mWindow->Maximise();
			else mWindow->SetRect(EditorState::Persistent.WindowRect);
		} else {
			Log::Editor.Warn("Failed to deserialise EditorState");
		}
		EditorState::Temp.ProjectInstance = mProjectInstance;
		mWindow->mIgnoreWindowResize = true;
		mImGuiImpl->Init();
		mImGuiImpl->ReloadFonts();

		if (const auto themeFilePath = FileHandling::GetWorkingDirectory() / ("EditorTheme" + std::string(REFRACTION_THEME_EXTENSION)); std::filesystem::exists(themeFilePath)) {
			EditorTheme::LoadFromFile(themeFilePath);
			EditorTheme::ApplyTheme();
		} else {
			EditorTheme::LoadDefault();
			EditorTheme::ApplyTheme();
		}

		for (const auto& panel : mEditorPanels) {
			panel->Init();
		}
	}

	void EditorLayer::OnDetach() {
		EditorState::Temp.SelectedObject = nullptr;
		EditorState::Temp.ProjectInstance = nullptr;
		EditorState::Persistent.WindowRect = mWindow->GetRect();
		EditorState::Persistent.WindowMaximised = mWindow->IsFullscreen();
		if (!EditorState::Serialise()) {
			Log::Editor.Warn("Failed to serialise EditorState");
		}
	}

	void EditorLayer::OnPass() {
		const auto activeScene = mProjectInstance->GetActiveScene().lock();
		if (activeScene) {
			if (const auto sceneChildren = activeScene->GetChildren(); !sceneChildren->empty()) {
				mImGuiImpl->mSelectedObject = sceneChildren->at(0);
			}
		}
		mImGuiImpl->BeginDraw();

		// Draw titlebar
		const auto titleBarOffset = mWindow->IsFullscreen() ? 6.0f : 0.0f;
		mTitleBar->Draw(titleBarOffset);

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		// Draw ribbon
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 24.0f));
		constexpr ImGuiWindowFlags ribbonFlags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
				ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

		const auto ribbonOffset = mTitleBar->GetHeight() + titleBarOffset;
		ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x, viewport->WorkPos.y + ribbonOffset));
		ImGui::SetNextWindowSize(ImVec2(viewport->WorkSize.x, mImGuiImpl->GetRibbonHeight()));
		ImGui::SetNextWindowViewport(viewport->ID);

		if (ImGui::Begin("##EditorRibbon", nullptr, ribbonFlags)) {
			mImGuiImpl->DrawRibbon();
		}
		ImGui::End();
		ImGui::PopStyleVar(3);


		if (!mProjectInstance->IsLoaded()) {
			// TODO: Launcher
		} else {

		}

		// Draw dockspace
		const auto totalOffset = mImGuiImpl->GetRibbonHeight() + ribbonOffset + mImGuiImpl->GetStatsBarHeight();
		ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x, viewport->Pos.y + totalOffset));
		ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, viewport->Size.y - (totalOffset + mImGuiImpl->GetStatsBarHeight())));
		ImGui::SetNextWindowViewport(viewport->ID);
		constexpr ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
												 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
												 ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin("##DockspaceArea", nullptr, windowFlags);
		ImGui::PopStyleVar(2);

		ImGuiStyle& style = ImGui::GetStyle();
		const float minSizeX = style.WindowMinSize.x;
		style.WindowMinSize.x = 300.0f;
		ImGui::DockSpace(ImGui::GetID("EditorDockspace"));
		style.WindowMinSize.x = minSizeX;

		// Draw panels
		for (const auto& panel : mEditorPanels) {
			panel->OnDraw();
		}

		// Set stats bar data
		if (const auto jobHandler = Engine::JobHandler::Get()) {
			mImGuiImpl->mStatsBarData.pendingAssetTasks = jobHandler->GetPendingJobCount();
		} else {
			mImGuiImpl->mStatsBarData.pendingAssetTasks = 0;
		}
		if (const auto profiler = Engine::Profiler::Get()) {
			mImGuiImpl->mStatsBarData.deltaTime = profiler->GetRenderDeltaTime();
			mImGuiImpl->mStatsBarData.elapsedTime = profiler->GetElapsedTime();
		}

		// draw stats bar
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0.0f, 0.0f));
		ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x, viewport->WorkPos.y + viewport->WorkSize.y - mImGuiImpl->GetStatsBarHeight()));
		ImGui::SetNextWindowSize(ImVec2(viewport->WorkSize.x, mImGuiImpl->GetStatsBarHeight()));
		ImGui::SetNextWindowViewport(viewport->ID);

		if (ImGui::Begin("##EditorStats", nullptr, ribbonFlags)) {
			mImGuiImpl->DrawStatsBar();
		}
		ImGui::End();
		ImGui::PopStyleVar(4);

		ImGui::End();

		mImGuiImpl->EndDraw();
		mImGuiImpl->UpdateInputState();

		if (EditorState::Temp.ViewportHovered) {
			mWindow->mInputState = Engine::Platform::WindowInputState::VIEWPORT;
		} else {
			mWindow->mInputState = Engine::Platform::WindowInputState::GUI;
		}
	}

	void EditorLayer::OnEvent(const Common::Shared<Events::Event> event) {
		if (Common::AsA<Events::ProgramCloseEvent>(event)) {
			// TODO: close confirmation modal

		}

		for (const auto& panel : mEditorPanels) {
			panel->OnEvent(event);
			if (event->Consumed()) break;
		}
	}
}

