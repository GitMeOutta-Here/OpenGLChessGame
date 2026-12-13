#include "ChessBoard.h"
#include "ChessEngine.h"
#include "magicBitBoards.h"

#include <iostream>
#include <chrono>

const std::string positions[] = {
			"8/8/8/8/8/8/8/8 w - - 0 1",
			"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
			"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
			"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
			"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
			"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
			"rrrrrrrr/r6r/r6r/r6r/r6r/r6r/r6r/rrrrrrrr w - - 0 1",
};

static MagicBitBoards magic;
Engine engine;

static std::string toEngineFEN(const std::string& standardFEN);

int main() {
	ChessBoard board;
	magic.createTheMagic();
	magic.findTheMagic();

	board.FENdecoder(toEngineFEN(positions[2]));

	auto start = std::chrono::steady_clock::now();
	std::cout << "Depth 1: " << engine.perft(1, board) << " positions" << std::endl;
	auto end = std::chrono::steady_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
	std::cout << "Elapsed time: " << duration.count() / 1000 << " ms\n";

	auto start2 = std::chrono::steady_clock::now();
	std::cout << "Depth 2: " << engine.perft(2, board) << " positions" << std::endl;
	auto end2 = std::chrono::steady_clock::now();
	auto duration2 = std::chrono::duration_cast<std::chrono::microseconds>(end2 - start2);
	std::cout << "Elapsed time: " << duration2.count() / 1000 << " ms\n";

	auto start3 = std::chrono::steady_clock::now();
	std::cout << "Depth 3: " << engine.perft(3, board) << " positions" << std::endl;
	auto end3 = std::chrono::steady_clock::now();
	auto duration3 = std::chrono::duration_cast<std::chrono::microseconds>(end3 - start3);
	std::cout << "Elapsed time: " << duration3.count() / 1000 << " ms\n";

	auto start4 = std::chrono::steady_clock::now();
	std::cout << "Depth 4: " << engine.perft(4, board) << " positions" << std::endl;
	auto end4 = std::chrono::steady_clock::now();
	auto duration4 = std::chrono::duration_cast<std::chrono::microseconds>(end4 - start4);
	std::cout << "Elapsed time: " << duration4.count() / 1000 << " ms\n";

	auto start5 = std::chrono::steady_clock::now();
	std::cout << "Depth 5: " << engine.perft(5, board) << " positions" << std::endl;
	auto end5 = std::chrono::steady_clock::now();
	auto duration5 = std::chrono::duration_cast<std::chrono::microseconds>(end5 - start5);
	std::cout << "Elapsed time: " << duration5.count() / 1000 << " ms\n";

	auto start6 = std::chrono::steady_clock::now();
	std::cout << "Depth 6: " << engine.perft(6, board) << " positions" << std::endl;
	auto end6 = std::chrono::steady_clock::now();
	auto duration6 = std::chrono::duration_cast<std::chrono::microseconds>(end6 - start6);
	std::cout << "Elapsed time: " << duration6.count() / 1000 << " ms\n";

	return 0;
}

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