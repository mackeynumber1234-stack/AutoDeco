#pragma once
#include "Common.hpp"
#include <optional>

namespace spec {

// A style = a theme (what it looks like) x a mood (how it feels).
// 12 themes x 11 moods = 132 built-in styles.
struct Style {
	std::string theme;
	std::string mood;
	std::string name;
	std::string hint;
	std::vector<std::string> keywords;       // object-name keywords to prefer
	std::vector<cocos2d::ccColor3B> palette; // suggested palette
	float density = 1.f;
	float scaleMul = 1.f;
};

std::vector<Style> const& allStyles();
std::vector<std::string> const& themeNames();
std::vector<std::string> const& moodNames();
Style const* styleAt(int index); // nullptr when index is out of range (= "no preset")

std::string toHex(cocos2d::ccColor3B c);
std::optional<cocos2d::ccColor3B> parseHex(std::string const& s);

}
