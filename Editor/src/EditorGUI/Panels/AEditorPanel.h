#pragma once

#include <Core/Common.h>
#include <Core/EventSystem.h>
#include <Platform/RHI/AWindow.h>
#include <ImGuiExtension.h>

namespace Refraction::Editor::GUI {
	class AEditorPanel {
	public:
		AEditorPanel(const Common::Shared<Events::AEventDispatcher>& eventDispatcher, const Common::Shared<Engine::Platform::AWindow>& window)
			: mEventDispatcher(eventDispatcher), mWindow(window) {}
		virtual ~AEditorPanel() = default;

		virtual void Init() = 0;
		virtual void OnDraw() = 0;
		virtual void OnEvent(Common::Shared<Events::Event> event) = 0;
	protected:
		Common::Shared<Events::AEventDispatcher> mEventDispatcher;
		Common::Shared<Engine::Platform::AWindow> mWindow;
	};
}
