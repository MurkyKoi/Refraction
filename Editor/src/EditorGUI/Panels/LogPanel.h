#pragma once

#include <EditorGUI/Panels/AEditorPanel.h>

namespace Refraction::Editor::GUI {
	class LogPanel : public AEditorPanel {
	public:
		using AEditorPanel::AEditorPanel;
		LogPanel(const Common::Shared<Events::AEventDispatcher>& eventDispatcher, const Common::Shared<Engine::Platform::AWindow>& window);
		~LogPanel() override = default;

		void Init() override {}
		void OnDraw() override;
		void OnEvent(Common::Shared<Events::Event> event) override {}

	private:
		std::vector<std::tuple<Log::Colour, std::string, bool>> mHistory = {};
		bool mShouldAutoscroll = true;
	};
}
