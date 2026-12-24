#pragma once
#include "../team_filter.h"

namespace esp_player {

	void run(aplayercontroller* controller, player_pawn* local_pawn, uobject* world, fvector camera_location, fvector2d center, fvector2d screen_size, double camera_fov) {
		SPOOF_FUNC;

		if (!controller || !world) return;
		if (!settings::player::enable) return;
		if (!defines::actor_player_class) return;

		tarray<uobject*> player_array = defines::game_statics->get_all_actors_of_class(world, defines::actor_player_class);
		for (int i = 0; i < player_array.size(); i++) {
			if (!player_array.valid(i)) continue;

			auto player = (player_pawn*)player_array[i];
			if (!player || !valid_pointer(reinterpret_cast<uintptr_t>(player))) continue;

			const bool is_self = (local_pawn && player == local_pawn);
			if (is_self) {
				if (!settings::player::self_esp) continue;
			}
			else {
				if (!settings::player::lobby_esp && !team_filter::is_enemy(local_pawn, player)) continue;
			}

			if (player->is_dead()) continue;

			auto object_name = defines::system->get_object_name(player);
			if (!object_name.valid() || !object_name.c_str()) continue;
			if (!defines::string->contains(object_name.c_str(), L"PlayerPawn", false, false)) continue;

			auto world_location = player->get_actor_location();

			double distance = defines::math->vector_distance(world_location, camera_location) * 0.01;
			if (distance > settings::player::max_distance) continue;

			bool visible = player->was_recently_rendered(0.f);
			flinearcolor esp_color;
			if (settings::player::rainbow_esp) {
				float t = (float)(GetTickCount64() % 4000) / 4000.0f;
				float r = sinf(t * 6.28318f) * 0.5f + 0.5f;
				float g = sinf((t + 0.333f) * 6.28318f) * 0.5f + 0.5f;
				float b = sinf((t + 0.666f) * 6.28318f) * 0.5f + 0.5f;
				esp_color = flinearcolor(r, g, b, 1.0f);
			}
			else {
				esp_color = visible
					? flinearcolor(settings::color::visible_r, settings::color::visible_g, settings::color::visible_b, 1.0f)
					: flinearcolor(settings::color::invisible_r, settings::color::invisible_g, settings::color::invisible_b, 1.0f);
			}

			auto mesh = player->get_pawn_mesh();
			if (!mesh || !valid_pointer(reinterpret_cast<uintptr_t>(mesh))) continue;

			if (!fortnite::get_all_bones(controller, mesh)) continue;

			if (settings::player::skeleton)
				esp::draw_skeleton(esp_color);

			if (settings::player::box_3d)
				esp::draw_3d_box(controller, esp_color);

			const bool needs_2d = settings::player::box || settings::player::corner_box || settings::player::fill_box || settings::player::health_bar || settings::player::name;

			if (needs_2d) {
				auto most_left = DBL_MAX;
				auto most_right = -DBL_MAX;
				auto most_top = DBL_MAX;
				auto most_bottom = -DBL_MAX;

				fvector2d bones_to_check[] = { fortnite::s_bottom, fortnite::s_head, fortnite::s_head_2, fortnite::s_neck, fortnite::s_chest, fortnite::s_pelvis, fortnite::s_rshoulder, fortnite::s_relbow, fortnite::s_rhand, fortnite::s_rthigh, fortnite::s_rknee, fortnite::s_rfoot, fortnite::s_rfootout, fortnite::s_lshoulder, fortnite::s_lelbow, fortnite::s_lhand, fortnite::s_lthigh, fortnite::s_lknee, fortnite::s_lfoot, fortnite::s_lfootout };
				for (int b = 0; b < 20; b++) {
					auto bone = bones_to_check[b];
					if (bone.x < most_left) most_left = bone.x;
					if (bone.x > most_right) most_right = bone.x;
					if (bone.y < most_top) most_top = bone.y;
					if (bone.y > most_bottom) most_bottom = bone.y;
				}

				auto actor_height = most_bottom - most_top;
				auto actor_width = most_right - most_left;
				auto calculated_distance = settings::player::max_distance - distance;
				auto offset = calculated_distance * 0.035;

				fvector2d box_pos = { most_left - offset, most_top - offset };
				fvector2d box_size = { actor_width + offset * 2, actor_height + offset * 2 };

				if (settings::player::fill_box)
					esp::draw_filled_box(box_pos, box_size, esp_color);

				if (settings::player::box)
					esp::draw_box(box_pos, box_size, esp_color);

				if (settings::player::corner_box)
					esp::draw_cornered_box(box_pos, box_size, esp_color);

				if (settings::player::health_bar) {
					float hp = player->get_health();
					float max_hp = player->get_max_health();
					if (hp <= 0.0f && !player->is_dead()) hp = 100.0f;
					if (max_hp <= 0.0f) max_hp = 100.0f;
					esp::draw_health_bar(box_pos, box_size, hp, max_hp);
				}

				if (settings::player::name) {
					fstring player_name{};
					if (defines::lib && defines::actor_player_nameprivate) {
						player_name = defines::lib->get_player_name_safe(player, defines::actor_player_nameprivate);
					}
					if (!player_name.valid() || !player_name.c_str() || !valid_pointer(reinterpret_cast<uintptr_t>(player_name.c_str()))) {
						player_name = fstring(L"Player");
					}
					render::text(player_name, fvector2d(box_pos.x + box_size.x * 0.5, box_pos.y - 14.0), flinearcolor(1.f, 1.f, 1.f, 1.f), true, false, true);
				}
			}

			if (settings::player::tracers) {
				esp::draw_tracer(screen_size, fortnite::s_head, esp_color);
			}
		}
	}
}
