#pragma once


#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>


using Bitboard = std::uint64_t;

//Enums
enum Square : int
{
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    NO_SQUARE // = 64, handy for "no en passant square"
};
enum File : int { FILE_A, FILE_B, FILE_C, FILE_D, FILE_E, FILE_F, FILE_G, FILE_H };
enum Rank : int { RANK_1, RANK_2, RANK_3, RANK_4, RANK_5, RANK_6, RANK_7, RANK_8 };
enum Color { WHITE, BLACK };
enum Piece { KING, QUEEN, ROOK, BISHOP, KNIGHT, PAWN, NO_PIECE };

//Constants
constexpr int SQUARES_COUNT = 64;
constexpr int FILES_COUNT = 8;
constexpr int RANKS_COUNT = 8;
static_assert(FILES_COUNT * RANKS_COUNT == SQUARES_COUNT);
constexpr int COLORS_COUNT = 2;
constexpr int PIECES_COUNT = 6;
constexpr Bitboard FILE_A_BB = 0x01'01'01'01'01'01'01'01ULL;
constexpr Bitboard RANK_1_BB = 0x00'00'00'00'00'00'00'FFULL;
constexpr int HALFMOVE_LIMIT = 100;

//Square Helpers
constexpr Square makeSquare(File f, Rank r) { return static_cast<Square>(r * FILES_COUNT + f); }
constexpr File fileOf(Square sq) { return static_cast<File>(sq & 7); } // sq % 8
constexpr Rank rankOf(Square sq) { return static_cast<Rank>(sq >> 3); } // sq / 8
constexpr Color squareColor(Square sq) {return static_cast<Color>((static_cast<int>(fileOf(sq)) + static_cast<int>(rankOf(sq)) + 1) % 2);}
constexpr std::string mapSquareToString(Square sq)
{
    if (sq == NO_SQUARE) return "-";
    const char file = static_cast<char>('a' + fileOf(sq));
    const char rank = static_cast<char>('1' + rankOf(sq));
    return {file, rank};
}
constexpr Square mapStringToSquare(std::string_view squareStr)
{
    return makeSquare(static_cast<File>(squareStr[0] - 'a'), static_cast<Rank>(squareStr[1] - '1'));
}
static constexpr std::array<int, 8> ALL_DIRECTIONS = {
    FILES_COUNT, -FILES_COUNT, 1, -1,                        // Rook (0..3)
    FILES_COUNT - 1, FILES_COUNT + 1, -FILES_COUNT + 1, -FILES_COUNT - 1 // Bishop (4..7)
};

constexpr Color opposite(Color c) {return static_cast<Color>(c ^ 1);} // WHITE=0 <-> BLACK=1
constexpr std::array<Piece, SQUARES_COUNT> emptyBoard()
{
    std::array<Piece, SQUARES_COUNT> b{};
    b.fill(NO_PIECE);
    return b;
}
constexpr Bitboard squareBB(Square sq) { return Bitboard{1} << sq; }
constexpr int popCount(Bitboard b) { return std::popcount(b); }
constexpr Square lsb(Bitboard b) { assert(b!=0); return Square(std::countr_zero(b)); }
inline Square popLsb(Bitboard& b)
{
    const Square s = lsb(b);
    b &= b - 1;
    return s;
}


//Shift Masks
constexpr Bitboard fileBB(File f) {return FILE_A_BB << f;}
constexpr Bitboard rankBB(Rank r) {return RANK_1_BB << (FILES_COUNT * r);}
constexpr Bitboard bltrDiagonalsMasks[FILES_COUNT + RANKS_COUNT - 1] = {
    0x00'00'00'00'00'00'00'80,
    0x00'00'00'00'00'00'80'40,
    0x00'00'00'00'00'80'40'20,
    0x00'00'00'00'80'40'20'10,
    0x00'00'00'80'40'20'10'08,
    0x00'00'80'40'20'10'08'04,
    0x00'80'40'20'10'08'04'02,
    0x80'40'20'10'08'04'02'01,
    0x40'20'10'08'04'02'01'00,
    0x20'10'08'04'02'01'00'00,
    0x10'08'04'02'01'00'00'00,
    0x08'04'02'01'00'00'00'00,
    0x04'02'01'00'00'00'00'00,
    0x02'01'00'00'00'00'00'00,
    0x01'00'00'00'00'00'00'00
};
constexpr Bitboard tlbrDiagonalsMasks[FILES_COUNT + RANKS_COUNT - 1] = {
    0x00'00'00'00'00'00'00'01,
    0x00'00'00'00'00'00'01'02,
    0x00'00'00'00'00'01'02'04,
    0x00'00'00'00'01'02'04'08,
    0x00'00'00'01'02'04'08'10,
    0x00'00'01'02'04'08'10'20,
    0x00'01'02'04'08'10'20'40,
    0x01'02'04'08'10'20'40'80,
    0x02'04'08'10'20'40'80'00,
    0x04'08'10'20'40'80'00'00,
    0x08'10'20'40'80'00'00'00,
    0x10'20'40'80'00'00'00'00,
    0x20'40'80'00'00'00'00'00,
    0x40'80'00'00'00'00'00'00,
    0x80'00'00'00'00'00'00'00
};

//Shifts
constexpr Bitboard shiftNorth(Bitboard bb, int times)      {return bb << times*FILES_COUNT;}
constexpr Bitboard shiftSouth(Bitboard bb, int times)      {return bb >> times*FILES_COUNT;}
constexpr Bitboard shiftEast(Bitboard bb, int times)       {for (int i = 0; i < times; ++i) bb = (bb & ~fileBB(FILE_H)) << 1; return bb;}
constexpr Bitboard shiftWest(Bitboard bb, int times)       {for (int i = 0; i < times; ++i) bb = (bb & ~fileBB(FILE_A)) >> 1; return bb;}
constexpr Bitboard shiftNorthEast(Bitboard bb, int nTimes, int eTimes)  {return shiftNorth(shiftEast(bb,eTimes),nTimes);}
constexpr Bitboard shiftNorthWest(Bitboard bb, int nTimes, int wTimes)  {return shiftNorth(shiftWest(bb,wTimes),nTimes);}
constexpr Bitboard shiftSouthEast(Bitboard bb, int sTimes, int eTimes)  {return shiftSouth(shiftEast(bb,eTimes),sTimes);}
constexpr Bitboard shiftSouthWest(Bitboard bb, int sTimes, int wTimes)  {return shiftSouth(shiftWest(bb,wTimes),sTimes);}

//Slider Masks
constexpr Bitboard rookMask(Square sq)
{
    return (fileBB(fileOf(sq)) | rankBB(rankOf(sq))) & ~squareBB(sq) ;
}
constexpr Bitboard bishopMask(Square sq)
{
    File f = fileOf(sq);
    Rank r = rankOf(sq);

    int bltr = int(r) - int(f) + FILES_COUNT - 1;
    int tlbr = int(r) + int(f);

    return (bltrDiagonalsMasks[bltr] | tlbrDiagonalsMasks[tlbr]) & ~squareBB(sq);
}
constexpr Bitboard queenMask(Square sq)         {return rookMask(sq) | bishopMask(sq);}


//Leaper Masks
constexpr Bitboard kingMask(Square sq)
{
     Bitboard sqBB = squareBB(sq);
    return shiftNorth(sqBB, 1) | shiftSouth(sqBB, 1) | shiftEast(sqBB, 1) | shiftWest(sqBB, 1) |
        shiftNorthEast(sqBB, 1, 1) | shiftNorthWest(sqBB, 1, 1) | shiftSouthEast(sqBB, 1, 1) | shiftSouthWest(sqBB, 1, 1);
}
constexpr Bitboard knightMask(Square sq)
{
    Bitboard sqBB = squareBB(sq);
    return  shiftNorthEast(sqBB, 1, 2)
            | shiftNorthEast(sqBB, 2, 1)
            | shiftNorthWest(sqBB, 1, 2)
            | shiftNorthWest(sqBB, 2, 1)
            | shiftSouthEast(sqBB, 1, 2)
            | shiftSouthEast(sqBB, 2, 1)
            | shiftSouthWest(sqBB, 1, 2)
            | shiftSouthWest(sqBB, 2, 1);
}

//Attack Tables
constexpr auto KING_ATTACKS = []
{
    std::array<Bitboard, SQUARES_COUNT> kingAttacks{};

    for (int sq = A1; sq < SQUARES_COUNT; ++sq)
        kingAttacks[sq] = kingMask(static_cast<Square>(sq));

    return kingAttacks;
}();
constexpr auto KNIGHT_ATTACKS = []
{
    std::array<Bitboard,SQUARES_COUNT> knightAttacks{};
    for (int sq = A1; sq < SQUARES_COUNT; ++sq)
    {
        knightAttacks[sq] = knightMask(static_cast<Square>(sq));
    }
    return knightAttacks;
}();
constexpr auto PAWN_ATTACKS = []
{
    std::array<std::array<Bitboard,SQUARES_COUNT>,COLORS_COUNT> pawnAttacks{};

    for (int sq = A1; sq < SQUARES_COUNT; ++sq)
    {
        Bitboard sqBB = squareBB(static_cast<Square>(sq));
        pawnAttacks[WHITE][sq] = shiftNorthEast(sqBB,1,1) | shiftNorthWest(sqBB,1,1);
        pawnAttacks[BLACK][sq] = shiftSouthEast(sqBB,1,1) | shiftSouthWest(sqBB,1,1);
    }

    return pawnAttacks;
}();


inline void printBitboard(Bitboard b)
{
    for (int r = RANK_8; r >= RANK_1; --r)
    {
        std::cout << r + 1 << "  ";
        for (int f = FILE_A; f <= FILE_H; ++f)
        {
            const Square sq = makeSquare(static_cast<File>(f), static_cast<Rank>(r));
            std::cout << ((b & squareBB(sq)) ? '1' : '.') << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "   a b c d e f g h\n";
}