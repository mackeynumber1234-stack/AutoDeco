#include "ObjectCatalog.hpp"
#include <map>

namespace spec {

namespace {

std::string stemOf(std::string name) {
	if (name.size() > 4 && name.ends_with(".png")) name.resize(name.size() - 4);
	if (name.size() > 4 && name.ends_with("_001")) name.resize(name.size() - 4);
	return name;
}

// "d_cloud_01" -> "d_cloud"
std::string familyOf(std::string stem) {
	while (true) {
		auto p = stem.rfind('_');
		if (p == std::string::npos || p + 1 >= stem.size()) break;
		bool digits = true;
		for (size_t i = p + 1; i < stem.size(); ++i) {
			if (!std::isdigit(static_cast<unsigned char>(stem[i]))) { digits = false; break; }
		}
		if (!digits) break;
		stem.erase(p);
	}
	return stem;
}

bool skipFrame(std::string const& f) {
	static constexpr std::array<char const*, 10> prefixes = {
		"edit_", "emptyFrame", "portal_", "gj_", "GJ_", "ring_", "bump_", "coin", "secretCoin", "particle"
	};
	for (auto p : prefixes) {
		if (f.rfind(p, 0) == 0) return true;
	}
	return false;
}

}

ObjectCatalog& ObjectCatalog::get() {
	static ObjectCatalog inst;
	return inst;
}

void ObjectCatalog::ensureBuilt() {
	if (m_built) return;
	m_built = true;

	auto* toolbox = ObjectToolbox::sharedState();
	auto* frames = CCSpriteFrameCache::get();
	if (!toolbox || !frames) return;

	for (int id = 1; id < 4600; ++id) {
		char const* frame = toolbox->intKeyToFrame(id);
		if (!frame || !*frame) continue;
		std::string f = frame;
		if (skipFrame(f)) continue;
		if (!frames->spriteFrameByName(frame)) continue;

		// Final authority: the game itself says whether this is decoration.
		auto* obj = GameObject::createWithKey(id);
		if (!obj) continue;
		if (obj->m_objectType != GameObjectType::Decoration) continue;

		m_entries.push_back({ id, familyOf(stemOf(f)) });
		m_ids.insert(id);
	}
	log::info("Spec Auto Deco: catalogued {} decoration objects", m_entries.size());
}

std::string ObjectCatalog::describe(std::vector<std::string> const& prefer, size_t maxChars) const {
	std::map<std::string, std::vector<int>> families;
	for (auto const& e : m_entries) families[e.family].push_back(e.id);

	auto score = [&](std::string const& fam) {
		std::string low = fam;
		std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return std::tolower(c); });
		for (auto const& k : prefer) {
			if (low.find(k) != std::string::npos) return 1;
		}
		return 0;
	};

	std::vector<std::pair<std::string, std::vector<int>>> list(families.begin(), families.end());
	std::stable_sort(list.begin(), list.end(), [&](auto const& a, auto const& b) {
		return score(a.first) > score(b.first);
	});

	std::string out;
	for (auto const& [fam, ids] : list) {
		std::string line = fam + ": ";
		size_t step = std::max<size_t>(1, (ids.size() + 9) / 10); // at most ~10 ids per family
		for (size_t i = 0; i < ids.size(); i += step) {
			if (i) line += ",";
			line += std::to_string(ids[i]);
		}
		line += "; ";
		if (out.size() + line.size() > maxChars) break;
		out += line;
	}
	return out;
}

}
