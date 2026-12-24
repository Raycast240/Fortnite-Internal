#pragma once
#include "../../settings/settings.h"

namespace esp {

	inline void draw_skeleton(flinearcolor color)
	{
		if (settings::player::circle_head) {
			float head_radius = (float)abs(fortnite::s_head.y - fortnite::s_head_2.y) / 2.f;

			fvector2d head_pos = fortnite::s_head;
			head_pos.y -= head_radius * 1.5f; 

			render::circle(head_pos, (int)head_radius, 64, color);
		}

		render::line_with_outline(fortnite::s_head, fortnite::s_neck, color, 1.f);
		render::line_with_outline(fortnite::s_neck, fortnite::s_chest, color, 1.f);
		render::line_with_outline(fortnite::s_chest, fortnite::s_pelvis, color, 1.f);

		render::line_with_outline(fortnite::s_chest, fortnite::s_rshoulder, color, 1.f);
		render::line_with_outline(fortnite::s_rshoulder, fortnite::s_relbow, color, 1.f);
		render::line_with_outline(fortnite::s_relbow, fortnite::s_rhand, color, 1.f);

		render::line_with_outline(fortnite::s_chest, fortnite::s_lshoulder, color, 1.f);
		render::line_with_outline(fortnite::s_lshoulder, fortnite::s_lelbow, color, 1.f);
		render::line_with_outline(fortnite::s_lelbow, fortnite::s_lhand, color, 1.f);

		render::line_with_outline(fortnite::s_pelvis, fortnite::s_rthigh, color, 1.f);
		render::line_with_outline(fortnite::s_rthigh, fortnite::s_rknee, color, 1.f);
		render::line_with_outline(fortnite::s_rknee, fortnite::s_rfoot, color, 1.f);

		render::line_with_outline(fortnite::s_pelvis, fortnite::s_lthigh, color, 1.f);
		render::line_with_outline(fortnite::s_lthigh, fortnite::s_lknee, color, 1.f);
		render::line_with_outline(fortnite::s_lknee, fortnite::s_lfoot, color, 1.f);
	}
}
