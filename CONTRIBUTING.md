# Contributing

Thanks for helping improve Different Dual Icon.

## Propose changes

1. Open an issue for a bug or substantial feature so its scope can be discussed.
2. Create a branch from `main` and make a focused change.
3. Open a pull request against `main`. Direct pushes are reserved for the repository owner.
4. Describe the user-visible change, the game and Geode versions involved, and any compatibility effects.
5. Wait for the repository owner's approval and all five platform builds to pass before the pull request is merged.

Keep the original authors credited, use the new mod ID for newly added Geode node IDs, and do not add generated builds or local test artifacts.

## Build locally

Install Geode CLI, the Geode 6.1.0 SDK, CMake 3.21 or newer, and a C++23 toolchain. Set `GEODE_SDK` to the SDK directory, then run:

```sh
cmake -S . -B build -DGEODE_DONT_INSTALL_MODS=ON
cmake --build build --config RelWithDebInfo
```
