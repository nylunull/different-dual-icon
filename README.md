# Different Dual Icon

Give Player 2 its own icon kit in Geometry Dash. Each player can have different icons, colors, glow, trails, ship fire, and death effects.

![The Geometry Dash Icon Kit with separate previews for Player 1 and Player 2](image.png)

## Install

Different Dual Icon is an independent fork of [Separate Dual Icons](https://github.com/Weebifying/separate-dual-icons-geode), ported to Geometry Dash **2.2091** and Geode **6.1.0**. Search for **Different Dual Icon** in Geode's mod browser after it is published. To use a local build, place `nylunull.different_dual_icon.geode` in the game's `geode/mods` folder. The mod requires **Node IDs** (`geode.node-ids` 1.25.0 or newer). Restart the game after installation.

This fork uses its own Geode ID and save directory. Existing Player 2 kits and settings from Separate Dual Icons are not imported. Do not enable both mods at the same time because they affect the same gameplay and UI elements.

## Set up your icon kits

1. Open the Icon Kit and click the left preview for P1 or the right preview for P2.
2. Choose the icons and effects for that player. The P1 and P2 labels show each player's selections.
3. Use the color picker to set each player's colors and glow. Use the green swap button in the Icon Kit to exchange the two saved kits.

Under **Dual Mode** in the mod settings, turn on **Swap Kits on P2 Exit** to let the remaining player use P2's kit when P2 triggers a dual exit. Another exit triggered by P2 swaps the kits back. A normal restart restores the original assignment. This setting leaves both saved kits intact. The green swap button in the Icon Kit exchanges the saved kits.

## Mod settings

- **Icon Kits** includes **Copy P1 to P2**. Use **Full Kit** to copy all saved customization, or **Colors Only** to copy the palette and glow. Both actions ask before replacing saved P2 values.
- **Shared Appearance** lets you link P2 colors and glow to P1 independently. Disabling a link returns P2 to its saved values.

## Compatibility

- **Icon Save 1.1.3** can store and restore both kits in one preset. Presets without paired data still apply to P1.
- **Custom Wave Trail** controls the trail for each player with a fixed color or RGB override enabled. Without an override, the trail follows the player's kit and Geometry Dash's **Switch Wave Trail Color** option.

The compatibility checks for this port include **Globed 2.3.1**, **Mega Hack 9.3.0**, and **Icon Gradients 1.3.13**, including the combination with **More Icons**. Record the exact game, Geode and mod versions when reporting a conflict.

## Build from source

Install the Geode CLI, the Geode 6.1.0 SDK, CMake 3.21 or newer, and a C++23 toolchain. Set `GEODE_SDK` to the SDK directory and run the following from the repository root.

```sh
cmake -S . -B build -DGEODE_DONT_INSTALL_MODS=ON
cmake --build build --config RelWithDebInfo
```

The packaged mod is written to the build directory. GitHub Actions builds Windows x64, macOS (Intel and Apple Silicon), iOS, and Android (32-bit and 64-bit). See [CONTRIBUTING.md](CONTRIBUTING.md) to propose changes and [changelog](changelog.md) for release details.

## Source layout

- `src/core` defines icon kits, connects them to the original save data, and resolves temporary kit assignments during dual gameplay.
- `src/hooks` connects the game and its menus to the kit logic. `SDIHelper` applies kits to gameplay objects and manages their effects.
- `src/compatibility` contains the optional Icon Save and Custom Wave Trail integrations. `src/ui` shares player-facing notifications.

P1 still uses the game's own settings. P2 and dual presets retain the original save keys and formats within this mod's separate Geode save directory.

## Credits

The credits below are attributed to the original Separate Dual Icons mod. We recognize their work as the inspiration for creating and forking this independent port. If Weebifying would like Different Dual Icon removed from Geode, please contact us or open an issue in the [project repository](https://github.com/nylunull/different-dual-icon/issues).

- [Weebifying](https://github.com/Weebifying) for Separate Dual Icons, whose Geode implementation this independent fork continues and ports.
- [Alphalaneous](https://github.com/Alphalaneous) for the original Geometry Dash 2.1 mod that inspired Separate Dual Icons.
- [Erymanthus](https://github.com/RayDeeUx) for macOS testing.
- [Jasmine](https://www.hiimjasmine00.com/) for iOS support.
- [CatXus](https://redcatx.us.eu.org/) for Android testing.
