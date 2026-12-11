# Wildwood Workshop

A playable 3D adventure set in Fernlight Glade. Choose Fenn the red fox, Pip the cottontail rabbit, or Tansy the box turtle. Explore the trail, collect three board bundles, and solve an everyday multiplication problem to open the bridge. On the north bank, identify an animal from its tracks and learn what happens when pond water evaporates.

## Play locally

Install [CMake](https://cmake.org/download/) 3.20 or later, a C++20 compiler, [Node.js](https://nodejs.org/) 20 or later with npm, and Python 3. Install and activate the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html). The project was built with Emscripten 4.0.23. For a fresh SDK checkout, run these commands from its directory on macOS or Linux:

```sh
./emsdk install 4.0.23
./emsdk activate 4.0.23
source ./emsdk_env.sh
```

From the root of your Wildwood Workshop clone, in the same shell:

```sh
npm --prefix web ci
scripts/build-wasm.sh
npm --prefix web run dev
```

Open [http://127.0.0.1:5173/](http://127.0.0.1:5173/) in a WebGL 2 browser. Use **WASD** or the **arrow keys** to move, **E** to interact, and **J** to open the field journal. The interaction button also works with a mouse or touch. Devices with a coarse pointer show on-screen movement controls.

Use **Save** to store your explorer, position, discoveries, and quest progress. In camp or after a reload, choose **Continue saved adventure**. There is one manual save per browser profile and origin. The preview server uses a different port, so it has a separate slot. A question can be reopened at its station after loading.

## Build and test

```sh
scripts/check.sh
python3 scripts/loc.py
```

The check script runs the native C++ build and CTest suites, checks quest reachability, compiles WebAssembly, tests the WebAssembly bridge and browser utilities with Node, and creates the TypeScript/Vite production build in `web/dist`.

On Apple Silicon, the native check uses the active Emscripten LLVM by default. Set `CXX` before running the checks to select a native compiler that matches your installed SDK. If changing compilers in an existing checkout, remove the corresponding generated CMake build directory before configuring again.

For the optional Playwright suite:

```sh
cd web
npx playwright install chromium --only-shell
npm run test:browser
```

Playwright serves the production build at port 4173. You can set `WORKSHOP_CHROME` to a compatible Chrome executable. To preview the production build manually, run `npm --prefix web run preview` from the repository root.

## Project layout

| Path | Responsibility |
| --- | --- |
| `engine/include/wildwood` and `engine/src` | C++20 world and progress state, collision, interactions, learning rules, save validation, and serialized presentation data |
| `engine/src/browser.cpp` | Emscripten entry points. The browser submits commands and receives world, frame, and quest state |
| `engine/tools` | Native content checker for reachability and progression |
| `content/glade.world` | World layout, animal stats, objects, quest requirements, and rewards |
| `content/glade.questions` | Prompts, answer choices, hints, and explanations |
| `web/src` | Three.js scene, primitive animal models, keyboard and touch input, dialogs, journal, and browser storage |
| `engine/tests` and `web/tests` | Native, WebAssembly, browser utility, and Playwright suites |

The engine owns gameplay state and checks every command. The Three.js renderer reads the engine’s snapshots. The JSON contract exposes answer choices and returns feedback after submission. Save version 1 is deterministic text with a world ID and engine-validated progress. Opening the bridge is derived from the completed bridge quest. A rejected save leaves the active session intact.

## Edit learning content

Content files are UTF-8 pipe-delimited records. A leading `#` marks a comment. The files include field-order comments. IDs use lowercase ASCII letters, numbers, and hyphens. Coordinates are in world units with north at negative Z.

1. Add a `question` record to `content/glade.questions`. Supply three distinct choices, a correct choice index from `0` through `2`, a clue, and an explanation.
2. Reference its ID from a `quest` row in `content/glade.world`. A quest uses a station, optional comma-separated sample IDs, and an optional prerequisite quest.
3. Run the checks. The parser validates references and cycles. The content checker estimates reachability using the same clearance and interaction distances as the game. Play the route after changing geometry or overlapping interaction zones.

Save compatibility depends on stable world and object IDs. Change the world ID for incompatible edits such as deleting existing quest IDs or significantly altering collision geometry. Adding question text or changing hints does not require a save version change.

The first area uses simple original geometry. Mechanical transformations, enemy encounters, open-world expansion, and procedural quests are deferred.

## License

Wildwood Workshop is released under the [MIT License](LICENSE).
