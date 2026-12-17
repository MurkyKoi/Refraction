#include <format>
#include <utility>

#include <imgui/imgui_internal.h>

#include <EditorState.h>
//#include <EditorNet.h>
#include <EditorTheme.h>
#include <ImGuiExtension.h>

#include "AImGuiImpl.h"

#include <IconFontDefinitions/Codicons.h>
#include <IconFontDefinitions/Lucide.h>
#include <IconFontDefinitions/Refraction.h>

namespace Refraction::Editor {
	using Engine::Platform::WindowInputState;

	void Platform::AImGuiImpl::HideMouse() {
		ImGui::GetIO().MousePos = ImVec2(-FLT_MAX, -FLT_MAX);
	}

	Platform::AImGuiImpl::AImGuiImpl(Common::Shared<Engine::Platform::AWindow> window) : mWindow(std::move(window)), mRibbonHeight(128.0f), mStatsBarHeight(24.0f) {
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
		style.WindowBorderSize = 0;
		style.ChildBorderSize = 1;
		style.PopupBorderSize = 2;
		style.FrameBorderSize = 0;
		style.WindowRounding = 1;
		style.ChildRounding = 0;
		style.FrameRounding = 4;
		style.PopupRounding = 2;
		style.GrabRounding = 0;
		style.ScrollbarSize = 8;
		style.ScrollbarRounding = 0;
		style.ScrollbarPadding = 2;
		style.TabBorderSize = 0;
		style.TabBarBorderSize = 1;
		style.TabRounding = 0;
	}

	void Platform::AImGuiImpl::UpdateInputState() const {
		if (ImGui::GetIO().WantCaptureMouse && !(mWindow->mInputState == WindowInputState::VIEWPORT && ImGui::GetIO().MouseDown[1])) {
			mWindow->mInputState = WindowInputState::GUI;
		} else if (mWindow->mInputState == WindowInputState::GUI) {
			mWindow->mInputState = WindowInputState::VIEWPORT;
		}
	}

	void Platform::AImGuiImpl::DrawRibbon() const {
		EditorTheme::PushColour(ImGuiCol_Button, EditorTheme::ColourIndex_Background2, 0.3);
		ImGui::PushStyleVar(ImGuiStyleVar_TabBarBorderSize, 0);
		ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0);
		if (ImGui::BeginTabBar("RibbonTabs")) {
			if (ImGui::BeginTabItem("Home")) {
				if (ImGui::BeginChild("RibbonContent", ImVec2(0, mRibbonHeight), true, ImGuiWindowFlags_NoScrollbar)) {
					ImGui::BeginGroup();
					ImGui::Button(ImGui::IconLabel(ICON_LC_COPY, "Copy").c_str(), ImVec2(80, 0));
					ImGui::Button(ImGui::IconLabel(ICON_LC_SCISSORS, "Cut").c_str(), ImVec2(80, 0));
					ImGui::Button(ImGui::IconLabel(ICON_LC_CLIPBOARD, "Paste").c_str(), ImVec2(80, 0));
					ImGui::EndGroup();

					RibbonSeparator();

					ImGui::BeginGroup();
					static auto snap = true;
					static auto snapGrid = 1.0f;
					ImGui::Checkbox("Grid Snap", &snap);
					ImGui::SetNextItemWidth(90.0f);
					ImGui::DragFloat("##Grid", &snapGrid, 0.1f, 0.1f, 100.0f, "%.1f m");
					ImGui::EndGroup();
				}
				ImGui::EndChild();
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Testing")) {
				if (ImGui::BeginChild("RibbonTesting", ImVec2(0, 74.0f), true, ImGuiWindowFlags_NoScrollbar)) {
					if (RibbonButton(ICON_LC_PLAY, "Play")) {}
					ImGui::SameLine();
				}
				ImGui::EndChild();
				ImGui::EndTabItem();
			}

			ImGui::EndTabBar();
		}
		ImGui::PopStyleVar(2);
		EditorTheme::PopColour();
	}

	void Platform::AImGuiImpl::DrawStatsBar() const {
		ImGui::Separator();
		ImGui::Text("Elapsed: %.2fs", mStatsBarData.elapsedTime); ImGui::SameLine();
		ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical); ImGui::SameLine();
		ImGui::Text("FPS: %.2fFPS", 1 / mStatsBarData.deltaTime);

		// Loading spinner
		if (mStatsBarData.pendingAssetTasks > 0) {
			const float spin = static_cast<float>(ImGui::GetTime()) * 6.0f;
			const std::string statusText = std::format("Loading Assets ({})...", mStatsBarData.pendingAssetTasks);
			const float textWidth = ImGui::CalcTextSize(statusText.c_str()).x;

			ImGui::SameLine(ImGui::GetContentRegionMax().x - textWidth - 12.0f);
			auto rotator = ImGui::ImGuiRotator();
			rotator.Start();
			ImGui::TextUnformatted(ICON_LC_LOADER_CIRCLE);
			rotator.End(spin, ImVec2(.5f, -.5f));
			ImGui::SameLine();
			ImGui::TextUnformatted(statusText.c_str());
			ImGui::SetItemTooltip("Assets are loading in the background");
		}
	}

	void Platform::AImGuiImpl::ReloadFonts() {
		if (!mFonts) mFonts = Common::NewShared<ImGuiFontRegistry>();

		constexpr auto lucideOffsetY = 2.0f;
		auto& io = ImGui::GetIO();
		static constexpr ImWchar lucideIconRanges[] = { ICON_MIN_LUCIDE, ICON_MAX_LUCIDE, 0 };
		ImFontConfig cfg;
		cfg.PixelSnapH = true;

		// Regular
		cfg.MergeMode = false;
		mFonts->OpenSansRegular = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/opensans/OpenSans-Regular.ttf").string().c_str(), 13.0f, &cfg);
		cfg.MergeMode = true; // Merge icons with font for convenience
		cfg.GlyphOffset = ImVec2(0.0f, lucideOffsetY);
		io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/lucide/lucide.ttf").string().c_str(), 13.0f, &cfg, lucideIconRanges);
		io.FontDefault = mFonts->OpenSansRegular;

		// Bold
		cfg.GlyphOffset = ImVec2(0.0f, 0.0f);
		cfg.MergeMode = false;
		mFonts->OpenSansBold = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "Fonts/opensans/OpenSans-SemiBold.ttf").string().c_str(), 16.0f, &cfg);
		cfg.MergeMode = true; // Merge icons with font for convenience
		cfg.GlyphOffset = ImVec2(0.0f, lucideOffsetY);
		io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/lucide/lucide.ttf").string().c_str(), 13.0f, &cfg, lucideIconRanges);

		// Standalone Lucide icon font
		cfg.GlyphOffset = ImVec2(0.0f, lucideOffsetY);
		cfg.MergeMode = false;
		mFonts->Lucide = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/lucide/lucide.ttf").string().c_str(), 40.0f, &cfg, lucideIconRanges);

		// Codicon
		cfg.GlyphOffset = ImVec2(0.0f, -25.0f);
		static constexpr ImWchar codiconRanges[] { ICON_MIN_CODICON, ICON_MAX_CODICON, 0 };
		mFonts->Codicon = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/codicon/vscode-codicon.ttf").string().c_str(), 40.0f, &cfg, codiconRanges);

		// Refraction brand
		cfg.GlyphOffset = ImVec2(0.0f, -0.0f);
		static constexpr ImWchar refractionIconRanges[] { ICON_MIN_RF, ICON_MAX_RF, 0 };
		mFonts->Refraction = io.Fonts->AddFontFromFileTTF((FileHandling::GetResourcesPath() / "fonts/refraction/RefractionIcons.ttf").string().c_str(), 22.0f, &cfg, refractionIconRanges);

		io.UserData = mFonts.get();
	}

	// Draws a ribbon button with the given icon, label and optionally size
	bool Platform::AImGuiImpl::RibbonButton(const std::string_view icon, const std::string_view label, const float& width) const {
		const auto size = ImVec2(width, mRibbonHeight - 4);
		ImGui::PushID(label.data());
		const bool clicked = ImGui::Button("##btn", size);

		const ImVec2 min = ImGui::GetItemRectMin();
		const ImVec2 max = ImGui::GetItemRectMax();
		ImDrawList* draw = ImGui::GetWindowDrawList();

		const ImVec2 iconSize = ImGui::CalcTextSize(icon.data());
		draw->AddText(ImVec2(min.x + (size.x - iconSize.x) * 0.5f, min.y + 8.0f), ImGui::GetColorU32(ImGuiCol_Text), icon.data());

		const ImVec2 textSize = ImGui::CalcTextSize(label.data());
		draw->AddText(ImVec2(min.x + (size.x - textSize.x) * 0.5f, max.y - textSize.y - 6.0f), ImGui::GetColorU32(ImGuiCol_Text), label.data());

		ImGui::PopID();
		return clicked;
	}

	void Platform::AImGuiImpl::RibbonSeparator(float height) const {
		if (height == 0) height = mRibbonHeight - 8;
		ImGui::SameLine();
		const ImVec2 p = ImGui::GetCursorScreenPos();
		ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x + 2.0f, p.y + 4.0f), ImVec2(p.x + 2.0f, p.y + height - 4.0f), ImGui::GetColorU32(ImGuiCol_Separator));
		ImGui::Dummy(ImVec2(6.0f, height));
		ImGui::SameLine();
	}
}
