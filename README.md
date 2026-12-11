# Hidden Blade

An assassin's hidden blade for Skyrim SE/AE: assassinations, counters, air and ledge kills, tools, Ezio's quests and a Brotherhood of recruits.

Source code of version 2.2.0-beta, the same files as in the release download.

- `DLL/` — C++ source of `SKSE/Plugins/HiddenBlade.dll` (CommonLibSSE-NG v9.0.0) with its CMake/vcpkg files; see `DLL/BUILDING.txt`.
- `Papyrus/` — the core scripts; `Papyrus/EzioQuests/` — the optional Ezio quests' scripts.

Art, animations, sounds and plugins are not in this repository; they come with the download on Nexus and are not covered by the GPL (see the README in the download).

## Building

Visual Studio 2022 (C++ desktop tools), Git and vcpkg; `VCPKG_ROOT` set. In `DLL/`:

```
git clone --branch v9.0.0 --recursive https://github.com/alandtse/CommonLibSSE-NG.git extern/CommonLibSSE-NG
cmake --preset release-msvc
cmake --build build/release --target HiddenBlade
```

## License

The DLL source is GPL-3.0-or-later (see `LICENSE`) with the Modding Exception and the GPL-3.0 Linking Exception of
CommonLibSSE-NG; third-party licenses are in `DLL/licenses/`. Copyright (C) 2026 stonicat.
