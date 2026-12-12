#pragma once

#include <Core/Common.h>
#include <Classes/Objects/AObject.h>
#include <Platform/RHI/AWindow.h>
#include <EditorPlatform/ImGuiFontRegistry.h>

namespace Refraction::Editor::Platform {
	class AImGuiImpl {
	public:
		Common::Shared<Objects::AObject> mSelectedObject = nullptr;

		struct {
			float elapsedTime;
			float deltaTime;
		} mStatsBarData{};

		explicit AImGuiImpl(Common::Shared<Engine::Platform::AWindow> window);
		virtual ~AImGuiImpl() = default;

		virtual void Init() = 0;
		virtual void BeginDraw() = 0;
		virtual void EndDraw() = 0;

		[[nodiscard]] float GetRibbonHeight() const { return mRibbonHeight; }
		[[nodiscard]] float GetStatsBarHeight() const { return mStatsBarHeight; }

		void HideMouse();
		void UpdateInputState();
		void DrawRibbon();
		void DrawStatsBar();
		void ReloadFonts();
	protected:
		Common::Shared<Engine::Platform::AWindow> mWindow;
		Common::Shared<ImGuiFontRegistry> mFonts;

		virtual void CloseWindow() = 0;

		bool RibbonButton(std::string_view icon, std::string_view label, const float& width) const;
		void RibbonSeparator(float height) const;
	private:
		float mRibbonHeight;
		float mStatsBarHeight;
	};
}