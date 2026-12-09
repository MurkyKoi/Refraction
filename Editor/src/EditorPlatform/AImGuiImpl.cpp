#include <format>
#include <utility>

#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui/imgui.h>

#include <Settings.h>
#include <EditorState.h>
//#include <EditorNet.h>
#include <EditorTheme.h>
#include <ImGuiExtension.h>

#include "AImGuiImpl.h"

#include <IconFontDefinitions/Codicons.h>
#include <IconFontDefinitions/FAIcons6.h>
#include <IconFontDefinitions/Refraction.h>

namespace Refraction::Editor {
	using Engine::Platform::WindowInputState;

	Platform::AImGuiImpl::AImGuiImpl(Common::Shared<Engine::Platform::AWindow> window) : mWindow(std::move(window)) {
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		[[maybe_unused]] auto& io = ImGui::GetIO();

		// ImGui config
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

		// Init style
		ImGui::StyleColorsDark();
		ImGuiStyle& style = ImGui::GetStyle();
		style.WindowPadding = ImVec2(6, 6);
		style.FramePadding = ImVec2(2, 2);
		style.ItemSpacing = ImVec2(8, 2);
		style.ItemInnerSpacing = ImVec2(4, 2);
		style.WindowBorderSize = 1;
		style.ChildBorderSize = 1;
		style.PopupBorderSize = 1;
		style.FrameBorderSize = 0;
		style.WindowRounding = 1;
		style.ChildRounding = 0;
		style.FrameRounding = 0;
		style.PopupRounding = 0;
		style.GrabRounding = 0;
		style.ScrollbarSize = 8;
		style.ScrollbarRounding = 0;
		style.ScrollbarPadding = 2;
		style.TabBorderSize = 0;
		style.TabBarBorderSize = 1;
		style.TabRounding = 0;
	}

	void Platform::AImGuiImpl::HideMouse() {
		ImGui::GetIO().MousePos = ImVec2(-FLT_MAX, -FLT_MAX);
	}

	void Platform::AImGuiImpl::UpdateInputState() {
		if (ImGui::GetIO().WantCaptureMouse && !(mWindow->mInputState == WindowInputState::VIEWPORT && ImGui::GetIO().MouseDown[1])) {
			mWindow->mInputState = WindowInputState::GUI;
		} else if (mWindow->mInputState == WindowInputState::GUI) {
			mWindow->mInputState = WindowInputState::VIEWPORT;
		}
	}

	void Platform::AImGuiImpl::DrawRibbon() {

	}
	void Platform::AImGuiImpl::DrawStatsBar() {

	}

	void Platform::AImGuiImpl::ReloadFonts() {
		if (!mFonts) mFonts = Common::NewShared<ImGuiFontRegistry>();

		auto& io = ImGui::GetIO();
		static constexpr ImWchar faIconRanges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };
		ImFontConfig cfg;
		cfg.PixelSnapH = true;

		// Regular
		cfg.MergeMode = false;
		mFonts->OpenSansRegular = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/opensans/OpenSans-Regular.ttf").string().c_str(), 13.0f, &cfg);
		cfg.MergeMode = true; // Merge icons with font for convenience
		io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/fontawesome/fa-solid-900.ttf").string().c_str(), 13.0f, &cfg, faIconRanges);
		io.FontDefault = mFonts->OpenSansRegular;

		// Bold
		cfg.MergeMode = false;
		mFonts->OpenSansBold = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "Fonts/opensans/OpenSans-SemiBold.ttf").string().c_str(), 16.0f, &cfg);
		cfg.MergeMode = true; // Merge icons with font for convenience
		io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/fontawesome/fa-solid-900.ttf").string().c_str(), 13.0f, &cfg, faIconRanges);

		// Standalone large scale Fontawesome icon font
		cfg.MergeMode = false;
		mFonts->Fontawesome = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/fontawesome/fa-solid-900.ttf").string().c_str(), 40.0f, &cfg, faIconRanges);

		// Codicon
        cfg.GlyphOffset = ImVec2(0.0f, -25.0f);
		static constexpr ImWchar codiconRanges[] { ICON_MIN_CODICON, ICON_MAX_CODICON, 0 };
		mFonts->Codicon = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/codicon/vscode-codicon.ttf").string().c_str(), 40.0f, &cfg, codiconRanges);

		// Refraction brand
		cfg.GlyphOffset = ImVec2(0.0f, -2.0f);
		static constexpr ImWchar refractionIconRanges[] { ICON_MIN_RF, ICON_MAX_RF, 0 };
		mFonts->Refraction = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/refraction/RefractionIcons.ttf").string().c_str(), 22.0f, &cfg, refractionIconRanges);

		io.UserData = mFonts.get();
	}
}
