/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_s.h Godot GDExtension sound driver. */

#ifndef SOUND_GODOT_H
#define SOUND_GODOT_H

#include "sound_driver.hpp"

#include <atomic>

/** Sound driver that pulls mixed PCM samples from OpenTTD into Godot's AudioServer. */
class SoundDriver_Godot : public SoundDriver {
public:
	std::optional<std::string_view> Start(const StringList &param) override;
	void Stop() override;
	std::string_view GetName() const override { return "godot"; }

	size_t PullFrames(float *interleaved_lr, size_t max_frames);
	int GetSampleRate() const { return this->sample_rate; }

private:
	std::atomic<bool> running{false};
	int sample_rate = 44100;
};

/** Factory for the Godot sound driver. */
class FSoundDriver_Godot : public DriverFactoryBase {
public:
	FSoundDriver_Godot() : DriverFactoryBase(Driver::Type::Sound, 15, "godot", "Godot GDExtension Sound Driver (param hz)") {}
	std::unique_ptr<Driver> CreateInstance() const override { return std::make_unique<SoundDriver_Godot>(); }
};

#endif /* SOUND_GODOT_H */
