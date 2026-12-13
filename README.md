# OpenGL Chess

A one-player chess game, you against a built-in engine, written in C++17 with modern OpenGL (4.4 core profile), GLFW, GLM and stb_image. You play White and the engine plays Black. Pieces are moved by dragging them with the mouse or by clicking. All of the user interface (status message, **Play Again** button, captured-piece trays, legal-move dots, promotion panel, difficulty menu and evaluation bar) is drawn with OpenGL textures; there is no UI library.

The engine uses magic bitboards for move generation, an alpha-beta search with quiescence search and iterative deepening, and a small opening book. It runs on a worker thread, so the window stays responsive while it thinks.

The project builds on Windows (Visual Studio + CMake) from the `main` branch. A `Linux` branch exists but is out of date (see [Building on Linux](#building-on-linux-fedora-43)).

![Game in progress against the engine: the difficulty menu and evaluation bar on the left of the board, captured-piece trays above and below it, and the Play Again button and status message on the right](Dependencies/docs/Screenshot.png)

> **Status:** all of the rules of chess are in: every piece's movement, check, checkmate, stalemate, castling, en passant and pawn promotion (with a choice of piece). The engine plays a full game at four difficulty levels. What is still missing to call the game complete is the set of **draw rules** (insufficient material, fifty-move rule, threefold repetition), plus the bugs and loose ends listed under [Known issues](#known-issues) and [Still to do](#still-to-do).

---

## Contents

- [Features](#features)
- [Controls](#controls)
- [Difficulty levels](#difficulty-levels)
- [Project layout](#project-layout)
- [Dependencies](#dependencies)
- [Building on Windows](#building-on-windows-visual-studio)
- [Building on Linux (Fedora 43)](#building-on-linux-fedora-43)
- [How it works](#how-it-works)
- [Known issues](#known-issues)
- [Still to do](#still-to-do)
- [Nice to have](#nice-to-have)
- [Housekeeping](#housekeeping)

---

## Features

| Area | What works |
| --- | --- |
| Rendering | 8×8 board drawn as 64 scaled copies of one unit quad; piece and UI textures with alpha blending; an aspect-correct orthographic projection, so the board stays square when the window is resized. The window keeps redrawing while it is being resized (`glfwSetWindowRefreshCallback`) |
| Board state | `ChessBoard` class holding a 64-square array **and** eight bitboards (one per colour and one per piece type), loaded from a FEN-style placement string |
| Move generation | Knight and king moves from precomputed attack tables; rook, bishop and queen moves from **magic bitboards**; pawn pushes, captures and en passant generated directly |
| Check and checkmate | A move that leaves your own king in check is refused. After every move the game checks whether the side to move has any legal move and sets the state to **normal**, **check**, **checkmate** or **stalemate**. A board with only the two kings left is reported as stalemate |
| Castling | King side and queen side, for both colours. Refused if the king or that rook has moved, a square in between is occupied, or the king is in check, passes through check or lands in check. The rook is moved automatically |
| En passant | Available for one move after an enemy pawn's two-square advance; the captured pawn is removed from the square beside the capturing pawn |
| Pawn promotion | When your pawn reaches the last rank, a panel beside the board offers a queen, rook, bishop or knight. The board is locked until a piece is chosen. The engine picks its own promotion piece |
| Computer opponent | Alpha-beta search with iterative deepening, a time limit, MVV-LVA move ordering, check extensions and quiescence search. Runs on a worker thread and can be stopped at any time |
| Opening book | 16 opening lines for Black (Sicilian Najdorf, Scandinavian, Dutch, King's Indian). While the game is still in book, the engine plays a random matching book move instead of searching |
| Difficulty menu | Four levels (Easy, Medium, Hard, Death Incarnate), shown as faces in a column left of the board. The chosen level is highlighted red; changing it while the engine is thinking restarts the search with the new settings |
| Evaluation bar | A bar between the difficulty menu and the board shows who is ahead. It eases smoothly to the new value after every move |
| Move animation | Click-to-move and engine moves slide to their target square (ease-out, 0.3 s). A captured piece stays visible until the mover lands, and the rook slides along when castling |
| Legal-move dots | While a piece is selected or dragged, a dot is drawn on every square it can legally move to |
| Drag-and-drop | Press to lift a piece; it follows the cursor at 110% size and is drawn on top. The square under the cursor is highlighted, and releasing drops the piece there. An illegal drop, a drop off the board or a right-click sends the piece back |
| Click-to-move | Click a piece to select it (red square), then click the destination square. Clicking the selected piece again deselects it |
| Highlights | Selected square (red), drop target while dragging (light), and the square the last move landed on (yellow), for both your moves and the engine's |
| Captured pieces | Captured pieces appear in a tray above and below the board, sorted from most to least valuable |
| Status message | An image to the right of the board shows *White/Black to play*, *White/Black in check*, the checkmate result, or *Stalemate* |
| Buttons | Play Again, the promotion choices and the difficulty faces shrink while pressed, ease back when released, and pulse gently while hovered |
| Idle CPU | The loop sleeps on `glfwWaitEventsTimeout(0.1)` and only polls every frame while something is animating. The engine thread wakes the loop with `glfwPostEmptyEvent()` when its move is ready |
| App icon | `app.rc` embeds `Icons/Easy.ico` as the window and executable icon |

## Controls

| Action | Input |
| --- | --- |
| Move a piece | Left-drag it to the target square, **or** click it, then click the target square |
| Castle | Move the king two squares toward the rook |
| Capture en passant | Move your pawn diagonally onto the square the enemy pawn skipped over |
| Promote | Move a pawn to the last rank, then click a piece in the promotion panel |
| Cancel a drag | Right-click while dragging, or release outside the board |
| Deselect | Click the selected piece again, or click off the board |
| Choose difficulty | Click a face in the difficulty menu (top = Easy, bottom = Death Incarnate) |
| Reset the game | **Play Again** button (keeps the chosen difficulty) |
| Quit | Close the window (`Esc` is not hooked up yet) |

You can't move pieces while the engine is thinking; the board ignores clicks until its move has been played.

## Difficulty levels

Each level sets a maximum search depth and a time limit (`difficultySettings` in `main.cpp`). The search stops at whichever comes first and plays the best move from the deepest search that finished.

| Level | Max depth (plies) | Time limit |
| --- | --- | --- |
| Easy | 1 | 0.0006 s |
| Medium (default) | 2 | 0.0055 s |
| Hard | 5 | 0.5 s |
| Death Incarnate | 7 | 6 s |

On top of the depth limit, the search extends checks (in the first 8 plies) and runs a capture-only quiescence search at the leaves, so it always looks a little deeper than the number above.

## Project layout

```
OpenGL/
├── CMakeLists.txt          Windows build: OpenGLChessGame, Perft and MagicTest targets
├── CMakeSettings.json      Visual Studio configurations (x64-Debug, x64-Release)
├── README.md
├── findMagics.cpp          Stand-alone tool that searches for the magic numbers (not part of the build)
├── src/
│   ├── main.cpp            Window, render loop, input callbacks, engine thread, all drawing and UI layout
│   ├── ChessBoard.h        pieces/colors/states enums, ChessBoard class, bitboards, FEN decoder, all chess rules
│   ├── MagicBitBoards.h    Masks, magic numbers and lookup tables for rook/bishop/queen attacks
│   ├── ChessEngine.h       Engine class: evaluation, piece-square tables, search, quiescence, perft
│   ├── OpeningBook.h       Opening lines for Black and the book lookup
│   ├── shader.h            Shader loader (compile, link, uniform setters)
│   ├── perftMain.cpp       Perft console program (counts legal move sequences to depth 1–6)
│   ├── magicTestMain.cpp   MagicTest console program (magic lookups vs. slow ray-walking: accuracy and speed)
│   ├── app.rc              Windows resource file (app icon)
│   ├── boardShaders/       bShader.vert / bShader.frag: solid colour per quad
│   ├── pieceShaders/       pShader.vert / pShader.frag: textured quad, discards transparent pixels
│   ├── ChessPieces/        b-*.png and w-*.png piece images (12 files)
│   ├── DifficultyLevels/   Easy, Medium, Hard and Death-Incarnate faces for the difficulty menu
│   ├── Icons/              UI images: status messages, PlayAgainButton, MoveDots, PromotionPanel, Easy.ico
│   └── BloodyGuy/          Wolf*.png face images (not used by the code yet)
└── Dependencies/
    ├── glad/  KHR/         OpenGL 4.4 core function loader
    ├── GLFW/               Headers + prebuilt Windows libraries (lib-vc2022 for Debug, lib-vc2019 /MT for Release)
    ├── glm/                Header-only maths library
    ├── stb/                stb_image (PNG loading); stb_image.cpp holds the implementation
    └── docs/               Screenshot.png used at the top of this README
```

## Dependencies

| Library | Purpose | Windows | Linux |
| --- | --- | --- | --- |
| OpenGL 4.4 core | Rendering | `opengl32` (system) | `mesa-libGL-devel` or your GPU driver |
| GLFW 3.4 | Window, context, mouse and keyboard | Bundled: `lib-vc2022/glfw3.lib` (Debug), `lib-vc2019/glfw3_mt.lib` (Release) | `glfw-devel` package |
| GLAD | Loads OpenGL function pointers | Bundled source | Bundled source |
| GLM | Matrices and vectors (`ortho`, `translate`, `scale`, `inverse`) | Bundled headers | Bundled headers |
| stb_image | Loads the PNG textures | Bundled header | Bundled header |

The engine, magic bitboards and opening book use only the C++17 standard library (plus the MSVC intrinsic `_BitScanForward64`).

## Building on Windows (Visual Studio)

1. Open the `OpenGL` folder in Visual Studio with **File → Open → Folder**. Visual Studio detects `CMakeLists.txt`.
2. Select the `x64-Debug` or `x64-Release` configuration and build (**Build → Build All**).
3. Run `OpenGLChessGame.exe` from `out/build/<config>/`. Post-build steps copy `boardShaders/`, `pieceShaders/`, `ChessPieces/`, `Icons/` and `DifficultyLevels/` next to the executable, and the debugger's working directory is set to that folder, so the relative asset paths resolve.

| Configuration | Runtime | GLFW library | Console window |
| --- | --- | --- | --- |
| Debug | DLL runtime (`/MDd`) | `lib-vc2022/glfw3.lib` | Yes; the engine prints its search statistics after each move |
| Release (and other non-Debug) | Static runtime (`/MT`), so no VC++ Redistributable is needed | `lib-vc2019/glfw3_mt.lib` | No (Windows subsystem) |

Two console programs are built alongside the game:

- **`Perft`** loads a test position and prints the number of legal move sequences at depths 1 to 6 with the time taken. Compare the counts with the published values for that position to check move generation.
- **`MagicTest`** places a rook and a bishop on every square of seven test positions and compares the magic-bitboard attacks with a slow ray-walking generator. It prints the number of matches and the speed of both methods.

`CMakeLists.txt` asks for CMake 4.0 or newer. From a plain shell the MSVC environment isn't loaded, so build from a **Developer Command Prompt** or wrap the build in `vcvars64.bat`:

```
cmd /c "\"<VS install>\VC\Auxiliary\Build\vcvars64.bat\" && cmake --build out\build\x64-Debug"
```

## Building on Linux (Fedora 43)

The `Linux` branch holds a Linux-specific `CMakeLists.txt` that links the system GLFW and OpenGL libraries instead of the Windows `.lib` files. **It has not been updated since before the texture-based UI, the bitboards and the engine were added**, so it needs `main` merged into it, and then:

- its `CMakeLists.txt` updated to the current source files, targets and asset folders (`DifficultyLevels/` included), without `app.rc`;
- `_BitScanForward64` and `<intrin.h>` in `ChessBoard.h` replaced with a portable bit scan (`__builtin_ctzll`, or `std::countr_zero` in C++20);
- `#include "magicBitBoards.h"` changed to `"MagicBitBoards.h"` (Linux file names are case-sensitive).

Once that is done:

```bash
# one-time setup
sudo dnf install cmake gcc-c++ glfw-devel mesa-libGL-devel

git checkout Linux
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Debug
cmake --build build-linux -j

# run from the build folder (assets are loaded with relative paths)
cd build-linux
./OpenGLChessGame
```

Merging both build files into one with `if(WIN32) … else() … endif()` would remove the need for the branch (see [Housekeeping](#housekeeping)).

---

## How it works

### Coordinates and layout

- The board is `8 × squareDimensions` (`0.18`) world units wide, centred on the origin, so it covers **−0.72 to 0.72** on both axes (`boardStart = −0.72`).
- `makeProjection()` builds an orthographic projection that keeps squares square for any window shape. Drawing and mouse picking (`cursorToWorld()` then `worldToSquare()`) both use it, so they always agree, including on resized and high-DPI windows.
- **Row 0 is drawn at the bottom.** The board array index is `row * 8 + col`, so index 0 is a1 (bottom-left from White's side) and index 63 is h8. Bit `n` of every bitboard is the same square as `board[n]`. White starts on rows 0–1 and moves **up**; Black starts on rows 6–7 and moves **down**.
- Every UI element's position and size is a named constant at the top of `main.cpp` (tray, button, evaluation bar, difficulty menu, status message and promotion panel constants).
- Most UI images in `Icons/` are 1920 × 1080 canvases with the artwork in the middle. Their quads are therefore drawn in a 16 : 9 shape (`resetBtnSize`, the move dots at `squareSize * 1.777`). The promotion panel goes one step further: `promoPanelPxMin` / `promoPanelPxMax` record the pixel rectangle the panel occupies inside its canvas, and `drawPromotionTray()` scales and shifts the quad so that exactly that rectangle covers the four piece slots plus `promotionPanelPad`.

### Board state and FEN

`ChessBoard::FENdecoder` fills the array and the bitboards **in string order starting at index 0**. Standard FEN lists rank 8 first, but index 0 is a1, so the game loads the starting position with its ranks reversed. The two strings in `main.cpp` are named the other way round from what you might expect:

| Name | Value | Used for |
| --- | --- | --- |
| `startFEN` | `"RNBQKBNR/PPPPPPPP/8/8/8/8/pppppppp/rnbqkbnr"` (ranks reversed) | Loaded at startup and by **Play Again** |
| `revStart` | `"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"` (standard FEN) | Not used |

Uppercase letters are White and lowercase letters are Black. Only the piece-placement field is read. `perftMain.cpp` and `magicTestMain.cpp` each have a `toEngineFEN()` helper that turns a standard FEN into this format.

Besides the 64 squares, `ChessBoard` stores:

| Member | Meaning |
| --- | --- |
| `BitBoards[8]` | 0 White pieces, 1 Black pieces, 2 pawns, 3 knights, 4 bishops, 5 queens, 6 kings, 7 rooks. A piece's bitboard ANDed with its colour's bitboard gives, for example, the White knights |
| `sideToMove` | Whose turn it is |
| `currentGameState` | `NORMAL`, `CHECK`, `CHECKMATE` or `STALEMATE` for the side to move |
| `moveCount` | Half-moves played so far (used by the opening book and the evaluation's game phase) |
| `wKingMoved`, `bKingMoved` | Set when that king moves (castling rights) |
| `wRook0Moved` … `bRook7Moved` | Set when anything leaves or lands on that rook's corner (castling rights; see `updateRookFlags()`) |
| `enPassantCol`, `enPassantRow` | Square skipped by the last two-square pawn move, or −1 |
| `promotionPending`, `promoCol`, `promoRow` | A pawn is waiting to be promoted on that square |
| `gameOver` | Set on checkmate or stalemate; the engine won't start a search once it is set |

The captured-piece lists now live in `GameState` (`capturedByWhite`, `capturedByBlack`), filled by `recordCapture()` in `main.cpp`.

### Magic bitboards

Rook, bishop and queen attacks are looked up instead of being walked square by square (`MagicBitBoards.h`):

1. **Mask** the occupancy down to the squares that can block this piece on this square (`getRookMask()`, `getBishopMask()`). Edge squares are left out: the last square on a ray is attacked whether it is occupied or not, so it never changes the answer.
2. **Multiply** by the square's magic number and **shift** right by `64 − n` (n = bits in the mask). This gives an index into that square's slice of the attack table.
3. **Look up** the attack bitboard at that index. A queen is `magicRook() | magicBishop()`.

At startup `createTheMagic()` fills in each square's mask, magic, shift and table pointer, and `findTheMagic()` fills the tables by computing the attacks for every blocker arrangement with the slow ray-walking functions. The tables share one array per piece type, each square taking exactly `2^n` entries: `rookBlockers[102400]` (about 800 KB) and `bishopBlockers[5248]` (about 41 KB).

The magic numbers themselves (`RMagicNums`, `BMagicNums`) were found offline with `findMagics.cpp`. It tries random 64-bit numbers with few bits set until one maps every blocker arrangement on a square to a slot without two different attack sets colliding. This is Tord Romstad's method from the Chess Programming Wiki page [Looking for Magics](https://www.chessprogramming.org/Looking_for_Magics). See also [Magic Bitboards](https://www.chessprogramming.org/Magic_Bitboards).

`MagicTest` checks every lookup against the slow functions.

### Move validation and generation

Every move from the player goes through `ChessBoard::movePiece()`, which first calls `isMoveAllowed()`:

1. Reject moves that stay on the same square, pick up an empty square or the wrong colour, or land on your own piece.
2. **Pattern check (cheap):** is the target in the piece's attack set? Knights and kings use `knightAttacks[64]` / `kingAttacks[64]`, sliders use the magic lookups, and pawns are checked in `pawnMoveCheck()` (pushes, double push from the start row, captures, en passant). A two-square king move is passed on to castling.
3. **King safety (only for moves that passed step 2):** `leavesKingSafe()` makes the move on a copy of the occupancy bitboards (also removing the pawn taken en passant) and asks `isSquareAttacked()` whether the king's square is attacked. `isSquareAttacked()` looks outwards from the king's square: knight and king tables, rook/bishop magic lookups against enemy rooks/queens and bishops/queens, and the two pawn squares.

`generateMoves(col, row)` builds a piece's moves directly from its attack bitboard (minus its own pieces), adds castling and pawn moves, and keeps those that pass `leavesKingSafe()`. It drives the legal-move dots, the engine's move list, and `hasAnyLegalMove()`, which stops at the first legal move it finds.

### Making a move

When the move is allowed, `movePiece()`:

1. Clears the en passant square, then sets a new one if this is a two-square pawn move.
2. Hands back any captured piece (through `capturedOut`) and removes it from the bitboards.
3. Updates the castling flags: `updateRookFlags()` for the from and to squares, and the king flag if the king moved.
4. Moves the piece in the array and the bitboards. For en passant it also removes the pawn beside the target; for castling it also moves the rook to the square the king passed over.
5. Passes the turn.
6. If a pawn reached the last rank, sets `promotionPending`. The board then refuses to let pieces be picked up until `promote(choice)` is called.
7. Calls `updateGameState()`: no legal moves and in check is checkmate, no legal moves and not in check is stalemate, otherwise check or normal. Only two kings left also counts as stalemate.
8. Increases `moveCount`.

### The engine (`ChessEngine.h`)

**Evaluation** (`basicMaterialEval()`) is from White's point of view: positive is good for White.

- **Material:** king 200, queen 9, rook 5, bishop 3, knight 3, pawn 1.
- **Piece-square tables** for pawns, knights, bishops, rooks and the king, in three versions: early game, middlegame and endgame. They are blended by two ramps. Moves 6 to 13 shift the weight from the early-game tables to the middlegame tables. As non-pawn material comes off the board (phase 22 down to 6, out of 24), the weight shifts to the endgame tables. PST values are in centipawns and scaled by 0.01. The queen has no table.

**Search:**

- `findBestMove()` runs **iterative deepening**: depth 1, 2, … up to the difficulty's maximum, until the time limit passes. The root moves are shuffled first (so equal moves vary from game to game), ordered, and after each depth the best move so far is searched first in the next one. The result is the best move of the deepest depth that **finished**.
- `minimax()` is **alpha-beta** with White maximizing. Moves are ordered captures first by **MVV-LVA** (most valuable victim, least valuable attacker), then promotions. A move that gives check is searched one ply deeper (in the first `MAX_EXTEND_PLY` = 8 plies). Checkmate scores ±`CHECK_MATE` (100000) adjusted by distance; stalemate scores 0.
- At depth 0, `quiescence()` keeps searching **captures and queen promotions only** (up to 8 plies), with a stand-pat score from the evaluation, so the search doesn't stop in the middle of an exchange.
- Each ply has its own pre-reserved move list (`moveBuffers[MAX_PLY]`), so the search doesn't allocate memory.
- `stopRequested()` checks the deadline and the shared `stopFlag` regularly, so a search can be stopped almost immediately.
- `perft(depth, position)` counts all legal move sequences to a depth, for testing move generation.

### Opening book (`OpeningBook.h`)

`blackOpeningMoveBook` holds 16 lines in coordinate notation (`"e2e4 c7c5 g1f3 …"`), four each from the Sicilian Najdorf, Scandinavian, Dutch and King's Indian. At startup `gatherOpeningPositions()` plays every line from the starting position and stores each position where Black is to move together with the book's reply. During the first 12 half-moves, `lookup()` compares the current position (pieces and side to move) with the stored ones and picks one of the matching replies at random. Once nothing matches, the engine searches instead.

### Engine thread

After every player move (or promotion), `startEngineSearch()` runs if it is Black's turn:

1. If a book move is found, it is wrapped in an already-finished `std::future`.
2. Otherwise it copies the board and the difficulty settings and starts `std::async` with a fresh `Engine`. The worker thread never touches `GameState`. When it finishes, it calls `glfwPostEmptyEvent()` to wake the render loop.
3. `GameState` keeps the `std::future<EngineResult>` and a `shared_ptr<atomic<bool>>` stop flag shared with the thread.

Every frame, `pollEngine()` checks whether the future is ready (waiting for the player's slide animation to finish first), plays the move with a slide, promotes if needed, and updates the evaluation bar. In Debug builds it prints the search statistics (depth reached, time, nodes per second, buffer use) to the console.

`stopEngine()` sets the stop flag and waits for the thread. It runs on **Play Again**, when the window closes, and when the difficulty changes during a search (the search is then restarted).

Because `GameState` holds a `std::future`, it is **move-only**, and `resetGame()` replaces it with `gs = GameState{}`. Every member, including `Engine`, must therefore stay move-assignable; lookup tables in `Engine` are `static constexpr` for this reason.

### Evaluation bar

After every move, `updateEvaluation()` runs `quiescence()` on the current position, so captures that are about to happen are already counted. `updateEvalBar()` maps the score to a fill level with `0.5 + 0.5 · tanh(eval / 5)`: equal is half-full, and a large advantage gets close to full without ever passing it. The displayed level eases towards that target (`evalBarSpeed`), and a thin red line marks the middle.

### Game state in `main.cpp`

```cpp
struct GameState {
    ChessBoard  board;
    DragState   drag;                        // active, wasSelected, origin square, lifted piece, cursor (world)
    SlideAnim   slide;                       // piece in flight, captured piece, castling rook
    Difficulty  difficulty;                  // EASY, MEDIUM (default), HARD, DEATH_INCARNATE
    GLint       selectedCol, selectedRow;    // red highlight / click-to-move origin
    GLint       hoverCol, hoverRow;          // drop-target highlight while dragging
    GLint       lastMoveCol, lastMoveRow;    // yellow highlight on the last move's target
    ButtonState resetBtn;                    // hover / pressed / animation times
    ButtonState promoBtns[4];                // one per promotion choice
    ButtonState diffBtns[4];                 // one per difficulty level
    GLint       promoHover;
    std::vector<ChessBoard::Piece> capturedByWhite, capturedByBlack;

    Engine      evaluator;                   // used for the evaluation bar
    GLdouble    evaluation;                  // current score (White positive)
    GLfloat     evalBarFrac;                 // what the bar currently shows
    double      evalBarLastTime;
    std::future<EngineResult>           engineFuture;
    std::shared_ptr<std::atomic<bool>>  engineStop;
    bool        engineThinking;
};
```

One `GameState` lives in `main()`. A `RenderContext` (game state, shaders, VAO and texture IDs) is registered with `glfwSetWindowUserPointer`, so the GLFW callbacks can reach everything without global variables. **Play Again** assigns a fresh `GameState` in place (keeping the button's animation state and the chosen difficulty), so that pointer stays valid.

### Input flow

1. **Difficulty menu:** pressing a face marks it pressed; releasing over the same face selects that level.
2. **While a promotion is pending**, clicks only go to the promotion panel: pressing a slot marks it pressed, and releasing over the same slot calls `board.promote()` and starts the engine.
3. A press on the **Play Again** button is captured by the button; releasing over it resets the game.
4. **While the engine is thinking**, board clicks are ignored.
5. **Press** on a piece of the side to move: the piece is *lifted*. The board array is not changed; the piece is only hidden on its square. If another piece was already selected and the press is on an empty or enemy square, that is a click-to-move instead (animated).
6. **Cursor moves:** `cursor_pos_callback` updates the lifted piece's position, the hovered square and the button hover states.
7. **Release** on another square: `makeMove()` calls `movePiece()`. If it is refused nothing changed, so the piece reappears on its original square. If it succeeds, the evaluation is updated and the engine starts.

Any mouse press also snaps a sliding piece straight to its square.

### Button animation

`promoScale(button, pulseAmount)` returns the draw scale for the Play Again button (`resetPulseAmount`, ±2%), the promotion pieces (`promoPulseAmount`, ±8%) and the difficulty faces (`diffPulseAmount`, ±3%):

- held down over the button: `resetBtnPressScale` (92%),
- hovered: `1 + pulseAmount × sin((time − hoverStart) × promoPulseSpeed)`,
- just released: eases from 92% back to the resting size over `resetBtnReleaseTime` (0.12 s).

### Render order (each frame)

1. Board squares with selection, drop-target and last-move tints, the two captured-piece trays, and the evaluation bar (`boardShader`)
2. Captured pieces in the trays (`pieceShader`, as is everything below)
3. Legal-move dots
4. All pieces except the lifted or sliding one, then the sliding piece (and castling rook), then the lifted piece at the cursor
5. Play Again button and status message
6. Promotion panel and its four choices, if a promotion is pending
7. Difficulty menu: panel and slots (`boardShader`), then the faces (`pieceShader`)

---

## Known issues

Bugs in the current code, roughly in order of importance.

- [ ] **Any check can show as checkmate on the evaluation bar.** `quiescence()` in `ChessEngine.h` returns the mate score as soon as the side to move is in check, without checking whether it has a legal move. The bar calls `quiescence()` directly, so a harmless check sends it to the end. The same happens inside the search when a capture sequence ends in check. In check, `quiescence()` should search all legal moves (not just captures) and only score mate when there are none.
- [ ] **Mate scores are lopsided.** In `minimax()`, White being mated scores `-(CHECK_MATE - ply)`, but Black being mated scores `CHECK_MATE + depth`. Use `ply` for both so the engine prefers the shortest mate in either direction.
- [ ] **`findMagics.cpp` doesn't compile.** Lines 121 and 125 call `index_to_uint64_t()` and `random_uint64_t_fewbits()`, but the functions are named `index_to_uint64()` and `random_uint64_fewbits()`.
- [ ] **The Play Again pulse starts at a random point.** `resetBtn.hoverStart` is never set, so the `sin()` pulse starts wherever it happens to be. Set it in `cursor_pos_callback` when the hover begins, the same way the promotion and difficulty buttons do.
- [ ] **Dots on capture squares are mostly hidden.** The dots are drawn before the pieces, so a dot on a capturable enemy piece is covered by that piece. Draw a ring or a tint for capture squares instead, or draw the dots after the pieces.

Smaller notes:

- `Perft` only runs one position (Kiwipete) and prints the counts without comparing them with the expected values.
- `mobilityEval()` and `factors[12]`/`factors[13]` exist in `Engine` but are never used, so mobility isn't part of the evaluation yet.
- `updateRookFlags()`, `FENdecoder()` and `wipeBitBoards()` are declared `const void`; `const` does nothing on a `void` return type, so they should be plain `void`.
- `generateMoves()` runs every frame while a piece is selected (`drawPossibleMoves()`); it could be computed once when the piece is picked up and stored in `GameState`.
- The images in `src/BloodyGuy/` aren't used by the code.

---

## Still to do

What is left to make the game complete, in a suggested order. Rule work goes into `ChessBoard.h`, engine work into `ChessEngine.h`, and drawing and input into `main.cpp`.

#### 1. Draw rules

- [ ] Add a `DRAW` state (or a draw reason) to `states`, and a *Draw* status image, so these are not all reported as *Stalemate*.
- [ ] **Insufficient material:** extend `justTwoKings()` to K+B vs K, K+N vs K, and K+B vs K+B with both bishops on the same colour square.
- [ ] **Fifty-move rule:** add a half-move clock that is reset by every pawn move and capture and increased by every other move; the game is drawn at 100.
- [ ] **Threefold repetition:** after each move, store a key for the position (the bitboards, side to move, castling flags and en passant square, or a Zobrist hash) and count how often it has occurred. Three times is a draw. The engine should score repetitions as 0 too.

#### 2. Engine fixes

- [ ] Fix the check-as-mate bug in `quiescence()` and the mate-score mismatch in `minimax()` (see [Known issues](#known-issues)).
- [ ] Add mobility to the evaluation (the unused `mobilityEval()` hook), and a queen piece-square table.

#### 3. End of game

- [ ] Ignore board clicks once `gameOver` is set, until **Play Again**.
- [ ] Optional: tint the king's square red while it is in check, so check is visible on the board as well as in the status message.

#### 4. Small fixes

- [ ] Fix the remaining bugs under [Known issues](#known-issues).

---

## Nice to have

Not needed for a complete game, but useful:

- **Play as Black / flip the board:** a `bool flipped` in `GameState`, mapping `displayCol = flipped ? 7 - col : col` (and the same for rows) in `drawBoard`, `drawPieces`, `drawPossibleMoves` and `worldToSquare`. The engine colour (`ENGINE_COLOR`) and the opening book would need a White side too.
- **Stronger engine:** a transposition table with Zobrist hashing, killer-move and history ordering, and searching on the player's time.
- **Last move:** highlight the origin square as well as the target.
- **Move list** in standard algebraic notation (e4, Nf3, O-O, exd5, e8=Q+).
- **Undo / redo:** store each move with what it captured and the previous castling, en passant and clock state.
- **Full FEN support:** make `FENdecoder` read standard FEN (rank 8 first) by writing rank `r` into row `7 - r`, parse the other fields (side to move, castling, en passant, clocks), add `toFEN()`, and bounds-check malformed strings so they cannot write past square 63.
- **Perft suite:** run all the test positions in `perftMain.cpp` and compare each depth with the published totals automatically.
- A faded "ghost" piece on the origin square while dragging, cancelling a drag when the window loses focus, sound effects and chess clocks.

---

## Housekeeping

- [ ] Stop tracking the two old Visual Studio output files under `x64/` (the folder is now in `.gitignore`), and add `build-linux/` to `.gitignore`.
- [ ] Change `bShader.vert`, `bShader.frag` and `pShader.vert` from `#version 460 core` to `#version 440 core` to match the OpenGL 4.4 context (`pShader.frag` already uses 440). Drivers that stop at OpenGL 4.5, common on Linux virtual machines and older GPUs, reject 4.60 shaders.
- [ ] Crop the images in `Icons/`. Each is a 1920 × 1080 PNG of about 16 MB, mostly transparent, which slows start-up and uses GPU memory. After cropping, the quad sizes in `main.cpp` need to match the new aspect ratios, and the promotion panel's `promoPanelPx*` constants become simply `0,0` to the image size.
- [ ] Merge the Windows and Linux `CMakeLists.txt` into one file with `if(WIN32) … else() … endif()`, so the `Linux` branch is no longer needed.
- [ ] Load assets relative to the executable's folder instead of the working directory, so the game can be launched from anywhere.
- [ ] Sort out the `startFEN` / `revStart` names once `FENdecoder` reads standard FEN.
- [ ] Add `findMagics.cpp` to CMake as its own target (or move it to a `tools/` folder), once it compiles.
