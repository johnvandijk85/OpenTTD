/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_v.cpp Godot GDExtension video driver implementation. */

#include "../stdafx.h"
#include "../openttd.h"
#include "../gfx_func.h"
#include "../blitter/factory.hpp"
#include "../core/geometry_func.hpp"
#include "../core/math_func.hpp"
#include "../framerate_type.h"
#include "../settings_type.h"
#include "../window_func.h"
#include "../string_func.h"
#include "../textbuf_type.h"
#include "godot_v.h"

#include <algorithm>

#include "../safeguards.h"

static constexpr uint8_t GODOT_RMBE_COMMAND = 0;
static constexpr uint8_t GODOT_RMBE_CONTROL = 1;

static FVideoDriver_Godot iFVideoDriver_Godot;
static GodotVideoCallbacks _godot_video_callbacks{};
static std::mutex _godot_callbacks_mutex;

static const Dimension _default_godot_resolutions[] = {
	{  640,  480 },
	{  800,  600 },
	{ 1024,  768 },
	{ 1152,  864 },
	{ 1280,  720 },
	{ 1280,  800 },
	{ 1280,  960 },
	{ 1280, 1024 },
	{ 1400, 1050 },
	{ 1600, 1200 },
	{ 1680, 1050 },
	{ 1920, 1080 },
	{ 1920, 1200 },
	{ 2560, 1440 },
};

static GodotVideoCallbacks GetCallbacksCopy()
{
	std::lock_guard<std::mutex> lock(_godot_callbacks_mutex);
	return _godot_video_callbacks;
}

void GodotVideoSetCallbacks(GodotVideoCallbacks callbacks)
{
	std::lock_guard<std::mutex> lock(_godot_callbacks_mutex);
	_godot_video_callbacks = std::move(callbacks);
}

void GodotVideoPushInputEvent(GodotInputEvent event)
{
	if (auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance()); vd != nullptr) {
		vd->QueueInputEvent(std::move(event));
	}
}

bool GodotVideoConsumeFrame(GodotFrameSnapshot &out)
{
	if (auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance()); vd != nullptr) {
		return vd->ConsumeFrame(out);
	}
	return false;
}

void GodotVideoNotifySize(int width, int height)
{
	if (auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance()); vd != nullptr) {
		vd->NotifyHostSize(width, height);
	}
}

void GodotVideoWithStateLock(std::function<void()> fn)
{
	if (auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance()); vd != nullptr) {
		vd->WithGameStateLock(std::move(fn));
	} else if (fn) {
		fn();
	}
}

void GodotVideoMarkWholeScreenDirty()
{
	MarkWholeScreenDirty();
}

VideoDriver_Godot::VideoDriver_Godot() : VideoDriver(true, true)
{
}

VideoDriver_Godot::~VideoDriver_Godot()
{
	this->Stop();
}

std::optional<std::string_view> VideoDriver_Godot::Start(const StringList &param)
{
	if (BlitterFactory::GetCurrentBlitter()->GetScreenDepth() == 0) {
		return "Only real blitters supported";
	}

	this->UpdateAutoResolution();
	this->UpdateVideoModes();

	if (!this->AllocateBackingStore(_cur_resolution.width, _cur_resolution.height, true)) {
		return "Failed to allocate Godot backing store";
	}

	this->is_game_threaded = !GetDriverParamBool(param, "no_threads") && !GetDriverParamBool(param, "no_thread");
	this->started = true;
	this->last_cursor_fix = _cursor.fix_at;

	return std::nullopt;
}

void VideoDriver_Godot::Stop()
{
	if (!this->started) return;

	this->EndLoop();
	this->started = false;
	this->cursor_claimed = false;
	_screen.dst_ptr = nullptr;
	this->anim_buffer = nullptr;
	this->anim_pitch = 0;
}

void VideoDriver_Godot::ClaimMousePointer()
{
	this->cursor_claimed = true;
	_cursor.in_window = true;
	auto cb = GetCallbacksCopy();
	if (cb.on_cursor_claimed) {
		cb.on_cursor_claimed(true);
	}
}

void VideoDriver_Godot::StartLoop()
{
	if (this->loop_started) return;

	auto now = std::chrono::steady_clock::now();
	this->next_game_tick = now;
	this->next_draw_tick = now;
	this->StartGameThread();
	this->loop_started = true;
}

void VideoDriver_Godot::TickOnce()
{
	if (!this->started) return;
	this->Tick();
}

void VideoDriver_Godot::EndLoop()
{
	if (!this->loop_started) return;

	this->StopGameThread();
	this->loop_started = false;
}

void VideoDriver_Godot::MainLoop()
{
	this->StartLoop();

	while (!_exit_game) {
		this->Tick();
		this->SleepTillNextTick();
	}

	this->EndLoop();
}

void VideoDriver_Godot::MakeDirty(int left, int top, int width, int height)
{
	Rect r = {left, top, left + width, top + height};
	this->dirty_rect = BoundingRect(this->dirty_rect, r);
}

Dimension VideoDriver_Godot::GetScreenSize() const
{
	auto cb = GetCallbacksCopy();
	if (cb.get_screen_size) {
		GodotScreenSize s = cb.get_screen_size();
		if (s.width > 0 && s.height > 0) {
			return {s.width, s.height};
		}
	}
	return VideoDriver::GetScreenSize();
}

std::vector<int> VideoDriver_Godot::GetListOfMonitorRefreshRates()
{
	auto cb = GetCallbacksCopy();
	if (cb.get_refresh_rates) {
		return cb.get_refresh_rates();
	}
	return {};
}

bool VideoDriver_Godot::ChangeResolution(int w, int h)
{
	auto cb = GetCallbacksCopy();
	if (cb.on_resize_window) {
		cb.on_resize_window(w, h);
	}
	return this->AllocateBackingStore(w, h, false);
}

bool VideoDriver_Godot::ToggleFullscreen(bool fullscreen)
{
	auto cb = GetCallbacksCopy();
	if (!cb.on_toggle_fullscreen) return false;

	bool result = cb.on_toggle_fullscreen(fullscreen);
	_fullscreen = cb.is_fullscreen ? cb.is_fullscreen() : fullscreen;
	this->UpdateVideoModes();
	InvalidateWindowClassesData(WindowClass::GameOptions, 3);
	return result;
}

void VideoDriver_Godot::ToggleVsync(bool vsync)
{
	auto cb = GetCallbacksCopy();
	if (cb.on_toggle_vsync) {
		cb.on_toggle_vsync(vsync);
	}
}

bool VideoDriver_Godot::AfterBlitterChange()
{
	return this->AllocateBackingStore(this->current_width > 0 ? this->current_width : _cur_resolution.width,
			this->current_height > 0 ? this->current_height : _cur_resolution.height, true);
}

void VideoDriver_Godot::EditBoxGainedFocus()
{
	this->edit_box_focused = true;
	auto cb = GetCallbacksCopy();
	if (cb.on_edit_box_focus_changed) {
		cb.on_edit_box_focus_changed(true);
	}
}

void VideoDriver_Godot::EditBoxLostFocus()
{
	this->edit_box_focused = false;
	auto cb = GetCallbacksCopy();
	if (cb.on_edit_box_focus_changed) {
		cb.on_edit_box_focus_changed(false);
	}
	HandleTextInput({}, true);
}

bool VideoDriver_Godot::LockVideoBuffer()
{
	if (this->buffer_locked) return false;
	this->buffer_locked = true;
	_screen.dst_ptr = this->color_buffer.empty() ? nullptr : this->color_buffer.data();
	return true;
}

void VideoDriver_Godot::UnlockVideoBuffer()
{
	this->buffer_locked = false;
}

void VideoDriver_Godot::UpdatePaletteBuffer(bool force)
{
	if (!force && this->local_palette.count_dirty == 0) return;

	int start = force ? 0 : this->local_palette.first_dirty;
	int count = force ? 256 : this->local_palette.count_dirty;

	for (int i = 0; i < count; i++) {
		int idx = (start + i) & 0xFF;
		const Colour &c = this->local_palette.palette[idx];
		this->palette_rgba[idx * 4 + 0] = c.r;
		this->palette_rgba[idx * 4 + 1] = c.g;
		this->palette_rgba[idx * 4 + 2] = c.b;
		this->palette_rgba[idx * 4 + 3] = 0xFF;
	}
	this->palette_dirty = true;
}

void VideoDriver_Godot::CheckPaletteAnim()
{
	if (!CopyPalette(this->local_palette, false)) return;

	Blitter *blitter = BlitterFactory::GetCurrentBlitter();
	if (blitter->UsePaletteAnimation() == Blitter::PaletteAnimation::Blitter) {
		blitter->PaletteAnimate(this->local_palette);
		this->local_palette.count_dirty = 0;
	} else {
		this->UpdatePaletteBuffer(false);
		this->local_palette.count_dirty = 0;
	}
}

void VideoDriver_Godot::Paint()
{
	PerformanceMeasurer framerate(PerformanceElement::Video);

	if (this->local_palette.count_dirty != 0) {
		this->CheckPaletteAnim();
	}

	if (!IsEmptyRect(this->dirty_rect)) {
		this->color_dirty = true;
		if (this->current_blitter_mode == 1) {
			this->anim_dirty = true;
		}
		this->dirty_rect = {};
	}
}

bool VideoDriver_Godot::AllocateBackingStore(int w, int h, bool force)
{
	w = Clamp(w, 64, UINT16_MAX / 2);
	h = Clamp(h, 64, UINT16_MAX / 2);

	Blitter *blitter = BlitterFactory::GetCurrentBlitter();
	int bpp = blitter->GetScreenDepth();
	if (bpp == 0) return false;

	bool needs_anim = blitter->NeedsAnimationBuffer();
	int new_mode = (bpp == 8) ? 2 : (needs_anim ? 1 : 0);

	if (!force && w == this->current_width && h == this->current_height && new_mode == this->current_blitter_mode) {
		return false;
	}

	if (_screen.dst_ptr != nullptr && _cursor.visible) {
		UndrawMouseCursor();
	}

	size_t pixel_count = static_cast<size_t>(w) * static_cast<size_t>(h);
	size_t bytes_per_pixel = static_cast<size_t>(bpp / 8);

	this->color_buffer.assign(pixel_count * bytes_per_pixel, 0);
	if (bpp == 32) {
		uint32_t opaque_black = Colour(0, 0, 0).data;
		std::fill_n(reinterpret_cast<uint32_t *>(this->color_buffer.data()), pixel_count, opaque_black);
	}

	if (needs_anim) {
		this->anim_buffer_storage.assign(pixel_count, 0);
		this->anim_buffer = this->anim_buffer_storage.data();
		this->anim_pitch = w;
	} else {
		this->anim_buffer_storage.clear();
		this->anim_buffer = nullptr;
		this->anim_pitch = 0;
	}

	this->current_width = w;
	this->current_height = h;
	this->current_blitter_mode = new_mode;

	_screen.width = w;
	_screen.height = h;
	_screen.pitch = w;
	_screen.dst_ptr = this->color_buffer.data();

	_cur_resolution.width = w;
	_cur_resolution.height = h;

	this->dirty_rect = {};
	this->size_or_format_changed = true;
	this->color_dirty = true;
	this->anim_dirty = needs_anim;

	CopyPalette(this->local_palette, true);
	this->UpdatePaletteBuffer(true);
	this->local_palette.count_dirty = 0;

	blitter->PostResize();
	::GameSizeChanged();
	MarkWholeScreenDirty();

	return true;
}

void VideoDriver_Godot::UpdateVideoModes()
{
	_resolutions.clear();

	auto cb = GetCallbacksCopy();
	bool fullscreen = cb.is_fullscreen ? cb.is_fullscreen() : _fullscreen;
	Dimension max_size = this->GetScreenSize();

	if (fullscreen) {
		_resolutions.push_back(max_size);
		return;
	}

	for (const auto &d : _default_godot_resolutions) {
		if (d.width < max_size.width && d.height < max_size.height) {
			_resolutions.push_back(d);
		}
	}
	_resolutions.push_back(max_size);
}

void VideoDriver_Godot::QueueInputEvent(GodotInputEvent event)
{
	std::lock_guard<std::mutex> lock(this->event_mutex);
	this->event_queue.push_back(std::move(event));
}

void VideoDriver_Godot::NotifyHostSize(int w, int h)
{
	GodotInputEvent ev{};
	ev.type = GodotInputEvent::Type::Resize;
	ev.x = w;
	ev.y = h;
	this->QueueInputEvent(std::move(ev));
}

bool VideoDriver_Godot::PollEvent()
{
	GodotInputEvent ev;
	{
		std::lock_guard<std::mutex> lock(this->event_mutex);
		if (this->event_queue.empty()) return false;
		ev = std::move(this->event_queue.front());
		this->event_queue.pop_front();
	}

	this->DispatchEvent(ev);
	return true;
}

void VideoDriver_Godot::SyncCursorCaptureState()
{
	if (this->last_cursor_fix != _cursor.fix_at) {
		this->last_cursor_fix = _cursor.fix_at;
		auto cb = GetCallbacksCopy();
		if (cb.on_cursor_fix_changed) {
			cb.on_cursor_fix_changed(this->last_cursor_fix);
		}
	}
}

void VideoDriver_Godot::InputLoop()
{
	bool old_ctrl_pressed = IsCtrlPressed();

	_input_pressed.Set(ControlInput::Ctrl, this->mod_ctrl_down);
	_input_pressed.Set(ControlInput::Shift, this->mod_shift_down);
	this->fast_forward_key_pressed = this->tab_is_down;

	if (old_ctrl_pressed != IsCtrlPressed()) HandleCtrlChanged();
}

void VideoDriver_Godot::DispatchEvent(const GodotInputEvent &ev)
{
	switch (ev.type) {
		case GodotInputEvent::Type::MouseMove: {
			_cursor.in_window = true;
			if (_cursor.fix_at) {
				_cursor.UpdateCursorPositionRelative(static_cast<int>(ev.rel_x), static_cast<int>(ev.rel_y));
			} else {
				_cursor.UpdateCursorPosition(ev.x, ev.y);
			}
			HandleMouseEvents();
			this->SyncCursorCaptureState();
			break;
		}

		case GodotInputEvent::Type::MouseButton: {
			_cursor.in_window = true;
			if (!_cursor.fix_at && ev.has_pos) {
				_cursor.UpdateCursorPosition(ev.x, ev.y);
			}
			uint8_t rmbe = _settings_client.gui.right_mouse_btn_emulation;
			this->mod_ctrl_down = (rmbe != GODOT_RMBE_CONTROL) ? ev.ctrl : ev.meta;
			this->mod_shift_down = ev.shift;

			bool emulate_right = (rmbe == GODOT_RMBE_COMMAND && ev.meta) || (rmbe == GODOT_RMBE_CONTROL && ev.ctrl);
			if (ev.pressed) {
				if (ev.button == GodotMouseButton::Left && emulate_right) {
					this->emulated_right_down = true;
					_input_pressed.Set(ControlInput::Right);
					_input_clicked.Set(ControlInput::Right);
				} else {
					switch (ev.button) {
						case GodotMouseButton::Left:
							_input_pressed.Set(ControlInput::Left);
							break;
						case GodotMouseButton::Right:
							_input_pressed.Set(ControlInput::Right);
							_input_clicked.Set(ControlInput::Right);
							break;
						case GodotMouseButton::Middle:
							_input_pressed.Set(ControlInput::Middle);
							_input_clicked.Set(ControlInput::Middle);
							break;
						case GodotMouseButton::X1:
							_input_pressed.Set(ControlInput::X1);
							_input_clicked.Set(ControlInput::X1);
							break;
						case GodotMouseButton::X2:
							_input_pressed.Set(ControlInput::X2);
							_input_clicked.Set(ControlInput::X2);
							break;
					}
				}
			} else {
				if (ev.button == GodotMouseButton::Left && this->emulated_right_down) {
					this->emulated_right_down = false;
					_input_pressed.Reset(ControlInput::Right);
				} else {
					switch (ev.button) {
						case GodotMouseButton::Left:
							_input_pressed.Reset(ControlInput::Left);
							_input_clicked.Reset(ControlInput::Left);
							break;
						case GodotMouseButton::Right:
							_input_pressed.Reset(ControlInput::Right);
							break;
						case GodotMouseButton::Middle:
							_input_pressed.Reset(ControlInput::Middle);
							break;
						case GodotMouseButton::X1:
							_input_pressed.Reset(ControlInput::X1);
							break;
						case GodotMouseButton::X2:
							_input_pressed.Reset(ControlInput::X2);
							break;
					}
				}
			}
			HandleMouseEvents();
			this->SyncCursorCaptureState();
			break;
		}

		case GodotInputEvent::Type::MouseWheel: {
			_cursor.wheel += ev.wheel_delta;
			HandleMouseEvents();
			break;
		}

		case GodotInputEvent::Type::PanGesture: {
			_cursor.h_wheel += ev.pan_dx * _settings_client.gui.scrollwheel_multiplier;
			_cursor.v_wheel += ev.pan_dy * _settings_client.gui.scrollwheel_multiplier;
			_cursor.wheel_moved = true;
			break;
		}

		case GodotInputEvent::Type::MagnifyGesture: {
			this->current_magnification += (ev.magnify_factor - 1.0f) * 5.0f;
			while (this->current_magnification >= 1.0f) {
				this->current_magnification -= 1.0f;
				_cursor.wheel--;
				HandleMouseEvents();
			}
			while (this->current_magnification <= -1.0f) {
				this->current_magnification += 1.0f;
				_cursor.wheel++;
				HandleMouseEvents();
			}
			break;
		}

		case GodotInputEvent::Type::MouseEnterLeave: {
			if (ev.inside) {
				_cursor.in_window = true;
			} else {
				UndrawMouseCursor();
				_cursor.in_window = false;
			}
			break;
		}

		case GodotInputEvent::Type::Modifiers: {
			this->mod_ctrl_down = (_settings_client.gui.right_mouse_btn_emulation != GODOT_RMBE_CONTROL) ? ev.ctrl : ev.meta;
			this->mod_shift_down = ev.shift;
			break;
		}

		case GodotInputEvent::Type::KeyEvent: {
			this->mod_ctrl_down = (_settings_client.gui.right_mouse_btn_emulation != GODOT_RMBE_CONTROL) ? ev.ctrl : ev.meta;
			this->mod_shift_down = ev.shift;

			switch (ev.dir_key) {
				case GodotDirKey::Left:  _dirkeys.Set(DirectionKey::Left, ev.pressed); break;
				case GodotDirKey::Up:    _dirkeys.Set(DirectionKey::Up, ev.pressed); break;
				case GodotDirKey::Right: _dirkeys.Set(DirectionKey::Right, ev.pressed); break;
				case GodotDirKey::Down:  _dirkeys.Set(DirectionKey::Down, ev.pressed); break;
				case GodotDirKey::None:  break;
			}

			if (ev.is_tab) {
				this->tab_is_down = ev.pressed && !ev.alt;
				if (ev.pressed && EditBoxInGlobalFocus()) {
					HandleKeypress(WKC_TAB, ev.unicode);
				}
				break;
			}

			if (!ev.pressed) break;

			/* Cmd+F / Cmd+Return toggles fullscreen on macOS */
			if (ev.meta && !ev.is_echo && (ev.key_id == 'F' || ev.key_id == to_underlying(GodotKeyId::Return))) {
				this->ToggleFullscreen(!_fullscreen);
				break;
			}

			uint32_t wkc = ev.key_id;
			if (ev.shift) wkc |= WKC_SHIFT;
			if (ev.ctrl)  wkc |= (_settings_client.gui.right_mouse_btn_emulation != GODOT_RMBE_CONTROL ? WKC_CTRL : WKC_META);
			if (ev.alt)   wkc |= WKC_ALT;
			if (ev.meta)  wkc |= (_settings_client.gui.right_mouse_btn_emulation != GODOT_RMBE_CONTROL ? WKC_META : WKC_CTRL);

			/* Cmd+V / Cmd+U in edit boxes on macOS */
			if (EditBoxInGlobalFocus() && (ev.meta || ev.ctrl)) {
				if (ev.key_id == 'V') {
					HandleKeypress(WKC_CTRL | 'V', ev.unicode);
					break;
				}
				if (ev.key_id == 'U') {
					HandleKeypress(WKC_CTRL | 'U', ev.unicode);
					break;
				}
			}

			uint16_t base_key = static_cast<uint16_t>(wkc & ~WKC_SPECIAL_KEYS);
			bool in_edit = EditBoxInGlobalFocus();

			if (in_edit) {
				bool is_control_or_nav =
					base_key == WKC_ESC ||
					base_key == WKC_BACKSPACE ||
					base_key == WKC_INSERT ||
					base_key == WKC_DELETE ||
					base_key == WKC_PAGEUP ||
					base_key == WKC_PAGEDOWN ||
					base_key == WKC_END ||
					base_key == WKC_HOME ||
					base_key == WKC_LEFT ||
					base_key == WKC_UP ||
					base_key == WKC_RIGHT ||
					base_key == WKC_DOWN ||
					base_key == WKC_RETURN ||
					base_key == WKC_NUM_ENTER ||
					(base_key >= WKC_F1 && base_key <= WKC_PAUSE) ||
					(wkc & (WKC_CTRL | WKC_ALT | WKC_META)) != 0 ||
					(base_key == WKC_BACKQUOTE && FocusedWindowIsConsole());

				if (is_control_or_nav) {
					HandleKeypress(wkc, ev.unicode);
				} else if (!ev.text_utf8.empty()) {
					HandleTextInput(ev.text_utf8);
				} else if (ev.unicode >= 32) {
					HandleKeypress(wkc, ev.unicode);
				}
			} else {
				HandleKeypress(wkc, ev.unicode);
			}
			break;
		}

		case GodotInputEvent::Type::Resize: {
			this->AllocateBackingStore(ev.x, ev.y, false);
			break;
		}
	}
}

bool VideoDriver_Godot::ConsumeFrame(GodotFrameSnapshot &out)
{
	if (!this->started || this->color_buffer.empty()) return false;

	out.color_ptr = this->color_buffer.data();
	out.color_size = this->color_buffer.size();
	out.anim_ptr = this->anim_buffer_storage.empty() ? nullptr : this->anim_buffer_storage.data();
	out.anim_size = this->anim_buffer_storage.size();
	out.palette_ptr = this->palette_rgba.data();
	out.width = this->current_width;
	out.height = this->current_height;
	out.blitter_mode = this->current_blitter_mode;
	out.size_or_format_changed = this->size_or_format_changed;
	out.color_dirty = this->color_dirty;
	out.anim_dirty = this->anim_dirty;
	out.palette_dirty = this->palette_dirty;

	this->size_or_format_changed = false;
	this->color_dirty = false;
	this->anim_dirty = false;
	this->palette_dirty = false;

	return out.size_or_format_changed || out.color_dirty || out.anim_dirty || out.palette_dirty;
}

void VideoDriver_Godot::WithGameStateLock(std::function<void()> fn)
{
	if (!fn) return;
	if (!this->started) {
		fn();
		return;
	}
	std::lock_guard<std::mutex> lock_wait(this->game_thread_wait_mutex);
	std::lock_guard<std::mutex> lock_state(this->game_state_mutex);
	fn();
}
