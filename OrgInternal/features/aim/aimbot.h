#pragma once
#include <cmath>
#include "../../sdk/offsets.h"
#include "../../mem/memory.h"
#include "../team_filter.h"

namespace aimbot {

	inline fvector current_target_3d = { 0, 0, 0 };

	inline double crosshair_distance(fvector2d screen, fvector2d center) {
		double dx = screen.x - center.x;
		double dy = screen.y - center.y;
		return sqrt(dx * dx + dy * dy);
	}

	inline float smooth_to_verity(float smoothness) {
		if (smoothness < 1.f) smoothness = 1.f;
		if (smoothness > 25.f) smoothness = 25.f;
		return 6.0f + (200.0f - 6.0f) * ((smoothness - 1.f) / 24.0f);
	}

	inline void write_rotation_input(aplayercontroller* controller, const fvector& input) {
		if (!controller) return;
		const uintptr_t addr = reinterpret_cast<uintptr_t>(controller) + offsets::RotationInput;
		write<fvector>(addr, input);
	}

	inline void aim_via_screen_delta(aplayercontroller* controller, fvector2d head2d, fvector2d center, float smoothness) {
		if (!controller) return;
		if (head2d.x <= 0.0 || head2d.y <= 0.0) return;

		const float verity = smooth_to_verity(smoothness);
		fvector2d target{ 0.0, 0.0 };

		if (head2d.x > center.x) {
			target.x = -(float)(center.x - head2d.x);
			target.x /= verity;
			if (target.x + center.x > center.x * 2.0) target.x = 0.f;
		}
		else if (head2d.x < center.x) {
			target.x = (float)(head2d.x - center.x);
			target.x /= verity;
			if (target.x + center.x < 0.0) target.x = 0.f;
		}

		if (head2d.y > center.y) {
			target.y = -(float)(center.y - head2d.y);
			target.y /= verity;
			if (target.y + center.y > center.y * 2.0) target.y = 0.f;
		}
		else if (head2d.y < center.y) {
			target.y = (float)(head2d.y - center.y);
			target.y /= verity;
			if (target.y + center.y < 0.0) target.y = 0.f;
		}

		write_rotation_input(controller, fvector(-target.y / 5.0, target.x / 5.0, 0.0));
	}

	inline void draw_fov(fvector2d center) {
		if (!settings::aim::show_fov || !settings::aim::enable)
			return;
		render::circle(center, (int)settings::aim::fov_radius, 64,
			flinearcolor(1.f, 1.f, 1.f, 0.85f));
	}

	inline void run_triggerbot(aplayercontroller* controller, player_pawn* local_pawn, uobject* world, fvector2d center) {
		if (!settings::aim::triggerbot || !controller || !world || !local_pawn)
			return;

		if (!defines::actor_player_class)
			return;

		tarray<uobject*> player_array = defines::game_statics->get_all_actors_of_class(world, defines::actor_player_class);
		for (int i = 0; i < player_array.size(); i++) {
			if (!player_array.valid(i)) continue;

			auto player = (player_pawn*)player_array[i];
			if (!player || player == local_pawn || !valid_pointer(reinterpret_cast<uintptr_t>(player))) continue;
			if (!team_filter::is_enemy(local_pawn, player)) continue;
			if (player->is_dead()) continue;

			auto object_name = defines::system->get_object_name(player);
			if (!object_name.valid() || !object_name.c_str()) continue;
			if (!defines::string->contains(object_name.c_str(), L"PlayerPawn", false, false)) continue;

			if (!player->was_recently_rendered(0.f))
				continue;

			auto mesh = player->get_pawn_mesh();
			if (!mesh || !valid_pointer(reinterpret_cast<uintptr_t>(mesh))) continue;

			fvector head_3d = mesh->get_bone_location(67);
			fvector2d head_2d{};
			if (!controller->w2s(head_3d, &head_2d))
				continue;

			double dist = crosshair_distance(head_2d, center);
			if (dist <= 24.0) {
				static uint64_t last_shot_time = 0;
				uint64_t cur_time = GetTickCount64();
				if (cur_time - last_shot_time >= 120) {
					mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
					mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
					last_shot_time = cur_time;
				}
				break;
			}
		}
	}

	inline void run(aplayercontroller* controller, player_pawn* local_pawn, uobject* world,
		fvector camera_location, fvector2d center, fvector2d screen_size, double camera_fov)
	{
		SPOOF_FUNC;

		(void)camera_location;
		(void)screen_size;
		(void)camera_fov;

		draw_fov(center);
		run_triggerbot(controller, local_pawn, world, center);

		if (!settings::aim::enable || !controller || !world || !local_pawn)
			return;

		if (!controller->is_key_down(defines::right_mouse_button))
			return;

		if (!defines::actor_player_class)
			return;

		player_pawn* best_target = nullptr;
		fvector2d best_screen{};
		double best_dist = settings::aim::fov_radius;

		tarray<uobject*> player_array = defines::game_statics->get_all_actors_of_class(world, defines::actor_player_class);
		for (int i = 0; i < player_array.size(); i++) {
			if (!player_array.valid(i)) continue;

			auto player = (player_pawn*)player_array[i];
			if (!player || player == local_pawn || !valid_pointer(reinterpret_cast<uintptr_t>(player))) continue;
			if (!team_filter::is_enemy(local_pawn, player)) continue;
			if (player->is_dead()) continue;

			auto object_name = defines::system->get_object_name(player);
			if (!object_name.valid() || !object_name.c_str()) continue;
			if (!defines::string->contains(object_name.c_str(), L"PlayerPawn", false, false)) continue;

			if (settings::aim::visible_only && !player->was_recently_rendered(0.f))
				continue;

			auto mesh = player->get_pawn_mesh();
			if (!mesh || !valid_pointer(reinterpret_cast<uintptr_t>(mesh))) continue;

			fvector target_bone = mesh->get_bone_location(settings::aim::bone_id);
			target_bone.z += 8.0;

			fvector2d target_screen{};
			if (!controller->w2s(target_bone, &target_screen))
				continue;

			double dist = crosshair_distance(target_screen, center);
			if (dist < best_dist) {
				best_dist = dist;
				best_target = player;
				best_screen = target_screen;
			}
		}

		if (!best_target) {
			current_target_3d = { 0, 0, 0 };
			return;
		}

		auto best_mesh = best_target->get_pawn_mesh();
		if (best_mesh) {
			current_target_3d = best_mesh->get_bone_location(settings::aim::bone_id);
		}

		aim_via_screen_delta(controller, best_screen, center, settings::aim::smoothness);
	}
}
