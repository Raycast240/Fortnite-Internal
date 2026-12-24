#pragma once

#include <iostream>
#include <cstdint>
#include <Windows.h>

std::uintptr_t game = std::uintptr_t(0);

#include "memory.h"
#include "mem/importer.hpp"
#include "game/game_miscs.h"
#include "mem/vmthook.h"

#include "settings/settings.h"
#include "sdk/sdk.h"
#include "render/render.h"
#include "game/hooking.h"
#include "features/menu/menu.h"
