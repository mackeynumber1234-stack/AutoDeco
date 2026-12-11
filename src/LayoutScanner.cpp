#include "LayoutScanner.hpp"

namespace spec {

LayoutInfo scanLayout(LevelEditorLayer* lel) {
	LayoutInfo L;
	if (!lel || !lel->m_objects) return L;
	L.valid = true;

	for (auto* obj : CCArrayExt<GameObject*>(lel->m_objects)) {
		if (!obj) continue;
		++L.objects;
		auto p = obj->getPosition();
		L.length = std::max(L.length, p.x);

		switch (obj->m_objectType) {
			case GameObjectType::Hazard:
				++L.hazards;
				break;
			case GameObjectType::Solid:
			case GameObjectType::Slope: {
				int cx = static_cast<int>(std::floor(p.x / 30.f));
				int cy = static_cast<int>(std::floor(p.y / 30.f));
				if (L.solidCells.insert(LayoutInfo::key(cx, cy)).second) {
					L.solidList.emplace_back(cx, cy);
					L.top = std::max(L.top, (cy + 1) * 30.f);
				}
				break;
			}
			default:
				break;
		}
	}

	for (auto const& [cx, cy] : L.solidList) {
		float x = cx * 30.f, y = cy * 30.f;
		if (!L.solidAt(cx, cy + 1)) L.tops.push_back({ {x + 15.f, y + 30.f}, {0.f, 1.f} });
		if (!L.solidAt(cx, cy - 1)) L.bottoms.push_back({ {x + 15.f, y}, {0.f, -1.f} });
		if (!L.solidAt(cx - 1, cy)) L.sides.push_back({ {x, y + 15.f}, {-1.f, 0.f} });
		if (!L.solidAt(cx + 1, cy)) L.sides.push_back({ {x + 30.f, y + 15.f}, {1.f, 0.f} });
	}
	return L;
}

std::string LayoutInfo::summary() const {
	if (!valid) return "No level is open in the editor right now (chat-only mode).";

	float len = std::max(length, 30.f);
	float chunk = 150.f;
	while (len / chunk > 300.f) chunk *= 2.f;
	int n = static_cast<int>(std::ceil(len / chunk)) + 1;
	std::vector<int> topRow(n, 0);
	for (auto const& [cx, cy] : solidList) {
		int idx = std::clamp(static_cast<int>((cx * 30.f + 15.f) / chunk), 0, n - 1);
		topRow[idx] = std::max(topRow[idx], cy + 1);
	}

	std::string profile;
	for (int i = 0; i < n; ++i) {
		if (i) profile += ' ';
		profile += std::to_string(topRow[i]);
	}

	return fmt::format(
		"Level length: {:.0f} units ({:.0f} blocks). Objects in level: {}. Solid block cells: {}. Hazards: {}.\n"
		"Exposed block faces: {} tops, {} undersides, {} sides. Tallest solid reaches y={:.0f}.\n"
		"Height profile: each number is the highest solid row (in blocks, 0 = nothing solid) for one {:.0f}-unit slice, left to right:\n{}",
		length, length / 30.f, objects, solidList.size(), hazards,
		tops.size(), bottoms.size(), sides.size(), top, chunk, profile
	);
}

}
