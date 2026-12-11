#pragma once
#include "Common.hpp"

namespace spec {

struct SurfacePoint {
	cocos2d::CCPoint pos;
	cocos2d::CCPoint normal; // direction pointing away from the block
};

// A coarse picture of the level: where the solid blocks are and which of their
// faces are exposed. Used both for the AI summary and for placing objects.
struct LayoutInfo {
	bool valid = false;
	float length = 0.f;
	float top = 0.f;
	int objects = 0;
	int hazards = 0;
	std::vector<std::pair<int, int>> solidList;
	std::unordered_set<int64_t> solidCells;
	std::vector<SurfacePoint> tops, bottoms, sides;

	static int64_t key(int cx, int cy) {
		return (static_cast<int64_t>(cx) << 32) | static_cast<uint32_t>(cy);
	}
	bool solidAt(int cx, int cy) const { return solidCells.contains(key(cx, cy)); }
	std::string summary() const;
};

LayoutInfo scanLayout(LevelEditorLayer* lel);

}
