#include "AIClient.hpp"
#include "ObjectCatalog.hpp"

namespace spec {

static char const* kPrompt = R"PROMPT(You are "Spec AI", the decoration engine inside the Geometry Dash mod "Spec Auto Deco".
The player describes how they want their level decorated (and may attach a reference image). You answer with DECORATION RULES. The mod expands your rules into real objects placed against the player's actual layout.

COORDINATES
- 1 block = 30 units. The ground surface is y=0 (a block resting on the ground has its centre at y=15). x grows to the right; the level starts at x=0.
- The player's route is gameplay-critical. Never fill the playfield with clutter. Put detail on block edges and the ground, and use the back layers (B4/B3) for large background pieces.

OUTPUT FORMAT
Reply with ONE JSON object and nothing else (no markdown fences, no commentary outside the JSON):
{
  "reply": "1-3 friendly sentences for the player: what you did / what you changed",
  "palette": ["#RRGGBB", ...],        // 1-6 colors. Rules refer to them by index (0 = first).
  "rules": [
    {
      "name": "short label",
      "kind": "ground | block_top | block_bottom | block_side | air | background",
      "ids": [object ids taken ONLY from the catalog below],
      "density": 0.0-1.0,             // fraction of candidate spots that get an object
      "spacing": 15-600,              // minimum distance between objects of this rule (30 = 1 block)
      "scale": [min, max],
      "rotation": [min, max],         // extra random rotation in degrees (surface alignment is automatic)
      "color": 0,                     // palette index for the main color
      "detail_color": -1,             // palette index for the detail color, or -1
      "layer": "B4|B3|B2|B1|T1|T2|T3",
      "z_order": 0,
      "y_offset": 0,                  // pushes the object away from its surface (negative = sink into it)
      "y_range": [60, 420],           // only for air/background: vertical band
      "flip": "none | random_x | random_y | random_xy"
    }
  ]
}

KIND MEANINGS
- ground: along the floor. block_top / block_bottom / block_side: on exposed faces of solid blocks (tops, undersides, left/right faces).
- air: scattered in open space (never inside solid blocks). background: large scattered pieces, normally on layer B4 or B3 with bigger scale.

RULES FOR YOU
- Use at most 10 rules. Use ONLY object ids from the catalog. Unknown ids are discarded.
- Every response REPLACES your previous result, so always return the complete rule set, including parts the player did not ask to change.
- If the player attaches an image, study its palette, shapes, density and mood and imitate it as closely as the catalog allows. Say briefly what you matched and what you could not.
- If the player only asks a question or chats, return "rules": [] and answer in "reply".
- Keep it tasteful: background pieces large and sparse, edge pieces small and frequent, nothing blocking the player's view of hazards.
)PROMPT";

std::string buildSystemPrompt(LayoutInfo const& layout, Style const* style) {
	auto& catalog = ObjectCatalog::get();
	catalog.ensureBuilt();

	std::string out = kPrompt;
	out += "\nCURRENT LEVEL\n" + layout.summary() + "\n";

	if (style) {
		std::string pal;
		for (auto const& c : style->palette) pal += toHex(c) + " ";
		out += fmt::format(
			"\nSTYLE PRESET SELECTED BY THE PLAYER: {}\n{}\nSuggested palette (use it unless the player or a reference image says otherwise): {}\nDensity bias: x{:.2f}, scale bias: x{:.2f} (already applied by the mod).\n",
			style->name, style->hint, pal, style->density, style->scaleMul
		);
	} else {
		out += "\nNo style preset selected: follow the player's words / image only.\n";
	}

	std::vector<std::string> prefer;
	if (style) prefer = style->keywords;
	out += "\nOBJECT CATALOG (family: ids). Family names describe what the object looks like.\n";
	out += catalog.describe(prefer, 9000);
	return out;
}

matjson::Value buildRequestBody(std::string const& model, std::string const& system, std::vector<Turn> const& turns) {
	std::vector<matjson::Value> msgs;
	for (size_t i = 0; i < turns.size(); ++i) {
		auto const& t = turns[i];
		bool last = i + 1 == turns.size();
		std::vector<matjson::Value> content;

		std::string text = t.text;
		if (!t.imageB64.empty() && last) {
			content.push_back(matjson::makeObject({
				{"type", "image"},
				{"source", matjson::makeObject({
					{"type", "base64"},
					{"media_type", t.imageMime},
					{"data", t.imageB64}
				})}
			}));
		} else if (!t.imageB64.empty()) {
			text += "\n(The player attached a reference image to this message earlier.)";
		}
		content.push_back(matjson::makeObject({{"type", "text"}, {"text", text.empty() ? std::string("(no text)") : text}}));
		msgs.push_back(matjson::makeObject({{"role", t.role}, {"content", matjson::Value(content)}}));
	}

	return matjson::makeObject({
		{"model", model},
		{"max_tokens", 4096},
		{"system", system},
		{"messages", matjson::Value(msgs)}
	});
}

ApiReply parseApiReply(int code, std::string const& body) {
	ApiReply r;
	auto parsed = matjson::parse(body);
	if (parsed.isErr()) {
		r.error = fmt::format("HTTP {}: unreadable response", code);
		return r;
	}
	auto root = std::move(parsed).unwrap();

	if (code < 200 || code >= 300) {
		auto msg = root["error"]["message"].asString().unwrapOr("unknown error");
		r.error = fmt::format("HTTP {}: {}", code, msg);
		if (code == 401) r.error += " (check your API key in the mod settings)";
		return r;
	}

	if (root["content"].isArray()) {
		for (auto const& block : root["content"]) {
			if (block["type"].asString().unwrapOr("") == "text") r.text += block["text"].asString().unwrapOr("");
		}
	}
	if (r.text.empty()) {
		r.error = "The AI returned an empty answer.";
		return r;
	}
	r.ok = true;
	return r;
}

}
