#pragma once
#include <Windows.h>
#include <cstdio>
#include <cmath>

namespace menu {

	inline fvector2d pos = { 120.0, 80.0 };
	inline int active_tab = 3; 

	constexpr float MENU_W = 640.0f;
	constexpr float MENU_H = 460.0f;
	constexpr float HEADER_H = 28.0f;
	constexpr float SIDEBAR_W = 135.0f;

	inline float* slider_drag = nullptr;
	inline bool combo_open = false;
	inline int* combo_active_target = nullptr;
	inline const wchar_t** combo_active_items = nullptr;
	inline int combo_active_count = 0;
	inline fvector2d combo_dropdown_pos = { 0, 0 };
	inline fvector2d combo_dropdown_size = { 0, 0 };

	inline int* keybind_target = nullptr;
	inline bool bind_armed = false;

	static const wchar_t* vk_name(int vk) {
		static wchar_t buf[32];
		if (vk >= 'A' && vk <= 'Z') {
			buf[0] = (wchar_t)vk; buf[1] = 0; return buf;
		}
		if (vk >= '0' && vk <= '9') {
			buf[0] = (wchar_t)vk; buf[1] = 0; return buf;
		}
		if (vk >= VK_F1 && vk <= VK_F12) {
			swprintf_s(buf, L"F%d", vk - VK_F1 + 1);
			return buf;
		}
		switch (vk) {
		case VK_LBUTTON: return L"Left Mouse";
		case VK_RBUTTON: return L"Right Mouse";
		case VK_MBUTTON: return L"Middle Mouse";
		case VK_XBUTTON1: return L"Side Button 1";
		case VK_XBUTTON2: return L"Side Button 2";
		case VK_INSERT: return L"Insert";
		case VK_DELETE: return L"Delete";
		case VK_HOME: return L"Home";
		case VK_END: return L"End";
		case VK_PRIOR: return L"Page Up";
		case VK_NEXT: return L"Page Down";
		case VK_TAB: return L"Tab";
		case VK_CAPITAL: return L"Caps Lock";
		case VK_SHIFT: return L"Shift";
		case VK_LSHIFT: return L"LShift";
		case VK_RSHIFT: return L"RShift";
		case VK_CONTROL: return L"Ctrl";
		case VK_LCONTROL: return L"LCtrl";
		case VK_RCONTROL: return L"RCtrl";
		case VK_MENU: return L"Alt";
		case VK_LMENU: return L"LAlt";
		case VK_RMENU: return L"RAlt";
		case VK_SPACE: return L"Space";
		case VK_OEM_3: return L"Tilde";
		default:
			swprintf_s(buf, L"VK %02X", vk);
			return buf;
		}
	}

	inline bool in_zone(fvector2d m, fvector2d p, fvector2d s) {
		return m.x >= p.x && m.y >= p.y && m.x <= p.x + s.x && m.y <= p.y + s.y;
	}

	static bool lmb_down() {
		return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	}

	static fvector2d cursor_pos() {
		if (render::controller) {
			fvector2d m = render::controller->get_mouse_position();
			if (m.x != 0 || m.y != 0)
				return m;
		}
		POINT p{};
		GetCursorPos(&p);
		HWND w = FindWindowW(L"UnrealWindow", 0);
		if (w) {
			ScreenToClient(w, &p);
			RECT c{};
			GetClientRect(w, &c);
			double sx = (c.right > 0) ? render::screen_size.x / (double)c.right : 1.0;
			double sy = (c.bottom > 0) ? render::screen_size.y / (double)c.bottom : 1.0;
			return fvector2d((double)p.x * sx, (double)p.y * sy);
		}
		return fvector2d((double)p.x, (double)p.y);
	}

	static void checkbox(fvector2d row_pos, const wchar_t* label, bool* value, fvector2d mouse, bool clicked) {
		fvector2d box_pos = { row_pos.x, row_pos.y };
		fvector2d box_size = { 15.0, 15.0 };
		fvector2d hit_size = { 190.0, 18.0 };

		if (clicked && in_zone(mouse, box_pos, hit_size))
			*value = !*value;

		if (*value) {

			render::filled_box(box_pos, box_size, flinearcolor(0.82f, 0.02f, 0.02f, 1.0f));
		}
		else {

			render::filled_box(box_pos, box_size, flinearcolor(0.12f, 0.12f, 0.12f, 1.0f));
			render::rect(box_pos, box_size, flinearcolor(0.20f, 0.20f, 0.20f, 1.0f), 1.0f);
		}

		auto text_color = *value ? flinearcolor(1.0f, 1.0f, 1.0f, 1.0f) : flinearcolor(0.85f, 0.85f, 0.85f, 1.0f);
		render::text(fstring(label), fvector2d(box_pos.x + 22.0, box_pos.y - 1.0), text_color, false, false, false);
	}

	static void slider(fvector2d row_pos, const wchar_t* label, float* value, float min_v, float max_v,
		fvector2d mouse, bool down, bool clicked)
	{
		const float track_w = 165.0f;
		const float track_h = 3.0f;
		const float track_x = (float)row_pos.x;
		const float track_y = (float)row_pos.y + 17.0f;
		const float knob_radius = 5.5f;

		render::text(fstring(label), fvector2d(row_pos.x, row_pos.y), flinearcolor(0.88f, 0.88f, 0.88f, 1.0f), false, false, false);

		fvector2d hit_pos = { track_x - 4.0, track_y - 8.0 };
		fvector2d hit_size = { track_w + 8.0, track_h + 16.0 };

		if (clicked && in_zone(mouse, hit_pos, hit_size))
			slider_drag = value;
		if (!down)
			slider_drag = nullptr;

		if (slider_drag == value) {
			float t = (float)((mouse.x - track_x) / track_w);
			if (t < 0.f) t = 0.f;
			if (t > 1.f) t = 1.f;
			*value = min_v + t * (max_v - min_v);
		}

		float range = max_v - min_v;
		float t = (range > 0.f) ? (*value - min_v) / range : 0.f;
		if (t < 0.f) t = 0.f;
		if (t > 1.f) t = 1.f;

		if (track_w * t > 0.0f) {
			render::filled_box(fvector2d(track_x, track_y), fvector2d(track_w * t, track_h), flinearcolor(0.82f, 0.02f, 0.02f, 1.0f));
		}

		if (track_w * (1.0f - t) > 0.0f) {
			render::filled_box(fvector2d(track_x + track_w * t, track_y), fvector2d(track_w * (1.0f - t), track_h), flinearcolor(0.16f, 0.16f, 0.16f, 1.0f));
		}

		float kx = track_x + track_w * t;
		float ky = track_y + track_h * 0.5f;
		render::filled_circle(fvector2d(kx, ky), knob_radius, flinearcolor(0.88f, 0.04f, 0.04f, 1.0f));

		wchar_t buf[32];
		swprintf_s(buf, L"%.0f", *value);
		auto val_size = render::text_size(fstring(buf));
		render::text(fstring(buf), fvector2d(track_x + track_w - val_size.x, track_y + 8.0), flinearcolor(0.88f, 0.88f, 0.88f, 1.0f), false, false, false);
	}

	static void combobox(fvector2d row_pos, const wchar_t* label, int* selected, const wchar_t** items, int item_count,
		fvector2d mouse, bool clicked)
	{
		fvector2d box_pos = { row_pos.x, row_pos.y };
		fvector2d box_size = { 115.0, 22.0 };

		if (clicked && in_zone(mouse, box_pos, box_size)) {
			if (combo_open && combo_active_target == selected) {
				combo_open = false;
			}
			else {
				combo_open = true;
				combo_active_target = selected;
				combo_active_items = items;
				combo_active_count = item_count;
				combo_dropdown_pos = fvector2d(box_pos.x, box_pos.y + box_size.y + 2.0);
				combo_dropdown_size = fvector2d(box_size.x, 20.0 * item_count);
			}
		}

		render::filled_box(box_pos, box_size, flinearcolor(0.11f, 0.11f, 0.11f, 1.0f));
		render::rect(box_pos, box_size, flinearcolor(0.18f, 0.18f, 0.18f, 1.0f), 1.0f);

		if (*selected >= 0 && *selected < item_count) {
			render::text(fstring(items[*selected]), fvector2d(box_pos.x + box_size.x * 0.5, box_pos.y + 4.0), flinearcolor(0.88f, 0.88f, 0.88f, 1.0f), true, false, false);
		}

		render::text(fstring(label), fvector2d(box_pos.x + box_size.x + 12.0, box_pos.y + 4.0), flinearcolor(0.88f, 0.88f, 0.88f, 1.0f), false, false, false);
	}

	static bool button(fvector2d btn_pos, fvector2d btn_size, const wchar_t* label, fvector2d mouse, bool clicked) {
		bool hover = in_zone(mouse, btn_pos, btn_size);
		flinearcolor bg_col = hover ? flinearcolor(0.82f, 0.02f, 0.02f, 1.0f) : flinearcolor(0.14f, 0.14f, 0.14f, 1.0f);
		render::filled_box(btn_pos, btn_size, bg_col);
		render::rect(btn_pos, btn_size, flinearcolor(0.25f, 0.25f, 0.25f, 1.0f), 1.0f);
		render::text(fstring(label), fvector2d(btn_pos.x + btn_size.x * 0.5f, btn_pos.y + 4.0f), flinearcolor(1.f, 1.f, 1.f, 1.f), true, false, false);
		return clicked && hover;
	}

	static void keybind_button(fvector2d row_pos, int* key_var, fvector2d mouse, bool down, bool clicked) {
		fvector2d box_pos = { row_pos.x, row_pos.y };
		fvector2d box_size = { 115.0, 22.0 };

		bool is_capturing = (keybind_target == key_var);

		if (clicked && in_zone(mouse, box_pos, box_size)) {
			if (is_capturing) {
				keybind_target = nullptr;
				bind_armed = false;
			}
			else {
				keybind_target = key_var;
				bind_armed = false;
				combo_open = false;
			}
		}

		auto bg = is_capturing ? flinearcolor(0.82f, 0.02f, 0.02f, 1.0f) : flinearcolor(0.11f, 0.11f, 0.11f, 1.0f);
		render::filled_box(box_pos, box_size, bg);
		render::rect(box_pos, box_size, flinearcolor(0.18f, 0.18f, 0.18f, 1.0f), 1.0f);

		const wchar_t* text = is_capturing ? L"Press Key" : vk_name(*key_var);
		render::text(fstring(text), fvector2d(box_pos.x + box_size.x * 0.5, box_pos.y + 4.0), flinearcolor(1.0f, 1.0f, 1.0f, 1.0f), true, false, false);

		if (is_capturing) {
			if (!down)
				bind_armed = true;
			if (bind_armed) {
				if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
					keybind_target = nullptr;
					bind_armed = false;
				}
				else {

					if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) { *key_var = VK_LBUTTON; keybind_target = nullptr; bind_armed = false; return; }
					if (GetAsyncKeyState(VK_RBUTTON) & 0x8000) { *key_var = VK_RBUTTON; keybind_target = nullptr; bind_armed = false; return; }
					if (GetAsyncKeyState(VK_MBUTTON) & 0x8000) { *key_var = VK_MBUTTON; keybind_target = nullptr; bind_armed = false; return; }
					if (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) { *key_var = VK_XBUTTON1; keybind_target = nullptr; bind_armed = false; return; }
					if (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) { *key_var = VK_XBUTTON2; keybind_target = nullptr; bind_armed = false; return; }

					for (int vk = 0x08; vk <= 0xFE; vk++) {
						if (vk == VK_ESCAPE) continue;
						if (GetAsyncKeyState(vk) & 0x8000) {
							*key_var = vk;
							keybind_target = nullptr;
							bind_armed = false;
							break;
						}
					}
				}
			}
		}
	}

	static void render_combo_overlay(fvector2d mouse, bool clicked) {
		if (!combo_open || !combo_active_target || !combo_active_items || combo_active_count <= 0)
			return;

		render::filled_box(combo_dropdown_pos, combo_dropdown_size, flinearcolor(0.09f, 0.09f, 0.09f, 0.98f));
		render::rect(combo_dropdown_pos, combo_dropdown_size, flinearcolor(0.20f, 0.20f, 0.20f, 1.0f), 1.0f);

		const float item_h = 20.0f;
		bool item_clicked = false;

		for (int i = 0; i < combo_active_count; i++) {
			fvector2d ipos = { combo_dropdown_pos.x, combo_dropdown_pos.y + i * item_h };
			fvector2d isize = { combo_dropdown_size.x, item_h };
			bool hover = in_zone(mouse, ipos, isize);
			bool selected = (*combo_active_target == i);

			if (hover || selected) {
				render::filled_box(ipos, isize, selected ? flinearcolor(0.82f, 0.02f, 0.02f, 1.0f) : flinearcolor(0.16f, 0.16f, 0.16f, 1.0f));
			}

			auto fg = (hover || selected) ? flinearcolor(1.0f, 1.0f, 1.0f, 1.0f) : flinearcolor(0.80f, 0.80f, 0.80f, 1.0f);
			render::text(fstring(combo_active_items[i]), fvector2d(ipos.x + isize.x * 0.5, ipos.y + 3.0), fg, true, false, false);

			if (clicked && hover) {
				*combo_active_target = i;
				combo_open = false;
				item_clicked = true;
			}
		}

		if (clicked && !item_clicked && !in_zone(mouse, combo_dropdown_pos, combo_dropdown_size)) {
			combo_open = false;
		}
	}

	static void run(ucanvas* canvas) {
		SPOOF_FUNC;

		if (!render::show_menu || !render::canvas)
			return;

		fvector2d mouse = cursor_pos();
		bool down = lmb_down();

		static bool was_down = false;
		bool clicked = down && !was_down;
		was_down = down;

		static bool dragging = false;
		static fvector2d drag_off = { 0, 0 };
		fvector2d header_pos = pos;
		fvector2d header_size = { MENU_W, HEADER_H };

		if (clicked && in_zone(mouse, header_pos, header_size)) {
			dragging = true;
			drag_off = { mouse.x - pos.x, mouse.y - pos.y };
		}
		if (!down)
			dragging = false;
		if (dragging) {
			pos.x = mouse.x - drag_off.x;
			pos.y = mouse.y - drag_off.y;
			if (pos.x < 0) pos.x = 0;
			if (pos.y < 0) pos.y = 0;
			if (pos.x > render::screen_size.x - MENU_W) pos.x = render::screen_size.x - MENU_W;
			if (pos.y > render::screen_size.y - HEADER_H) pos.y = render::screen_size.y - HEADER_H;
		}

		render::filled_box(pos, fvector2d(MENU_W, MENU_H), flinearcolor(0.06f, 0.06f, 0.07f, 0.98f));
		render::rect(pos, fvector2d(MENU_W, MENU_H), flinearcolor(0.12f, 0.12f, 0.12f, 1.0f), 1.0f);

		render::text(fstring(L"internal"), fvector2d(pos.x + 14.0, pos.y + 6.0), flinearcolor(0.85f, 0.85f, 0.85f, 1.0f), false, false, false);

		render::filled_box(fvector2d(pos.x, pos.y + 26.0), fvector2d(MENU_W, 2.0), flinearcolor(0.68f, 0.92f, 0.0f, 1.0f));

		render::line(fvector2d(pos.x + SIDEBAR_W, pos.y + 28.0), fvector2d(pos.x + SIDEBAR_W, pos.y + MENU_H), flinearcolor(0.15f, 0.15f, 0.15f, 1.0f), 1.0f);

		const wchar_t* tab_names[] = {
			L"Aimbot",
			L"Players",
			L"World",
			L"Exploits",
			L"Pickaxe",
			L"Model",
			L"Skins",
			L"Configs"
		};
		constexpr int tab_count = 8;
		const float tab_w = 112.0f;
		const float tab_h = 28.0f;
		const float tab_x = pos.x + 11.0f;
		const float tab_start_y = pos.y + 40.0f;
		const float tab_step = 36.0f;

		for (int i = 0; i < tab_count; i++) {
			fvector2d bpos = { tab_x, tab_start_y + i * tab_step };
			fvector2d bsize = { tab_w, tab_h };
			bool selected = (active_tab == i);
			bool hover = in_zone(mouse, bpos, bsize);

			if (clicked && hover) {
				active_tab = i;
				combo_open = false;
				keybind_target = nullptr;
			}

			flinearcolor bg_col;
			if (selected)
				bg_col = flinearcolor(0.82f, 0.02f, 0.02f, 1.0f);
			else if (hover)
				bg_col = flinearcolor(0.15f, 0.15f, 0.15f, 1.0f);
			else
				bg_col = flinearcolor(0.11f, 0.11f, 0.11f, 1.0f);

			render::filled_box(bpos, bsize, bg_col);

			auto fg_col = selected ? flinearcolor(1.0f, 1.0f, 1.0f, 1.0f) : flinearcolor(0.75f, 0.75f, 0.75f, 1.0f);
			render::text(fstring(tab_names[i]), fvector2d(bpos.x + bsize.x * 0.5, bpos.y + 6.0), fg_col, true, false, false);
		}

		const float col1_x = pos.x + SIDEBAR_W + 18.0f;
		const float col2_x = pos.x + SIDEBAR_W + 245.0f;
		const float start_y = pos.y + 40.0f;

		if (active_tab == 3) {

			float y1 = start_y;
			checkbox(fvector2d(col1_x, y1), L"Magic Bullet", &settings::exploits::magic_bullet, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"No Recoil", &settings::exploits::no_recoil, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"No Reload", &settings::exploits::no_reload, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Rapid Fire", &settings::exploits::rapid_fire, mouse, clicked); y1 += 26.0f;
			slider(fvector2d(col1_x, y1), L"Rapid Val", &settings::exploits::rapid_val, 1.0f, 50.0f, mouse, down, clicked);

			float y2 = start_y;
			checkbox(fvector2d(col2_x, y2), L"Car Fly", &settings::exploits::car_fly, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Fov Changer", &settings::exploits::fov_changer, mouse, clicked); y2 += 26.0f;
			slider(fvector2d(col2_x, y2), L"Extra FOV", &settings::exploits::extra_fov, 60.0f, 140.0f, mouse, down, clicked); y2 += 44.0f;
			checkbox(fvector2d(col2_x, y2), L"TP All", &settings::exploits::tp_all, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Spinbot", &settings::exploits::spinbot, mouse, clicked); y2 += 26.0f;

			static const wchar_t* spin_modes[] = { L"Clientside", L"Serverside", L"Vehicle" };
			combobox(fvector2d(col2_x, y2), L"Spin Mode", &settings::exploits::spin_mode, spin_modes, 3, mouse, clicked); y2 += 32.0f;

			slider(fvector2d(col2_x, y2), L"Spin Speed", &settings::exploits::spin_speed, 10.0f, 360.0f, mouse, down, clicked); y2 += 44.0f;
			checkbox(fvector2d(col2_x, y2), L"Vehicle Magnet", &settings::exploits::vehicle_magnet, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Freeze Player", &settings::exploits::freeze_player, mouse, clicked); y2 += 26.0f;
			keybind_button(fvector2d(col2_x, y2), &settings::exploits::freeze_key, mouse, down, clicked); y2 += 28.0f;
			checkbox(fvector2d(col2_x, y2), L"Silent Weakspot", &settings::exploits::silent_weakspot, mouse, clicked);
		}

		else if (active_tab == 0) {
			float y1 = start_y;
			checkbox(fvector2d(col1_x, y1), L"Enable Aimbot", &settings::aim::enable, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Visible Check", &settings::aim::visible_only, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Triggerbot", &settings::aim::triggerbot, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Show FOV Circle", &settings::aim::show_fov, mouse, clicked); y1 += 26.0f;
			slider(fvector2d(col1_x, y1), L"FOV Radius", &settings::aim::fov_radius, 20.0f, 500.0f, mouse, down, clicked); y1 += 44.0f;
			slider(fvector2d(col1_x, y1), L"Smoothness", &settings::aim::smoothness, 1.0f, 30.0f, mouse, down, clicked);

			float y2 = start_y;
			static const wchar_t* aim_bones[] = { L"Head", L"Chest", L"Pelvis" };
			static int bone_idx = 0;
			combobox(fvector2d(col2_x, y2), L"Target Bone", &bone_idx, aim_bones, 3, mouse, clicked);
			settings::aim::bone_id = (bone_idx == 0) ? 67 : (bone_idx == 1 ? 7 : 2);
			y2 += 32.0f;
			keybind_button(fvector2d(col2_x, y2), &settings::aim::aim_key, mouse, down, clicked);
			render::text(fstring(L"Aim Key"), fvector2d(col2_x + 124.0, y2 + 4.0), flinearcolor(0.88f, 0.88f, 0.88f, 1.0f), false, false, false);
			y2 += 30.0f;
			checkbox(fvector2d(col2_x, y2), L"Crosshair", &settings::misc::crosshair, mouse, clicked); y2 += 26.0f;
			slider(fvector2d(col2_x, y2), L"Crosshair Size", &settings::misc::crosshair_thickness, 1.0f, 10.0f, mouse, down, clicked);
		}

		else if (active_tab == 1) {
			float y1 = start_y;
			checkbox(fvector2d(col1_x, y1), L"Enable ESP", &settings::player::enable, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"2D Box", &settings::player::box, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Corner Box", &settings::player::corner_box, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"3D Box", &settings::player::box_3d, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Skeleton ESP", &settings::player::skeleton, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Circle Head", &settings::player::circle_head, mouse, clicked); y1 += 26.0f; 
			checkbox(fvector2d(col1_x, y1), L"Fill Box", &settings::player::fill_box, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Health Bar", &settings::player::health_bar, mouse, clicked);

			float y2 = start_y;
			checkbox(fvector2d(col2_x, y2), L"Tracers", &settings::player::tracers, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Name ESP", &settings::player::name, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Rainbow ESP", &settings::player::rainbow_esp, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Lobby ESP", &settings::player::lobby_esp, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Self ESP", &settings::player::self_esp, mouse, clicked); y2 += 30.0f;
			slider(fvector2d(col2_x, y2), L"Max Distance", &settings::player::max_distance, 50.0f, 500.0f, mouse, down, clicked);
		}

		else if (active_tab == 2) {
			float y1 = start_y;
			checkbox(fvector2d(col1_x, y1), L"Enable Containers", &settings::world::containers, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Chests", &settings::world::chest, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Ammo Boxes", &settings::world::ammo_box, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Coolers & Food", &settings::world::cooler_and_food, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Safes", &settings::world::safe, mouse, clicked);

			float y2 = start_y;
			checkbox(fvector2d(col2_x, y2), L"Enable Pickups", &settings::world::pickups, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Common / Uncommon", &settings::world::common, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Rare", &settings::world::rare, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Epic", &settings::world::epic, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Legendary / Mythic", &settings::world::legendary, mouse, clicked); y2 += 30.0f;
			slider(fvector2d(col2_x, y2), L"World Distance", &settings::world::max_distance, 50.0f, 500.0f, mouse, down, clicked);
		}

		else if (active_tab == 4) {
			float y1 = start_y;
			checkbox(fvector2d(col1_x, y1), L"Silent Weakspot", &settings::pickaxe::silent_weakspot, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Instant Break", &settings::pickaxe::instant_break, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Auto Hit Weakspot", &settings::pickaxe::auto_hit_weakspot, mouse, clicked); y1 += 26.0f;
			slider(fvector2d(col1_x, y1), L"Pickaxe Range", &settings::pickaxe::range, 50.0f, 300.0f, mouse, down, clicked);

			float y2 = start_y;
			checkbox(fvector2d(col2_x, y2), L"Weakspot Circle", &settings::pickaxe::weakspot_circle, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Weakspot Box", &settings::pickaxe::weakspot_box, mouse, clicked);
		}

		else if (active_tab == 5) {
			float y1 = start_y;
			checkbox(fvector2d(col1_x, y1), L"T-Pose", &settings::model::tpose, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Speedhack", &settings::model::speedhack, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"China Hat", &settings::model::china_hat, mouse, clicked);

			float y2 = start_y;
			checkbox(fvector2d(col2_x, y2), L"Double Pump", &settings::model::doublepump, mouse, clicked); y2 += 26.0f;
			checkbox(fvector2d(col2_x, y2), L"Custom Dilation", &settings::model::custom_dilation, mouse, clicked); y2 += 26.0f;
			slider(fvector2d(col2_x, y2), L"Time Scale", &settings::model::dilation_scale, 0.1f, 5.0f, mouse, down, clicked);
		}

		else if (active_tab == 6) {
			float y1 = start_y;
			checkbox(fvector2d(col1_x, y1), L"Enable Skinchanger", &settings::skinchanger::enabled, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"Lobby Skinchanger", &settings::skinchanger::lobby_changer, mouse, clicked); y1 += 26.0f;
			checkbox(fvector2d(col1_x, y1), L"In-Game Skinchanger", &settings::skinchanger::game_changer, mouse, clicked); y1 += 30.0f;

			static const wchar_t* skin_display_names[PRESET_SKINS_COUNT];
			static bool names_init = false;
			if (!names_init) {
				for (int i = 0; i < PRESET_SKINS_COUNT; i++) {
					skin_display_names[i] = PRESET_SKINS[i].display_name;
				}
				names_init = true;
			}

			combobox(fvector2d(col1_x, y1), L"Preset Skin", &settings::skinchanger::selected_skin, skin_display_names, PRESET_SKINS_COUNT, mouse, clicked); y1 += 34.0f;

			if (button(fvector2d(col1_x, y1), fvector2d(180.0, 24.0), L"Apply Selected Skin", mouse, clicked)) {
				settings::skinchanger::enabled = true;
				settings::skinchanger::apply_requested = true;
			}
			y1 += 32.0f;

			float y2 = start_y;
			if (button(fvector2d(col2_x, y2), fvector2d(190.0, 24.0), L"Steal Lobby Skin (Party)", mouse, clicked)) {
				settings::skinchanger::enabled = true;
				settings::skinchanger::steal_lobby_skin = true;
			}
			y2 += 32.0f;

			if (button(fvector2d(col2_x, y2), fvector2d(190.0, 24.0), L"Steal In-Game Skin", mouse, clicked)) {
				settings::skinchanger::enabled = true;
				settings::skinchanger::steal_game_skin = true;
			}
			y2 += 36.0f;

			fvector2d info_pos = { col2_x, y2 };
			fvector2d info_size = { 190.0, 95.0 };
			render::filled_box(info_pos, info_size, flinearcolor(0.08f, 0.08f, 0.08f, 1.0f));
			render::rect(info_pos, info_size, flinearcolor(0.2f, 0.2f, 0.2f, 1.0f), 1.0f);

			render::text(fstring(L"Skin Changer Status:"), fvector2d(col2_x + 8.0, y2 + 6.0), flinearcolor(0.68f, 0.92f, 0.0f, 1.0f), false, false, false);

			wchar_t skin_str[128];
			swprintf_s(skin_str, L"Active: %s", settings::skinchanger::current_skin_name);
			render::text(fstring(skin_str), fvector2d(col2_x + 8.0, y2 + 26.0), flinearcolor(1.f, 1.f, 1.f, 1.f), false, false, false);

			render::text(fstring(L"Works in Lobby Mannequins"), fvector2d(col2_x + 8.0, y2 + 46.0), flinearcolor(0.7f, 0.7f, 0.7f, 1.0f), false, false, false);
			render::text(fstring(L"& In-Game Pawns"), fvector2d(col2_x + 8.0, y2 + 62.0), flinearcolor(0.7f, 0.7f, 0.7f, 1.0f), false, false, false);
		}

		else if (active_tab == 7) {
			float y1 = start_y;
			keybind_button(fvector2d(col1_x, y1), &settings::ui::menu_key, mouse, down, clicked);
			render::text(fstring(L"Menu Toggle Key"), fvector2d(col1_x + 124.0, y1 + 4.0), flinearcolor(0.88f, 0.88f, 0.88f, 1.0f), false, false, false);
		}

		render_combo_overlay(mouse, clicked);

		render::filled_circle(mouse, 3.5f, flinearcolor(0.88f, 0.04f, 0.04f, 1.0f));
	}
}
