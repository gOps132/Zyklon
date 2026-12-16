# Zyklon

Zyklon is a 3D-first C++20 game engine built as a hands-on graphics, systems, and architecture learning and portfolio project. It targets cross-platform desktop environments (macOS, Linux, and Windows) with CMake, GLFW, OpenGL (via GLAD), Assimp, glm, spdlog, stb, and Dear ImGui.

See [docs/architecture.md](docs/architecture.md) for a factual overview of the current engine modules, runtime loop, rendering subsystem, scene/asset pipeline, and build setup.

## Features

- **Core Runtime:** Application lifecycle, layer/overlay stack, blocking event dispatch, GLFW windowing and polling input, `spdlog` logging, UUIDs, and Dear ImGui overlay integration.
- **OpenGL Rendering:** Abstracted `Renderer` / `RendererAPI` / `RenderCommand` layer with OpenGL 3.3+ backend, vertex/index buffers, vertex arrays, single-file `#shader` parsing and `ShaderLibrary`, `Texture2D`, `Mesh`, `BasicLitMaterial`, perspective/orthographic cameras, and orbit/panning camera controls.
- **Scene & Asset Pipeline:** `SceneManager`, `Scene`, hierarchical `GameObject` transforms, `Component` / `MeshRendererComponent`, and `AssetManager` model import and caching via Assimp.

## Prerequisites

- C++20 compiler (Clang, GCC, or MSVC)
- CMake 3.14+
- OpenGL 3.3+ drivers / system OpenGL libraries
- *(Optional)* Doxygen + Graphviz (`dot`) for API documentation

## Building

### 1. Clone and initialize submodules

```sh
git clone --recursive https://github.com/gOps132/Zyklon.git
cd Zyklon
```

If already cloned without `--recursive`:

```sh
git submodule update --init --recursive
```

### Fast local builds (one-command build)

Run from the repository root (`./scripts/build.sh` also initializes missing
submodules automatically). Each mode reuses its own build tree and binaries.
The script prefers Ninja for new trees and automatically uses `ccache` or
`sccache` when available. On macOS, install them with `brew install ninja ccache`.

```sh
./scripts/build.sh                # Debug: Zyklon, Sandbox, and Gravity (glTF/GLB imports only)
./scripts/build.sh debug Sandbox  # Rebuild just Sandbox and its dependencies
./scripts/build.sh full           # Debug with all default Assimp formats
./scripts/build.sh release        # Release with all default Assimp formats
./build/local-debug/bin/Sandbox-Debug/Sandbox
./build/local-debug/bin/Gravity-Debug/Gravity
```

The fast Debug profile skips Assimp exporters. Use `full` for other model
formats. Set `CMAKE_BUILD_PARALLEL_LEVEL` to limit concurrent jobs. Inspect
compiler cache hits with `ccache -s`; an unchanged build skips compilation entirely.

```sh
./scripts/build.sh debug ZyklonRegression EntryPointRegression
ctest --test-dir build/local-debug -R 'Regression$' --output-on-failure
```

### 2. Configure and build (static library, default)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

### 3. Shared library build (`ZYKLON_BUILD_SHARED`)

```sh
cmake -S . -B build-shared -DCMAKE_BUILD_TYPE=Debug -DZYKLON_BUILD_SHARED=ON
cmake --build build-shared --parallel
```

### 4. Generate API documentation (`ZYKLON_ENABLE_DOXYGEN`)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DZYKLON_ENABLE_DOXYGEN=ON
cmake --build build --target doxygen-docs
```

HTML output is generated under `<build-dir>/docs/doxygen/html/index.html`.

## Running Examples

Direct CMake builds write to `bin/<Target>-<BuildType>/`. The script uses
`build/local-<mode>/bin/<Target>-<BuildType>/`. Run examples from the repository
root so relative asset and shader paths resolve cleanly:

```sh
./bin/Sandbox-Debug/Sandbox
./bin/Gravity-Debug/Gravity
```

### Included Examples

- **`Sandbox`** (`examples/Sandbox/`): Main day-to-day engine sandbox exercising `<Zyklon/Zyklon.h>`, Assimp glTF model loading (Stanford Bunny), `SceneManager`, `AssetManager`, orbit/panning camera controls, and Dear ImGui panels.
- **`Gravity`** (`examples/Gravity/`): Procedural UV-sphere and N-body gravitational physics simulation demo.

## Documentation

- [Architecture Overview](docs/architecture.md)
- [Math & Graphics Resources](docs/resources.md)
- [Architecture Diagram](docs/diagram.drawio)

## Naming Conventions

- Classes, structs, and enums: `PascalCase`
- Methods and functions: `camelCase`
- Properties and variables: `snake_case`
