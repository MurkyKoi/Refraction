#pragma once

#include <imgui/imgui.h>

namespace Refraction::Editor {
	struct ImGuiFontRegistry {
		ImFont* OpenSansRegular = nullptr;
		ImFont* OpenSansBold = nullptr;
		ImFont* Fontawesome = nullptr;
		ImFont* Codicon = nullptr;
		ImFont* Refraction = nullptr;
	};

	inline ImGuiFontRegistry* Fonts() {
		return static_cast<ImGuiFontRegistry*>(ImGui::GetIO().UserData);
	}
}