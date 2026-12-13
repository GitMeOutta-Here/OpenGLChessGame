#include "ChessBoard.h"
#include "ChessEngine.h"
#include "magicBitBoards.h"


#include <iostream>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>

static inline MagicBitBoards magic;

// ***********************************************************************************
// FEN-based accuracy + speed test for magicRook / magicBishop
// Needs: magic.createTheMagic() and magic.findTheMagic() to have been called first.
// ***********************************************************************************

// Turns a standard FEN (rank 8 first) into this project's format (rank 1 first)
// and keeps only the piece-placement field, since FENdecoder would read the
// 'b' in "b KQkq" as a black bishop.
static std::string toEngineFEN(const std::string& standardFEN) {
    std::string placement = standardFEN.substr(0, standardFEN.find(' '));

    std::vector<std::string> ranks;
    size_t start = 0, slash;
    while ((slash = placement.find('/', start)) != std::string::npos) {
        ranks.push_back(placement.substr(start, slash - start));
        start = slash + 1;
    }
    ranks.push_back(placement.substr(start));
    std::reverse(ranks.begin(), ranks.end());

    std::string out;
    for (size_t i = 0; i < ranks.size(); i++) {
        if (i > 0) out += '/';
        out += ranks[i];
    }
    return out;
}

static std::string squareName(int sq) {
    return { char('a' + sq % 8), char('1' + sq / 8) };
}

void testMagicAgainstSlow() {
    struct TestPosition { const char* name; const char* fen; };

    // Standard FENs (rank 8 first); toEngineFEN flips them for FENdecoder
    const TestPosition positions[] = {
            { "Empty board",    "8/8/8/8/8/8/8/8 w - - 0 1" },
            { "Start position", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" },
            { "Kiwipete",       "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" },
            { "Rook endgame",   "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1" },
            { "Tactical mess",  "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1" },
            { "Middlegame",     "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8" },
            { "Full edges",     "rrrrrrrr/r6r/r6r/r6r/r6r/r6r/r6r/rrrrrrrr w - - 0 1" },
    };

    const int timingRounds = 20000; // each round = 64 rook + 64 bishop lookups
    const int maxErrorsToShow = 5;
    int totalMismatches = 0;

    for (const auto& pos : positions) {
        ChessBoard board;
        board.FENdecoder(toEngineFEN(pos.fen));
        const uint64_t occupancy = board.BitBoards[0] | board.BitBoards[1];

        std::cout << "\n=== " << pos.name << " ===\n";

        // ---- Accuracy: pretend a rook/bishop stands on every square ----
        int mismatches = 0;
        for (int sq = 0; sq < 64; sq++) {
            // The slow functions expect the piece's own square to be empty
            const uint64_t others = occupancy & ~(1ULL << sq);

            const uint64_t slowR = magic.createLegalRookBitBoard(others, sq);
            const uint64_t fastR = MagicBitBoards::magicRook(occupancy, sq);
            const uint64_t slowB = magic.createLegalBishopBitBoard(others, sq);
            const uint64_t fastB = MagicBitBoards::magicBishop(occupancy, sq);

            if (slowR != fastR) {
                if (mismatches++ < maxErrorsToShow)
                    std::cout << "  ROOK   " << squareName(sq) << ": slow 0x" << std::hex << slowR
                    << "  magic 0x" << fastR << std::dec << '\n';
            }
            if (slowB != fastB) {
                if (mismatches++ < maxErrorsToShow)
                    std::cout << "  BISHOP " << squareName(sq) << ": slow 0x" << std::hex << slowB
                    << "  magic 0x" << fastB << std::dec << '\n';
            }
        }
        totalMismatches += mismatches;
        std::cout << "  Accuracy: " << (128 - mismatches) << " / 128 lookups match\n";

        // ---- Speed ----
        // Reading occupancy through a volatile stops the compiler from
        // working the whole loop out ahead of time.
        volatile uint64_t occupancyV = occupancy;
        uint64_t sink = 0;

        auto t0 = std::chrono::steady_clock::now();
        for (int r = 0; r < timingRounds; r++) {
            const uint64_t occ = occupancyV;
            for (int sq = 0; sq < 64; sq++) {
                const uint64_t others = occ & ~(1ULL << sq);
                sink += magic.createLegalRookBitBoard(others, sq);
                sink += magic.createLegalBishopBitBoard(others, sq);
            }
        }
        auto t1 = std::chrono::steady_clock::now();
        for (int r = 0; r < timingRounds; r++) {
            const uint64_t occ = occupancyV;
            for (int sq = 0; sq < 64; sq++) {
                sink += MagicBitBoards::magicRook(occ, sq);
                sink += MagicBitBoards::magicBishop(occ, sq);
            }
        }
        auto t2 = std::chrono::steady_clock::now();

        const double lookups = double(timingRounds) * 64 * 2;
        const double slowNs = std::chrono::duration<double, std::nano>(t1 - t0).count() / lookups;
        const double fastNs = std::chrono::duration<double, std::nano>(t2 - t1).count() / lookups;

        std::cout << "  Slow:  " << slowNs << " ns per lookup\n"
            << "  Magic: " << fastNs << " ns per lookup"
            << "  (" << slowNs / fastNs << "x faster)\n"
            << "  (checksum " << sink << ")\n";
    }

    std::cout << "\n" << (totalMismatches == 0 ? "ALL LOOKUPS MATCH" : "MISMATCHES FOUND: ")
        << (totalMismatches == 0 ? "" : std::to_string(totalMismatches)) << "\n";
}


int main() {
	magic.createTheMagic();
	magic.findTheMagic();

    testMagicAgainstSlow();

	return 0;
}