#include <format>

#include <imgui/imgui.h>

#include <EditorState.h>

#include "LogPanel.h"

namespace Refraction::Editor::GUI {
	LogPanel::LogPanel(const Common::Shared<Events::AEventDispatcher>& eventDispatcher, const Common::Shared<Engine::Platform::AWindow>& window) : AEditorPanel(eventDispatcher, window) {
		Log::AddLogCallback([&](Log::Colour clr, const std::string_view text, bool newLine) {
			mHistory.push_back(std::make_tuple(clr, std::string(text), newLine));
		});
	}

	void LogPanel::OnDraw() {
		if (!EditorState::Temp.PanelLogVisible) return;
		ImGui::SetNextWindowSizeConstraints({ 300, 50 }, { FLT_MAX, FLT_MAX });
		ImGui::Begin("Log", &EditorState::Temp.PanelLogVisible);

		ImGui::Checkbox("Autoscroll", &mShouldAutoscroll); ImGui::SameLine();
		if (ImGui::Button("Clear")) {
			auto count = std::count_if(mHistory.begin(), mHistory.end(), [](std::tuple<Log::Colour, std::string, bool> item) { return std::get<2>(item); });
			mHistory.clear();
			Log::SInfo("Cleared " + std::to_string(count) + " messages from log");
		}
		ImGui::Separator();

		ImGui::BeginChild("MessageList");
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 1));
		for (auto& msg : mHistory) {
			auto [R, G, B] = std::get<0>(msg);
			if (!std::get<2>(msg)) ImGui::SameLine();
			ImGui::TextColored(ImVec4(static_cast<float>(R) / 255, static_cast<float>(G) / 255, static_cast<float>(B) / 255, 1.0f), std::get<1>(msg).c_str());
		}
		ImGui::PopStyleVar();
		if (mShouldAutoscroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1.0f);
		ImGui::EndChild();

		ImGui::End();
	}
}
