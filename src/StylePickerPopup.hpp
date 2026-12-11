#pragma once
#include "Common.hpp"

namespace spec {

// Scrollable, grouped picker for the 132 built-in styles (12 themes x 11 moods).
class StylePickerPopup : public Popup {
public:
	static StylePickerPopup* create(int current, std::function<void(int)> onPick);

protected:
	bool init(int current, std::function<void(int)> onPick);
	void onPick(CCObject* sender);

	std::function<void(int)> m_onPick;
};

}
