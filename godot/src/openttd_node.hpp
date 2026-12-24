#ifndef OPENTTD_GODOT_NODE_HPP
#define OPENTTD_GODOT_NODE_HPP

#include <godot_cpp/classes/audio_stream_generator.hpp>
#include <godot_cpp/classes/audio_stream_generator_playback.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include "godot_3d_bridge.h"
#include "godot_bridge.h"
#include "godot_host.h"

class OpenTTDWorld3D;

#include <vector>

class OpenTTDGame : public godot::Control {
	GDCLASS(OpenTTDGame, godot::Control);

protected:
	static void _bind_methods();

public:
	OpenTTDGame();
	~OpenTTDGame() override;

	void _ready() override;
	void _exit_tree() override;
	void _process(double delta) override;
	void _input(const godot::Ref<godot::InputEvent> &event) override;
	void _notification(int what);

	void start_game();
	void stop_game();
	void request_quit();
	void execute_console_command(const godot::String &command);

	void set_data_dir(const godot::String &dir);
	godot::String get_data_dir() const;

	void set_extra_args(const godot::PackedStringArray &args);
	godot::PackedStringArray get_extra_args() const;

	void set_use_hidpi(bool enabled);
	bool get_use_hidpi() const;

	void set_sample_rate(int hz);
	int get_sample_rate() const;

	void set_auto_start(bool enabled);
	bool get_auto_start() const;

	bool is_running() const;

	void set_render_3d_mode(bool enabled);
	bool is_render_3d_mode() const;
	void toggle_render_3d_mode();

	void set_world_3d_node(godot::Node *node);
	void set_hud_control(godot::Control *hud);
	void add_ui_overlay_control(godot::Control *ctrl);
	bool open_first_vehicle_window();
	bool start_new_game(int climate, int seed = 12345);
	godot::Array get_preset_maps() const;
	godot::Ref<godot::Image> get_preset_map_preview(const godot::String &preset_id) const;
	bool start_preset_map(const godot::String &preset_id, int start_year = 1990, int industry_density = 3);
	bool start_custom_new_game(int climate, int map_x_pow, int map_y_pow, int start_year, int industry_density, int seed = 0);
	godot::Dictionary get_menu_state() const;
	bool trigger_main_menu_action(const godot::String &action);
	void set_modern_menu_enabled(bool enabled);
	bool is_modern_menu_enabled() const;
	godot::Dictionary get_toolbar_state() const;
	bool trigger_toolbar_button(int widget_id);
	bool select_toolbar_dropdown(int result);
	void close_toolbar_dropdown();
	bool trigger_status_action(int action);

	godot::Dictionary get_saveload_state() const;
	bool saveload_click_item(int index, bool activate);
	bool saveload_go_home();
	bool saveload_set_sort(int mode);
	bool saveload_set_filter(const godot::String &filter);
	bool saveload_load_selected();
	int saveload_save(const godot::String &filename, bool force_overwrite);
	bool saveload_delete_selected();
	bool saveload_download_content();
	void saveload_close();

	godot::Dictionary get_finances_state() const;
	bool finances_borrow(bool max_amount = false);
	bool finances_repay(bool max_amount = false);
	bool finances_show_infrastructure();
	void finances_close();

	godot::Dictionary get_worldmap_state() const;
	godot::Ref<godot::Image> get_worldmap_image(int mode, int width, int height) const;
	void worldmap_set_mode(int mode);
	void worldmap_toggle_towns();
	void worldmap_close();

private:
	bool is_godot_text_input_focused() const;
	void sync_subviewport_uniforms();
	void setup_display_and_audio();
	void setup_callbacks();
	void update_framebuffer_textures();
	void pump_audio();
	void sync_viewport_size();
	void update_mouse_mode(bool force_visible = false);
	godot::Vector2 get_fb_scale() const;
	godot::Vector2i map_viewport_pos_to_fb(const godot::Vector2 &viewport_pos) const;
	float compute_ui_scale() const;
	godot::String resolve_data_directory() const;

	void on_resized();
	void on_mouse_entered();
	void on_mouse_exited();

	godot::String data_dir = "res://data";
	godot::PackedStringArray extra_args;
	bool use_hidpi = true;
	int sample_rate = 44100;
	bool auto_start = true;

	OpenTTDHostSession host;
	OpenTTDHostPhase last_phase = OpenTTDHostPhase::Uninitialized;

	godot::TextureRect *screen_rect = nullptr;
	godot::Ref<godot::ShaderMaterial> shader_material;
	godot::Ref<godot::Image> color_image;
	godot::Ref<godot::ImageTexture> color_texture;
	godot::Ref<godot::Image> anim_image;
	godot::Ref<godot::ImageTexture> anim_texture;
	godot::Ref<godot::Image> palette_image;
	godot::Ref<godot::ImageTexture> palette_texture;

	godot::PackedByteArray color_staging;
	godot::PackedByteArray anim_staging;
	godot::PackedByteArray palette_staging;

	godot::AudioStreamPlayer *audio_player = nullptr;
	godot::Ref<godot::AudioStreamGenerator> audio_generator;
	godot::Ref<godot::AudioStreamGeneratorPlayback> audio_playback;
	std::vector<float> audio_scratch;
	godot::PackedVector2Array audio_frames_buffer;

	int fb_width = 0;
	int fb_height = 0;
	int fb_blitter_mode = -1;
	int requested_width = 0;
	int requested_height = 0;
	float last_ui_scale = 1.0f;

	bool cursor_captured = false;
	bool cursor_claimed = false;
	bool mouse_inside = true;
	bool window_focused = true;
	bool edit_box_focused = false;

	bool render_3d_mode = true;
	bool modern_menu_active = false;
	bool toolbar_dropdown_open = false;
	OpenTTDWorld3D *world_3d = nullptr;
	godot::Control *hud_control = nullptr;
	std::vector<godot::Control *> ui_overlay_controls;

	bool lmb_pan_dragging = false;
	godot::Vector2 lmb_last_pos;

	bool rmb_down = false;
	bool rmb_dragging = false;
	godot::Vector2 rmb_press_pos;
	godot::Vector2 rmb_last_pos;

	bool mmb_dragging = false;
	godot::Vector2 mmb_last_pos;

	bool alt_orbit_dragging = false;
	godot::Vector2 alt_last_pos;
	bool metro_lmb_down = false;
};

#endif /* OPENTTD_GODOT_NODE_HPP */
