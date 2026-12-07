#include "openttd_node.hpp"
#include "openttd_world_3d.hpp"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_magnify_gesture.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_event_pan_gesture.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector4.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

using namespace godot;

namespace {

uint16_t map_godot_key(Key key, GodotDirKey &out_dir, bool &out_is_tab) {
	out_dir = GodotDirKey::None;
	out_is_tab = false;

	if (key >= KEY_A && key <= KEY_Z) {
		return static_cast<uint16_t>('A' + (key - KEY_A));
	}
	if (key >= KEY_0 && key <= KEY_9) {
		return static_cast<uint16_t>('0' + (key - KEY_0));
	}
	if (key >= KEY_KP_0 && key <= KEY_KP_9) {
		return static_cast<uint16_t>('0' + (key - KEY_KP_0));
	}
	if (key >= KEY_F1 && key <= KEY_F12) {
		return static_cast<uint16_t>(static_cast<uint16_t>(GodotKeyId::F1) + (key - KEY_F1));
	}

	switch (key) {
		case KEY_ESCAPE: return static_cast<uint16_t>(GodotKeyId::Esc);
		case KEY_BACKSPACE: return static_cast<uint16_t>(GodotKeyId::Backspace);
		case KEY_INSERT: return static_cast<uint16_t>(GodotKeyId::Insert);
		case KEY_DELETE: return static_cast<uint16_t>(GodotKeyId::Delete);
		case KEY_PAGEUP: return static_cast<uint16_t>(GodotKeyId::PageUp);
		case KEY_PAGEDOWN: return static_cast<uint16_t>(GodotKeyId::PageDown);
		case KEY_END: return static_cast<uint16_t>(GodotKeyId::End);
		case KEY_HOME: return static_cast<uint16_t>(GodotKeyId::Home);
		case KEY_LEFT:
			out_dir = GodotDirKey::Left;
			return static_cast<uint16_t>(GodotKeyId::Left);
		case KEY_UP:
			out_dir = GodotDirKey::Up;
			return static_cast<uint16_t>(GodotKeyId::Up);
		case KEY_RIGHT:
			out_dir = GodotDirKey::Right;
			return static_cast<uint16_t>(GodotKeyId::Right);
		case KEY_DOWN:
			out_dir = GodotDirKey::Down;
			return static_cast<uint16_t>(GodotKeyId::Down);
		case KEY_ENTER: return static_cast<uint16_t>(GodotKeyId::Return);
		case KEY_TAB:
			out_is_tab = true;
			return static_cast<uint16_t>(GodotKeyId::Tab);
		case KEY_SPACE: return static_cast<uint16_t>(GodotKeyId::Space);
		case KEY_QUOTELEFT: return static_cast<uint16_t>(GodotKeyId::Backquote);
		case KEY_PAUSE: return static_cast<uint16_t>(GodotKeyId::Pause);
		case KEY_KP_DIVIDE: return static_cast<uint16_t>(GodotKeyId::NumDiv);
		case KEY_KP_MULTIPLY: return static_cast<uint16_t>(GodotKeyId::NumMul);
		case KEY_KP_SUBTRACT: return static_cast<uint16_t>(GodotKeyId::NumMinus);
		case KEY_KP_ADD: return static_cast<uint16_t>(GodotKeyId::NumPlus);
		case KEY_KP_ENTER: return static_cast<uint16_t>(GodotKeyId::NumEnter);
		case KEY_KP_PERIOD: return static_cast<uint16_t>(GodotKeyId::NumDecimal);
		case KEY_SLASH: return static_cast<uint16_t>(GodotKeyId::Slash);
		case KEY_SEMICOLON: return static_cast<uint16_t>(GodotKeyId::Semicolon);
		case KEY_EQUAL: return static_cast<uint16_t>(GodotKeyId::Equals);
		case KEY_BRACKETLEFT: return static_cast<uint16_t>(GodotKeyId::LBracket);
		case KEY_BACKSLASH: return static_cast<uint16_t>(GodotKeyId::Backslash);
		case KEY_BRACKETRIGHT: return static_cast<uint16_t>(GodotKeyId::RBracket);
		case KEY_APOSTROPHE: return static_cast<uint16_t>(GodotKeyId::Singlequote);
		case KEY_COMMA: return static_cast<uint16_t>(GodotKeyId::Comma);
		case KEY_PERIOD: return static_cast<uint16_t>(GodotKeyId::Period);
		case KEY_MINUS: return static_cast<uint16_t>(GodotKeyId::Minus);
		default: return static_cast<uint16_t>(GodotKeyId::None);
	}
}

std::string unicode_to_utf8(char32_t cp) {
	std::string out;
	if (cp == 0) return out;
	if (cp < 0x80) {
		out.push_back(static_cast<char>(cp));
	} else if (cp < 0x800) {
		out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
		out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
	} else if (cp < 0x10000) {
		out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
		out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
	} else if (cp <= 0x10FFFF) {
		out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
		out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
	}
	return out;
}

} // namespace

void OpenTTDGame::_bind_methods() {
	ClassDB::bind_method(D_METHOD("start_game"), &OpenTTDGame::start_game);
	ClassDB::bind_method(D_METHOD("stop_game"), &OpenTTDGame::stop_game);
	ClassDB::bind_method(D_METHOD("request_quit"), &OpenTTDGame::request_quit);
	ClassDB::bind_method(D_METHOD("execute_console_command", "command"), &OpenTTDGame::execute_console_command);
	ClassDB::bind_method(D_METHOD("is_running"), &OpenTTDGame::is_running);

	ClassDB::bind_method(D_METHOD("set_render_3d_mode", "enabled"), &OpenTTDGame::set_render_3d_mode);
	ClassDB::bind_method(D_METHOD("is_render_3d_mode"), &OpenTTDGame::is_render_3d_mode);
	ClassDB::bind_method(D_METHOD("toggle_render_3d_mode"), &OpenTTDGame::toggle_render_3d_mode);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "render_3d_mode"), "set_render_3d_mode", "is_render_3d_mode");

	ClassDB::bind_method(D_METHOD("set_world_3d_node", "node"), &OpenTTDGame::set_world_3d_node);
	ClassDB::bind_method(D_METHOD("set_hud_control", "hud"), &OpenTTDGame::set_hud_control);
	ClassDB::bind_method(D_METHOD("open_first_vehicle_window"), &OpenTTDGame::open_first_vehicle_window);
	ClassDB::bind_method(D_METHOD("start_new_game", "climate", "seed"), &OpenTTDGame::start_new_game, DEFVAL(12345));

	ClassDB::bind_method(D_METHOD("set_data_dir", "dir"), &OpenTTDGame::set_data_dir);
	ClassDB::bind_method(D_METHOD("get_data_dir"), &OpenTTDGame::get_data_dir);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "data_dir"), "set_data_dir", "get_data_dir");

	ClassDB::bind_method(D_METHOD("set_extra_args", "args"), &OpenTTDGame::set_extra_args);
	ClassDB::bind_method(D_METHOD("get_extra_args"), &OpenTTDGame::get_extra_args);
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "extra_args"), "set_extra_args", "get_extra_args");

	ClassDB::bind_method(D_METHOD("set_use_hidpi", "enabled"), &OpenTTDGame::set_use_hidpi);
	ClassDB::bind_method(D_METHOD("get_use_hidpi"), &OpenTTDGame::get_use_hidpi);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "use_hidpi"), "set_use_hidpi", "get_use_hidpi");

	ClassDB::bind_method(D_METHOD("set_sample_rate", "hz"), &OpenTTDGame::set_sample_rate);
	ClassDB::bind_method(D_METHOD("get_sample_rate"), &OpenTTDGame::get_sample_rate);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "sample_rate"), "set_sample_rate", "get_sample_rate");

	ClassDB::bind_method(D_METHOD("set_auto_start", "enabled"), &OpenTTDGame::set_auto_start);
	ClassDB::bind_method(D_METHOD("get_auto_start"), &OpenTTDGame::get_auto_start);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_start"), "set_auto_start", "get_auto_start");

	ClassDB::bind_method(D_METHOD("_on_resized"), &OpenTTDGame::on_resized);
	ClassDB::bind_method(D_METHOD("_on_mouse_entered"), &OpenTTDGame::on_mouse_entered);
	ClassDB::bind_method(D_METHOD("_on_mouse_exited"), &OpenTTDGame::on_mouse_exited);

	ADD_SIGNAL(MethodInfo("game_started"));
	ADD_SIGNAL(MethodInfo("bootstrap_started"));
	ADD_SIGNAL(MethodInfo("game_exited"));
	ADD_SIGNAL(MethodInfo("fatal_error", PropertyInfo(Variant::STRING, "message")));
	ADD_SIGNAL(MethodInfo("render_mode_changed", PropertyInfo(Variant::BOOL, "is_3d")));
}

OpenTTDGame::OpenTTDGame() = default;

OpenTTDGame::~OpenTTDGame() {
	this->stop_game();
}

void OpenTTDGame::_ready() {
	if (Engine::get_singleton()->is_editor_hint()) {
		Label *placeholder = memnew(Label);
		placeholder->set_text("OpenTTDGame (runs at runtime)");
		placeholder->set_anchors_preset(PRESET_CENTER);
		this->add_child(placeholder);
		return;
	}

	this->set_focus_mode(FOCUS_ALL);
	this->set_mouse_filter(MOUSE_FILTER_STOP);
	this->setup_display_and_audio();

	this->connect("resized", Callable(this, "_on_resized"));
	this->connect("mouse_entered", Callable(this, "_on_mouse_entered"));
	this->connect("mouse_exited", Callable(this, "_on_mouse_exited"));

	this->grab_focus();
	this->set_process(true);
	this->set_process_input(true);

	if (this->auto_start) {
		this->start_game();
	}
}

void OpenTTDGame::_exit_tree() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	this->stop_game();
	if (this->audio_player != nullptr) {
		this->audio_player->stop();
		this->audio_player->set_stream(Ref<AudioStream>());
	}
	this->audio_playback.unref();
	this->audio_generator.unref();
	this->shader_material.unref();
	this->color_image.unref();
	this->color_texture.unref();
	this->anim_image.unref();
	this->anim_texture.unref();
	this->palette_image.unref();
	this->palette_texture.unref();
}

void OpenTTDGame::setup_display_and_audio() {
	this->screen_rect = memnew(TextureRect);
	this->screen_rect->set_name("OpenTTDScreen");
	this->screen_rect->set_anchors_preset(PRESET_FULL_RECT);
	this->screen_rect->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	this->screen_rect->set_stretch_mode(TextureRect::STRETCH_SCALE);
	this->screen_rect->set_texture_filter(CanvasItem::TEXTURE_FILTER_NEAREST);
	this->screen_rect->set_mouse_filter(MOUSE_FILTER_IGNORE);

	Ref<Shader> shader = ResourceLoader::get_singleton()->load("res://shaders/openttd_framebuffer.gdshader");
	if (shader.is_valid()) {
		this->shader_material.instantiate();
		this->shader_material->set_shader(shader);
		this->shader_material->set_shader_parameter("ui_overlay_mode", this->render_3d_mode);
		this->screen_rect->set_material(this->shader_material);
	} else {
		UtilityFunctions::push_error("OpenTTDGame: Failed to load res://shaders/openttd_framebuffer.gdshader");
	}
	Godot3DSetEnabled(this->render_3d_mode);
	this->add_child(this->screen_rect);

	this->audio_player = memnew(AudioStreamPlayer);
	this->audio_player->set_name("OpenTTDAudio");
	this->audio_generator.instantiate();
	this->audio_generator->set_mix_rate(static_cast<float>(this->sample_rate));
	this->audio_generator->set_buffer_length(0.06f);
	this->audio_player->set_stream(this->audio_generator);
	this->add_child(this->audio_player);
	this->audio_player->play();
	this->audio_playback = this->audio_player->get_stream_playback();
}

String OpenTTDGame::resolve_data_directory() const {
	ProjectSettings *ps = ProjectSettings::get_singleton();
	String globalized = ps->globalize_path(this->data_dir);
	if (DirAccess::dir_exists_absolute(globalized)) {
		return globalized;
	}

	String exe_dir = OS::get_singleton()->get_executable_path().get_base_dir();
	String candidate = exe_dir.path_join("data");
	if (DirAccess::dir_exists_absolute(candidate)) {
		return candidate;
	}

	String bundle_res = exe_dir.path_join("../Resources/data");
	if (DirAccess::dir_exists_absolute(bundle_res)) {
		return bundle_res;
	}

	return globalized;
}

void OpenTTDGame::setup_callbacks() {
	GodotVideoCallbacks cb;
	cb.on_resize_window = [](int width, int height) -> bool {
		DisplayServer *ds = DisplayServer::get_singleton();
		if (ds == nullptr) return false;
		ds->window_set_size(Vector2i(width, height), DisplayServer::MAIN_WINDOW_ID);
		return true;
	};
	cb.on_toggle_fullscreen = [](bool fullscreen) -> bool {
		DisplayServer *ds = DisplayServer::get_singleton();
		if (ds == nullptr) return false;
		ds->window_set_mode(fullscreen ? DisplayServer::WINDOW_MODE_FULLSCREEN : DisplayServer::WINDOW_MODE_WINDOWED,
				DisplayServer::MAIN_WINDOW_ID);
		return true;
	};
	cb.on_toggle_vsync = [](bool vsync) {
		DisplayServer *ds = DisplayServer::get_singleton();
		if (ds == nullptr) return;
		ds->window_set_vsync_mode(vsync ? DisplayServer::VSYNC_ENABLED : DisplayServer::VSYNC_DISABLED,
				DisplayServer::MAIN_WINDOW_ID);
	};
	cb.is_fullscreen = []() -> bool {
		DisplayServer *ds = DisplayServer::get_singleton();
		if (ds == nullptr) return false;
		auto mode = ds->window_get_mode(DisplayServer::MAIN_WINDOW_ID);
		return mode == DisplayServer::WINDOW_MODE_FULLSCREEN || mode == DisplayServer::WINDOW_MODE_EXCLUSIVE_FULLSCREEN;
	};
	cb.on_cursor_fix_changed = [this](bool captured) {
		this->cursor_captured = captured;
		this->update_mouse_mode();
	};
	cb.on_cursor_claimed = [this](bool claimed) {
		this->cursor_claimed = claimed;
		this->update_mouse_mode();
	};
	cb.on_edit_box_focus_changed = [this](bool focused) {
		this->edit_box_focused = focused;
		DisplayServer *ds = DisplayServer::get_singleton();
		if (ds != nullptr) {
			ds->window_set_ime_active(focused, DisplayServer::MAIN_WINDOW_ID);
		}
	};
	cb.get_screen_size = []() -> GodotScreenSize {
		DisplayServer *ds = DisplayServer::get_singleton();
		if (ds == nullptr) return {1280, 800};
		Vector2i s = ds->screen_get_size(DisplayServer::SCREEN_OF_MAIN_WINDOW);
		if (s.x <= 0 || s.y <= 0) return {1280, 800};
		return {static_cast<uint32_t>(s.x), static_cast<uint32_t>(s.y)};
	};
	cb.get_refresh_rates = []() -> std::vector<int> {
		std::vector<int> rates;
		DisplayServer *ds = DisplayServer::get_singleton();
		if (ds == nullptr) return rates;
		int count = ds->get_screen_count();
		for (int i = 0; i < count; ++i) {
			int r = static_cast<int>(std::round(ds->screen_get_refresh_rate(i)));
			if (r > 0) rates.push_back(r);
		}
		return rates;
	};
	GodotVideoSetCallbacks(std::move(cb));
}

void OpenTTDGame::start_game() {
	if (this->is_running()) return;

	this->setup_callbacks();

	Vector2 sz = this->get_size();
	if (sz.x < 640.0f || sz.y < 480.0f) {
		if (Viewport *vp = this->get_viewport(); vp != nullptr) {
			Vector2 vp_sz = vp->get_visible_rect().size;
			if (vp_sz.x >= 640.0f && vp_sz.y >= 480.0f) {
				sz = vp_sz;
			}
		}
	}
	int w = (sz.x >= 640.0f) ? static_cast<int>(std::round(sz.x)) : 1280;
	int h = (sz.y >= 480.0f) ? static_cast<int>(std::round(sz.y)) : 800;
	this->requested_width = w;
	this->requested_height = h;

	std::vector<std::string> storage;
	storage.emplace_back("openttd");
	storage.emplace_back("-v");
	storage.emplace_back("godot");
	storage.emplace_back("-s");
	storage.emplace_back(godot::String("godot:hz=" + String::num_int64(this->sample_rate)).utf8().get_data());
	bool has_music_arg = false;
	for (int64_t i = 0; i < this->extra_args.size(); ++i) {
		if (this->extra_args[i] == "-m") {
			has_music_arg = true;
			break;
		}
	}
	if (!has_music_arg) {
		DisplayServer *ds = DisplayServer::get_singleton();
		bool is_headless = (ds != nullptr && ds->get_name() == "headless");
		storage.emplace_back("-m");
		storage.emplace_back(is_headless ? "null" : "cocoa");
	}
	storage.emplace_back("-r");
	storage.emplace_back(std::to_string(w) + "x" + std::to_string(h));

	for (int64_t i = 0; i < this->extra_args.size(); ++i) {
		CharString cs = this->extra_args[i].utf8();
		if (cs.length() > 0) {
			storage.emplace_back(cs.get_data());
		}
	}

	std::vector<std::string_view> arg_views;
	arg_views.reserve(storage.size());
	for (const auto &s : storage) {
		arg_views.emplace_back(s);
	}

	CharString data_utf8 = this->resolve_data_directory().utf8();
	this->last_phase = this->host.Start(arg_views, data_utf8.get_data());

	if (this->last_phase == OpenTTDHostPhase::Error) {
		String err = String::utf8(this->host.GetLastError().c_str());
		UtilityFunctions::push_error("OpenTTDGame start failed: ", err);
		this->emit_signal("fatal_error", err);
		return;
	}

	if (this->last_phase == OpenTTDHostPhase::Bootstrap) {
		this->update_mouse_mode();
		this->emit_signal("bootstrap_started");
	} else if (this->last_phase == OpenTTDHostPhase::Running) {
		this->update_mouse_mode();
		this->emit_signal("game_started");
	} else if (this->last_phase == OpenTTDHostPhase::Exited) {
		this->emit_signal("game_exited");
	}
}

void OpenTTDGame::stop_game() {
	this->cursor_captured = false;
	this->cursor_claimed = false;
	this->update_mouse_mode(true);
	GodotVideoSetCallbacks({});
	if (this->last_phase == OpenTTDHostPhase::Bootstrap || this->last_phase == OpenTTDHostPhase::Running) {
		this->host.ForceQuit();
		this->last_phase = OpenTTDHostPhase::Exited;
	}
}

void OpenTTDGame::request_quit() {
	this->host.RequestQuit();
}

void OpenTTDGame::execute_console_command(const String &command) {
	CharString utf8 = command.utf8();
	this->host.ExecuteConsoleCommand(utf8.get_data());
}

void OpenTTDGame::_process(double delta) {
	if (Engine::get_singleton()->is_editor_hint()) return;
	if (!this->is_running()) return;

	this->sync_viewport_size();

	OpenTTDHostPhase prev_phase = this->last_phase;
	this->last_phase = this->host.TickOnce();

	if (this->last_phase == OpenTTDHostPhase::Error) {
		this->update_mouse_mode(true);
		String err = String::utf8(this->host.GetLastError().c_str());
		UtilityFunctions::push_error("OpenTTDGame runtime error: ", err);
		this->emit_signal("fatal_error", err);
		return;
	}

	if (prev_phase == OpenTTDHostPhase::Bootstrap && this->last_phase == OpenTTDHostPhase::Running) {
		this->emit_signal("game_started");
	}

	if (this->last_phase == OpenTTDHostPhase::Exited) {
		this->cursor_captured = false;
		this->update_mouse_mode(true);
		this->emit_signal("game_exited");
		return;
	}

	if (this->render_3d_mode && this->world_3d != nullptr && this->last_phase == OpenTTDHostPhase::Running) {
		if (!this->edit_box_focused && this->window_focused) {
			Input *inp = Input::get_singleton();
			if (inp != nullptr) {
				float dt = static_cast<float>(delta);
				if (inp->is_key_pressed(KEY_Q)) this->world_3d->orbit_camera(-75.0f * dt, 0.0f);
				if (inp->is_key_pressed(KEY_E)) this->world_3d->orbit_camera( 75.0f * dt, 0.0f);
				if (inp->is_key_pressed(KEY_R)) this->world_3d->orbit_camera(0.0f,  45.0f * dt);
				if (inp->is_key_pressed(KEY_F)) this->world_3d->orbit_camera(0.0f, -45.0f * dt);

				float pan_speed = 26.0f * dt;
				if (inp->is_key_pressed(KEY_LEFT))  this->world_3d->pan_camera_relative(-pan_speed, 0.0f);
				if (inp->is_key_pressed(KEY_RIGHT)) this->world_3d->pan_camera_relative( pan_speed, 0.0f);
				if (inp->is_key_pressed(KEY_UP))    this->world_3d->pan_camera_relative(0.0f,  pan_speed);
				if (inp->is_key_pressed(KEY_DOWN))  this->world_3d->pan_camera_relative(0.0f, -pan_speed);
			}
		}
		this->world_3d->sync_from_openttd(delta);
		this->sync_subviewport_uniforms();
	}

	this->update_framebuffer_textures();
	this->pump_audio();
}

void OpenTTDGame::sync_viewport_size() {
	Vector2 sz = this->get_size();
	if (sz.x < 100.0f || sz.y < 100.0f) {
		return;
	}
	int w = std::max(static_cast<int>(std::round(sz.x)), 640);
	int h = std::max(static_cast<int>(std::round(sz.y)), 480);
	if (w != this->requested_width || h != this->requested_height) {
		this->requested_width = w;
		this->requested_height = h;
		GodotVideoNotifySize(w, h);
	}
}

void OpenTTDGame::update_framebuffer_textures() {
	GodotFrameSnapshot snap;
	if (!GodotVideoConsumeFrame(snap)) return;
	if (snap.width <= 0 || snap.height <= 0 || snap.color_ptr == nullptr) return;

	bool recreate = snap.size_or_format_changed ||
			this->fb_width != snap.width ||
			this->fb_height != snap.height ||
			this->fb_blitter_mode != snap.blitter_mode ||
			this->color_texture.is_null();

	Image::Format color_fmt = (snap.blitter_mode == 2) ? Image::FORMAT_R8 : Image::FORMAT_RGBA8;

	if (recreate) {
		this->fb_width = snap.width;
		this->fb_height = snap.height;
		this->fb_blitter_mode = snap.blitter_mode;

		this->color_staging.resize(static_cast<int64_t>(snap.color_size));
		std::memcpy(this->color_staging.ptrw(), snap.color_ptr, snap.color_size);
		this->color_image = Image::create_from_data(snap.width, snap.height, false, color_fmt, this->color_staging);
		this->color_texture = ImageTexture::create_from_image(this->color_image);
		if (this->screen_rect != nullptr) {
			this->screen_rect->set_texture(this->color_texture);
		}

		if (snap.blitter_mode == 1 && snap.anim_ptr != nullptr && snap.anim_size > 0) {
			this->anim_staging.resize(static_cast<int64_t>(snap.anim_size));
			std::memcpy(this->anim_staging.ptrw(), snap.anim_ptr, snap.anim_size);
			this->anim_image = Image::create_from_data(snap.width, snap.height, false, Image::FORMAT_R8, this->anim_staging);
			this->anim_texture = ImageTexture::create_from_image(this->anim_image);
		} else {
			this->anim_image.unref();
			this->anim_texture.unref();
		}

		if (snap.palette_ptr != nullptr) {
			this->palette_staging.resize(256 * 4);
			std::memcpy(this->palette_staging.ptrw(), snap.palette_ptr, 256 * 4);
			if (this->palette_image.is_null() || this->palette_texture.is_null()) {
				this->palette_image = Image::create_from_data(256, 1, false, Image::FORMAT_RGBA8, this->palette_staging);
				this->palette_texture = ImageTexture::create_from_image(this->palette_image);
			} else {
				this->palette_image->set_data(256, 1, false, Image::FORMAT_RGBA8, this->palette_staging);
				this->palette_texture->update(this->palette_image);
			}
		}

		if (this->shader_material.is_valid()) {
			this->shader_material->set_shader_parameter("blitter_mode", snap.blitter_mode);
			if (this->anim_texture.is_valid()) {
				this->shader_material->set_shader_parameter("anim_tex", this->anim_texture);
			}
			if (this->palette_texture.is_valid()) {
				this->shader_material->set_shader_parameter("palette_tex", this->palette_texture);
			}
		}
		return;
	}

	if (snap.color_dirty && this->color_image.is_valid() && this->color_texture.is_valid()) {
		if (this->color_staging.size() != static_cast<int64_t>(snap.color_size)) {
			this->color_staging.resize(static_cast<int64_t>(snap.color_size));
		}
		std::memcpy(this->color_staging.ptrw(), snap.color_ptr, snap.color_size);
		this->color_image->set_data(snap.width, snap.height, false, color_fmt, this->color_staging);
		this->color_texture->update(this->color_image);
	}

	if (snap.anim_dirty && snap.anim_ptr != nullptr && this->anim_image.is_valid() && this->anim_texture.is_valid()) {
		if (this->anim_staging.size() != static_cast<int64_t>(snap.anim_size)) {
			this->anim_staging.resize(static_cast<int64_t>(snap.anim_size));
		}
		std::memcpy(this->anim_staging.ptrw(), snap.anim_ptr, snap.anim_size);
		this->anim_image->set_data(snap.width, snap.height, false, Image::FORMAT_R8, this->anim_staging);
		this->anim_texture->update(this->anim_image);
	}

	if (snap.palette_dirty && snap.palette_ptr != nullptr && this->palette_image.is_valid() && this->palette_texture.is_valid()) {
		std::memcpy(this->palette_staging.ptrw(), snap.palette_ptr, 256 * 4);
		this->palette_image->set_data(256, 1, false, Image::FORMAT_RGBA8, this->palette_staging);
		this->palette_texture->update(this->palette_image);
	}
}

void OpenTTDGame::pump_audio() {
	if (this->audio_playback.is_null()) return;

	int available = this->audio_playback->get_frames_available();
	if (available <= 0) return;

	this->audio_scratch.resize(static_cast<size_t>(available) * 2);
	size_t produced = GodotSoundPullAudioFrames(this->audio_scratch.data(), static_cast<size_t>(available));
	if (produced == 0) return;

	this->audio_frames_buffer.resize(static_cast<int64_t>(produced));
	Vector2 *dst = this->audio_frames_buffer.ptrw();
	for (size_t i = 0; i < produced; ++i) {
		dst[i] = Vector2(this->audio_scratch[i * 2], this->audio_scratch[i * 2 + 1]);
	}
	this->audio_playback->push_buffer(this->audio_frames_buffer);
}

void OpenTTDGame::_input(const Ref<InputEvent> &event) {
	if (Engine::get_singleton()->is_editor_hint() || !this->is_running() || event.is_null()) {
		return;
	}

	auto to_subvp_pos = [this](const Vector2 &vp_pos) -> Vector2 {
		Vector2 local_pos = this->get_global_transform_with_canvas().affine_inverse().xform(vp_pos);
		Vector2 ctrl_size = this->get_size();
		if (this->world_3d != nullptr && ctrl_size.x > 0.0f && ctrl_size.y > 0.0f) {
			if (Viewport *wvp = this->world_3d->get_viewport(); wvp != nullptr) {
				Vector2 wsize = wvp->get_visible_rect().size;
				if (wsize.x > 0.0f && wsize.y > 0.0f) {
					return Vector2(local_pos.x / ctrl_size.x * wsize.x, local_pos.y / ctrl_size.y * wsize.y);
				}
			}
		}
		return local_pos;
	};

	auto is_over_hud = [this](const Vector2 &vp_pos) -> bool {
		if (this->hud_control != nullptr && this->hud_control->is_visible_in_tree()) {
			return this->hud_control->get_global_rect().has_point(vp_pos);
		}
		return false;
	};

	if (Ref<InputEventMouseMotion> mm = event; mm.is_valid()) {
		Vector2 mpos = mm->get_position();
		Vector2i fb_pos = this->map_viewport_pos_to_fb(mpos);
		bool over_hud = is_over_hud(mpos);

		if (this->render_3d_mode && this->world_3d != nullptr && this->last_phase == OpenTTDHostPhase::Running) {
			if (this->mmb_dragging) {
				Vector2 d = mpos - this->mmb_last_pos;
				this->mmb_last_pos = mpos;
				this->world_3d->orbit_camera(-d.x * 0.35f, d.y * 0.30f);
				return;
			}
			if (this->alt_orbit_dragging) {
				Vector2 d = mpos - this->alt_last_pos;
				this->alt_last_pos = mpos;
				this->world_3d->orbit_camera(-d.x * 0.35f, d.y * 0.30f);
				return;
			}
			if (this->rmb_down) {
				if (!this->rmb_dragging && (mpos - this->rmb_press_pos).length() > 4.0f) {
					this->rmb_dragging = true;
					this->rmb_last_pos = mpos;
				}
				if (this->rmb_dragging) {
					Vector2 d = mpos - this->rmb_last_pos;
					this->rmb_last_pos = mpos;
					this->world_3d->pan_camera_screen(d.x, d.y);
					return;
				}
			}

			if (over_hud) {
				this->update_mouse_mode(true);
				return;
			}
			this->update_mouse_mode(false);

			if (!Godot3DIsPointOverUI(fb_pos.x, fb_pos.y)) {
				this->world_3d->raycast_screen(to_subvp_pos(mpos));
			}
		}

		GodotInputEvent ev;
		ev.type = GodotInputEvent::Type::MouseMove;
		Vector2 scale = this->get_fb_scale();
		Vector2 rel = mm->get_relative();
		ev.has_pos = true;
		ev.x = fb_pos.x;
		ev.y = fb_pos.y;
		ev.rel_x = rel.x * scale.x;
		ev.rel_y = rel.y * scale.y;
		GodotVideoPushInputEvent(std::move(ev));
		return;
	}

	if (Ref<InputEventMouseButton> mb = event; mb.is_valid()) {
		Vector2 mpos = mb->get_position();
		if (is_over_hud(mpos)) {
			return;
		}

		if (mb->is_pressed() && !this->has_focus()) {
			this->grab_focus();
		}

		MouseButton btn = mb->get_button_index();
		Vector2i fb_pos = this->map_viewport_pos_to_fb(mpos);
		bool use_3d = this->render_3d_mode && this->world_3d != nullptr && this->last_phase == OpenTTDHostPhase::Running;
		bool over_ui = use_3d ? Godot3DIsPointOverUI(fb_pos.x, fb_pos.y) : true;

		if (use_3d) {
			if (btn == MOUSE_BUTTON_MIDDLE) {
				if (mb->is_pressed() && !over_ui) {
					this->mmb_dragging = true;
					this->mmb_last_pos = mpos;
					return;
				} else if (!mb->is_pressed() && this->mmb_dragging) {
					this->mmb_dragging = false;
					return;
				}
			}
			if (btn == MOUSE_BUTTON_LEFT && mb->is_alt_pressed() && mb->is_pressed() && !over_ui) {
				this->alt_orbit_dragging = true;
				this->alt_last_pos = mpos;
				return;
			}
			if (btn == MOUSE_BUTTON_LEFT && !mb->is_pressed() && this->alt_orbit_dragging) {
				this->alt_orbit_dragging = false;
				return;
			}
			if (btn == MOUSE_BUTTON_RIGHT && !over_ui) {
				if (mb->is_pressed()) {
					this->rmb_down = true;
					this->rmb_dragging = false;
					this->rmb_press_pos = mpos;
					this->rmb_last_pos = mpos;
					return;
				}
				bool was_drag = this->rmb_dragging;
				this->rmb_down = false;
				this->rmb_dragging = false;
				if (was_drag) {
					return;
				}
				this->world_3d->raycast_screen(to_subvp_pos(mpos));
				for (bool p : {true, false}) {
					GodotInputEvent ev;
					ev.type = GodotInputEvent::Type::MouseButton;
					ev.button = GodotMouseButton::Right;
					ev.pressed = p;
					ev.has_pos = true;
					ev.x = fb_pos.x;
					ev.y = fb_pos.y;
					ev.shift = mb->is_shift_pressed();
					ev.ctrl = mb->is_ctrl_pressed();
					ev.alt = mb->is_alt_pressed();
					ev.meta = mb->is_meta_pressed();
					GodotVideoPushInputEvent(std::move(ev));
				}
				return;
			}
		}

		if (btn == MOUSE_BUTTON_WHEEL_UP || btn == MOUSE_BUTTON_WHEEL_DOWN) {
			if (use_3d && !over_ui) {
				if (mb->is_pressed()) {
					float factor = std::clamp(mb->get_factor(), 0.35f, 3.0f);
					float zoom_mul = (btn == MOUSE_BUTTON_WHEEL_UP) ? std::pow(0.84f, factor) : std::pow(1.19f, factor);
					this->world_3d->zoom_camera(zoom_mul);
				}
				return;
			}
			if (mb->is_pressed()) {
				GodotInputEvent ev;
				ev.type = GodotInputEvent::Type::MouseWheel;
				ev.wheel_delta = (btn == MOUSE_BUTTON_WHEEL_UP) ? -1 : 1;
				GodotVideoPushInputEvent(std::move(ev));
			}
			return;
		}

		if (use_3d && !over_ui) {
			this->world_3d->raycast_screen(to_subvp_pos(mpos));
		}

		GodotMouseButton mapped;
		switch (btn) {
			case MOUSE_BUTTON_LEFT: mapped = GodotMouseButton::Left; break;
			case MOUSE_BUTTON_RIGHT: mapped = GodotMouseButton::Right; break;
			case MOUSE_BUTTON_MIDDLE: mapped = GodotMouseButton::Middle; break;
			case MOUSE_BUTTON_XBUTTON1: mapped = GodotMouseButton::X1; break;
			case MOUSE_BUTTON_XBUTTON2: mapped = GodotMouseButton::X2; break;
			default: return;
		}

		GodotInputEvent ev;
		ev.type = GodotInputEvent::Type::MouseButton;
		ev.button = mapped;
		ev.pressed = mb->is_pressed();
		ev.has_pos = true;
		ev.x = fb_pos.x;
		ev.y = fb_pos.y;
		ev.shift = mb->is_shift_pressed();
		ev.ctrl = mb->is_ctrl_pressed();
		ev.alt = mb->is_alt_pressed();
		ev.meta = mb->is_meta_pressed();
		GodotVideoPushInputEvent(std::move(ev));
		return;
	}

	if (Ref<InputEventPanGesture> pg = event; pg.is_valid()) {
		Viewport *vp = this->get_viewport();
		Vector2 mpos = (vp != nullptr) ? vp->get_mouse_position() : this->get_local_mouse_position();
		Vector2i fb_pos = this->map_viewport_pos_to_fb(mpos);
		if (this->render_3d_mode && this->world_3d != nullptr && this->last_phase == OpenTTDHostPhase::Running &&
		    !is_over_hud(mpos) && !Godot3DIsPointOverUI(fb_pos.x, fb_pos.y)) {
			Vector2 d = pg->get_delta();
			if (pg->is_ctrl_pressed() || pg->is_meta_pressed()) {
				float zoom_mul = std::clamp(1.0f + d.y * 0.12f, 0.72f, 1.38f);
				this->world_3d->zoom_camera(zoom_mul);
			} else if (pg->is_alt_pressed() || pg->is_shift_pressed()) {
				this->world_3d->orbit_camera(d.x * 2.5f, -d.y * 2.0f);
			} else {
				this->world_3d->pan_camera_screen(-d.x * 16.0f, -d.y * 16.0f);
			}
			return;
		}
		GodotInputEvent ev;
		ev.type = GodotInputEvent::Type::PanGesture;
		Vector2 d = pg->get_delta();
		ev.pan_dx = d.x * 5.0f;
		ev.pan_dy = d.y * 5.0f;
		GodotVideoPushInputEvent(std::move(ev));
		return;
	}

	if (Ref<InputEventMagnifyGesture> mg = event; mg.is_valid()) {
		Viewport *vp = this->get_viewport();
		Vector2 mpos = (vp != nullptr) ? vp->get_mouse_position() : this->get_local_mouse_position();
		Vector2i fb_pos = this->map_viewport_pos_to_fb(mpos);
		if (this->render_3d_mode && this->world_3d != nullptr && this->last_phase == OpenTTDHostPhase::Running &&
		    !is_over_hud(mpos) && !Godot3DIsPointOverUI(fb_pos.x, fb_pos.y)) {
			float f = mg->get_factor();
			if (f > 0.01f) {
				float z = std::clamp(1.0f - (f - 1.0f) * 3.0f, 0.70f, 1.42f);
				this->world_3d->zoom_camera(z);
			}
			return;
		}
		GodotInputEvent ev;
		ev.type = GodotInputEvent::Type::MagnifyGesture;
		ev.magnify_factor = mg->get_factor();
		GodotVideoPushInputEvent(std::move(ev));
		return;
	}

	if (Ref<InputEventKey> ke = event; ke.is_valid()) {
		if (ke->is_pressed() && !ke->is_echo() && ke->get_keycode() == KEY_F9) {
			this->toggle_render_3d_mode();
			if (Viewport *vp = this->get_viewport(); vp != nullptr) {
				vp->set_input_as_handled();
			}
			return;
		}
		if (this->render_3d_mode && !this->edit_box_focused && !ke->is_ctrl_pressed() && !ke->is_alt_pressed() && !ke->is_meta_pressed()) {
			Key kc = ke->get_keycode();
			if (kc == KEY_Q || kc == KEY_E || kc == KEY_R || kc == KEY_F ||
			    kc == KEY_LEFT || kc == KEY_RIGHT || kc == KEY_UP || kc == KEY_DOWN) {
				return;
			}
			if (kc == KEY_EQUAL || kc == KEY_PLUS || kc == KEY_KP_ADD) {
				if (ke->is_pressed() && this->world_3d != nullptr) {
					this->world_3d->zoom_camera(0.78f);
				}
				return;
			}
			if (kc == KEY_MINUS || kc == KEY_KP_SUBTRACT) {
				if (ke->is_pressed() && this->world_3d != nullptr) {
					this->world_3d->zoom_camera(1.28f);
				}
				return;
			}
		}

		GodotInputEvent ev;
		ev.type = GodotInputEvent::Type::KeyEvent;
		ev.pressed = ke->is_pressed();
		ev.is_echo = ke->is_echo();
		ev.shift = ke->is_shift_pressed();
		ev.ctrl = ke->is_ctrl_pressed();
		ev.alt = ke->is_alt_pressed();
		ev.meta = ke->is_meta_pressed();
		ev.unicode = static_cast<uint32_t>(ke->get_unicode());
		ev.key_id = map_godot_key(ke->get_keycode(), ev.dir_key, ev.is_tab);
		if (ev.unicode >= 32) {
			ev.text_utf8 = unicode_to_utf8(ev.unicode);
		}
		GodotVideoPushInputEvent(std::move(ev));
	}
}

void OpenTTDGame::_notification(int what) {
	if (Engine::get_singleton()->is_editor_hint()) return;

	if (what == NOTIFICATION_WM_CLOSE_REQUEST || what == NOTIFICATION_PREDELETE) {
		this->stop_game();
		return;
	}

	if (what == NOTIFICATION_WM_WINDOW_FOCUS_IN || what == NOTIFICATION_APPLICATION_FOCUS_IN) {
		this->window_focused = true;
		this->update_mouse_mode();
	} else if (what == NOTIFICATION_WM_WINDOW_FOCUS_OUT || what == NOTIFICATION_APPLICATION_FOCUS_OUT) {
		this->window_focused = false;
		this->update_mouse_mode(true);
	}
}

void OpenTTDGame::on_resized() {
	this->sync_viewport_size();
}

void OpenTTDGame::on_mouse_entered() {
	this->mouse_inside = true;
	this->update_mouse_mode();

	GodotInputEvent ev;
	ev.type = GodotInputEvent::Type::MouseEnterLeave;
	ev.inside = true;
	GodotVideoPushInputEvent(std::move(ev));
}

void OpenTTDGame::on_mouse_exited() {
	this->mouse_inside = false;
	this->update_mouse_mode();

	GodotInputEvent ev;
	ev.type = GodotInputEvent::Type::MouseEnterLeave;
	ev.inside = false;
	GodotVideoPushInputEvent(std::move(ev));
}

Vector2 OpenTTDGame::get_fb_scale() const {
	Vector2 ctrl_size = this->get_size();
	float sx = (this->fb_width > 0 && ctrl_size.x > 0.0f) ? (static_cast<float>(this->fb_width) / ctrl_size.x) : 1.0f;
	float sy = (this->fb_height > 0 && ctrl_size.y > 0.0f) ? (static_cast<float>(this->fb_height) / ctrl_size.y) : 1.0f;
	return Vector2(sx, sy);
}

Vector2i OpenTTDGame::map_viewport_pos_to_fb(const Vector2 &viewport_pos) const {
	Vector2 local_pos = this->get_global_transform_with_canvas().affine_inverse().xform(viewport_pos);
	Vector2 scale = this->get_fb_scale();
	int max_x = std::max(this->fb_width - 1, 0);
	int max_y = std::max(this->fb_height - 1, 0);
	int fx = std::clamp(static_cast<int>(std::round(local_pos.x * scale.x)), 0, max_x);
	int fy = std::clamp(static_cast<int>(std::round(local_pos.y * scale.y)), 0, max_y);
	return Vector2i(fx, fy);
}

void OpenTTDGame::update_mouse_mode(bool force_visible) {
	Input *inp = Input::get_singleton();
	if (inp == nullptr) return;

	if (force_visible || !this->window_focused || !this->is_running()) {
		inp->set_mouse_mode(Input::MOUSE_MODE_VISIBLE);
		return;
	}

	if (this->cursor_captured) {
		inp->set_mouse_mode(Input::MOUSE_MODE_CAPTURED);
	} else if (this->cursor_claimed && this->last_phase == OpenTTDHostPhase::Running && this->mouse_inside) {
		inp->set_mouse_mode(Input::MOUSE_MODE_HIDDEN);
	} else {
		inp->set_mouse_mode(Input::MOUSE_MODE_VISIBLE);
	}
}

void OpenTTDGame::set_data_dir(const String &dir) { this->data_dir = dir; }
String OpenTTDGame::get_data_dir() const { return this->data_dir; }

void OpenTTDGame::set_extra_args(const PackedStringArray &args) { this->extra_args = args; }
PackedStringArray OpenTTDGame::get_extra_args() const { return this->extra_args; }

void OpenTTDGame::set_use_hidpi(bool enabled) { this->use_hidpi = enabled; }
bool OpenTTDGame::get_use_hidpi() const { return this->use_hidpi; }

void OpenTTDGame::set_sample_rate(int hz) { this->sample_rate = std::max(hz, 8000); }
int OpenTTDGame::get_sample_rate() const { return this->sample_rate; }

void OpenTTDGame::set_auto_start(bool enabled) { this->auto_start = enabled; }
bool OpenTTDGame::get_auto_start() const { return this->auto_start; }

bool OpenTTDGame::is_running() const {
	return this->last_phase == OpenTTDHostPhase::Bootstrap || this->last_phase == OpenTTDHostPhase::Running;
}

void OpenTTDGame::set_render_3d_mode(bool enabled) {
	if (this->render_3d_mode == enabled) return;
	this->render_3d_mode = enabled;
	Godot3DSetEnabled(enabled);
	if (this->shader_material.is_valid()) {
		this->shader_material->set_shader_parameter("ui_overlay_mode", enabled);
	}
	if (this->world_3d != nullptr) {
		this->world_3d->set_visible(enabled);
	}
	this->emit_signal("render_mode_changed", enabled);
}

bool OpenTTDGame::is_render_3d_mode() const {
	return this->render_3d_mode;
}

void OpenTTDGame::toggle_render_3d_mode() {
	this->set_render_3d_mode(!this->render_3d_mode);
}

void OpenTTDGame::set_world_3d_node(Node *node) {
	this->world_3d = Object::cast_to<OpenTTDWorld3D>(node);
	if (this->world_3d != nullptr) {
		this->world_3d->set_visible(this->render_3d_mode);
	}
}

void OpenTTDGame::set_hud_control(Control *hud) {
	this->hud_control = hud;
}

bool OpenTTDGame::open_first_vehicle_window() {
	return Godot3DOpenFirstVehicleWindow();
}

bool OpenTTDGame::start_new_game(int climate, int seed) {
	return Godot3DStartNewGame(climate, static_cast<uint32_t>(seed));
}

void OpenTTDGame::sync_subviewport_uniforms() {
	if (this->shader_material.is_null() || this->world_3d == nullptr) return;
	float fw = (this->fb_width > 0) ? static_cast<float>(this->fb_width) : 1280.0f;
	float fh = (this->fb_height > 0) ? static_cast<float>(this->fb_height) : 800.0f;

	std::array<bool, GODOT_3D_MAX_SUBVIEWPORTS> seen{};
	const auto &active = this->world_3d->get_active_subviewports();
	for (const Godot3DSubViewportData &sv : active) {
		if (sv.slot < 1 || sv.slot > GODOT_3D_MAX_SUBVIEWPORTS) continue;
		seen[sv.slot - 1] = true;
		String idx_str = String::num_int64(sv.slot);
		Ref<Texture2D> tex = this->world_3d->get_subviewport_texture(sv.slot);
		if (tex.is_valid()) {
			this->shader_material->set_shader_parameter(String("subvp_tex_") + idx_str, tex);
		}
		Vector4 rect(
			static_cast<float>(sv.left) / fw,
			static_cast<float>(sv.top) / fh,
			static_cast<float>(sv.width) / fw,
			static_cast<float>(sv.height) / fh
		);
		this->shader_material->set_shader_parameter(String("subvp_rect_") + idx_str, rect);
		this->shader_material->set_shader_parameter(String("subvp_tint_") + idx_str, sv.shaded_grey ? 1.0f : 0.0f);
	}
	for (int i = 0; i < GODOT_3D_MAX_SUBVIEWPORTS; i++) {
		if (!seen[i]) {
			String idx_str = String::num_int64(i + 1);
			this->shader_material->set_shader_parameter(String("subvp_rect_") + idx_str, Vector4(0, 0, 0, 0));
			this->shader_material->set_shader_parameter(String("subvp_tint_") + idx_str, 0.0f);
		}
	}
}
