#pragma once

#include <string>

#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui/imgui.h>

#include <Math/Vector.h>

// Custom ImGui functions
namespace ImGui {
	static void Text(const std::string& text) { Text(text.c_str()); }
	static bool TreeNode(const std::string& label) { return TreeNode(label.c_str()); }
	static std::string IconLabel(const std::string& icon, const std::string& label) {
		if (icon.empty()) return std::string("         ") + label;
		return std::string("   ") + icon + "  " + label;
	}
}

namespace Refraction::Math {
	static Vector2 FromImVec2(const ImVec2 vec) {
		return {vec.x, vec.y};
	}
}