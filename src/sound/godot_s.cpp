/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_s.cpp Godot GDExtension sound driver implementation. */

#include "../stdafx.h"
#include "../mixer.h"
#include "../godot_bridge.h"
#include "godot_s.h"

#include <algorithm>
#include <array>

#include "../safeguards.h"

static FSoundDriver_Godot iFSoundDriver_Godot;

std::optional<std::string_view> SoundDriver_Godot::Start(const StringList &param)
{
	int hz = GetDriverParamInt(param, "hz", 44100);
	if (hz <= 0) hz = 44100;

	this->sample_rate = hz;
	MxInitialize(static_cast<uint>(hz));
	this->running.store(true, std::memory_order_release);

	return std::nullopt;
}

void SoundDriver_Godot::Stop()
{
	this->running.store(false, std::memory_order_release);
}

size_t SoundDriver_Godot::PullFrames(float *interleaved_lr, size_t max_frames)
{
	if (!this->running.load(std::memory_order_acquire) || interleaved_lr == nullptr || max_frames == 0) {
		return 0;
	}

	constexpr size_t CHUNK_FRAMES = 1024;
	std::array<int16_t, CHUNK_FRAMES * 2> pcm_buf{};
	size_t written = 0;

	while (written < max_frames) {
		size_t chunk = std::min(CHUNK_FRAMES, max_frames - written);
		std::fill_n(pcm_buf.data(), chunk * 2, int16_t{0});
		MxMixSamples(pcm_buf.data(), static_cast<uint>(chunk));

		constexpr float SCALE = 1.0f / 32768.0f;
		float *dst = interleaved_lr + written * 2;
		for (size_t i = 0; i < chunk * 2; ++i) {
			dst[i] = static_cast<float>(pcm_buf[i]) * SCALE;
		}
		written += chunk;
	}

	return written;
}

size_t GodotSoundPullAudioFrames(float *interleaved_lr, size_t max_frames)
{
	if (auto *sd = dynamic_cast<SoundDriver_Godot *>(SoundDriver::GetInstance()); sd != nullptr) {
		return sd->PullFrames(interleaved_lr, max_frames);
	}
	return 0;
}

int GodotSoundGetSampleRate()
{
	if (auto *sd = dynamic_cast<SoundDriver_Godot *>(SoundDriver::GetInstance()); sd != nullptr) {
		return sd->GetSampleRate();
	}
	return 44100;
}
