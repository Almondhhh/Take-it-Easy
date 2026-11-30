# Timed Restaurant

C++17 and Cocos2d-x 4.0 baseline for the Programming Paradigms course project.
The selected topic is **Timed Restaurant**, inspired by cooperative kitchen
games. The repository currently contains an environment-check scene and no
gameplay implementation.

## Locked environment

- Windows 11 x64 host; Win32/x86 game target
- Cocos2d-x 4.0 (`cocos2d-x-4.0`, commit `e3438ed3fd10a304b7ca2cd3dad9b29fead818d2`)
- Visual Studio 2026 with MSVC 19.51 on the reference machine
- Windows SDK 10.0.26100.0
- CMake 4.3.1 from Visual Studio on the reference machine
- C++17 for team-owned code

Visual Studio 2022 with the v143 desktop C++ workload is also represented by
a CMake preset for teammates who use it. That preset is not validated on the
reference machine because its VS 2022 installation currently lacks the C++
workload.

## First-time setup

Clone the repository and initialize the engine:

```powershell
git clone <repository-url>
cd <repository-directory>
git submodule update --init
powershell -ExecutionPolicy Bypass -File tools/bootstrap-engine.ps1
```

Do not run the engine's Python 2 `setup.py` or `download-deps.py`. The project
bootstrap script installs the exact dependency archive without changing PATH
or the installed Python versions.

## Build with Visual Studio 2026

Use a Developer PowerShell for Visual Studio, then:

```powershell
cmake --preset vs2026
cmake --build --preset vs2026-debug --parallel
ctest --preset vs2026-debug
```

Open `build/vs2026-win32/TimedRestaurant.slnx`. Select `TimedRestaurant` as
the startup project, set breakpoints, and press F5.

Alternatively, the wrapper locates Visual Studio's private CMake without
changing PATH:

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Debug
```

For a Release build:

```powershell
cmake --build --preset vs2026-release --parallel
ctest --preset vs2026-release
powershell -ExecutionPolicy Bypass -File tools/package-windows.ps1
```

## Build with Visual Studio 2022

Install the **Desktop development with C++** workload, then substitute
`vs2022`, `vs2022-debug`, or `vs2022-release` in the commands above.

The Cocos2d-x 4.0 official Windows dependency bundle contains Win32
prebuilt libraries. The presets therefore target Win32 intentionally; do not
change them to x64 unless the team also rebuilds and validates every engine
dependency for x64.

The top-level CMake configuration translates two obsolete `GWL_*` identifiers
to pointer-width-safe `GWLP_*` identifiers while compiling the engine. This
keeps the pinned Cocos2d-x submodule unchanged and the Git worktree clean.

## Smoke-test controls

The initial application opens a 960 x 540 window. Press WASD or an arrow key;
the status label changes to confirm that Cocos2d-x input dispatch works.

## Collaboration workflow

- `main` must remain buildable.
- Create short branches named `feature/<topic>`, `fix/<topic>`, or
  `docs/<topic>`.
- Each teammate must configure their own Git user name and email.
- Commit examples: `feat(order): add independent timer`,
  `test(recipe): cover burned ingredient transition`.
- Merge only after the relevant Debug build and tests pass.
- Do not commit `build/`, `.vs/`, `dist/`, logs, or downloaded archives.
- Do not edit files under `external/cocos2d-x` as part of normal gameplay work.

Large original audio or art files may use Git LFS. Small runtime PNG files do
not need LFS by default.

## Project scope

The single-player restaurant loop is the required baseline. Gameplay rules go
under `src/gameplay`, while reusable state machines and data models stay in
`src/core` so they can be tested without graphics.

Optional LAN cooperation is deliberately disabled:

```powershell
cmake --preset vs2026 -DRESTAURANT_ENABLE_NETWORKING=ON
```

This switch reserves a compile-time boundary only. It does not yet add a
network library or claim that multiplayer works. If the team later chooses
the bonus feature, network transport belongs under `src/network`; game rules
must remain independent from sockets and serialization.
