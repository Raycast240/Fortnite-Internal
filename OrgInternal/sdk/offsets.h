#pragma once
#include <cstdint>
#include <cstdlib>

template <typename T>
inline bool safe_read(std::uintptr_t addr, T* out) {
	if (!addr || !out) return false;
	__try {
		*out = *reinterpret_cast<const T*>(addr);
		return true;
	}
	__except (1) {
		return false;
	}
}

namespace globals {
	inline constexpr std::uintptr_t GEngine = 0x1C8E2F48; 
	inline constexpr std::uintptr_t GObjects = 0x1C86E148; 
	inline constexpr std::uintptr_t GObjectChunks = 0x1C86E1A8; 
	inline constexpr std::uintptr_t GObjectNum = 0x1C86E1A4; 
	inline constexpr std::uintptr_t GNames = 0x1C790700; 
	inline constexpr std::uintptr_t GNamesChunkOffset = 1258ull * 8ull; 
	inline constexpr std::uintptr_t GWorld = 0x1C8E1578; 
	inline constexpr std::uintptr_t UWorld = 0x1C8FFA08; 
}

inline std::uintptr_t decrypt_gworld(std::uintptr_t encrypted)
{
	std::uintptr_t v = (encrypted + 0x246f4d0ull) ^ 0xbb6678b300000000ull;
	return _byteswap_uint64(v);
}

inline std::uintptr_t decrypt_world(std::uintptr_t base_address = 0)
{
	if (!base_address) {
		base_address = *(std::uintptr_t*)(__readgsqword(0x60) + 0x10);
	}
	if (!base_address) return 0;

	std::uint64_t encoded = 0;
	if (!safe_read<std::uint64_t>(base_address + globals::GWorld, &encoded))
		return 0;

	std::uintptr_t world = static_cast<std::uintptr_t>(
		_byteswap_uint64((0x246F4D0ull + encoded) ^ 0xBB6678B300000000ull)
	);
	return world;
}

enum guobject_array_offsets : std::int32_t {
	FUObjectArray_MasterSerialNumber = 0x34,
	FUObjectArray_NumElements = 0x5C,
	FUObjectArray_Chunks = 0x60,
	FUObjectItem_Size = 0x18,
	UObject_VTable = 0x00,
	UObject_InternalIndex = 0x08,
	UObject_ObjectFlags = 0x0C,
	UObject_Outer = 0x10,
	UObject_Name = 0x18,
	UObject_Class = 0x20,
};

enum offsets : std::int32_t {

	BoneArray = 0x9C8,              
	GlobalAnimRateScale = 0x9F8,    

	GameViewPort = 0xB70,           
	GameInstance = 0x248,           
	GameState = 0x1D0,              

	RootComponent = 0x1B0,          
	Mesh = 0x2F8,                   
	PlayerArray = 0x290,            
	Levels = 0x1E8,                 
	Actors = 0x208,                 
	ComponentToWorld = 0x1E0,       

	LocalPlayers = 0x38,            
	PlayerController = 0x30,        
	LocalPawn = 0xB10,              
	PawnPrivate = 0x2F0,            
	PlayerState = 0x298,            
	TeamIndex = 0xF81,              
	AcknowledgedPawn = 0x320,       
	PlayerNamePrivate = 0x310,      
	KillScore = 0xF98,              
	bIsABot = 0x282,                
	Platform = 0x408,               
	bIsCrouched = 0x440,            
	bIsDying = 0x738,               
	bIsDBNO = 0x892,                

	LastRenderTime = 0x2E8,         
	LastRenderTimeVerified = 0x2EC, 

	CurrentWeapon = 0x9E0,          
	bEnableRecoilDelay = 0x27EC,    
	WeaponData = 0x650,             
	AmmoCount = 0x1138,             
	bIsReloadingWeapon = 0x391,     
	LastFireTime = 0x1034,          
	LastFireTimeVerified = 0x103C,  

	TargetedFortPawn = 0x1740,      
	NetConnection = 0x4B0,          
	RotationInput = NetConnection + 0x8, 
	InputPitchScale = 0x4D4,        
	InputYawScale = 0x4D0,          

	CapsuleComponent = 0x308,       
	CurrentVehicle = 0x2CE0,        
	CustomTimeDilation = 0x68,      
	PCOwner = 0x278,                
	PlayerCameraManager = 0x330,    
	VehicleAttributes = 0x1308,     
	CachedSpeed = 0xEC8,            
	bIsTacticalSprinting = 0x212A,  
	bIsInWaterVolume = 0x22C4,      
	bIsChargingWeapon = 0x390,      
	bIsWaterJump = 0x212B,          
	WeaponMesh = 0xF68,             
	CurrentMovementStyle = 0x894,   

	PrimaryPickupItemEntry = 0x370, 
	ItemEntryDefinition = 0x10,     
	BuildingContainerSearched = 0xD2A, 
	BuildingWeakSpotActive = 0x2A8,    

	StaticFindObject = 0xB326798,   
	ProcessEvent = 0xF19D8,         
	FNameToString = 0x4F640,        
	GetBoneMatrix = 0x70917C,       
};

enum fort_item_tier : std::uint8_t {
	No_Tier = 0,
	I = 1, II = 2, III = 3, IV = 4,
	V = 5, VI = 6, VII = 7, VIII = 8,
	IX = 9, X = 10, XI = 11, XII = 12,
	XIII = 13, XIV = 14, XV = 15, XVI = 16,
	XVII = 17, XVIII = 18, XIX = 19, XX = 20,
	XXI = 21, XXII = 22, XXIII = 23, XXIV = 24,
	XXV = 25, XXVI = 26, XXVII = 27, XXVIII = 28,
	XXIX = 29, XXX = 30,
	NumItemTierValues = 11,
	EFortItemTier_MAX = 12
};
