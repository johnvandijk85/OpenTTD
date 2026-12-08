---
name: godot-3d-visual-verification
description: >-
  Workflow for testing and visually verifying the Godot 4 GDExtension 3D OpenTTD port.
  Use whenever modifying 3D terrain, tracks, roads, bridges, tunnels, buildings, industries,
  vehicles, shaders, camera, or picking, or when capturing and inspecting screenshots.
---

# Godot 3D Visual Verification

Verify 3D rendering inside an active loaded game (`GM_NORMAL`) rather than on the title screen (`GM_MENU`) so the centered main-menu dialog does not obscure the middle of the viewport.

## Always Boot Straight into a Savegame

When launching `res://scenes/main.tscn` in verification scripts (`verify_*.gd`):

1. Configure `OpenTTDGame.extra_args` **after** `packed.instantiate()` and **before** `root.add_child(main_node)` (before `_ready()` auto-starts OpenTTD):

```gdscript
main_node = packed.instantiate()
openttd = main_node.get_node("OpenTTDGame")
var save_path := OS.get_environment("OPENTTD_3D_SAVEGAME")
if save_path == "":
	var title_dat := ProjectSettings.globalize_path("res://data/baseset/opntitle.dat")
	save_path = "/tmp/openttd_verify_save.sav"
	if FileAccess.file_exists(title_dat) and not FileAccess.file_exists(save_path):
		DirAccess.copy_absolute(title_dat, save_path)
if FileAccess.file_exists(save_path):
	openttd.extra_args = PackedStringArray(["-g", save_path, "-m", "null"])
else:
	openttd.extra_args = PackedStringArray(["-m", "null"])
root.add_child(main_node)
```

- OpenTTD's `-g` CLI handler (`src/openttd.cpp`) validates file extensions through `FiosGetSavegameListCallback`, which requires `.sav`. Copying `res://data/baseset/opntitle.dat` to `/tmp/openttd_verify_save.sav` loads the rich title world (trains, switches, tunnels, rail/road bridges, city roads, stations, ships, and airports) directly into active gameplay (`GM_NORMAL`) without the title menu overlay.
- Override with `OPENTTD_3D_SAVEGAME=/path/to/save.sav` when inspecting a custom `.sav` file.
- For multi-climate checks (e.g., Temperate/Arctic/Tropic/Toyland industries), call `openttd.start_new_game(climate, seed)`.
- Always include `"-m", "null"` during automated verification runs so background MIDI playback does not start.

## Standard Build & Verification Sequence

1. **Build GDExtension & C++ tests**:
   ```bash
   .tools/cmake/CMake.app/Contents/bin/cmake --build build-godot --target openttd_godot openttd_test -j 10
   ```
2. **Run C++ unit tests**:
   ```bash
   .tools/cmake/CMake.app/Contents/bin/ctest --test-dir build-godot --exclude-regex '^regression_' --output-on-failure
   ```
3. **Run headless Godot regression scripts** (inside sandbox):
   ```bash
   HOME=/tmp/godot_home_test /Applications/Godot.app/Contents/MacOS/Godot --headless --path godot --script res://tests/verify_3d.gd
   HOME=/tmp/godot_home_test /Applications/Godot.app/Contents/MacOS/Godot --headless --path godot --script res://tests/verify_industries.gd
   HOME=/tmp/godot_home_test /Applications/Godot.app/Contents/MacOS/Godot --headless --path godot --script res://tests/verify_tracks_roads.gd
   HOME=/tmp/godot_home_test /Applications/Godot.app/Contents/MacOS/Godot --headless --path godot --script res://tests/verify_airports.gd
   ```
4. **Capture real Metal GPU screenshots** (`BypassSandbox: true`, checking output PNGs via `read_file`):
   ```bash
   OPENTTD_3D_SCREENSHOT_DIR=/tmp/openttd_3d_shots /Applications/Godot.app/Contents/MacOS/Godot --path godot --script res://tests/verify_3d.gd
   OPENTTD_3D_TRACK_SHOTS=/tmp/openttd_track_shots /Applications/Godot.app/Contents/MacOS/Godot --path godot --script res://tests/verify_tracks_roads.gd
   OPENTTD_3D_INDUSTRY_SHOTS=/tmp/openttd_industry_shots /Applications/Godot.app/Contents/MacOS/Godot --path godot --script res://tests/verify_industries.gd
   OPENTTD_3D_AIRPORT_SHOTS=/tmp/openttd_airport_shots /Applications/Godot.app/Contents/MacOS/Godot --path godot --script res://tests/verify_airports.gd
   ```
   > Note: Calling `subvp.get_texture().get_image().save_png(...)` captures the pure 3D `WorldViewport`; if inspecting the full composite UI (to confirm no menu covers the screen), also capture `get_viewport().get_texture().get_image()` when desired.

## Core 3D Port Invariants

- **Godot 4 front-face winding**: Triangles must be **clockwise** (`(c - a).cross(b - a)` = outward normal). Use `MeshData::add_tri_facing` / `add_quad_facing` / `add_tri_smooth`.
- **Shader normal space**: Custom spatial shaders writing `NORMAL` must output **view space** (`normalize((VIEW_MATRIX * vec4(world_n, 0.0)).xyz)`).
- **Slope conformance**: Place rails, roads, and props at `TerrainSurfaceHeight(td, u, v, true)` so geometry follows the chunk triangle diagonal split cleanly.
- **Header boundary**: Never include OpenTTD headers in `godot/src/`, and never include `<godot_cpp/...>` in `src/` (which uses `safeguards.h`).
