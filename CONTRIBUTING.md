# Contributing

## Before coding

1. Pull `main` and initialize the Cocos2d-x submodule.
2. Create a short branch such as `feature/order-timer` or
   `fix/station-collision`.
3. Confirm ownership of the task with the other team members to avoid editing
   the same scene or resource file at the same time.

## Code boundaries

- Put testable state and rules in `src/core`.
- Put restaurant orchestration in `src/gameplay`.
- Put Cocos scenes, nodes, animation, and input adapters in `src/presentation`.
- Put optional sockets and synchronization in `src/network`.
- Do not modify `external/cocos2d-x` during normal feature work.
- Do not make single-player rules depend on networking.

## Before merging

Run:

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Debug
```

Then launch the game if presentation or resources changed. Keep commits small,
use conventional prefixes such as `feat`, `fix`, `test`, `docs`, and `build`,
and explain non-obvious design decisions in `docs/decisions`.
