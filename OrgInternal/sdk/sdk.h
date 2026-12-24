#pragma once
#include "..\vector\vector.h"
#include "..\mem\skcrypter.h"
#include "offsets.h"
#include "../mem/memory.h"

inline std::uintptr_t resolve_module_base() {
	return *(std::uintptr_t*)(__readgsqword(0x60) + 0x10);
}

inline std::uintptr_t find_pattern(const unsigned char* bytes, const char* mask) {
	std::uintptr_t base = resolve_module_base();
	if (!base) return 0;

	auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
	auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;

	const size_t mask_len = strlen(mask);
	auto section = IMAGE_FIRST_SECTION(nt);
	for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++) {
		const IMAGE_SECTION_HEADER& sec = section[i];
		if (!(sec.Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;

		std::uintptr_t start = base + sec.VirtualAddress;
		size_t size = sec.Misc.VirtualSize ? sec.Misc.VirtualSize : sec.SizeOfRawData;
		if (size < mask_len) continue;

		for (size_t j = 0; j <= size - mask_len; j++) {
			bool matched = true;
			__try {
				for (size_t k = 0; k < mask_len; k++) {
					if (mask[k] == 'x' && bytes[k] != *(unsigned char*)(start + j + k)) {
						matched = false;
						break;
					}
				}
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
				matched = false;
			}
			if (matched) return start + j;
		}
	}
	return 0;
}

struct ftextdata {
	char pad_0[0x38];
	wchar_t* name;
	__int32 length;
};

struct ftext {
	ftextdata* data;
	char pad_0[0x10];

	wchar_t* c_str() const {
		if (this->data) {
			return data->name;
		}

		return nullptr;
	}
};

template <class type>
struct tarray {
public:
	tarray() { this->data = nullptr; this->count = this->max = 0;  };

	type* data;
	std::int32_t count, max;

	type& operator[](int i) {
		return this->data[i];
	};

	int size() {
		return this->count;
	}

	bool valid(int i) {
		return bool(i < this->count);
	}
};

struct fstring : private tarray<wchar_t> {
	fstring() {};
	fstring(const wchar_t* other) {
		this->max = this->count = *other ? static_cast<int>(std::wcslen(other)) + 1 : 0;

		if (this->count)
			this->data = const_cast<wchar_t*>(other);
	};

	wchar_t* c_str() {
		return this->data;
	}

	bool valid() {
		return this->data != nullptr;
	}
};

struct fmatrix {
	double m[4][4];
};

struct fvector {
	fvector() : x(), y(), z() {}
	fvector(double _x, double _y, double _z) : x(_x), y(_y), z(_z) {}

	double x, y, z;

	operator bool() { return bool(this->x && this->y && this->z); }
	bool operator==(fvector in) { return bool(this->x == in.x && this->y == in.y && this->z == in.z); }
	fvector operator+(fvector in) { return fvector(this->x + in.x, this->y + in.y, this->z + in.z); }
	fvector operator-(fvector in) { return fvector(this->x - in.x, this->y - in.y, this->z - in.z); }
};

struct fvector2d {
	fvector2d() : x(), y() {}
	fvector2d(double _x, double _y) : x(_x), y(_y) {}

	double x, y;

	operator bool() { return bool(this->x && this->y); }
	bool operator==(fvector2d in) { return bool(this->x == in.x && this->y == in.y); }
	fvector2d operator+(fvector2d in) { return fvector2d(this->x + in.x, this->y + in.y); }
	fvector2d operator-(fvector2d in) { return fvector2d(this->x - in.x, this->y - in.y); }
};

struct frotator {
	frotator() : pitch(), yaw(), roll() {}
	frotator(double _pitch, double _yaw, double _roll) : pitch(_pitch), yaw(_yaw), roll(_roll) {}

	double pitch, yaw, roll;

	operator bool() { return bool(this->pitch && this->yaw); }
	bool operator==(frotator in) { return bool(this->pitch == in.pitch && this->yaw == in.yaw && this->roll == in.roll); }
	frotator operator+(frotator in) { return frotator(this->pitch + in.pitch, this->yaw + in.yaw, this->roll + in.roll); }
	frotator operator-(frotator in) { return frotator(this->pitch - in.pitch, this->yaw - in.yaw, this->roll - in.roll); }
};

frotator VectorToRotator(const fvector& dir)
{
	frotator rot = { 0, 0, 0 };

	rot.pitch = -atan2(dir.z, sqrt(dir.x * dir.x + dir.y * dir.y)) * (180.0f / 3.14159265358979323846);
	rot.yaw = atan2(dir.y, dir.x) * (180.0f / 3.14159265358979323846);
	rot.roll = 0.0f;

	return rot;
}

struct flinearcolor {
	flinearcolor() : r(), g(), b(), a() {}
	flinearcolor(float _r, float _g, float _b, float _a) : r(_r), g(_g), b(_b), a(_a) {}

	float r, g, b, a;

	operator bool() { return bool(this->r || this->g || this->b || this->a); }
	bool operator==(flinearcolor in) { return bool(this->r == in.r && this->g == in.g && this->b == in.b && this->a == in.a); }
};

struct fminimalviewinfo {
	fvector location;
	frotator rotation;
	float fov;
};

struct fname {
	fname() : index() {}
	fname(std::uint32_t _index) : index(_index) {}

	std::uint32_t index;
};

struct fkey {
	fname name;
	std::uint8_t details[20];
};

inline void safe_invoke_pe(void* pe, void* obj, void* fn, void* args) {
	__try {
		reinterpret_cast<void(*)(void*, void*, void*)>(pe)(obj, fn, args);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {}
}

inline void* safe_invoke_sfo(void* fn_addr, __int64 klass, __int64 outer, void* fname, int exact) {
	__try {
		return reinterpret_cast<void*(*)(__int64, __int64, void*, int)>(fn_addr)(klass, outer, fname, exact);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return nullptr;
	}
}

struct StringOBJ
{
	__int64 Data;
	int Len;
	int Max;
};

class uobject {
public:
	fname get_name() {
		return read<fname>(std::uintptr_t(this) + 0x18);
	}

	template <class Type>
	static Type FindObjectSingle(const wchar_t* Name, uobject* Outer = nullptr)
	{
		return reinterpret_cast<Type>(uobject::static_find_object(nullptr, Outer, Name, false));
	}

	static uobject* find_object(const wchar_t* name, uobject* outer = nullptr) {
		return reinterpret_cast<uobject*>(uobject::static_find_objecttwo(nullptr, outer, name));
	}

	static uobject* static_find_objecttwo(uobject* klass, uobject* outer, const wchar_t* name) {
		if (!name) return nullptr;
		StringOBJ fname;
		fname.Data = reinterpret_cast<__int64>(name);
		fname.Len = static_cast<int>(wcslen(name));
		fname.Max = fname.Len + 1;

		auto fn_addr = resolve_module_base() + offsets::StaticFindObject;
		if (!fn_addr) return nullptr;

		return reinterpret_cast<uobject*>(
			safe_invoke_sfo(
				reinterpret_cast<void*>(fn_addr),
				reinterpret_cast<__int64>(klass),
				reinterpret_cast<__int64>(outer),
				&fname,
				0
			)
		);
	}

	static uobject* static_find_object(uobject* klass, uobject* outer, const wchar_t* name, bool exact) {
		if (!name) return nullptr;
		StringOBJ fname;
		fname.Data = reinterpret_cast<__int64>(name);
		fname.Len = static_cast<int>(wcslen(name));
		fname.Max = fname.Len + 1;

		auto fn_addr = resolve_module_base() + offsets::StaticFindObject;
		if (!fn_addr) return nullptr;

		return reinterpret_cast<uobject*>(
			safe_invoke_sfo(
				reinterpret_cast<void*>(fn_addr),
				reinterpret_cast<__int64>(klass),
				reinterpret_cast<__int64>(outer),
				&fname,
				exact ? 1 : 0
			)
		);
	}

	void process_event(uobject* function, void* args) {
		if (!this || !function) return;
		static const unsigned char pe_pattern[] = {
			0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53,
			0x48, 0x81, 0xEC, 0x00, 0x00, 0x00, 0x00,
			0x48, 0x8D, 0xAC, 0x24, 0x00, 0x00, 0x00, 0x00,
			0x4C, 0x89, 0xC6
		};
		static const char* pe_mask = "xxxxxxxxxxxxxxx????xxxx????xxx";
		static std::uintptr_t pe = find_pattern(pe_pattern, pe_mask);
		if (!pe)
			pe = resolve_module_base() + offsets::ProcessEvent;
		if (!pe) return;

		safe_invoke_pe(reinterpret_cast<void*>(pe), this, function, args);
	}
};

class ucanvas : public uobject {
public:
	float clip_x() {
		return read<float>(std::uintptr_t(this) + 0x30);
	}

	float clip_y() {
		return read<float>(std::uintptr_t(this) + 0x34);
	}

	fvector2d k2_text_size(uobject* render_font, fstring render_text, fvector2d scale) {
		if (!render_font) return fvector2d(0, 0);
		struct {
			uobject* render_font;
			fstring render_text;
			fvector2d scale;
			fvector2d return_value;
		} params = { render_font, render_text, scale };
		static uobject* function = nullptr;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"Canvas.K2_TextSize", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	void k2_draw_text(uobject* render_font, fstring render_text, fvector2d screen_position, fvector2d scale, flinearcolor render_color, float kerning, flinearcolor shadow_color, fvector2d shadow_offset, bool center_x, bool center_y, bool outlined, flinearcolor outline_color) {
		if (!render_font) return;
		struct {
			uobject* render_font;
			fstring render_text;
			fvector2d screen_position;
			fvector2d scale;
			flinearcolor render_color;
			float kerning;
			flinearcolor shadow_color;
			fvector2d shadow_offset;
			bool center_x;
			bool center_y;
			bool outlined;
			flinearcolor outline_color;
		} params = { render_font, render_text, screen_position, scale, render_color, kerning, shadow_color, shadow_offset, center_x, center_y, outlined, outline_color };
		static uobject* function = nullptr;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"Canvas.K2_DrawText", false);
		this->process_event(function, &params);
	}

	void k2_draw_line(fvector2d screen_position_a, fvector2d screen_position_b, float thickness, flinearcolor render_color) {
		struct {
			fvector2d screen_position_a;
			fvector2d screen_position_b;
			float thickness;
			flinearcolor render_color;
		} params = { screen_position_a, screen_position_b, thickness, render_color };
		static uobject* function = nullptr;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"Canvas.K2_DrawLine", false);  
		this->process_event(function, &params);
	}
};

class uworld : public uobject {
public:

};

class ugameviewportclient : public uobject {
public:
	uworld* get_world() {
		return read<uworld*>(std::uintptr_t(this) + 0x78);
	}
};

class uengine : public uobject {
public:
	ugameviewportclient* ViewportClient()
	{
		if (this + offsets::GameViewPort)
		{
			return *(ugameviewportclient**)(this + offsets::GameViewPort);
		}

		return nullptr;
	}
	uobject* get_font() {
		return read<uobject*>(std::uintptr_t(this) + 0x70);
	}
};

class item_definition : public uobject {
public:

	fort_item_tier get_tier() {

		return read<fort_item_tier>(std::uintptr_t(this) + 0x74);
	}

	ftext display_name() {

		return read<ftext>(std::uintptr_t(this) + 0x38);
	}
};

struct fortitementry { 
	char pad_0[0x18];
	item_definition* item_def;
	char pad_1[0x180];
};

class weapon : public uobject {
public:

	std::int32_t get_magazine_ammo_count() {
		struct {
			std::int32_t return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortWeapon.GetMagazineAmmoCount", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	std::int32_t bisreloading() {
		struct {
			std::int32_t return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortWeapon.IsReloading", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	std::int32_t get_bullets_per_clip() {
		struct {
			std::int32_t return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortWeapon.GetBulletsPerClip", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	item_definition* get_weapon_data() {
		struct {
			item_definition* return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortWeapon.GetWeaponData", false);
		this->process_event(function, &params);
		return params.return_value;
	}
};

class mesh : public uobject {
public:
	std::int32_t get_num_bones() {
		struct {
			std::int32_t return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"SkinnedMeshComponent.GetNumBones", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	fname GetBoneName(int32_t BoneIndex) {
		struct {
			int32_t BoneIndex;
			fname ReturnValue;
		} Params = {};

		Params.BoneIndex = BoneIndex;

		static uobject* Function;
		if (!Function) Function = uobject::static_find_object(nullptr, nullptr, L"SkinnedMeshComponent.GetBoneName", false);

		this->process_event(Function, &Params);

		return Params.ReturnValue;
	}

	fvector GetSocketLocation(fname InSocketName) {
		struct {
			fname InSocketName;
			fvector ReturnValue;
		} Params = {};

		Params.InSocketName = InSocketName;

		static uobject* Function;
		if (!Function) Function = uobject::static_find_object(nullptr, nullptr, L"SceneComponent.GetSocketLocation", false);

		this->process_event(Function, &Params);

		return Params.ReturnValue;
	}

	fvector get_bone_location(int32_t Index) {
		return GetSocketLocation(GetBoneName(Index));
	}
};

class actor : public uobject
{
public:
	void enable_input(uobject* playercontroller)
	{
		struct {
			uobject* playercontroller;
		} params = { playercontroller };

		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(nullptr, nullptr, L"Actor.EnableInput", false);

		if (function)
			this->process_event(function, &params);
	}

	bool set_actor_location(fvector new_location, bool sweep, uint8_t sweep_hit_result, bool teleport)
	{
		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(0, 0, L"Actor.K2_SetActorLocation", false);

		struct {
			fvector a1;
			bool a2;
			uint8_t a3;
			bool a4;
			bool ret;
		} params = { new_location, sweep, sweep_hit_result, teleport, false };

		if (function)
			this->process_event(function, &params);

		return params.ret;
	}

	bool k2_teleport_to(const fvector& DestLocation, const frotator& DestRotation)
	{
		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(0, 0, L"Actor.K2_TeleportTo", false);

		struct
		{
			fvector DestLocation;
			frotator DestRotation;
			bool ReturnValue;
		} params = { DestLocation, DestRotation, false };

		if (function)
			this->process_event(function, &params);

		return params.ReturnValue;
	}

	frotator get_control_rotation()
	{
		struct {
			frotator return_value;
		} params = { };

		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(nullptr, nullptr, L"Controller.GetControlRotation", false);

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}

	char get_team()
	{
		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(0, 0, L"FortniteGame.FortPawn.GetTeam", false);

		struct
		{
			char return_value;
		} params = { };

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}

	void disable_input(uobject* playercontroller)
	{
		struct {
			uobject* playercontroller;
		} params = { playercontroller };

		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(nullptr, nullptr, L"Actor.DisableInput", false);

		if (function)
			this->process_event(function, &params);
	}

	bool was_recently_rendered(float tolerance)
	{
		struct {
			float tolerance;
			bool return_value;
		} params = { tolerance, false };

		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(nullptr, nullptr, L"Actor.WasRecentlyRendered", false);

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}

	bool set_actor_rotation(frotator new_rotation, bool teleport_physics)
	{
		struct {
			frotator new_rotation;
			bool teleport_physics;
			bool return_value;
		} params = { new_rotation, teleport_physics, false };

		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(nullptr, nullptr, L"Actor.K2_SetActorRotation", false);

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}

	actor* get_instigator()
	{
		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(0, 0, L"Actor.GetInstigator", false);

		struct {
			actor* return_value;
		} params = { nullptr };

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}

	bool set_actor_location2(Vector3 new_location, bool sweep, uint8_t sweep_hit_result, bool teleport)
	{
		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(0, 0, L"Actor.K2_SetActorLocation", false);

		struct {
			Vector3 a1;
			bool a2;
			uint8_t a3;
			bool a4;
			bool ret;
		} params = { new_location, sweep, sweep_hit_result, teleport, false };

		if (function)
			this->process_event(function, &params);

		return params.ret;
	}

	bool k2_set_actor_location_and_rotation(const fvector& new_location, const frotator& new_rotation, bool b_sweep, bool b_teleport)
	{
		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(0, 0, L"Actor.K2_SetActorLocationAndRotation", false);

		struct
		{
			fvector new_location;
			frotator new_rotation;
			bool b_sweep;
			int sweep_hit_result;
			bool b_teleport;
			bool return_value;
		} params = { new_location, new_rotation, b_sweep, 0, b_teleport, false };

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}

	frotator get_actor_rotation()
	{
		struct {
			frotator return_value;
		} params = { };

		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(nullptr, nullptr, L"Actor.K2_GetActorRotation", false);

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}

	fvector get_actor_location()
	{
		struct {
			fvector return_value;
		} params = { };

		static uobject* function = nullptr;
		if (!function)
			function = uobject::static_find_object(nullptr, nullptr, L"Actor.K2_GetActorLocation", false);

		if (function)
			this->process_event(function, &params);

		return params.return_value;
	}
};

struct container_struct_0xce2 {
	char bSpawnLootOnInteract : 1; 
	char bForceSpawnLootOnDestruction : 1; 
	char bForceTossLootOnSpawn : 1; 
	char bAlreadySearched : 1; 
	char bGivePickupsDirectlyToPlayer : 1; 
	char bDisableSpawnLoot : 1; 
	char bDoNotDropLootOnDestruction : 1; 
	char bSkipRollForDestruction : 1; 
};

class container_actor : public actor {
public:
	bool already_searched() {

		return read<container_struct_0xce2>(std::uintptr_t(this) + 0xCE2).bAlreadySearched;
	}
};

class afortvehicle : public actor {
public:

};

class flag_actor : public actor {
public:

};

class trap_actor : public actor {
public:

};

class rift_actor : public actor {
public:

};

class vehicle_actor : public actor {
public:
	fstring get_display_name() {
		struct {
			fstring return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortAthenaVehicle.GetDisplayName", false);
		this->process_event(function, &params);
		return params.return_value;
	}
};

class pickup_actor : public actor {
public:
	item_definition* get_item_definition() {

		return read<item_definition*>(std::uintptr_t(this) + 0x368 + 0x0C);
	}
};

struct weakspot_struft_0x2a0 {
	char bHit : 1; 
	char bFadeOut : 1; 
	char bActive : 1; 
	char pad_2A0_3 : 5; 
};

class weakspot_actor : public actor {
public:
	bool is_active() {

		weakspot_struft_0x2a0 weakspot_struct = read<weakspot_struft_0x2a0>(std::uintptr_t(this) + 0x2a0);
		return weakspot_struct.bActive;
	}
};

class player_state : public uobject {
public:
	int get_team_index() {
		return static_cast<int>(read<char>(std::uintptr_t(this) + offsets::TeamIndex));
	}

	void on_rep_character_data() {
		static uobject* function = nullptr;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPlayerState.OnRep_CharacterData", false);
		if (function) {
			this->process_event(function, nullptr);
		}
	}
};

class player_mannequin : public actor {
public:
	uobject* get_athena_character() {
		return read<uobject*>(std::uintptr_t(this) + 0x3B0);
	}

	void set_athena_character(uobject* def) {
		if (!def) return;
		write<uobject*>(std::uintptr_t(this) + 0x3B0, def);
		static uobject* fn = nullptr;
		if (!fn) fn = uobject::static_find_object(nullptr, nullptr, L"FortPlayerMannequin.SetAthenaCharacterItemDefinition", false);
		if (fn) {
			struct { uobject* def; } p = { def };
			this->process_event(fn, &p);
		}
		reinitialize_mesh();
	}

	void reinitialize_mesh() {
		static uobject* fn = nullptr;
		if (!fn) fn = uobject::static_find_object(nullptr, nullptr, L"FortPlayerMannequin.ReInitializeSkeletalMeshAndCharacterParts", false);
		if (fn) {
			this->process_event(fn, nullptr);
		}
	}
};

class player_pawn : public actor {
public:
	player_state* get_player_state() {
		return read<player_state*>(std::uintptr_t(this) + offsets::PlayerState);
	}

	mesh* get_pawn_mesh() {
		return read<mesh*>(std::uintptr_t(this) + offsets::Mesh);
	}

	bool is_in_vehicle() {

		static uobject* function;
		if (!function)
			function = uobject::static_find_object(0, 0, L"FortPlayerPawn.IsInVehicle", false);

		struct { bool ret; } params;

		this->process_event(function, &params);
		return params.ret;
	}

	bool is_dead() {
		struct {
			bool return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPawn.IsDead", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	bool is_dbno() {
		struct {
			bool return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPawn.IsDBNO", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	char get_team() {
		struct {
			char return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPawn.GetTeam", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	float get_health() {
		struct {
			float return_value;
		} params = { 100.0f };

		static uobject* function = nullptr;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPawn.GetHealth", false);
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPlayerPawn.GetHealth", false);
		if (function) this->process_event(function, &params);
		return params.return_value;
	}

	float get_max_health() {
		struct {
			float return_value;
		} params = { 100.0f };

		static uobject* function = nullptr;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPawn.GetMaxHealth", false);
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPlayerPawn.GetMaxHealth", false);
		if (function) this->process_event(function, &params);
		return params.return_value;
	}

	weapon* get_current_weapon() {
		struct {
			weapon* return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortPawn.GetCurrentWeapon", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	afortvehicle* get_current_vehicle() {
		struct {
			afortvehicle* return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortPlayerPawn.GetVehicle", false);
		this->process_event(function, &params);
		return params.return_value;
	}

};

class aplayercontroller : public uobject {
private:

	ftext PlayerController_Conv_StringToText(fstring InString)
	{
		static uobject* Function = 0;
		if (!Function)
		{
			auto Enc_Function = Encrypt(L"KismetTextLibrary.Conv_StringToText");

			Function = FindObjectSingle<uobject*>(Enc_Function.decrypt()); Enc_Function.clear();
		}

		struct
		{
			fstring InString;
			ftext ReturnValue;
		} Params = { InString };

		this->process_event(Function, &Params);

		return Params.ReturnValue;
	}

public:
	float input_pitch_scale() {
		return read<float>(std::uintptr_t(this) + offsets::InputPitchScale);
	}

	float input_yaw_scale() {
		return read<float>(std::uintptr_t(this) + offsets::InputYawScale);
	}

	bool is_key_down(fkey key) {
		struct {
			fkey key;
			bool return_value;
		} params = { key };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerController.IsInputKeyDown", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	void ClientKickWithText(fstring Reason)
	{
		if (this)
		{
			ftext TextReason = this->PlayerController_Conv_StringToText(Reason);

			this->ClientReturnToMainMenuWithTextReason(TextReason);
		}
	}

	void ClientReturnToMainMenuWithTextReason(ftext ReturnReason)
	{
		static uobject* Function;
		if (!Function)
		{
			auto Enc_Function = Encrypt(L"APlayerControllerController.ClientReturnToMainMenuWithTextReason");
			Function = FindObjectSingle<uobject*>(Enc_Function.decrypt()); Enc_Function.clear();

			if (!Function)
			{
				auto Enc_Function2 = Encrypt(L"PlayerController.ClientReturnToMainMenuWithTextReason");
				Function = FindObjectSingle<uobject*>(Enc_Function2.decrypt()); Enc_Function2.clear();
				if (!Function)
				{
					return;
				}
			}

		}

		struct
		{
			ftext ReturnReason;
		} params = { ReturnReason };

		this->process_event(Function, &params);
	}

	bool LineOfSightTo(class actor* Other, const struct fvector& ViewPoint)
	{
		struct
		{
			class actor* Other;                                                    
			struct fvector                                    ViewPoint;                                                
			bool                                               bAlternateChecks;                                         
			bool                                               ReturnValue;                                              
		} params;

		params.Other = Other;
		params.ViewPoint = ViewPoint;
		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"Function Engine.Controller.LineOfSightTo", false);
		this->process_event(function, &params);
		return params.ReturnValue;
	}

	bool w2s(fvector world_location, fvector2d* screen_location) {
		struct {
			fvector world_location;
			fvector2d screen_location;
			bool return_value;
		} params = { world_location, fvector2d(), true };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerController.ProjectWorldLocationToScreen", false);
		this->process_event(function, &params);
		*screen_location = params.screen_location;
		return params.return_value;
	}

	player_pawn* get_pawn() {
		struct {
			player_pawn* return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"Controller.K2_GetPawn", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	fvector2d get_mouse_position() {
		struct {
			float x;
			float y;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerController.GetMousePosition", false);
		this->process_event(function, &params);
		return fvector2d((double)params.x, (double)params.y);
	}

	void add_pitch_input(float val) {
		struct {
			float val;
		} params = { val };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerController.AddPitchInput", false);
		this->process_event(function, &params);
	}

	void add_yaw_input(float val) {
		struct {
			float val;
		} params = { val };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerController.AddYawInput", false);
		this->process_event(function, &params);
	}

	void fov(float NewFOV) {
		struct {
			float NewFOV;
		} params = { NewFOV };
		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerController.FOV", false);
		params.NewFOV = NewFOV;
		this->process_event(function, &params);
	}

};

class AInfo : public actor
{
public:

};

class AGameSession : public AInfo
{
public:

	int32_t MaxPlayers;                    
	int32_t NumPlayers;                    
	int32_t NumBots;                       
	int32_t NumSpectators;                 

	fname SessionName;                     

	bool KickPlayer(aplayercontroller* KickedPlayer, ftext KickReason)
	{

		return false;
	}

};

class ulocalplayer : public uobject {
public:
	ugameviewportclient* get_viewport() {
		return read<ugameviewportclient*>(std::uintptr_t(this) + 0x78);
	}
};

class ugameinstance : public uobject {
public:
	tarray<ulocalplayer*> get_local_players() {
		return read<tarray<ulocalplayer*>>(std::uintptr_t(this) + 0x38);
	}
};

class camera_manager : public uobject {
public:
	frotator get_camera_rotation() {
		struct {
			frotator return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerCameraManager.GetCameraRotation", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	fvector get_camera_location() {
		struct {
			fvector return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerCameraManager.GetCameraLocation", false);
		this->process_event(function, &params);
		return params.return_value;
	}

	float get_fov_angle() {
		struct {
			float return_value;
		} params = { };

		static uobject* function;
		if (!function) function = uobject::static_find_object(nullptr, nullptr, L"PlayerCameraManager.GetFOVAngle", false);
		this->process_event(function, &params);
		return params.return_value;
	}
};

namespace library {
	class lib_game_statics : public uobject {
	public:
		tarray<uobject*> get_all_actors_of_class(uobject* world_context_object, uobject* actor_class) {
			if (!world_context_object || !actor_class) return tarray<uobject*>();
			struct {
				uobject* world_context_object;
				uobject* actor_class;
				tarray<uobject*> out_actors;
			} params = { world_context_object, actor_class };

			static uobject* function = nullptr;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"GameplayStatics.GetAllActorsOfClass", false);
			if (!function) return tarray<uobject*>();
			this->process_event(function, &params);
			return params.out_actors;
		}

		AGameSession* get_game_session(uobject* world_context_object)
		{
			struct {
				uobject* world_context_object;
				AGameSession* return_value;
			} params = { world_context_object };

			static uobject* function = nullptr;
			if (!function)
				function = uobject::static_find_object(nullptr, nullptr, L"GameplayStatics.GetGameSession", false);

			if (function)
				this->process_event(function, &params);

			return params.return_value;
		}
		ugameinstance* get_game_instance(uobject* world_context_object) {
			struct {
				uobject* world_context_object;
				ugameinstance* return_value;
			} params = { world_context_object };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"GameplayStatics.GetGameInstance", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		aplayercontroller* get_player_controller(uobject* world_context_object, std::int32_t player_index) {
			struct {
				uobject* world_context_object;
				std::int32_t player_index;
				aplayercontroller* return_value;
			} params = { world_context_object, player_index };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"GameplayStatics.GetPlayerController", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double get_world_delta_seconds(uobject* world_context_object) {
			struct {
				uobject* world_context_object;
				double return_value;
			} params = { world_context_object };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"GameplayStatics.GetWorldDeltaSeconds", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		camera_manager* get_player_camera_manager(uobject* world_context_object, std::int32_t player_index) {
			struct {
				uobject* world_context_object;
				std::int32_t player_index;
				camera_manager* return_value;
			} params = { world_context_object, player_index };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"GameplayStatics.GetPlayerCameraManager", false);
			this->process_event(function, &params);
			return params.return_value;
		}
	};

	class lib_system : public uobject {
	public:
		fstring get_object_name(uobject* object) {
			struct {
				uobject* object;
				fstring return_value;
			} params = { object };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetSystemLibrary.GetObjectName", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		const char* get_object_name_char(uobject* object) {
			struct {
				uobject* object;
				const char* return_value;
			} params = { object };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetSystemLibrary.GetObjectName", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		uobject* get_outer_object(uobject* object) {
			struct {
				uobject* object;
				uobject* return_value;
			} params = { object };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetSystemLibrary.GetOuterObject", false);
			this->process_event(function, &params);
			return params.return_value;
		}
	};

	class lib_lib : public uobject {
	public:
		fstring get_player_name_safe(actor* actor, uobject* playernameprivate) {
			struct {
				uobject* actor;
				fstring return_value;
			} params = { actor };

			static uobject* function;
			if (!function) function = playernameprivate;
			this->process_event(function, &params);
			return params.return_value;
		}

		fstring GetPlatform(actor* actor, uobject* platform)
		{
			static uobject* Function = 0;
			if (!Function)
			{
				auto EncryptedFunction = Encrypt(L"FortPlayerState.GetPlatform");
				Function = FindObjectSingle<uobject*>(EncryptedFunction.decrypt());
				EncryptedFunction.clear();
			}

			struct {
				fstring ReturnValue;
			} Params = { };

			this->process_event(Function, &Params);

			if (Params.ReturnValue.c_str() && Params.ReturnValue.c_str()[0] != L'\0')
			{
				return Params.ReturnValue;
			}

			return fstring(L"BOT/AI");
		}

		fstring GetPlatformUserDir()
		{
			static uobject* Function = 0;
			if (!Function)
			{
				auto EncryptedFunction = Encrypt(L"KismetSystemLibrary.GetPlatformUserDir");
                Function = uobject::FindObjectSingle<uobject*>(EncryptedFunction.decrypt()); EncryptedFunction.clear();
			}

			struct {
				fstring ReturnValue;
			} Params = { };

			this->process_event(Function, &Params);
			return Params.ReturnValue;
		}
		fstring GetPlatformUserName()
		{
			static uobject* Function = 0;
			if (!Function)
			{
				auto EncryptedFunction = Encrypt(L"KismetSystemLibrary.GetPlatformUserName");
                Function = uobject::FindObjectSingle<uobject*>(EncryptedFunction.decrypt()); EncryptedFunction.clear();
			}

			struct {
				fstring ReturnValue;
			} Params = { };

			this->process_event(Function, &Params);
			return Params.ReturnValue;
		}

	};

	class lib_string : public uobject {
	public:
		fname string_to_name(fstring in_string) {
			struct {
				fstring in_string;
				fname return_value;
			} params = { in_string };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.Conv_StringToName", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		fstring build_string_double(fstring append_to, fstring prefix, double in_double, fstring suffix) {
			struct {
				fstring append_to;
				fstring prefix;
				double in_double;
				fstring suffix;
				fstring return_value;
			} params = { append_to, prefix, in_double, suffix };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.BuildString_Double", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		fstring build_string_int(fstring append_to, fstring prefix, std::int32_t in_int, fstring suffix) {
			struct {
				fstring append_to;
				fstring prefix;
				std::int32_t in_int;
				fstring suffix;
				fstring return_value;
			} params = { append_to, prefix, in_int, suffix };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.BuildString_Int", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		fstring concat_str_str(fstring a, fstring b) {
			struct {
				fstring a;
				fstring b;
				fstring return_value;
			} params = { a, b };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.Concat_StrStr", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		bool contains(fstring search_in, fstring sub_string, bool use_case, bool search_from_end) {
			struct {
				fstring search_in;
				fstring sub_string;
				bool use_case;
				bool search_from_end;
				bool return_value;
			} params = { search_in, sub_string, use_case, search_from_end };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.Contains", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		fstring to_upper(fstring source_string) {
			struct {
				fstring search_in;
				fstring return_value;
			} params = { source_string };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.ToUpper", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		fstring to_lower(fstring source_string) {
			struct {
				fstring search_in;
				fstring return_value;
			} params = { source_string };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.ToLower", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		bool equal(fstring a, fstring b) {
			struct {
				fstring a;
				fstring b;
				bool return_value;
			} params = { a, b };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary.EqualEqual_StrStr", false);
			this->process_event(function, &params);
			return params.return_value;
		}
	};

	class lib_text : public uobject {
	public:

	};

	class lib_math : public uobject {
	public:
		double round(double value) {
			return std::round(value);
		}

		double distance2d(fvector2d v1, fvector2d v2) {
			struct {
				fvector2d v1;
				fvector2d v2;
				double return_value;
			} params = { v1, v2 };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Distance2D", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double abs(double a) {
			struct {
				double a;
				double return_value;
			} params = { a };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Abs", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double sin(double a) {
			struct {
				double a;
				double return_value;
			} params = { a };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Sin", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double cos(double a) {
			struct {
				double a;
				double return_value;
			} params = { a };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Cos", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double tan(double a) {
			struct {
				double a;
				double return_value;
			} params = { a };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Tan", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double asin(double a) {
			struct {
				double a;
				double return_value;
			} params = { a };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Asin", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double acos(double a) {
			struct {
				double a;
				double return_value;
			} params = { a };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Acos", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double atan(double a) {
			struct {
				double a;
				double return_value;
			} params = { a };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Atan", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double atan2(double y, double x) {
			struct {
				double y;
				double x;
				double return_value;
			} params = { y, x };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Atan2", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double vector_distance(fvector v1, fvector v2) {
			struct {
				fvector v1;
				fvector v2;
				double return_value;
			} params = { v1, v2 };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.Vector_Distance", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		frotator find_look_at_rotation(fvector start, fvector target) {
			struct {
				fvector start;
				fvector target;
				frotator return_value;
			} params = { start, target };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.FindLookAtRotation", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		double f_interp_to(double current, double target, double delta_time, double interp_speed) {
			struct {
				double current;
				double target;
				float delta_time;
				float interp_speed;
				frotator return_value;
			} params = { current, target, delta_time, interp_speed };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.FInterpTo", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		frotator interp_to(frotator current, frotator target, float delta_time, float interp_speed) {
			struct {
				frotator current;
				frotator target;
				float delta_time;
				float interp_speed;
				frotator return_value;
			} params = { current, target, delta_time, interp_speed };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.RInterpTo", false);
			this->process_event(function, &params);
			return params.return_value;
		}

		frotator interp_to_constant(frotator current, frotator target, float delta_time, float interp_speed) {
			struct {
				frotator current;
				frotator target;
				float delta_time;
				float interp_speed;
				frotator return_value;
			} params = { current, target, delta_time, interp_speed };

			static uobject* function;
			if (!function) function = uobject::static_find_object(nullptr, nullptr, L"KismetMathLibrary.RInterpTo_Constant", false);
			this->process_event(function, &params);
			return params.return_value;
		}
	};
}

namespace defines {
	static library::lib_game_statics* game_statics = nullptr;
	static library::lib_system* system = nullptr;
	static library::lib_string* string = nullptr;
	static library::lib_text* text = nullptr;
	static library::lib_math* math = nullptr;
	static library::lib_lib* lib = nullptr;

	static uobject* actor_player_class = nullptr;
	static uobject* actor_mannequin_class = nullptr;
	static uobject* actor_vehicle_class = nullptr;
	static uobject* actor_container_class = nullptr;
	static uobject* actor_pickup_class = nullptr;
	static uobject* actor_weakspot_class = nullptr;
	static uobject* actor_projectile_class = nullptr;
	static uobject* actor_rift_class = nullptr;
	static uobject* actor_marker_class = nullptr;
	static uobject* actor_flag_class = nullptr;
	static uobject* actor_trap_class = nullptr;
	static uobject* actor_player_nameprivate = nullptr;
	static uobject* actor_platform = nullptr;
	static uobject* actor_get_vehicle = nullptr;
	static uobject* actor_safezone_class = nullptr;
	static uobject* mapmarkertest = nullptr;
	static fkey insert = fkey();
	static fkey space = fkey();
	static fkey enter = fkey();
	static fkey W = fkey();
	static fkey F2 = fkey();
	static fkey A = fkey();
	static fkey S = fkey();
	static fkey D = fkey();
	static fkey left_mouse_button = fkey();
	static fkey right_mouse_button = fkey();
	static fkey caps_lock = fkey();
	static fkey LShift = fkey();

	static bool init() {
		defines::game_statics = (library::lib_game_statics*)uobject::static_find_object(nullptr, nullptr, L"Engine.Default__GameplayStatics", false);
		defines::system = (library::lib_system*)uobject::static_find_object(nullptr, nullptr, L"Engine.Default__KismetSystemLibrary", false);
		if (!defines::system) defines::system = (library::lib_system*)uobject::static_find_object(nullptr, nullptr, L"KismetSystemLibrary", false);
		defines::string = (library::lib_string*)uobject::static_find_object(nullptr, nullptr, L"Engine.Default__KismetStringLibrary", false);
		if (!defines::string) defines::string = (library::lib_string*)uobject::static_find_object(nullptr, nullptr, L"KismetStringLibrary", false);
		defines::text = (library::lib_text*)uobject::static_find_object(nullptr, nullptr, L"Engine.Default__KismetTextLibrary", false);
		defines::math = (library::lib_math*)uobject::static_find_object(nullptr, nullptr, L"Engine.Default__KismetMathLibrary", false);
		defines::lib = (library::lib_lib*)uobject::static_find_object(nullptr, nullptr, L"FortniteGame.Default__FortKismetLibrary", false);

		defines::actor_player_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortPlayerPawn", false);
		defines::actor_mannequin_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortPlayerMannequin", false);
		if (!defines::actor_mannequin_class) defines::actor_mannequin_class = uobject::static_find_object(nullptr, nullptr, L"FortPlayerMannequin", false);
		defines::actor_vehicle_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortAthenaVehicle", false);
		defines::actor_container_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.BuildingContainer", false);
		defines::actor_pickup_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortPickup", false);
		defines::actor_weakspot_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.BuildingWeakSpot", false);
		defines::actor_projectile_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortProjectileBase", false);
		defines::actor_rift_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortAthenaRiftPortal", false);
		defines::actor_marker_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortWorldMarker", false);
		defines::actor_flag_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortFlag", false);
		defines::actor_trap_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.BuildingTrap", false);
		defines::actor_player_nameprivate = uobject::static_find_object(nullptr, nullptr, L"FortKismetLibrary.GetPlayerNameSafe", false);
		defines::actor_platform = uobject::static_find_object(nullptr, nullptr, L"FortPlayerState.GetPlatform", false);
		defines::actor_get_vehicle = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortPlayerPawn.GetVehicle", false);
		defines::actor_safezone_class = uobject::static_find_object(nullptr, nullptr, L"FortniteGame.FortSafeZoneIndicator", false);
		defines::mapmarkertest = uobject::static_find_object(nullptr, nullptr, L"AthenaPlayerMarker_WithCustomization", false);

		if (defines::string) {
			defines::insert = fkey{ defines::string->string_to_name(L"Insert"), 0 };
			defines::F2 = fkey{ defines::string->string_to_name(L"F2"), 0 };
			defines::space = fkey{ defines::string->string_to_name(L"SpaceBar"), 0 };
			defines::enter = fkey{ defines::string->string_to_name(L"Enter"), 0 };
			defines::W = fkey{ defines::string->string_to_name(L"W"), 0 };
			defines::A = fkey{ defines::string->string_to_name(L"A"), 0 };
			defines::S = fkey{ defines::string->string_to_name(L"S"), 0 };
			defines::D = fkey{ defines::string->string_to_name(L"D"), 0 };
			defines::LShift = fkey{ defines::string->string_to_name(L"LeftShift"), 0 };
			defines::left_mouse_button = fkey{ defines::string->string_to_name(L"LeftMouseButton"), 0 };
			defines::right_mouse_button = fkey{ defines::string->string_to_name(L"RightMouseButton"), 0 };
			defines::caps_lock = fkey{ defines::string->string_to_name(L"CapsLock"), 0 };
		}

		return defines::game_statics != nullptr;
	}

}