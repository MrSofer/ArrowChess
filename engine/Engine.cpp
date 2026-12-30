#include "Engine.h"
#include "MoveGen.h"

#include <algorithm>
#include <bit>
#include <cmath>


namespace
{
    std::string repetitionKey(const Position& pos)
    {
        const std::string fen = pos.toFen();
        return fen.substr(0, fen.rfind(' ', fen.rfind(' ') - 1));
    }
}

Game::Game(const Position& start) : currentPosition(start)
{
    record();
}
void Game::play(Move m)
{
    currentPosition.makeMove(m);
    record();
}
void Game::undo()
{
    const auto it = repetitionsDict.find(repetitionKey(currentPosition));
    if (--it->second == 0) repetitionsDict.erase(it);
    positionsHistory.pop_back();
    currentPosition = positionsHistory.back();
}
std::optional<GameResult> Game::gameOver() const
{
    if (auto noMoves = checkmateOrStalemate(); noMoves != std::nullopt)             return noMoves;
    if (auto fiftyMove = fiftyMoveRule(); fiftyMove != std::nullopt)                return fiftyMove;
    if (auto insufficient = insufficientMaterial(); insufficient != std::nullopt)   return insufficient;
    if (auto threefold = threefoldRepetition(); threefold != std::nullopt)          return threefold;

    return std::nullopt;
}

NetworkInput Game::encodePosition() const
{
    NetworkInput encodedPosition{};
    const int flip = currentPosition.sideToMove == WHITE ? 0 : 56;
    Square thisSquare;
    for (int piecePlane = KING; piecePlane <= PAWN; ++piecePlane)
    {
        auto usPieceBoard = currentPosition.pieces[currentPosition.sideToMove][piecePlane];
        while (usPieceBoard)
        {
            thisSquare = popLsb(usPieceBoard);
            encodedPosition[piecePlane*SQUARES_COUNT + (thisSquare ^ flip)] = 1;
        }
        auto themPieceBoard = currentPosition.pieces[opposite(currentPosition.sideToMove)][piecePlane];
        while (themPieceBoard)
        {
            thisSquare = popLsb(themPieceBoard);
            encodedPosition[(PIECES_COUNT + piecePlane)*SQUARES_COUNT + (thisSquare ^ flip)] = 1;
        }
    }

    const int castlingFlip = currentPosition.sideToMove == WHITE ? 0 : 2;
    for (unsigned int rightToCheck = 8; rightToCheck; rightToCheck >>= 1)
    {
        if ((currentPosition.castlingRights & rightToCheck) != 0)
        {
            for (int i = 0; i < 64; ++i)
                encodedPosition[((15 - std::countr_zero(rightToCheck)) ^ castlingFlip)*SQUARES_COUNT + i] = 1;
        }
    }

    if (currentPosition.epSquare != NO_SQUARE)
        encodedPosition[16*SQUARES_COUNT + (currentPosition.epSquare ^ flip)] = 1;

    const float encodedHalfmove = static_cast<float>(currentPosition.halfmoveClock) / 100.f;
    for (int i = 0; i < 64; ++i)
        encodedPosition[17*SQUARES_COUNT + i] = encodedHalfmove;

    if (repetitionsDict.find(repetitionKey(currentPosition))->second > 1)
    {
        for (int i = 0; i < 64; ++i)
            encodedPosition[18*SQUARES_COUNT + i] = 1;
    }

    return encodedPosition;
}

std::optional<Move> Game::findMove(const std::string& uci) const
{
    MoveList moveList{};
    generateMoves(currentPosition, moveList);
    for (Move& m : moveList)
    {
        if (toUCI(m) == uci)
            return m;
    }
    return std::nullopt;
}

std::optional<GameResult> Game::checkmateOrStalemate() const
{
    MoveList moveList{};
    generateMoves(currentPosition, moveList);
    if (moveList.empty())
        return (isSquareAttacked(currentPosition, lsb(currentPosition.pieces[currentPosition.sideToMove][KING]), currentPosition.sideToMove))
            ? (currentPosition.sideToMove == WHITE ? BLACK_WINS : WHITE_WINS)
            : DRAW;
    return std::nullopt;
}
std::optional<GameResult> Game::fiftyMoveRule() const
{
    if (currentPosition.halfmoveClock >= HALFMOVE_LIMIT)
        return DRAW;
    return std::nullopt;
}
std::optional<GameResult> Game::insufficientMaterial() const
{
    // If there are queens, rooks, or pawns on the board the game is not over
    if (std::ranges::any_of(std::array{WHITE, BLACK}, [&](Color c)
    {
       return std::ranges::any_of(std::array{PAWN, ROOK, QUEEN}, [&](Piece p)
       {
           return popCount(currentPosition.pieces[c][p]) > 0;
       });
    }))
        return std::nullopt;

    //king vs king, king & knight vs king, or king & bishop vs king
    if (popCount(currentPosition.pieces[WHITE][BISHOP] | currentPosition.pieces[WHITE][KNIGHT] |
        currentPosition.pieces[BLACK][BISHOP] | currentPosition.pieces[BLACK][KNIGHT]) <= 1)
        return DRAW;

    //king & bishop vs king & bishop (bishops are the same color)
    if (popCount(currentPosition.pieces[WHITE][KNIGHT] | currentPosition.pieces[BLACK][KNIGHT]) == 0 &&
        popCount(currentPosition.pieces[WHITE][BISHOP]) == 1 &&
        popCount(currentPosition.pieces[BLACK][BISHOP]) == 1 &&
        squareColor(lsb(currentPosition.pieces[WHITE][BISHOP])) == squareColor(lsb(currentPosition.pieces[BLACK][BISHOP])))
        return DRAW;

    return std::nullopt;

}
std::optional<GameResult> Game::threefoldRepetition() const
{
    if (const auto positionOccurredTimes = repetitionsDict.find(repetitionKey(currentPosition));
        positionOccurredTimes != repetitionsDict.end() &&
        positionOccurredTimes->second == 3) return DRAW;
    return std::nullopt;
}

float Node::Q() const
{
    return visits > 0 ? static_cast<float>(valueSum / visits) : 0;
}

float Node::score(int parentVisits) const
{
    return Q() + (C_PUCT * prior * std::sqrt(parentVisits))/(1 + visits);
}

Node& Node::selectChild()
{
    Node* bestChild = &children.at(0);
    for (auto& child : children)
    {
        if (child.score(visits) > bestChild->score(visits))
            bestChild = &child;
    }
    return *bestChild;
}

void Game::record()
{
    positionsHistory.push_back(currentPosition);
    ++repetitionsDict[repetitionKey(currentPosition)];
}

void Engine::expand(Node& node) const
{
    MoveList moveList{};
    generateMoves(game.currentPosition, moveList);

    for (Move m : moveList)
    {
        node.children.push_back(Node(m, 1.0f / static_cast<float>(moveList.size())));
    }
}

double Engine::simulate(Node& node)
{
    double v;
    if (!node.children.empty())
    {
        Node& selectedChild = node.selectChild();
        game.play(selectedChild.move);
        v = simulate(selectedChild);
        game.undo();
    }
    else
    {
        std::optional<GameResult> result = game.gameOver();
        if (result != std::nullopt)
        {
            v = game.currentPosition.sideToMove == WHITE ? result.value() : -result.value();
        }
        else
        {
            expand(node);
            v = 0;
        }
    }

    v = -v;
    node.visits++;
    node.valueSum += v;
    return v;
}

std::optional<Move> Engine::bestMove(int simulations)
{
    auto root = Node();
    for (int i = 0; i < simulations; ++i)
    {
        simulate(root);
    }
    if (root.children.empty()) return std::nullopt;
    auto best = std::max_element(root.children.begin(), root.children.end(),
        [](const Node& a, const Node& b)
        {
            return a.visits < b.visits;
        });
    return best->move;
}