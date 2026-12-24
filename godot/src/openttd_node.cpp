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
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/text_edit.hpp>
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
	ClassDB::bind_method(D_METHOD("add_ui_overlay_control", "ctrl"), &OpenTTDGame::add_ui_overlay_control);
	ClassDB::bind_method(D_METHOD("open_first_vehicle_window"), &OpenTTDGame::open_first_vehicle_window);
	ClassDB::bind_method(D_METHOD("start_new_game", "climate", "seed"), &OpenTTDGame::start_new_game, DEFVAL(12345));
	ClassDB::bind_method(D_METHOD("get_preset_maps"), &OpenTTDGame::get_preset_maps);
	ClassDB::bind_method(D_METHOD("get_preset_map_preview", "preset_id"), &OpenTTDGame::get_preset_map_preview);
	ClassDB::bind_method(D_METHOD("start_preset_map", "preset_id", "start_year", "industry_density"), &OpenTTDGame::start_preset_map, DEFVAL(1990), DEFVAL(3));
	ClassDB::bind_method(D_METHOD("start_custom_new_game", "climate", "map_x_pow", "map_y_pow", "start_year", "industry_density", "seed"), &OpenTTDGame::start_custom_new_game, DEFVAL(0));
	ClassDB::bind_method(D_METHOD("get_menu_state"), &OpenTTDGame::get_menu_state);
	ClassDB::bind_method(D_METHOD("trigger_main_menu_action", "action"), &OpenTTDGame::trigger_main_menu_action);
	ClassDB::bind_method(D_METHOD("set_modern_menu_enabled", "enabled"), &OpenTTDGame::set_modern_menu_enabled);
	ClassDB::bind_method(D_METHOD("is_modern_menu_enabled"), &OpenTTDGame::is_modern_menu_enabled);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "modern_menu_enabled"), "set_modern_menu_enabled", "is_modern_menu_enabled");
	ClassDB::bind_method(D_METHOD("get_toolbar_state"), &OpenTTDGame::get_toolbar_state);
	ClassDB::bind_method(D_METHOD("trigger_toolbar_button", "widget_id"), &OpenTTDGame::trigger_toolbar_button);
	ClassDB::bind_method(D_METHOD("select_toolbar_dropdown", "result"), &OpenTTDGame::select_toolbar_dropdown);
	ClassDB::bind_method(D_METHOD("close_toolbar_dropdown"), &OpenTTDGame::close_toolbar_dropdown);
	ClassDB::bind_method(D_METHOD("trigger_status_action", "action"), &OpenTTDGame::trigger_status_action);

	ClassDB::bind_method(D_METHOD("get_saveload_state"), &OpenTTDGame::get_saveload_state);
	ClassDB::bind_method(D_METHOD("saveload_click_item", "index", "activate"), &OpenTTDGame::saveload_click_item);
	ClassDB::bind_method(D_METHOD("saveload_go_home"), &OpenTTDGame::saveload_go_home);
	ClassDB::bind_method(D_METHOD("saveload_set_sort", "mode"), &OpenTTDGame::saveload_set_sort);
	ClassDB::bind_method(D_METHOD("saveload_set_filter", "filter"), &OpenTTDGame::saveload_set_filter);
	ClassDB::bind_method(D_METHOD("saveload_load_selected"), &OpenTTDGame::saveload_load_selected);
	ClassDB::bind_method(D_METHOD("saveload_save", "filename", "force_overwrite"), &OpenTTDGame::saveload_save);
	ClassDB::bind_method(D_METHOD("saveload_delete_selected"), &OpenTTDGame::saveload_delete_selected);
	ClassDB::bind_method(D_METHOD("saveload_download_content"), &OpenTTDGame::saveload_download_content);
	ClassDB::bind_method(D_METHOD("saveload_close"), &OpenTTDGame::saveload_close);

	ClassDB::bind_method(D_METHOD("get_finances_state"), &OpenTTDGame::get_finances_state);
	ClassDB::bind_method(D_METHOD("finances_borrow", "max_amount"), &OpenTTDGame::finances_borrow, DEFVAL(false));
	ClassDB::bind_method(D_METHOD("finances_repay", "max_amount"), &OpenTTDGame::finances_repay, DEFVAL(false));
	ClassDB::bind_method(D_METHOD("finances_show_infrastructure"), &OpenTTDGame::finances_show_infrastructure);
	ClassDB::bind_method(D_METHOD("finances_close"), &OpenTTDGame::finances_close);

	ClassDB::bind_method(D_METHOD("get_worldmap_state"), &OpenTTDGame::get_worldmap_state);
	ClassDB::bind_method(D_METHOD("get_worldmap_image", "mode", "width", "height"), &OpenTTDGame::get_worldmap_image);
	ClassDB::bind_method(D_METHOD("worldmap_set_mode", "mode"), &OpenTTDGame::worldmap_set_mode);
	ClassDB::bind_method(D_METHOD("worldmap_toggle_towns"), &OpenTTDGame::worldmap_toggle_towns);
	ClassDB::bind_method(D_METHOD("worldmap_close"), &OpenTTDGame::worldmap_close);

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
	// 200 ms headroom prevents AudioStreamGenerator underruns/stutter during heavy frames
	this->audio_generator->set_buffer_length(0.20f);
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

	float ui_scale = this->compute_ui_scale();
	this->last_ui_scale = ui_scale;
	Godot3DSetUIScale(ui_scale);

	Vector2 sz = this->get_size();
	if (sz.x < 640.0f || sz.y < 480.0f) {
		if (Viewport *vp = this->get_viewport(); vp != nullptr) {
			Vector2 vp_sz = vp->get_visible_rect().size;
			if (vp_sz.x >= 640.0f && vp_sz.y >= 480.0f) {
				sz = vp_sz;
			}
		}
	}
	int w = (sz.x >= 640.0f) ? std::max(static_cast<int>(std::round(sz.x * ui_scale)), 640) : 1280;
	int h = (sz.y >= 480.0f) ? std::max(static_cast<int>(std::round(sz.y * ui_scale)), 480) : 800;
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

	if (this->last_phase == OpenTTDHostPhase::Running) {
		Godot3DMenuState ms;
		Godot3DGetMenuState(ms);
		bool now_menu = ms.in_title_menu && ms.modern_menu_enabled && !ms.has_modal_window;
		if (now_menu != this->modern_menu_active) {
			this->modern_menu_active = now_menu;
			if (now_menu) {
				GodotInputEvent leave_ev;
				leave_ev.type = GodotInputEvent::Type::MouseEnterLeave;
				leave_ev.inside = false;
				GodotVideoPushInputEvent(std::move(leave_ev));
				this->update_mouse_mode(true);
			} else {
				if (this->mouse_inside) {
					GodotInputEvent enter_ev;
					enter_ev.type = GodotInputEvent::Type::MouseEnterLeave;
					enter_ev.inside = true;
					GodotVideoPushInputEvent(std::move(enter_ev));
				}
				this->update_mouse_mode(false);
			}
		}
		if (!now_menu && ms.modern_menu_enabled) {
			Godot3DToolbarState tbs;
			Godot3DGetToolbarState(tbs);
			this->toolbar_dropdown_open = tbs.dropdown_open;
		} else {
			this->toolbar_dropdown_open = false;
		}
	} else {
		this->modern_menu_active = false;
		this->toolbar_dropdown_open = false;
	}

	if (this->render_3d_mode && this->world_3d != nullptr && this->last_phase == OpenTTDHostPhase::Running) {
		if (!this->edit_box_focused && !this->is_godot_text_input_focused() && this->window_focused) {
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
				if (this->modern_menu_active) {
					if (inp->is_key_pressed(KEY_A)) this->world_3d->pan_camera_relative(-pan_speed, 0.0f);
					if (inp->is_key_pressed(KEY_D)) this->world_3d->pan_camera_relative( pan_speed, 0.0f);
					if (inp->is_key_pressed(KEY_W)) this->world_3d->pan_camera_relative(0.0f,  pan_speed);
					if (inp->is_key_pressed(KEY_S)) this->world_3d->pan_camera_relative(0.0f, -pan_speed);
				}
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
	float ui_scale = this->compute_ui_scale();
	if (std::abs(ui_scale - this->last_ui_scale) > 0.01f) {
		this->last_ui_scale = ui_scale;
		Godot3DSetUIScale(ui_scale);
	}
	int w = std::max(static_cast<int>(std::round(sz.x * ui_scale)), 640);
	int h = std::max(static_cast<int>(std::round(sz.y * ui_scale)), 480);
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
	if (this->audio_player != nullptr && !this->audio_player->is_playing()) {
		this->audio_player->play();
		this->audio_playback = this->audio_player->get_stream_playback();
		if (this->audio_playback.is_null()) return;
	}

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

	auto is_over_godot_ui = [this](const Vector2 &vp_pos) -> bool {
		if (this->hud_control != nullptr && this->hud_control->is_visible_in_tree()) {
			if (this->hud_control->get_global_rect().has_point(vp_pos)) {
				return true;
			}
		}
		for (Control *ctrl : this->ui_overlay_controls) {
			if (ctrl != nullptr && ctrl->is_visible_in_tree() && ctrl->get_global_rect().has_point(vp_pos)) {
				return true;
			}
		}
		return false;
	};

	if (Ref<InputEventMouseMotion> mm = event; mm.is_valid()) {
		Vector2 mpos = mm->get_position();
		Vector2i fb_pos = this->map_viewport_pos_to_fb(mpos);
		bool over_ui_ctrl = is_over_godot_ui(mpos);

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
			if (this->modern_menu_active && this->lmb_pan_dragging) {
				Vector2 d = mpos - this->lmb_last_pos;
				this->lmb_last_pos = mpos;
				this->world_3d->pan_camera_screen(d.x, d.y);
				return;
			}

			if (over_ui_ctrl || this->modern_menu_active) {
				this->world_3d->clear_label_hover();
				this->update_mouse_mode(true);
				return;
			}
			this->update_mouse_mode(false);

			if (!Godot3DIsPointOverUI(fb_pos.x, fb_pos.y)) {
				if (this->world_3d->is_metro_tool_active()) {
					this->world_3d->clear_label_hover();
					this->world_3d->update_metro_hover(to_subvp_pos(mpos));
					return;
				}
				if (this->world_3d->is_underground_view()) {
					this->world_3d->update_metro_hover(to_subvp_pos(mpos));
				}
				this->world_3d->raycast_screen(to_subvp_pos(mpos));
			} else {
				this->world_3d->clear_label_hover();
			}
		} else if (over_ui_ctrl || this->modern_menu_active) {
			this->update_mouse_mode(true);
			return;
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
		MouseButton btn = mb->get_button_index();

		if (!mb->is_pressed()) {
			bool ended_drag = false;
			if (btn == MOUSE_BUTTON_MIDDLE && this->mmb_dragging) {
				this->mmb_dragging = false;
				ended_drag = true;
			}
			if (btn == MOUSE_BUTTON_LEFT && this->alt_orbit_dragging) {
				this->alt_orbit_dragging = false;
				ended_drag = true;
			}
			if (btn == MOUSE_BUTTON_LEFT && this->metro_lmb_down) {
				this->metro_lmb_down = false;
				if (this->world_3d != nullptr) {
					this->world_3d->handle_metro_mouse_button(to_subvp_pos(mpos), false);
				}
				ended_drag = true;
			}
			if (btn == MOUSE_BUTTON_LEFT && this->lmb_pan_dragging) {
				this->lmb_pan_dragging = false;
				ended_drag = true;
			}
			if (btn == MOUSE_BUTTON_RIGHT && this->rmb_down) {
				bool was_drag = this->rmb_dragging;
				this->rmb_down = false;
				this->rmb_dragging = false;
				if (was_drag || this->modern_menu_active) ended_drag = true;
			}
			if (ended_drag) return;
		}

		if (is_over_godot_ui(mpos)) {
			return;
		}

		if (this->toolbar_dropdown_open && mb->is_pressed() &&
		    (btn == MOUSE_BUTTON_LEFT || btn == MOUSE_BUTTON_RIGHT)) {
			Godot3DCloseToolbarDropdown();
			this->toolbar_dropdown_open = false;
			if (Viewport *vp = this->get_viewport(); vp != nullptr) {
				vp->set_input_as_handled();
			}
			return;
		}

		bool use_3d = this->render_3d_mode && this->world_3d != nullptr && this->last_phase == OpenTTDHostPhase::Running;

		if (this->modern_menu_active) {
			if (use_3d) {
				if (btn == MOUSE_BUTTON_MIDDLE && mb->is_pressed()) {
					this->mmb_dragging = true;
					this->mmb_last_pos = mpos;
					return;
				}
				if (btn == MOUSE_BUTTON_LEFT && mb->is_pressed()) {
					if (mb->is_alt_pressed()) {
						this->alt_orbit_dragging = true;
						this->alt_last_pos = mpos;
					} else {
						this->lmb_pan_dragging = true;
						this->lmb_last_pos = mpos;
					}
					return;
				}
				if (btn == MOUSE_BUTTON_RIGHT && mb->is_pressed()) {
					this->rmb_down = true;
					this->rmb_dragging = true;
					this->rmb_press_pos = mpos;
					this->rmb_last_pos = mpos;
					return;
				}
				if ((btn == MOUSE_BUTTON_WHEEL_UP || btn == MOUSE_BUTTON_WHEEL_DOWN) && mb->is_pressed()) {
					float factor = std::clamp(mb->get_factor(), 0.35f, 3.0f);
					float zoom_mul = (btn == MOUSE_BUTTON_WHEEL_UP) ? std::pow(0.84f, factor) : std::pow(1.19f, factor);
					this->world_3d->zoom_camera(zoom_mul);
					return;
				}
			}
			return;
		}

		if (mb->is_pressed() && !this->has_focus()) {
			this->grab_focus();
		}

		Vector2i fb_pos = this->map_viewport_pos_to_fb(mpos);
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
				if (this->world_3d->is_metro_tool_active()) {
					this->world_3d->clear_metro_tools();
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

		if (use_3d && !over_ui && btn == MOUSE_BUTTON_LEFT && mb->is_pressed() && !mb->is_alt_pressed()) {
			if (this->world_3d->is_metro_tool_active()) {
				this->metro_lmb_down = true;
				this->world_3d->handle_metro_mouse_button(to_subvp_pos(mpos), true);
				return;
			}
			if (this->world_3d->is_underground_view()) {
				if (this->world_3d->try_click_metro_train(to_subvp_pos(mpos))) return;
				if (this->world_3d->try_click_metro_depot(to_subvp_pos(mpos))) return;
			}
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
		    !is_over_godot_ui(mpos) && !Godot3DIsPointOverUI(fb_pos.x, fb_pos.y)) {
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
		if (this->modern_menu_active || is_over_godot_ui(mpos)) {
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
		    !is_over_godot_ui(mpos) && !Godot3DIsPointOverUI(fb_pos.x, fb_pos.y)) {
			float f = mg->get_factor();
			if (f > 0.01f) {
				float z = std::clamp(1.0f - (f - 1.0f) * 3.0f, 0.70f, 1.42f);
				this->world_3d->zoom_camera(z);
			}
			return;
		}
		if (this->modern_menu_active || is_over_godot_ui(mpos)) {
			return;
		}
		GodotInputEvent ev;
		ev.type = GodotInputEvent::Type::MagnifyGesture;
		ev.magnify_factor = mg->get_factor();
		GodotVideoPushInputEvent(std::move(ev));
		return;
	}

	if (Ref<InputEventKey> ke = event; ke.is_valid()) {
		if (this->is_godot_text_input_focused()) {
			return;
		}
		if (ke->is_pressed() && !ke->is_echo() && ke->get_keycode() == KEY_F9) {
			this->toggle_render_3d_mode();
			if (Viewport *vp = this->get_viewport(); vp != nullptr) {
				vp->set_input_as_handled();
			}
			return;
		}
		if (this->modern_menu_active) {
			if (this->render_3d_mode && this->world_3d != nullptr && ke->is_pressed()) {
				Key kc = ke->get_keycode();
				if (kc == KEY_EQUAL || kc == KEY_PLUS || kc == KEY_KP_ADD) {
					this->world_3d->zoom_camera(0.78f);
					return;
				}
				if (kc == KEY_MINUS || kc == KEY_KP_SUBTRACT) {
					this->world_3d->zoom_camera(1.28f);
					return;
				}
			}
			return;
		}
		if (this->toolbar_dropdown_open && ke->is_pressed() && ke->get_keycode() == KEY_ESCAPE) {
			Godot3DCloseToolbarDropdown();
			this->toolbar_dropdown_open = false;
			if (Viewport *vp = this->get_viewport(); vp != nullptr) {
				vp->set_input_as_handled();
			}
			return;
		}
		if (this->render_3d_mode && !this->edit_box_focused && !ke->is_ctrl_pressed() && !ke->is_alt_pressed() && !ke->is_meta_pressed()) {
			Key kc = ke->get_keycode();
			if (ke->is_pressed() && !ke->is_echo() && this->world_3d != nullptr) {
				if (kc == KEY_U) {
					this->world_3d->set_underground_view(!this->world_3d->is_underground_view(), this->world_3d->get_underground_level());
					if (Viewport *vp = this->get_viewport(); vp != nullptr) vp->set_input_as_handled();
					return;
				}
				if ((kc == KEY_BRACKETLEFT || kc == KEY_BRACKETRIGHT) && this->world_3d->is_underground_view()) {
					int cur = this->world_3d->get_underground_level();
					static constexpr int kLevels[3] = {0, 1, -1};
					int idx = (cur == 1) ? 1 : ((cur == -1) ? 2 : 0);
					idx = (kc == KEY_BRACKETRIGHT) ? ((idx + 1) % 3) : ((idx + 2) % 3);
					this->world_3d->set_underground_view(true, kLevels[idx]);
					if (Viewport *vp = this->get_viewport(); vp != nullptr) vp->set_input_as_handled();
					return;
				}
				if (kc == KEY_ESCAPE && this->world_3d->is_metro_tool_active()) {
					this->world_3d->clear_metro_tools();
					if (Viewport *vp = this->get_viewport(); vp != nullptr) vp->set_input_as_handled();
					return;
				}
			}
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

	if (this->modern_menu_active) {
		return;
	}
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

float OpenTTDGame::compute_ui_scale() const {
	if (!this->use_hidpi) return 1.0f;
	Viewport *vp = this->get_viewport();
	Window *win = Object::cast_to<Window>(vp);
	if (vp != nullptr && win != nullptr) {
		Vector2 logical_vp = vp->get_visible_rect().size;
		Vector2i phys = win->get_size();
		if (phys.x > 0 && phys.y > 0 && logical_vp.x > 10.0f && logical_vp.y > 10.0f) {
			float sx = static_cast<float>(phys.x) / logical_vp.x;
			float sy = static_cast<float>(phys.y) / logical_vp.y;
			return std::clamp(std::min(sx, sy), 1.0f, 3.0f);
		}
	}
	return 1.0f;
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

	if (force_visible || this->modern_menu_active || !this->window_focused || !this->is_running()) {
		inp->set_mouse_mode(Input::MOUSE_MODE_VISIBLE);
		return;
	}

	if (this->cursor_captured) {
		inp->set_mouse_mode(Input::MOUSE_MODE_CAPTURED);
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

void OpenTTDGame::add_ui_overlay_control(Control *ctrl) {
	if (ctrl == nullptr) return;
	if (std::find(this->ui_overlay_controls.begin(), this->ui_overlay_controls.end(), ctrl) == this->ui_overlay_controls.end()) {
		this->ui_overlay_controls.push_back(ctrl);
	}
}

bool OpenTTDGame::open_first_vehicle_window() {
	return Godot3DOpenFirstVehicleWindow();
}

bool OpenTTDGame::start_new_game(int climate, int seed) {
	return Godot3DStartNewGame(climate, static_cast<uint32_t>(seed));
}

Array OpenTTDGame::get_preset_maps() const {
	Array arr;
	std::vector<Godot3DPresetMapInfo> list;
	Godot3DGetPresetMaps(list);
	for (const auto &info : list) {
		Dictionary d;
		d["id"] = String::utf8(info.id.c_str());
		d["name"] = String::utf8(info.name.c_str());
		d["subtitle"] = String::utf8(info.subtitle.c_str());
		d["description"] = String::utf8(info.description.c_str());
		d["size_x"] = info.size_x;
		d["size_y"] = info.size_y;
		d["default_year"] = info.default_year;
		d["available"] = info.available;
		arr.push_back(d);
	}
	return arr;
}

Ref<Image> OpenTTDGame::get_preset_map_preview(const String &preset_id) const {
	std::vector<uint8_t> rgba;
	int32_t w = 0, h = 0;
	CharString cs = preset_id.utf8();
	if (!Godot3DGetPresetMapPreviewRGBA(std::string(cs.get_data()), w, h, rgba) || w <= 0 || h <= 0) {
		return Ref<Image>();
	}
	PackedByteArray pba;
	pba.resize(static_cast<int64_t>(rgba.size()));
	std::copy(rgba.begin(), rgba.end(), pba.ptrw());
	return Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, pba);
}

bool OpenTTDGame::start_preset_map(const String &preset_id, int start_year, int industry_density) {
	CharString cs = preset_id.utf8();
	return Godot3DStartPresetMap(std::string(cs.get_data()), start_year, industry_density);
}

bool OpenTTDGame::start_custom_new_game(int climate, int map_x_pow, int map_y_pow, int start_year, int industry_density, int seed) {
	return Godot3DStartCustomNewGame(climate, map_x_pow, map_y_pow, start_year, industry_density, static_cast<uint32_t>(seed));
}

Dictionary OpenTTDGame::get_menu_state() const {
	Dictionary d;
	if (!this->is_running()) {
		d["in_title_menu"] = false;
		d["has_modal_window"] = false;
		d["modern_menu_enabled"] = Godot3DIsModernMenuEnabled();
		d["show_modern_menu"] = false;
		d["network_available"] = false;
		d["version"] = String("");
		return d;
	}
	Godot3DMenuState st;
	Godot3DGetMenuState(st);
	d["in_title_menu"] = st.in_title_menu;
	d["has_modal_window"] = st.has_modal_window;
	d["modern_menu_enabled"] = st.modern_menu_enabled;
	d["show_modern_menu"] = st.in_title_menu && st.modern_menu_enabled && !st.has_modal_window;
	d["network_available"] = st.network_available;
	d["version"] = String::utf8(st.version.c_str());
	return d;
}

bool OpenTTDGame::trigger_main_menu_action(const String &action) {
	if (!this->is_running()) return false;
	if (action == "new_game") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::NewGame);
	if (action == "quick_new_game") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::QuickNewGame);
	if (action == "load_game") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::LoadGame);
	if (action == "play_scenario") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::PlayScenario);
	if (action == "play_heightmap") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::PlayHeightmap);
	if (action == "multiplayer") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::Multiplayer);
	if (action == "game_options") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::GameOptions);
	if (action == "online_content") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::OnlineContent);
	if (action == "scenario_editor") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::ScenarioEditor);
	if (action == "highscore") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::Highscore);
	if (action == "help") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::Help);
	if (action == "exit") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::Exit);
	if (action == "close_modals") return Godot3DTriggerMainMenuAction(Godot3DMenuAction::CloseModals);
	return false;
}

void OpenTTDGame::set_modern_menu_enabled(bool enabled) {
	Godot3DSetModernMenuEnabled(enabled);
}

bool OpenTTDGame::is_modern_menu_enabled() const {
	return Godot3DIsModernMenuEnabled();
}

Dictionary OpenTTDGame::get_toolbar_state() const {
	Dictionary d;
	if (!this->is_running()) {
		d["active"] = false;
		return d;
	}
	Godot3DToolbarState st;
	Godot3DGetToolbarState(st);
	d["active"] = st.active;
	d["is_editor"] = st.is_editor;
	d["is_paused"] = st.is_paused;
	d["is_fast_forward"] = st.is_fast_forward;
	d["pause_disabled"] = st.pause_disabled;
	d["ff_disabled"] = st.ff_disabled;
	d["build_disabled"] = st.build_disabled;
	d["companies_empty"] = st.companies_empty;
	d["goals_empty"] = st.goals_empty;
	d["story_empty"] = st.story_empty;
	d["has_trams"] = st.has_trams;
	d["date_text"] = String::utf8(st.date_text.c_str());
	d["money_text"] = String::utf8(st.money_text.c_str());
	d["status_text"] = String::utf8(st.status_text.c_str());
	d["has_unread_news"] = st.has_unread_news;
	d["dropdown_open"] = st.dropdown_open;
	d["dropdown_widget"] = st.dropdown_widget;
	d["dropdown_selected"] = st.dropdown_selected;

	Array items;
	for (const Godot3DDropdownItem &di : st.dropdown_items) {
		Dictionary item_d;
		item_d["text"] = String::utf8(di.text.c_str());
		item_d["result"] = di.result;
		item_d["is_divider"] = di.is_divider;
		item_d["check_state"] = static_cast<int>(di.check_state);
		item_d["indent"] = static_cast<int>(di.indent);
		item_d["disabled"] = di.disabled;
		item_d["shaded"] = di.shaded;
		items.append(item_d);
	}
	d["dropdown_items"] = items;
	return d;
}

bool OpenTTDGame::trigger_toolbar_button(int widget_id) {
	if (!this->is_running()) return false;
	return Godot3DTriggerToolbarButton(widget_id);
}

bool OpenTTDGame::select_toolbar_dropdown(int result) {
	if (!this->is_running()) return false;
	return Godot3DSelectToolbarDropdown(result);
}

void OpenTTDGame::close_toolbar_dropdown() {
	if (!this->is_running()) return;
	Godot3DCloseToolbarDropdown();
	this->toolbar_dropdown_open = false;
}

bool OpenTTDGame::trigger_status_action(int action) {
	if (!this->is_running()) return false;
	return Godot3DTriggerStatusAction(action);
}

bool OpenTTDGame::is_godot_text_input_focused() const {
	Viewport *vp = this->get_viewport();
	if (vp == nullptr) return false;
	Control *focus = vp->gui_get_focus_owner();
	if (focus == nullptr) return false;
	return Object::cast_to<LineEdit>(focus) != nullptr || Object::cast_to<TextEdit>(focus) != nullptr;
}

Dictionary OpenTTDGame::get_saveload_state() const {
	Dictionary d;
	if (!this->is_running()) {
		d["open"] = false;
		return d;
	}
	Godot3DSaveLoadState st;
	Godot3DGetSaveLoadState(st);
	d["open"] = st.open;
	if (!st.open) return d;

	d["is_save"] = st.is_save;
	d["file_type"] = st.file_type;
	d["caption"] = String::utf8(st.caption.c_str());
	d["current_path"] = String::utf8(st.current_path.c_str());
	d["free_space_text"] = String::utf8(st.free_space_text.c_str());
	d["filename"] = String::utf8(st.filename.c_str());
	d["filter_text"] = String::utf8(st.filter_text.c_str());
	d["sort_mode"] = st.sort_mode;
	d["sort_ascending"] = st.sort_ascending;
	d["selected_index"] = st.selected_index;
	d["can_load"] = st.can_load;
	d["can_delete"] = st.can_delete;
	d["can_download_content"] = st.can_download_content;
	d["has_details"] = st.has_details;
	d["checkable"] = st.checkable;
	d["has_error"] = st.has_error;
	d["error_text"] = String::utf8(st.error_text.c_str());
	d["map_size_text"] = String::utf8(st.map_size_text.c_str());
	d["climate_text"] = String::utf8(st.climate_text.c_str());
	d["start_date_text"] = String::utf8(st.start_date_text.c_str());
	d["current_date_text"] = String::utf8(st.current_date_text.c_str());
	d["grf_status_text"] = String::utf8(st.grf_status_text.c_str());

	Array companies;
	for (const std::string &cs : st.companies) {
		companies.append(String::utf8(cs.c_str()));
	}
	d["companies"] = companies;

	Array items;
	for (const Godot3DSaveLoadItem &it : st.items) {
		Dictionary idict;
		idict["title"] = String::utf8(it.title.c_str());
		idict["name"] = String::utf8(it.name.c_str());
		idict["kind"] = static_cast<int>(it.kind);
		idict["mtime"] = static_cast<int64_t>(it.mtime);
		idict["is_selected"] = it.is_selected;
		items.append(idict);
	}
	d["items"] = items;
	return d;
}

bool OpenTTDGame::saveload_click_item(int index, bool activate) {
	if (!this->is_running()) return false;
	return Godot3DSaveLoadClickItem(index, activate);
}

bool OpenTTDGame::saveload_go_home() {
	if (!this->is_running()) return false;
	return Godot3DSaveLoadGoHome();
}

bool OpenTTDGame::saveload_set_sort(int mode) {
	if (!this->is_running()) return false;
	return Godot3DSaveLoadSetSort(mode);
}

bool OpenTTDGame::saveload_set_filter(const String &filter) {
	if (!this->is_running()) return false;
	CharString utf8 = filter.utf8();
	return Godot3DSaveLoadSetFilter(utf8.get_data() ? std::string(utf8.get_data()) : std::string());
}

bool OpenTTDGame::saveload_load_selected() {
	if (!this->is_running()) return false;
	return Godot3DSaveLoadLoadSelected();
}

int OpenTTDGame::saveload_save(const String &filename, bool force_overwrite) {
	if (!this->is_running()) return 0;
	CharString utf8 = filename.utf8();
	return Godot3DSaveLoadSave(utf8.get_data() ? std::string(utf8.get_data()) : std::string(), force_overwrite);
}

bool OpenTTDGame::saveload_delete_selected() {
	if (!this->is_running()) return false;
	return Godot3DSaveLoadDeleteSelected();
}

bool OpenTTDGame::saveload_download_content() {
	if (!this->is_running()) return false;
	return Godot3DSaveLoadDownloadContent();
}

void OpenTTDGame::saveload_close() {
	if (!this->is_running()) return;
	Godot3DSaveLoadClose();
}

Dictionary OpenTTDGame::get_finances_state() const {
	Dictionary d;
	if (!this->is_running()) {
		d["open"] = false;
		return d;
	}
	Godot3DFinancesState st;
	Godot3DGetFinancesState(st);
	d["open"] = st.open;
	if (!st.open) return d;

	d["company_id"] = st.company_id;
	d["is_local_company"] = st.is_local_company;
	d["company_name"] = String::utf8(st.company_name.c_str());
	uint32_t rgb = st.company_colour_rgb;
	d["company_color"] = Color(
		static_cast<float>((rgb >> 16) & 0xFF) / 255.0f,
		static_cast<float>((rgb >> 8) & 0xFF) / 255.0f,
		static_cast<float>(rgb & 0xFF) / 255.0f,
		1.0f
	);
	d["period_caption"] = String::utf8(st.period_caption.c_str());

	Array years;
	for (const std::string &yh : st.year_headers) {
		years.append(String::utf8(yh.c_str()));
	}
	d["year_headers"] = years;

	Array rows;
	for (const Godot3DFinancesRow &r : st.rows) {
		Dictionary rd;
		rd["label"] = String::utf8(r.label.c_str());
		rd["row_kind"] = static_cast<int>(r.row_kind);
		Array vals;
		Array fmts;
		for (int i = 0; i < 3; ++i) {
			vals.append(r.values[i]);
			fmts.append(String::utf8(r.formatted[i].c_str()));
		}
		rd["values"] = vals;
		rd["formatted"] = fmts;
		rows.append(rd);
	}
	d["rows"] = rows;

	d["own_funds"] = st.own_funds;
	d["own_funds_text"] = String::utf8(st.own_funds_text.c_str());
	d["current_loan"] = st.current_loan;
	d["current_loan_text"] = String::utf8(st.current_loan_text.c_str());
	d["bank_balance"] = st.bank_balance;
	d["bank_balance_text"] = String::utf8(st.bank_balance_text.c_str());
	d["max_loan"] = st.max_loan;
	d["max_loan_text"] = String::utf8(st.max_loan_text.c_str());
	d["interest_rate_text"] = String::utf8(st.interest_rate_text.c_str());
	d["borrow_btn_text"] = String::utf8(st.borrow_btn_text.c_str());
	d["repay_btn_text"] = String::utf8(st.repay_btn_text.c_str());
	d["can_borrow"] = st.can_borrow;
	d["can_repay"] = st.can_repay;
	return d;
}

bool OpenTTDGame::finances_borrow(bool max_amount) {
	if (!this->is_running()) return false;
	return Godot3DFinancesBorrow(max_amount);
}

bool OpenTTDGame::finances_repay(bool max_amount) {
	if (!this->is_running()) return false;
	return Godot3DFinancesRepay(max_amount);
}

bool OpenTTDGame::finances_show_infrastructure() {
	if (!this->is_running()) return false;
	return Godot3DFinancesShowInfrastructure();
}

void OpenTTDGame::finances_close() {
	if (!this->is_running()) return;
	Godot3DFinancesClose();
}

Dictionary OpenTTDGame::get_worldmap_state() const {
	Dictionary d;
	if (!this->is_running()) {
		d["open"] = false;
		return d;
	}
	Godot3DWorldMapState st;
	Godot3DGetWorldMapState(st);
	d["open"] = st.open;
	if (!st.open) return d;

	d["map_size_x"] = st.map_size_x;
	d["map_size_y"] = st.map_size_y;
	d["mode"] = st.mode;
	d["show_towns"] = st.show_towns;

	Array leg;
	for (const Godot3DWorldMapLegendItem &li : st.legend) {
		Dictionary ld;
		ld["label"] = String::utf8(li.label.c_str());
		uint32_t rgb = li.colour_rgb;
		ld["color"] = Color(
			static_cast<float>((rgb >> 16) & 0xFF) / 255.0f,
			static_cast<float>((rgb >> 8) & 0xFF) / 255.0f,
			static_cast<float>(rgb & 0xFF) / 255.0f,
			1.0f
		);
		leg.append(ld);
	}
	d["legend"] = leg;

	Array towns;
	for (const Godot3DWorldMapTown &tm : st.towns) {
		Dictionary td;
		td["name"] = String::utf8(tm.name.c_str());
		td["u"] = tm.u;
		td["v"] = tm.v;
		td["population"] = static_cast<int>(tm.population);
		towns.append(td);
	}
	d["towns"] = towns;
	return d;
}

Ref<Image> OpenTTDGame::get_worldmap_image(int mode, int width, int height) const {
	if (!this->is_running()) return Ref<Image>();
	int w = std::clamp(width, 64, 1024);
	int h = std::clamp(height, 64, 1024);
	std::vector<uint8_t> rgba;
	if (!Godot3DRenderWorldMapRGBA(mode, w, h, rgba)) {
		return Ref<Image>();
	}
	PackedByteArray bytes;
	bytes.resize(static_cast<int64_t>(rgba.size()));
	std::memcpy(bytes.ptrw(), rgba.data(), rgba.size());
	return Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, bytes);
}

void OpenTTDGame::worldmap_set_mode(int mode) {
	if (!this->is_running()) return;
	Godot3DWorldMapSetMode(mode);
}

void OpenTTDGame::worldmap_toggle_towns() {
	if (!this->is_running()) return;
	Godot3DWorldMapToggleTowns();
}

void OpenTTDGame::worldmap_close() {
	if (!this->is_running()) return;
	Godot3DWorldMapClose();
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
