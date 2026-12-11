#include "StylePickerPopup.hpp"
#include "Styles.hpp"

namespace spec {

StylePickerPopup* StylePickerPopup::create(int current, std::function<void(int)> onPick) {
	auto ret = new StylePickerPopup();
	if (ret->init(current, std::move(onPick))) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

bool StylePickerPopup::init(int current, std::function<void(int)> onPick) {
	if (!Popup::init(440.f, 290.f)) return false;
	m_onPick = std::move(onPick);
	this->setTitle("Choose a Style");

	auto const& themes = themeNames();
	auto const& moods = moodNames();
	int const cols = 4;
	float const viewW = 410.f, viewH = 212.f;
	float const cellW = 98.f, cellH = 28.f, headerH = 26.f, pad = 10.f;
	int rows = (static_cast<int>(moods.size()) + cols - 1) / cols;
	float blockH = headerH + rows * cellH + pad;
	float topRowH = 38.f;
	float contentH = std::max(viewH, topRowH + blockH * static_cast<float>(themes.size()));

	// dark list background, GD style
	auto bg = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
	bg->setContentSize({ viewW + 6.f, viewH + 6.f });
	bg->setColor({ 0, 0, 0 });
	bg->setOpacity(95);
	bg->setPosition({ 220.f, 134.f });
	m_mainLayer->addChild(bg);

	auto scroll = ScrollLayer::create({ viewW, viewH });
	scroll->setPosition({ 220.f - viewW / 2.f, 134.f - viewH / 2.f });
	m_mainLayer->addChild(scroll);

	auto content = scroll->m_contentLayer;
	content->setContentSize({ viewW, contentH });

	auto menu = CCMenu::create();
	menu->setPosition({ 0.f, 0.f });
	menu->setContentSize({ viewW, contentH });
	content->addChild(menu);

	auto addStyleButton = [&](char const* label, int tag, bool selected, float cx, float cy, int width) {
		auto spr = ButtonSprite::create(label, width, true, "bigFont.fnt",
			selected ? "GJ_button_01.png" : "GJ_button_04.png", 24.f, 0.45f);
		auto btn = CCMenuItemSpriteExtra::create(spr, nullptr, this, menu_selector(StylePickerPopup::onPick));
		btn->setTag(tag);
		btn->setPosition({ cx, cy });
		menu->addChild(btn);
	};

	// tag 0 = "no preset", tag N+1 = style N
	addStyleButton("No preset (let the AI decide)", 0, current < 0, viewW / 2.f, contentH - topRowH / 2.f, 250);

	for (size_t t = 0; t < themes.size(); ++t) {
		float blockTop = contentH - topRowH - blockH * static_cast<float>(t);

		auto header = CCLabelBMFont::create(themes[t].c_str(), "goldFont.fnt");
		header->setScale(0.55f);
		header->setAnchorPoint({ 0.f, 0.5f });
		header->setPosition({ 10.f, blockTop - headerH / 2.f });
		content->addChild(header);

		for (size_t m = 0; m < moods.size(); ++m) {
			int idx = static_cast<int>(t * moods.size() + m);
			int col = static_cast<int>(m) % cols;
			int row = static_cast<int>(m) / cols;
			float cx = 10.f + cellW / 2.f + col * (cellW + 2.f);
			float cy = blockTop - headerH - cellH * (static_cast<float>(row) + 0.5f);
			addStyleButton(moods[m].c_str(), idx + 1, idx == current, cx, cy, static_cast<int>(cellW) - 8);
		}
	}

	scroll->scrollToTop();

	auto hint = CCLabelBMFont::create("12 themes x 11 moods = 132 styles", "chatFont.fnt");
	hint->setScale(0.6f);
	hint->setOpacity(170);
	hint->setPosition({ 220.f, 14.f });
	m_mainLayer->addChild(hint);

	return true;
}

void StylePickerPopup::onPick(CCObject* sender) {
	int tag = static_cast<CCNode*>(sender)->getTag();
	if (m_onPick) m_onPick(tag - 1);
	this->onClose(nullptr);
}

}
