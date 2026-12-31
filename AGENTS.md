# AGENTS.md

Phoenix is a Windows-only C++ demo engine (OpenGL 4.6, MSVC `/std:c++latest`, CMake + vcpkg). It renders timeline-driven "sections" from `.spo` scripts, not conventional game scenes.

## Build and run

- First-time setup or dependency refresh: `00_bootstrap_install.bat` / `00_bootstrap_update.bat`. Both install vcpkg packages and regenerate `phoenix_vs2026` with the `Visual Studio 18 2026` generator, `x64-windows`, and `BUILD_SHARED_LIBS=ON`. They delete/recreate `vcpkg` or the build tree, so do not run them casually during incremental work.
- Incremental build (verified): `cmake --build phoenix_vs2026 --config Debug --target Launcher`
- `Launcher` builds `Phoenix.exe`; it links the static `Engine` library.
- CMake uses `file(GLOB_RECURSE)` over `Engine/src` and `Launcher/src`. After adding/removing a `.cpp` or `.h`, rerun `02_run_cmake.bat` (or CMake configure); otherwise the file is silently not compiled.
- The VS debugger working directory is `Launcher_WD`, so a no-argument launch reads `Launcher_WD/data`. The README's manual launch uses `-WorkingDirectory .\Launcher -ArgumentList "-datafolder .\Launcher\data"`. Keep one data root per run; assets and scripts resolve relative to it.
- `03_pack_release.bat` compresses `phoenix_vs2026\Launcher\Release\Phoenix.exe` into `Phoenix_packed.exe` with UPX; build Release first.

## Runtime and script model

- `data/config/*.spo` is loaded first as global config; then every `data/*.spo` is loaded as a section script. `.spo` is a line-based format (`id`, `start`, `end`, `layer`, `enabled`, `param`, `string`, `spline`, `[shader]`, `[expression:run]`).
- A section script starts with `:::sectionType`; the type must exist in `SectionManager.cpp::kSectionInfo`. Adding a section requires three coordinated changes: the `SectionType` enum in `Engine/src/core/Section.h`, `instance_<name>()` in `Engine/src/sections/sections.h` plus its `.cpp`, and a `kSectionInfo` entry in `Engine/src/core/SectionManager.cpp`.
- Shader files combine stages with line-leading `#type vertex|fragment|geometry|compute` directives. The parser only treats `#type` at the start of a line as a stage boundary and must preserve GLSL preprocessor directives.
- A section's `load()` runs once; `init()` runs every time the demo enters its time range (play, seek, loop). Put one-time setup in `load()`.
- Vertex attribute locations are fixed for all meshes, primitives and particles (`Engine/src/core/renderer/VertexLayout.h`) and shared with the Shader Editor; keep shaders aligned with them.
- User documentation is in `docs/` (section reference, scripting, configuration, shaders) and known faults in `docs/TODO.md`. Update them when a section or shader input changes.
- `slave 1` in `Launcher/data/config/control.spo` starts the editor API at `ws://127.0.0.1:29100/ws`, used by Cacablu; it is the only editor interface. `tools/graphics-api-smoke.ps1` and `tools/runtime-loop-api-smoke.ps1` require a running slave instance.
- Video recording (`Engine/src/core/recording`, `docs/recording.md`) is driven by Cacablu's `recording.*` messages; its contract lives in Cacablu `specs/034-engine-recording-panel/contracts/`. While recording, `DemoRecorder` runs the loop with a fixed time step: new project-changing HTTP endpoints must call `rejectWhileRecording`, and sections whose picture depends on earlier frames belong in `isStateful` (pre-roll).

## Gotchas

- All `*.spo` files are gitignored, including new section scripts. Tracked config files are exceptions; use `git add -f <file.spo>` only when a script must be committed.
- `Launcher_WD/` and `phoenix_vs2026/` are generated/ignored. The existing build tree may contain stale targets that no longer exist in source CMake (for example, old `ShaderSourceParserTests`); trust the CMake files, not build artifacts.
- There is no committed automated test suite. `Engine/tests/` is empty, and the old parser test was intentionally removed after use. Verify with a build, a launch, and the API smoke scripts.
- Use the existing wrappers `Logger::info(LogLevel::..., "fmt {}", ...)` and `Logger::error(...)`; do not add another logging library.
- The codebase relies on Windows case-insensitive includes (for example `core/Demokernel.h` for `DemoKernel.h`) and Windows-only APIs; do not assume it builds on Linux/macOS.

## OpenSpec workflow

Changes and specs live under `openspec/` (`config.yaml`, active changes, `specs/`, `archive/`). Use the provided `openspec-*` skills for propose/apply/archive work, and validate with `openspec validate <change> --strict`.
