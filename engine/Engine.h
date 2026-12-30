#pragma once


#include "Position.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

constexpr int LAMBDA = 1;
constexpr float C_PUCT = 1.5;
constexpr int PLANES_COUNT = 19;

using NetworkInput = std::array<float, PLANES_COUNT * SQUARES_COUNT>;

enum GameResult : int{
    BLACK_WINS = -1,
    DRAW = 0,
    WHITE_WINS = 1
};

struct Game{
    Position currentPosition;
    std::vector<Position> positionsHistory;
    std::unordered_map<std::string, int> repetitionsDict;

    explicit Game(const Position& start);
    void play(Move m);
    void undo();
    [[nodiscard]] std::optional<GameResult> gameOver() const;

    [[nodiscard]] NetworkInput encodePosition() const;
    [[nodiscard]] std::optional<Move> findMove(const std::string& uci) const;

private:
    [[nodiscard]] std::optional<GameResult> checkmateOrStalemate() const;
    [[nodiscard]] std::optional<GameResult> fiftyMoveRule() const;
    [[nodiscard]] std::optional<GameResult> insufficientMaterial() const;
    [[nodiscard]] std::optional<GameResult> threefoldRepetition() const;
    void record();
};

struct Node
{
    Move move = 0;
    float prior = 0;
    int visits = 0;
    double valueSum = 0;
    std::vector<Node> children;

    [[nodiscard]] float Q() const;
    [[nodiscard]] float score(int parentVisits) const;
    [[nodiscard]] Node& selectChild();
};

struct Engine
{
    Game game;

    void expand(Node& node) const;
    double simulate(Node& node);
    [[nodiscard]] std::optional<Move> bestMove(int simulations);
};