# FnInternal

Internal Unreal Engine base (`OrgInternal`) and COM/AMSI sideload injector (`Injector`) for Windows x64.

## Architecture

```mermaid
flowchart TD
    A["Injector<br/>COM / AMSI Sideload"]
    B["cheat.dll (OrgInternal)<br/>DllMain · VMT Hook"]
    C["SDK & Offsets<br/>sdk.h · offsets.h"]
    D["Features<br/>Aimbot · ESP · Exploits · Skinchanger · World"]
    E["Render & Menu<br/>render.h · menu.h"]

    A --> B
    B --> C
    B --> E
    C --> D
    E --> D
```

## Components

- `OrgInternal/`: Internal DLL (`cheat.dll`) with VMT hooking (`mem/vmthook.h`), callstack spoofing (`mem/callstack.h`), lazy import resolution (`mem/importer.hpp`), SDK wrappers (`sdk/`), in-game rendering (`render/`), and features (`features/aim`, `features/esp`, `features/exploits`, `features/skinchanger`, `features/world`, `features/menu`).
- `Injector/`: Loader (`Injector/Injector.slnx`) that registers the COM/AMSI sideload path and triggers `cheat.dll` load.
- `Sdk/`: Reference SDK dumps (`Classes.txt`, `Enums.txt`, `FName.txt`, `Funcs.txt`, `Offsets.txt`, `Structs.txt`).

## Requirements

- Windows x64
- Visual Studio 2022 (`v145` toolset, C++20)
- Windows 10 SDK (`10.0.19041.0` or compatible)
- Updated offsets in `OrgInternal/sdk/offsets.h`

## Building

1. Open `OrgInternal/fn Internal Base.sln` and build `Release | x64` to output `OrgInternal/Build/cheat.dll`.
2. Open `Injector/Injector.slnx` and build `Release | x64` for the loader.

![Image](https://i.imgur.com/EQaAL22.jpeg)
