#include "Common.hpp"
#include "AutoDecoPanel.hpp"

#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/EditorUI.hpp>

namespace {

CCSprite* makeIcon(CircleBaseSize size) {
	auto label = CCLabelBMFont::create("AD", "bigFont.fnt");
	label->setScale(0.7f);
	return CircleButtonSprite::create(label, CircleBaseColor::Pink, size);
}

void openPanel() {
	if (auto panel = spec::AutoDecoPanel::create()) panel->show();
}

}

class $modify(SpecMenuLayer, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		if (!Mod::get()->getSettingValue<bool>("show-main-menu-button")) return true;

		auto btn = CCMenuItemSpriteExtra::create(makeIcon(CircleBaseSize::Medium), nullptr, this, menu_selector(SpecMenuLayer::onAutoDeco));
		btn->setID("auto-deco-button"_spr);

		if (auto menu = this->getChildByID("bottom-menu")) {
			menu->addChild(btn);
			menu->updateLayout();
		} else {
			auto fallback = CCMenu::create();
			fallback->addChild(btn);
			fallback->setPosition({ 40.f, 40.f });
			this->addChild(fallback);
		}
		return true;
	}

	void onAutoDeco(CCObject*) { openPanel(); }
};

class $modify(SpecEditorPause, EditorPauseLayer) {
	bool init(LevelEditorLayer* lel) {
		if (!EditorPauseLayer::init(lel)) return false;
		if (!Mod::get()->getSettingValue<bool>("show-editor-button")) return true;

		auto menu = CCMenu::create();
		auto btn = CCMenuItemSpriteExtra::create(makeIcon(CircleBaseSize::Small), nullptr, this, menu_selector(SpecEditorPause::onAutoDeco));
		btn->setID("auto-deco-button"_spr);
		menu->addChild(btn);
		auto win = CCDirector::get()->getWinSize();
		menu->setPosition({ win.width - 32.f, win.height - 32.f });
		this->addChild(menu);
		return true;
	}

	void onAutoDeco(CCObject*) { openPanel(); }
};

class $modify(SpecEditorUI, EditorUI) {
	bool init(LevelEditorLayer* lel) {
		if (!EditorUI::init(lel)) return false;
		if (!Mod::get()->getSettingValue<bool>("show-editor-button")) return true;

		auto btn = CCMenuItemSpriteExtra::create(makeIcon(CircleBaseSize::Tiny), nullptr, this, menu_selector(SpecEditorUI::onAutoDeco));
		btn->setID("auto-deco-button"_spr);

		auto menu = CCMenu::create();
		menu->addChild(btn);
		auto win = CCDirector::get()->getWinSize();
		menu->setPosition({ win.width - 28.f, win.height - 120.f });
		this->addChild(menu);
		return true;
	}

	void onAutoDeco(CCObject*) { openPanel(); }
};
