#include "Engine.h"
#include "MoveGen.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>


namespace
{
    static std::string repetitionKey(const Position& pos)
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

std::optional<GameResult> Game::checkmateOrStalemate() const
{
    MoveList moveList;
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
    MoveList moveList;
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