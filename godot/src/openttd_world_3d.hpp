#ifndef OPENTTD_WORLD_3D_HPP
#define OPENTTD_WORLD_3D_HPP

#include "../../src/godot_3d_bridge.h"

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/procedural_sky_material.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/classes/system_font.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class OpenTTDWorld3D : public godot::Node3D {
	GDCLASS(OpenTTDWorld3D, godot::Node3D)

public:
	static constexpr int CHUNK_SIZE = 16;
	static constexpr float HEIGHT_SCALE = 0.5f;

	OpenTTDWorld3D() = default;
	~OpenTTDWorld3D() override = default;

	void _ready() override;

	void sync_from_openttd(double delta);

	void orbit_camera(float delta_yaw_deg, float delta_pitch_deg);
	void rotate_camera_step(float step_deg);
	void pan_camera_screen(float delta_x_px, float delta_y_px);
	void pan_camera_relative(float right_tiles, float forward_tiles);
	void zoom_camera(float factor);
	void set_camera_preset(const godot::String &preset);
	void set_camera_angles(float yaw_deg, float pitch_deg, float distance);
	void jump_to_tile(int tx, int ty);

	godot::Dictionary get_camera_angles() const;
	godot::Dictionary raycast_screen(const godot::Vector2 &screen_pos);
	void clear_label_hover();
	godot::Array get_visible_labels() const;
	bool is_town_view_open(int town_id = -1) const;
	godot::Dictionary get_stats() const;
	godot::Array get_industries() const;
	godot::Array get_transport_samples() const;
	godot::Array get_house_samples() const;
	godot::Array get_water_samples() const;
	godot::Array get_text_effects() const;
	godot::Array get_vehicle_samples() const;
	void spawn_wagon_showcase_at(int tx, int ty);
	void spawn_aircraft_showcase_at(int tx, int ty);
	void spawn_truck_showcase_at(int tx, int ty);
	void spawn_tram_showcase_at(int tx, int ty);
	void spawn_hq_showcase_at(int tx, int ty);
	godot::Dictionary setup_urbanist_demo();
	int open_urbanist_window(int mode, int arg1, int arg2);
	godot::Dictionary get_tile_info(int tx, int ty) const;
	bool is_world_ready() const { return this->meta.has_valid_map; }
	void set_season_override(float phase);
	float get_season_phase() const;
	godot::String get_season_name() const;

	/* Underground Metro 3D View, Builder Tools & API */
	void set_underground_view(bool enabled, int active_level = 0);
	bool is_underground_view() const { return this->underground_view_enabled; }
	int get_underground_level() const { return this->underground_active_level; }
	void set_metro_tool(int tool, int axis = 0, int length = 2, int dir = 0);
	int get_metro_tool() const { return this->metro_tool; }
	bool is_metro_tool_active() const { return this->metro_tool != 0 || this->metro_pick_line_id > 0; }
	void set_metro_pick_line(int line_id);
	int get_metro_pick_line() const { return this->metro_pick_line_id; }
	void clear_metro_tools();
	godot::Dictionary raycast_metro_tile(const godot::Vector2 &screen_pos, int level = -1) const;
	godot::Dictionary raycast_metro_depot(const godot::Vector2 &screen_pos) const;
	bool try_click_metro_depot(const godot::Vector2 &screen_pos);
	godot::Vector2 project_metro_tile_to_screen(int tx, int ty, int level) const;
	int raycast_metro_train(const godot::Vector2 &screen_pos) const;
	bool try_click_metro_train(const godot::Vector2 &screen_pos);
	godot::Vector2 project_metro_train_to_screen(int train_id) const;
	godot::Dictionary get_metro_train_info(int train_id) const;
	bool metro_toggle_train_stopped(int train_id);
	bool metro_reverse_train(int train_id);
	bool metro_rename_train(int train_id, const godot::String &name);
	bool jump_to_metro_train(int train_id);
	void set_follow_metro_train(int train_id);
	int get_follow_metro_train() const { return this->follow_metro_train_id; }
	void set_metro_preview_train(int train_id);
	godot::Ref<godot::Texture2D> get_metro_preview_texture() const;
	void update_metro_hover(const godot::Vector2 &screen_pos);
	bool handle_metro_mouse_button(const godot::Vector2 &screen_pos, bool pressed);
	void update_metro_preview();

	godot::Array get_metro_lines() const;
	godot::Array get_metro_catalog() const;
	godot::Array get_metro_trains() const;
	int get_metro_station_at_tile(int tx, int ty, int level = -1) const;
	bool metro_build_tunnel(int x0, int y0, int x1, int y1, int level);
	bool metro_build_station(int tx, int ty, int level, int axis, int length);
	bool metro_build_ramp(int tx, int ty, int dir);
	bool metro_build_depot(int tx, int ty, int level, int dir);
	bool metro_demolish(int tx, int ty, int level);
	int metro_create_line(const godot::String &name, int color_index);
	bool metro_delete_line(int line_id);
	bool metro_add_line_stop(int line_id, int station_id);
	bool metro_remove_line_stop(int line_id, int stop_idx);
	bool metro_toggle_line_loop(int line_id);
	bool metro_set_line_color(int line_id, int color_index);
	int metro_buy_train(int line_id, int model);
	bool metro_sell_train(int train_id);
	godot::String get_last_metro_error() const { return this->last_metro_error; }

	const std::vector<Godot3DSubViewportData> &get_active_subviewports() const { return this->active_subviewports; }
	godot::Ref<godot::Texture2D> get_subviewport_texture(int slot) const;
	int get_active_subviewport_count() const { return static_cast<int>(this->active_subviewports.size()); }

protected:
	static void _bind_methods();

private:
	struct ChunkEntry {
		int cx = 0;
		int cy = 0;
		uint64_t hash = 0;
		uint32_t last_seen_frame = 0;
		godot::Node3D *root = nullptr;
		godot::MeshInstance3D *terrain_mesh = nullptr;
		godot::MeshInstance3D *water_mesh = nullptr;
		godot::MeshInstance3D *building_mesh = nullptr;
		godot::MeshInstance3D *metro_l1_mesh = nullptr;
		godot::MeshInstance3D *metro_l2_mesh = nullptr;
		std::vector<Godot3DTileData> tiles;
	};

	struct VehicleSmoothed {
		godot::Vector3 pos;
		float yaw_rad = 0.0f;
		float pitch_rad = 0.0f;
		uint32_t last_frame = 0;
	};

	struct SubViewportSlot {
		godot::SubViewport *vp = nullptr;
		godot::Camera3D *cam = nullptr;
		godot::Vector3 smooth_target;
		bool has_smooth = false;
	};

	struct VisibleLabelHit {
		godot::Rect2 rect;
		Godot3DLabelData::Kind kind = Godot3DLabelData::Kind::Town;
		int32_t entity_id = -1;
		float cam_dist_sq = 0.0f;
		std::string text;
	};

	static uint64_t MakeChunkKey(int cx, int cy);
	void SetupEnvironmentAndLights();
	void SetupMaterials();
	void SetupVehicleMultiMeshes();
	void SetupSubViewports();
	void SetupSelectionHighlight();
	void UpdateClimateVisuals(Godot3DClimate climate);
	void UpdateSeasonVisuals(double delta);
	void RebuildOceanSkirt();

	void ClearAllChunks();
	void UpdateChunksAroundCamera();
	void RebuildChunk(ChunkEntry &chunk);

	void UpdateVehicles(double delta);
	void UpdateSubViewports(double delta);
	void UpdateSelectionHighlight();
	void UpdateFloatingLabels();
	void UpdateCameraTransform(double delta);

	bool RayIntersectVehicle(const godot::Vector3 &origin, const godot::Vector3 &dir, int32_t &out_id, godot::Vector3 &out_hit, float &best_t) const;
	bool RayIntersectTerrain(const godot::Vector3 &origin, const godot::Vector3 &dir, godot::Vector3 &out_hit) const;
	float SampleHeightAt(float gx, float gz) const;

	godot::WorldEnvironment *world_env = nullptr;
	godot::Ref<godot::Environment> env_res;
	godot::Ref<godot::ShaderMaterial> sky_mat;
	godot::Ref<godot::ImageTexture> surface_detail_tex;
	godot::Ref<godot::ImageTexture> water_normal_tex;
	godot::Ref<godot::ImageTexture> foam_tex;
	godot::DirectionalLight3D *sun_light = nullptr;
	godot::DirectionalLight3D *fill_light = nullptr;
	godot::Camera3D *camera = nullptr;
	godot::Node3D *chunks_root = nullptr;
	godot::MeshInstance3D *ocean_skirt_mesh = nullptr;
	godot::Control *labels_layer = nullptr;

	godot::Ref<godot::ShaderMaterial> terrain_mat;
	godot::Ref<godot::ShaderMaterial> water_mat;
	godot::Ref<godot::ShaderMaterial> building_mat;
	godot::Ref<godot::ShaderMaterial> terrain_xray_mat;
	godot::Ref<godot::ShaderMaterial> water_xray_mat;
	godot::Ref<godot::ShaderMaterial> building_xray_mat;
	godot::Ref<godot::ShaderMaterial> metro_active_mat;
	godot::Ref<godot::StandardMaterial3D> metro_dim_mat;
	godot::Ref<godot::ShaderMaterial> vehicle_mat;
	godot::Ref<godot::StandardMaterial3D> selection_mat;
	godot::Ref<godot::StandardMaterial3D> selection_red_mat;
	godot::Ref<godot::StandardMaterial3D> coverage_mat;

	godot::MultiMeshInstance3D *mm_train_loco = nullptr;
	std::array<godot::MultiMeshInstance3D *, static_cast<size_t>(Godot3DWagonKind::Count)> mm_train_wagons_empty{};
	std::array<godot::MultiMeshInstance3D *, static_cast<size_t>(Godot3DWagonKind::Count)> mm_train_wagons_loaded{};
	std::array<godot::Ref<godot::ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> wagon_empty_meshes{};
	std::array<godot::Ref<godot::ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> wagon_loaded_meshes{};
	godot::Node3D *wagon_showcase_root = nullptr;
	std::array<godot::MultiMeshInstance3D *, static_cast<size_t>(Godot3DWagonKind::Count)> mm_road_trucks_empty{};
	std::array<godot::MultiMeshInstance3D *, static_cast<size_t>(Godot3DWagonKind::Count)> mm_road_trucks_loaded{};
	std::array<godot::Ref<godot::ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> truck_empty_meshes{};
	std::array<godot::Ref<godot::ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> truck_loaded_meshes{};
	godot::Node3D *truck_showcase_root = nullptr;
	godot::MultiMeshInstance3D *mm_road_bus = nullptr;
	std::array<godot::MultiMeshInstance3D *, static_cast<size_t>(Godot3DTramKind::Count)> mm_road_trams{};
	std::array<godot::Ref<godot::ArrayMesh>, static_cast<size_t>(Godot3DTramKind::Count)> tram_meshes{};
	godot::Node3D *tram_showcase_root = nullptr;
	godot::Node3D *hq_showcase_root = nullptr;
	godot::MultiMeshInstance3D *mm_ship = nullptr;
	std::array<godot::MultiMeshInstance3D *, static_cast<size_t>(Godot3DAircraftKind::Count)> mm_aircraft{};
	std::array<godot::Ref<godot::ArrayMesh>, static_cast<size_t>(Godot3DAircraftKind::Count)> aircraft_meshes{};
	godot::Ref<godot::ArrayMesh> rotor_mesh;
	godot::Node3D *aircraft_showcase_root = nullptr;
	godot::MultiMeshInstance3D *mm_rotor = nullptr;
	godot::MultiMeshInstance3D *mm_effect = nullptr;
	std::array<godot::MultiMeshInstance3D *, 4> mm_metro_trains{};
	std::array<godot::Ref<godot::ArrayMesh>, 4> metro_train_meshes{};

	/* Underground Metro view & builder tool state */
	bool underground_view_enabled = false;
	int underground_active_level = 0; // 0 = L-1, 1 = L-2, -1 = Both
	int metro_tool = 0; // 0=none, 1=tunnel, 2=station, 3=ramp, 4=depot, 5=demolish
	int metro_tool_axis = 0;
	int metro_tool_length = 2;
	int metro_tool_dir = 0;
	int metro_pick_line_id = 0;
	bool metro_dragging = false;
	bool metro_chunks_dirty = false;
	int metro_drag_start_tx = -1;
	int metro_drag_start_ty = -1;
	int metro_hover_tx = -1;
	int metro_hover_ty = -1;
	int metro_depot_hover_tx = -1;
	int metro_depot_hover_ty = -1;
	int metro_depot_hover_level = -1;
	int metro_train_hover_id = 0;
	int follow_metro_train_id = 0;
	std::vector<Godot3DMetroTrainData> latest_metro_trains;
	godot::MeshInstance3D *metro_preview_mesh = nullptr;

	bool RayIntersectMetroTrain(const godot::Vector3 &origin, const godot::Vector3 &dir, int32_t &out_id, float &best_t) const;
	static godot::Dictionary MetroTrainDataToDict(const Godot3DMetroTrainData &t);
	godot::MeshInstance3D *metro_catchment_mesh = nullptr;
	godot::String last_metro_error;

	void ApplyChunkUndergroundState(ChunkEntry &chunk) const;
	void UpdateMetroTrains(double delta);

	std::array<SubViewportSlot, GODOT_3D_MAX_SUBVIEWPORTS> subvp_slots{};
	std::vector<Godot3DSubViewportData> active_subviewports;
	godot::SubViewport *metro_preview_vp = nullptr;
	godot::Camera3D *metro_preview_cam = nullptr;
	godot::Ref<godot::Environment> metro_preview_env;
	int metro_preview_train_id = 0;
	godot::Vector3 metro_preview_smooth_target;
	bool metro_preview_has_smooth = false;

	godot::MeshInstance3D *selection_mesh = nullptr;
	godot::MeshInstance3D *coverage_mesh = nullptr;
	uint64_t last_coverage_hash = 0;
	int last_coverage_chunks_rebuilt = 0;
	size_t last_coverage_tile_count = 0;
	godot::Ref<godot::SystemFont> label_font;
	godot::Ref<godot::SystemFont> text_effect_font;
	std::vector<godot::Label *> label_pool;
	std::vector<godot::Label *> text_effect_pool;

	std::unordered_map<uint64_t, ChunkEntry> chunks;
	std::unordered_map<int32_t, VehicleSmoothed> vehicle_smooth;
	std::vector<Godot3DVehicleData> latest_vehicles;
	std::vector<Godot3DLabelData> latest_labels;
	std::vector<VisibleLabelHit> visible_label_hits;
	std::vector<Godot3DTextEffectData> latest_text_effects;
	bool hovered_label_valid = false;
	Godot3DLabelData::Kind hovered_label_kind = Godot3DLabelData::Kind::Town;
	int32_t hovered_label_id = -1;
	Godot3DSelectionData last_selection{};
	bool selection_dirty = true;
	bool was_in_title_menu = false;
	bool title_user_took_control = false;
	godot::Vector3 last_intro_target = godot::Vector3(0.0f, 0.0f, 0.0f);
	bool has_last_intro_target = false;

	Godot3DWorldMeta meta{};
	Godot3DClimate last_climate = static_cast<Godot3DClimate>(255);
	float season_override = -1.0f;
	float current_season_phase = 0.45f;
	float last_pushed_season_phase = -1.0f;
	uint32_t last_map_generation = 0;
	uint32_t frame_seq = 0;
	int chunks_rebuilt_total = 0;
	double rotor_phase = 0.0;
	double viewport_sync_accum = 0.0;
	double label_refresh_accum = 0.0;

	/* Camera target & spherical orbit state */
	godot::Vector3 cam_target = godot::Vector3(32.0f, 1.0f, 32.0f);
	godot::Vector3 cam_target_goal = godot::Vector3(32.0f, 1.0f, 32.0f);
	float cam_yaw_deg = 45.0f;
	float cam_yaw_goal_deg = 45.0f;
	float cam_pitch_deg = 38.0f;
	float cam_pitch_goal_deg = 38.0f;
	float cam_distance = 32.0f;
	float cam_distance_goal = 32.0f;
};

#endif /* OPENTTD_WORLD_3D_HPP */
