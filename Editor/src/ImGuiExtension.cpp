#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#include "ImGuiExtension.h"


namespace ImGui {
	void Text(const std::string& text) { TextUnformatted(text.c_str()); }
	bool TreeNode(const std::string& label) { return TreeNode(label.c_str()); }

	std::string IconLabel(const std::string& icon, const std::string& label) {
		if (icon.empty()) return std::string("         ") + label;
		return std::string("   ") + icon + "  " + label;
	}

	void AlignForWidth(const float width, const float alignment) {
		ImGuiStyle& style = GetStyle();
		const float avail = GetContentRegionAvail().x;
		if (const float off = (avail - width) * alignment; off > 0.0f) SetCursorPosX(GetCursorPosX() + off);
	}

	void ImGuiRotator::Start() {
		rotationStartIndex = GetWindowDrawList()->VtxBuffer.Size;
	}

	ImVec2 ImGuiRotator::GetRotationCenter() const {
		ImVec2 bounds(FLT_MAX, FLT_MAX), u(-FLT_MAX, -FLT_MAX);

		const auto& buf = GetWindowDrawList()->VtxBuffer;
		for (int i = rotationStartIndex; i < buf.Size; i++)
			bounds = ImMin(bounds, buf[i].pos), u = ImMax(u, buf[i].pos);

		return ImVec2((bounds.x+u.x)/2, (bounds.y+u.y)/2);
	}

	void ImGuiRotator::End(const float rad, const ImVec2 centerOffset) const {
		auto center = GetRotationCenter() + centerOffset;
		const float s = sin(rad);
		const float c = cos(rad);
		center = ImRotate(center, c, s) - center;

		auto& buf = GetWindowDrawList()->VtxBuffer;
		for (int i = rotationStartIndex; i < buf.Size; i++) buf[i].pos = ImRotate(buf[i].pos, c, s) - center;
	}
}
