# OpenTTD Godot 3D Port — Agent Guidelines

- **3D Visual Verification Skill**: Whenever changing 3D rendering, shaders, geometry, camera/picking, tracks, roads, bridges, industries, or vehicles — or capturing screenshots — read and follow `.agents/skills/godot-3d-visual-verification/SKILL.md`.
- **Inspect Inside a Savegame, Never on the Title Menu**: Always configure `OpenTTDGame.extra_args = PackedStringArray(["-g", save_path, "-m", "null"])` **before** `add_child(main_node)` (or call `openttd.start_new_game(...)`) in Godot verification/screenshot scripts so OpenTTD boots directly into `GM_NORMAL` without the title-screen menu obscuring the center of the screen, and audio stays muted in automated runs. Note `-g` requires a `.sav` extension (copy `res://data/baseset/opntitle.dat` to a `.sav` path if no custom `.sav` is specified).
- **Separation of Includes**: Keep Godot C++ (`<godot_cpp/...>`) strictly inside `godot/src/` and OpenTTD headers (`safeguards.h`) strictly inside `src/`, communicating only via pure C++ types in `src/godot_3d_bridge.h` / `src/godot_bridge.h`.
- **Standard Build & Test**:
  - Build: `.tools/cmake/CMake.app/Contents/bin/cmake --build build-godot --target openttd_godot openttd_test -j 10`
  - Unit tests: `.tools/cmake/CMake.app/Contents/bin/ctest --test-dir build-godot --exclude-regex '^regression_' --output-on-failure`
