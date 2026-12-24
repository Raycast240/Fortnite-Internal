#pragma once
#include <Windows.h>
#include "..\vector\vector.h"

namespace settings {
	namespace player {
		inline bool enable = true;
		inline bool box = true;
		inline bool corner_box = false;
		inline bool box_3d = false;
		inline bool skeleton = true;
		inline bool circle_head = false; 
		inline bool fill_box = false;
		inline bool health_bar = true;
		inline bool tracers = false;
		inline bool name = true;
		inline bool rainbow_esp = false;
		inline bool lobby_esp = false;
		inline bool self_esp = false;
		inline float max_distance = 300.f;
	}

	namespace misc {
		inline bool crosshair = false;
		inline float crosshair_thickness = 2.f;
	}

	namespace ui {
		inline int menu_key = VK_F2;
		inline bool capturing_menu_key = false;
	}

	namespace aim {
		inline bool enable = true;
		inline bool triggerbot = false;
		inline bool show_fov = true;
		inline float fov_radius = 120.f;
		inline float smoothness = 8.f;
		inline bool visible_only = false;
		inline int bone_id = 67;
		inline int aim_key = VK_RBUTTON;
		inline bool target_line = false;
		inline bool prediction = false;
		inline int triggerbot_key = VK_LMENU;
		inline bool triggerbot_constant = false;
	}

	namespace exploits {
		inline bool magic_bullet = false;
		inline bool no_recoil = false;
		inline bool no_reload = false;
		inline bool rapid_fire = false;
		inline float rapid_val = 20.f;

		inline bool car_fly = false;
		inline float fly_speed = 30.f;
		inline bool fov_changer = false;
		inline float extra_fov = 118.f;
		inline bool tp_all = false;
		inline bool spinbot = false;
		inline int spin_mode = 0; 
		inline float spin_speed = 90.f;
		inline bool vehicle_magnet = false;
		inline bool freeze_player = false;
		inline int freeze_key = VK_XBUTTON1; 
		inline bool silent_weakspot = false;
	}

	namespace world {
		inline bool enable = false;
		inline bool containers = false;
		inline bool chest = true;
		inline bool ammo_box = true;
		inline bool cooler_and_food = false;
		inline bool safe = true;

		inline bool pickups = false;
		inline bool common = false;
		inline bool rare = true;
		inline bool epic = true;
		inline bool legendary = true;
		inline bool mythic = true;
		inline float max_distance = 250.f;
	}

	namespace pickaxe {
		inline bool silent_weakspot = false;
		inline bool instant_break = false;
		inline bool auto_hit_weakspot = false;
		inline float range = 100.f;
		inline bool weakspot_circle = true;
		inline bool weakspot_box = false;
	}

	namespace model {
		inline bool tpose = false;
		inline bool speedhack = false;
		inline bool china_hat = false;
		inline bool doublepump = false;
		inline bool custom_dilation = false;
		inline float dilation_scale = 1.5f;
	}

	namespace skinchanger {
		inline bool enabled = false;
		inline bool lobby_changer = true;
		inline bool game_changer = true;
		inline bool steal_lobby_skin = false;
		inline bool steal_game_skin = false;
		inline int selected_skin = 0;
		inline bool apply_requested = false;
		inline bool reset_requested = false;
		inline wchar_t current_skin_name[64] = L"Default";
	}

	namespace color {
		inline float visible_r = 0.10f, visible_g = 1.00f, visible_b = 0.30f;
		inline float invisible_r = 1.00f, invisible_g = 0.00f, invisible_b = 0.00f;
	}
}
