# A Game With Roads in the Sky

A small 3D game drawn entirely through our Direct3D 9 HLE, used as a test
suite for the HLE. Every effect is switchable at runtime and the HUD shows
its state, so a wrong pixel can be traced to one effect.

> **Status: experimental.** With all effects on (the default) the scene is
> lit and readable, and the effect HUD grid at the top left shows its green and
> red status colours. Fixing that needed a correction in the d3d9-hle fixed-function
> stage defaults; make sure you build against a current d3d9-hle. "OK" in the
> effect status only means that the defining D3D9/D3DX9 call returned `D3D_OK`;
> it does not mean the visual result was checked beyond the pixel tests.

## Build and run

macOS with Metal, SDL2 and SDL2_ttf (`brew install sdl2 sdl2_ttf pkg-config`):

```sh
sh build.sh
```

The script clones [d3d9-hle](https://github.com/Benjamin-Wegener/d3d9-hle) next
to itself (or uses `HLE_DIR`), builds it and starts the game.

To start with all effects off:

```sh
ROADS_EFFECTS=000000000000000000000000000000000 sh build.sh
```

## Controls

- Space: jump, only from the ground; gravity pulls the ship down and forward
  motion is automatic.
- Left / Right: steer.
- After a crash, one Space press restarts (0.3 s lock so the crash is visible).
- After the goal, Space or N continues to the other level; 1 / 2 select a level.
  Level 2 is longer, narrower and faster.
- R: restart, T: mute, Esc: quit.
- Effect keys (digits and letters) toggle each effect; the HUD grid shows
  green = OK, red = HLE missing, grey = not built, dimmed = toggled off.

## Environment

- `ROADS_EFFECTS`: 33 characters of `1`/`0`, the start state of each effect.
- `ROADS_LEVEL=2`: start in the second level.
- `ROADS_SHOT`: directory for deterministic captured PPM frames.
- `ROADS_CASES`: internal `name/<33-char mask>;<scene>` list used by the pixel
  checks; `ROADS_NOSHAKE` freezes the crash camera for the shock-wave check.

## Known limits

Effects the HLE does not provide are still attempted and reported as
"HLE missing" with their HRESULT; they are never silently faked.

## Related projects

This game is a test program for the HLE:

- [d3d9-hle](https://github.com/Benjamin-Wegener/d3d9-hle) - the Direct3D 9 HLE
- [agent-dispatcher](https://github.com/Benjamin-Wegener/agent-dispatcher) - the dispatcher used to develop it

## How it was built

The game was written by AI coding agents, handed out, reviewed and merged with
[agent-dispatcher](https://github.com/Benjamin-Wegener/agent-dispatcher). No agent merged its own work.

## Licence

MIT, see `LICENSE`. The sound module in `extra/` comes from
[pcrecomp](https://github.com/sp00nznet/pcrecomp) (MIT, with changes), see
`extra/LICENSE.pcrecomp`.
