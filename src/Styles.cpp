#include "Styles.hpp"
#include <cmath>

namespace spec {
namespace {

struct Theme {
	char const* name;
	char const* hint;
	std::vector<std::string> keywords;
	std::vector<std::string> colors;
};

struct Mood {
	char const* name;
	char const* hint;
	float hueShift, sat, val, density, scale;
	bool mono;
};

struct HSV { float h, s, v; };

HSV toHSV(ccColor3B c) {
	float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
	float mx = std::max({r, g, b}), mn = std::min({r, g, b}), d = mx - mn;
	float h = 0.f;
	if (d > 1e-6f) {
		if (mx == r) h = std::fmod((g - b) / d, 6.f);
		else if (mx == g) h = (b - r) / d + 2.f;
		else h = (r - g) / d + 4.f;
		h *= 60.f;
		if (h < 0.f) h += 360.f;
	}
	return { h, mx <= 0.f ? 0.f : d / mx, mx };
}

ccColor3B fromHSV(HSV c) {
	float h = std::fmod(std::fmod(c.h, 360.f) + 360.f, 360.f);
	float s = std::clamp(c.s, 0.f, 1.f), v = std::clamp(c.v, 0.f, 1.f);
	float k = v * s;
	float x = k * (1.f - std::abs(std::fmod(h / 60.f, 2.f) - 1.f));
	float m = v - k;
	float r = 0, g = 0, b = 0;
	if (h < 60) { r = k; g = x; }
	else if (h < 120) { r = x; g = k; }
	else if (h < 180) { g = k; b = x; }
	else if (h < 240) { g = x; b = k; }
	else if (h < 300) { r = x; b = k; }
	else { r = k; b = x; }
	auto to8 = [](float f) { return static_cast<GLubyte>(std::clamp(std::round(f * 255.f), 0.f, 255.f)); };
	return { to8(r + m), to8(g + m), to8(b + m) };
}

std::vector<Theme> const& themes() {
	static std::vector<Theme> t = {
		{ "Neon City", "glowing neon geometric shapes, light bars, glow halos, crisp lines",
		  {"glow", "light", "line", "square", "circle", "gradient", "triangle"},
		  {"#00F5FF", "#FF2BD6", "#7B2CFF", "#101030", "#FFE600"} },
		{ "Deep Space", "stars, planets, rings, nebula-like gradients, floating debris",
		  {"star", "planet", "moon", "ring", "circle", "orb", "gradient"},
		  {"#0B0B2E", "#3A1C71", "#7F5AF0", "#FF6AC1", "#E8F1FF"} },
		{ "Crystal Cave", "rock formations, crystals, stalactites and stalagmites, dim glows",
		  {"rock", "crystal", "stone", "spike", "triangle", "pit", "gem"},
		  {"#1B1F3B", "#3E4C8A", "#69D2E7", "#B388FF", "#2A2D43"} },
		{ "Enchanted Forest", "grass, vines, leaves, bushes, trees, soft fog",
		  {"grass", "leaf", "plant", "tree", "vine", "bush", "flower", "thorn"},
		  {"#0F3D2E", "#2E8B57", "#9BDC6B", "#F4E285", "#3B2A1A"} },
		{ "Industrial", "gears, chains, pipes, bolts, metal panels, hazard stripes",
		  {"gear", "chain", "pipe", "bolt", "metal", "machine", "wire"},
		  {"#2B2D31", "#5C6370", "#C77D2B", "#E6B450", "#14161A"} },
		{ "Candy Land", "hearts, swirls, bubbles, clouds, sweet round shapes",
		  {"heart", "swirl", "bubble", "cloud", "star", "circle"},
		  {"#FF8FB1", "#FFD36E", "#8BE9FD", "#C3A6FF", "#FFFFFF"} },
		{ "Haunted", "skulls, bones, thorns, cobwebs, bats, creepy eyes, fog",
		  {"skull", "bone", "spider", "thorn", "bat", "eye", "ghost", "web"},
		  {"#1A0B2E", "#5A189A", "#FF6D00", "#9D9D9D", "#0B0014"} },
		{ "Frozen", "snow, ice shards, snowflakes, frost, soft clouds",
		  {"snow", "ice", "flake", "crystal", "cloud", "frost"},
		  {"#E8F7FF", "#8ED8F8", "#4A90E2", "#2B3A67", "#FFFFFF"} },
		{ "Inferno", "flames, embers, lava, jagged spikes, smoke",
		  {"flame", "fire", "lava", "ember", "spike", "thorn", "smoke"},
		  {"#1A0000", "#7A0C0C", "#FF3D00", "#FF9100", "#FFD54F"} },
		{ "Deep Ocean", "waves, bubbles, coral, light rays, drifting particles",
		  {"wave", "bubble", "coral", "water", "fish", "ray", "cloud"},
		  {"#001F3F", "#0074D9", "#39CCCC", "#7FDBFF", "#B8F2E6"} },
		{ "Retro Arcade", "pixel blocks, grids, arrows, stripes, chunky shapes",
		  {"pixel", "square", "grid", "arrow", "triangle", "line"},
		  {"#2D00F7", "#F20089", "#00F5D4", "#FEE440", "#10002B"} },
		{ "Clean Minimal", "simple lines, soft gradients, a few big shapes, lots of breathing room",
		  {"line", "square", "circle", "gradient", "triangle"},
		  {"#F5F5F5", "#CFD8DC", "#607D8B", "#263238", "#FF7043"} },
	};
	return t;
}

std::vector<Mood> const& moods() {
	static std::vector<Mood> m = {
		{ "Classic",    "balanced and faithful to the theme",                  0.f,   1.00f, 1.00f, 1.00f, 1.00f, false },
		{ "Dark",       "low-key, dark surroundings, subtle highlights",       0.f,   0.90f, 0.55f, 0.90f, 1.00f, false },
		{ "Bright",     "high-key, light and airy",                            0.f,   0.90f, 1.15f, 1.00f, 1.00f, false },
		{ "Pastel",     "soft, washed-out, gentle",                            0.f,   0.45f, 1.10f, 0.90f, 1.00f, false },
		{ "Vivid",      "saturated and punchy",                                0.f,   1.35f, 1.05f, 1.10f, 1.00f, false },
		{ "Muted",      "desaturated, moody, understated",                     0.f,   0.50f, 0.85f, 0.85f, 1.00f, false },
		{ "Mono",       "a single hue, tints and shades only",                 0.f,   0.80f, 1.00f, 0.80f, 1.00f, true  },
		{ "Sunset",     "warm shift: oranges, magentas, purples",              -25.f, 1.05f, 1.00f, 1.00f, 1.00f, false },
		{ "Midnight",   "deep blues and violets, calm night mood",             40.f,  0.90f, 0.70f, 0.90f, 1.00f, false },
		{ "Toxic",      "acid greens and sickly glows",                        80.f,  1.20f, 0.95f, 1.00f, 1.00f, false },
		{ "Dreamy",     "soft pink-purple haze, floaty and sparse",            -50.f, 0.60f, 1.10f, 0.75f, 1.15f, false },
	};
	return m;
}

} // namespace

std::string toHex(ccColor3B c) {
	return fmt::format("#{:02X}{:02X}{:02X}", c.r, c.g, c.b);
}

std::optional<ccColor3B> parseHex(std::string const& s) {
	std::string t = s;
	if (!t.empty() && t[0] == '#') t.erase(0, 1);
	if (t.size() != 6) return std::nullopt;
	int v[6];
	for (int i = 0; i < 6; ++i) {
		char ch = t[i];
		if (ch >= '0' && ch <= '9') v[i] = ch - '0';
		else if (ch >= 'a' && ch <= 'f') v[i] = 10 + ch - 'a';
		else if (ch >= 'A' && ch <= 'F') v[i] = 10 + ch - 'A';
		else return std::nullopt;
	}
	return ccColor3B{
		static_cast<GLubyte>(v[0] * 16 + v[1]),
		static_cast<GLubyte>(v[2] * 16 + v[3]),
		static_cast<GLubyte>(v[4] * 16 + v[5])
	};
}

std::vector<std::string> const& themeNames() {
	static std::vector<std::string> n = [] {
		std::vector<std::string> out;
		for (auto const& t : themes()) out.push_back(t.name);
		return out;
	}();
	return n;
}

std::vector<std::string> const& moodNames() {
	static std::vector<std::string> n = [] {
		std::vector<std::string> out;
		for (auto const& m : moods()) out.push_back(m.name);
		return out;
	}();
	return n;
}

std::vector<Style> const& allStyles() {
	static std::vector<Style> styles = [] {
		std::vector<Style> out;
		for (auto const& th : themes()) {
			for (auto const& mo : moods()) {
				Style s;
				s.theme = th.name;
				s.mood = mo.name;
				s.name = fmt::format("{} - {}", th.name, mo.name);
				s.hint = fmt::format("Theme: {}. Mood: {}.", th.hint, mo.hint);
				s.keywords = th.keywords;
				s.density = mo.density;
				s.scaleMul = mo.scale;

				float baseHue = 0.f;
				bool first = true;
				int idx = 0;
				for (auto const& hex : th.colors) {
					auto c = parseHex(hex).value_or(ccColor3B{255, 255, 255});
					auto hsv = toHSV(c);
					if (first) { baseHue = hsv.h; first = false; }
					if (mo.mono) {
						hsv.h = baseHue;
						hsv.s = 0.65f;
						hsv.v = 0.25f + 0.17f * static_cast<float>(idx);
					} else {
						hsv.h += mo.hueShift;
						hsv.s *= mo.sat;
						hsv.v *= mo.val;
					}
					s.palette.push_back(fromHSV(hsv));
					++idx;
				}
				out.push_back(std::move(s));
			}
		}
		if (out.size() != 132) {
			log::warn("Spec Auto Deco: expected 132 styles, built {}", out.size());
		}
		return out;
	}();
	return styles;
}

Style const* styleAt(int index) {
	auto const& s = allStyles();
	if (index < 0 || index >= static_cast<int>(s.size())) return nullptr;
	return &s[index];
}

}
