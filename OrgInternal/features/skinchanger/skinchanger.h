#pragma once
#include <Windows.h>
#include <cstdio>
#include <cstring>
#include "../../sdk/offsets.h"
#include "../../sdk/sdk.h"
#include "../../settings/settings.h"
#include "../../mem/memory.h"

namespace skinchanger_offsets {
	constexpr uintptr_t CharacterData          = 0x5A8;  
	constexpr uintptr_t CharacterData_Size     = 0x58;
	constexpr uintptr_t ActiveVariantOverrides = 0x600;  
	constexpr uintptr_t ActiveVariants_Size    = 0x10;
	constexpr uintptr_t CachedLoadoutCharacter = 0x450;  
	constexpr uintptr_t MannequinCharacter     = 0x3B0;  
	constexpr uintptr_t MannequinBackBling     = 0x3B8;  
}

struct skin_preset_t {
	const wchar_t* display_name;
	const wchar_t* cid;
};

inline const skin_preset_t PRESET_SKINS[] = {
	{ L"Renegade Raider",      L"CID_028_Athena_Commando_F" },
	{ L"OG Ghoul Trooper",     L"CID_029_Athena_Commando_F_Halloween" },
	{ L"Purple Skull Trooper", L"CID_030_Athena_Commando_M_Halloween" },
	{ L"Black Knight",         L"CID_035_Athena_Commando_M_Medieval" },
	{ L"Travis Scott",         L"CID_730_Athena_Commando_M_Cyclone" },
	{ L"Galaxy",               L"CID_175_Athena_Commando_M_Celestial" },
	{ L"Ikonik",               L"CID_313_Athena_Commando_M_KPopFashion" },
	{ L"Glow",                 L"CID_539_Athena_Commando_F_WinterGhoul" },
	{ L"Chun-Li",              L"CID_A_024_Athena_Commando_F_TourBus" },
	{ L"Lara Croft",           L"CID_A_039_Athena_Commando_F_Cobalt" },
	{ L"Siren",                L"CID_749_Athena_Commando_F_Hitman" },
	{ L"Aura",                 L"CID_399_Athena_Commando_F_Golf" },
	{ L"Wildcat",              L"CID_850_Athena_Commando_F_Sharpshooter" },
	{ L"Wonder",               L"CID_435_Athena_Commando_F_SpeedyRed" },
	{ L"Recon Expert",         L"CID_022_Athena_Commando_F" },
	{ L"Aerial Assault",       L"CID_017_Athena_Commando_M" }
};
constexpr int PRESET_SKINS_COUNT = sizeof(PRESET_SKINS) / sizeof(PRESET_SKINS[0]);

namespace skinchanger {

	inline bool m_has_cached_skin = false;
	inline uint8_t m_cached_character_data[skinchanger_offsets::CharacterData_Size] = { 0 };
	inline uint8_t m_cached_variant_data[skinchanger_offsets::ActiveVariants_Size] = { 0 };
	inline uobject* m_last_applied_cid_obj = nullptr;
	inline wchar_t m_status_msg[128] = L"Ready (Select skin & click Apply)";

	inline uobject* find_cid_asset(const wchar_t* cid_name) {
		if (!cid_name || !*cid_name) return nullptr;

		uobject* obj = uobject::static_find_object(nullptr, nullptr, cid_name, false);
		if (obj && valid_pointer(reinterpret_cast<uintptr_t>(obj))) return obj;

		wchar_t buf[256];
		swprintf_s(buf, L"AthenaCharacterItemDefinition %s", cid_name);
		obj = uobject::static_find_object(nullptr, nullptr, buf, false);
		if (obj && valid_pointer(reinterpret_cast<uintptr_t>(obj))) return obj;

		swprintf_s(buf, L"/Game/Athena/Items/Cosmetics/Characters/%s.%s", cid_name, cid_name);
		obj = uobject::static_find_object(nullptr, nullptr, buf, false);
		if (obj && valid_pointer(reinterpret_cast<uintptr_t>(obj))) return obj;

		return nullptr;
	}

	inline bool apply_to_lobby_mannequins(uobject* world, const wchar_t* cid_name) {
		if (!world || !defines::game_statics) return false;

		uobject* mannequin_class = defines::actor_mannequin_class;
		if (!mannequin_class) {
			mannequin_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortPlayerMannequin", false);
			if (!mannequin_class) mannequin_class = uobject::static_find_object(nullptr, nullptr, L"FortPlayerMannequin", false);
			defines::actor_mannequin_class = mannequin_class;
		}
		if (!mannequin_class) {
			swprintf_s(m_status_msg, L"Mannequin class not found");
			return false;
		}

		uobject* cid_obj = find_cid_asset(cid_name);
		if (!cid_obj) {
			swprintf_s(m_status_msg, L"CID asset not found: %s", cid_name);
			return false;
		}

		tarray<uobject*> mannequins = defines::game_statics->get_all_actors_of_class(world, mannequin_class);
		if (mannequins.size() <= 0) {
			swprintf_s(m_status_msg, L"No mannequins found in world");
			return false;
		}

		bool changed = false;
		for (int i = 0; i < mannequins.size(); i++) {
			if (!mannequins.valid(i)) continue;
			auto m = reinterpret_cast<player_mannequin*>(mannequins[i]);
			if (!m || !valid_pointer(reinterpret_cast<uintptr_t>(m))) continue;

			m->set_athena_character(cid_obj);
			changed = true;
		}

		if (changed) {
			m_last_applied_cid_obj = cid_obj;
			swprintf_s(m_status_msg, L"Lobby Skin applied: %s", cid_name);
		}
		return changed;
	}

	inline bool steal_lobby_skin(uobject* world) {
		if (!world || !defines::game_statics || !defines::actor_mannequin_class) {
			swprintf_s(m_status_msg, L"Lobby steal failed: invalid world");
			return false;
		}

		tarray<uobject*> mannequins = defines::game_statics->get_all_actors_of_class(world, defines::actor_mannequin_class);
		if (mannequins.size() < 2) {
			swprintf_s(m_status_msg, L"Need party members in lobby to steal");
			return false;
		}

		uobject* donor_skin = nullptr;
		for (int i = 1; i < mannequins.size(); i++) {
			if (!mannequins.valid(i)) continue;
			auto donor = reinterpret_cast<player_mannequin*>(mannequins[i]);
			if (!donor || !valid_pointer(reinterpret_cast<uintptr_t>(donor))) continue;

			donor_skin = donor->get_athena_character();
			if (donor_skin && valid_pointer(reinterpret_cast<uintptr_t>(donor_skin))) break;
		}

		if (!donor_skin) {
			swprintf_s(m_status_msg, L"Donor mannequin had no skin asset");
			return false;
		}

		auto local_m = reinterpret_cast<player_mannequin*>(mannequins[0]);
		if (local_m && valid_pointer(reinterpret_cast<uintptr_t>(local_m))) {
			local_m->set_athena_character(donor_skin);
			swprintf_s(m_status_msg, L"Stole skin from lobby party member!");
			return true;
		}

		return false;
	}

	inline bool capture_pawn_skin(player_pawn* donor) {
		if (!donor || !valid_pointer(reinterpret_cast<uintptr_t>(donor))) return false;
		auto ps = donor->get_player_state();
		if (!ps || !valid_pointer(reinterpret_cast<uintptr_t>(ps))) return false;

		uintptr_t ps_addr = reinterpret_cast<uintptr_t>(ps);
		__try {
			memcpy(m_cached_character_data, reinterpret_cast<void*>(ps_addr + skinchanger_offsets::CharacterData), skinchanger_offsets::CharacterData_Size);
			memcpy(m_cached_variant_data, reinterpret_cast<void*>(ps_addr + skinchanger_offsets::ActiveVariantOverrides), skinchanger_offsets::ActiveVariants_Size);
			m_has_cached_skin = true;
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			return false;
		}
	}

	inline bool apply_to_local_pawn(player_pawn* local_pawn) {
		if (!local_pawn || !valid_pointer(reinterpret_cast<uintptr_t>(local_pawn))) return false;
		auto ps = local_pawn->get_player_state();
		if (!ps || !valid_pointer(reinterpret_cast<uintptr_t>(ps))) return false;

		uintptr_t ps_addr = reinterpret_cast<uintptr_t>(ps);

		if (m_has_cached_skin) {
			__try {
				memcpy(reinterpret_cast<void*>(ps_addr + skinchanger_offsets::CharacterData), m_cached_character_data, skinchanger_offsets::CharacterData_Size);
				memcpy(reinterpret_cast<void*>(ps_addr + skinchanger_offsets::ActiveVariantOverrides), m_cached_variant_data, skinchanger_offsets::ActiveVariants_Size);
				ps->on_rep_character_data();
				return true;
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
				return false;
			}
		}
		return false;
	}

	inline void run(uobject* world, player_pawn* local_pawn) {
		if (!settings::skinchanger::enabled) return;

		if (settings::skinchanger::apply_requested) {
			settings::skinchanger::apply_requested = false;
			int idx = settings::skinchanger::selected_skin;
			if (idx >= 0 && idx < PRESET_SKINS_COUNT) {
				const wchar_t* cid = PRESET_SKINS[idx].cid;
				wcscpy_s(settings::skinchanger::current_skin_name, PRESET_SKINS[idx].display_name);

				if (world) {
					apply_to_lobby_mannequins(world, cid);
				}

				if (local_pawn) {
					uobject* cid_obj = find_cid_asset(cid);
					if (cid_obj) {
						auto ps = local_pawn->get_player_state();
						if (ps && valid_pointer(reinterpret_cast<uintptr_t>(ps))) {
							write<uobject*>(reinterpret_cast<uintptr_t>(ps) + skinchanger_offsets::CachedLoadoutCharacter, cid_obj);
							ps->on_rep_character_data();
							swprintf_s(m_status_msg, L"In-Game Skin updated: %s", PRESET_SKINS[idx].display_name);
						}
					}
				}
			}
		}

		if (settings::skinchanger::steal_lobby_skin) {
			settings::skinchanger::steal_lobby_skin = false;
			if (world) {
				steal_lobby_skin(world);
			}
		}

		if (settings::skinchanger::steal_game_skin && local_pawn && world && defines::game_statics && defines::actor_player_class) {
			settings::skinchanger::steal_game_skin = false;
			tarray<uobject*> player_array = defines::game_statics->get_all_actors_of_class(world, defines::actor_player_class);
			bool stolen = false;
			for (int i = 0; i < player_array.size(); i++) {
				if (!player_array.valid(i)) continue;
				auto p = reinterpret_cast<player_pawn*>(player_array[i]);
				if (!p || p == local_pawn || !valid_pointer(reinterpret_cast<uintptr_t>(p))) continue;
				if (capture_pawn_skin(p)) {
					if (apply_to_local_pawn(local_pawn)) {
						wcscpy_s(settings::skinchanger::current_skin_name, L"Stolen Player Skin");
						swprintf_s(m_status_msg, L"Stole skin from player pawn!");
						stolen = true;
						break;
					}
				}
			}
			if (!stolen) {
				swprintf_s(m_status_msg, L"No player pawn available to steal");
			}
		}
	}
}

