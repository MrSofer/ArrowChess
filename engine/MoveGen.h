#pragma once

#include "Move.h"
#include "Position.h"


void generateMoves(const Position& position, MoveList& moveList);
bool isSquareAttacked(const Position& position, Square sq, Color defenderColor);

void generatePawnMoves(const Position& position, MoveList& moveList);
void generateNonPawnMoves(const Position& position, MoveList& moveList, Piece pieceType);
void generateCastlingMoves(const Position& position, MoveList& moveList);


void addMoves(const Position& position, MoveList& moveList, Square currentPieceSquare, Bitboard possibleMoves);

Bitboard getPieceAttacks(const Position& position, Square pieceSquare, Piece pieceType);

bool legalityFilter(const Position& position, Move m);
bool canCastle(const Position& position, Flag castlingType);