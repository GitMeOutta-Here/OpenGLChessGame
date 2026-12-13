# CLAUDE.md

## Rule: no changes without explicit permission

**Never modify, create, delete, rename or move any file in this repository unless the user explicitly asks for that specific change.**

- When asked to find, diagnose or explain a problem (for example "why is the build failing?"), **only report** the cause and propose the fix. Do not apply it.
- Before making any change, describe exactly what you would change (file, lines, before/after) and **wait for the user to approve it**.
- Approval covers only the change that was approved. Don't extend it to other files, "while I'm here" cleanups, refactors, formatting or comment edits.
- This includes build files (`CMakeLists.txt`, `CMakeSettings.json`, `app.rc`), assets, `.gitignore`, and git operations (commit, stash, checkout, reset, branch).
- Read-only actions are fine without asking: reading files, searching, and building into the existing `out/build/*` folders to check for errors.

## Project overview

A one-player chess game (human vs. built-in engine) written in C++17 with modern OpenGL 4.4 core, GLFW, GLM and stb_image. All UI is drawn with OpenGL textures; there is no UI library. See `README.md` for full details on rules, layout constants and the to-do list.

### Source layout (`src/`)

| File / folder | Contents |
| --- | --- |
| `main.cpp` | Window, render loop, GLFW input callbacks, all drawing and UI layout. Defines `GameState`, `RenderContext`, `DragState`, `ButtonState`, `SlideAnim`, `EngineResult` |
| `ChessLogic.h` | `pieces`/`colors`/`states` enums, `Board` class, FEN decoder, all chess rules (check, castling, en passant, promotion, mate/stalemate) |
| `ChessEngine.h` | `Engine` class: evaluation (piece-square tables), search, `perft`. Search can be stopped via `stopFlag` |
| `OpeningBook.h` | Opening move book for the engine |
| `shader.h` | Shader loader |
| `perft_main.cpp` | Separate `Perft` console executable for move-generation testing |
| `app.rc` | Windows resource file (app icon) |
| `boardShaders/`, `pieceShaders/` | GLSL shaders |
| `ChessPieces/`, `Icons/`, `DifficultyLevels/` | PNG assets (copied next to the exe after each build) |

### Key design points

- The engine runs on a worker thread: `GameState` holds a `std::future<EngineResult>` and a shared `std::atomic<bool>` stop flag. Because of `std::future`, `GameState` is **move-only**. `resetGame()` does `gs = GameState{}`, so every member (including `Engine`) must stay move-assignable. Non-static `const` data members in `Engine` will break the build. Lookup tables should be `static constexpr`.
- Difficulty levels: `Difficulty` enum (Easy, Medium, Hard, Death Incarnate), selected via buttons in the UI.
- Board indexing: `row * 8 + col`, index 0 = a1, row 0 drawn at the bottom. `startFEN` in `main.cpp` is the standard FEN with its **ranks reversed** (this is intentional; see README).
- One `GameState` lives in `main()`; GLFW callbacks reach it through `RenderContext` set with `glfwSetWindowUserPointer`.

### Building (Windows)

- CMake ≥ 4.0, MSVC (Visual Studio), Ninja. Configurations live in `out/build/x64-Debug` and `out/build/x64-Release`.
- Targets: `OpenGLChessGame` (the game) and `Perft` (console perft test).
- From a plain shell the MSVC environment isn't loaded, so headers like `<string>` aren't found. Build from a VS Developer prompt, or wrap the build in `vcvars64.bat`:
  `cmd /c "\"<VS install>\VC\Auxiliary\Build\vcvars64.bat\" && cmake --build out\build\x64-Debug"`
- Debug links the DLL runtime with `lib-vc2022/glfw3.lib`. Other configs link the static runtime (`/MT`) with `lib-vc2019/glfw3_mt.lib` and use the Windows subsystem (no console).
- A `Linux` branch exists but is out of date.
