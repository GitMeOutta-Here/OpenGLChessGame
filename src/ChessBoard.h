#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <iostream>
#include <bitset>
#include <cstdint>
#include "magicBitBoards.h"

#if defined(_MSC_VER)
#include <intrin.h>
#endif

enum class pieces : uint8_t {
	NONE = 0,
	PAWN = 1,
	KNIGHT = 2,
	BISHOP = 3,
	ROOK = 4,
	KING = 5,
	QUEEN = 6
};
enum class colors : uint8_t {
	NONE = 0,
	WHITE = 1,
	BLACK = 2
};

enum class states : uint8_t {
	NORMAL = 0,
	CHECK = 1,
	CHECKMATE = 2,
	DRAW = 3
};


class ChessBoard {

public:
	struct Piece {
		pieces currPiece = pieces::NONE;
		colors currColor = colors::NONE;

		bool isEmpty() const { return currColor == colors::NONE; }
	};

	struct Move {
		int row = -1;
		int col = -1;
	};

	/* Board Layout by index */
	// ===============================
	// 0   1   2   3   4   5   6   7
	// 8   9   10  11  12  13  14  15
	// 16  17  18  19  20  21  22  23
	// 24  25  26  27  28  29  30  31
	// 32  33  34  35  36  37  38  39
	// 40  41  42  43  44  45  46  47
	// 48  49  50  51  52  53  54  55
	// 56  57  58  59  60  61  62  63
	// ==============================
	Piece board[64];

	colors sideToMove = colors::WHITE;
	states currentGameState = states::NORMAL;

	bool promotionPending = false;

	// moveCount for full moves (counts total moves), halfMoveCount for 50-move rule (resets on pawn move/capture)
	int moveCount = 2;
	int halfMoveCount = 0;

	bool wKingMoved = false, bKingMoved = false;
	bool wRook0Moved = false, wRook7Moved = false;
	bool bRook0Moved = false, bRook7Moved = false;


	int promoRow = -1;
	int promoCol = -1;

	int enPassantRow = -1;
	int enPassantCol = -1;

	bool gameOver = false;

	char whiteMaterial = 39; // Initial Material
	char blackMaterial = 39;
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Bitboards represent positional data about every piece color/type for all squares
	// -> Used to make generating moves much faster, and give positional data (magic bitboards, passed pawns)
	//
	/* White Pieces, Black Pieces, Pawns, Knights, Bishops, Queens, Kings, Rook */
	//
	// Positions represented like this:
	// Start -> 1 1 1 1 1 1 1 1
	//          1 1 1 1 1 1 1 1
	//          0 0 0 0 0 0 0 0
	//          0 0 0 0 0 0 0 0
	//          0 0 0 0 0 0 0 0
	//          0 0 0 0 0 0 0 0
	//          0 0 0 0 0 0 0 0
	//          0 0 0 0 0 0 0 0 == (0xFFFF000000000000) ==  (For initial black pieces)
	// -> Since updateBitBoards() shifts by num of indexes << 64 starting at 1
	//
	//									      Indexes for BitBoards:									 
	//						   0: WhitePieces,		  1: BlackPieces,		 2: Pawns,
	//						   3: Knights,			  4: Bishops,			 5: Queens, 
	//						   6: Kings,			  7: Rooks

	uint64_t BitBoards[8] =   {0x0000000000000000ULL, 0x0000000000000000ULL, 0x0000000000000000ULL,
							   0x0000000000000000ULL, 0x0000000000000000ULL, 0x0000000000000000ULL,
							   0x0000000000000000ULL, 0x0000000000000000ULL};

	// All squares the knight can attack by index
	static constexpr uint64_t knightAttacks[64] = {
		0x0000000000020400ULL, 0x0000000000050800ULL, 0x00000000000A1100ULL, 0x0000000000142200ULL,
		0x0000000000284400ULL, 0x0000000000508800ULL, 0x0000000000A01000ULL, 0x0000000000402000ULL,
		0x0000000002040004ULL, 0x0000000005080008ULL, 0x000000000A110011ULL, 0x0000000014220022ULL,
		0x0000000028440044ULL, 0x0000000050880088ULL, 0x00000000A0100010ULL, 0x0000000040200020ULL,
		0x0000000204000402ULL, 0x0000000508000805ULL, 0x0000000A1100110AULL, 0x0000001422002214ULL,
		0x0000002844004428ULL, 0x0000005088008850ULL, 0x000000A0100010A0ULL, 0x0000004020002040ULL,
		0x0000020400040200ULL, 0x0000050800080500ULL, 0x00000A1100110A00ULL, 0x0000142200221400ULL,
		0x0000284400442800ULL, 0x0000508800885000ULL, 0x0000A0100010A000ULL, 0x0000402000204000ULL,
		0x0002040004020000ULL, 0x0005080008050000ULL, 0x000A1100110A0000ULL, 0x0014220022140000ULL,
		0x0028440044280000ULL, 0x0050880088500000ULL, 0x00A0100010A00000ULL, 0x0040200020400000ULL,
		0x0204000402000000ULL, 0x0508000805000000ULL, 0x0A1100110A000000ULL, 0x1422002214000000ULL,
		0x2844004428000000ULL, 0x5088008850000000ULL, 0xA0100010A0000000ULL, 0x4020002040000000ULL,
		0x0400040200000000ULL, 0x0800080500000000ULL, 0x1100110A00000000ULL, 0x2200221400000000ULL,
		0x4400442800000000ULL, 0x8800885000000000ULL, 0x100010A000000000ULL, 0x2000204000000000ULL,
		0x0004020000000000ULL, 0x0008050000000000ULL, 0x00110A0000000000ULL, 0x0022140000000000ULL,
		0x0044280000000000ULL, 0x0088500000000000ULL, 0x0010A00000000000ULL, 0x0020400000000000ULL,
	};

	// All squares the king can attack by index
	static constexpr uint64_t kingAttacks[64] = {
		0x0000000000000302ULL, 0x0000000000000705ULL, 0x0000000000000E0AULL, 0x0000000000001C14ULL,
		0x0000000000003828ULL, 0x0000000000007050ULL, 0x000000000000E0A0ULL, 0x000000000000C040ULL,
		0x0000000000030203ULL, 0x0000000000070507ULL, 0x00000000000E0A0EULL, 0x00000000001C141CULL,
		0x0000000000382838ULL, 0x0000000000705070ULL, 0x0000000000E0A0E0ULL, 0x0000000000C040C0ULL,
		0x0000000003020300ULL, 0x0000000007050700ULL, 0x000000000E0A0E00ULL, 0x000000001C141C00ULL,
		0x0000000038283800ULL, 0x0000000070507000ULL, 0x00000000E0A0E000ULL, 0x00000000C040C000ULL,
		0x0000000302030000ULL, 0x0000000705070000ULL, 0x0000000E0A0E0000ULL, 0x0000001C141C0000ULL,
		0x0000003828380000ULL, 0x0000007050700000ULL, 0x000000E0A0E00000ULL, 0x000000C040C00000ULL,
		0x0000030203000000ULL, 0x0000070507000000ULL, 0x00000E0A0E000000ULL, 0x00001C141C000000ULL,
		0x0000382838000000ULL, 0x0000705070000000ULL, 0x0000E0A0E0000000ULL, 0x0000C040C0000000ULL,
		0x0003020300000000ULL, 0x0007050700000000ULL, 0x000E0A0E00000000ULL, 0x001C141C00000000ULL,
		0x0038283800000000ULL, 0x0070507000000000ULL, 0x00E0A0E000000000ULL, 0x00C040C000000000ULL,
		0x0302030000000000ULL, 0x0705070000000000ULL, 0x0E0A0E0000000000ULL, 0x1C141C0000000000ULL,
		0x3828380000000000ULL, 0x7050700000000000ULL, 0xE0A0E00000000000ULL, 0xC040C00000000000ULL,
		0x0203000000000000ULL, 0x0507000000000000ULL, 0x0A0E000000000000ULL, 0x141C000000000000ULL,
		0x2838000000000000ULL, 0x5070000000000000ULL, 0xA0E0000000000000ULL, 0x40C0000000000000ULL,
	};

	const static int pieceToBBIndex(const pieces& p) {
		switch (p) {
		case pieces::PAWN: return 2;
		case pieces::KNIGHT: return 3;
		case pieces::BISHOP: return 4;
		case pieces::QUEEN: return 5;
		case pieces::KING: return 6;
		case pieces::ROOK: return 7;
		default: return -1;
		}
	}
	const static int colorToBBIndex(const colors& color) {
		switch (color) {
		case colors::WHITE: return 0;
		case colors::BLACK: return 1;
		default: return -1;
		}
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Converts a column and row to an index in the piecePos array
	static int index(int col, int row) {
		return row * 8 + col;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Returns a reference to the piece at the given column and row
	Piece& at(int col, int row) {
		return board[index(col, row)];
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Returns a const reference to the piece at the given column and row
	const Piece& at(int col, int row) const {
		return board[index(col, row)];
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	bool canPickUp(int col, int row) const {
		if (promotionPending || gameOver) return false;
		const Piece& p = at(col, row);
		return (!p.isEmpty() && p.currColor == sideToMove);
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	static bool onBoard(int col, int row) {
		return col >= 0 && col < 8 && row >= 0 && row < 8;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Plays the move on a copy of the board and checks that the mover's own king isn't attacked afterwards.
	// Shared by isMoveAllowed and generateMoves, so both use the same legality rule.
	bool leavesKingSafe(int fromCol, int fromRow, int toCol, int toRow) const {
		colors opp = (sideToMove == colors::WHITE) ? colors::BLACK : colors::WHITE;
		uint64_t occ = BitBoards[0] | BitBoards[1];
		uint64_t enemyOcc = BitBoards[colorToBBIndex(opp)];

		occ ^= (1ULL << index(fromCol, fromRow));
		occ |= (1ULL << index(toCol, toRow));
		enemyOcc &= ~(1ULL << index(toCol, toRow));
		if ((at(fromCol, fromRow).currPiece == pieces::PAWN) && (at(toCol, toRow).currPiece == pieces::NONE) && std::abs(toCol - fromCol) == 1) {
			enemyOcc ^= (1ULL << index(toCol, fromRow));
			occ ^= (1ULL << index(toCol, fromRow));
		}
		if (at(fromCol, fromRow).currPiece == pieces::KING) return !isSquareAttacked(occ, enemyOcc, toCol, toRow, opp);
		unsigned long idx = 0;
		#if defined(_MSC_VER)
		_BitScanForward64(&idx, (BitBoards[pieceToBBIndex(pieces::KING)] & BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)]));
		#elif defined(__GNUC__) || defined(__clang__)
		idx = static_cast<unsigned long>(__builtin_ctzll((BitBoards[pieceToBBIndex(pieces::KING)] & BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)])));
		#else 
			#error "Unsupported Compiler"
		#endif
		return !isSquareAttacked(occ, enemyOcc, idx % 8, idx / 8, opp);
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	/* Checks if particular piece is allowed to move */
	//
	// Validates that the piece lands on the board, on opposite color, or no color.
	// Then, checks if en passant so board is updated correctly before validating move.
	// Creates a copy of the current instance of the board (Board copy = *this), and moves
	// the piece on the copy (removing en passant pawn if it was en passant), and 
	// calls the move check depending on which piece is selected.
	// Returns true if move allowed, false if not.
	bool isMoveAllowed(int fromCol, int fromRow, int toCol, int toRow) const {
		if (fromCol == toCol && fromRow == toRow) return false;
		const Piece& from = at(fromCol, fromRow);
		const Piece& to = at(toCol, toRow);
		if (from.isEmpty() || from.currColor != sideToMove) return false;
		if (to.currColor == from.currColor) return false;

		// 1. Cheap: can this piece move like that at all?
		bool patternOk = false;
		switch (from.currPiece) {
			case pieces::ROOK:   patternOk = rookMoveCheck(fromCol, fromRow, toCol, toRow);   break;
			case pieces::KNIGHT: patternOk = knightMoveCheck(fromCol, fromRow, toCol, toRow); break;
			case pieces::BISHOP: patternOk = bishopMoveCheck(fromCol, fromRow, toCol, toRow); break;
			case pieces::KING:   patternOk = kingMoveCheck(fromCol, fromRow, toCol, toRow);   break;
			case pieces::QUEEN:  patternOk = queenMoveCheck(fromCol, fromRow, toCol, toRow);  break;
			case pieces::PAWN:   patternOk = pawnMoveCheck(fromCol, fromRow, toCol, toRow);   break;
		default: return false;
		}
		if (!patternOk) return false;

		// 2. Expensive: only for moves that passed the pattern check, make sure the king isn't left in check
		if (!leavesKingSafe(fromCol, fromRow, toCol, toRow)) return false;

		return true;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Moves the piece/s to the selected square if (isMoveAllowed)
	// First, checks if move was en passant, if so enPassanted = true,
	// then I check if the last move was a double pawn move (enPassantPossible?)
	// if it was, I set the enPassantCol, and enPassantRow so that pawnMoveCheck
	// returns true when the current pawn is in correct position, and last pawn move
	// was a double. Then get a refrence to the square the piece is moving to, if the
	// piece is capturing another then add it to the respective captured Pieces vector,
	// and re-sort the vector. Update rook flags

	// capturedOut: if given, receives the piece that was taken (left empty if nothing was captured)
	bool movePiece(int fromCol, int fromRow, int toCol, int toRow, Piece* capturedOut = nullptr) {
		if (!isMoveAllowed(fromCol, fromRow, toCol, toRow)) return false;

		moveCount++;
		halfMoveCount++;

		bool enPassanted = at(fromCol, fromRow).currPiece == pieces::PAWN 
						  && (std::abs(toCol - fromCol) == 1) 
						  && (at(toCol, toRow).isEmpty());

		enPassantCol = -1;
		enPassantRow = -1;

		if (at(fromCol, fromRow).currPiece == pieces::PAWN) halfMoveCount = 0;

		if (at(fromCol, fromRow).currPiece == pieces::PAWN && std::abs(fromRow - toRow) == 2) {
			enPassantCol = (fromCol + toCol) / 2;
			enPassantRow = (fromRow + toRow) / 2;
		}
		const Piece& target = at(toCol, toRow);
		if (capturedOut && !target.isEmpty()) *capturedOut = target;

		if (target.currPiece != pieces::NONE) {
			BitBoards[pieceToBBIndex(at(toCol, toRow).currPiece)] ^= (1ULL << index(toCol, toRow));
			BitBoards[colorToBBIndex(at(toCol, toRow).currColor)] ^= (1ULL << index(toCol, toRow));
			halfMoveCount = 0;
		}

		updateRookFlags(fromCol, fromRow);
		updateRookFlags(toCol, toRow);

		bool isCastle = at(fromCol, fromRow).currPiece == pieces::KING
			&& std::abs(toCol - fromCol) == 2;

		if (at(fromCol, fromRow).currPiece == pieces::KING) {
			if (at(fromCol, fromRow).currColor == colors::WHITE) wKingMoved = true;
			else                                                 bKingMoved = true;
		}

		BitBoards[pieceToBBIndex(at(fromCol, fromRow).currPiece)] ^= (1ULL << index(fromCol, fromRow) | (1ULL << index(toCol, toRow)));
		BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)] ^= (1ULL << index(fromCol, fromRow) | (1ULL << index(toCol, toRow)));

		at(toCol, toRow) = at(fromCol, fromRow); // Move piece
		at(fromCol, fromRow) = Piece{};


		if (enPassanted) {                       // remove the captured pawn from beside the destination
			if (capturedOut) *capturedOut = at(toCol, fromRow);
			BitBoards[2] ^= (1ULL << index(toCol, fromRow));
			BitBoards[colorToBBIndex(at(toCol, fromRow).currColor)] ^= (uint64_t(1) << index(toCol, fromRow));
			at(toCol, fromRow) = Piece{};
		}

		if (isCastle) {                          // Bring the rook across
			int dir = (toCol > fromCol) ? 1 : -1;
			int rookFrom = (dir > 0) ? 7 : 0;
			int rookTo = toCol - dir;
			BitBoards[7] ^= (1ULL << (rookFrom + toRow * 8)) | (1ULL << index(rookTo, toRow));
			BitBoards[colorToBBIndex(at(rookFrom, fromRow).currColor)] ^= (1ULL << index(rookFrom, toRow)) | ((1ULL << index(rookTo, toRow)));
			at(rookTo, toRow) = at(rookFrom, toRow);
			at(rookFrom, toRow) = Piece{};
		}

		sideToMove = (sideToMove == colors::WHITE) ? colors::BLACK : colors::WHITE;

		if ((at(toCol, toRow).currPiece == pieces::PAWN && at(toCol, toRow).currColor == colors::WHITE && toRow == 7)
		 || (at(toCol, toRow).currPiece == pieces::PAWN && at(toCol, toRow).currColor == colors::BLACK && toRow == 0))
		{
			promotionPending = true;
			promoCol = toCol;
			promoRow = toRow;
			halfMoveCount = 0;
		}

		updateGameState();
		return true;

	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Returns true if ANY piece attacks the given square
	bool isSquareAttacked(const uint64_t& occ, const uint64_t& enemies, int col, int row, const colors& enemy) const {
		if ((knightAttacks[(col + row * 8)] & enemies & BitBoards[3]) != 0) return true;
		if ((kingAttacks[(col + row * 8)] & enemies & BitBoards[6]) != 0) return true;

		if ((MagicBitBoards::magicRook((occ), col + row * 8) & (BitBoards[7] | BitBoards[5]) & enemies) != 0) return true;
		if ((MagicBitBoards::magicBishop((occ), col + row * 8) & (BitBoards[4] | BitBoards[5]) & enemies) != 0) return true;
		
		int shift = (enemy == colors::BLACK) ? 1 : -1;
		uint64_t pRow = 0x00000000000000FF;
		uint64_t pawnAttacks = (1ULL << ((col + 1) + ((row + shift) * 8))) | (1ULL << ((col - 1) + ((row + shift) * 8)));
		pawnAttacks &= (pRow << ((row + shift) * 8));
		if ((pawnAttacks & BitBoards[2] & enemies) != 0) return true;

		return false;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Returns true when the king is in check
	bool isInCheck(const colors& side) const {
		colors opp = ((side == colors::WHITE) ? colors::BLACK : colors::WHITE);
		unsigned long idx = 0;
		#if defined(_MSC_VER)
		_BitScanForward64(&idx, (BitBoards[6] & BitBoards[colorToBBIndex(side)]));
		#elif defined(__GNUC__) || defined(__clang__)
		idx = static_cast<unsigned long>(__builtin_ctzll((BitBoards[6] & BitBoards[colorToBBIndex(side)])));
		#else 
			#error "Unsupported Compiler"
		#endif
		return isSquareAttacked((BitBoards[0] | BitBoards[1]), BitBoards[colorToBBIndex(opp)], idx % 8, idx / 8, opp);
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	const void wipeBitBoards() {
		BitBoards[0] = 0;
		BitBoards[1] = 0;
		BitBoards[2] = 0;
		BitBoards[3] = 0;
		BitBoards[4] = 0;
		BitBoards[5] = 0;
		BitBoards[6] = 0;
		BitBoards[7] = 0;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Scans through each index in the board, and checks if the piece is allowed to move there,
	// if so add Move<int col, int row> to a list. 
	// Returns the list of possible moves for a any single piece.
	void generateMoves(int col, int row, std::vector<Move>& out) const {
		const Piece& p = at(col, row);
		if (p.isEmpty() || p.currColor != sideToMove) return;
		const colors us = p.currColor;

		// Adds the move if it doesn't leave our own king in check
		auto add = [&](int toCol, int toRow) {
			if (!leavesKingSafe(col, row, toCol, toRow)) return;
			Move m;
			m.col = toCol;   // set fields by name: Move's members are declared row first, then col
			m.row = toRow;
			out.push_back(m);
			};

		auto addAttSquares = [&](uint64_t attSquares) {
			
			while (attSquares != 0) {
				unsigned long count = 0;
				#if defined(_MSC_VER)
				_BitScanForward64(&count, attSquares);
				add(count % 8, count / 8);
				attSquares &= (attSquares - 1);
				#elif defined(__GNUC__) || defined(__clang__)
				count = static_cast<unsigned long>(__builtin_ctzll(attSquares));
				add(count % 8, count / 8);
				attSquares &= (attSquares - 1);
				#else 
					#error "Unsupported Compiler"
				#endif
			}
		};

		uint64_t attSquares;
		switch (p.currPiece) {
		case pieces::KNIGHT:
			attSquares = (knightAttacks[col + row * 8] & ~BitBoards[colorToBBIndex(at(col, row).currColor)]);
			addAttSquares(attSquares);
			break;

		case pieces::KING: {
			attSquares = (kingAttacks[col + row * 8] & ~BitBoards[colorToBBIndex(at(col, row).currColor)]);
			addAttSquares(attSquares);
			// Castling. canCastle checks the moved flags, the empty squares, and that none
			// of the king's squares are attacked.
			if (col == 4) {
				if (canCastle(col, row, 6)) add(6, row);
				if (canCastle(col, row, 2)) add(2, row);
			}
			break;
		}
		case pieces::ROOK: {
			attSquares = (MagicBitBoards::magicRook((BitBoards[0] | BitBoards[1]), (col + (row * 8))) & ~(BitBoards[colorToBBIndex(at(col, row).currColor)]));
			addAttSquares(attSquares);
			break;
		}
		case pieces::BISHOP: {
			attSquares = (MagicBitBoards::magicBishop((BitBoards[0] | BitBoards[1]), (col + (row * 8))) & ~(BitBoards[colorToBBIndex(at(col, row).currColor)]));
			int count = 0;
			addAttSquares(attSquares);
			break;
		}
		case pieces::QUEEN:{
			uint64_t attSquares = (MagicBitBoards::magicQueen((BitBoards[0] | BitBoards[1]), (col + (row * 8))) & ~(BitBoards[colorToBBIndex(at(col, row).currColor)]));
			addAttSquares(attSquares);
			break;
		}
		case pieces::PAWN: {
			int dir = (us == colors::WHITE) ? 1 : -1;   // White moves up the rows
			int startRow = (us == colors::WHITE) ? 1 : 6;
			int one = row + dir;

			// Pushes: one square, then two from the start row if both squares are empty
			if (onBoard(col, one) && at(col, one).isEmpty()) {
				add(col, one);
				int two = row + 2 * dir;
				if (row == startRow && at(col, two).isEmpty()) add(col, two);
			}
			// Diagonal captures, including en passant
			for (int dc : { -1, 1 }) {
				int c = col + dc;
				if (!onBoard(c, one)) continue;
				const Piece& target = at(c, one);
				if (!target.isEmpty() && target.currColor != us)                      add(c, one);
				else if (target.isEmpty() && c == enPassantCol && one == enPassantRow) add(c, one);
			}
			break;
		}
		default: break;
		}
	}
	// --------------------------------------------------------------------------------------------
	// ********************************************************************************************
	// MoveChecks return true if the move's pattern is valid (not taking special conditions into consideration)
	bool knightMoveCheck(int fromCol, int fromRow, int toCol, int toRow) const {
		return (((knightAttacks[(fromCol + (fromRow * 8))] & ~BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)]) >> (toCol + (toRow * 8)) & 1) == 1);
	}
	// ********************************************************************************************
	// If the ((magic bitboard >> index) & 1) != 1, return false (not an attackable square) otherwise true
	bool bishopMoveCheck(int fromCol, int fromRow, int toCol, int toRow) const {
		return (((((MagicBitBoards::magicBishop((BitBoards[0] | BitBoards[1]), (fromCol + (fromRow * 8)))) & 
				(~BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)])) >> (toCol + toRow * 8)) & 1) == 1);
	}
	// ********************************************************************************************
	bool rookMoveCheck(int fromCol, int fromRow, int toCol, int toRow) const {
		return (((((MagicBitBoards::magicRook((BitBoards[0] | BitBoards[1]), (fromCol + (fromRow * 8)))) & 
				(~BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)])) >> (toCol + toRow * 8)) & 1) == 1);
	}
	// ********************************************************************************************
	bool queenMoveCheck(int fromCol, int fromRow, int toCol, int toRow) const {
		return (((((MagicBitBoards::magicQueen((BitBoards[0] | BitBoards[1]), (fromCol + (fromRow * 8)))) & 
				(~BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)])) >> (toCol + toRow * 8)) & 1) == 1);
	}
	// ********************************************************************************************
	bool kingMoveCheck(int fromCol, int fromRow, int toCol, int toRow) const {
		if (((fromRow == 0) || (fromRow == 7)) && (fromCol == 4) && (std::abs(fromCol - toCol) == 2)) return true;
		return (((kingAttacks[(fromCol + (fromRow * 8))] & ~BitBoards[colorToBBIndex(at(fromCol, fromRow).currColor)]) >> (toCol + (toRow * 8)) & 1) == 1);
	}
    // ********************************************************************************************
	bool pawnMoveCheck(int fromCol, int fromRow, int toCol, int toRow) const {
		uint64_t occupied = BitBoards[0] | BitBoards[1];

		if ((fromCol == toCol) && (((1ULL << (toCol + toRow * 8)) & occupied) != 0)) return false;
		if (fromRow == 6 && toRow == 4 && ((1ULL << (toCol + ((toRow + 1) * 8))) & occupied)) return false;

		if ((fromCol == toCol) && ((toRow - fromRow == 1) || (fromRow - toRow == 1))) return true;
		else if (fromRow == 1 && toRow == 3 && ((1ULL << (toCol + ((toRow - 1) * 8))) & occupied)) return false;
		else if (fromRow == 6 && toRow == 4 && ((1ULL << (toCol + ((toRow + 1) * 8))) & occupied)) return false;
		else if ((fromRow == 1 || fromRow == 6) && (fromCol == toCol && std::abs(toRow - fromRow) == 2)) return true;

		const Piece& fromP = at(fromCol, fromRow);
		const Piece& toP = at(toCol, toRow);

		if (std::abs(fromCol - toCol) != 1) return false;
		if (((((BitBoards[(colorToBBIndex(fromP.currColor) == 0 ? 1 : 0)] & BitBoards[2]) >> (toCol + (fromRow * 8))) & 1ULL) == 1) && (toCol == enPassantCol && toRow == enPassantRow)) return true;
		if (pieceToBBIndex(toP.currPiece) == -1 || colorToBBIndex(toP.currColor) == -1) return false;
		if ((((((BitBoards[(colorToBBIndex(fromP.currColor) == 0 ? 1 : 0)]) & (BitBoards[pieceToBBIndex(toP.currPiece)])) >> (toCol + (toRow * 8))) & 1) == 1) && (std::abs(toRow - fromRow) == 1)) return true;
		return false;
	}
	// ********************************************************************************************
	// --------------------------------------------------------------------------------------------
	// Returns true if only two kings are left on the board (Draw)
	bool justTwoKings() {
		uint64_t kings = BitBoards[colorToBBIndex(colors::WHITE)] & BitBoards[colorToBBIndex(colors::BLACK)] ^ BitBoards[6];
		return (kings == 0) ? true : false;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	bool canCastle(int kingCol, int row, int toCol) const {
		colors us = at(kingCol, row).currColor;
		colors them = (us == colors::WHITE) ? colors::BLACK : colors::WHITE;
		int dir = (toCol > kingCol) ? 1 : -1;
		int rookCol = (dir > 0) ? 7 : 0;

		if (us == colors::WHITE ? wKingMoved : bKingMoved) return false;
		if (rookHasMoved(us, rookCol)) return false;

		const Piece& rook = at(rookCol, row);
		if (rook.currPiece != pieces::ROOK || rook.currColor != us) return false;

		// Every square between king and rook must be empty
		for (int c = kingCol + dir; c != rookCol; c += dir)
			if (!at(c, row).isEmpty()) return false;

		// King can't castle out of, through, or into check
		for (int c = kingCol; c != toCol + dir; c += dir)
			if (isSquareAttacked((BitBoards[0] | BitBoards[1]), BitBoards[colorToBBIndex(them)], c, row, them)) return false;

		return true;
	}
	// --------------------------------------------------------------------------------------------
    // --------------------------------------------------------------------------------------------
    // Triple file pawn mask for detecting passed pawns / attackers
	static constexpr uint64_t getPawnMask(int col, int row) {
		uint64_t inFront = 0x007E7E7E7E7E7E00ULL << uint64_t(row * 8);
		uint64_t fileMask = 0x0101010101010101ULL << uint64_t(col);
		uint64_t tripleFile = 0;
		if (col > 0 && col < 7) {
			tripleFile = (fileMask | (fileMask >> 1ULL) | (fileMask << 1ULL));
		}
		else if (col == 0) {
			tripleFile = fileMask | (fileMask << 1ULL);
		}
		else {
			tripleFile = fileMask | (fileMask >> 1ULL);
		}
		return (tripleFile & inFront);
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	void promote(pieces choice) {
		if (!promotionPending) return;
		BitBoards[2] ^= (1ULL << index(promoCol, promoRow));
		at(promoCol, promoRow).currPiece = choice;
		BitBoards[pieceToBBIndex(at(promoCol, promoRow).currPiece)] ^= (1ULL << index(promoCol, promoRow));
		promotionPending = false;
		updateGameState();
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Rook flags are updated when any piece has a valid move to the square the rook is on, or away
	// from the square a rook is on. This covers rooks moving, and another piece capturing a rook.
	const void updateRookFlags(int col, int row) {
		if (row == 0 && col == 0) wRook0Moved = true;  // a1: White queenside rook
		if (row == 0 && col == 7) wRook7Moved = true;  // h1: White kingside rook
		if (row == 7 && col == 0) bRook0Moved = true;  // a8: Black queenside rook
		if (row == 7 && col == 7) bRook7Moved = true;  // h8: Black kingside rook
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	bool rookHasMoved(colors side, int rookCol) const {
		if (side == colors::WHITE) return rookCol == 0 ? wRook0Moved : wRook7Moved;
		return rookCol == 0 ? bRook0Moved : bRook7Moved;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// True as soon as one legal move is found; no need to count them all
	bool hasAnyLegalMove() const {
		std::vector<Move> moves;
		moves.reserve(32);
		for (int r = 0; r < 8; r++) {
			for (int c = 0; c < 8; c++) {
				if (at(c, r).currColor != sideToMove) continue;
				generateMoves(c, r, moves);
				if (!moves.empty()) return true;
			}
		}
		return false;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	void updateGameState() {
		bool inCheck = isInCheck(sideToMove);
		if (!hasAnyLegalMove()) {
			currentGameState = inCheck ? states::CHECKMATE : states::DRAW;
			gameOver = true;
			return;
		}
		else {
			currentGameState = inCheck ? states::CHECK : states::NORMAL;
			gameOver = false;
		}
		if (halfMoveCount >= 100) { // 50-move rule
			currentGameState = states::DRAW;
			gameOver = true; 
			return; 
		}
		if (justTwoKings()) {
			currentGameState = states::DRAW;
			gameOver = true;
		}
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	static int pieceValue(pieces p) {
		switch (p) {
		case pieces::QUEEN:  return 9;
		case pieces::ROOK:   return 5;
		case pieces::BISHOP: return 3;
		case pieces::KNIGHT: return 3;
		case pieces::PAWN:   return 1;
		default:             return 0;
		}
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	// Sorts both capture lists from highest to lowest value
	void sortCapturedPieces(std::vector<Piece>& white, std::vector<Piece>& black) {

		auto higherFirst = [](const Piece& a, const Piece& b) {
			int va = pieceValue(a.currPiece);
			int vb = pieceValue(b.currPiece);
			if (va != vb) return va > vb;
			return a.currPiece > b.currPiece;
			};

		std::sort(white.begin(), white.end(), higherFirst);
		std::sort(black.begin(), black.end(), higherFirst);
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	bool findMove(const std::vector<Move>& moves, int col, int row) const {
		for (auto it : moves) {
			if (it.col != col || it.row != row) continue;
			else {
				return true;
			}
		}
		return false;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	int stateToIndex() const {
		if (currentGameState == states::DRAW) return 6;

		int side = (sideToMove == colors::BLACK) ? 1 : 0;
		int state = (currentGameState == states::CHECK) ? 2
			: (currentGameState == states::CHECKMATE) ? 4
			: 0;
		return side + state;
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	void displayBitBoard(Piece& pos) {
		std::cout << "BitBoard: " << std::endl;
		for (int shift = 56; shift >= 0; shift -= 8) {
			std::cout << std::bitset<8>((BitBoards[pieceToBBIndex(pos.currPiece)] & BitBoards[colorToBBIndex(pos.currColor)]) >> shift) << (shift > 0 ? "\n" : "  ");
		}

		std::cout << '\n';
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
	static std::string squareName(int sq) {
		return { char('a' + sq % 8), char('1' + sq / 8) };
	}

	const void FENdecoder(std::string FEN) {
		int i = 0;
		wipeBitBoards();
		for (auto check : FEN) {
			switch (check) {

			case 'r':
				board[i].currColor = colors::BLACK;
				board[i].currPiece = pieces::ROOK;
				BitBoards[7] |= 1ULL << i;
				BitBoards[1] |= 1ULL << i;
				i++;
				break;

			case 'n':
				board[i].currColor = colors::BLACK;
				board[i].currPiece = pieces::KNIGHT;
				BitBoards[3] |= 1ULL << i;
				BitBoards[1] |= 1ULL << i;
				i++;
				break;

			case 'b':
				board[i].currColor = colors::BLACK;
				board[i].currPiece = pieces::BISHOP;
				BitBoards[4] |= 1ULL << i;
				BitBoards[1] |= 1ULL << i;
				i++;
				break;

			case 'q':
				board[i].currColor = colors::BLACK;
				board[i].currPiece = pieces::QUEEN;
				BitBoards[5] |= 1ULL << i;
				BitBoards[1] |= 1ULL << i;
				i++;
				break;

			case 'k':
				board[i].currColor = colors::BLACK;
				board[i].currPiece = pieces::KING;
				BitBoards[6] |= 1ULL << i;
				BitBoards[1] |= 1ULL << i;
				i++;
				break;

			case 'p':
				board[i].currColor = colors::BLACK;
				board[i].currPiece = pieces::PAWN;
				BitBoards[2] |= 1ULL << i;
				BitBoards[1] |= 1ULL << i;
				i++;
				break;

			case 'R':
				board[i].currColor = colors::WHITE;
				board[i].currPiece = pieces::ROOK;
				BitBoards[0] |= 1ULL << i;
				BitBoards[7] |= 1ULL << i;
				i++;
				break;

			case 'N':
				board[i].currColor = colors::WHITE;
				board[i].currPiece = pieces::KNIGHT;
				BitBoards[0] |= 1ULL << i;
				BitBoards[3] |= 1ULL << i;
				i++;
				break;

			case 'B':
				board[i].currColor = colors::WHITE;
				board[i].currPiece = pieces::BISHOP;
				BitBoards[0] |= 1ULL << i;
				BitBoards[4] |= 1ULL << i;
				i++;
				break;

			case 'Q':
				board[i].currColor = colors::WHITE;
				board[i].currPiece = pieces::QUEEN;
				BitBoards[0] |= 1ULL << i;
				BitBoards[5] |= 1ULL << i;
				i++;
				break;

			case 'K':
				board[i].currColor = colors::WHITE;
				board[i].currPiece = pieces::KING;
				BitBoards[0] |= 1ULL << i;
				BitBoards[6] |= 1ULL << i;
				i++;
				break;

			case 'P':
				board[i].currColor = colors::WHITE;
				board[i].currPiece = pieces::PAWN;
				BitBoards[0] |= 1ULL << i;
				BitBoards[2] |= 1ULL << i;
				i++;
				break;

			case '/':
				break;

			default:
				if (check >= '1' && check <= '8') {
					int emptySquares = check - '0';
					for (int n = 0; n < emptySquares; n++) {
						board[i].currColor = colors::NONE;
						board[i].currPiece = pieces::NONE;
						i++;
					}
				}
				break;
			}
			
		}
	}
	// --------------------------------------------------------------------------------------------
	// --------------------------------------------------------------------------------------------
};