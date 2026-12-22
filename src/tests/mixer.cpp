/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file mixer.cpp Unit tests for polyphonic mixer headroom and soft limiting. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../mixer.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "../safeguards.h"

static std::shared_ptr<std::vector<std::byte>> MakeConst16BitSample(int16_t value, size_t count)
{
	auto data = std::make_shared<std::vector<std::byte>>(count * sizeof(int16_t));
	auto *src = reinterpret_cast<const std::byte *>(&value);
	for (size_t i = 0; i < count; i++) {
		std::copy_n(src, sizeof(int16_t), data->data() + i * sizeof(int16_t));
	}
	return data;
}

TEST_CASE("Mixer - Supports 32 overlapping voices without mid-mix hard clipping")
{
	MxInitialize(44100);
	SetEffectVolume(127);

	auto loud = MakeConst16BitSample(30000, 128);
	std::vector<MixerChannel *> channels;
	channels.reserve(32);

	for (int i = 0; i < 32; i++) {
		MixerChannel *mc = MxAllocateChannel();
		REQUIRE(mc != nullptr);
		MxSetChannelRawSrc(mc, loud, 44100, true);
		MxSetChannelTag(mc, static_cast<uint32_t>(i / 4));
		MxSetChannelVolume(mc, 32640, 0.5f);
		MxActivateChannel(mc);
		channels.push_back(mc);
	}
	CHECK(MxAllocateChannel() == nullptr);
	CHECK(MxCountActiveTag(0) == 4);

	std::array<int16_t, 64 * 2> out{};
	MxMixSamples(out.data(), 64);

	/* Positive peaks should smoothly approach MAX_VOLUME without wrapping negative or hard-flatlining at 32767. */
	for (int16_t s : out) {
		CHECK(s > 24576);
		CHECK(s <= 32767);
	}

	/* Verify destructive cancellation across loud overlapping channels does not clip away the negative signal. */
	MxCloseAllChannels();
	std::array<int16_t, 16 * 2> drain{};
	MxMixSamples(drain.data(), 16);

	auto pos_s = MakeConst16BitSample(30000, 64);
	auto neg_s = MakeConst16BitSample(-20000, 64);
	for (int i = 0; i < 16; i++) {
		MixerChannel *mc = MxAllocateChannel();
		REQUIRE(mc != nullptr);
		MxSetChannelRawSrc(mc, pos_s, 44100, true);
		MxSetChannelVolume(mc, 32640, 0.5f);
		MxActivateChannel(mc);
	}
	for (int i = 0; i < 16; i++) {
		MixerChannel *mc = MxAllocateChannel();
		REQUIRE(mc != nullptr);
		MxSetChannelRawSrc(mc, neg_s, 44100, true);
		MxSetChannelVolume(mc, 32640, 0.5f);
		MxActivateChannel(mc);
	}

	std::array<int16_t, 16 * 2> mix_cancel{};
	MxMixSamples(mix_cancel.data(), 16);
	/* 16 positive (+84k) + 16 negative (-56k) sum in 32-bit to ~+28k (soft-limited to ~+27k).
	 * Per-channel int16_t clamping would have pinned at +32767 and flipped negative (~-23k)! */
	CHECK(mix_cancel[0] > 25000);
	CHECK(mix_cancel[0] < 29000);

	MxCloseAllChannels();
	MxMixSamples(drain.data(), 16);
	CHECK(MxCountActiveTag(0) == 0);
}

TEST_CASE("Mixer - Single sound stays transparent and tiny 1-sample buffers do not crash")
{
	MxInitialize(44100);
	SetEffectVolume(127);

	auto tiny = MakeConst16BitSample(1000, 1);
	MixerChannel *mc = MxAllocateChannel();
	REQUIRE(mc != nullptr);
	MxSetChannelRawSrc(mc, tiny, 44100, true);
	MxActivateChannel(mc);

	std::array<int16_t, 16 * 2> out{};
	MxMixSamples(out.data(), 16);
	for (int16_t s : out) CHECK(s == 0);
}
