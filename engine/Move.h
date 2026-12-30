#pragma once


#include <cstdint>
#include <vector>

#include "Bitboard.h"

using Move = uint16_t;
using MoveIndex = uint16_t;
using MoveList = std::vector<Move>;

enum Flag : int{
    QUIET_MOVE, CAPTURE, DOUBLE_PUSH, KINGSIDE_CASTLE, QUEENSIDE_CASTLE, EN_PASSANT,
    NO_FLAG_1, NO_FLAG_2, //Should never reach here
    QUEEN_PROMOTION, ROOK_PROMOTION, BISHOP_PROMOTION, KNIGHT_PROMOTION,
    QUEEN_PROMOTION_CAPTURE, ROOK_PROMOTION_CAPTURE, BISHOP_PROMOTION_CAPTURE, KNIGHT_PROMOTION_CAPTURE
};

constexpr std::string promotionString = "qrbn";

constexpr Square from(Move m)   {return static_cast<Square>(0x003F & m);}           //bits 0-5
constexpr Square to(Move m)     {return static_cast<Square>((0x0FC0 & m) >> 6);}    //bits 6-11
constexpr Flag flag(Move m)     {return static_cast<Flag>((0xF000 & m) >> 12);}     //bits 12-15

constexpr bool isCapture(Move m)        {return flag(m) == CAPTURE || flag(m) == EN_PASSANT || (QUEEN_PROMOTION_CAPTURE <= flag(m) && flag(m) <= KNIGHT_PROMOTION_CAPTURE);}
constexpr bool isPromotion(Move m)      {return flag(m) & 8;}
constexpr Piece promotingPiece(Move m)  {assert(isPromotion(m)); return static_cast<Piece>(QUEEN + (flag(m) % 4));}
constexpr MoveIndex moveToIndex(Move m, Color c)
{
    if (c == BLACK) m ^= 0xE38; // flip the ranks
    switch (flag(m))
    {
    case ROOK_PROMOTION:
    case ROOK_PROMOTION_CAPTURE:
    case BISHOP_PROMOTION:
    case BISHOP_PROMOTION_CAPTURE:
    case KNIGHT_PROMOTION:
    case KNIGHT_PROMOTION_CAPTURE:
        return static_cast<MoveIndex>(4096 + (promotingPiece(m) - ROOK)*24 + fileOf(to(m))*3 + (fileOf(to(m)) - fileOf(from(m))) + 1);
    default:
        return m & 0x0FFF;
    }
}

constexpr std::string toUCI(Move m)
{
    const std::string squareFrom = mapSquareToString(from(m));
    const std::string squareTo = mapSquareToString(to(m));
    const std::string moveFlag = isPromotion(m) ? promotionString.substr(flag(m) % 4, 1) : "";
    return squareFrom + squareTo + moveFlag;
}
constexpr Move encodeMove(Square from, Square to, Flag flag)    {return static_cast<Move>(from | (to << 6) | (flag << 12));}