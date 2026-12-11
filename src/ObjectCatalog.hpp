#pragma once
#include "Common.hpp"

namespace spec {

// Discovers which object IDs are plain decoration in the *running* game
// (so the AI never has to guess IDs, and can never place hazards / triggers).
class ObjectCatalog {
public:
	static ObjectCatalog& get();

	void ensureBuilt();
	bool isValid(int id) const { return m_ids.contains(id); }
	size_t size() const { return m_ids.size(); }

	// "family: id,id,id; family: ..." with families matching `prefer` keywords listed first.
	std::string describe(std::vector<std::string> const& prefer, size_t maxChars) const;

private:
	struct Entry {
		int id;
		std::string family;
	};
	bool m_built = false;
	std::vector<Entry> m_entries;
	std::unordered_set<int> m_ids;
};

}
