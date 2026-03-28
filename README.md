# PixelFlow

## Principle of Programming — Raylib Particle Simulation

![C](https://img.shields.io/badge/language-C-blue)
![Raylib](https://img.shields.io/badge/library-Raylib-green)
![WebAssembly](https://img.shields.io/badge/platform-WebAssembly-purple)

---

# Project Overview

PixelFlow is an interactive sandbox-style particle simulation developed in **C** using the **Raylib graphics library**.

In this simulation, every particle is represented as a **single pixel on a two-dimensional grid**. Each pixel behaves as an independent unit with its own state and behaviour. Through simple rule-based logic, particles interact to create realistic material behaviours.

Different particle types follow physical rules such as:

* gravity
* fluid movement
* combustion
* chemical reactions

These rule-based interactions allow complex dynamic patterns to emerge naturally from simple code logic.

This project was developed as part of the **Principle of Programming** module to demonstrate:

* Structured programming
* Modular design
* Abstraction
* State management
* Real-time simulation techniques

---

# AI and External Code Acknowledgement

All use of AI tools and external assistance is documented in:

[docs/AI_USAGE.md](docs/AI_USAGE.md)

This documentation follows the module’s academic requirements for transparency in AI usage.

---

# Build Instructions

The project is compiled to **WebAssembly** using the POP build environment.

The recorded sound assets are included in `resources/`. Compile the program with:

```bash
/opt/pop/bin/build-wasm.sh src/main.c src/grid.c src/particle.c src/physics.c \
  src/render.c src/ui.c src/game.c src/level.c src/audio.c \
  --preload-file resources/audio/sfx_sand.wav \
  --preload-file resources/audio/sfx_water.wav \
  --preload-file resources/audio/sfx_water_drip.wav \
  --preload-file resources/audio/sfx_stone.wav \
  --preload-file resources/audio/sfx_fire_loop.ogg \
  --preload-file resources/audio/sfx_wood_place.wav \
  --preload-file resources/audio/sfx_wood_burn.wav \
  --preload-file resources/audio/sfx_acid.wav \
  --preload-file resources/audio/sfx_oil.wav \
  --preload-file resources/audio/sfx_steam.wav \
  --preload-file resources/audio/sfx_lava_loop.ogg \
  --preload-file resources/audio/sfx_gunpowder_explode.wav \
  --preload-file resources/audio/sfx_ice.wav
```

Sound source notes are documented in `docs/AUDIO_ASSETS.md`.

This command generates an **`out/` directory** containing:

* the compiled `.wasm` file
* supporting JavaScript files
* a generated HTML page used to run the simulation in a browser

---

# Initial Setup (First-Time Execution)

Before running a POP WebAssembly application, a **port must be allocated**.

Run:

```bash
/opt/pop/bin/allocate_port.sh
```

After allocation, need to open a **new terminal session** so the environment variable updates correctly.

The port can be verified using:

```bash
echo $MY_PORT
```

This should return a **five-digit port number**.

---

# Running the Application

Start the application with:

```bash
/opt/pop/bin/run-wasm.sh
```

This launches a **local web server** that serves the compiled files inside the `out/` directory.

The simulation can then be accessed in the browser using:

```
localhost:XXXXX
```

Where **XXXXX** is the allocated port number.

---

# Simulation Controls

### Sandbox Mode Controls

| Key                | Function                  |
| ------------------ | ------------------------- |
| 1                  | Sand                      |
| 2                  | Water                     |
| 3                  | Stone                     |
| 4                  | Fire                      |
| 5                  | Wood                      |
| 6                  | Acid                      |
| 7                  | Oil                       |
| 8                  | Steam                     |
| 9                  | Lava                      |
| G                  | Gunpowder                 |
| I                  | Ice                       |
| 0                  | Eraser                    |
| Space              | Pause / Resume simulation |
| C                  | Clear grid                |
| Left Mouse Button  | Paint particles           |
| Right Mouse Button | Erase particles           |

### Challenge Mode Controls

| Key                | Function                              |
| ------------------ | ------------------------------------- |
| 1-9, G, I          | Select an allowed particle            |
| 0                  | Eraser                                |
| Space              | Pause / Resume challenge              |
| R                  | Restart current level                 |
| Esc                | Return to level selection             |
| Left Mouse Button  | Paint editable cells below the HUD    |
| Right Mouse Button | Erase editable cells below the HUD    |
| Toolbar Buttons    | Select allowed particles from the HUD |

---

# Simulation Behaviour

Each particle type follows rule-based logic executed during each simulation update.
These behaviours are implemented inside **`physics.c`**.

### Sand

* Affected by gravity
* Moves downward if the cell below is empty
* Slides diagonally if blocked

### Water

* Falls downward due to gravity
* Spreads sideways when blocked
* Simulates fluid flow behaviour

### Stone

* Static particle
* Does not move
* Acts as a solid barrier

### Fire

* Moves upward slowly
* Spreads to flammable materials such as wood
* Disappears after a short lifetime

### Wood

* Static particle
* Burns when in contact with fire
* Converts into fire particles

### Acid

* Flows like a liquid
* Reacts differently with each material
* Gradually disappears after reacting

### Oil

* Flows like a liquid
* Floats above water
* Ignites quickly and spreads fire

### Steam

* Forms when water is heated by fire or lava
* Rises quickly with random drift
* Dissipates into the air after a short time

### Lava

* Moves more slowly than water
* Burns nearby flammable materials
* Solidifies into stone when touching water

### Gunpowder

* Falls like a granular solid
* Explodes when heated or ignited
* Triggers short fire-chain reactions

### Ice

* Remains static like a solid barrier
* Melts near heat sources
* Slowly freezes touching water

### Heat Reactions

* Water can turn into steam near fire or lava
* Lava cools into stone when it touches water or ice
* Ice melts near nearby heat sources

---

# Technical Structure

The project follows a **modular architecture**, where responsibilities are separated into individual source files.

## Source Files (.c)

| File         | Responsibility                                 |
| ------------ | ---------------------------------------------- |
| `main.c`     | Program entry point and main simulation loop   |
| `grid.c`     | Grid structure and particle storage            |
| `particle.c` | Particle definitions and creation logic        |
| `physics.c`  | Simulation behaviour and particle interactions |
| `render.c`   | Rendering particles using Raylib               |
| `ui.c`       | Keyboard and mouse input handling              |
| `game.c`     | Screen flow, challenge mode, and HUD logic     |
| `level.c`    | Challenge level layouts and win conditions     |
| `audio.c`    | Recorded sound loading, loop control, playback |

---

## Header Files (.h)

Header files define shared:

* data structures
* constants
* function declarations

Examples include:

* `grid.h`
* `particle.h`
* `physics.h`
* `render.h`
* `ui.h`

This modular design improves:

* readability
* maintainability
* debugging

which aligns with the learning objectives of the module.

---

# Project File Structure

The project contains several file types that work together to run the simulation inside a web browser.

### HTML File

Two HTML files are involved in running the WebAssembly application.

**`shell.html`**

This file acts as the template for the browser interface of the WebAssembly application.

It contains:

* a `<canvas>` element for rendering graphics
* interface controls (buttons)
* a console/output area
* the `{{{ SCRIPT }}}` placeholder where the loader script is injected during compilation

This file defines the layout and structure of the webpage used to run the simulation.

---

**`index.html`**

This file is automatically generated during the build process.

It is created from `shell.html` and includes the required scripts to run the WebAssembly program in the browser.

The file loads:

* `index.js` (JavaScript loader)
* `index.wasm` (compiled WebAssembly program)
* `index.data` (runtime assets if present)

This is the actual webpage opened by the browser when the simulation runs.

---

### WebAssembly Binary

Example:

`index.wasm`

This file is the **compiled binary version of the C program**.

It:

* runs inside the browser
* executes at near-native speed
* is generated automatically during compilation

---

### JavaScript Loader

Example:

`index.js`

This generated file loads the `.wasm` module and connects it with browser APIs.

Responsibilities include:

* loading the WebAssembly file
* setting up the runtime environment
* linking browser functionality with C functions

It acts as a **bridge between the browser and the WebAssembly program**.

---

### Data File

Example:

`index.data`

This file contains runtime assets or additional program data.
It is automatically loaded when the WebAssembly application starts.

---

### Markdown Files

Example:

`README.md`

Markdown files are used for project documentation, including:

* Build instructions
* Project description
* Simulation controls
* Technical explanations

Supporting documentation is stored in `docs/`, while `README.md` remains at the repository root as the main project entry point.

They render cleanly on platforms such as GitHub.

---

### Shell Scripts

Example:

`build-wasm.sh`

This Bash script automates the compilation process.
It runs the compiler and converts the C source code into:

* `.wasm`
* `.js`
* `.html`

Using a script avoids manually typing long compile commands.

---

### Build Output Folder

**`out/`**

The `out/` directory contains the files generated during compilation.

Typical contents include:

* `index.wasm`
* `index.js`
* `index.html`
* `index.data`

These are **generated build artifacts and should not be edited manually**.

---

# Compilation and Execution Pipeline

The full pipeline for running the simulation in the browser is:

```text
C Source Files (.c + .h)
        ↓
Emscripten Compiler
        ↓
WebAssembly Binary (.wasm)
        ↓
JavaScript Loader (.js)
        ↓
HTML Template (shell.html)
        ↓
Generated Web Page (index.html)
        ↓
Browser Canvas renders the particle simulation
```

This process allows a **C program to run directly inside a web browser using WebAssembly**.

---

# Frame Rate Control

The simulation runs at a **fixed frame rate** using Raylib’s `SetTargetFPS()` function.

Maintaining a stable frame rate ensures that:

* Particle movement remains consistent
* Simulation speed does not vary between systems
* Rendering and physics updates stay synchronized

The current frame rate is displayed using **Raylib’s `GetFPS()` function** for performance monitoring.

---

# Simulation Preview

Below are example screenshots of the project interface and gameplay modes running in the browser.

### Menu Page

![Menu Page](resources/images/Menu%20Page.png)

[Open image](resources/images/Menu%20Page.png)

### Sandbox Mode

![Sandbox Mode](resources/images/Sandbox%20Mode.png)

[Open image](resources/images/Sandbox%20Mode.png)

### Challenge Mode

![Challenge Mode](resources/images/Challange%20Mode.png)

[Open image](resources/images/Challange%20Mode.png)

---

# Improvements for Demo 2

For Demo 2, the project was extended from a basic particle sandbox into a more complete interactive application with improved structure, gameplay systems, and simulation depth.

**1. Added a game layer around the simulation**

* Implemented a main menu
* Added level selection
* Added challenge mode
* Added win and fail screens
* Added retry / next level flow
* Added star-based level scoring

**2. Introduced structured level design**

* Created multiple challenge levels
* Each level has its own:
    * layout
    * objectives
    * timer
    * allowed particle types
    * completion rules
* Added logic to detect when a level has stabilised before checking win/fail conditions

**3. Expanded the particle system**

* Added new particle types:
    * Oil
    * Steam
    * Lava
    * Gunpowder
    * Ice

**4. Improved physics and interactions**

* Reworked the physics update into a cleaner dispatch-table style system
* Added more advanced interactions, including:
    * water turning to steam near heat
    * oil floating and igniting
    * lava reacting with water and solidifying
    * gunpowder fuse and chain explosions
    * ice melting and freezing behaviour
    * improved acid reactions with materials

**5. Added an audio system**

* Implemented a dedicated audio module
* Added placement sounds
* Added reaction/explosion sounds
* Added looping ambience for effects such as fire and lava
* Integrated sound triggers into gameplay and simulation events

**6. Improved UI and usability**

* Added improved HUD elements for challenge mode
* Added better particle labels
* Added improved controls and keybindings
* Added packaged fonts
* Improved interface layout to make the program easier to use and demonstrate

**7. Reorganised assets and project files**

* Reorganised resources into clearer folders such as:
    * images
    * audio
    * fonts
* Updated related paths and documentation

**8. Better alignment with marking criteria**

These changes improve the project in the areas the assessment values most:

* stronger interactivity
* more advanced rendering and behaviour
* clearer code structure and formatting
* better demonstration of problem solving
* better evidence of understanding of functions, structs, pointers, modular design, and more advanced C concepts.
