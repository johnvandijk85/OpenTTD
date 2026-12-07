/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_v.h Godot GDExtension video driver. */

#ifndef VIDEO_GODOT_H
#define VIDEO_GODOT_H

#include "video_driver.hpp"
#include "../godot_bridge.h"

#include <array>
#include <deque>
#include <mutex>
#include <vector>

/** Video driver that renders OpenTTD into CPU buffers consumed by Godot 4. */
class VideoDriver_Godot : public VideoDriver {
public:
	VideoDriver_Godot();
	~VideoDriver_Godot() override;

	std::optional<std::string_view> Start(const StringList &param) override;
	void Stop() override;

	void MakeDirty(int left, int top, int width, int height) override;
	void MainLoop() override;

	bool ChangeResolution(int w, int h) override;
	bool ToggleFullscreen(bool fullscreen) override;
	void ToggleVsync(bool vsync) override;
	bool AfterBlitterChange() override;

	bool HasEfficient8Bpp() const override { return true; }
	bool UseSystemCursor() override { return false; }
	void ClaimMousePointer() override;

	void EditBoxLostFocus() override;
	void EditBoxGainedFocus() override;
	std::vector<int> GetListOfMonitorRefreshRates() override;

	std::string_view GetName() const override { return "godot"; }

	/* Host-driven non-blocking loop controls. */
	void StartLoop();
	void TickOnce();
	void EndLoop();

	void QueueInputEvent(GodotInputEvent event);
	void NotifyHostSize(int w, int h);
	bool ConsumeFrame(GodotFrameSnapshot &out);
	void WithGameStateLock(std::function<void()> fn);
	uint8_t *GetAnimBuffer() const { return this->anim_buffer; }
	int GetAnimPitch() const { return this->anim_pitch; }
	int GetBlitterMode() const { return this->current_blitter_mode; }

protected:
	Dimension GetScreenSize() const override;
	void InputLoop() override;
	bool LockVideoBuffer() override;
	void UnlockVideoBuffer() override;
	void Paint() override;
	void CheckPaletteAnim() override;
	bool PollEvent() override;

private:
	bool AllocateBackingStore(int w, int h, bool force = false);
	void UpdatePaletteBuffer(bool force);
	void DispatchEvent(const GodotInputEvent &ev);
	void SyncCursorCaptureState();
	void UpdateVideoModes();

	std::vector<uint8_t> color_buffer;
	std::vector<uint8_t> anim_buffer_storage;
	std::array<uint8_t, 256 * 4> palette_rgba{};

	Palette local_palette{};
	Rect dirty_rect{};
	bool buffer_locked = false;
	bool loop_started = false;
	bool started = false;

	int current_width = 0;
	int current_height = 0;
	int current_blitter_mode = 0;

	bool size_or_format_changed = false;
	bool color_dirty = false;
	bool anim_dirty = false;
	bool palette_dirty = false;

	bool edit_box_focused = false;
	bool tab_is_down = false;
	bool mod_ctrl_down = false;
	bool mod_shift_down = false;
	bool emulated_right_down = false;
	bool cursor_claimed = false;
	bool last_cursor_fix = false;
	float current_magnification = 0.0f;

	std::mutex event_mutex;
	std::deque<GodotInputEvent> event_queue;
};

/** Factory for the Godot video driver. */
class FVideoDriver_Godot : public DriverFactoryBase {
public:
	FVideoDriver_Godot() : DriverFactoryBase(Driver::Type::Video, 15, "godot", "Godot GDExtension Video Driver") {}
	std::unique_ptr<Driver> CreateInstance() const override { return std::make_unique<VideoDriver_Godot>(); }

protected:
	bool UsesHardwareAcceleration() const override { return true; }
};

#endif /* VIDEO_GODOT_H */
