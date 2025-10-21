# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

SatelitePhotos is a Windows C++ application built with Visual Studio 2019+ (v142 toolset) that is designed to work with Google's Filament rendering engine. The Filament library (v1.12.0) is located in the parent directory at `E:\filament-v1.12.0\filament-v1.12.0\`.

## Build System

This project uses Visual Studio's MSBuild system with a `.vcxproj` configuration file.

### Building the Project

**Using Visual Studio:**
- Open `SatelitePhotos.sln` in Visual Studio 2019 or later
- Build using Ctrl+Shift+B or Build > Build Solution
- Available configurations: Debug|Win32, Release|Win32, Debug|x64, Release|x64

**Using MSBuild from command line:**
```bat
# Open "x64 Native Tools Command Prompt for VS 2019" or later
msbuild SatelitePhotos.sln /p:Configuration=Debug /p:Platform=x64
msbuild SatelitePhotos.sln /p:Configuration=Release /p:Platform=x64
```

**Building a specific target:**
```bat
msbuild SatelitePhotos.sln /t:Build /p:Configuration=Release /p:Platform=x64
```

**Clean build:**
```bat
msbuild SatelitePhotos.sln /t:Clean /p:Configuration=Debug /p:Platform=x64
```

## Filament Integration

This project depends on Google's Filament rendering engine located at `../filament-v1.12.0/`.

### Building Filament (Prerequisite)

Before building this project, Filament must be built for Windows. From the Filament directory:

```bat
# Navigate to Filament root
cd E:\filament-v1.12.0\filament-v1.12.0

# Build using provided batch script (if available)
build_windows.bat

# OR build using CMake manually
mkdir out
cd out
cmake ..
# Then open TNT.sln in Visual Studio and build
```

### Linking Filament Libraries

When adding Filament functionality to this project, you will need to:
1. Add include directories to the `.vcxproj` pointing to Filament headers
2. Add library directories pointing to Filament's built libraries (typically in `filament-v1.12.0/out/`)
3. Link against required Filament `.lib` files (e.g., `filament.lib`, `backend.lib`, `utils.lib`)

## Project Structure

```
SatelitePhotos/
├── main.cpp              # Application entry point
├── main.h                # Main header (currently contains empty main class)
├── SatelitePhotos.sln    # Visual Studio solution file
├── SatelitePhotos.vcxproj # MSBuild project configuration
├── viaSat2/              # Directory (purpose TBD)
├── screenshots/          # Directory (purpose TBD)
└── .vs/                  # Visual Studio user-specific settings (auto-generated)
```

## Filament Rendering Architecture

When implementing rendering with Filament, follow this general pattern:

1. **Create core objects:**
   - `Engine` - Main Filament engine instance
   - `Renderer` - Renders views
   - `SwapChain` - Created from native window handle (HWND on Windows)

2. **Create scene components:**
   - `Camera` - Viewing perspective
   - `View` - Associates camera with scene
   - `Scene` - Contains renderable entities

3. **Build renderables:**
   - Create entities using `EntityManager`
   - Use `RenderableManager::Builder` to configure geometry
   - Materials must be compiled with `matc` tool from Filament

4. **Render loop:**
   ```cpp
   if (renderer->beginFrame(swapChain)) {
       renderer->render(view);
       renderer->endFrame();
   }
   ```

## Key Filament Tools

The Filament installation includes several command-line tools (located in `filament-v1.12.0/out/`):

- **matc**: Material compiler - compiles material definitions to binary packages
- **cmgen**: IBL (Image-Based Lighting) generator - preprocesses environment maps
- **filamesh**: Mesh converter - converts FBX/OBJ to Filament's `.filamesh` format
- **matinfo**: Displays information about compiled materials

**Important:** Always use tools from the same Filament version as the runtime library.

## Platform-Specific Notes

- **Windows Target:** Windows 10 SDK required
- **Toolset:** v142 (Visual Studio 2019) or later
- **Character Set:** Unicode
- **Subsystem:** Console application
- **Architecture:** Supports Win32 (x86), x64
