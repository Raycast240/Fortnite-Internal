#define _CRT_SECURE_NO_WARNINGS
#pragma once
#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <string>

HMODULE g_module = nullptr;

bool is_fortnite_focused()
{
	HWND hwnd = IFH(GetForegroundWindow)();
	if (!hwnd) return false;
	wchar_t class_name[256];
	IFH(GetClassNameW)(hwnd, class_name, 256);
	return wcsstr(class_name, L"UnrealWindow") != 0;
}

namespace sobed { void unload(); }

#include "../features/esp/esp.h"
#include "../features/aim/aimbot.h"
#include "../features/exploits/exploits.h"
#include "../features/world/world_esp.h"
#include "../features/skinchanger/skinchanger.h"
#include "../features/menu/menu.h"

void vsobed(ugameviewportclient* viewport, ucanvas* canvas) {
	SPOOF_FUNC;

	if (!viewport || !canvas || !valid_pointer(reinterpret_cast<uintptr_t>(viewport)) || !valid_pointer(reinterpret_cast<uintptr_t>(canvas)))
		return;

	auto screen_size = fvector2d((double)canvas->clip_x(), (double)canvas->clip_y());
	if (screen_size.x < 1 || screen_size.y < 1) {
		screen_size.x = (double)GetSystemMetrics(SM_CXSCREEN);
		screen_size.y = (double)GetSystemMetrics(SM_CYSCREEN);
	}
	render::screen_size = screen_size;
	auto center = fvector2d((double)screen_size.x / 2, (double)screen_size.y / 2);

	auto world = viewport->get_world();
	if (!world || !valid_pointer(reinterpret_cast<uintptr_t>(world))) return;

	static uintptr_t last_world = 0;
	static uint64_t world_start_time = 0;
	if (reinterpret_cast<uintptr_t>(world) != last_world) {
		last_world = reinterpret_cast<uintptr_t>(world);
		world_start_time = GetTickCount64();
	}

	if (!defines::game_statics || !valid_pointer(reinterpret_cast<uintptr_t>(defines::game_statics))) {
		defines::init();
		if (!defines::game_statics) return;
	}

	auto game_instance = defines::game_statics->get_game_instance(world);
	if (!game_instance || !valid_pointer(reinterpret_cast<uintptr_t>(game_instance))) return;

	auto controller = defines::game_statics->get_player_controller(world, 0);
	if (!controller || !valid_pointer(reinterpret_cast<uintptr_t>(controller))) return;

	auto local_pawn = controller->get_pawn();
	if (local_pawn && !valid_pointer(reinterpret_cast<uintptr_t>(local_pawn)))
		local_pawn = nullptr;

	auto camera_manager = defines::game_statics->get_player_camera_manager(world, 0);
	if (camera_manager && !valid_pointer(reinterpret_cast<uintptr_t>(camera_manager)))
		camera_manager = nullptr;

	render::world = world;
	render::canvas = canvas;
	render::controller = controller;
	render::screen_center = center;
	render::screen_size = screen_size;

	if (render::is_menu_toggle_clicked()) render::show_menu = !render::show_menu;

	auto camera_location = camera_manager ? camera_manager->get_camera_location() : fvector();
	auto camera_rotation = camera_manager ? camera_manager->get_camera_rotation() : frotator();
	auto camera_fov = camera_manager ? camera_manager->get_fov_angle() : 90.0f;
	(void)camera_rotation;

	skinchanger::run(world, local_pawn);

	const bool world_loaded = (GetTickCount64() - world_start_time >= 3500);

	if (is_fortnite_focused() && world_loaded) {
		aimbot::run(controller, local_pawn, world, camera_location, center, screen_size, camera_fov);
		esp_player::run(controller, local_pawn, world, camera_location, center, screen_size, camera_fov);
		exploits::run(local_pawn, controller, camera_manager, world);
		world_esp::run(world, controller, camera_location);

		if (settings::misc::crosshair) {
			float t = settings::misc::crosshair_thickness;
			if (t < 1.f) t = 1.f;
			const float arm = 10.f;
			auto col = flinearcolor(0.53f, 0.81f, 0.94f, 1.f);
			render::line(fvector2d(center.x - arm, center.y), fvector2d(center.x + arm, center.y), col, t);
			render::line(fvector2d(center.x, center.y - arm), fvector2d(center.x, center.y + arm), col, t);
		}
	}

	menu::run(canvas);
}

namespace sobed {
	bool enabled = true;
	using draw_transition_sim = void(__fastcall*)(ugameviewportclient*, ucanvas*);
	draw_transition_sim draw_transition_o = nullptr;
	void* original_vtable = nullptr;
	ugameviewportclient* cached_viewport = nullptr;

	void draw_transition(ugameviewportclient* viewport, ucanvas* canvas) {
		if (enabled) {
			__try {
				vsobed(viewport, canvas);
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {}
		}
		return draw_transition_o(viewport, canvas);
	}

	void restore() {
		enabled = false;
		if (cached_viewport && original_vtable)
			*(void**)cached_viewport = original_vtable;
	}

	DWORD WINAPI unload_thread(LPVOID)
	{
		Sleep(1000);
		sobed::restore();
		Sleep(1000);
		FreeLibraryAndExitThread(g_module, 0);
		return 0;
	}

	void unload() {
		static bool unloading = false;
		if (unloading) return;
		unloading = true;
		CreateThread(nullptr, 0, unload_thread, nullptr, 0, nullptr);
	}

	static void init() {
		SPOOF_FUNC;

		game = (uintptr_t)(__readgsqword(0x60) + 0x10);
		if (!game)
			return;
		auto engine = (uengine*)uobject::static_find_object(nullptr, nullptr, L"/Engine/Transient.FortEngine_2147482646", false);
		if (!engine) engine = (uengine*)uobject::static_find_object(nullptr, nullptr, L"FortEngine", false);
		if (!engine && globals::GEngine) {
			safe_read<uengine*>(game + globals::GEngine, &engine);
		}
		if (!engine) return;

		auto viewportclient = engine->ViewportClient();
		if (!viewportclient) return;
		defines::init();

		auto world = viewportclient->get_world();
		if (!world) {
			world = reinterpret_cast<uworld*>(decrypt_world(game));
		}
		if (world) {

			auto game_instance = defines::game_statics->get_game_instance(world);
			auto local_player = game_instance->get_local_players()[0];

			auto controller = defines::game_statics->get_player_controller(world, std::int32_t(0));

			auto viewport = local_player->get_viewport();

			auto custom_font = (uobject*)uobject::static_find_object(nullptr, nullptr, L"Impact", false);
			if (!custom_font) custom_font = (uobject*)uobject::static_find_object(nullptr, nullptr, L"ImpactRegular", false);
			if (!custom_font) custom_font = (uobject*)uobject::static_find_object(nullptr, nullptr, L"/Game/UI/Foundation/Fonts/BurbankBig-CondensedBlack.BurbankBig-CondensedBlack", false);
			render::font = custom_font ? custom_font : engine->get_font();

			cached_viewport = viewport;
			original_vtable = *(void**)viewport;
			draw_transition_o = vmt<draw_transition_sim>(viewport, (void*)&draw_transition, 0x67);
		}
	}
}
