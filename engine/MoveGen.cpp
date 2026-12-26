#include "MoveGen.h"


#include <algorithm>
#include <array>


void generateMoves(const Position& position, MoveList& moveList)
{
    moveList.reserve(256);
    generateNonPawnMoves(position, moveList, KING);
    generatePawnMoves(position, moveList);
    generateNonPawnMoves(position, moveList, KNIGHT);
    generateNonPawnMoves(position, moveList, BISHOP);
    generateNonPawnMoves(position, moveList, ROOK);
    generateNonPawnMoves(position, moveList, QUEEN);

}
bool isSquareAttacked(const Position& position, const Square sq, const Color defenderColor)
{
    if ((PAWN_ATTACKS[defenderColor][sq] & position.pieces[opposite(defenderColor)][PAWN]) != 0)
        return true;

    if (std::ranges::any_of(std::array{KNIGHT, BISHOP, ROOK, QUEEN, KING},
        [&](Piece pieceType) {return (getPieceAttacks(position, sq, pieceType) & position.pieces[opposite(defenderColor)][pieceType]) != 0;}))
        return true;

    return false;
}

void generatePawnMoves(const Position& position, MoveList& moveList)
{
    Bitboard pawnsBitboard = position.pieces[position.sideToMove][PAWN];

    while (pawnsBitboard)
    {
        const Square currentPawnPosition = popLsb(pawnsBitboard);

        if (const auto singlePush = static_cast<Square>(currentPawnPosition + (position.sideToMove == WHITE ? 1 : -1)*FILES_COUNT);
            position.pieceOn(singlePush) == NO_PIECE)
        {
            if (rankOf(currentPawnPosition) == position.rankBeforePromotion()) //promotion is possible
            {
                moveList.push_back(encodeMove(currentPawnPosition, singlePush, QUEEN_PROMOTION));
                moveList.push_back(encodeMove(currentPawnPosition, singlePush, ROOK_PROMOTION));
                moveList.push_back(encodeMove(currentPawnPosition, singlePush, KNIGHT_PROMOTION));
                moveList.push_back(encodeMove(currentPawnPosition, singlePush, BISHOP_PROMOTION));
            }
            else
            {
                moveList.push_back(encodeMove(currentPawnPosition, singlePush, QUIET_MOVE));
                if (rankOf(currentPawnPosition) == position.rankToDoublePush())
                {
                    if (const auto doublePush = static_cast<Square>(singlePush + (position.sideToMove == WHITE ? 1 : -1)*FILES_COUNT);
                        position.pieceOn(doublePush) == NO_PIECE)
                        moveList.push_back(encodeMove(currentPawnPosition, doublePush, DOUBLE_PUSH));
                }
            }
        }

        Bitboard pawnAttacks = PAWN_ATTACKS[position.sideToMove][currentPawnPosition];

        while (pawnAttacks)
        {
            const Square currentPawnAttackingSquare = popLsb(pawnAttacks);
            if (position.isEnemyPiece(currentPawnAttackingSquare))
            {
                if (rankOf(currentPawnPosition) == position.rankBeforePromotion()) //capturing with promotion is possible
                {
                    moveList.push_back(encodeMove(currentPawnPosition, currentPawnAttackingSquare, QUEEN_PROMOTION_CAPTURE));
                    moveList.push_back(encodeMove(currentPawnPosition, currentPawnAttackingSquare, ROOK_PROMOTION_CAPTURE));
                    moveList.push_back(encodeMove(currentPawnPosition, currentPawnAttackingSquare, KNIGHT_PROMOTION_CAPTURE));
                    moveList.push_back(encodeMove(currentPawnPosition, currentPawnAttackingSquare, BISHOP_PROMOTION_CAPTURE));
                }
                else
                    moveList.push_back(encodeMove(currentPawnPosition, currentPawnAttackingSquare, CAPTURE));
            }
            else if (currentPawnAttackingSquare == position.epSquare)
                moveList.push_back(encodeMove(currentPawnPosition, currentPawnAttackingSquare, EN_PASSANT));
        }
    }
}
void generateNonPawnMoves(const Position& position, MoveList& moveList, Piece pieceType)
{
    Bitboard pieceBitboard = position.pieces[position.sideToMove][pieceType];
    while (pieceBitboard)
    {
        const Square pieceSquare = popLsb(pieceBitboard);
        Bitboard pieceAttacks = getPieceAttacks(position, pieceSquare, pieceType) & ~position.occupancy[position.sideToMove];
        addMoves(position, moveList, pieceSquare, pieceAttacks);
    }
}
/*
void generateKingMoves(const Position& position, MoveList& moveList)
{
    Bitboard kingBitboard = position.pieces[position.sideToMove][KING];
    const Square kingSquare = popLsb(kingBitboard);
    Bitboard kingAttacks = KING_ATTACKS[kingSquare] & ~position.occupancy[position.sideToMove];

    addMoves(position, moveList, kingSquare, kingAttacks);
    //TODO: handle castling, avoiding checks
}
*/

void addMoves(const Position& position, MoveList& moveList, Square currentPieceSquare, Bitboard possibleMoves) //do not use on pawns
{
    while (possibleMoves)
    {
        const Square currentAttackingSquare = popLsb(possibleMoves);
        const Flag currentFlag = position.isEnemyPiece(currentAttackingSquare) ? CAPTURE : QUIET_MOVE;
        moveList.push_back(encodeMove(currentPieceSquare, currentAttackingSquare, currentFlag));
    }
}

Bitboard getPieceAttacks(const Position& position, Square pieceSquare, Piece pieceType)
{
    switch (pieceType)
    {
    case KNIGHT:
        return KNIGHT_ATTACKS[pieceSquare];
    case KING:
        return KING_ATTACKS[pieceSquare];
    default:
        return position.squareAttacks(pieceSquare, pieceType);
    }
}

//TODO: Handle Castling, Checks