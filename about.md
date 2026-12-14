# Mini Auto-Deco

Create decoration samples in the Geometry Dash editor, save and share styles as JSON files, and apply them to selected objects.

## How It Works
- **Display Sample:** Places base objects (`Block`, `Spike`, `Slope`, `OrbPad`) in the editor as a starting template.
- **Save Style:** Saves decoration around base objects (position offset, rotation, scale, and Z-order) into `style_<name>.json` in the mod's save directory.
- **Load File:** Loads a saved style from `style_<name>.json` for the active style (`default`, `modern`, or `blood`).
- **Mini Auto-Deco (Apply):** Applies the active style to selected target objects in your level.

## Styles & Sharing
- Includes built-in base templates for **modern** and **blood**, alongside **default**.
- Saving your own sample writes to `style_<name>.json`, overriding or customizing that style.
- Share `style_<name>.json` with other players so they can load your style in their mod save folder.
