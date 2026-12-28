#pragma once
#include "Bitboard.h"
#include "Move.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>


using FenResult = std::expected<void, std::string>;

struct Position
{
    Bitboard pieces[COLORS_COUNT][PIECES_COUNT] = {};
    Bitboard occupancy[COLORS_COUNT] = {};
    Square epSquare = NO_SQUARE;
    std::uint8_t castlingRights = 0;
    Color sideToMove = WHITE;
    int halfmoveClock = 0;
    int fullmoveCounter = 1;

    std::array<Piece, SQUARES_COUNT> board = emptyBoard();

    //Pawn Moves Helpers
    [[nodiscard]] Rank rankToDoublePush() const     {return sideToMove == WHITE ? RANK_2 : RANK_7;}
    [[nodiscard]] Rank rankBeforePromotion() const  {return sideToMove == WHITE ? RANK_7 : RANK_2;}

    // Piece Updates
    void addPiece(Color c, Piece p, Square sq)
    {
        assert(p != NO_PIECE);
        pieces[c][p] |= squareBB(sq);
        occupancy[c] |= squareBB(sq);
        board[sq] = p;
    }
    void removePiece(Color c, Piece p, Square sq)
    {
        assert(p != NO_PIECE);
        pieces[c][p] &= ~squareBB(sq);
        occupancy[c] &= ~squareBB(sq);
        board[sq] = NO_PIECE;
    }
    void movePiece(Color c, Piece p, Square from, Square to)
    {
        assert(p != NO_PIECE);
        Bitboard fromTo = squareBB(from) | squareBB(to);
        pieces[c][p] ^= fromTo;
        occupancy[c] ^= fromTo;
        board[from] = NO_PIECE;
        board[to] = p;
    }

    //Queries
    [[nodiscard]] Bitboard all() const { return occupancy[WHITE] | occupancy[BLACK]; }
    [[nodiscard]] Bitboard empty() const { return ~all(); }
    [[nodiscard]] Piece pieceOn(Square sq) const { return board[sq]; }
    [[nodiscard]] Color colorOn(Square sq) const { return (occupancy[WHITE] & squareBB(sq)) ? WHITE : BLACK; }

    //FEN Related Methods
    [[nodiscard]] std::string toFen() const;
    [[nodiscard]] FenResult loadFEN(const std::string& fen);

    void print() const;

    [[nodiscard]] bool isConsistent() const;
    [[nodiscard]] bool isEnemyPiece(Square sq) const
    {
        return pieceOn(sq) != NO_PIECE && colorOn(sq) == opposite(sideToMove);
    }
    //Pawn Sets
    /*[[nodiscard]] Bitboard singlePush() const;
    [[nodiscard]] Bitboard doublePush() const;
    [[nodiscard]] Bitboard enCaptures() const;
    [[nodiscard]] Bitboard westPawnCaptures() const;
    [[nodiscard]] Bitboard eastPawnCaptures() const;*/

    //Sliding Pieces Helpers
    [[nodiscard]] Bitboard squareAttacks(Square sq, Piece directionsType) const;

    //Move Related Methods
    void makeMove(Move m);


private:
    //loadFen Helpers
    FenResult placePieces(std::string_view fenPieces);
    FenResult setTurn(std::string_view fenTurn);
    FenResult setCastlingRights(std::string_view fenCastlingRights);
    FenResult setEpSquare(std::string_view fenEpSquare);
    FenResult setHalfmoveClock(std::string_view fenHalfmoveClock);
    FenResult setFullmoveCounter(std::string_view fenFullmoveCounter);

    //isConsistent Helpers
    [[nodiscard]] bool bitboardsDontOverlap() const;
    [[nodiscard]] Piece findPieceOn(Square sq) const;
    [[nodiscard]] bool boardMatchesPieces() const;
    [[nodiscard]] bool occupancyMatchesPieces() const;
    [[nodiscard]] bool oneKingEach() const;
    [[nodiscard]] bool noPawnsRank1or8() const;

    void walkThrough(Bitboard& bb, Square sq, int direction) const;
};