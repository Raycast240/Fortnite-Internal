#pragma once
#include <Windows.h>
#include "../../sdk/sdk.h"
#include "../../settings/settings.h"
#include "../../render/render.h"

namespace world_esp {

	inline void render_containers(uobject* world, aplayercontroller* controller, fvector camera_location) {
		if (!settings::world::enable || !settings::world::containers || !defines::game_statics || !defines::actor_container_class || !world || !controller)
			return;

		tarray<uobject*> container_array = defines::game_statics->get_all_actors_of_class(world, defines::actor_container_class);
		for (int i = 0; i < container_array.size(); i++) {
			if (!container_array.valid(i)) continue;

			auto container = (container_actor*)container_array[i];
			if (!container || !valid_pointer(reinterpret_cast<uintptr_t>(container))) continue;

			if (container->already_searched()) continue;

			auto world_location = container->get_actor_location();
			fvector2d screen_pos;
			if (!controller->w2s(world_location, &screen_pos)) continue;

			double distance = defines::math->vector_distance(world_location, camera_location) * 0.01;
			if (distance > settings::world::max_distance) continue;

			auto object_name = defines::system->get_object_name(container);
			if (!object_name.valid()) continue;

			flinearcolor col = flinearcolor(1.f, 1.f, 1.f, 1.f);
			const wchar_t* label = nullptr;

			if (settings::world::chest && defines::string->contains(object_name.c_str(), L"Tiered_Chest", false, false)) {
				col = flinearcolor(1.f, 0.84f, 0.f, 1.f);
				label = L"Chest";
			}
			else if (settings::world::ammo_box && defines::string->contains(object_name.c_str(), L"Tiered_Ammo", false, false)) {
				col = flinearcolor(0.5f, 0.5f, 0.5f, 1.f);
				label = L"Ammo Box";
			}
			else if (settings::world::cooler_and_food && (defines::string->contains(object_name.c_str(), L"Cooler", false, false) || defines::string->contains(object_name.c_str(), L"Food", false, false))) {
				col = flinearcolor(0.2f, 0.6f, 1.f, 1.f);
				label = L"Cooler";
			}
			else if (settings::world::safe && defines::string->contains(object_name.c_str(), L"Safe", false, false)) {
				col = flinearcolor(0.8f, 0.8f, 0.8f, 1.f);
				label = L"Safe";
			}

			if (label) {
				wchar_t buf[64];
				swprintf_s(buf, L"%s [%.0fm]", label, distance);
				render::text(fstring(buf), screen_pos, col, true, false, true);
			}
		}
	}

	inline void render_pickups(uobject* world, aplayercontroller* controller, fvector camera_location) {
		if (!settings::world::enable || !settings::world::pickups || !defines::game_statics || !defines::actor_pickup_class || !world || !controller)
			return;

		tarray<uobject*> pickup_array = defines::game_statics->get_all_actors_of_class(world, defines::actor_pickup_class);
		for (int i = 0; i < pickup_array.size(); i++) {
			if (!pickup_array.valid(i)) continue;

			auto pickup = (pickup_actor*)pickup_array[i];
			if (!pickup || !valid_pointer(reinterpret_cast<uintptr_t>(pickup))) continue;

			auto world_location = pickup->get_actor_location();
			fvector2d screen_pos;
			if (!controller->w2s(world_location, &screen_pos)) continue;

			double distance = defines::math->vector_distance(world_location, camera_location) * 0.01;
			if (distance > settings::world::max_distance) continue;

			auto item_def = pickup->get_item_definition();
			if (!item_def || !valid_pointer(reinterpret_cast<uintptr_t>(item_def))) continue;

			auto tier = item_def->get_tier();
			flinearcolor col = flinearcolor(1.f, 1.f, 1.f, 1.f);
			bool show = false;

			switch (tier) {
			case fort_item_tier::I:
				col = flinearcolor(0.6f, 0.6f, 0.6f, 1.f);
				show = settings::world::common;
				break;
			case fort_item_tier::II:
				col = flinearcolor(0.1f, 0.8f, 0.1f, 1.f);
				show = settings::world::common;
				break;
			case fort_item_tier::III:
				col = flinearcolor(0.2f, 0.4f, 1.f, 1.f);
				show = settings::world::rare;
				break;
			case fort_item_tier::IV:
				col = flinearcolor(0.7f, 0.2f, 0.9f, 1.f);
				show = settings::world::epic;
				break;
			case fort_item_tier::V:
				col = flinearcolor(1.f, 0.6f, 0.f, 1.f);
				show = settings::world::legendary;
				break;
			default:
				col = flinearcolor(1.f, 0.84f, 0.f, 1.f);
				show = settings::world::mythic;
				break;
			}

			if (show) {
				wchar_t buf[64];
				swprintf_s(buf, L"Loot [%.0fm]", distance);
				render::text(fstring(buf), screen_pos, col, true, false, true);
			}
		}
	}

	inline void run(uobject* world, aplayercontroller* controller, fvector camera_location) {
		SPOOF_FUNC;
		render_containers(world, controller, camera_location);
		render_pickups(world, controller, camera_location);
	}
}
