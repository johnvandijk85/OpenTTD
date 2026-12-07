/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_bridge.h Pure C++ bridge interface between OpenTTD drivers and Godot GDExtension node. */

#ifndef GODOT_BRIDGE_H
#define GODOT_BRIDGE_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct GodotScreenSize {
	uint32_t width = 1280;
	uint32_t height = 800;
};

/** Host callbacks invoked by VideoDriver_Godot on the Godot main thread. */
struct GodotVideoCallbacks {
	std::function<bool(int width, int height)> on_resize_window;
	std::function<bool(bool fullscreen)> on_toggle_fullscreen;
	std::function<void(bool vsync)> on_toggle_vsync;
	std::function<bool()> is_fullscreen;
	std::function<void(bool captured)> on_cursor_fix_changed;
	std::function<void(bool claimed)> on_cursor_claimed;
	std::function<void(bool focused)> on_edit_box_focus_changed;
	std::function<GodotScreenSize()> get_screen_size;
	std::function<std::vector<int>()> get_refresh_rates;
	std::function<float()> get_ui_scale;
};

enum class GodotMouseButton : uint8_t {
	Left,
	Right,
	Middle,
	X1,
	X2,
};

enum class GodotDirKey : uint8_t {
	None = 0,
	Left,
	Up,
	Right,
	Down,
};

/** Canonical key identifiers matching OpenTTD's WindowKeyCodes (excluding ASCII/Unicode). */
enum class GodotKeyId : uint16_t {
	None = 0,
	Esc = 1,
	Backspace = 2,
	Insert = 3,
	Delete = 4,
	PageUp = 5,
	PageDown = 6,
	End = 7,
	Home = 8,
	Left = 9,
	Up = 10,
	Right = 11,
	Down = 12,
	Return = 13,
	Tab = 14,
	Space = 32,
	F1 = 33,
	F2 = 34,
	F3 = 35,
	F4 = 36,
	F5 = 37,
	F6 = 38,
	F7 = 39,
	F8 = 40,
	F9 = 41,
	F10 = 42,
	F11 = 43,
	F12 = 44,
	Backquote = 45,
	Pause = 46,
	NumDiv = 138,
	NumMul = 139,
	NumMinus = 140,
	NumPlus = 141,
	NumEnter = 142,
	NumDecimal = 143,
	Slash = 144,
	Semicolon = 145,
	Equals = 146,
	LBracket = 147,
	Backslash = 148,
	RBracket = 149,
	Singlequote = 150,
	Comma = 151,
	Period = 152,
	Minus = 153,
};

struct GodotInputEvent {
	enum class Type : uint8_t {
		MouseMove,
		MouseButton,
		MouseWheel,
		PanGesture,
		MagnifyGesture,
		MouseEnterLeave,
		KeyEvent,
		Modifiers,
		Resize,
	};

	Type type = Type::MouseMove;

	/* MouseMove / MouseButton / Resize */
	bool has_pos = false;
	int x = 0;
	int y = 0;
	float rel_x = 0.0f;
	float rel_y = 0.0f;

	/* MouseButton */
	GodotMouseButton button = GodotMouseButton::Left;
	bool pressed = false;
	bool right_emulate_mod = false;

	/* MouseWheel / PanGesture / MagnifyGesture */
	int wheel_delta = 0;
	float pan_dx = 0.0f;
	float pan_dy = 0.0f;
	float magnify_factor = 0.0f;

	/* MouseEnterLeave */
	bool inside = true;

	/* KeyEvent / Modifiers */
	uint16_t key_id = 0; ///< Either GodotKeyId or ASCII (0-9, A-Z)
	uint32_t unicode = 0;
	bool shift = false;
	bool ctrl = false;
	bool alt = false;
	bool meta = false;
	bool is_tab = false;
	bool is_echo = false;
	GodotDirKey dir_key = GodotDirKey::None;
	std::string text_utf8;
};

/** Read-only snapshot of OpenTTD's framebuffer and palette for GPU upload. */
struct GodotFrameSnapshot {
	const uint8_t *color_ptr = nullptr;
	size_t color_size = 0;
	const uint8_t *anim_ptr = nullptr;
	size_t anim_size = 0;
	const uint8_t *palette_ptr = nullptr;
	int width = 0;
	int height = 0;
	int blitter_mode = 0; ///< 0 = 32bpp direct, 1 = 40bpp-anim, 2 = 8bpp indexed
	bool size_or_format_changed = false;
	bool color_dirty = false;
	bool anim_dirty = false;
	bool palette_dirty = false;
};

void GodotVideoSetCallbacks(GodotVideoCallbacks callbacks);
void GodotVideoPushInputEvent(GodotInputEvent event);
bool GodotVideoConsumeFrame(GodotFrameSnapshot &out);
void GodotVideoNotifySize(int width, int height);
void GodotVideoWithStateLock(std::function<void()> fn);
void GodotVideoMarkWholeScreenDirty();

size_t GodotSoundPullAudioFrames(float *interleaved_lr, size_t max_frames);
int GodotSoundGetSampleRate();

#endif /* GODOT_BRIDGE_H */
