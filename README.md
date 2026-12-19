# Different Dual Icon

Different Dual Icon is a Geode mod for Geometry Dash that gives Player 1 and Player 2 separate icon kits. A kit contains the player's icons, colors, glow, trail, ship fire and death effects. You can edit each kit in the Icon Kit, manage both from Dual Icon Tools and optionally give each gamemode its own palette.

![The Geometry Dash Icon Kit with separate previews for Player 1 and Player 2](imgs/icons.png)

## Install

This independent fork continues [Separate Dual Icons](https://github.com/Weebifying/separate-dual-icons-geode). It targets **Geometry Dash 2.2091**, **Geode 6.1.0** and **Node IDs 1.25.0 or newer**.

1. Get the package for your platform from a completed [GitHub Actions build](https://github.com/nylunull/different-dual-icon/actions) or build it locally.
2. Place `nylunull.different_dual_icon.geode` in the game's `geode/mods` folder and restart Geometry Dash.

The fork has its own Geode ID and saved data. Kits from Separate Dual Icons are kept in that mod's data folder. Install only one of the two mods at a time.

## Set up your icon kits

1. Open the **Icon Kit** and choose **P1** or **P2** from the player previews.
2. Pick the icons and effects for that player. Open the color picker to edit their general colors and glow.
3. Open **Dual Icon Tools** from the garage to manage both kits.

## Dual Icon Tools

![Dual Icon Tools with the P1 and P2 previews and kit management controls](imgs/dualicontools.png)

- Click either preview to set the active player and the copy direction. When you close the panel, the garage shows that player's icon and opens its page if the icon is in the native selector.
- Under **Danger Zone**, use **Copy Entire P1 Kit to P2** or **Copy Entire P2 Kit to P1** to copy all nine icon modes, palettes, glow and effects from the active player. Copying from P1 to P2 clears P2 links so the copy can be edited independently. Use the copy section for individual categories.
- Use the circular button between the previews to swap the saved kits. Use **Undo** in the bottom-right corner to recover earlier kit states from the current garage visit.
- Use **Link Entire Kit** under **Danger Zone** to make P2 follow P1 across all nine modes and effects. Use **Shared Appearance** to link individual categories. Turning a link off restores P2's saved choice.

## Mod settings

Open the gear in the top-right corner of **Dual Icon Tools** to reach the mod settings.

- **Per-Gamemode Colors** enables individual palettes for each player and mode. It is off by default.
- **Swap Kits on P2 Exit** temporarily gives the remaining player P2's kit when P2 triggers a dual exit. Another exit triggered by P2 swaps the kits back. A normal restart restores the original assignment and the saved kits are kept.

## Per-gamemode colors

1. Enable **Per-Gamemode Colors** and open the color picker.
2. Use the **P1 / P2** switch in its upper-left corner. Click an icon preview to edit that mode's primary color, secondary color or glow. The white corners mark the active mode and the preview updates as you edit.
3. Right-click the vehicle preview to switch between Ship and Jetpack. On a touch screen, tap the selected vehicle again.
4. Choose **General** to preview and edit the general palette in the picker. Choose it again to return to the last mode. The garage and gameplay continue to use any saved per-mode colors. The picker starts on Cube and remembers your last selection between sessions.

Linked P2 channels use P1's palette for the same mode. Turning the setting off applies the general palette and keeps your saved per-mode choices.

## Compatibility

- **Icon Save 1.1.3** can store both kits and their per-mode palettes. Older presets keep existing per-mode choices. Presets with only P1 data leave P2 as it is.
- **Custom Wave Trail** controls the trail for each player with a fixed color or RGB override enabled. Without an override, the trail follows the player's kit and Geometry Dash's **Switch Wave Trail Color** option.
- **Icon Gradients 1.3.13** needs to recognize `nylunull.different_dual_icon` and read P2's effective kit.
- **More Icons 3.0.2** has an experimental adapter for custom P2 vehicle selections. It uses More Icons' public rendering API and keeps P2's references in Different Dual Icon.
- **Better Icon Randomizer 1.5.8** with **Icon Randomizer API 3.0.2** and **Icon Steal 1.2.0** have experimental support for applying recognized actions to both kits.

## Read-only appearance API

The Geode package includes [`DifferentDualIcon.hpp`](include/DifferentDualIcon.hpp). Declare `nylunull.different_dual_icon` as a Geode dependency and build against a package that includes this header. Use an optional dependency if the consumer can run on its own. The API uses Geode's event export for reads and a typed event for notifications. [Geode dependency guide](https://github.com/geode-sdk/docs/blob/main/mods/dependencies.md#optional-dependencies) - [Geode events guide](https://github.com/geode-sdk/docs/blob/main/tutorials/events.md)

```cpp
#include <Geode/loader/Log.hpp>
#include <nylunull.different_dual_icon/DifferentDualIcon.hpp>

namespace ddi = different_dual_icon::v3;

void updatePreview(ddi::State const& state) {
    auto const& kit = state.appearance.gameplayKitFor(ddi::Player::P1);

    if (auto palette = state.gameplayPaletteFor(ddi::Player::P1, ddi::Mode::Cube)) {
        geode::log::debug("P1 cube: {}, primary color: {}", kit.cube, palette->primary);
    }
}

// Store the returned handle for as long as the receiving object lives.
geode::ListenerHandle observeAppearance() {
    if (auto state = ddi::readState(); state.isOk()) {
        updatePreview(state.unwrap());
    }

    return ddi::StateChangedEvent{}.listen(updatePreview);
}
```

- A v3 snapshot contains both effective kits, garage selection, local gameplay assignments, dual state and the nine resolved palettes for each kit. Use `paletteFor` for a saved kit and `gameplayPaletteFor` for the kit currently assigned to a local player. Invalid players and modes return an empty palette.
- Read and subscribe on the game thread. A snapshot is published after the action finishes, including edits that only change a mode palette. Equal snapshots are suppressed. `readState()` returns a copy or a Geode error if the provider is unavailable or has yet to publish its first state. Copy snapshots received by a listener if you need them after the callback.
- The snapshot reports Different Dual Icon settings and assignments. Level effects and visual overrides from other mods are outside the API.
- Existing v1 appearance and v2 palette reads and events remain available. The v1 snapshot and the legacy `palette-v1` event continue to report general colors. Use v3 for new consumers that need appearance and palettes together. Future additions can reuse the same models and publisher. Any change to an existing payload layout or event signature needs a new version.

## Build from source

Install the Geode CLI, the Geode 6.1.0 SDK, CMake 3.21 or newer, and a C++23 toolchain. Set `GEODE_SDK` to the SDK directory and run the following from the repository root.

```sh
cmake -S . -B build -DGEODE_DONT_INSTALL_MODS=ON
cmake --build build --config RelWithDebInfo
```

The packaged mod is written to the build directory. The main GitHub Actions workflow builds Windows x64 and Android 32-bit and 64-bit. The manual Apple workflow builds macOS for Intel and Apple Silicon and builds iOS. See [CONTRIBUTING.md](CONTRIBUTING.md) to propose changes and [changelog](changelog.md) for release details.

## Source layout

- `src/core` defines icon kits, connects them to the original save data, and resolves temporary kit assignments during dual gameplay.
- `src/hooks` connects the game and its menus to the kit logic. `SDIHelper` applies kits to gameplay objects and manages their effects.
- `src/compatibility` contains the optional Icon Save and Custom Wave Trail integrations. `src/ui` contains Dual Icon Tools and shared notifications.

P1 still uses the game's own settings. P2 and dual presets retain the original save keys and formats within this mod's separate Geode save directory.

## Credits

The credits below are attributed to the original Separate Dual Icons mod. We recognize their work as the inspiration for creating and forking this independent port. If Weebifying would like Different Dual Icon removed from Geode, please contact us or open an issue in the [project repository](https://github.com/nylunull/different-dual-icon/issues).

- [Weebifying](https://github.com/Weebifying) for Separate Dual Icons, whose Geode implementation this independent fork continues and ports.
- [Alphalaneous](https://github.com/Alphalaneous) for the original Geometry Dash 2.1 mod that inspired Separate Dual Icons.
- [Erymanthus](https://github.com/RayDeeUx) for macOS testing.
- [Jasmine](https://www.hiimjasmine00.com/) for iOS support.
- [CatXus](https://redcatx.us.eu.org/) for Android testing.
