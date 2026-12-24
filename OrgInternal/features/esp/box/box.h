#pragma once

namespace esp {

	void draw_box(fvector2d pos, fvector2d size, flinearcolor color, float thickness = 1.f)
	{
		render::line_with_outline(pos, { pos.x + size.x, pos.y }, color, thickness);
		render::line_with_outline({ pos.x + size.x, pos.y }, { pos.x + size.x, pos.y + size.y }, color, thickness);
		render::line_with_outline({ pos.x + size.x, pos.y + size.y }, { pos.x, pos.y + size.y }, color, thickness);
		render::line_with_outline(pos, { pos.x, pos.y + size.y }, color, thickness);
	}

	void draw_3d_box(aplayercontroller* controller, flinearcolor color, float thickness = 1.f)
	{
		if (!controller) return;

		fvector bones[] = {
			fortnite::bottom, fortnite::head, fortnite::head_2, fortnite::neck, fortnite::chest, fortnite::pelvis,
			fortnite::rshoulder, fortnite::relbow, fortnite::rhand, fortnite::rthigh, fortnite::rknee, fortnite::rfoot,
			fortnite::lshoulder, fortnite::lelbow, fortnite::lhand, fortnite::lthigh, fortnite::lknee, fortnite::lfoot
		};

		fvector mn = bones[0];
		fvector mx = bones[0];
		for (int i = 1; i < 18; i++) {
			if (bones[i].x < mn.x) mn.x = bones[i].x;
			if (bones[i].y < mn.y) mn.y = bones[i].y;
			if (bones[i].z < mn.z) mn.z = bones[i].z;
			if (bones[i].x > mx.x) mx.x = bones[i].x;
			if (bones[i].y > mx.y) mx.y = bones[i].y;
			if (bones[i].z > mx.z) mx.z = bones[i].z;
		}

		const double pad = 8.0;
		mn = fvector(mn.x - pad, mn.y - pad, mn.z - pad);
		mx = fvector(mx.x + pad, mx.y + pad, mx.z + pad);

		fvector corners[8] = {
			{ mn.x, mn.y, mn.z }, { mx.x, mn.y, mn.z }, { mx.x, mx.y, mn.z }, { mn.x, mx.y, mn.z },
			{ mn.x, mn.y, mx.z }, { mx.x, mn.y, mx.z }, { mx.x, mx.y, mx.z }, { mn.x, mx.y, mx.z }
		};

		fvector2d screen[8];
		bool ok[8];
		for (int i = 0; i < 8; i++)
			ok[i] = controller->w2s(corners[i], &screen[i]);

		const int edges[12][2] = {
			{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
			{ 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
			{ 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
		};
		for (int e = 0; e < 12; e++) {
			int a = edges[e][0];
			int b = edges[e][1];
			if (ok[a] && ok[b])
				render::line_with_outline(screen[a], screen[b], color, thickness);
		}
	}

	void draw_cornered_box(fvector2d pos, fvector2d size, flinearcolor color, float thickness = 1.f)
	{
		float cw = size.x / 3.5f;
		float ch = size.y / 3.5f;

		render::line_with_outline(pos, { pos.x + cw, pos.y }, color, thickness);
		render::line_with_outline(pos, { pos.x, pos.y + ch }, color, thickness);

		render::line_with_outline({ pos.x + size.x - cw, pos.y }, { pos.x + size.x, pos.y }, color, thickness);
		render::line_with_outline({ pos.x + size.x, pos.y }, { pos.x + size.x, pos.y + ch }, color, thickness);

		render::line_with_outline({ pos.x, pos.y + size.y }, { pos.x + cw, pos.y + size.y }, color, thickness);
		render::line_with_outline({ pos.x, pos.y + size.y }, { pos.x, pos.y + size.y - ch }, color, thickness);

		render::line_with_outline({ pos.x + size.x - cw, pos.y + size.y }, { pos.x + size.x, pos.y + size.y }, color, thickness);
		render::line_with_outline({ pos.x + size.x, pos.y + size.y }, { pos.x + size.x, pos.y + size.y - ch }, color, thickness);
	}

	void draw_filled_box(fvector2d pos, fvector2d size, flinearcolor color)
	{
		flinearcolor fill_col = flinearcolor(color.r, color.g, color.b, 0.18f);
		render::filled_box(pos, size, fill_col);
	}

	void draw_health_bar(fvector2d box_pos, fvector2d box_size, float health, float max_health)
	{
		if (max_health <= 0.0f) max_health = 100.0f;
		float pct = health / max_health;
		if (pct < 0.0f) pct = 0.0f;
		if (pct > 1.0f) pct = 1.0f;

		const float bar_w = 4.0f;
		const float bar_x = (float)box_pos.x - bar_w - 5.0f;
		const float bar_y = (float)box_pos.y;
		const float bar_h = (float)box_size.y;

		render::filled_box(fvector2d(bar_x - 1.0f, bar_y - 1.0f), fvector2d(bar_w + 2.0f, bar_h + 2.0f), flinearcolor(0.f, 0.f, 0.f, 0.75f));

		flinearcolor hp_color;
		if (pct > 0.5f) {
			float t = (pct - 0.5f) * 2.0f;
			hp_color = render::color_lerp(flinearcolor(0.95f, 0.85f, 0.15f, 1.0f), flinearcolor(0.15f, 0.90f, 0.30f, 1.0f), t);
		}
		else {
			float t = pct * 2.0f;
			hp_color = render::color_lerp(flinearcolor(0.95f, 0.15f, 0.15f, 1.0f), flinearcolor(0.95f, 0.85f, 0.15f, 1.0f), t);
		}

		float fill_h = bar_h * pct;
		render::filled_box(fvector2d(bar_x, bar_y + bar_h - fill_h), fvector2d(bar_w, fill_h), hp_color);
	}

	void draw_tracer(fvector2d screen_size, fvector2d target, flinearcolor color, float thickness = 1.f)
	{
		fvector2d start_pos = { screen_size.x * 0.5, 0.0 };
		render::line_with_outline(start_pos, target, color, thickness);
	}

}
