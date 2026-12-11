# Spec Auto Deco (Geode mod)

AI-powered auto decoration for the Geometry Dash editor.
Targets **Geode v6.1.0 / Geometry Dash 2.2091** (Windows, Android, macOS).

## How it works
1. You chat ("dark crystal cave, purple glows") and optionally attach a reference image.
2. The mod sends the AI a summary of your layout, your style preset and a catalog of real decoration objects discovered in your game.
3. The AI answers with a small set of **rules** (e.g. "crystals on block tops", "big glow shapes in the background") plus a palette.
4. The mod expands the rules against your actual blocks, places the objects, and adds color triggers for the palette at the start of the level.
5. Every result is one undo step. **Undo**, **Undo all** and **Re-roll** are in the panel.

Safety: the mod only places objects the game itself classifies as `Decoration` (no hazards, portals, orbs or gameplay triggers), and only removes objects it created.

## Build
Easiest (no setup): push this folder to a GitHub repo and run the **Build Mod** workflow. Download the `.geode` from the artifacts.

Local build:
```
geode sdk install     # or: geode sdk update
geode build
```
Then copy the produced `.geode` into your Geode `mods` folder.

Before building, edit `mod.json`: change `id` (`yourname.spec-auto-deco`) and `developer`.

## Setup in game
Open the mod settings (gear icon in the panel) and paste your Anthropic API key (console.anthropic.com).
The default model is `claude-sonnet-5-5`. You can change the model and URL in settings.
Your messages, a text summary of the level layout and any attached image are sent to the API.

## Where the buttons are
- Main menu: bottom menu row (pink "AD" button)
- Editor: small "AD" button on the right, and in the editor pause menu (top-right)
- The panel can be opened anywhere, but placing objects needs an open editor.

## Notes for the first compile
This was written against the Geode v6 docs but not compiled here. If the compiler complains, these are the likeliest spots:
- `file::FilePickOptions` filter construction and the result type of `file::pick` (AutoDecoPanel.cpp, `onAttach`)
- `TextInput::create/getString/setString` and `SimpleTextArea::create` signatures (v6 rewrote TextInput)
- `LevelEditorLayer::createObjectsFromString(str, bool, bool)` and `removeObject(obj, bool)` (DecoBuilder.cpp)
- `ObjectToolbox::intKeyToFrame` / `GameObject::createWithKey` (ObjectCatalog.cpp)
- Button positions (editor / pause menu) may need nudging per resolution.

## Files
- `AutoDecoPanel` chat + controls, `StylePickerPopup` the 132 styles, `Styles` style data
- `AIClient` prompt + API format (swap this file to use a different AI provider)
- `DecoBuilder` rule parsing, placement, undo history
- `LayoutScanner` reads your level, `ObjectCatalog` finds valid decoration IDs
