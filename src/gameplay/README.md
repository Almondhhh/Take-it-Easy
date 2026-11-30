# Restaurant gameplay layer

This directory will contain restaurant-specific orchestration after gameplay
development begins. Suggested modules are orders, recipes, ingredients,
stations, levels, and scoring.

Keep reusable state machines and calculations in `src/core`. Do not put Cocos
nodes, sprites, audio calls, or socket APIs in this layer.
