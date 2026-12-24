#pragma once
#include <cmath>

namespace render {
	bool show_menu = true;
	bool draw_cursor = false;
	bool show_menu_old = false;
	bool outline = false;
	float outlinethickness = 1.f;
	float linethickness = 2.f;
	int hovered_headers = 0;
	uworld* world;
	aplayercontroller* controller;
	ucanvas* canvas;
	uobject* font;
	fvector2d screen_center, screen_size;

	bool is_key_toggled(fkey key) {
		SPOOF_FUNC;

		static bool key_clicked = false;
		static bool key_down_already = false;

		if (!controller)
			return false;

		bool key_down = controller->is_key_down(key);
		if (key_down) {
			if (key_down_already)
				key_clicked = false;
			else {
				key_clicked = true;
				key_down_already = true;
			}
		}
		else {
			key_clicked = false;
			key_down_already = false;
		}

		return key_clicked;
	}

	bool is_menu_toggle_clicked() {
		if (settings::ui::capturing_menu_key)
			return false;

		static bool was_down = false;
		bool down = (GetAsyncKeyState(settings::ui::menu_key) & 0x8000) != 0;
		bool clicked = down && !was_down;
		was_down = down;
		return clicked;
	}

	bool in_circle(int cx, int cy, int r, int x, int y) {
		SPOOF_FUNC;

		int dist = (x - cx) * (x - cx) + (y - cy) * (y - cy);
		if (dist <= r * r)
			return true;
		else
			return false;
	}

	void text(fstring content, fvector2d position, flinearcolor render_color, bool center_x, bool center_y, bool outlined) {
		SPOOF_FUNC;

		canvas->k2_draw_text(font, content, position, fvector2d(1.0, 1.0), render_color, 1.0f, flinearcolor(), fvector2d(), center_x, center_y, outlined, flinearcolor(0, 0, 0, 1));
		canvas->k2_draw_text(font, content, fvector2d(position.x + 0.7, position.y), fvector2d(1.0, 1.0), render_color, 1.0f, flinearcolor(), fvector2d(), center_x, center_y, false, flinearcolor(0, 0, 0, 1));
	}

	fvector2d text_size(fstring content) {
		SPOOF_FUNC;

		return canvas->k2_text_size(font, content, fvector2d(1.0, 1.0));
	}

	void line(fvector2d a, fvector2d b, flinearcolor render_color, float thickness) {
		SPOOF_FUNC;

		canvas->k2_draw_line(a, b, thickness, render_color);
	}

	void line_with_outline(fvector2d a, fvector2d b, flinearcolor render_color, float thickness)
	{
		SPOOF_FUNC;

		if (outline) {
			canvas->k2_draw_line(a, b, outlinethickness, flinearcolor(0.f, 0.f, 0.f, 1.f));
		}
		canvas->k2_draw_line(a, b, linethickness, render_color);
	}

	void circle(fvector2d pos, int radius, int numSides, flinearcolor Color)
	{
		float PI = 3.1415927f;

		float Step = PI * 2.0 / numSides;
		int Count = 0;
		fvector2d V[128];
		for (float a = 0; a < PI * 2.0; a += Step) {
			float X1 = radius * cosf(a) + (float)pos.x;
			float Y1 = radius * sinf(a) + (float)pos.y;
			float X2 = radius * cosf(a + Step) + (float)pos.x;
			float Y2 = radius * sinf(a + Step) + (float)pos.y;
			V[Count].x = X1;
			V[Count].y = Y1;
			V[Count + 1].x = X2;
			V[Count + 1].y = Y2;

			line(fvector2d{ V[Count].x, V[Count].y }, fvector2d{ X2, Y2 }, Color, 1.f);
		}
	}

	void filled_circle(fvector2d pos, float radius, flinearcolor color)
	{
		SPOOF_FUNC;
		if (!canvas || radius <= 0.0f) return;
		for (float dy = -radius; dy <= radius; dy += 1.0f) {
			float dx = sqrtf(radius * radius - dy * dy);
			canvas->k2_draw_line(fvector2d(pos.x - dx, pos.y + dy), fvector2d(pos.x + dx, pos.y + dy), 1.0f, color);
		}
	}

	inline flinearcolor color_lerp(const flinearcolor& a, const flinearcolor& b, float t) {
		if (t < 0.f) t = 0.f;
		if (t > 1.f) t = 1.f;
		return flinearcolor(
			a.r + (b.r - a.r) * t,
			a.g + (b.g - a.g) * t,
			a.b + (b.b - a.b) * t,
			a.a + (b.a - a.a) * t
		);
	}

	void rect(fvector2d position, fvector2d size, flinearcolor render_color, float thickness = 1.0f) {
		SPOOF_FUNC;
		if (!canvas) return;
		canvas->k2_draw_line(position, fvector2d(position.x + size.x, position.y), thickness, render_color);
		canvas->k2_draw_line(fvector2d(position.x + size.x, position.y), fvector2d(position.x + size.x, position.y + size.y), thickness, render_color);
		canvas->k2_draw_line(fvector2d(position.x + size.x, position.y + size.y), fvector2d(position.x, position.y + size.y), thickness, render_color);
		canvas->k2_draw_line(fvector2d(position.x, position.y + size.y), position, thickness, render_color);
	}

	void filled_box(fvector2d position, fvector2d size, flinearcolor render_color) {
		SPOOF_FUNC;
		if (!canvas || size.x <= 0 || size.y <= 0) return;
		const float step = 2.0f;
		for (float i = 0.f; i < (float)size.y; i += step) {
			float cur_h = ((float)size.y - i < step) ? ((float)size.y - i) : step;
			canvas->k2_draw_line(fvector2d(position.x, position.y + i), fvector2d(position.x + size.x, position.y + i), cur_h, render_color);
		}
	}

	void gradient_vertical(fvector2d position, fvector2d size, flinearcolor top_color, flinearcolor bottom_color, float step = 2.0f) {
		SPOOF_FUNC;
		if (!canvas || size.x <= 0 || size.y <= 0) return;
		for (float i = 0.f; i < (float)size.y; i += step) {
			float t = (size.y > 0) ? (i / (float)size.y) : 0.f;
			flinearcolor col = color_lerp(top_color, bottom_color, t);
			float cur_h = ((float)size.y - i < step) ? ((float)size.y - i) : step;
			canvas->k2_draw_line(fvector2d(position.x, position.y + i), fvector2d(position.x + size.x, position.y + i), cur_h, col);
		}
	}

	void gradient_horizontal(fvector2d position, fvector2d size, flinearcolor left_color, flinearcolor right_color, float step = 2.0f) {
		SPOOF_FUNC;
		if (!canvas || size.x <= 0 || size.y <= 0) return;
		for (float i = 0.f; i < (float)size.x; i += step) {
			float t = (size.x > 0) ? (i / (float)size.x) : 0.f;
			flinearcolor col = color_lerp(left_color, right_color, t);
			float cur_w = ((float)size.x - i < step) ? ((float)size.x - i) : step;
			canvas->k2_draw_line(fvector2d(position.x + i, position.y), fvector2d(position.x + i, position.y + size.y), cur_w, col);
		}
	}

	void glass_rect(fvector2d position, fvector2d size, flinearcolor top_color, flinearcolor bottom_color, flinearcolor border_color, bool shadow = true) {
		SPOOF_FUNC;
		if (!canvas) return;

		if (shadow) {
			rect(fvector2d(position.x - 3.f, position.y - 3.f), fvector2d(size.x + 6.f, size.y + 6.f), flinearcolor(0.f, 0.f, 0.f, 0.12f), 3.0f);
			rect(fvector2d(position.x - 1.5f, position.y - 1.5f), fvector2d(size.x + 3.f, size.y + 3.f), flinearcolor(0.f, 0.f, 0.f, 0.22f), 1.5f);
		}

		gradient_vertical(position, size, top_color, bottom_color, 2.0f);

		float sheen_h = (float)size.y * 0.35f;
		if (sheen_h > 26.f) sheen_h = 26.f;
		if (sheen_h > 3.f) {
			gradient_vertical(position, fvector2d(size.x, sheen_h), flinearcolor(1.f, 1.f, 1.f, 0.09f), flinearcolor(1.f, 1.f, 1.f, 0.00f), 2.0f);
		}

		canvas->k2_draw_line(fvector2d(position.x + 1.f, position.y + 1.f), fvector2d(position.x + size.x - 1.f, position.y + 1.f), 1.0f, flinearcolor(1.f, 1.f, 1.f, 0.22f));
		canvas->k2_draw_line(fvector2d(position.x + 1.f, position.y + 1.f), fvector2d(position.x + 1.f, position.y + size.y - 1.f), 1.0f, flinearcolor(1.f, 1.f, 1.f, 0.12f));

		rect(position, size, border_color, 1.0f);
	}

	void draw_checkmark(fvector2d pos, float size, flinearcolor col) {
		SPOOF_FUNC;
		if (!canvas) return;
		canvas->k2_draw_line(fvector2d(pos.x + size * 0.22f, pos.y + size * 0.52f), fvector2d(pos.x + size * 0.44f, pos.y + size * 0.74f), 1.8f, col);
		canvas->k2_draw_line(fvector2d(pos.x + size * 0.44f, pos.y + size * 0.74f), fvector2d(pos.x + size * 0.80f, pos.y + size * 0.26f), 1.8f, col);
	}

	void draw_cursor_fancy(fvector2d p, flinearcolor accent_color) {
		SPOOF_FUNC;
		if (!canvas) return;

		canvas->k2_draw_line(fvector2d(p.x + 1, p.y + 1), fvector2d(p.x + 1, p.y + 14), 2.0f, flinearcolor(0.f, 0.f, 0.f, 0.45f));
		canvas->k2_draw_line(fvector2d(p.x + 1, p.y + 14), fvector2d(p.x + 5, p.y + 10), 2.0f, flinearcolor(0.f, 0.f, 0.f, 0.45f));
		canvas->k2_draw_line(fvector2d(p.x + 5, p.y + 10), fvector2d(p.x + 9, p.y + 14), 2.0f, flinearcolor(0.f, 0.f, 0.f, 0.45f));
		canvas->k2_draw_line(fvector2d(p.x + 9, p.y + 14), fvector2d(p.x + 11, p.y + 12), 2.0f, flinearcolor(0.f, 0.f, 0.f, 0.45f));
		canvas->k2_draw_line(fvector2d(p.x + 11, p.y + 12), fvector2d(p.x + 7, p.y + 8), 2.0f, flinearcolor(0.f, 0.f, 0.f, 0.45f));
		canvas->k2_draw_line(fvector2d(p.x + 7, p.y + 8), fvector2d(p.x + 13, p.y + 8), 2.0f, flinearcolor(0.f, 0.f, 0.f, 0.45f));
		canvas->k2_draw_line(fvector2d(p.x + 13, p.y + 8), fvector2d(p.x + 1, p.y + 1), 2.0f, flinearcolor(0.f, 0.f, 0.f, 0.45f));

		for (int y = 0; y <= 11; y++) {
			float span = (float)(11 - y) * 0.65f;
			canvas->k2_draw_line(fvector2d(p.x + 1, p.y + y), fvector2d(p.x + 1 + span, p.y + y), 1.0f, flinearcolor(0.08f, 0.10f, 0.14f, 0.95f));
		}

		canvas->k2_draw_line(p, fvector2d(p.x, p.y + 13), 1.5f, accent_color);
		canvas->k2_draw_line(p, fvector2d(p.x + 12, p.y + 7), 1.5f, accent_color);
		canvas->k2_draw_line(fvector2d(p.x, p.y + 13), fvector2d(p.x + 4, p.y + 9), 1.5f, accent_color);
		canvas->k2_draw_line(fvector2d(p.x + 4, p.y + 9), fvector2d(p.x + 8, p.y + 13), 1.5f, accent_color);
		canvas->k2_draw_line(fvector2d(p.x + 8, p.y + 13), fvector2d(p.x + 10, p.y + 11), 1.5f, accent_color);
		canvas->k2_draw_line(fvector2d(p.x + 10, p.y + 11), fvector2d(p.x + 6, p.y + 7), 1.5f, accent_color);
		canvas->k2_draw_line(fvector2d(p.x + 6, p.y + 7), fvector2d(p.x + 12, p.y + 7), 1.5f, accent_color);

		canvas->k2_draw_line(p, fvector2d(p.x + 2, p.y + 2), 1.5f, flinearcolor(1.f, 1.f, 1.f, 1.f));
	}

	void mouse_cursor() {
		SPOOF_FUNC;
		auto cursor = render::controller->get_mouse_position();
		draw_cursor_fancy(cursor, flinearcolor(0.35f, 0.78f, 0.98f, 1.0f));
	}
}

