#pragma once
#include "../sdk/offsets.h"
#include "../mem/memory.h"

namespace team_filter {

	inline int get_team_index(player_pawn* pawn) {
		if (!pawn) return -1;

		uintptr_t player_state = read<uintptr_t>(reinterpret_cast<uintptr_t>(pawn) + offsets::PlayerState);
		if (!player_state) return -1;

		return static_cast<int>(read<char>(player_state + offsets::TeamIndex));
	}

	inline bool is_teammate(player_pawn* local_pawn, player_pawn* other) {
		if (!local_pawn || !other || local_pawn == other)
			return true;

		const int local_team = get_team_index(local_pawn);
		const int other_team = get_team_index(other);

		if (local_team >= 0 && other_team >= 0 && local_team == other_team)
			return true;

		return false;
	}

	inline bool is_enemy(player_pawn* local_pawn, player_pawn* other) {
		return !is_teammate(local_pawn, other);
	}
}
