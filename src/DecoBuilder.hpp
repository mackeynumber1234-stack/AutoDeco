#pragma once
#include "Common.hpp"
#include "LayoutScanner.hpp"
#include "Styles.hpp"

namespace spec {

// One decoration "rule" from the AI. The mod expands rules into real objects
// against the actual layout, so the AI never has to output hundreds of coordinates.
struct Rule {
	std::string name;
	std::string kind = "ground"; // ground | block_top | block_bottom | block_side | air | background
	std::string layer;           // B4 B3 B2 B1 T1 T2 T3 (empty = default for the kind)
	std::string flip = "none";   // none | random_x | random_y | random_xy
	std::vector<int> ids;
	float density = 0.5f;
	float spacing = 60.f;
	float scaleMin = 0.8f, scaleMax = 1.2f;
	float rotMin = 0.f, rotMax = 0.f;
	float yOffset = 0.f;
	float yMin = 60.f, yMax = 420.f;
	int color = 0;
	int detail = -1;
	int zOrder = 0;
};

struct Plan {
	std::string reply;
	std::vector<cocos2d::ccColor3B> palette;
	std::vector<Rule> rules;
};

struct PlacedObj {
	int id = 0;
	float x = 0, y = 0, rot = 0, scale = 1;
	int color = -1, detail = -1;
	int zLayer = 1, zOrder = 0;
	bool flipX = false, flipY = false;
};

struct Batch {
	uint64_t id = 0;
	std::string label;
	std::vector<Ref<GameObject>> objects;
};

Result<Plan> parsePlan(std::string const& aiText);
std::vector<PlacedObj> expand(Plan const& plan, LayoutInfo const& layout, Style const* style, unsigned seed, int maxObjects);
Result<Batch> applyToEditor(LevelEditorLayer* lel, Plan const& plan, std::vector<PlacedObj> const& objs, int channelStart);

// Session-wide undo stack. Every apply is one batch; nothing the user placed by hand is ever touched.
class DecoHistory {
public:
	static DecoHistory& get();

	void push(LevelEditorLayer* owner, Batch batch);
	bool undoLast();                // removes the newest batch
	bool undoBatchIfLast(uint64_t id);
	int undoAll();                  // returns number of objects removed
	size_t batches();
	int totalObjects();
	uint64_t lastId();

private:
	void checkOwner();
	int removeBatch(Batch& b);

	LevelEditorLayer* m_owner = nullptr;
	std::vector<Batch> m_batches;
	uint64_t m_nextId = 1;
};

}
