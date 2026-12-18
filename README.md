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
- Copy a full kit or just its icons, colors and glow, or effects. Each copy asks for confirmation before replacing the destination's saved values.
- Use the circular button between the previews to swap the saved kits. Use **Undo** in the bottom-right corner to recover earlier kit states from the current garage visit.
- Use **Shared Appearance** to link P2's icons, colors, glow or effects to P1. Turning a link off restores P2's own choice.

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

The Windows compatibility checks for this port covered **Globed 2.3.1**, **Mega Hack 9.3.0**, **Icon Save 1.1.3**, and **Custom Wave Trail**.

- **Icon Gradients 1.3.13** was verified with a local patch in its editor and in gameplay. The official version needs to recognize `nylunull.different_dual_icon` and read P2's effective kit.
- **More Icons 3.0.2** needs to recognize the fork when reading and writing the dual selection. Testing it alongside Icon Gradients reproduced cursor and rendering conflicts.
- The reviewed **Chroma Icons 4.7.0** build targets Geometry Dash 2.2081 and looks for the original mod ID. Integration requires a build for 2.2091 that recognizes the fork.

Record the exact game, Geode and mod versions when reporting a conflict.

## Read-only appearance API

The Geode package includes [`DifferentDualIcon.hpp`](include/DifferentDualIcon.hpp). Declare `nylunull.different_dual_icon` as a Geode dependency and build against a package that includes this header. An optional dependency lets the consumer load by itself. [Geode dependency guide](https://github.com/geode-sdk/docs/blob/main/mods/dependencies.md)

```cpp
#include <Geode/loader/Log.hpp>
#include <nylunull.different_dual_icon/DifferentDualIcon.hpp>

namespace ddi = different_dual_icon::v1;

// Store the returned handle for as long as the receiving object lives.
geode::ListenerHandle observeAppearance() {
    if (auto state = ddi::readAppearance()) {
        auto const& selectedKit = state->kitFor(state->garageSelection);
        geode::log::debug("Garage selection cube: {}", selectedKit.cube);
    }

    return ddi::appearanceChanged().listen([](ddi::Appearance const& state) {
        auto const& p1InGame = state.gameplayKitFor(ddi::Player::P1);
        geode::log::debug("P1 cube in game: {}", p1InGame.cube);
    });
}
```

- `p1` and `p2` expose the effective kits after palette and glow links are applied. Each kit contains the nine icon IDs, three palette indices, glow state, trail, ship fire, death effect, and the death explosion flag.
- `garageSelection` is the last player selected in the garage. Opening the garage selects P1. `p1Assignment` and `p2Assignment` map the local gameplay players to their kits, including an active swap after exiting dual. `dualActive` reports whether both local players are currently in dual mode.
- Read and subscribe on the game thread. Changes from garage actions, presets, linking settings, and dual transitions are published together after the action completes. Repeated snapshots are suppressed. Each successful read returns a copy of the latest published snapshot. An empty result means the API is unavailable or has yet to publish its first snapshot. Copy a snapshot received by the listener if you need it after the callback.
- The API reports kit settings and assignments. Level effects and visual overrides from other mods are outside the snapshot.

For a specific mode, call `different_dual_icon::v2::readPalette(Player, Mode)` on the game thread and use `palettesChanged()` to refresh a preview after editing settings, links or palettes. The player argument identifies the saved kit. Use the assignments from the v1 snapshot to choose the kit during gameplay. The returned glow color has already resolved automatic matching to the secondary color. The v1 snapshot and `palette-v1` retain their general-palette semantics.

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
