# Changelog

## v1.3.1 - 2026-12-19

### Fixed

- Make the Danger Zone whole-kit copy follow the active player. With P2 active, the label and confirmation show P2 to P1, and the action copies P2's saved kit to P1.

### Changed

- Refresh the Icon Kit and Dual Icon Tools screenshots.

## v1.3.0 - 2026-12-19

### Added

- Add experimental More Icons 3.0.2 support for separate P2 custom icons, including garage selection, previews, gameplay, profiles and kit storage.
- Apply Better Icon Randomizer 1.5.8 selections with Icon Randomizer API 3.0.2, and Icon Steal 1.2.0 Copy Icons / Copy Plus actions, to both kits.
- Add whole-kit copy and link controls to Dual Icon Tools for the icon modes and related kit settings.
- Expose the read-only v3 appearance API with both effective kits, gameplay assignments, dual state and resolved per-mode palettes. Keep the existing v1 and v2 APIs available.

### Changed

- Extend Icon Save 1.1.3 paired presets to preserve both kits, More Icons selections and per-mode palettes. Older P1-only presets leave P2 unchanged.
- Update the compatibility guide and API examples for the new integrations and v3 state.
- Remove the test-source step from CI and exclude the test files from the repository.

### Fixed

- Keep More Icons Robot and Spider rendering stable by avoiding redundant rebinding and waiting until the required sprite parts and frames are ready.
- Fix CI build jobs that displayed the unresolved matrix expression instead of the platform name.

## v1.2.3 - 2026-12-18

### Fixed

- Use Geometry Dash's native Ghost Trail for Robot and Spider with each player's own icon and gravity direction.
- Keep Robot and Spider sprites stable during rapid inputs at portals, including editor playtests. Prevent Spider from getting stuck at the temporary teleport scale.
- Restore both players' regular trails after restarting with **Swap Kits on P2 Exit** enabled. Practice checkpoints keep their saved kit assignment.
- Keep Custom Wave Trail's fixed colors and RGB tied to the equipped kits across dual exits and reentries, including Mini Wave.

## v1.2.2

### Changed

- Package the tool icons as a spritesheet and include the guide screenshots for the in-game mod description.
- Use stable node IDs and handle missing optional menu controls more safely.

### Fixed

- Apply per-mode colors to both garage previews when their icons are redrawn.
- Remember the color picker's selection between sessions. Press General again to return to the last mode.

## v1.2.1 - 2026-12-17

### Changed

- Standardize C++ formatting and reorganize the garage, color picker, and Dual Icon Tools code.
- Consolidate kit, palette, and icon selection logic while preserving saved kits and the public API.

### Fixed

- Avoid a Geode editor warning for the settings button's loader resource.

## v1.2.0 - 2026-12-17

### Added

- Customize primary, secondary and glow colors for each mode and player, with an independent glow toggle through **Per-Gamemode Colors**.
- Read effective colors for a specific mode through the v2 palette API.

### Changed

- Open mod settings from the gear in Dual Icon Tools. Click a player preview to choose the active kit and copy direction.
- Preserve mode palettes when copying, swapping, resetting or undoing kits and in paired Icon Save presets.
- Refresh the screenshots for the Icon Kit and Dual Icon Tools.

## v1.1.2

- Make kit options white, separate Danger Zone visually, and remove reset icons from its buttons.

## v1.1.1

- Use the selected player as the copy source in Dual Icon Tools and show the copy direction.
- Move P2 reset into a Danger Zone and enlarge the kit swap button.

## v1.1.0

- Open Dual Icon Tools from the garage to preview both kits, copy in either direction by category, swap kits or reset P2.
- Undo successive kit operations and Icon Save presets during the current garage visit.
- Link P2's icons, primary color, secondary color, glow and effects independently, with an option to invert linked colors.
- Offer a one-time copy from P1 when setting up P2 for the first time.

## v1.0.2

- Keep P2's glow on its own palette after mode changes and color new Trail 6 segments with the effective secondary color.
- Restore the regular trail around dual resets and Start Pos, preserving the stroke state when switching trail styles.
- Expose a read-only appearance API for both effective kits, the garage selection and the current dual assignments.
- Document the consumer changes needed for official support in Icon Gradients, More Icons and Chroma Icons.

## v1.0.1

- Keep the 2P profile toggle and selection local to your profile.
- Sync the garage cursors and explosion toggle with the visible page and the selected kit.
- Update the P2 preview once per icon change and restore the temporary kit assignment at each checkpoint.

## v1.0.0

- Publish Different Dual Icon as an independent fork of Weebifying's Separate Dual Icons.
- Port the mod to Geometry Dash 2.2091 and Geode 6.1.0.
- Add independent P1 and P2 icon kits, palette links, copy options and dual-exit kit switching.
- Improve compatibility with Icon Save, Custom Wave Trail, Globed, Mega Hack, Icon Gradients and More Icons.
- Preserve credits for the original Geometry Dash 2.1 mod and the people who tested the Geode version.
