#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "stb_image.h"

#include <iostream>
#include <future>
#include <atomic>
#include <memory>
#include <chrono>

#include "ChessBoard.h"
#include "ChessEngine.h"
#include "OpeningBook.h"
#include "magicBitBoards.h"
#include "shader.h"

// ****************************
static OpeningBook openingBook;
static MagicBitBoards magic;
// ****************************

const GLuint SCR_WIDTH = 1920;
const GLuint SCR_HEIGHT = 1080;

const std::string startFEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
const std::string revStart = "RNBQKBNR/PPPPPPPP/8/8/8/8/pppppppp/rnbqkbnr";

const GLint BOARD_SIZE = 8;

// Board layout constants, shared between rendering and mouse picking so
// they can never drift out of sync with one another.
const GLfloat squareDimensions = 0.18f;
const glm::vec2 squareSize(0.18f, 0.18f);
const GLfloat boardExtent = BOARD_SIZE * squareDimensions;
const GLfloat boardStart = -boardExtent / 2.0f;

// Chess Engine constants
const colors ENGINE_COLOR = colors::BLACK;

enum class Difficulty { EASY, MEDIUM, HARD, DEATH_INCARNATE, COUNT };

struct DifficultySettings {
	GLint  maxDepth;
	double seconds;
	const char* name;
};

// Indexed by Difficulty
const DifficultySettings difficultySettings[(int)Difficulty::COUNT] = {
		{ 1, 0.0006, "Easy" },
		{ 2, 0.0055, "Medium" },
		{ 5, 0.5, "Hard" },
		{ 7, 6.0, "Death Incarnate" },
};

inline const DifficultySettings& settingsFor(Difficulty d) { return difficultySettings[(int)d]; }

// Layout constants for captured piece windows
const GLfloat trayGap = 0.02f;   // space between board and tray
const GLfloat trayPad = 0.02f;   // inner margin
const GLfloat trayIcon = 0.07f;   // size of one captured piece
const GLint   trayCols = 16;       // pieces per row
const GLint   trayRowsPerSide = 2;
const GLfloat trayWidth = boardExtent;
const GLfloat trayHeight = 3.5f * trayPad;  

const GLfloat trayLeft = boardStart;
const GLfloat trayBottom = boardStart - trayHeight - trayGap;
const GLfloat trayBottomHigh = boardStart + boardExtent + trayGap;
// Promotion window constants
const GLfloat promotionTrayLeft = trayBottomHigh + 0.02f;
const GLfloat promotionTrayBHigh = trayBottomHigh - 0.49f;
const GLfloat promotionTrayBLow = trayBottomHigh - 1.38f;
const GLfloat promotionTraySize = trayIcon * 3.0f + trayGap;
const GLfloat promotionPanelPad = 0.015f;   // panel margin around the 2 x 2 piece slots

// Button Constants
const GLfloat   resetBtnGap = 0.01f;
const glm::vec2 resetBtnSize(0.26f, 0.14625f);
const glm::vec2 resetBtnCenter(boardStart + boardExtent + resetBtnGap * 0.5f + 0.155f, trayBottomHigh - 0.005f);
const GLfloat   resetBtnPressScale = 0.92f;   // size while held down
const GLfloat   resetBtnHoverScale = 1.03f;   // size while hovered
const double    resetBtnReleaseTime = 0.12;   // seconds to grow back after release
const double    slideDuration = 0.3;          // seconds for a click-to-move / engine move to slide
const GLfloat resetPulseAmount = 0.02f;   // ±2% size

// Evaluation bar Constants
const GLfloat   evalBarWidth = 0.05f;
const GLfloat   evalBarGap = 0.03f;    // space between bar and board
const GLfloat   evalBarBorder = 0.006f;
const GLfloat   evalBarHeight = boardExtent;
const glm::vec2 evalBarCenter(boardStart - evalBarGap - evalBarWidth * 0.5f, boardStart + boardExtent * 0.5f);
const GLfloat   evalBarScale = 5.0f;     // in pawns; bigger = bar moves less per point of advantage
const GLfloat   evalBarSpeed = 2.5f;     // per second; higher = faster. 6 -> ~95% of the way in 0.5 s

// Difficulty menu constants
const GLint     diffCount = (GLint)Difficulty::COUNT;
const glm::vec2 diffFaceSize(0.1026f, 0.135f);                    // 92 x 125 px images: keep the aspect ratio
const GLfloat   diffSlotPad = 0.02f;                        // margin around each face inside its slot
const glm::vec2 diffSlotSize = diffFaceSize + 2.0f * diffSlotPad;
const GLfloat   diffSlotGap = 0.01f;                        // space between slots
const GLfloat   diffPanelPad = 0.01f;                        // panel margin around the column of slots
const GLfloat   diffPanelBorder = 0.0005f;                       // same outline width as the capture trays
const GLfloat   diffPulseAmount = 0.03f;                        // ±5% size while hovered

const glm::vec2 diffPanelSize(diffSlotSize.x + 2.0f * diffPanelPad,
	diffCount* diffSlotSize.y + (diffCount - 1) * diffSlotGap + 2.0f * diffPanelPad);
const glm::vec2 diffPanelCenter(evalBarCenter.x - evalBarWidth * 0.5f - 0.04f - diffPanelSize.x * 0.5f,
	boardStart + boardExtent * 0.5f);

// White/Black to move constants
const glm::vec2 whosPlayingSize(0.28f, 0.498f);
const glm::vec2 whosPlayingCenter(boardStart + boardExtent + resetBtnGap * 0.5f + 0.155f, trayBottomHigh - 0.255f);

// Promotion panel dimensions
const glm::vec2 promoPanelImgSize(1920.0f, 1080.0f);
const glm::vec2 promoPanelPxMin(398.0f, 20.0f);
const glm::vec2 promoPanelPxMax(1507.0f, 1052.0f);

// Promotion choices, in reading order across the 2 x 2 tray
const pieces promotionChoices[4] = { pieces::QUEEN, pieces::ROOK, pieces::BISHOP, pieces::KNIGHT };
const GLfloat promoPulseAmount = 0.08f;   // ±8% size
const double  promoPulseSpeed = 6.0;     // radians/sec, about one pulse per second

// ---------------------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------------------

struct DragState {
	bool active = false;        // a piece is currently lifted
	bool wasSelected = false;   // square was already selected at press (click again = deselect)
	GLint fromCol = -1;
	GLint fromRow = -1;
	ChessBoard::Piece piece;        // copy of the lifted piece, drawn at the cursor
	glm::vec2 cursor{ 0.0f };   // cursor position in world space
};

struct ButtonState {
	bool hover = false;
	bool pressed = false;        // left button went down on it and is still held
	double releaseTime = -1.0;   // glfwGetTime() at release; drives the grow-back animation
	double hoverStart = -1.0;    // NEW: glfwGetTime() when hover began; drives the pulse
};

struct SlideAnim {
	bool active = false;
	double startTime = 0.0;
	ChessBoard::Piece piece;                 // the moving piece as it was BEFORE the move (a pawn stays a pawn until it lands)
	GLint fromCol = -1, fromRow = -1;
	GLint toCol = -1, toRow = -1;

	ChessBoard::Piece captured;              // drawn on its square until the mover arrives
	GLint capCol = -1, capRow = -1;     // differs from to* for en passant

	bool castling = false;              // the rook slides alongside the king
	GLint rookFromCol = -1, rookToCol = -1;
};

struct EngineResult {
	Engine::SearchMove  move;
	Engine::SearchStats stats;
};

struct GameState {
	ChessBoard board;
	DragState drag;
	SlideAnim slide;
	Difficulty difficulty = Difficulty::MEDIUM;
	GLint selectedCol = -1, selectedRow = -1;
	GLint hoverCol = -1, hoverRow = -1;
	GLint lastMoveCol = -1, lastMoveRow = -1;   // square the most recently moved piece landed on
	ButtonState resetBtn;
	ButtonState promoBtns[4];
	ButtonState diffBtns[diffCount];
	GLint promoHover = -1;

	std::vector<ChessBoard::Piece> capturedByWhite;   // black pieces White has taken
	std::vector<ChessBoard::Piece> capturedByBlack;   // white pieces Black has taken

	Engine evaluator;
	GLdouble evaluation = 0;
	GLfloat evalBarFrac = 0.5f;          // what the bar currently shows (halfway by default)
	double  evalBarLastTime = -1.0;      // glfwGetTime() of the previous update
	std::future<EngineResult>  engineFuture;
	std::shared_ptr<std::atomic<bool>>  engineStop;     // shared with the worker thread
	bool engineThinking = false;
};

struct RenderContext {
	GameState* game = nullptr;
	const GLuint* difficultyTex = nullptr;   // Easy, Medium, Hard, Death Incarnate
	const Shader* boardShader = nullptr;
	const Shader* pieceShader = nullptr;
	GLuint        VAO = 0;
	const GLuint* pieceTex = nullptr;   // textureArr
	const GLuint* statusTex = nullptr;   // whiteOrBlackArr
	GLuint        resetTex = 0;
	GLuint        moveDots = 0;
	GLuint		  promotionTray = 0;
};

// ---------------------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------------------
// Function declarations
GLvoid	  renderFrame(GLFWwindow* window, RenderContext& ctx);

GLvoid	  window_refresh_callback(GLFWwindow* window);
GLuint	  loadTexture(const char* path);
GLvoid	  framebuffer_size_callback(GLFWwindow* window, int width, int height);
GLvoid	  mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
GLvoid	  cursor_pos_callback(GLFWwindow* window, double x, double y);

GLvoid	  startEngineSearch(GameState& gs);
GLvoid	  pollEngine(GameState& gs);
GLvoid	  stopEngine(GameState& gs);

glm::mat4 makeProjection(GLFWwindow* window);
glm::vec2 cursorToWorld(GLFWwindow* window, double mouseX, double mouseY);
glm::vec2 promotionSlotCenter(int i, const GLfloat& tBottom);
bool	  worldToSquare(glm::vec2 world, GLint& outCol, GLint& outRow);
glm::vec2 squareCenter(GLint col, GLint row);
glm::vec2 difficultySlotCenter(GLint i);
GLint     difficultySlotAt(glm::vec2 world);

bool	  makeMove(GameState& gs, GLint fromCol, GLint fromRow, GLint toCol, GLint toRow, bool animate);
GLdouble  slideProgress(const SlideAnim& s);
bool      updateSlide(GameState& gs);

bool	  updateEvalBar(GameState& gs);
GLvoid	  drawEvalBar(const Shader& shader, const GameState& gs);
GLvoid	  drawBoard(const Shader& shader, const GameState& gs);
GLvoid	  drawPieces(const Shader& shader, const GameState& gs, const GLuint textures[]);
GLvoid	  drawPieceAt(const Shader& shader, const ChessBoard::Piece& p, glm::vec2 center, GLfloat size, const GLuint textures[]);
GLvoid	  drawRect(const Shader& shader, glm::vec2 center, glm::vec2 size, glm::vec3 color);
GLvoid	  drawCaptureTray(const Shader& shader);
GLvoid	  drawCapturedPieces(const Shader& shader, const GameState& gs, const GLuint textures[]);
GLvoid	  drawResetButton(const Shader& shader, const ButtonState& b, const GLuint& tex);
GLvoid	  drawText(const Shader& shader, const GLuint tex[], GameState& gs);
GLvoid	  drawPromotionTray(const Shader& shader, const GameState& gs, const GLuint textures[], const GLfloat& tBottom, const GLuint promPanel);
GLvoid	  drawPossibleMoves(const Shader& shader, GameState& gs, const GLuint dots);
GLvoid	  printSearchStats(const Engine::SearchStats& s);
GLvoid	  drawDifficultyMenu(const Shader& boardShader, const Shader& pieceShader, const GameState& gs, const GLuint tex[]);

GLvoid	  updateEvaluation(GameState& gs);
GLuint	  textureFor(const ChessBoard::Piece& p, const GLuint textures[]);
GLvoid	  resetGame(GameState& gs);
GLvoid	  recordCapture(GameState& gs, const ChessBoard::Piece& p);
bool	  insideRect(glm::vec2 p, glm::vec2 center, glm::vec2 size);
GLfloat   buttonScale(const ButtonState& b);
bool	  buttonAnimating(const ButtonState& b);
GLint	  promotionSlotAt(glm::vec2 world, const GLfloat& tBottom);
GLfloat   promoScale(const ButtonState& b, const GLfloat scale);
GLfloat   promotionTrayBottom(const ChessBoard& b);
// ----------------------------------------------------------------------------------------------------------------------

int main() {


	// Initialize GLFW
	glfwInit();

	// Tells GLFW what version of OpenGL I am using
	// Using OpenGL 4.4 for this project
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
	// Tells GLFW that I am using the core profile
	// core profile has only modern functions within OpenGL
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);



	// Create GLFW window object of 800x800 pixels named "OpenGL Window", 
	// fullscreen = null, shareResources = null (no other window to share resources)
	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "CHESS!!", nullptr, nullptr);

	// Check if window object created successfully
	// if not, terminate GLFW, and return -1
	if (!window) {
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	// Introduce the window object into the current context
	// (make the window interactable)
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	GameState game;
<<<<<<< Updated upstream
	game.board.FENdecoder(revStart);   // row 0 is drawn at the bottom, so white goes first in the string
	glfwSetWindowUserPointer(window, &game);   // lets callbacks reach the game without globals
=======
	RenderContext ctx;
	ctx.game = &game;

	magic.createTheMagic();
	magic.findTheMagic();

	game.board.FENdecoder(startFEN);
	openingBook.gatherOpeningPositions(game.board);

	glfwSetWindowUserPointer(window, &ctx);

	glfwSetWindowRefreshCallback(window, window_refresh_callback);
>>>>>>> Stashed changes
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetCursorPosCallback(window, cursor_pos_callback);


	// Load glad so it configures OpenGL
	if (!gladLoadGL()) {
		std::cout << "Failed to initialize GLAD" << std::endl;
		return -1;
	}
	// Shader Objects
	Shader boardShader("boardShaders/bShader.vert", "boardShaders/bShader.frag");
	Shader pieceShader("pieceShaders/pShader.vert", "pieceShaders/pShader.frag");

	// Flip piece on load since piece shader renders upside-down
	stbi_set_flip_vertically_on_load(true);

	// Create black pieces texture objects 
	const GLuint bRookTex = loadTexture("ChessPieces/b-rook.png");
	const GLuint bPawnTex = loadTexture("ChessPieces/b-pawn.png");
	const GLuint bKnightTex = loadTexture("ChessPieces/b-knight.png");
	const GLuint bKingTex = loadTexture("ChessPieces/b-king.png");
	const GLuint bQueenTex = loadTexture("ChessPieces/b-queen.png");
	const GLuint bBishopTex = loadTexture("ChessPieces/b-bishop.png");

	// Create white pieces texture objects 
	const GLuint wRookTex = loadTexture("ChessPieces/w-rook.png");
	const GLuint wPawnTex = loadTexture("ChessPieces/w-pawn.png");
	const GLuint wKnightTex = loadTexture("ChessPieces/w-knight.png");
	const GLuint wKingTex = loadTexture("ChessPieces/w-king.png");
	const GLuint wQueenTex = loadTexture("ChessPieces/w-queen.png");
	const GLuint wBishopTex = loadTexture("ChessPieces/w-bishop.png");

	// Button Picture
	const GLuint resetTex = loadTexture("Icons/PlayAgainButton.png");

	// White to play & Black to play pictures
	const GLuint whitePlay = loadTexture("Icons/WhiteToPlay.png");
	const GLuint blackPlay = loadTexture("Icons/BlackToPlay.png");
	const GLuint whiteChecked = loadTexture("Icons/WhiteInCheck.png");
	const GLuint blackChecked = loadTexture("Icons/BlackInCheck.png");
	const GLuint whiteWins = loadTexture("Icons/WhiteCheckmate.png");
	const GLuint blackWins = loadTexture("Icons/BlackCheckmate.png");
	const GLuint staleMate = loadTexture("Icons/Stalemate.png");

	// Dots
	const GLuint moveDots = loadTexture("Icons/MoveDots.png");

	const GLuint promoPanel = loadTexture("Icons/PromotionPanel.png");

	const GLuint easy = loadTexture("DifficultyLevels/Easy.png");
	const GLuint medium = loadTexture("DifficultyLevels/Medium.png");
	const GLuint hard = loadTexture("DifficultyLevels/Hard.png");
	const GLuint deathIncarnate = loadTexture("DifficultyLevels/Death-Incarnate.png");

	// Create array of piece texture objects
	const GLuint textureArr[] = {
		bRookTex, bPawnTex, bKnightTex, bKingTex, bQueenTex, bBishopTex,
		wRookTex, wPawnTex, wKnightTex, wKingTex, wQueenTex, wBishopTex
	};
	// Create array for text display objects
	const GLuint whiteOrBlackArr[] = { 
		whitePlay, blackPlay, whiteChecked, 
		blackChecked, blackWins, whiteWins,
		staleMate
	};

	const GLuint difficultyArr[] = { easy, medium, hard, deathIncarnate };   // same order as difficultySettings

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


	// Vertices data for the triangles (4 positions)
	GLfloat vertices[] = {
	/*   positions			    Texture Coords */
		 0.5f,  0.5f, 0.0f,		1.0f, 1.0f, // top right,	 top right
		 0.5f, -0.5f, 0.0f,		1.0f, 0.0f, // bottom right, bottom right
		-0.5f, -0.5f, 0.0f,		0.0f, 0.0f, // bottom left,  bottom left
		-0.5f,  0.5f, 0.0f,		0.0f, 1.0f, // top left,	 top left


	};

	// Array of traingle corner indices (4 values -> 4 corners)
	// Each index maps to a position coordinate in vertices array
	// Together, both triangles form a GL_SQUARES primitive
	GLuint indices[] = {
		0, 1, 3, // top right, bottom right, top left
		1, 2, 3  // bottom right, bottom left, top left
	};


	//Specify the viewport of openGL from x = 0, y = 0, to x = 1920, y = 1080
	glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);


	// Define and generate Vertex Buffer Obj. (stores positions & texture coords),
	// Vertex Attribute Obj. (defines how VBO is read: 0 -> position, 1 -> Texture Coords),
	// & Element Buffer (stores indices arrays for how to draw VBO)
	GLuint VBO, VAO, EBO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);
	// bind the Vertex Attribute Object first, then bind and set vertex buffer(s), and then configure vertex attributes(s).
	glBindVertexArray(VAO);

	// Bind VBO as active buffer in OpenGL
	glBindBuffer(GL_ARRAY_BUFFER, VBO);


	// Put vertices data into VBO data buffer
	// Static usage pattern indicates the buffer will be written once, but read many times
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	// Position attribute
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	// Give VAO the Texture Coordinates Attribute @ 
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	// Bind Element Buffer Obj. with indices data
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	// Add all current rendering context (shaders, texture objects, Vertex Attribute Object) for frame rendering
	ctx.boardShader = &boardShader;
	ctx.pieceShader = &pieceShader;
	ctx.pieceTex = textureArr;
	ctx.statusTex = whiteOrBlackArr;
	ctx.resetTex = resetTex;
	ctx.moveDots = moveDots;
	ctx.VAO = VAO;
	ctx.promotionTray = promoPanel;
	ctx.difficultyTex = difficultyArr;
	// Don't unbind VAOs (nor VBOs) when it's not directly necessary.
	// glBindVertexArray(0);

	/* RENDERING LOOP*/
	// Keeps window open until user clicks exit, 
	// or some other function tells window to close
		while (!glfwWindowShouldClose(window)) {
			pollEngine(game);
			renderFrame(window, ctx);

			bool animating = buttonAnimating(game.resetBtn);
			if (game.board.promotionPending) { for (const auto& b : game.promoBtns) animating |= buttonAnimating(b); }
			for (const auto& b : game.diffBtns) animating |= buttonAnimating(b);
			animating |= updateSlide(game);
			animating |= updateEvalBar(game);
			if (animating) glfwPollEvents();
			else glfwWaitEventsTimeout(0.1f);

		}
	// Stop chess engine
	stopEngine(game);
	// Destroy the GLFW window object
	glfwDestroyWindow(window);
	// Terminate GLFW
	glfwTerminate();

	return 0;
}
// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------
GLvoid renderFrame(GLFWwindow* window, RenderContext& ctx) {
	glm::mat4 projection = makeProjection(window);
	glClearColor(0.12f, 0.12f, 0.12f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	glBindVertexArray(ctx.VAO);
	ctx.boardShader->use();
	ctx.boardShader->setMat4("projection", projection);
	drawBoard(*ctx.boardShader, *ctx.game);
	drawCaptureTray(*ctx.boardShader);
	drawEvalBar(*ctx.boardShader, *ctx.game);

	ctx.pieceShader->use();
	ctx.pieceShader->setMat4("projection", projection);
	drawCapturedPieces(*ctx.pieceShader, *ctx.game, ctx.pieceTex);
	drawPossibleMoves(*ctx.pieceShader, *ctx.game, ctx.moveDots);
	drawPieces(*ctx.pieceShader, *ctx.game, ctx.pieceTex);
	drawResetButton(*ctx.pieceShader, ctx.game->resetBtn, ctx.resetTex);
	drawText(*ctx.pieceShader, ctx.statusTex, *ctx.game);
	drawPromotionTray(*ctx.pieceShader, *ctx.game, ctx.pieceTex, promotionTrayBottom(ctx.game->board), ctx.promotionTray);
	drawDifficultyMenu(*ctx.boardShader, *ctx.pieceShader, *ctx.game, ctx.difficultyTex);

	glfwSwapBuffers(window);
}
// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------
// GLFW cursor position callback: updates the global hover square based on the mouse position
glm::mat4 makeProjection(GLFWwindow* window) {
	int fbWidth, fbHeight;
	glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
	if (fbWidth == 0 || fbHeight == 0) return glm::mat4(1.0f);   // minimized
	GLfloat aspect = (GLfloat)fbWidth / (GLfloat)fbHeight;
	return (aspect >= 1.0f) ? glm::ortho(-aspect, aspect, -1.0f, 1.0f) : glm::ortho(-1.0f, 1.0f, -1.0f / aspect, 1.0f / aspect);
}
// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------
// Converts mouse cursor position in screen space to world space coordinates
glm::vec2 cursorToWorld(GLFWwindow* window, double mouseX, double mouseY) {
	int winWidth, winHeight;
	glfwGetWindowSize(window, &winWidth, &winHeight);
	if (winWidth == 0 || winHeight == 0) return glm::vec2(0.0f);
	GLfloat ndcX = (2.0f * (GLfloat)mouseX) / (GLfloat)winWidth - 1.0f;
	GLfloat ndcY = 1.0f - (2.0f * (GLfloat)mouseY) / (GLfloat)winHeight;
	glm::vec4 world = glm::inverse(makeProjection(window)) * glm::vec4(ndcX, ndcY, 0.0f, 1.0f);
	return glm::vec2(world.x, world.y);
}
// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------
// Converts world space coordinates to a square on the chessboard, returning false if outside the board
bool worldToSquare(glm::vec2 world, GLint& outCol, GLint& outRow) {
	GLint col = (GLint)glm::floor((world.x - boardStart) / squareDimensions);
	GLint row = (GLint)glm::floor((world.y - boardStart) / squareDimensions);
	if (col < 0 || col >= BOARD_SIZE || row < 0 || row >= BOARD_SIZE) return GL_FALSE;
	outCol = col;
	outRow = row;
	return GL_TRUE;
}
// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------
// Converts cursor coordinates to a square on the chessboard
bool cursorToSquare(GLFWwindow * window, double mouseX, double mouseY, glm::vec2 world, GLint & outCol, GLint & outRow) {
	return worldToSquare(cursorToWorld(window, mouseX, mouseY), outCol, outRow);
}
// GLFW framebuffer size callback: resizes the viewport when the window is resized
GLvoid framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	// make sure the viewport matches the new window dimensions; note that width and 
	// height will be significantly larger than specified on retina displays.
	glViewport(0, 0, width, height);
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
glm::vec2 squareCenter(GLint col, GLint row) {
	return glm::vec2(boardStart + (col + 0.5f) * squareDimensions,
		boardStart + (row + 0.5f) * squareDimensions);
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
// 0 -> 1 over slideDuration, eased out (fast start, gentle landing)
GLdouble slideProgress(const SlideAnim& s) {
	double t = glm::clamp((glfwGetTime() - s.startTime) / slideDuration, 0.0, 1.0);
	return 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t);   // ease-out cubic
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
// Called once per frame from the main loop. Ends the slide when it finishes; true while still sliding.
bool updateSlide(GameState& gs) {
	if (!gs.slide.active) return false;
	if (glfwGetTime() - gs.slide.startTime >= slideDuration) { gs.slide.active = false; return false; }
	return true;
}
// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------
// Loads a texture from a .png file and returns a pointer to the start of the data
GLuint loadTexture(const char* path) {
	GLuint textureID;

	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	GLint width, height, nrChannels;
	unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
	if (data) {
		GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else {
		std::cout << "ERROR::TEXTURE FAILED TO LOAD: " << path << std::endl;
	}
	stbi_image_free(data);
	return textureID;
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
GLvoid drawBoard(const Shader& shader, const GameState& gs) {
	for (GLint row = 0; row < BOARD_SIZE; row++) {
		for (GLint col = 0; col < BOARD_SIZE; col++) {
			GLfloat centerX = boardStart + (col + 0.5f) * squareDimensions;
			GLfloat centerY = boardStart + (row + 0.5f) * squareDimensions;
			glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, centerY, 0.0f));
			model = glm::scale(model, glm::vec3(squareDimensions, squareDimensions, 1.0f));
			shader.setMat4("model", model);

			glm::vec3 squareColor = ((col + row) % 2 == 0)
				? glm::vec3(0.412f, 0.263f, 0.0f)
				: glm::vec3(0.961f, 0.831f, 0.6f);

			if (col == gs.selectedCol && row == gs.selectedRow)
				squareColor = glm::mix(squareColor, glm::vec3(0.85f, 0.1f, 0.1f), 0.6f);
			else if (gs.drag.active && col == gs.hoverCol && row == gs.hoverRow)
				squareColor = glm::mix(squareColor, glm::vec3(1.0f), 0.35f);   // drop target
			else if (col == gs.lastMoveCol && row == gs.lastMoveRow)
				squareColor = glm::mix(squareColor, glm::vec3(1.0f, 0.867f, 0.267f), 0.30f);   // last moved piece

			shader.setVec3("squareColor", squareColor);
			glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
		}
	}
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
// textures[] order: b-rook, b-pawn, b-knight, b-king, b-queen, b-bishop, then the same six for white.
GLuint textureFor(const ChessBoard::Piece& p, const GLuint textures[]) {
	GLint base = (p.currColor == colors::WHITE) ? 6 : 0;
	switch (p.currPiece) {
	case pieces::ROOK:   return textures[base + 0];
	case pieces::PAWN:   return textures[base + 1];
	case pieces::KNIGHT: return textures[base + 2];
	case pieces::KING:   return textures[base + 3];
	case pieces::QUEEN:  return textures[base + 4];
	case pieces::BISHOP: return textures[base + 5];
	default:             return 0;
	}
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
// Draws a single piece at the given center position, with the given size (in world units)
GLvoid drawPieceAt(const Shader& shader, const ChessBoard::Piece& p, glm::vec2 center, GLfloat size, const GLuint textures[]) {
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center, 0.0f));
	model = glm::scale(model, glm::vec3(size, size, 1.0f));

	shader.setMat4("model", model);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, textureFor(p, textures));
	shader.setInt("pieceTexture", 0);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
// Moves the displayed bar a step toward the current evaluation. Returns true while it's still moving.
bool updateEvalBar(GameState& gs) {
	GLfloat target = 0.5f + 0.5f * glm::tanh((GLfloat)gs.evaluation / evalBarScale);

	double now = glfwGetTime();
	double dt = (gs.evalBarLastTime < 0.0) ? 0.0 : now - gs.evalBarLastTime;
	gs.evalBarLastTime = now;
	dt = glm::min(dt, 1.0 / 30.0);   // after a long idle wait, don't leap in one frame

	// Exponential approach: the same speed at 30, 60 or 144 fps
	GLfloat k = 1.0f - (GLfloat)glm::exp(-evalBarSpeed * dt);
	gs.evalBarFrac += (target - gs.evalBarFrac) * k;

	if (glm::abs(target - gs.evalBarFrac) < 0.001f) {   // close enough: snap and stop animating
		gs.evalBarFrac = target;
		return false;
	}
	return true;
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
// Bar evaluation: resolve pending captures first so the bar doesn't swing mid-exchange
GLvoid updateEvaluation(GameState& gs) {
	bool whiteToMove = (gs.board.sideToMove == colors::WHITE);
	gs.evaluation = gs.evaluator.quiescence(gs.board, -Engine::INF, Engine::INF, whiteToMove, 0, 0);
}

// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
GLvoid drawEvalBar(const Shader& shader, const GameState& gs) {
	// Map eval to how much of the bar is white: 0.5 when equal. tanh keeps it from ever
	// fully filling, so a big advantage still leaves a sliver of the other color.
	GLfloat whiteFrac = gs.evalBarFrac;

	glm::vec2 barSize(evalBarWidth, evalBarHeight);

	// Outline, then the black background over the full bar
	drawRect(shader, evalBarCenter, barSize + 2.0f * evalBarBorder, glm::vec3(0.25f));
	drawRect(shader, evalBarCenter, barSize, glm::vec3(0.15f));

	// White part, growing up from the bottom edge
	GLfloat whiteH = evalBarHeight * whiteFrac;
	GLfloat barBottom = evalBarCenter.y - evalBarHeight * 0.5f;
	drawRect(shader, glm::vec2(evalBarCenter.x, barBottom + whiteH * 0.5f),
		glm::vec2(evalBarWidth, whiteH), glm::vec3(0.95f));

	// Thin line marking the midpoint (even position)
	drawRect(shader, evalBarCenter, glm::vec2(evalBarWidth, 0.004f), glm::vec3(0.85f, 0.1f, 0.1f));
}
// --------------------------------------------------------------------------------------------------------
// --------------------------------------------------------------------------------------------------------
// Draws all pieces in the game state, skipping the currently dragged piece (which is drawn last)
GLvoid drawPieces(const Shader& shader, const GameState& gs, const GLuint textures[]) {
	const SlideAnim& s = gs.slide;
	const bool sliding = s.active;

	for (GLint row = 0; row < BOARD_SIZE; row++) {
		for (GLint col = 0; col < BOARD_SIZE; col++) {
			const ChessBoard::Piece& p = gs.board.at(col, row);
			if (p.isEmpty()) continue;
			if (gs.drag.active && col == gs.drag.fromCol && row == gs.drag.fromRow) continue;   // lifted
			if (sliding && col == s.toCol && row == s.toRow) continue;                          // drawn in flight below
			if (sliding && s.castling && col == s.rookToCol && row == s.toRow) continue;        // rook in flight
			drawPieceAt(shader, p, squareCenter(col, row), squareDimensions, textures);
		}
	}

	if (sliding) {
		GLfloat t = (GLfloat)slideProgress(s);

		// The captured piece stays where it was until the mover lands on it
		if (!s.captured.isEmpty())
			drawPieceAt(shader, s.captured, squareCenter(s.capCol, s.capRow), squareDimensions, textures);

		if (s.castling) {
			ChessBoard::Piece rook = gs.board.at(s.rookToCol, s.toRow);
			glm::vec2 rp = glm::mix(squareCenter(s.rookFromCol, s.toRow), squareCenter(s.rookToCol, s.toRow), t);
			drawPieceAt(shader, rook, rp, squareDimensions, textures);
		}

		glm::vec2 pos = glm::mix(squareCenter(s.fromCol, s.fromRow), squareCenter(s.toCol, s.toRow), t);
		drawPieceAt(shader, s.piece, pos, squareDimensions, textures);   // on top of everything on the board
	}

	if (gs.drag.active)
		drawPieceAt(shader, gs.drag.piece, gs.drag.cursor, squareDimensions * 1.1f, textures);
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Clears the selected square in the game state
static void clearSelection(GameState& gs) { gs.selectedCol = gs.selectedRow = -1; }
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// GLFW mouse button callback: handles piece selection, lifting, and dropping
GLvoid mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
	GameState& gs = *static_cast<RenderContext*>(glfwGetWindowUserPointer(window))->game;
	DragState& d = gs.drag;

	if (action == GLFW_PRESS) gs.slide.active = false;   // snap any in-flight piece to its square
	// Right click while dragging cancels: the piece snaps home.
	if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS && d.active) {
		d.active = false;
		return;
	}
	if (button != GLFW_MOUSE_BUTTON_LEFT) return;

	double mx, my;
	glfwGetCursorPos(window, &mx, &my);
	glm::vec2 world = cursorToWorld(window, mx, my);
	// Difficulty menu: press on a slot, release on the same slot to choose it
	int diffSlot = difficultySlotAt(world);
	if (action == GLFW_PRESS && diffSlot != -1) {
		gs.diffBtns[diffSlot].pressed = true;
		return;                                   // don't let the board treat it as a click
	}
	if (action == GLFW_RELEASE) {
		bool handled = false;
		for (int i = 0; i < diffCount; i++) {
			if (!gs.diffBtns[i].pressed) continue;
			gs.diffBtns[i].pressed = false;
			gs.diffBtns[i].releaseTime = glfwGetTime();   // grow-back animation
			handled = true;
			if (diffSlot == i && (Difficulty)i != gs.difficulty) {
				gs.difficulty = (Difficulty)i;
				if (gs.engineThinking) {                  // restart the current search with the new settings
					stopEngine(gs);
					startEngineSearch(gs);
				}
			}
		}
		if (handled) return;
	}
	if (gs.board.promotionPending) {
		int slot = promotionSlotAt(world, promotionTrayBottom(gs.board));
		if (action == GLFW_PRESS && slot != -1) {
			gs.promoBtns[slot].pressed = true;
		}
		else if (action == GLFW_RELEASE) {
			for (int i = 0; i < 4; i++) {
				if (!gs.promoBtns[i].pressed) continue;
				gs.promoBtns[i].pressed = false;
				gs.promoBtns[i].releaseTime = glfwGetTime();
				if (slot == i) {
					gs.board.promote(promotionChoices[i]);
					updateEvaluation(gs);
					startEngineSearch(gs);
				}
			}
		}
		return;
	}

	GLint col = -1, row = -1;
	bool onBoard = worldToSquare(world, col, row);

	ButtonState& btn = gs.resetBtn;
	bool overBtn = insideRect(world, resetBtnCenter, resetBtnSize);
	if (action == GLFW_PRESS && overBtn && !d.active) {
		btn.pressed = true;
		return;                              // don't let the board treat it as a click
	}
	if (action == GLFW_RELEASE && btn.pressed) {
		btn.pressed = false;
		btn.releaseTime = glfwGetTime();     // grow back whether or not the click counts
		if (overBtn) resetGame(gs);
		return;
	}
	if (gs.engineThinking) return;
	if (action == GLFW_PRESS) {
		if (!onBoard) { clearSelection(gs); return; }

		bool hasSel = gs.selectedCol != -1;
		bool sameAsSel = hasSel && col == gs.selectedCol && row == gs.selectedRow;

		// Click-to-move: a piece is selected and this square is empty or an enemy.
		if (hasSel && !sameAsSel && !gs.board.canPickUp(col, row)) {
			if (makeMove(gs, gs.selectedCol, gs.selectedRow, col, row, /*animate*/ true)) {
				updateEvaluation(gs);
				startEngineSearch(gs);
			}
			clearSelection(gs);
			return;
		}

		// Lift the piece. The board is NOT modified; the piece is only hidden while dragged.
		if (gs.board.canPickUp(col, row)) {
			d.active = true;
			d.wasSelected = sameAsSel;
			d.fromCol = col;
			d.fromRow = row;
			d.piece = gs.board.at(col, row);
			d.cursor = world;
			gs.hoverCol = col;
			gs.hoverRow = row;
			gs.selectedCol = col;
			gs.selectedRow = row;
		}
		else {
			clearSelection(gs);
		}
	}
	else if (action == GLFW_RELEASE && d.active) {
		d.active = false;
		bool sameSquare = onBoard && col == d.fromCol && row == d.fromRow;

		if (onBoard && !sameSquare) {
			ChessBoard::Piece captured;
			if (makeMove(gs, d.fromCol, d.fromRow, col, row, /*animate*/ false)) {
				updateEvaluation(gs);
				startEngineSearch(gs);
			}
			clearSelection(gs);
		}
		else if (sameSquare && d.wasSelected) {
			clearSelection(gs);   // clicked an already-selected piece: toggle off
		}
		// Otherwise a plain click: the piece stays selected for click-to-move.
	}
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// GLFW cursor position callback: updates the global hover square based on the mouse position
GLvoid cursor_pos_callback(GLFWwindow* window, double x, double y) {
	GameState& gs = *static_cast<RenderContext*>(glfwGetWindowUserPointer(window))->game;
	glm::vec2 world = cursorToWorld(window, x, y);
	gs.resetBtn.hover = insideRect(world, resetBtnCenter, resetBtnSize);


	int slot = gs.board.promotionPending ? promotionSlotAt(world, promotionTrayBottom(gs.board)) : -1;
	gs.promoHover = slot;
	for (int i = 0; i < 4; i++) {
		bool now = (slot == i);
		if (now && !gs.promoBtns[i].hover) gs.promoBtns[i].hoverStart = glfwGetTime();
		gs.promoBtns[i].hover = now;
	}

	int diffSlot = difficultySlotAt(world);
	for (int i = 0; i < diffCount; i++) {
		bool now = (diffSlot == i);
		if (now && !gs.diffBtns[i].hover) gs.diffBtns[i].hoverStart = glfwGetTime();   // restart the pulse at 0
		gs.diffBtns[i].hover = now;
	}

	if (!gs.drag.active) return;
	gs.drag.cursor = world;
	if (!worldToSquare(gs.drag.cursor, gs.hoverCol, gs.hoverRow)) {
		gs.hoverCol = gs.hoverRow = -1;
	}
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
GLvoid window_refresh_callback(GLFWwindow* window) {
	auto* ctx = static_cast<RenderContext*>(glfwGetWindowUserPointer(window));
	if (!ctx || ctx->VAO == 0) return;   // resources not ready yet
	renderFrame(window, *ctx);
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------

// Plays a move on the real board and records everything the UI needs. Returns false if illegal.
bool makeMove(GameState& gs, GLint fromCol, GLint fromRow, GLint toCol, GLint toRow, bool animate) {
	ChessBoard::Piece mover = gs.board.at(fromCol, fromRow);   // copy before the board changes
	bool         destEmpty = gs.board.at(toCol, toRow).isEmpty();
	ChessBoard::Piece captured;
	if (!gs.board.movePiece(fromCol, fromRow, toCol, toRow, &captured)) return false;
	if (!captured.isEmpty()) recordCapture(gs, captured);
	gs.lastMoveCol = toCol;
	gs.lastMoveRow = toRow;

	if (animate) {
		SlideAnim& s = gs.slide;
		s = SlideAnim{};
		s.active = true;
		s.startTime = glfwGetTime();
		s.piece = mover;
		s.fromCol = fromCol; s.fromRow = fromRow;
		s.toCol = toCol;   s.toRow = toRow;

		if (!captured.isEmpty()) {
			s.captured = captured;
			bool enPassant = (mover.currPiece == pieces::PAWN && fromCol != toCol && destEmpty);
			s.capCol = toCol;
			s.capRow = enPassant ? fromRow : toRow;   // the pawn taken en passant sat beside the mover
		}

		if (mover.currPiece == pieces::KING && std::abs(toCol - fromCol) == 2) {
			s.castling = true;
			s.rookFromCol = (toCol == 6) ? 7 : 0;
			s.rookToCol = (toCol == 6) ? 5 : 3;
		}
	}
	return true;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Resets the game state to a fresh board, white to move, no selection, no drag
GLvoid resetGame(GameState& gs) {
	stopEngine(gs);
	ButtonState btn = gs.resetBtn;     // keep the button's animation across the reset
	Difficulty  diff = gs.difficulty;   // keep the chosen difficulty
	gs = GameState{};
	gs.resetBtn = btn;
	gs.difficulty = diff;
	gs.board.FENdecoder(startFEN);
>>>>>>> Stashed changes
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Draws a solid-colour rectangle with the board shader (the unit quad, scaled to any width and height)
GLvoid drawRect(const Shader& shader, glm::vec2 center, glm::vec2 size, glm::vec3 color) {
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center, 0.0f));
	model = glm::scale(model, glm::vec3(size, 1.0f));
	shader.setMat4("model", model);
	shader.setVec3("squareColor", color);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Draws the empty captured-pieces tray to the right of the board
GLvoid drawCaptureTray(const Shader& shader) {
	glm::vec2 lowCenter(trayLeft + trayWidth * 0.5f, trayBottom + trayHeight * 0.5f);
	glm::vec2 highCenter(trayLeft + trayWidth * 0.5f, trayBottomHigh + trayHeight * 0.5f);
	const GLfloat border = 0.006f;

	drawRect(shader, lowCenter, glm::vec2(trayWidth + 2 * border, trayHeight + 2 * border), glm::vec3(0.25f));  // outline
	drawRect(shader, lowCenter, glm::vec2(trayWidth, trayHeight), glm::vec3(0.45f));                            // white body

	drawRect(shader, highCenter, glm::vec2(trayWidth + 2 * border, trayHeight + 2 * border), glm::vec3(0.25f));  // outline
	drawRect(shader, highCenter, glm::vec2(trayWidth, trayHeight), glm::vec3(0.45f));                            // white body
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
GLvoid drawCapturedPieces(const Shader& shader, const GameState& gs, const GLuint textures[]) {
	for (int i = 0; i < gs.capturedByWhite.size(); i++) {
		GLint col = i % trayCols;

		GLfloat x = trayLeft + trayPad + (col + 0.5f) * trayIcon;
		GLfloat y = trayBottom + trayPad * trayIcon + 0.035f;
		drawPieceAt(shader, gs.capturedByWhite[i], glm::vec2(x, y), trayIcon, textures);
	}
	for (int i = 0; i < gs.capturedByBlack.size(); i++) {
		GLint col = i % trayCols;

		GLfloat x = trayLeft + trayPad + (col + 0.4f) * trayIcon;
		GLfloat y = trayBottomHigh + trayPad * trayIcon + 0.035f;
		drawPieceAt(shader, gs.capturedByBlack[i], glm::vec2(x, y), trayIcon, textures);
	}
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
bool insideRect(glm::vec2 p, glm::vec2 center, glm::vec2 size) {
	return glm::abs(p.x - center.x) <= size.x * 0.5f &&
		glm::abs(p.y - center.y) <= size.y * 0.5f;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Current draw scale of the button: shrunk while held, eased back after release
GLfloat buttonScale(const ButtonState& b) {
	GLfloat rest = b.hover ? resetBtnHoverScale : 1.0f;
	if (b.pressed && b.hover) return resetBtnPressScale;
	if (b.releaseTime >= 0.0) {
		double t = (glfwGetTime() - b.releaseTime) / resetBtnReleaseTime;
		if (t < 1.0) {
			GLfloat e = 1.0f - (GLfloat)((1.0 - t) * (1.0 - t));   // ease-out
			return glm::mix(resetBtnPressScale, rest, e);
		}
	}
	return rest;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
bool buttonAnimating(const ButtonState& b) {
	return (b.releaseTime >= 0.0 && glfwGetTime() - b.releaseTime < resetBtnReleaseTime) || (b.hover);
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Draws the button texture with the piece shader, scaled around its center
GLvoid drawResetButton(const Shader& shader, const ButtonState& b, const GLuint& tex) {
	glm::vec2 size = resetBtnSize * promoScale(b, resetPulseAmount);
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(resetBtnCenter, 0.0f));
	model = glm::scale(model, glm::vec3(size, 1.0f));
	shader.setMat4("model", model);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tex);
	shader.setInt("pieceTexture", 0);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Centre of slot i (0 = Easy at the top ... 3 = Death Incarnate at the bottom)
glm::vec2 difficultySlotCenter(GLint i) {
	GLfloat top = diffPanelCenter.y + diffPanelSize.y * 0.5f - diffPanelPad;
	return glm::vec2(diffPanelCenter.x,
		top - diffSlotSize.y * 0.5f - i * (diffSlotSize.y + diffSlotGap));
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Which slot a world-space point is over, or -1 for none
GLint difficultySlotAt(glm::vec2 world) {
	for (GLint i = 0; i < diffCount; i++)
		if (insideRect(world, difficultySlotCenter(i), diffSlotSize)) return i;
	return -1;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Difficulty column: tray-style panel, one slot per level, the chosen one highlighted, hovered ones pulsing
GLvoid drawDifficultyMenu(const Shader& boardShader, const Shader& pieceShader, const GameState& gs, const GLuint tex[]) {
	// 1. Backgrounds (board shader): outline + body, like drawCaptureTray
	boardShader.use();
	drawRect(boardShader, diffPanelCenter, diffPanelSize + 2.0f * diffPanelBorder, glm::vec3(0.25f));   // outline
	drawRect(boardShader, diffPanelCenter, diffPanelSize, glm::vec3(0.45f));                            // body

	for (GLint i = 0; i < diffCount; i++) {
		bool chosen = (i == (GLint)gs.difficulty);
		glm::vec3 slotColor = chosen ? glm::vec3(0.98f, 0.2f, 0.2f)  : glm::vec3(0.32f);
		drawRect(boardShader, difficultySlotCenter(i), diffSlotSize, slotColor);
	}

	// 2. Faces (piece shader), scaled by the same hover pulse / press squash as the promotion pieces
	pieceShader.use();
	for (GLint i = 0; i < diffCount; i++) {
		glm::vec2 size = diffFaceSize * promoScale(gs.diffBtns[i], diffPulseAmount);
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(difficultySlotCenter(i), 0.0f));
		model = glm::scale(model, glm::vec3(size, 1.0f));
		pieceShader.setMat4("model", model);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, tex[i]);
		pieceShader.setInt("pieceTexture", 0);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	}
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
GLvoid drawText(const Shader& shader, const GLuint tex[], GameState& gs) {
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(whosPlayingCenter, 0.0f));
	model = glm::scale(model, glm::vec3(whosPlayingSize, 0.0f));
	shader.setMat4("model", model);
	glActiveTexture(GL_TEXTURE0);
	{ glBindTexture(GL_TEXTURE_2D, tex[gs.board.stateToIndex()]); }
	shader.setInt("pieceTexture", 0);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
GLvoid drawPossibleMoves(const Shader& shader, GameState& gs, const GLuint dots) {
	if ((!gs.drag.active && !gs.drag.wasSelected) && (gs.selectedCol == -1 && gs.selectedRow == -1)) return;

	std::vector<ChessBoard::Move> moves;
	gs.board.generateMoves(gs.drag.fromCol, gs.drag.fromRow, moves);

	for (const ChessBoard::Move& m : moves) {
		GLfloat centerX = boardStart + (m.col + 0.5f) * squareDimensions - 0.001f;
		GLfloat centerY = boardStart + (m.row + 0.5f) * squareDimensions - 0.006f;
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, centerY, 0.0f));

		if (m.col == gs.hoverCol && m.row == gs.hoverRow) {
			model = glm::scale(model, glm::vec3(squareDimensions * 2.6655f, squareDimensions * 1.5, 0.2f));
		}
		else {
			model = glm::scale(model, glm::vec3(squareDimensions * 1.777f, squareDimensions, 0.2f));
		}
		shader.setMat4("model", model);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, dots);
		shader.setInt("pieceTexture", 0);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		}
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------

// Centre of slot i (0..3). Used by both drawing and mouse picking, so they always agree.
glm::vec2 promotionSlotCenter(int i, const GLfloat& tBottom) {
	const GLfloat cell = promotionTraySize * 0.5f;
	int c = i % 2;        // 0 = left,     1 = right
	int r = 1 - i / 2;    // 1 = top row,  0 = bottom row
	return glm::vec2(promotionTrayLeft + (c + 0.5f) * cell,
		tBottom + (r + 0.5f) * cell);
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Which slot a world-space point is over, or -1 for none
GLint promotionSlotAt(glm::vec2 world, const GLfloat& tBottom) {
	const GLfloat cell = promotionTraySize * 0.5f;
	for (int i = 0; i < 4; i++)
		if (insideRect(world, promotionSlotCenter(i, tBottom), glm::vec2(cell))) return i;
	return -1;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
GLvoid drawPromotionTray(const Shader& shader,
	const GameState& gs, const GLuint textures[], const GLfloat& tBottom, const GLuint promPanel) {
	if (!gs.board.promotionPending) return;

	const GLfloat cell = promotionTraySize * 0.5f;
	glm::vec2 center(promotionTrayLeft + promotionTraySize * 0.5f,
		tBottom + promotionTraySize * 0.5f);     // centre of the 2 x 2 slots


	glm::vec2 panelSize(promotionTraySize + 2.0f * promotionPanelPad);    // visible panel, world units
	glm::vec2 panelPx = promoPanelPxMax - promoPanelPxMin;                  // visible panel, pixels
	glm::vec2 worldPerPx = panelSize / panelPx;
	glm::vec2 quadSize = promoPanelImgSize * worldPerPx;                     // whole canvas, world units

	glm::vec2 panelCenterPx = (promoPanelPxMin + promoPanelPxMax) * 0.5f;
	glm::vec2 offsetPx(panelCenterPx.x - promoPanelImgSize.x * 0.5f,      // + = panel right of canvas centre
		promoPanelImgSize.y * 0.5f - panelCenterPx.y);                      // + = panel above (image y points down)
	glm::vec2 quadCenter = center - offsetPx * worldPerPx;

	shader.use();
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(quadCenter, 0.0f));
	model = glm::scale(model, glm::vec3(quadSize, 1.0f));
	shader.setMat4("model", model);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, promPanel);
	shader.setInt("pieceTexture", 0);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);


	// 2. The four choices: textures, piece shader, in the promoting pawn's colour
	colors side = gs.board.at(gs.board.promoCol, gs.board.promoRow).currColor;
	for (int i = 0; i < 4; i++) {
		ChessBoard::Piece p;
		p.currPiece = promotionChoices[i];
		p.currColor = side;
		GLfloat s = cell * 0.9f * promoScale(gs.promoBtns[i], promoPulseAmount);
		drawPieceAt(shader, p, promotionSlotCenter(i, tBottom), s, textures);
	}
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
GLfloat promoScale(const ButtonState& b, const GLfloat pulseAmount) {
	if (b.pressed && b.hover) return resetBtnPressScale;
	GLfloat rest = 1.0f;
	if (b.hover)
		rest += pulseAmount * (GLfloat)glm::sin((glfwGetTime() - b.hoverStart) * promoPulseSpeed);
	if (b.releaseTime >= 0.0) {
		double t = (glfwGetTime() - b.releaseTime) / resetBtnReleaseTime;
		if (t < 1.0) {
			GLfloat e = 1.0f - (GLfloat)((1.0 - t) * (1.0 - t));
			return glm::mix(resetBtnPressScale, rest, e);
		}
	}
	return rest;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// The captured piece's color says who took it: a black piece was taken by White
GLvoid recordCapture(GameState& gs, const ChessBoard::Piece& p) {
	if (p.currColor == colors::BLACK) gs.capturedByWhite.push_back(p);
	else                              gs.capturedByBlack.push_back(p);
	gs.board.sortCapturedPieces(gs.capturedByWhite, gs.capturedByBlack);
}

// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
GLfloat promotionTrayBottom(const ChessBoard& b) {
	return (b.sideToMove == colors::WHITE) ? promotionTrayBLow : promotionTrayBHigh;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Starts a background search if it's the engine's turn
GLvoid startEngineSearch(GameState& gs) {
	if (gs.engineThinking || gs.board.gameOver || gs.board.promotionPending) return;
	if (gs.board.sideToMove != ENGINE_COLOR) return;

	auto stop = std::make_shared<std::atomic<bool>>(false);
	gs.engineStop = stop;
	gs.engineThinking = true;

	Engine::SearchMove bookMove;
	if (gs.board.moveCount <= 12) bookMove = openingBook.lookup(gs.board);

	if (bookMove.fromCol != -1) {
		std::promise<EngineResult> ready;          // a future that's already finished
		ready.set_value(EngineResult{ bookMove,{} });
		gs.engineFuture = ready.get_future();
		return;                                     // pollEngine plays it like any engine move
	}

	ChessBoard snapshot = gs.board;
	DifficultySettings cfg = settingsFor(gs.difficulty);   // copied: the thread never touches gs
	gs.engineFuture = std::async(std::launch::async, [snapshot, stop, cfg]() {
		Engine searcher;
		searcher.stopFlag = stop.get();
		EngineResult r;
		r.move = searcher.findBestMove(snapshot, cfg.maxDepth, cfg.seconds);
		r.stats = searcher.stats;     // copied out before searcher is destroyed
		glfwPostEmptyEvent();
		return r;
		});
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Called every frame on the main thread: applies the engine's move once it's ready
GLvoid pollEngine(GameState& gs) {
	if (!gs.engineThinking) return;
	if (gs.slide.active) return;   // let the player's slide finish before the bot's piece moves
	if (gs.engineFuture.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;

	EngineResult r = gs.engineFuture.get();
	gs.engineThinking = false;
	const Engine::SearchMove& m = r.move;
	if (m.fromCol == -1) return;   // no legal moves, or the search was stopped

	#ifndef NDEBUG
		printSearchStats(r.stats);
	#endif

		if (makeMove(gs, m.fromCol, m.fromRow, m.toCol, m.toRow, /*animate*/ true)) {
			if (gs.board.promotionPending) gs.board.promote(m.promo);
			updateEvaluation(gs);
		}
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Stops a running search and waits for the thread to finish (fast, thanks to stopFlag)
GLvoid stopEngine(GameState& gs) {
	if (!gs.engineThinking) return;
	gs.engineStop->store(true);
	gs.engineFuture.wait();
	gs.engineThinking = false;
}
// ---------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------
// Debug console: how deep/long the search went and how much of the move buffers it used
GLvoid printSearchStats(const Engine::SearchStats& s) {
	double nps = (s.seconds > 0.0) ? s.nodes / s.seconds : 0.0;

	std::cout << "[Engine] depth " << s.depthReached << "/" << s.maxDepth << " in " 
		<< s.seconds << " s (limit " << s.timeLimit << " s, " 
		<< (s.timedOut ? "stopped by time" : "depth limit reached") << ")\n";

	std::cout << "         " << s.nodes << " nodes, " << (long long)nps << " nodes/s\n";

	std::cout << "         buffers: " << (s.maxPly + 1) << "/" << Engine::MAX_PLY << " plies used, "
		<< "longest list " << s.maxListSize << "/256"
		<< (s.maxCapacity > 256 ? "  ** a buffer outgrew its reserve **" : "") << "\n";

}