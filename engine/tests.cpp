#include "Bitboard.h"
#include "Position.h"
#include <format>
#include <iostream>
#include <string>

namespace {
    int failures = 0;

    void check(bool ok, const std::string& what)
    {
        if (!ok)
        {
            ++failures;
            std::cout << "FAIL: " << what << '\n';
        }
    }

    void testRoundTrip(const std::string& fen)
    {
        Position pos;
        const auto result = pos.loadFEN(fen);
        check(result.has_value(), "load " + fen + (result ? "" : " -> " + result.error()));
        if (!result) return;

        check(pos.isConsistent(), "consistent after loading " + fen);
        const std::string back = pos.toFen();
        check(back == fen, "round trip\n  in : " + fen + "\n  out: " + back);
    }

    void testRejected(const std::string& fen)
    {
        Position pos;
        check(!pos.loadFEN(fen).has_value(), "should reject: " + fen);
    }

    // Like check(), but prints both bitboards in hex when they differ.
    void checkBB(Bitboard got, Bitboard want, const std::string& what)
    {
        check(got == want, std::format("{}\n  got : {:#018x}\n  want: {:#018x}", what, got, want));
    }

    std::string squareName(Square sq)
    {
        return {static_cast<char>('a' + fileOf(sq)), static_cast<char>('1' + rankOf(sq))};
    }

    void testFileAndRankMasks()
    {
        checkBB(fileBB(FILE_A), 0x0101010101010101ULL, "fileBB(FILE_A)");
        checkBB(fileBB(FILE_H), 0x8080808080808080ULL, "fileBB(FILE_H)");
        checkBB(rankBB(RANK_1), 0x00000000000000FFULL, "rankBB(RANK_1)");
        checkBB(rankBB(RANK_8), 0xFF00000000000000ULL, "rankBB(RANK_8)");
    }

    // Regression tests: files and ranks were swapped, the a1-h8 diagonal table
    // was indexed in reverse, and bishopMask kept its own square (| vs - precedence).
    void testSliderMasks()
    {
        checkBB(rookMask(E4),   0x10101010EF101010ULL, "rookMask(E4): file e | rank 4, without e4");
        checkBB(rookMask(A1),   0x01010101010101FEULL, "rookMask(A1)");
        checkBB(bishopMask(B1), 0x0080402010080500ULL, "bishopMask(B1): b1-h7 and a2, without b1");
        checkBB(bishopMask(D4), 0x8041221400142241ULL, "bishopMask(D4)");
        checkBB(bishopMask(H1), 0x0102040810204000ULL, "bishopMask(H1): a8-g2, without h1");
        check(popCount(queenMask(D4)) == 27, "queenMask(D4) has 27 squares");

        for (int i = 0; i < SQUARES_COUNT; ++i)
        {
            const auto sq = static_cast<Square>(i);
            check(popCount(rookMask(sq)) == 14, "rookMask(" + squareName(sq) + ") has 14 squares");
            check(!(bishopMask(sq) & squareBB(sq)), "bishopMask(" + squareName(sq) + ") excludes its own square");
            check(!(rookMask(sq) & squareBB(sq)), "rookMask(" + squareName(sq) + ") excludes its own square");
        }
    }

    void testShifts()
    {
        // One step from the middle of the board.
        checkBB(shiftNorth(squareBB(E4), 1), squareBB(E5), "shiftNorth(e4)");
        checkBB(shiftSouth(squareBB(E4), 1), squareBB(E3), "shiftSouth(e4)");
        checkBB(shiftEast(squareBB(E4), 1),  squareBB(F4), "shiftEast(e4)");
        checkBB(shiftWest(squareBB(E4), 1),  squareBB(D4), "shiftWest(e4)");
        checkBB(shiftNorthEast(squareBB(E4), 1, 1), squareBB(F5), "shiftNorthEast(e4)");
        checkBB(shiftNorthWest(squareBB(E4), 1, 1), squareBB(D5), "shiftNorthWest(e4)");
        checkBB(shiftSouthEast(squareBB(E4), 1, 1), squareBB(F3), "shiftSouthEast(e4)");
        checkBB(shiftSouthWest(squareBB(E4), 1, 1), squareBB(D3), "shiftSouthWest(e4)");

        // Whole files and ranks move together.
        checkBB(shiftEast(fileBB(FILE_A), 1), fileBB(FILE_B), "file a shifted east is file b");
        checkBB(shiftWest(fileBB(FILE_H), 1), fileBB(FILE_G), "file h shifted west is file g");

        // Off the edge gives 0, without wrapping to the other side of the board.
        checkBB(shiftEast(fileBB(FILE_H), 1),  0, "file h shifted east is 0");
        checkBB(shiftWest(fileBB(FILE_A), 1),  0, "file a shifted west is 0");
        checkBB(shiftNorth(rankBB(RANK_8), 1), 0, "rank 8 shifted north is 0");
        checkBB(shiftSouth(rankBB(RANK_1), 1), 0, "rank 1 shifted south is 0");
        checkBB(shiftNorthEast(squareBB(H1), 1, 1), 0, "h1 shifted north-east is 0 (not a3)");
        checkBB(shiftNorthWest(squareBB(A1), 1, 1), 0, "a1 shifted north-west is 0 (not h1)");
        checkBB(shiftSouthEast(squareBB(H8), 1, 1), 0, "h8 shifted south-east is 0");
        checkBB(shiftSouthWest(squareBB(A8), 1, 1), 0, "a8 shifted south-west is 0");

        // More than one step.
        checkBB(shiftEast(squareBB(A1), 2), squareBB(C1), "a1 shifted east twice is c1");
        checkBB(shiftEast(squareBB(G1), 2), 0,            "g1 shifted east twice is 0");
        checkBB(shiftWest(squareBB(B1), 2), 0,            "b1 shifted west twice is 0");
    }

    void testLeaperMasks()
    {
        checkBB(knightMask(G1), 0x0000000000A01000ULL, "knightMask(G1): e2, f3, h3");
        checkBB(knightMask(A1), 0x0000000000020400ULL, "knightMask(A1): b3, c2");
        checkBB(knightMask(H8), 0x0020400000000000ULL, "knightMask(H8): f7, g6");
        check(popCount(knightMask(D4)) == 8, "knightMask(D4) has 8 squares");

        checkBB(kingMask(A1), 0x0000000000000302ULL, "kingMask(A1): b1, a2, b2");
        checkBB(kingMask(H1), 0x000000000000C040ULL, "kingMask(H1): g1, g2, h2");
        check(popCount(kingMask(H8)) == 3, "kingMask(H8) has 3 squares");
        check(popCount(kingMask(E1)) == 5, "kingMask(E1) has 5 squares");
        check(popCount(kingMask(E4)) == 8, "kingMask(E4) has 8 squares");

        // Whole board: a wrap-around anywhere changes these totals or breaks symmetry.
        int knightTotal = 0;
        int kingTotal = 0;
        std::string knightAsymmetry;   // first pair that breaks symmetry, so one bug gives one FAIL line
        std::string kingAsymmetry;
        for (int i = 0; i < SQUARES_COUNT; ++i)
        {
            const auto a = static_cast<Square>(i);
            knightTotal += popCount(knightMask(a));
            kingTotal += popCount(kingMask(a));

            // If a knight on a attacks b, then a knight on b attacks a.
            for (int j = 0; j < SQUARES_COUNT; ++j)
            {
                const auto b = static_cast<Square>(j);
                const std::string pair = squareName(a) + " -> " + squareName(b);
                if (knightAsymmetry.empty() && bool(knightMask(a) & squareBB(b)) != bool(knightMask(b) & squareBB(a)))
                    knightAsymmetry = pair;
                if (kingAsymmetry.empty() && bool(kingMask(a) & squareBB(b)) != bool(kingMask(b) & squareBB(a)))
                    kingAsymmetry = pair;
            }
        }
        check(knightAsymmetry.empty(), "knight attacks are symmetric, but not " + knightAsymmetry);
        check(kingAsymmetry.empty(), "king attacks are symmetric, but not " + kingAsymmetry);
        check(knightTotal == 336, std::format("knight targets on the whole board: {} (want 336)", knightTotal));
        check(kingTotal == 420, std::format("king targets on the whole board: {} (want 420)", kingTotal));
    }
}

void testDetectsInconsistency()
{
    const std::string KINGS_ONLY = "4k3/8/8/8/8/8/8/4K3 w - - 0 1";

    auto broken = [&](auto breakIt, const std::string& what)
    {
        Position pos;
        check(pos.loadFEN(KINGS_ONLY).has_value(), "load " + KINGS_ONLY);
        breakIt(pos);
        check(!pos.isConsistent(), "should be inconsistent: " + what);
    };

    broken([](Position& p) { p.addPiece(WHITE, PAWN, D8); },       "pawn on rank 8");
    broken([](Position& p) { p.addPiece(WHITE, KING, A1); },       "two white kings");
    broken([](Position& p) { p.addPiece(BLACK, KNIGHT, E1); },     "knight on top of the king");
    broken([](Position& p) { p.board[D4] = QUEEN; },               "board disagrees with bitboards");
    broken([](Position& p) { p.occupancy[WHITE] |= squareBB(H5); }, "occupancy has an extra square");
}

int main()
{
    testRoundTrip("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    testRoundTrip("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
    testRoundTrip("r3k2r/8/8/8/8/8/8/R3K2R w Kq - 5 30");
    testRoundTrip("4k3/8/8/8/8/8/8/4K2R w K - 0 1");

    testRejected("");
    testRejected("hello");
    testRejected("rnbqkbnr/pppppppp/9/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    testRejected("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e3 0 1");
    // Regression: loadFEN accepted pawns on rank 1 or 8.
    testRejected("P3k3/8/8/8/8/8/8/4K3 w - - 0 1");
    testRejected("4k3/8/8/8/8/8/8/p3K3 w - - 0 1");

    testDetectsInconsistency();
    testFileAndRankMasks();
    testSliderMasks();
    testShifts();
    testLeaperMasks();
    std::cout << (failures == 0 ? "All tests passed\n" : std::to_string(failures) + " test(s) failed\n");
    return failures == 0 ? 0 : 1;
}
