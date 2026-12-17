#pragma once

#include <Core/Common.h>
#include <Classes/Objects/AObject.h>
#include <Platform/RHI/AWindow.h>
#include <EditorPlatform/ImGuiFontRegistry.h>

namespace Refraction::Editor::Platform {
	class AImGuiImpl {
	public:
		static void HideMouse();

		Common::Shared<Objects::AObject> mSelectedObject = nullptr;

		struct {
			float elapsedTime;
			float deltaTime;
			uint16_t pendingAssetTasks = 0;
		} mStatsBarData{};

		explicit AImGuiImpl(Common::Shared<Engine::Platform::AWindow> window);
		virtual ~AImGuiImpl() = default;

		virtual void Init() = 0;
		virtual void BeginDraw() = 0;
		virtual void EndDraw() = 0;

		[[nodiscard]] float GetRibbonHeight() const { return mRibbonHeight; }
		[[nodiscard]] float GetStatsBarHeight() const { return mStatsBarHeight; }

		void UpdateInputState() const;
		void DrawRibbon() const;
		void DrawStatsBar() const;
		void ReloadFonts();
	protected:
		Common::Shared<Engine::Platform::AWindow> mWindow;
		Common::Shared<ImGuiFontRegistry> mFonts;

		virtual void CloseWindow() = 0;

		bool RibbonButton(std::string_view icon, std::string_view label, const float& width = 64) const;
		void RibbonSeparator(float height = 0.0f) const;
	private:
		float mRibbonHeight;
		float mStatsBarHeight;
	};
}