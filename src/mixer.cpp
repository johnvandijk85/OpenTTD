/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file mixer.cpp Mixing of sound samples. */

#include "stdafx.h"
#include <algorithm>
#include <array>
#include <mutex>
#include <atomic>
#include "core/math_func.hpp"
#include "framerate_type.h"
#include "mixer.h"

#include "safeguards.h"

struct MixerChannel {
	/** Pointer to allocated buffer memory. */
	std::shared_ptr<std::vector<std::byte>> memory;

	/** Current position in memory. */
	uint32_t pos;
	uint32_t frac_pos;
	uint32_t frac_speed;
	uint32_t samples_left;

	/** @{
	 * Mixing volume. */
	int volume_left;
	int volume_right;
	/** @} */

	/** Optional sound identifier tag for per-sound voice capping. */
	std::atomic<uint32_t> tag;

	bool is16bit;
};

using MixerChannelMask = uint32_t; ///< Type representing a bitmask of mixer channels.
static constexpr uint8_t MAX_MIXER_CHANNELS = 32;

static std::atomic<MixerChannelMask> _active_channels;
static std::atomic<MixerChannelMask> _stop_channels;
static MixerChannel _channels[MAX_MIXER_CHANNELS];
static uint32_t _play_rate = 11025;
static uint32_t _max_size = UINT_MAX;
static MxStreamCallback _music_stream = nullptr;
static std::mutex _music_stream_mutex;
static std::atomic<uint8_t> _effect_vol;

/**
 * The theoretical maximum volume for a single sound sample. Multiple sound
 * samples should not exceed this limit as it will sound too loud. It also
 * stops overflowing when too many sounds are played at the same time, which
 * causes an even worse sound quality.
 */
static const int MAX_VOLUME = 32767;

/**
 * Perform the rate conversion between the input and output.
 * @param b the buffer to read the data from
 * @param frac_pos the position from the begin of the buffer till the next element
 * @tparam T the size of the buffer (8 or 16 bits)
 * @return the converted value.
 */
template <typename T>
static int RateConversion(T *b, int frac_pos)
{
	return ((b[0] * ((1 << 16) - frac_pos)) + (b[1] * frac_pos)) >> 16;
}

static inline int16_t SoftLimitSample(int32_t sample)
{
	/* Bit-transparent below -2.5 dBFS (24576), then C1-continuous rational soft-knee
	 * compression asymptotically approaching ±MAX_VOLUME so overlapping sounds never
	 * hard-clip or crackle mid-mix. */
	static constexpr float KNEE = 24576.0f;
	static constexpr float HEADROOM = static_cast<float>(MAX_VOLUME) - KNEE;

	if (sample >= -24576 && sample <= 24576) {
		return static_cast<int16_t>(sample);
	}
	float sign = (sample < 0) ? -1.0f : 1.0f;
	float excess = static_cast<float>(sample < 0 ? -sample : sample) - KNEE;
	float limited = KNEE + (HEADROOM * excess) / (HEADROOM + excess);
	return static_cast<int16_t>(Clamp<int>(static_cast<int>(sign * limited), -MAX_VOLUME, MAX_VOLUME));
}

template <typename T>
static void mix_accum(MixerChannel *sc, int32_t *accum, uint samples, uint8_t effect_vol)
{
	/* Shift required to get sample value into range for the data type. */
	const uint SHIFT = sizeof(T) * CHAR_BIT;

	if (samples > sc->samples_left) samples = sc->samples_left;
	if (samples == 0 || sc->memory == nullptr) return;
	sc->samples_left -= samples;

	const T *b = reinterpret_cast<const T *>(sc->memory->data()) + sc->pos;
	uint32_t frac_pos = sc->frac_pos;
	uint32_t frac_speed = sc->frac_speed;
	int volume_left = sc->volume_left * effect_vol / 255;
	int volume_right = sc->volume_right * effect_vol / 255;

	if (frac_speed == 0x10000) {
		/* Special case when frac_speed is 0x10000 */
		do {
			accum[0] += (*b * volume_left)  >> SHIFT;
			accum[1] += (*b * volume_right) >> SHIFT;
			b++;
			accum += 2;
		} while (--samples > 0);
	} else {
		do {
			int data = RateConversion(b, frac_pos);
			accum[0] += (data * volume_left)  >> SHIFT;
			accum[1] += (data * volume_right) >> SHIFT;
			accum += 2;
			frac_pos += frac_speed;
			b += frac_pos >> 16;
			frac_pos &= 0xffff;
		} while (--samples > 0);
	}

	sc->frac_pos = frac_pos;
	sc->pos = static_cast<uint32_t>(b - reinterpret_cast<const T *>(sc->memory->data()));
}

static void MxCloseChannel(uint8_t channel_index)
{
	_active_channels.fetch_and(~(MixerChannelMask{1} << channel_index), std::memory_order_release);
}

/**
 * Close all mixer channels.
 * This signals to the mixer that each channel should be closed even if it has not played all remaining samples.
 * This is safe (and designed) to be called from the main thread.
 */
void MxCloseAllChannels()
{
	_stop_channels.fetch_or(~MixerChannelMask{0}, std::memory_order_release);
}

void MxMixSamples(void *buffer, uint samples)
{
	if (buffer == nullptr || samples == 0) return;

	PerformanceMeasurer framerate(PerformanceElement::Sound);
	static uint last_samples = 0;
	if (samples != last_samples) {
		framerate.SetExpectedRate((double)_play_rate / samples);
		last_samples = samples;
	}

	/* Check if any channels should be stopped. */
	MixerChannelMask stop = _stop_channels.exchange(0, std::memory_order_acq_rel);
	for (uint8_t idx : SetBitIterator(stop)) {
		MxCloseChannel(idx);
	}

	/* Apply simple x^3 scaling to master effect volume. This increases the
	 * perceived difference in loudness to better match expectations. effect_vol
	 * is expected to be in the range 0-127 hence the division by 127 * 127 to
	 * get back into range. */
	uint8_t effect_vol_setting = _effect_vol.load(std::memory_order_relaxed);
	uint8_t effect_vol = (effect_vol_setting *
	                    effect_vol_setting *
	                    effect_vol_setting) / (127 * 127);

	constexpr uint ACCUM_CHUNK_FRAMES = 1024;
	std::array<int32_t, ACCUM_CHUNK_FRAMES * 2> accum{};
	int16_t *out = static_cast<int16_t *>(buffer);
	uint remaining = samples;

	while (remaining > 0) {
		uint chunk = std::min(remaining, ACCUM_CHUNK_FRAMES);
		size_t chunk_samples = static_cast<size_t>(chunk) * 2;

		/* Render music into output chunk first (0-initialized), then promote to 32-bit
		 * accumulator so music + all SFX channels sum cleanly without mid-mix clipping. */
		std::fill_n(out, chunk_samples, int16_t{0});
		{
			std::lock_guard<std::mutex> lock{ _music_stream_mutex };
			if (_music_stream) _music_stream(out, chunk);
		}
		for (size_t i = 0; i < chunk_samples; i++) {
			accum[i] = out[i];
		}

		MixerChannelMask active = _active_channels.load(std::memory_order_acquire);
		for (uint8_t idx : SetBitIterator(active)) {
			MixerChannel *mc = &_channels[idx];
			if (mc->is16bit) {
				mix_accum<int16_t>(mc, accum.data(), chunk, effect_vol);
			} else {
				mix_accum<int8_t>(mc, accum.data(), chunk, effect_vol);
			}
			if (mc->samples_left == 0) MxCloseChannel(idx);
		}

		for (size_t i = 0; i < chunk_samples; i++) {
			out[i] = SoftLimitSample(accum[i]);
		}

		out += chunk_samples;
		remaining -= chunk;
	}
}

MixerChannel *MxAllocateChannel()
{
	MixerChannelMask currently_active = _active_channels.load(std::memory_order_acquire);
	MixerChannelMask available = ~currently_active;
	if (available == 0) return nullptr;

	uint8_t channel_index = FindFirstBit(available);

	MixerChannel *mc = &_channels[channel_index];
	mc->memory = nullptr;
	mc->tag.store(UINT32_MAX, std::memory_order_relaxed);
	return mc;
}

void MxSetChannelTag(MixerChannel *mc, uint32_t tag)
{
	if (mc == nullptr) return;
	mc->tag.store(tag, std::memory_order_relaxed);
}

uint MxCountActiveTag(uint32_t tag)
{
	MixerChannelMask active = _active_channels.load(std::memory_order_acquire);
	uint count = 0;
	for (uint8_t idx : SetBitIterator(active)) {
		if (_channels[idx].tag.load(std::memory_order_relaxed) == tag) {
			count++;
		}
	}
	return count;
}

void MxSetChannelRawSrc(MixerChannel *mc, const std::shared_ptr<std::vector<std::byte>> &mem, uint rate, bool is16bit)
{
	mc->memory = mem;
	mc->frac_pos = 0;
	mc->pos = 0;

	if (rate == 0) rate = _play_rate;
	mc->frac_speed = static_cast<uint32_t>((static_cast<uint64_t>(rate) << 16U) / _play_rate);

	size_t size = mc->memory->size();
	if (is16bit) size /= 2;
	if (size <= 1) {
		mc->samples_left = 0;
		mc->is16bit = is16bit;
		return;
	}
	/* Less 1 to allow for padding sample for the resampler. */
	size -= 1;

	/* adjust the magnitude to prevent overflow */
	while (size >= _max_size) {
		size >>= 1;
		rate = (rate >> 1) + 1;
	}

	/* Scale number of samples by play rate. */
	mc->samples_left = (uint)size * _play_rate / rate;
	mc->is16bit = is16bit;
}

/**
 * Set volume and pan parameters for a sound.
 * @param mc     MixerChannel to set
 * @param volume Volume level for sound, range is 0..16384
 * @param pan    Pan position for sound, range is 0..1
 */
void MxSetChannelVolume(MixerChannel *mc, uint volume, float pan)
{
	/* Use sinusoidal pan to maintain overall sound power level regardless
	 * of position. */
	mc->volume_left = (uint)(sin((1.0 - pan) * M_PI / 2.0) * volume);
	mc->volume_right = (uint)(sin(pan * M_PI / 2.0) * volume);
}


void MxActivateChannel(MixerChannel *mc)
{
	uint8_t channel_index = static_cast<uint8_t>(mc - _channels);
	_stop_channels.fetch_and(~(MixerChannelMask{1} << channel_index), std::memory_order_release);
	_active_channels.fetch_or((MixerChannelMask{1} << channel_index), std::memory_order_release);
}

/**
 * Set source of PCM music
 * @param music_callback Function that will be called to fill sample buffers with music data.
 * @return Sample rate of mixer, which the buffers supplied to the callback must be rendered at.
 */
uint32_t MxSetMusicSource(MxStreamCallback music_callback)
{
	std::lock_guard<std::mutex> lock{ _music_stream_mutex };
	_music_stream = music_callback;
	return _play_rate;
}


void MxInitialize(uint rate)
{
	std::lock_guard<std::mutex> lock{ _music_stream_mutex };
	_play_rate = rate;
	_max_size  = UINT_MAX / _play_rate;
	_music_stream = nullptr; /* rate may have changed, any music source is now invalid */
}

/**
 * Get the current mixer sampling rate.
 * @return Current sampling rate.
 */
uint32_t MxGetRate()
{
	return _play_rate;
}

void SetEffectVolume(uint8_t volume)
{
	_effect_vol.store(volume, std::memory_order_relaxed);
}
