# Hidden Blade

An assassin's hidden blade for Skyrim SE/AE: assassinations, counters, air and ledge kills, tools, Ezio's quests, a Brotherhood
of recruits and their twelve recruit quests.

Source code of version 3.0.0, the same files the release was built from (the download itself no longer carries them).

- `DLL/` — C++ source of `SKSE/Plugins/HiddenBlade.dll` (CommonLibSSE-NG v9.0.0) with its CMake/vcpkg files; see `DLL/BUILDING.txt`.
- `EagleSense/` — C++ source of `SKSE/Plugins/HiddenBladeEagle.dll` (the Eagle Sense installer option); see `EagleSense/BUILDING.txt`.
- `Papyrus/` — the core scripts; `Papyrus/EzioQuests/`, `Papyrus/RecruitQuests/` (with the List of Nine Cities),
  `Papyrus/TrainingCellar/`, `Papyrus/MissivesContracts/` — the scripts of the installer options.

Art, animations, sounds, voice and plugins are not in this repository; they come with the download on Nexus and are not
covered by the GPL (see the README in the download).

## Building

Visual Studio 2022 (C++ desktop tools), Git and vcpkg; `VCPKG_ROOT` set. In `DLL/` (and the same in `EagleSense/`, target
`HiddenBladeEagle`):

```
git clone --branch v9.0.0 --recursive https://github.com/alandtse/CommonLibSSE-NG.git extern/CommonLibSSE-NG
cmake --preset release-msvc
cmake --build build/release --target HiddenBlade
```

## License

The DLL sources are GPL-3.0-or-later (see `LICENSE`) with the Modding Exception and the GPL-3.0 Linking Exception of
CommonLibSSE-NG; third-party licenses are in `DLL/licenses/` and `EagleSense/licenses/`. Copyright (C) 2026 stonicat.
