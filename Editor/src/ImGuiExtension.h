#pragma once

#include <string>

#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui/imgui.h>

#include <Math/Vector.h>

// Custom ImGui functions
namespace ImGui {
	void Text(const std::string& text);
	bool TreeNode(const std::string& label);
	std::string IconLabel(const std::string& icon, const std::string& label);
	void AlignForWidth(float width, float alignment = 0.5f);

	struct ImGuiRotator {
		int rotationStartIndex;
		void Start();
		ImVec2 GetRotationCenter() const;
		void End(float rad, ImVec2 centerOffset = ImVec2(0, 0)) const;
	};
}

namespace Refraction::Math {
	static Vector2 FromImVec2(const ImVec2 vec) {
		return {vec.x, vec.y};
	}
}