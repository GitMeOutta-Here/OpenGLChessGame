#pragma once
#include "ChessBoard.h"

#include <string>
#include <vector>
#include <algorithm>
#include <limits>
#include <atomic>
#include <random>
#include <iostream>
#include <chrono>

class Engine {
public:
	// A full move: from-square, to-square, and the promotion piece if a pawn reaches the last rank
	struct SearchMove {
		int fromCol = -1, fromRow = -1;
		int toCol = -1, toRow = -1;
		pieces promo = pieces::NONE;
	};

	struct SearchStats {
		int       maxDepth = 0;        // depth limit requested
		double    timeLimit = 0.0;     // seconds allowed
		int       depthReached = 0;    // deepest iteration that FINISHED
		bool      timedOut = false;    // true if the clock (or stop) ended the search, false if maxDepth did
		double    seconds = 0.0;       // actual time taken
		long long nodes = 0;           // positions visited (minimax + quiescence)

		int       maxPly = 0;          // highest buffer index used
		size_t    maxListSize = 0;     // longest move list generated (reserve is 256)
		size_t    maxCapacity = 0;     // largest buffer capacity; > 256 means a list outgrew its reserve
	};

	SearchStats stats;

	struct PieceWeights { double early, mid, end; };
	struct PSTSet { const int* early; const int* mid; const int* end; };

	static constexpr int MAX_PLY = 64;   // search depth + MAX_QDEPTH + room for check extensions
	static constexpr int MAX_EXTEND_PLY = 8;   // only extend checks found in the first 8 plies

	std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::time_point::max();

	Engine() {
		for (auto& buf : moveBuffers) buf.reserve(256);
		pieceMoves.reserve(32);
	}

private:
	std::vector<SearchMove> moveBuffers[MAX_PLY];   // one per ply, so recursion levels never share a list
	std::vector<ChessBoard::Move> pieceMoves;            // scratch for generateAllMoves (fully used before it returns)

	
	// Stores 
	int factors[14] = {}; // 0: K, 1: K', 2: Q, 3: Q', 4: R, 5: R', 6: B, 7: B', 8: N, 9: N', 10: P, 11: P', 12: M, 13: M' (*' = black)


public:


// Early game Pawn PST
	static constexpr int PAWN_PST[64] = {											
	 0,   0,   0,   0,   0,   0,   0,   0,  // Rank 8 (Promotion)				
	50,  50,  50,  50,  50,  50,  50,  50,  // Rank 7
	10,  10,  20,  30,  30,  20,  10,  10,  // Rank 6						
	 5,   5,  10,  25,  25,  10,   5,   5,  // Rank 5
	 0,   0,   0,  20,  20,   0,   0,   0,  // Rank 4						
	 5,  -5, -10,   0,   0, -10,  -5,   5,  // Rank 3
	 5,  10,  10, -20, -20,  10,  10,   5,  // Rank 2 (Starting rank)
	 0,   0,   0,   0,   0,   0,   0,   0   // Rank 1
	};

	// Middlegame Pawn PST
	static constexpr int MG_PAWN_PST[64] = {
	  0,    0,  0,   0,   0,   0,   0,   0,
	 98,  134, 61,  95,  68, 126,  34, -11,
	 -6,   7,  26,  31,  65,  56,  25, -20,
	-14,  13,   6,  21,  23,  12,  17, -23,
	-27,  -2,  -5,  12,  17,   6,  10, -25,
	-26,  -4,  -4, -10,   3,   3,  33, -12,
	-35,  -1, -20, -23, -15,  24,  38, -22,
	  0,   0,   0,   0,   0,   0,   0,   0
	};

	// End game Pawn PST
	static constexpr int EG_PAWN_MST[64] = {
	  0,   0,   0,   0,   0,   0,   0,   0,
	178, 173, 158, 134, 147, 132, 165, 187,
	 94, 100,  85,  67,  56,  53,  82,  84,
	 32,  24,  13,   5,  -2,   4,  17,  17,
	 13,   9,  -3,  -7,  -7,  -8,   3,  -1,
	  4,   7,  -6,   1,   0,  -5,  -1,  -8,
	 13,   8,   8,  10,  13,   0,   2,  -7,
	  0,   0,   0,   0,   0,   0,   0,   0
	};
	// Early game Knight PST
	static constexpr int KNIGHT_PST[64] = {
	-50, -40, -30, -30, -30, -30, -40, -50,
	-40, -20,   0,   0,   0,   0, -20, -40,
	-30,   0,  10,  15,  15,  10,   0, -30,
	-30,   5,  15,  20,  20,  15,   5, -30,
	-30,   0,  15,  20,  20,  15,   0, -30,
	-30,   5,  10,  15,  15,  10,   5, -30,
	-40, -20,   0,   5,   5,   0, -20, -40,
	-50, -40, -30, -30, -30, -30, -40, -50
	};
	// Mid game Knight PST
	static constexpr int MG_KNIGHT_PST[64] = {
	-167, -89, -34, -49,  61, -97, -15, -107,
	 -73, -41,  72,  36,  23,  62,   7,  -17,
	 -47,  60,  37,  65,  84, 129,  73,   44,
	  -9,  17,  19,  53,  37,  69,  18,   22,
	 -13,   4,  16,  13,  28,  19,  21,   -8,
	 -23,  -9,  12,  10,  19,  17,  25,  -16,
	 -29, -53, -12,  -3,  -1,  18, -14,  -19,
	-105, -21, -58, -33, -17, -28, -19,  -23
	};
	// End game Knight PST
	static constexpr int EG_KNIGHT_PST[64] = {
	-58, -38, -13, -28, -31, -27, -63, -99, // Rank 8 (a8..h8)
	-25,  -8, -25,  -2,  -9, -25, -24, -52, // Rank 7
	-24, -20,  10,   9,  -1,  -9, -19, -41, // Rank 6
	-17,   3,  22,  22,  22,  11,   8, -18, // Rank 5
	-18,  -6,  16,  25,  16,  17,   4, -18, // Rank 4
	-23,  -3,  -1,  15,  10,  -3, -20, -22, // Rank 3
	-42, -20, -10,  -5,  -2, -20, -23, -44, // Rank 2
	-29, -51, -23, -15, -22, -18, -50, -64, // Rank 1 (a1..h1)
	};
	// Early game Bishop PST
	static constexpr int BISHOP_PST[64] = {
	-20, -10, -10, -10, -10, -10, -10, -20,
	-10,   0,   0,   0,   0,   0,   0, -10,
	-10,   0,   5,  15,  15,   5,   0, -10,
	-10,   5,   5,  15,  15,   5,   5, -10,
	-10,   0,  10,  15,  15,  10,   0, -10,
	-10,  10,  10,  15,  15,  10,  10, -10,
	-10,   5,   0,   0,   0,   0,   5, -10,
	-20, -10, -10, -10, -10, -10, -10, -20
	};
	// Mid game Bishop PST
	static constexpr int MG_BISHOP_PST[64] = {
	-29,   4, -82, -37, -25, -42,   7,  -8,
	-26,  16, -18, -13,  30,  59,  18, -47,
	-16,  37,  43,  40,  35,  50,  37,  -2,
	 -4,   5,  19,  50,  37,  37,   7,  -2,
	 -6,  13,  13,  26,  34,  12,  10,   4,
	  0,  15,  15,  15,  14,  27,  18,  10,
	  4,  15,  16,   0,   7,  21,  33,   1,
	-33,  -3, -14, -21, -13, -12, -39, -21
	};
	// End game Bishop PST
	static constexpr int EG_BISHOP_PST[64] = {
	-14, -21, -11,  -8,  -7,  -9, -17, -24, // Rank 8
	 -8,  -4,   7, -12,  -3, -13,  -4, -14, // Rank 7
	  2,  -8,   0,  -1,  -2,   6,   0,   4, // Rank 6
	 -3,   9,  12,   9,  14,  10,   3,   2, // Rank 5
	 -6,   3,  13,  19,   7,  10,  -3,  -9, // Rank 4
	-12,  -3,   8,  10,  13,   3,  -7, -15, // Rank 3
	-14, -18,  -7,  -1,   4,  -9, -15, -27, // Rank 2
	-23,  -9, -23,  -5,  -9, -16,  -5, -17  // Rank 1
	};
	// King Early / Middlegame PST
	static constexpr int KING_PST[64] = {
	-30, -40, -40, -50, -50, -40, -40, -30,
	-30, -40, -40, -50, -50, -40, -40, -30,
	-30, -40, -40, -50, -50, -40, -40, -30,
	-30, -40, -40, -50, -50, -40, -40, -30,
	-20, -30, -30, -40, -40, -30, -30, -20,
	-10, -20, -20, -20, -20, -20, -20, -10,
	 20,  20,   0,   0,   0,   0,  20,  20,
	 20,  30,  10,   0,   0,  10,  30,  20
	};
	// King End Game PST
	static constexpr int EG_KING_PST[64] = {
	-30, -20, -15, -10, -10, -15, -20, -30,
	-20, -10,  -5,   0,   0,  -5, -10, -20, 
	-15,  -5,   0,   5,   5,   0,  -5, -15, 
	-15,  -5,   5,  12,  12,   5,  -5, -15, 
	-15,  -5,  10,  15,  15,  10,  -5, -15, 
	-15,  -5,   8,  12,  12,   8,  -5, -15,
	-20, -10,   0,   5,   5,   0, -10, -20,
	-30, -20, -10, -10, -10, -10, -20, -30 
	};
	// Early Game Rook PST
	static constexpr int ROOK_PST[64] = {
	 0,   0,   0,   0,   0,   0,   0,   0,
	 10,  10,  10,  10,  10,  10,  10,  10,
	-10, -10, -10, -10, -10, -10, -10, -10,
	-10, -10, -10, -10, -10, -10, -10, -10,
	-15, -10, -10, -10, -10, -10, -10, -15,
	-15, -10, -10, -10, -10, -10, -10, -15,
	-15, -10, -10, -10, -10, -10, -10, -15,
	-20, -25,   0,  25,  20,  30, -30, -20 
	};
	// Middle-Game Rook PST
	static constexpr int MG_ROOK_PST[64] = {
	 32,  42,  32,  51,  63,   9,  31,  43, 
	 27,  32,  58,  62,  80,  67,  26,  44, 
	 -5,  19,  26,  36,  17,  45,  61,  16, 
	-24, -11,   7,  26,  24,  35,  -8, -20, 
	-36, -26, -12,  -1,   9,  -7,   6, -23, 
	-45, -25, -16, -17,   3,   0,  -5, -33, 
	-44, -16, -20,  -9,  -1,  11,  -6, -71, 
	-19, -13,   1,  17,  16,   7, -37, -26, 
	};

	// End Game Rook PST
	static constexpr int EG_ROOK_PST[64] = {
	 13,  10,  18,  15,  12,  12,   8,   5, 
	 11,  13,  13,  11,  -3,   3,   8,   3, 
	  7,   7,   7,   5,   4,  -3,  -5,  -3, 
	  4,   3,  13,   1,   2,   1,  -1,   2, 
	  3,   5,   8,   4,  -5,  -6,  -8, -11,
	 -4,   0,  -5,  -1,  -7, -12,  -8, -16, 
	 -6,  -6,   0,   2,  -9,  -9, -11,  -3, 
	 -9,   2,   3,  -1,  -5, -13,   4, -20, 
	};

public:
	// Set by whoever starts the search; when it becomes true the search unwinds quickly
	const std::atomic<bool>* stopFlag = nullptr;

	// Method Definitions:
	// ---------------------------------------------------------------------------------------------------------
	bool stopRequested() const {
		if (stopFlag && stopFlag->load(std::memory_order_relaxed)) return true;
		return std::chrono::steady_clock::now() >= deadline;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Tables are written rank 8 first (index 0 = a8). Row 0 on the board is rank 1.
	int pstIndex(int col, int row, colors side) const {
		return (side == colors::WHITE) ? (7 - row) * 8 + col : row * 8 + col;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	void mobilityEval(colors curr) {
		if (curr == colors::WHITE) {
			factors[12] += 1; // White move count
		}
		else {
			factors[13] += 1; // Black move count
		}
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	void wipeFactors() {
		for (int i = 0; i < 14; i++) {
			factors[i] = 0;
		}
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	double evaluate() const {
		return 200 * (factors[0] - factors[1]) + 9 * (factors[2] - factors[3]) + 5 * (factors[4] - factors[5]) +
			3 * (factors[6] - factors[7] + factors[8] - factors[9]) + (factors[10] - factors[11]);
	}
	// 0 before `from`, 1 after `to`, a straight line in between
	static double ramp(double x, double from, double to) {
		return std::clamp((x - from) / (to - from), 0.0, 1.0);
	}
	
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Moves 0-6 early, fade to middlegame over 7-13, middlegame 14-20, fade to endgame over 21-36
	static constexpr int PHASE_MIDGAME = 22;   // at or above this: no endgame weight at all
	static constexpr int PHASE_ENDGAME = 6;    // at or below this: fully endgame

	// Opening -> middlegame by full-move number; -> endgame by remaining non-pawn material (0..24)
	static PieceWeights pieceWeights(int moveNumber, int phase) {
		double toMid = ramp(moveNumber, 6.0, 13.0);
		double toEnd = 1.0 - ramp(phase, PHASE_ENDGAME, PHASE_MIDGAME);   // less material -> closer to 1

		// The endgame weight comes first; what's left is split between opening and middlegame
		return { (1.0 - toEnd) * (1.0 - toMid),
				 (1.0 - toEnd) * toMid,
				 toEnd };
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Every legal move for the side to move. A promoting move becomes four entries (Q, R, B, N).
	void generateAllMoves(const ChessBoard& pos, std::vector<SearchMove>& out) {
		out.clear();   // keeps the reserved capacity
		for (int r = 0; r < 8; r++) {
			for (int c = 0; c < 8; c++) {
				const ChessBoard::Piece& p = pos.at(c, r);
				if (p.isEmpty() || p.currColor != pos.sideToMove) continue;

				pieceMoves.clear();
				pos.generateMoves(c, r, pieceMoves);
				for (const ChessBoard::Move& to : pieceMoves) {
					bool promotes = p.currPiece == pieces::PAWN && (to.row == 7 || to.row == 0);
					if (!promotes) {
						out.push_back({ c, r, to.col, to.row, pieces::NONE });
						continue;
					}
					for (pieces choice : { pieces::QUEEN, pieces::ROOK, pieces::BISHOP, pieces::KNIGHT })
						out.push_back({ c, r, to.col, to.row, choice });
				}
			}
		}
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	void noteBuffer(int ply) {
		const std::vector<SearchMove>& v = moveBuffers[ply];
		stats.maxPly = std::max(stats.maxPly, ply);
		stats.maxListSize = std::max(stats.maxListSize, v.size());
		stats.maxCapacity = std::max(stats.maxCapacity, v.capacity());
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Static evaluation of the board based on this function:
	//
	// f(p) = 200(K-K') + 9(Q - Q') + 5(R - R') + 3(B - B' + N-N') + 1(P - P') + 0.1(M - M') ****** Save for later -> - 0.5(D - D' + S-S' + I - I')
	// 
	// Where KQRBNP = number of kings, queens, rooks, bishops, knights and pawns
	// M = Mobility(the number of legal moves)
	// D, S, I = doubled, blocked and isolated pawns

	 void basicMaterialEval(const ChessBoard& b, double& eval) {
            eval = 0.0;

            static const int factorIdx[7] = { -1,  10,   8,     6,    4,   0,   2 };

            // Raw PST sums per table (White minus Black), blended after the material count is known
            double pstEarly = 0.0, pstMid = 0.0, pstEnd = 0.0;

            for (int row = 0; row < 8; row++) {
                    for (int col = 0; col < 8; col++) {
                            const ChessBoard::Piece& p = b.at(col, row);
                            if (p.isEmpty()) continue;

                            const bool   white = (p.currColor == colors::WHITE);
                            const double sign  = white ? 1.0 : -1.0;

                            PSTSet set = pstFor(p.currPiece);
                            if (set.early) {
                                    int idx = pstIndex(col, row, p.currColor);
                                    pstEarly += sign * set.early[idx];
                                    pstMid   += sign * set.mid[idx];
                                    pstEnd   += sign * set.end[idx];
                            }

                            factors[factorIdx[(int)p.currPiece] + (white ? 0 : 1)] += 1;
                    }
            }

            // Game phase from the remaining non-pawn material: 24 = all pieces, 0 = kings and pawns only
            int phase = (factors[8] + factors[9]) + (factors[6] + factors[7])
                        + 2 * (factors[4] + factors[5]) + 4 * (factors[2] + factors[3]);
            phase = std::min(phase, 24);

            const PieceWeights w = pieceWeights(b.moveCount / 2, phase);
            eval += 0.01 * (w.early * pstEarly + w.mid * pstMid + w.end * pstEnd);

            eval += evaluate();
            wipeFactors();   // after the phase is read: it clears factors[]
        }
	// ---------------------------------------------------------------------------------------------------------
    // ---------------------------------------------------------------------------------------------------------
	static constexpr double INF = std::numeric_limits<double>::infinity();
	static constexpr double CHECK_MATE = 100000.0;

	// Higher score = search earlier. Captures and promotions are always searched before quiet moves.
	int scoreMove(const ChessBoard& pos, const SearchMove& m) const {
		const ChessBoard::Piece& attacker = pos.at(m.fromCol, m.fromRow);
		const ChessBoard::Piece& victim = pos.at(m.toCol, m.toRow);

		// pieceValue gives the king 0; as an *attacker* it should count as the most valuable
		int attackerValue = (attacker.currPiece == pieces::KING) ? 20 : ChessBoard::pieceValue(attacker.currPiece);
		int score = 0;

		if (!victim.isEmpty()) {
			score += 1000 + 10 * ChessBoard::pieceValue(victim.currPiece) - attackerValue;   // MVV-LVA
		}
		else if (attacker.currPiece == pieces::PAWN && m.fromCol != m.toCol) {
			score += 1000 + 10 * 1 - 1;   // en passant: pawn takes pawn
		}

		if (m.promo != pieces::NONE) {
			score += 900 + 10 * ChessBoard::pieceValue(m.promo);   // queen promotion first, under-promotions after
		}
		return score;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	long long perft(int depth, const ChessBoard& pos, int ply = 0) {
		if (depth == 0) return 1;
		std::vector<SearchMove>& moves = moveBuffers[ply];
		generateAllMoves(pos, moves);

		long long moveCount = 0;
		for (const SearchMove& m : moves)
			moveCount += perft(depth - 1, applyMove(pos, m), ply + 1);
		return moveCount;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Sorts moves so the most promising are searched first
	void orderMoves(const ChessBoard& pos, std::vector<SearchMove>& moves) const {
		std::stable_sort(moves.begin(), moves.end(),
			[&](const SearchMove& a, const SearchMove& b)
			{ return scoreMove(pos, a) > scoreMove(pos, b);
			});
	}

	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Returns the child position: a copy of pos with move m played (the real board is never touched)
	ChessBoard applyMove(const ChessBoard& pos, const SearchMove& m) const {
		ChessBoard child = pos;

		bool enPassanted = child.at(m.fromCol, m.fromRow).currPiece == pieces::PAWN
			&& (std::abs(m.toCol - m.fromCol) == 1)
			&& (child.at(m.toCol, m.toRow).isEmpty());

		child.enPassantCol = -1;
		child.enPassantRow = -1;


		if (child.at(m.fromCol, m.fromRow).currPiece == pieces::PAWN && std::abs(m.fromRow - m.toRow) == 2) {
			child.enPassantCol = (m.fromCol + m.toCol) / 2;
			child.enPassantRow = (m.fromRow + m.toRow) / 2;
		}
		const ChessBoard::Piece& target = child.at(m.toCol, m.toRow);

		if (target.currPiece != pieces::NONE) {
			child.BitBoards[child.pieceToBBIndex(child.at(m.toCol, m.toRow).currPiece)] ^= (1ULL << child.index(m.toCol, m.toRow));
			child.BitBoards[child.colorToBBIndex(child.at(m.toCol, m.toRow).currColor)] ^= (1ULL << child.index(m.toCol, m.toRow));
		}

		child.updateRookFlags(m.fromCol, m.fromRow);
		child.updateRookFlags(m.toCol, m.toRow);

		bool isCastle = child.at(m.fromCol, m.fromRow).currPiece == pieces::KING
			&& std::abs(m.toCol - m.fromCol) == 2;

		if (child.at(m.fromCol, m.fromRow).currPiece == pieces::KING) {
			if (child.at(m.fromCol, m.fromRow).currColor == colors::WHITE) child.wKingMoved = true;
			else                                                 child.bKingMoved = true;
		}

		child.BitBoards[child.pieceToBBIndex(child.at(m.fromCol, m.fromRow).currPiece)] ^= (1ULL << child.index(m.fromCol, m.fromRow) | (1ULL << child.index(m.toCol, m.toRow)));
		child.BitBoards[child.colorToBBIndex(child.at(m.fromCol, m.fromRow).currColor)] ^= (1ULL << child.index(m.fromCol, m.fromRow) | (1ULL << child.index(m.toCol, m.toRow)));

		child.at(m.toCol, m.toRow) = child.at(m.fromCol, m.fromRow); // Move piece
		child.at(m.fromCol, m.fromRow) = ChessBoard::Piece{};


		if (enPassanted) { // remove the en-passanted pawn
			child.BitBoards[2] ^= (1ULL << child.index(m.toCol, m.fromRow));
			child.BitBoards[child.colorToBBIndex(child.at(m.toCol, m.fromRow).currColor)] ^= (uint64_t(1) << child.index(m.toCol, m.fromRow));
			child.at(m.toCol, m.fromRow) = ChessBoard::Piece{};
		}

		if (isCastle) {    // Bring the rook across
			int dir = (m.toCol > m.fromCol) ? 1 : -1;
			int rookFrom = (dir > 0) ? 7 : 0;
			int rookTo = m.toCol - dir;
			child.BitBoards[7] ^= (1ULL << (rookFrom + m.toRow * 8)) | (1ULL << child.index(rookTo, m.toRow));
			child.BitBoards[child.colorToBBIndex(child.at(rookFrom, m.fromRow).currColor)] ^= (1ULL << child.index(rookFrom, m.toRow)) | ((1ULL << child.index(rookTo, m.toRow)));
			child.at(rookTo, m.toRow) = child.at(rookFrom, m.toRow);
			child.at(rookFrom, m.toRow) = ChessBoard::Piece{};
		}

		child.sideToMove = (child.sideToMove == colors::WHITE) ? colors::BLACK : colors::WHITE;


		if (m.promo != pieces::NONE) {
			child.BitBoards[2] ^= (1ULL << child.index(m.toCol, m.toRow));
			child.at(m.toCol, m.toRow).currPiece = m.promo;
			child.BitBoards[child.pieceToBBIndex(child.at(m.toCol, m.toRow).currPiece)] ^= (1ULL << child.index(m.toCol, m.toRow));
		}

		child.moveCount++;
		return child;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Alpha-beta minimax. Positive scores favor White, so White is the maximizing player.
	double minimax(const ChessBoard& position, int depth, double alpha, double beta, bool maximizingPlayer, int ply) {
		stats.nodes++;
		if (stopRequested()) return 0.0;   // result is thrown away anyway

		// Leaf node: quiescence search
		if (depth == 0 || ply >= MAX_PLY) return quiescence(position, alpha, beta, maximizingPlayer, 0, ply);

		std::vector<SearchMove>& moves = moveBuffers[ply];
		generateAllMoves(position, moves);
		if (moves.size() == 0) {
			if (position.isInCheck(position.sideToMove)) return (position.sideToMove == colors::WHITE) ? -(CHECK_MATE - ply) : (CHECK_MATE - ply);
			else return 0.0;
		}
		noteBuffer(ply);
		orderMoves(position, moves);

		if (maximizingPlayer) {
			double maxEval = -INF;
			for (const SearchMove& m : moves) {

				ChessBoard child = applyMove(position, m);
				int ext = (child.isInCheck(child.sideToMove) && ply < MAX_EXTEND_PLY) ? 0 : 1; // Extend search depth if check is found (potentially interesting)
				double eval = minimax(child, depth - ext, alpha, beta, false, ply + 1);
				
				if (stopRequested()) return maxEval;
				maxEval = std::max(maxEval, eval);
				alpha = std::max(alpha, eval);
				if (beta <= alpha) break;   // Black would never allow this line
			}
			return maxEval;
		}
		else {
			double minEval = INF;
			for (const SearchMove& m : moves) {

				ChessBoard child = applyMove(position, m);
				int ext = (child.isInCheck(child.sideToMove) && ply < MAX_EXTEND_PLY) ? 0 : 1; // Extend search depth if check is found (potentially interesting)
				double eval = minimax(child, depth - ext, alpha, beta, true, ply + 1);

				if (stopRequested()) return minEval;
				minEval = std::min(minEval, eval);
				beta = std::min(beta, eval);
				if (beta <= alpha) break;   // White would never allow this line
			}
			return minEval;
		}
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Root call: like minimax(currentPosition, depth, -inf, +inf, ...) but also remembers WHICH move was best.
	// If there are no legal moves, the returned move has fromCol == -1.
	// One full pass over the root moves at a fixed depth. Returns false if time/stop cut it short.
	bool searchRoot(const ChessBoard& position, std::vector<SearchMove>& moves, int depth, SearchMove& bestOut) {
		bool maximizing = (position.sideToMove == colors::WHITE);
		double alpha = -INF, beta = INF;
		double bestEval = maximizing ? -INF : INF;

		for (const SearchMove& m : moves) {
			double eval = minimax(applyMove(position, m), depth - 1, alpha, beta, !maximizing, 1);
			if (stopRequested()) return false;               // this depth is incomplete: don't trust it
			if (maximizing ? (eval > bestEval) : (eval < bestEval)) {
				bestEval = eval;
				bestOut = m;
			}
			if (maximizing) alpha = std::max(alpha, eval);
			else            beta = std::min(beta, eval);
		}
		return true;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	// Iterative deepening: depth 1, 2, ... maxDepth, until the time runs out.
	// Returns the best move of the deepest COMPLETED search. fromCol == -1 only if there are no legal moves.
	SearchMove findBestMove(const ChessBoard& position, int maxDepth, double timeLimitSeconds) {
		const auto start = std::chrono::steady_clock::now();
		deadline = start + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
			std::chrono::duration<double>(timeLimitSeconds));

		stats = SearchStats{};
		stats.maxDepth = maxDepth;
		stats.timeLimit = timeLimitSeconds;

		std::vector<SearchMove>& moves = moveBuffers[0];
		generateAllMoves(position, moves);
		noteBuffer(0);
		if (moves.empty()) return SearchMove{};

		static thread_local std::mt19937 rng{ std::random_device{}() };
		std::shuffle(moves.begin(), moves.end(), rng);
		orderMoves(position, moves);

		SearchMove best = moves[0];

		for (int depth = 1; depth <= maxDepth; depth++) {
			SearchMove iterBest;
			if (!searchRoot(position, moves, depth, iterBest)) { stats.timedOut = true; break; }
			best = iterBest;
			stats.depthReached = depth;

			auto same = [&](const SearchMove& m) {
				return m.fromCol == best.fromCol && m.fromRow == best.fromRow &&
					m.toCol == best.toCol && m.toRow == best.toRow && m.promo == best.promo;
				};
			auto it = std::find_if(moves.begin(), moves.end(), same);
			if (it != moves.end()) std::rotate(moves.begin(), it, it + 1);
		}

		stats.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
		return best;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	double blendedPST(const PSTSet& s, int idx, const PieceWeights& w) {
		return 0.01 * (w.early * s.early[idx] + w.mid * s.mid[idx] + w.end * s.end[idx]);
	}
	// The three tables used for each piece type. A repeated table means "no separate table for this phase".
	PSTSet pstFor(pieces p) {
		switch (p) {
		case pieces::PAWN:   return { PAWN_PST,   MG_PAWN_PST,   EG_PAWN_MST };
		case pieces::KNIGHT: return { KNIGHT_PST, MG_KNIGHT_PST, EG_KNIGHT_PST };
		case pieces::BISHOP: return { BISHOP_PST, MG_BISHOP_PST, EG_BISHOP_PST };
		case pieces::KING:   return { KING_PST,   KING_PST,      EG_KING_PST };
		case pieces::ROOK:   return { ROOK_PST ,  MG_ROOK_PST,   EG_ROOK_PST };
		default:             return { nullptr, nullptr, nullptr };                  // queen: no tables
		}
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	bool isCapture(const ChessBoard& pos, const SearchMove& m) const {
		const ChessBoard::Piece& attacker = pos.at(m.fromCol, m.fromRow);
		if (!pos.at(m.toCol, m.toRow).isEmpty()) return true;
		if (attacker.currPiece == pieces::PAWN && m.fromCol != m.toCol) return true;   // en passant
		return m.promo == pieces::QUEEN;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	static constexpr int MAX_QDEPTH = 8;   // limit
	
	double quiescence(const ChessBoard& position, double alpha, double beta, bool maximizingPlayer, int qDepth, int ply) {
		stats.nodes++;
		if (stopRequested()) return 0.0;

		// Stand pat: the side to move may stop capturing and take the current evaluation
		double standPat = 0.0;
		basicMaterialEval(position, standPat);
		if (qDepth >= MAX_QDEPTH || ply >= MAX_PLY) return standPat;

		if (maximizingPlayer) {
			if (standPat >= beta) return standPat;
			alpha = std::max(alpha, standPat);
		}
		else {
			if (standPat <= alpha) return standPat;
			beta = std::min(beta, standPat);
		}

		std::vector<SearchMove>& moves = moveBuffers[ply];
		generateAllMoves(position, moves);

		noteBuffer(ply);
		moves.erase(std::remove_if(moves.begin(), moves.end(), [&](const SearchMove& m) { return !isCapture(position, m); }), moves.end());
		orderMoves(position, moves);

		double best = standPat;
		for (const SearchMove& m : moves) {
			double eval = quiescence(applyMove(position, m), alpha, beta, !maximizingPlayer, qDepth + 1, ply + 1);
			if (stopRequested()) return best;
			if (maximizingPlayer) { best = std::max(best, eval); alpha = std::max(alpha, eval); }
			else { best = std::min(best, eval); beta = std::min(beta, eval); }
			if (beta <= alpha) break;
		}
		return best;
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	void showDepthCount(SearchStats) const {
		size_t used = 0, reserved = 0;
		for (const auto& vec : moveBuffers) { used += vec.size(); reserved += vec.capacity(); }
		std::cout << "Moves in buffers: " << used << " / " << reserved
			<< " (" << (reserved * sizeof(SearchMove)) / 1024.0 << " KB reserved)\n";
	}
	// ---------------------------------------------------------------------------------------------------------
	// ---------------------------------------------------------------------------------------------------------
	
};
// ******************************************************************************************************************************************************************************************************************
// ******************************************************************************************************************************************************************************************************************
