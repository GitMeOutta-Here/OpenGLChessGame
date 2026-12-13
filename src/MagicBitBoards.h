#pragma once
#include <iostream>

class MagicBitBoards {

	struct SMagic {
		uint64_t* ptr;  // pointer to attack_table for each particular square
		uint64_t mask;  // to mask relevant squares of both lines (no outer squares)
		uint64_t magic; // magic 64-bit factor
		int shift; // shift right
	};

	// Where the magic happens
	static inline SMagic bishopMagics[64]; // 32B * 64 = 2.048Kb
	static inline SMagic rookMagics[64];   // Total = 2(2.048) = 4.069Kb

	// ###########################M###A####A#####A##G########I########C#################################################################################################################
	// Magic numbers for generating array indeces (TOTAL SIZE OF MAGICS/MAGICNUMS) == 128-64bit Unsigned Ints + 4.096Kb = 5.120Kb ---> 861.184Kb --> Roughly 0.48% the size!
	// (This is ~6-10x faster than my previous lookup method for any legal position for a rook, queen, or bishop.) It should help a lot in allowing the bot to search deeper.

	static constexpr uint64_t RMagicNums[64] = {
		0x8a80019040008020ULL,0xc0002000c01000ULL,  0x1280200280081000ULL,0x2080100204080080ULL,0x1200082010040200ULL,0x2900082300063c00ULL,0x280020008800100ULL, 0x4200010400304082ULL,
		0x8000802040008000ULL,0x2020802000904000ULL,0x9208802000801004ULL,0x4004800800100080ULL,0x1202804800040080ULL,0x1000900020400ULL,   0x1081000401000200ULL,0x3420800100004080ULL,
		0x2218000804000ULL,   0x4420820042050420ULL,0x402020010208040ULL, 0x2042250009100100ULL,0x608081800c000800ULL,0x1010008040002ULL,   0x2041010100020004ULL,0x2000020004004081ULL,
		0x4040008280004420ULL,0x1000400040201000ULL,0x8000200080100083ULL,0x1010100080080080ULL,0x3040050100100800ULL,0x410a01c200100804ULL,0x20a004200012408ULL, 0x504040200004081ULL,
		0xb0c0400080800021ULL,0x4410002012400040ULL,0x20100080802000ULL,  0x800800800801000ULL, 0xc4800801802400ULL,  0x8201402008011004ULL,0x6004801a4002210ULL, 0x52842000094ULL,
		0x20400080308000ULL,  0x281446010034000ULL, 0x20001041010028ULL,  0x80020091402a0020ULL,0x102006050060008ULL, 0x3a02000810020005ULL,0x20128040050ULL,     0x5001404084020001ULL,
		0x401054a60800100ULL, 0x400200080400880ULL, 0x4108200045001100ULL,0x2000080080100080ULL,0x480040080080080ULL, 0x40080020080ULL,     0x400011002080400ULL, 0x4400104484090200ULL,
		0x204080110202ULL,    0x40030020421083ULL,  0x28402001510029ULL,  0x41000420081001ULL,  0x202001008042182ULL, 0x4002000810840102ULL,0x9080201209024ULL,   0x104004028100a4caULL,
	};
	// ###########################M###A####A#####A##G########I########C#################################################################################################################
	static constexpr uint64_t BMagicNums[64] = {
		0x1010441118002100ULL,0x40102c00e400c044ULL,0x210211604300001ULL, 0x4040088040800ULL,   0x80c4042028040088ULL,0x12010420404000ULL,  0x8084022824844024ULL,0x1006030404848400ULL,
		0x220081021480120ULL, 0x40880810200ULL,     0x8000b01420524008ULL,0x400080845002034ULL, 0x608811040000020ULL, 0x1000a4110410014ULL, 0x40004008208e000ULL, 0x2621411280b00800ULL,
		0x21204051141014c0ULL,0xa121020401020208ULL,0x2028001108050410ULL,0x4004200802002200ULL,0x204002822081801ULL, 0x8008400180504000ULL,0x2801004608211480ULL,0x42000040420810ULL,
		0x18410c020200144ULL, 0x1081205010024200ULL,0x400404414041080ULL, 0x44040020410200ULL,  0x1010000104010ULL,   0x1008a0100880408ULL, 0x100103c80a0a1001ULL,0xd488888202020080ULL,
		0xa00202c004a24800ULL,0xa008240520100104ULL,0x804004821240020ULL, 0x40840400280120ULL,  0x20420400220090ULL,  0x6010100040508040ULL,0x2004410a00040080ULL,0x2001004100008c08ULL,
		0x8420804802018ULL,   0x4008288001012ULL,   0x246020202000104ULL, 0x20952018020108ULL,  0x2000080104002044ULL,0x40083881000020ULL,  0x5c40880850c0404ULL, 0x31024c281010082ULL,
		0x901009820481100ULL, 0xa8400d8040048ULL,   0x2280484404044400ULL,0x2000002042020200ULL,0x14025020484102ULL,  0x902001810080ULL,    0x10400902008a0080ULL,0x822080504018a04ULL,
		0x8000402088201040ULL,0x800004208110840ULL, 0x404046080440ULL,    0x5160000840400ULL,   0x810c00240282a00ULL, 0xaf0020a032024604ULL,0x8800841102080110ULL,0x44040428020110ULL,
	};
	// ###########################M###A####A#####A##G########I########C#################################################################################################################

	// ##################################################################### //
	// ********************************************************************* //
	// All possible blocker position bitBoards (used for instant magic lookup)
	static inline uint64_t rookBlockers[102400]; // 102400 * 8B = 819.2Kb
	static inline uint64_t bishopBlockers[5248]; // 5428 * 8B = 41.984Kb    ->   Total = 861.184Kb
	// ********************************************************************* //
	// ##################################################################### //

public:

	// Creates and returns the list of indices that are set to 1 in the mask
	std::vector<int> countIndeces(const uint64_t& movementMask) {
		std::vector<int> moveSquareIndeces;
		for (int i = 0; i < 64; i++) {
			if (((movementMask >> i) & 1ULL) == 1) {
				moveSquareIndeces.push_back(i);
			}
		}
		return moveSquareIndeces;
	}

	std::vector<uint64_t> createAllBlockerBitBoards(uint64_t& movementMask) {
		std::vector<int> moveSquareIndeces = countIndeces(movementMask);
		std::vector<uint64_t> allBoards = {};

		// Calculate the total number of different bitboards (every possible arrangement of pieces per mask)
		int numPatterns = 1 << moveSquareIndeces.size(); // 2^n (At most 4,096 options for a rook placement square & 512 for a bishop.)
		allBoards.resize(numPatterns);

		for (int patternIndex = 0; patternIndex < numPatterns; patternIndex++) {
			for (int bitIndex = 0; bitIndex < moveSquareIndeces.size(); bitIndex++) {

				int bit = (patternIndex >> bitIndex) & 1;
				allBoards[patternIndex] |= uint64_t(bit) << moveSquareIndeces[bitIndex];
			}
		}
		return allBoards;
	}
	// ***********************************************************************************************
	// Slow move generation to create legal move bitBoards for every position on the board
	uint64_t createLegalBishopBitBoard(uint64_t bishopPosBoard, int startSquare) {
		int upRight = startSquare, upLeft = startSquare,
			downRight = startSquare, downLeft = startSquare;

		uint64_t legalBoard = 0;

		while (((upRight % 8) != 7 && (upRight < 56)) && (((bishopPosBoard >> upRight) & 1) == 0)) {
			upRight += 9;
			legalBoard |= (1ULL << upRight);
		}
		while (((upLeft % 8) != 0 && (upLeft < 56)) && (((bishopPosBoard >> upLeft) & 1) == 0)) {
			upLeft += 7;
			legalBoard |= (1ULL << upLeft);
		}
		while (((downRight % 8) != 7 && (downRight > 7)) && (((bishopPosBoard >> downRight) & 1) == 0)) {
			downRight -= 7;
			legalBoard |= (1ULL << downRight);
		}
		while (((downLeft % 8) != 0 && (downLeft > 7)) && (((bishopPosBoard >> downLeft) & 1) == 0)) {
			downLeft -= 9;
			legalBoard |= (1ULL << downLeft);
		}

		return legalBoard;
	}
	// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
	// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
	uint64_t createLegalRookBitBoard(uint64_t rookPosBoard, int startSquare) {
		int left = startSquare, right = startSquare,
			up = startSquare, down = startSquare;
		uint64_t legalBoard = 0;

		while (((left % 8) != 0) && (((rookPosBoard >> left) & 1) == 0)) {
			left--;
			legalBoard |= (1ULL << left);
		}
		while (((right % 8) != 7) && (((rookPosBoard >> right) & 1) == 0)) {
			right++;
			legalBoard |= (1ULL << right);
		}
		while ((up < 56) && (((rookPosBoard >> up) & 1) == 0)) {
			up += 8;
			legalBoard |= (1ULL << up);
		}
		while ((down > 7) && (((rookPosBoard >> down) & 1) == 0)) {
			down -= 8;
			legalBoard |= (1ULL << down);
		}

		return legalBoard;
	}
	// ***********************************************************************************************
	// ***********************************************************************************************
	// Fill in the piece occupancy tables
	void findTheMagic() {
		for (int i = 0; i < 64; i++) {
			for (auto b : createAllBlockerBitBoards(rookMagics[i].mask)) {
				uint64_t legalBoard = createLegalRookBitBoard(b, i);
				uint64_t address = (((b *= rookMagics[i].magic) >>= rookMagics[i].shift));
				rookMagics[i].ptr[address] = legalBoard;
			}
		}
		for (int i = 0; i < 64; i++) {
			for (auto b : createAllBlockerBitBoards(bishopMagics[i].mask)) {
				uint64_t legalBoard = createLegalBishopBitBoard(b, i);
				uint64_t address = (((b *= bishopMagics[i].magic) >>= bishopMagics[i].shift));
				bishopMagics[i].ptr[address] = legalBoard;
			}
		}
	}
	// ***********************************************************************************************
	// ***********************************************************************************************
	// Offset is calculated by the number of bits needed for all of a mask's attacker positions. (2^n)
	// So every pointer starts at "index 0" of that attacker positions' LUT: Index into -> pointer + address
	void createTheMagic() {
		int offset = 0;
		for (int i = 0; i < 64; i++) {
			rookMagics[i].mask = getRookMask(i % 8, i / 8);
			rookMagics[i].magic = RMagicNums[i];
			rookMagics[i].ptr = &rookBlockers[offset];
			rookMagics[i].shift = 64 - countIndeces(rookMagics[i].mask).size();

			offset += (1 << countIndeces(rookMagics[i].mask).size());
		}
		offset = 0;
		for (int i = 0; i < 64; i++) {
			bishopMagics[i].mask = getBishopMask(i % 8, i / 8);
			bishopMagics[i].magic = BMagicNums[i];
			bishopMagics[i].ptr = &bishopBlockers[offset];
			bishopMagics[i].shift = 64 - countIndeces(bishopMagics[i].mask).size();

			offset += (1 << countIndeces(bishopMagics[i].mask).size());
		}
	}
	// ***********************************************************************************************
	// ***********************************************************************************************
	// Uses the current boards occupancy along with the pieces' square occupancy to calucate the 
	// corresponding index in the Rook/Bishop LUT using the magic numbers.
	//
	// Each magic number is generated in such a way that when multiplied by the attacker occupancy of
	// the current piece's position and shifted a certain amount, that values lowest n bits will hold
	// the specific index in the piece table that has that position's legal moves.
	// 
	// **Magic functions** -> Calculate offset then locate the corresponding mask in the table
	static inline uint64_t magicRook(uint64_t occupancy, const int& sq) {
		uint64_t* attPtr = rookMagics[sq].ptr;
		occupancy &= rookMagics[sq].mask;
		occupancy *= rookMagics[sq].magic;
		occupancy >>= rookMagics[sq].shift;
		return attPtr[occupancy];
	}
	static inline uint64_t magicBishop(uint64_t occupancy, const int& sq) {
		uint64_t* attPtr = bishopMagics[sq].ptr;
		occupancy &= bishopMagics[sq].mask;
		occupancy *= bishopMagics[sq].magic;
		occupancy >>= bishopMagics[sq].shift;
		return attPtr[occupancy];
	}
	// Not as magical
	static inline uint64_t magicQueen(uint64_t occupancy, const int& sq) {
		return magicBishop(occupancy, sq) | magicRook(occupancy, sq);
 	}
	// ***********************************************************************************************
	// ***********************************************************************************************
	// Helpers: Relevant-Occupancy Masks -> All relevant attacking squares minus the border.
	// (Every extra bit of attacker location information doubles the size of its LUT)
	static constexpr uint64_t getRookMask(int col, int row) {
		uint64_t fileMask = 0x0001010101010100ULL << uint64_t(col);
		uint64_t rankMask = 0x000000000000007EULL << uint64_t(row * 8);
		return ((fileMask | rankMask) & ~(1ULL << (col + row * 8)));
	}
	// Shift by whole ranks: +n = up, -n = down (never wraps across files)
	static constexpr uint64_t shiftRanks(uint64_t bb, int n) {
		return n >= 0 ? bb << (n * 8) : bb >> (-n * 8);
	}
	static constexpr uint64_t getBishopMask(int col, int row) {
		uint64_t /*top-left*/diagonal = shiftRanks(0x8040201008040201ULL, row - col);
		uint64_t /*top-right*/antiDiagonal = shiftRanks(0x0102040810204080ULL, col + row - 7);
		return (diagonal | antiDiagonal) & 0x007E7E7E7E7E7E00ULL & ~(1ULL << (col + row * 8));
	}
	// ***********************************************************************************************
	// ***********************************************************************************************
};