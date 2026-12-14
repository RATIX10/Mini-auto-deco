# Mini Auto-Deco

A Geometry Dash editor mod for **GD 2.209 / 2.2091** and **Geode v6.0.0+** that helps you create decoration samples, save/share styles as JSON files, and apply them to selected editor objects.

## Features
- **Display Sample:** Places base sample objects (`Block`, `Spike`, `Slope`, `OrbPad`) in the editor so you can build and decorate around them.
- **Save Style:** Captures decoration offsets, rotation, scale, and Z-order relative to base objects and saves them to `style_<name>.json` in the mod's save folder.
- **Load File:** Loads a style from `style_<name>.json` for the selected style (`default`, `modern`, or `blood`).
- **Built-in Presets:** Includes basic preset templates for `modern` and `blood` alongside `default`, which can be overridden by saving your own sample.
- **Category & Mod Settings:** Toggle decoration for blocks, spikes, slopes, and orbs/pads, hide sample base objects after saving, randomize rotation slightly, and switch interface language (`English` / `Slovenčina`).

## How to Use
1. Open a level in the **Level Editor** and click **Display Sample** (or select your own objects with surrounding decoration).
2. Add decoration around the sample objects and click **Save Style** to write `style_<name>.json`.
3. Select target objects in your level and click **Mini Auto-Deco** to apply the active style.

## Sharing Styles
- Share your `style_<name>.json` file from the mod's save directory with other players.
- Other players place the file in their mod's save directory and click **Load File** (or select the matching style) in the editor.

## Building with GitHub Actions
1. Upload the project files (`mod.json`, `CMakeLists.txt`, `changelog.md`, `src/`, etc.) to a GitHub repository.
2. Run the GitHub Actions workflow to build the mod for your target platform.
3. Download the `.zip` artifact from the completed workflow run, extract it, and install the `.geode` file via **Geode**.
