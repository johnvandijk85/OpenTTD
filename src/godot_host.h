/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_host.h Pure C++ lifecycle host bridge for embedding OpenTTD inside Godot. */

#ifndef GODOT_HOST_H
#define GODOT_HOST_H

#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

/** Exception thrown instead of exiting/aborting when running inside a Godot host. */
struct OpenTTDHostError : public std::runtime_error {
	using std::runtime_error::runtime_error;
};

/** Execution phase of an embedded OpenTTD host session. */
enum class OpenTTDHostPhase {
	Uninitialized,
	Bootstrap,
	Running,
	Exited,
	Error,
};

/**
 * Non-blocking host session controller for running OpenTTD inside an external
 * event loop (such as Godot's SceneTree main loop).
 */
class OpenTTDHostSession {
public:
	OpenTTDHostSession();
	~OpenTTDHostSession();

	OpenTTDHostSession(const OpenTTDHostSession &) = delete;
	OpenTTDHostSession &operator=(const OpenTTDHostSession &) = delete;

	/**
	 * Initialize OpenTTD Phase 1 (options, paths, config, graphics/video driver).
	 * Enters either Bootstrap (if base graphics are missing) or Running.
	 */
	OpenTTDHostPhase Start(std::span<std::string_view> arguments, std::string_view data_dir_override = {});

	/**
	 * Advance one host frame (input, game/draw tick, bootstrap->running transition).
	 */
	OpenTTDHostPhase TickOnce();

	/**
	 * Request exit via OpenTTD's normal quit flow (quit dialog / autosave).
	 */
	void RequestQuit();

	/**
	 * Force immediate shutdown and clean up OpenTTD resources.
	 */
	void ForceQuit();

	/**
	 * Queue an in-game console command to run safely on the main/game tick.
	 */
	void ExecuteConsoleCommand(std::string_view command);

	/**
	 * Shut down OpenTTD cleanly if still running. Safe to call multiple times.
	 */
	void Shutdown();

	OpenTTDHostPhase GetPhase() const;
	const std::string &GetLastError() const;

private:
	struct Impl;
	std::unique_ptr<Impl> impl;
};

#endif /* GODOT_HOST_H */
