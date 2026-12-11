#pragma once
#include "Common.hpp"
#include "AIClient.hpp"
#include "DecoBuilder.hpp"

namespace spec {

struct ChatMsg {
	enum Kind { User, AI, Info } kind = Info;
	std::string text;
};

// Survives closing/reopening the panel (and moving between main menu and editor).
struct Session {
	std::vector<ChatMsg> chat;
	std::vector<Turn> turns;
	Plan plan;
	bool hasPlan = false;
	unsigned seed = 1;
	int styleIndex = -1;
	bool replaceLast = true;
	std::string imageB64, imageMime, imagePath, imageName;
	uint64_t lastBatchId = 0;
};
Session& session();

class AutoDecoPanel : public Popup {
public:
	static AutoDecoPanel* create();
	~AutoDecoPanel() override;

protected:
	bool init();

	void onSend(CCObject*);
	void onAttach(CCObject*);
	void onClearImage(CCObject*);
	void onStyle(CCObject*);
	void onUndoLast(CCObject*);
	void onUndoAll(CCObject*);
	void onReroll(CCObject*);
	void onSettings(CCObject*);
	void onMyLevels(CCObject*);
	void onToggleReplace(CCObject*);

	void addMessage(ChatMsg::Kind kind, std::string text);
	void rebuildChat();
	void setStatus(std::string const& text, bool error = false);
	void refreshStyle();
	void refreshImage();
	void setBusy(bool busy);
	void loadImage(std::string const& path);
	void onResponse(web::WebResponse resp);
	void applyCurrentPlan(bool reroll);
	CCNode* makeBubble(ChatMsg const& msg, float width);

	ScrollLayer* m_scroll = nullptr;
	TextInput* m_input = nullptr;
	CCLabelBMFont* m_status = nullptr;
	CCLabelBMFont* m_styleLabel = nullptr;
	ButtonSprite* m_sendSpr = nullptr;
	CCNode* m_thumbHolder = nullptr;
	CCMenuItemToggler* m_replaceToggle = nullptr;
	async::TaskHolder<web::WebResponse> m_aiTask;
	bool m_busy = false;
};

}
