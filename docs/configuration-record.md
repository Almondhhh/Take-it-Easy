# Environment configuration record

Date: 2026-11-30 (Asia/Shanghai)

## Reference machine

- Windows 11 Home China 25H2, build 26200.9711, AMD64 host.
- Visual Studio Community 2026 18.10.3.
- MSVC 19.51.36260, Host x64 / Target x86.
- Windows SDK 10.0.26100.0.
- Visual Studio CMake 4.3.1-msvc1.
- Git for Windows 2.56.1 and Git LFS 3.8.1.
- Python 3.13.7 and 3.14 retained without PATH changes.
- Cocos2d-x tag `cocos2d-x-4.0`, commit
  `e3438ed3fd10a304b7ca2cd3dad9b29fead818d2`.
- Cocos dependency archive `metal-support-22`.

## Changes made

1. Downloaded the official Cocos2d-x 4.0 repository into
   `external/cocos2d-x` and pinned it as a Git submodule.
2. Installed the official third-party dependency archive without executing
   the engine's Python 2-only scripts.
3. Added private CMake compile definitions for the engine's obsolete Win32
   EditBox indices, without modifying the pinned engine submodule.
4. Added CMake presets for Visual Studio 2026 and Visual Studio 2022.
5. Added a C++17 core library, CTest smoke test, graphical smoke scene,
   build wrapper, packaging script, Git rules, and collaboration docs.
6. Did not modify system PATH, uninstall Python, create a remote repository,
   or install optional VS Code extensions.
7. Selected Timed Restaurant as the project scope, added team formatting and
   warning rules, and reserved a default-off networking boundary.

## Validation results

- CMake configure with Visual Studio 18 2026 / Win32: passed.
- Cocos2d-x engine compile with MSVC 19.51: passed with the project-local
  compatibility definitions.
- Project Debug build: passed.
- Project Release build: passed.
- Debug CTest `core.environment_info`: passed.
- Graphical window creation: passed.
- Cocos keyboard callback after synthetic W key: passed.
- Release delivery directory with EXE and runtime DLLs: created.
- Packaged Release executable window launch: passed.
- Release CTest executable: built, but execution was blocked by the managed
  execution environment (`operation not permitted`). The same test passed in
  Debug; this limitation must be rechecked interactively outside Codex.

## Known warnings and risks

- Cocos2d-x 4.0 is from 2019 and emits CMake deprecation warnings.
- The official Debug third-party libraries omit some PDB files, causing
  linker warning LNK4099. Team source and engine source remain debuggable.
- The official dependency bundle is Win32-only on Windows. x64 is not a
  supported target in this baseline.
- The engine's prebuilt libraries produce runtime-library conflict warnings
  under modern MSVC. Debug and Release both link successfully, but milestone
  builds should receive launch and play-through smoke tests.
- Visual Studio 2022 is installed but lacks the desktop C++ workload. The
  reference machine uses Visual Studio 2026; VS 2022 support remains a preset
  for teammates and is not claimed as locally validated.
