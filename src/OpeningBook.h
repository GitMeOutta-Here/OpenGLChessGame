#pragma once
#include "ChessBoard.h"
#include "ChessEngine.h"

#include <string>
#include <vector>
#include <sstream>
#include <random>

class OpeningBook {


	static inline const std::string blackOpeningMoveBook[] = {
		/* Sicilian Defense (1.e4 c5) */

		// Najdorf, English Attack: 1.e4 c5 2.Nf3 d6 3.d4 cxd4 4.Nxd4 Nf6 5.Nc3 a6 6.Be3 e5
		"e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e5",
		// Najdorf, 6.Bg5: ... 5...a6 6.Bg5 e6
		"e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6",
		// Najdorf, 6.Be2 (Classical): ... 5...a6 6.Be2 e5
		"e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2 e7e5",
		// Najdorf, 6.Bc4 (Fischer-Sozin): ... 5...a6 6.Bc4 e6
		"e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1c4 e7e6",


		/** Scandinavian Defense(1.e4 d5) **/

		// Main line, 3...Qa5: 1.e4 d5 2.exd5 Qxd5 3.Nc3 Qa5 4.d4 Nf6 5.Nf3 c6 6.Bc4 Bf5
		"e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 g8f6 g1f3 c7c6 f1c4 c8f5",
		// Main line, 6.Bd2: ... 5...c6 6.Bd2 Bf5
		"e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 g8f6 g1f3 c7c6 c1d2 c8f5",
		// 3...Qd6: 1.e4 d5 2.exd5 Qxd5 3.Nc3 Qd6 4.d4 Nf6 5.Nf3 a6 6.g3 Bg4
		"e2e4 d7d5 e4d5 d8d5 b1c3 d5d6 d2d4 g8f6 g1f3 a7a6 g2g3 c8g4",
		// 3.Nf3 (avoids Nc3): 1.e4 d5 2.exd5 Qxd5 3.Nf3 Nf6 4.d4 Bg4 5.Be2 e6 6.O-O Nc6
		"e2e4 d7d5 e4d5 d8d5 g1f3 g8f6 d2d4 c8g4 f1e2 e7e6 e1g1 b8c6",


		/** Dutch Defense(1.d4 f5) **/

		// Leningrad, g3 order: 1.d4 f5 2.g3 Nf6 3.Bg2 g6 4.Nf3 Bg7 5.O-O O-O 6.c4 d6
		"d2d4 f7f5 g2g3 g8f6 f1g2 g7g6 g1f3 f8g7 e1g1 e8g8 c2c4 d7d6",
		// Leningrad, c4/Nc3 order: 1.d4 f5 2.c4 Nf6 3.Nc3 g6 4.Nf3 Bg7 5.g3 O-O 6.Bg2 d6
		"d2d4 f7f5 c2c4 g8f6 b1c3 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6",
		// Stonewall: 1.d4 f5 2.c4 Nf6 3.g3 e6 4.Bg2 d5 5.Nf3 c6 6.O-O Bd6
		"d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 d7d5 g1f3 c7c6 e1g1 f8d6",
		// Classical: 1.d4 f5 2.c4 Nf6 3.g3 e6 4.Bg2 Be7 5.Nf3 O-O 6.O-O d6
		"d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6",


		/** King's Indian Defense (1.d4 Nf6 … g6) **/

		// Classical: 1.d4 Nf6 2.c4 g6 3.Nc3 Bg7 4.e4 d6 5.Nf3 O-O 6.Be2 e5
		"d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5",
		// Sämisch: ... 4.e4 d6 5.f3 O-O 6.Be3 e5
		"d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5",
		// Four Pawns Attack: ... 4.e4 d6 5.f4 O-O 6.Nf3 c5
		"d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 e8g8 g1f3 c7c5",
		// Averbakh: ... 4.e4 d6 5.Be2 O-O 6.Bg5 c5
		"d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 c7c5",

	};

public:

	struct BookEntry {
		ChessBoard pos;
		Engine::SearchMove move;
	};

private:

	std::vector<BookEntry> entries;

	// Same pieces on the same squares, same side to move
	static bool samePosition(const ChessBoard& a, const ChessBoard& b) {
		if (a.sideToMove != b.sideToMove) return false;
		for (int i = 0; i < 64; i++)
			if (a.board[i].currPiece != b.board[i].currPiece ||
				a.board[i].currColor != b.board[i].currColor) return false;
		return true;
	}

public:

	// One book line -> a (position, next move) pair for every Black move in it.
		// Stops at the first move that doesn't parse or isn't legal.
	static std::vector<BookEntry> lineToEntries(const std::string& line, ChessBoard board) {
		std::vector<BookEntry> out;
		std::istringstream moves(line);
		std::string m;
		while (moves >> m) {
			Engine::SearchMove mv;
			if (!parseMove(m, mv.fromCol, mv.fromRow, mv.toCol, mv.toRow)) break;
			ChessBoard before = board;
			if (!board.movePiece(mv.fromCol, mv.fromRow, mv.toCol, mv.toRow)) break;
			if (before.sideToMove == colors::BLACK) out.push_back({ before, mv });   // engine plays Black
		}
		return out;
	}

	// Every line in the book -> one list of entries
	void gatherOpeningPositions(const ChessBoard& start) {
		entries.clear();
		for (const std::string& line : blackOpeningMoveBook) {
			std::vector<BookEntry> e = lineToEntries(line, start);
			entries.insert(entries.end(), e.begin(), e.end());
		}
	}

	// Book move for `current`, or fromCol == -1 if the game has left the book
	Engine::SearchMove lookup(const ChessBoard& current) const {
		std::vector<Engine::SearchMove> candidates;
		for (const BookEntry& e : entries)
			if (samePosition(e.pos, current)) candidates.push_back(e.move);
		if (candidates.empty()) return {};

		static std::mt19937 rng{ std::random_device{}() };
		std::uniform_int_distribution<size_t> pick(0, candidates.size() - 1);

		return candidates[pick(rng)];
	}

	static bool parseMove(const std::string& s, int& fromCol, int& fromRow, int& toCol, int& toRow) {
		if (s.size() != 4) return false;
		fromCol = s[0] - 'a';
		fromRow = s[1] - '1';
		toCol = s[2] - 'a';
		toRow = s[3] - '1';
		return ChessBoard::onBoard(fromCol, fromRow) && ChessBoard::onBoard(toCol, toRow);
	}
};