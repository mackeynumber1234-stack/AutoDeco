#pragma once
#include "Common.hpp"
#include "LayoutScanner.hpp"
#include "Styles.hpp"

namespace spec {

struct Turn {
	std::string role; // "user" | "assistant"
	std::string text;
	std::string imageB64;
	std::string imageMime;
};

std::string buildSystemPrompt(LayoutInfo const& layout, Style const* style);
matjson::Value buildRequestBody(std::string const& model, std::string const& system, std::vector<Turn> const& turns);

struct ApiReply {
	bool ok = false;
	std::string text;  // assistant text on success
	std::string error; // human-readable error on failure
};
ApiReply parseApiReply(int httpCode, std::string const& body);

}
