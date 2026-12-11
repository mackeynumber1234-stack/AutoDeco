#include "AutoDecoPanel.hpp"
#include "ObjectCatalog.hpp"
#include "StylePickerPopup.hpp"
#include "Styles.hpp"

namespace spec {

static char const* kThinking = "Thinking...";

Session& session() {
	static Session s = [] {
		Session init;
		init.styleIndex = static_cast<int>(Mod::get()->getSavedValue<int64_t>("style", -1));
		init.replaceLast = Mod::get()->getSavedValue<bool>("replace-last", true);
		return init;
	}();
	return s;
}

static std::string trim(std::string s) {
	auto notSpace = [](unsigned char c) { return !std::isspace(c); };
	s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
	s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
	return s;
}

AutoDecoPanel* AutoDecoPanel::create() {
	auto ret = new AutoDecoPanel();
	if (ret->init()) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

AutoDecoPanel::~AutoDecoPanel() {
	// Closing the panel cancels an in-flight request (TaskHolder aborts it). Clean up the placeholder.
	if (m_busy) {
		auto& s = session();
		if (!s.chat.empty() && s.chat.back().text == kThinking) s.chat.pop_back();
		if (!s.turns.empty() && s.turns.back().role == "user") s.turns.pop_back();
	}
}

bool AutoDecoPanel::init() {
	if (!Popup::init(470.f, 300.f)) return false;
	this->setTitle("Spec Auto Deco");

	constexpr float W = 470.f, H = 300.f;
	auto& S = session();
	bool inEditor = LevelEditorLayer::get() != nullptr;

	// ---- left control column --------------------------------------------------
	auto leftBg = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
	leftBg->setContentSize({ 120.f, H - 46.f });
	leftBg->setColor({ 0, 0, 0 });
	leftBg->setOpacity(95);
	leftBg->setPosition({ 72.f, 12.f + (H - 46.f) / 2.f });
	m_mainLayer->addChild(leftBg);

	// ---- chat column ----------------------------------------------------------
	auto chatBg = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
	chatBg->setContentSize({ 318.f, 204.f });
	chatBg->setColor({ 0, 0, 0 });
	chatBg->setOpacity(95);
	chatBg->setPosition({ 140.f + 159.f, 62.f + 102.f });
	m_mainLayer->addChild(chatBg);

	m_scroll = ScrollLayer::create({ 306.f, 192.f });
	m_scroll->setPosition({ 146.f, 68.f });
	m_scroll->m_contentLayer->setLayout(
		ColumnLayout::create()
			->setAxisReverse(true)
			->setAxisAlignment(AxisAlignment::End)
			->setAutoGrowAxis(192.f)
			->setGap(6.f)
	);
	m_mainLayer->addChild(m_scroll);

	auto menu = CCMenu::create();
	menu->setPosition({ 0.f, 0.f });
	m_mainLayer->addChild(menu);

	auto addBtn = [&](CCNode* spr, SEL_MenuHandler sel, CCPoint pos) {
		auto b = CCMenuItemSpriteExtra::create(spr, nullptr, this, sel);
		b->setPosition(pos);
		menu->addChild(b);
		return b;
	};
	auto small = [](char const* text, int w, char const* tex = "GJ_button_04.png") {
		return ButtonSprite::create(text, w, true, "bigFont.fnt", tex, 22.f, 0.5f);
	};
	auto sectionLabel = [&](char const* text, float y) {
		auto l = CCLabelBMFont::create(text, "goldFont.fnt");
		l->setScale(0.45f);
		l->setPosition({ 72.f, y });
		m_mainLayer->addChild(l);
	};

	// STYLE
	sectionLabel("STYLE", 250.f);
	m_styleLabel = CCLabelBMFont::create("", "chatFont.fnt");
	m_styleLabel->setPosition({ 72.f, 234.f });
	m_mainLayer->addChild(m_styleLabel);
	addBtn(small("Choose Style", 104, "GJ_button_02.png"), menu_selector(AutoDecoPanel::onStyle), { 72.f, 212.f });

	// IMAGE
	sectionLabel("REFERENCE IMAGE", 190.f);
	auto thumbBg = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
	thumbBg->setContentSize({ 76.f, 48.f });
	thumbBg->setColor({ 30, 30, 50 });
	thumbBg->setPosition({ 72.f, 162.f });
	m_mainLayer->addChild(thumbBg);
	m_thumbHolder = CCNode::create();
	m_thumbHolder->setContentSize({ 70.f, 44.f });
	m_thumbHolder->setAnchorPoint({ 0.5f, 0.5f });
	m_thumbHolder->setPosition({ 72.f, 162.f });
	m_mainLayer->addChild(m_thumbHolder);
	addBtn(small("Attach", 56, "GJ_button_01.png"), menu_selector(AutoDecoPanel::onAttach), { 50.f, 130.f });
	addBtn(small("X", 30, "GJ_button_06.png"), menu_selector(AutoDecoPanel::onClearImage), { 108.f, 130.f });

	// REPLACE toggle
	m_replaceToggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(AutoDecoPanel::onToggleReplace), 0.5f);
	m_replaceToggle->setPosition({ 32.f, 104.f });
	m_replaceToggle->toggle(S.replaceLast);
	menu->addChild(m_replaceToggle);
	auto replaceLbl = CCLabelBMFont::create("Replace last result", "chatFont.fnt");
	replaceLbl->setScale(0.55f);
	replaceLbl->setAnchorPoint({ 0.f, 0.5f });
	replaceLbl->setPosition({ 46.f, 104.f });
	m_mainLayer->addChild(replaceLbl);

	// REVERT
	sectionLabel("REVERT", 84.f);
	addBtn(small("Undo", 50, "GJ_button_06.png"), menu_selector(AutoDecoPanel::onUndoLast), { 46.f, 62.f });
	addBtn(small("Undo all", 56, "GJ_button_06.png"), menu_selector(AutoDecoPanel::onUndoAll), { 106.f, 62.f });
	addBtn(small("Re-roll", 104, "GJ_button_02.png"), menu_selector(AutoDecoPanel::onReroll), { 72.f, 36.f });
	if (!inEditor) {
		addBtn(small("My Levels", 104, "GJ_button_01.png"), menu_selector(AutoDecoPanel::onMyLevels), { 72.f, 14.f });
	}

	// settings gear (top-left of popup)
	auto gear = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
	gear->setScale(0.5f);
	addBtn(gear, menu_selector(AutoDecoPanel::onSettings), { 22.f, H - 22.f });

	// ---- input row --------------------------------------------------------------
	m_input = TextInput::create(250.f, "Describe the deco you want...", "chatFont.fnt");
	m_input->setMaxCharCount(600);
	m_input->setPosition({ 140.f + 127.f, 40.f });
	m_mainLayer->addChild(m_input);

	m_sendSpr = ButtonSprite::create("Send", 52, true, "goldFont.fnt", "GJ_button_01.png", 28.f, 0.6f);
	addBtn(m_sendSpr, menu_selector(AutoDecoPanel::onSend), { W - 12.f - 30.f, 40.f });

	m_status = CCLabelBMFont::create("", "chatFont.fnt");
	m_status->setScale(0.55f);
	m_status->setAnchorPoint({ 0.f, 0.5f });
	m_status->setPosition({ 146.f, 16.f });
	m_mainLayer->addChild(m_status);

	// ---- first-run content ------------------------------------------------------
	if (S.chat.empty()) {
		S.chat.push_back({ ChatMsg::Info,
			"Hi! Describe the decoration you want, e.g. \"dark crystal cave with purple glows\". "
			"Attach a screenshot to copy its style. Every result can be undone with Undo / Undo all." });
		if (!inEditor) {
			S.chat.push_back({ ChatMsg::Info,
				"No level is open. Chat works here, but to place objects open a level in the editor "
				"and use the Auto Deco button there (or pick a level with My Levels)." });
		}
	}

	refreshStyle();
	refreshImage();
	rebuildChat();
	setStatus(inEditor ? "Editor connected." : "No editor open (chat only).");
	return true;
}

// ------------------------------------------------------------------ UI helpers

CCNode* AutoDecoPanel::makeBubble(ChatMsg const& msg, float width) {
	char const* who = msg.kind == ChatMsg::User ? "You" : msg.kind == ChatMsg::AI ? "Spec AI" : "Info";
	ccColor3B bg = msg.kind == ChatMsg::User ? ccColor3B{ 40, 80, 150 }
		: msg.kind == ChatMsg::AI ? ccColor3B{ 40, 110, 70 } : ccColor3B{ 90, 70, 30 };

	auto text = SimpleTextArea::create(msg.text, "chatFont.fnt", 0.6f, width - 16.f);
	float textH = text->getContentSize().height;
	float h = textH + 28.f;

	auto node = CCNode::create();
	node->setContentSize({ width, h });

	auto panel = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
	panel->setContentSize({ width, h });
	panel->setColor(bg);
	panel->setOpacity(120);
	panel->setAnchorPoint({ 0.f, 0.f });
	node->addChild(panel);

	auto header = CCLabelBMFont::create(who, "goldFont.fnt");
	header->setScale(0.4f);
	header->setAnchorPoint({ 0.f, 0.5f });
	header->setPosition({ 8.f, h - 10.f });
	node->addChild(header);

	text->setAnchorPoint({ 0.f, 1.f });
	text->setPosition({ 8.f, h - 20.f });
	node->addChild(text);
	return node;
}

void AutoDecoPanel::rebuildChat() {
	auto content = m_scroll->m_contentLayer;
	content->removeAllChildren();
	for (auto const& m : session().chat) {
		content->addChild(makeBubble(m, 296.f));
	}
	content->updateLayout();
	content->setPositionY(0.f); // newest message visible
}

void AutoDecoPanel::addMessage(ChatMsg::Kind kind, std::string text) {
	session().chat.push_back({ kind, std::move(text) });
	rebuildChat();
}

void AutoDecoPanel::setStatus(std::string const& text, bool error) {
	m_status->setString(text.c_str());
	m_status->setColor(error ? ccColor3B{ 255, 120, 120 } : ccColor3B{ 255, 255, 255 });
	m_status->limitLabelWidth(300.f, 0.55f, 0.2f);
}

void AutoDecoPanel::refreshStyle() {
	auto* st = styleAt(session().styleIndex);
	m_styleLabel->setString(st ? st->name.c_str() : "No preset");
	m_styleLabel->limitLabelWidth(108.f, 0.5f, 0.2f);
}

void AutoDecoPanel::refreshImage() {
	m_thumbHolder->removeAllChildren();
	auto& s = session();
	if (s.imageB64.empty()) {
		auto l = CCLabelBMFont::create("none", "chatFont.fnt");
		l->setScale(0.6f);
		l->setOpacity(140);
		l->setPosition({ 35.f, 22.f });
		m_thumbHolder->addChild(l);
		return;
	}
	CCSprite* spr = CCSprite::create(s.imagePath.c_str());
	if (spr && spr->getContentWidth() > 0.f) {
		float sc = std::min(70.f / spr->getContentWidth(), 44.f / spr->getContentHeight());
		spr->setScale(sc);
		spr->setPosition({ 35.f, 22.f });
		m_thumbHolder->addChild(spr);
	} else {
		auto l = CCLabelBMFont::create(s.imageName.c_str(), "chatFont.fnt");
		l->limitLabelWidth(66.f, 0.5f, 0.2f);
		l->setPosition({ 35.f, 22.f });
		m_thumbHolder->addChild(l);
	}
}

void AutoDecoPanel::setBusy(bool busy) {
	m_busy = busy;
	m_sendSpr->setString(busy ? "Stop" : "Send");
}

// ------------------------------------------------------------------ callbacks

void AutoDecoPanel::onToggleReplace(CCObject* sender) {
	bool now = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
	session().replaceLast = now;
	Mod::get()->setSavedValue<bool>("replace-last", now);
}

void AutoDecoPanel::onSettings(CCObject*) {
	openSettingsPopup(Mod::get(), false);
}

void AutoDecoPanel::onMyLevels(CCObject*) {
	this->onClose(nullptr);
	geode::utils::cocos::switchToScene(LevelBrowserLayer::create(GJSearchObject::create(SearchType::MyLevels)));
}

void AutoDecoPanel::onStyle(CCObject*) {
	WeakRef<AutoDecoPanel> self = this;
	StylePickerPopup::create(session().styleIndex, [self](int idx) {
		session().styleIndex = idx;
		Mod::get()->setSavedValue<int64_t>("style", idx);
		if (auto p = self.lock()) p->refreshStyle();
	})->show();
}

void AutoDecoPanel::onAttach(CCObject*) {
	file::FilePickOptions opts;
	opts.filters.push_back({ "Images", { "*.png", "*.jpg", "*.jpeg", "*.webp", "*.gif" } });

	WeakRef<AutoDecoPanel> self = this;
	async::spawn(file::pick(file::PickMode::OpenFile, opts), [self](auto result) {
		auto panel = self.lock();
		if (!panel) return;
		if (!result.isOk()) {
			panel->setStatus("Could not open the file picker.", true);
			return;
		}
		auto picked = std::move(result).unwrap();
		if (!picked) return; // cancelled
		panel->loadImage(picked->string());
	});
}

void AutoDecoPanel::loadImage(std::string const& path) {
	auto dot = path.rfind('.');
	std::string ext = dot == std::string::npos ? "" : path.substr(dot + 1);
	std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });

	std::string mime;
	if (ext == "png") mime = "image/png";
	else if (ext == "jpg" || ext == "jpeg") mime = "image/jpeg";
	else if (ext == "webp") mime = "image/webp";
	else if (ext == "gif") mime = "image/gif";
	else {
		setStatus("Unsupported image type (use png, jpg, webp or gif).", true);
		return;
	}

	auto data = file::readBinary(path);
	if (data.isErr()) {
		setStatus("Could not read that file.", true);
		return;
	}
	auto bytes = std::move(data).unwrap();
	if (bytes.size() > 4'500'000) {
		setStatus("Image is over 4.5 MB - please use a smaller one.", true);
		return;
	}

	auto& s = session();
	if (!s.imagePath.empty()) CCTextureCache::get()->removeTextureForKey(s.imagePath.c_str());
	s.imageB64 = utils::base64::encode(bytes);
	s.imageMime = mime;
	s.imagePath = path;
	auto slash = path.find_last_of("/\\");
	s.imageName = slash == std::string::npos ? path : path.substr(slash + 1);
	refreshImage();
	setStatus("Image attached - it will be sent with your next message.");
}

void AutoDecoPanel::onClearImage(CCObject*) {
	auto& s = session();
	if (!s.imagePath.empty()) CCTextureCache::get()->removeTextureForKey(s.imagePath.c_str());
	s.imageB64.clear();
	s.imageMime.clear();
	s.imagePath.clear();
	s.imageName.clear();
	refreshImage();
	setStatus("Image removed.");
}

void AutoDecoPanel::onUndoLast(CCObject*) {
	if (!LevelEditorLayer::get()) {
		setStatus("Open this panel from inside the editor to undo.", true);
		return;
	}
	if (DecoHistory::get().undoLast()) setStatus("Reverted the last result.");
	else setStatus("Nothing to undo.", true);
}

void AutoDecoPanel::onUndoAll(CCObject*) {
	if (!LevelEditorLayer::get()) {
		setStatus("Open this panel from inside the editor to undo.", true);
		return;
	}
	int n = DecoHistory::get().undoAll();
	setStatus(n > 0 ? fmt::format("Removed {} objects (all results reverted).", n) : "Nothing to undo.", n == 0);
}

void AutoDecoPanel::onReroll(CCObject*) {
	if (!session().hasPlan) {
		setStatus("Generate something first, then re-roll for a new random variation.", true);
		return;
	}
	applyCurrentPlan(true);
}

// ------------------------------------------------------------------ sending

void AutoDecoPanel::onSend(CCObject*) {
	auto& S = session();

	if (m_busy) { // acts as "Stop"
		m_aiTask.cancel();
		if (!S.chat.empty() && S.chat.back().text == kThinking) S.chat.pop_back();
		if (!S.turns.empty() && S.turns.back().role == "user") S.turns.pop_back();
		setBusy(false);
		rebuildChat();
		setStatus("Stopped.");
		return;
	}

	std::string text = trim(std::string(m_input->getString()));
	if (text.empty() && S.imageB64.empty()) return;

	auto key = Mod::get()->getSettingValue<std::string>("api-key");
	if (key.empty()) {
		addMessage(ChatMsg::Info, "No API key yet. Click the gear icon (top-left) and paste your Anthropic API key into this mod's settings.");
		return;
	}

	// shown in chat
	std::string shown = text;
	if (!S.imageB64.empty()) shown += (shown.empty() ? "" : "\n") + std::string("[image: ") + S.imageName + "]";
	S.chat.push_back({ ChatMsg::User, shown });

	// sent to the AI
	Turn turn{ "user", text.empty() ? "Decorate the level in the style of the attached image." : text, S.imageB64, S.imageMime };
	S.turns.push_back(std::move(turn));
	if (S.turns.size() > 12) S.turns.erase(S.turns.begin(), S.turns.begin() + (S.turns.size() - 12));
	if (S.turns.front().role != "user") S.turns.erase(S.turns.begin());

	// the image is consumed by this message
	if (!S.imagePath.empty()) CCTextureCache::get()->removeTextureForKey(S.imagePath.c_str());
	S.imageB64.clear(); S.imageMime.clear(); S.imagePath.clear(); S.imageName.clear();
	refreshImage();

	m_input->setString("");
	S.chat.push_back({ ChatMsg::Info, kThinking });
	rebuildChat();

	auto* lel = LevelEditorLayer::get();
	LayoutInfo layout = lel ? scanLayout(lel) : LayoutInfo{};
	std::string system = buildSystemPrompt(layout, styleAt(S.styleIndex));
	auto body = buildRequestBody(Mod::get()->getSettingValue<std::string>("model"), system, S.turns);

	web::WebRequest req;
	req.header("x-api-key", key);
	req.header("anthropic-version", "2023-06-01");
	req.bodyJSON(body);

	setBusy(true);
	setStatus("Waiting for the AI...");
	m_aiTask.spawn(
		req.post(Mod::get()->getSettingValue<std::string>("api-url")),
		[this](web::WebResponse resp) { this->onResponse(std::move(resp)); }
	);
}

void AutoDecoPanel::onResponse(web::WebResponse resp) {
	auto& S = session();
	setBusy(false);
	if (!S.chat.empty() && S.chat.back().text == kThinking) S.chat.pop_back();

	std::string body = resp.string().unwrapOr("");
	auto reply = parseApiReply(resp.code(), body);
	if (!reply.ok) {
		if (!S.turns.empty() && S.turns.back().role == "user") S.turns.pop_back();
		addMessage(ChatMsg::Info, "Request failed - " + reply.error);
		setStatus("Request failed.", true);
		return;
	}

	S.turns.push_back({ "assistant", reply.text, "", "" });

	auto plan = parsePlan(reply.text);
	if (plan.isErr()) {
		// Plain-text answer (or a bad format). Show it as-is so nothing is lost.
		addMessage(ChatMsg::AI, trim(reply.text));
		setStatus("Reply had no deco rules.");
		return;
	}

	S.plan = std::move(plan).unwrap();
	S.hasPlan = true;
	std::string msg = S.plan.reply.empty() ? "Done." : S.plan.reply;
	if (S.plan.rules.empty()) {
		addMessage(ChatMsg::AI, msg);
		setStatus("No changes made.");
		return;
	}
	addMessage(ChatMsg::AI, msg);
	++S.seed;
	applyCurrentPlan(false);
}

void AutoDecoPanel::applyCurrentPlan(bool reroll) {
	auto& S = session();
	auto* lel = LevelEditorLayer::get();
	if (!lel) {
		addMessage(ChatMsg::Info, "I have rules ready, but no editor is open. Open a level in the editor, open this panel there, and press Re-roll to place them.");
		setStatus("Open the editor to apply.", true);
		return;
	}

	auto& history = DecoHistory::get();
	if (reroll || S.replaceLast) history.undoBatchIfLast(S.lastBatchId);
	if (reroll) ++S.seed;

	auto layout = scanLayout(lel);
	int maxObjects = static_cast<int>(Mod::get()->getSettingValue<int64_t>("max-objects"));
	int channelStart = static_cast<int>(Mod::get()->getSettingValue<int64_t>("color-channel-start"));

	auto placed = expand(S.plan, layout, styleAt(S.styleIndex), S.seed, maxObjects);
	auto res = applyToEditor(lel, S.plan, placed, channelStart);
	if (res.isErr()) {
		addMessage(ChatMsg::Info, res.unwrapErr());
		setStatus("Nothing placed.", true);
		return;
	}

	auto batch = std::move(res).unwrap();
	size_t count = batch.objects.size();
	history.push(lel, std::move(batch));
	S.lastBatchId = history.lastId();
	setStatus(fmt::format("Placed {} objects. Use Undo to revert.", count));
}

}
