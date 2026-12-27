# Changes

Modified version of [origami-ltd/wasm-generals](https://github.com/origami-ltd/wasm-generals) (commit `46382a383da270e16a60a28ecf342b569b998111`). Changes made in December 2026.

**Survival** (`Survival.cpp`, `survie.js`, `stress.js`)
- Endless waves, harder each time, alone or as a team, with aircraft and special waves.
- Separate stress test: any wave number, unlimited money.

**Unit view and piloting** (`SDL3GameEngine.cpp`, `W3DView.cpp`, `vue.js`, `cockpit.js`)
- See from a unit, inside or behind it, and drive it with ZQSD, helicopters and planes included.
- Cockpits that turn see-through when enemies are in range.
- Fire with the space bar while moving, change target with the arrow keys, change weapon, see the ammunition left.

**Together** (`SharedBase.cpp`, `equipe.js`, `duo.js`)
- Games between 2 to 4 browsers on the same network.
- Several players commanding one base.

**Tactical map** (`carte.js`, `carte.html`, `icones.js`)
- A phone shows the battle of the computer, selects units and gives orders. It follows the radar rules of the game.

**Patrols** (`Patrol.cpp`, `ronde.js`)
- Draw a route, units go back and forth along it. Aircraft reload, then resume.

**Comfort**
- Touch controls, zoom slider, arrows on the edges of the map, softer shadows.
- Saved games kept by the server and shared between devices, rescue save if the graphics card gives up.

**Speed** (`WebGPUD3D8.cpp`, `AIPathfind.cpp`)
- Models that do not change stay on the graphics card, which places and lights them itself.
- Path searches are spread over several steps and no longer check the same thing twice.
