#include "DecoBuilder.hpp"
#include "ObjectCatalog.hpp"

namespace spec {

namespace {

float num(matjson::Value const& v, char const* key, float def) {
	return static_cast<float>(v[key].asDouble().unwrapOr(def));
}

void range(matjson::Value const& v, char const* key, float& lo, float& hi) {
	auto const& a = v[key];
	if (!a.isArray()) return;
	auto arr = a.asArray().unwrapOr(std::vector<matjson::Value>{});
	if (arr.size() >= 2) {
		lo = static_cast<float>(arr[0].asDouble().unwrapOr(lo));
		hi = static_cast<float>(arr[1].asDouble().unwrapOr(hi));
		if (lo > hi) std::swap(lo, hi);
	}
}

int layerToInt(std::string const& l, std::string const& kind) {
	std::string s = l;
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
	if (s.empty()) return kind == "background" ? -3 : 1;
	if (s == "B4") return -3;
	if (s == "B3") return -1;
	if (s == "B2") return 1;
	if (s == "B1") return 3;
	if (s == "T1") return 5;
	if (s == "T2") return 7;
	if (s == "T3") return 9;
	if (s == "T4") return 11;
	return 1;
}

bool validKind(std::string const& k) {
	return k == "ground" || k == "block_top" || k == "block_bottom" || k == "block_side" || k == "air" || k == "background";
}

struct Cand {
	cocos2d::CCPoint pos;
	cocos2d::CCPoint normal;
	float baseRot;
};

std::string objString(PlacedObj const& o, int chStart) {
	std::string s = fmt::format("1,{},2,{:.1f},3,{:.1f}", o.id, o.x, o.y);
	if (o.flipX) s += ",4,1";
	if (o.flipY) s += ",5,1";
	if (std::abs(o.rot) > 0.01f) s += fmt::format(",6,{:.1f}", o.rot);
	if (std::abs(o.scale - 1.f) > 0.001f) s += fmt::format(",32,{:.2f}", o.scale);
	if (o.color >= 0) s += fmt::format(",21,{}", chStart + o.color);
	if (o.detail >= 0) s += fmt::format(",22,{}", chStart + o.detail);
	s += fmt::format(",24,{},25,{};", o.zLayer, o.zOrder);
	return s;
}

// Instant (0s) color trigger, parked just before the start line so the palette is live from frame one.
std::string colorTriggerString(int channel, ccColor3B c, float x, float y) {
	return fmt::format("1,899,2,{:.0f},3,{:.0f},7,{},8,{},9,{},10,0,23,{},35,1;", x, y, c.r, c.g, c.b, channel);
}

}

Result<Plan> parsePlan(std::string const& text) {
	auto s = text.find('{');
	auto e = text.rfind('}');
	if (s == std::string::npos || e == std::string::npos || e < s) return Err("the AI did not return a JSON object");

	auto parsed = matjson::parse(std::string_view(text).substr(s, e - s + 1));
	if (parsed.isErr()) return Err("the AI returned malformed JSON");
	auto root = std::move(parsed).unwrap();

	auto& catalog = ObjectCatalog::get();
	catalog.ensureBuilt();

	Plan plan;
	plan.reply = root["reply"].asString().unwrapOr("");

	if (root["palette"].isArray()) {
		for (auto const& c : root["palette"]) {
			if (plan.palette.size() >= 6) break;
			if (auto hex = parseHex(c.asString().unwrapOr(""))) plan.palette.push_back(*hex);
		}
	}

	if (root["rules"].isArray()) {
		for (auto const& rv : root["rules"]) {
			if (plan.rules.size() >= 12) break;
			Rule r;
			r.name = rv["name"].asString().unwrapOr("rule");
			r.kind = rv["kind"].asString().unwrapOr("ground");
			if (!validKind(r.kind)) continue;
			r.layer = rv["layer"].asString().unwrapOr("");
			r.flip = rv["flip"].asString().unwrapOr("none");
			if (rv["ids"].isArray()) {
				for (auto const& idv : rv["ids"]) {
					int id = static_cast<int>(idv.asInt().unwrapOr(0));
					if (catalog.isValid(id)) r.ids.push_back(id); // unknown / non-decoration IDs are dropped
				}
			}
			if (r.ids.empty()) continue;
			r.density = std::clamp(num(rv, "density", 0.5f), 0.f, 1.f);
			r.spacing = std::clamp(num(rv, "spacing", 60.f), 15.f, 900.f);
			range(rv, "scale", r.scaleMin, r.scaleMax);
			range(rv, "rotation", r.rotMin, r.rotMax);
			range(rv, "y_range", r.yMin, r.yMax);
			r.yOffset = std::clamp(num(rv, "y_offset", 0.f), -300.f, 300.f);
			r.color = static_cast<int>(rv["color"].asInt().unwrapOr(0));
			r.detail = static_cast<int>(rv["detail_color"].asInt().unwrapOr(-1));
			r.zOrder = std::clamp(static_cast<int>(rv["z_order"].asInt().unwrapOr(0)), -100, 100);
			plan.rules.push_back(std::move(r));
		}
	}
	return Ok(std::move(plan));
}

std::vector<PlacedObj> expand(Plan const& plan, LayoutInfo const& L, Style const* style, unsigned seed, int maxObjects) {
	std::mt19937 rng(seed);
	auto uni = [&](float a, float b) {
		if (b <= a) return a;
		return std::uniform_real_distribution<float>(a, b)(rng);
	};

	float densMul = style ? style->density : 1.f;
	float scaleMul = style ? style->scaleMul : 1.f;
	float length = std::max(L.length + 60.f, 900.f);
	int palSize = static_cast<int>(plan.palette.size());

	std::vector<PlacedObj> out;
	for (auto const& r : plan.rules) {
		std::vector<Cand> cands;
		float sp = std::clamp(r.spacing, 15.f, 900.f);

		if (r.kind == "ground") {
			for (float x = 0.f; x <= length; x += 30.f) cands.push_back({ {x, 0.f}, {0.f, 1.f}, 0.f });
		} else if (r.kind == "block_top") {
			for (auto const& p : L.tops) cands.push_back({ p.pos, p.normal, 0.f });
		} else if (r.kind == "block_bottom") {
			for (auto const& p : L.bottoms) cands.push_back({ p.pos, p.normal, 180.f });
		} else if (r.kind == "block_side") {
			for (auto const& p : L.sides) cands.push_back({ p.pos, p.normal, p.normal.x > 0.f ? 90.f : -90.f });
		} else { // air / background
			int n = static_cast<int>(std::min(20000.f, (length / sp) * (r.kind == "background" ? 3.f : 2.f)));
			for (int i = 0; i < n; ++i) {
				cands.push_back({ {uni(0.f, length), uni(r.yMin, r.yMax)}, {0.f, 1.f}, 0.f });
			}
		}

		std::shuffle(cands.begin(), cands.end(), rng);
		std::unordered_set<int64_t> used;
		float keep = std::clamp(r.density * densMul, 0.f, 1.f);

		for (auto const& c : cands) {
			if (uni(0.f, 1.f) > keep) continue;

			cocos2d::CCPoint pos = c.pos + c.normal * r.yOffset;
			if (r.kind == "air") {
				int cx = static_cast<int>(std::floor(pos.x / 30.f));
				int cy = static_cast<int>(std::floor(pos.y / 30.f));
				if (L.solidAt(cx, cy)) continue; // keep clear of blocks
			}

			int64_t k = (static_cast<int64_t>(std::floor(c.pos.x / sp)) << 32)
				| static_cast<uint32_t>(static_cast<int>(std::floor(c.pos.y / sp)));
			if (!used.insert(k).second) continue;

			PlacedObj o;
			o.id = r.ids[rng() % r.ids.size()];
			o.x = pos.x;
			o.y = pos.y;
			o.scale = std::clamp(uni(r.scaleMin, r.scaleMax) * scaleMul, 0.05f, 10.f);
			o.rot = c.baseRot + uni(r.rotMin, r.rotMax);
			o.zLayer = layerToInt(r.layer, r.kind);
			o.zOrder = r.zOrder;
			if (palSize > 0) {
				o.color = std::clamp(r.color, 0, palSize - 1);
				o.detail = r.detail < 0 ? -1 : std::clamp(r.detail, 0, palSize - 1);
			}
			if (r.flip == "random_x" || r.flip == "random_xy") o.flipX = rng() & 1;
			if (r.flip == "random_y" || r.flip == "random_xy") o.flipY = rng() & 1;
			out.push_back(o);

			if (static_cast<int>(out.size()) >= maxObjects * 2) break;
		}
	}

	if (static_cast<int>(out.size()) > maxObjects) {
		std::shuffle(out.begin(), out.end(), rng);
		out.resize(maxObjects);
	}
	return out;
}

Result<Batch> applyToEditor(LevelEditorLayer* lel, Plan const& plan, std::vector<PlacedObj> const& objs, int channelStart) {
	if (!lel) return Err("Open a level in the editor first.");
	if (objs.empty()) return Err("Nothing to place - the rules matched no spots in this level.");

	Batch batch;

	// validateDeco = true  -> anything the game does not classify as Decoration is removed again.
	auto create = [&](std::string const& str, bool validateDeco) {
		if (str.empty()) return;
		auto* arr = lel->createObjectsFromString(str, false, false);
		if (!arr) return;
		for (auto* obj : CCArrayExt<GameObject*>(arr)) {
			if (!obj) continue;
			if (validateDeco && obj->m_objectType != GameObjectType::Decoration) {
				lel->removeObject(obj, true);
				continue;
			}
			batch.objects.push_back(obj);
		}
	};

	// 1) palette -> color triggers at the start of the level
	std::string triggers;
	for (size_t i = 0; i < plan.palette.size(); ++i) {
		triggers += colorTriggerString(channelStart + static_cast<int>(i), plan.palette[i], -45.f, 300.f + 30.f * static_cast<float>(i));
	}
	create(triggers, false);

	// 2) decoration, in chunks
	std::string chunk;
	int inChunk = 0;
	for (auto const& o : objs) {
		chunk += objString(o, channelStart);
		if (++inChunk >= 250) {
			create(chunk, true);
			chunk.clear();
			inChunk = 0;
		}
	}
	create(chunk, true);

	if (batch.objects.empty()) return Err("The game rejected every object.");
	return Ok(std::move(batch));
}

// ---------------------------------------------------------------- history

DecoHistory& DecoHistory::get() {
	static DecoHistory inst;
	return inst;
}

void DecoHistory::checkOwner() {
	auto* cur = LevelEditorLayer::get();
	if (cur != m_owner) {
		// A different (or closed) editor: those object refs are meaningless now.
		m_batches.clear();
		m_owner = cur;
	}
}

void DecoHistory::push(LevelEditorLayer* owner, Batch batch) {
	checkOwner();
	m_owner = owner;
	batch.id = m_nextId++;
	m_batches.push_back(std::move(batch));
}

int DecoHistory::removeBatch(Batch& b) {
	auto* lel = LevelEditorLayer::get();
	if (!lel) return 0;
	int removed = 0;
	for (auto& obj : b.objects) {
		if (obj && obj->getParent()) { // already deleted by hand -> skip
			lel->removeObject(obj, true);
			++removed;
		}
	}
	b.objects.clear();
	return removed;
}

bool DecoHistory::undoLast() {
	checkOwner();
	if (m_batches.empty()) return false;
	removeBatch(m_batches.back());
	m_batches.pop_back();
	return true;
}

bool DecoHistory::undoBatchIfLast(uint64_t id) {
	checkOwner();
	if (m_batches.empty() || m_batches.back().id != id) return false;
	return undoLast();
}

int DecoHistory::undoAll() {
	checkOwner();
	int total = 0;
	while (!m_batches.empty()) {
		total += removeBatch(m_batches.back());
		m_batches.pop_back();
	}
	return total;
}

size_t DecoHistory::batches() { checkOwner(); return m_batches.size(); }

int DecoHistory::totalObjects() {
	checkOwner();
	int n = 0;
	for (auto& b : m_batches) n += static_cast<int>(b.objects.size());
	return n;
}

uint64_t DecoHistory::lastId() {
	checkOwner();
	return m_batches.empty() ? 0 : m_batches.back().id;
}

}
