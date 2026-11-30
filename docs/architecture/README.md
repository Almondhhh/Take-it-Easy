# Architecture baseline

The repository separates engine-facing presentation code from portable game
rules:

- `src/core`: pure C++17 rules and data; no Cocos2d-x headers.
- `src/app`: application lifecycle and scene startup.
- `src/presentation`: Cocos2d-x scenes, UI, animation, and input adapters.
- `src/platform`: platform entry points and platform-specific adapters.
- `src/gameplay`: add after the team confirms the selected course project.
- `src/network`: add only if the four-person LAN project is selected.

Keep logic in `src/core` whenever it can be tested without opening a window.
