#include "Position.h"


#include <algorithm>
#include <cctype>
#include <charconv>
#include <format>
#include <iostream>
#include <ranges>
#include <unordered_map>

namespace
{
    constexpr std::string_view PIECE_CHARS = "KQRBNP"; // same order as enum Piece
    static_assert(PIECE_CHARS.size() == PIECES_COUNT);

    const std::unordered_map<char, std::pair<Color, Piece>> piecesDict = {
        {'K', std::make_pair(WHITE, KING)},
        {'Q', std::make_pair(WHITE, QUEEN)},
        {'R', std::make_pair(WHITE, ROOK)},
        {'B', std::make_pair(WHITE, BISHOP)},
        {'N', std::make_pair(WHITE, KNIGHT)},
        {'P', std::make_pair(WHITE, PAWN)},
        {'k', std::make_pair(BLACK, KING)},
        {'q', std::make_pair(BLACK, QUEEN)},
        {'r', std::make_pair(BLACK, ROOK)},
        {'b', std::make_pair(BLACK, BISHOP)},
        {'n', std::make_pair(BLACK, KNIGHT)},
        {'p', std::make_pair(BLACK, PAWN)}
    };

    const std::unordered_map<char, Color> turnDict = {
        {'w', WHITE},
        {'b', BLACK}
    };

    const std::unordered_map<char, uint8_t> castlingDict = {
        {'K', 8},
        {'Q', 4},
        {'k', 2},
        {'q', 1}
    };

    std::string mapSquareToString(Square sq)
    {
        if (sq == NO_SQUARE) return "-";
        const char file = static_cast<char>('a' + fileOf(sq));
        const char rank = static_cast<char>('1' + rankOf(sq));
        return {file, rank};
    }
    Square mapStringToSquare(std::string_view squareStr)
    {
        return makeSquare(static_cast<File>(squareStr[0] - 'a'), static_cast<Rank>(squareStr[1] - '1'));
    }
    bool parseNumber(std::string_view text, int& out)
    /*Parses a whole non-negative integer; strings for text such as "12x", "-3" and "" are rejected.*/
    {
        const char* end = text.data() + text.size();
        auto [ptr, ec] = std::from_chars(text.data(), end, out);
        return ec == std::errc{} && ptr == end && out >= 0;
    }

    std::expected<std::array<std::string_view, 6>, std::string> getFenParts(std::string_view fen)
    {
        const auto first = fen.find_first_not_of(" \t\r\n");

        if (first == std::string_view::npos) return std::unexpected("FEN is empty");

        fen = fen.substr(first, fen.find_last_not_of(" \t\r\n") - first + 1);

        std::array<std::string_view, 6> parts = {"", "", "", "", "0", "1"};
        std::size_t count = 0;

        for (auto rng : fen | std::views::split(' '))
        {
            if (count == parts.size()) return std::unexpected("FEN has more than 6 fields");

            parts[count] = std::string_view(rng);
            if (parts[count].empty()) return std::unexpected("FEN fields must be separated by exactly one space");

            ++count;
        }

        if (count != 4 && count != 6)
            return std::unexpected(
                "FEN must have 6 fields (or 4, without the counters), found " + std::to_string(count));

        return parts;
    }
}

Piece Position::findPieceOn(Square sq) const
{
    const Bitboard bb = squareBB(sq);
    if (!(all() & bb)) return NO_PIECE;

    const Color c = (occupancy[WHITE] & bb) ? WHITE : BLACK;

    for (int p = 0; p < PIECES_COUNT; ++p)
        if (pieces[c][p] & bb) return static_cast<Piece>(p);

    return NO_PIECE;
}

//FEN Related Methods
std::string Position::toFen() const
{
    std::string fen;

    for (int r = RANK_8; r >= RANK_1; --r)
    {
        int emptyCount = 0;
        for (int f = FILE_A; f <= FILE_H; ++f)
        {
            const Square sq = makeSquare(static_cast<File>(f), static_cast<Rank>(r));
            const Piece p = pieceOn(sq);
            if (p == NO_PIECE)
            {
                ++emptyCount;
                continue;
            }
            if (emptyCount > 0)
            {
                fen += static_cast<char>('0' + emptyCount);
                emptyCount = 0;
            }
            char ch = PIECE_CHARS[p];
            if (colorOn(sq) == BLACK)
                ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            fen += ch;
        }
        if (emptyCount > 0) fen += static_cast<char>('0' + emptyCount); // empty squares at the end of the rank
        fen += (r != RANK_1 ? '/' : ' ');
    }

    fen += sideToMove == WHITE ? 'w' : 'b';
    fen += ' ';

    bool noCastlingRights = true;
    constexpr std::string_view CASTLING_CHARS = "KQkq"; // bits 8, 4, 2, 1
    for (int i = 0; i < 4; ++i)
        if (castlingRights & (8 >> i))
        {
            fen += CASTLING_CHARS[i];
            noCastlingRights = false;
        }

    if (noCastlingRights) fen += '-';

    fen += ' ';

    fen += mapSquareToString(epSquare);

    fen += ' ';

    fen += std::to_string(halfmoveClock);

    fen += ' ';

    fen += std::to_string(fullmoveCounter);

    return fen;
}
FenResult Position::loadFEN(const std::string& fen)
{
    auto parts = getFenParts(fen);

    if (!parts) return std::unexpected(parts.error());

    auto [fenPieces, fenTurn, fenCastlingRights, fenEpSquare, fenHalfmoveClock, fenFullmoveCounter] = *parts;

    Position next{};
    // Parse into a fresh position, so a bad FEN can't leave *this half-loaded and old pieces from an earlier loadFEN don't stay on the board.

    if (auto r = next.placePieces(fenPieces); !r) return r;
    if (auto r = next.setTurn(fenTurn); !r) return r;
    if (auto r = next.setCastlingRights(fenCastlingRights); !r) return r;
    if (auto r = next.setEpSquare(fenEpSquare); !r) return r;
    if (auto r = next.setHalfmoveClock(fenHalfmoveClock); !r) return r;
    if (auto r = next.setFullmoveCounter(fenFullmoveCounter); !r) return r;

    *this = next;
    return FenResult{};
}

void Position::print() const
{
    for (int r = RANK_8; r >= RANK_1; --r)
    {
        std::cout << r + 1 << "  ";
        for (int f = FILE_A; f <= FILE_H; ++f)
        {
            const Square sq = makeSquare(static_cast<File>(f), static_cast<Rank>(r));
            const Piece p = pieceOn(sq);
            char ch = '.';
            if (p != NO_PIECE)
            {
                ch = PIECE_CHARS[p];
                if (colorOn(sq) == BLACK)
                    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            }
            std::cout << ch << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "   a b c d e f g h\n";
}

bool Position::isConsistent() const
{
    return bitboardsDontOverlap() && occupancyMatchesPieces() && boardMatchesPieces()
        && oneKingEach() && noPawnsRank1or8();
}

//Pawn Sets
Bitboard Position::singlePush() const
{
    switch (sideToMove)
    {
    case WHITE:
        return shiftNorth(pieces[WHITE][PAWN], 1) & empty();
    case BLACK:
        return shiftSouth(pieces[BLACK][PAWN], 1) & empty();
    }
    return 0;
}
Bitboard Position::doublePush() const
{
    const Bitboard singles = singlePush();
    switch (sideToMove)
    {
    case WHITE:
        return shiftNorth(singles & rankBB(RANK_3), 1) & empty();
    case BLACK:
        return shiftSouth(singles & rankBB(RANK_6), 1) & empty();
    }
    return 0;
}
Bitboard Position::enCaptures() const   {return epSquare != NO_SQUARE ? PAWN_ATTACKS[opposite(sideToMove)][epSquare] & pieces[sideToMove][PAWN] : 0;}
Bitboard Position::westPawnCaptures() const
{
    switch (sideToMove)
    {
    case WHITE:
        return shiftNorthWest(pieces[WHITE][PAWN], 1, 1) & occupancy[BLACK];
    case BLACK:
        return shiftSouthWest(pieces[BLACK][PAWN], 1, 1) & occupancy[WHITE];
    }
    return 0;
}
Bitboard Position::eastPawnCaptures() const
{
    switch (sideToMove)
    {
    case WHITE:
        return shiftNorthEast(pieces[WHITE][PAWN], 1, 1) & occupancy[BLACK];
    case BLACK:
        return shiftSouthEast(pieces[BLACK][PAWN], 1, 1) & occupancy[WHITE];
    }
    return 0;
}

//loadFEN Helpers
FenResult Position::placePieces(std::string_view fenPieces)
{
    int rank = RANK_8;
    int file = FILE_A;
    for (char c : fenPieces)
    {
        if (c == '/')
        {
            if (file != FILES_COUNT)
                return std::unexpected(
                    "rank " + std::to_string(rank + 1) + " does not have exactly 8 squares");

            if (rank == RANK_1) return std::unexpected("piece placement has more than 8 ranks");
            --rank;
            file = FILE_A;
        }

        else if (c >= '1' && c <= '8')
        {
            file += c - '0';
            if (file > FILES_COUNT)
                return std::unexpected(
                    "rank " + std::to_string(rank + 1) + " has more than 8 squares");
        }

        else if (auto it = piecesDict.find(c); it != piecesDict.end())
        {
            if (file > FILE_H)
                return std::unexpected(
                    "rank " + std::to_string(rank + 1) + " has more than 8 squares");
            auto [pieceColor, pieceType] = it->second;
            addPiece(pieceColor, pieceType, makeSquare(static_cast<File>(file), static_cast<Rank>(rank)));
            ++file;
        }

        else return std::unexpected(std::string("unexpected character '") + c + "' in piece placement");
    }

    if (rank != RANK_1 || file != FILES_COUNT)
        return std::unexpected(
            "piece placement must describe exactly 8 ranks of 8 squares");

    if (!oneKingEach())
        return std::unexpected(
            "each side must have exactly one king");

    if (!noPawnsRank1or8())
        return std::unexpected("pawns can't be on rank 1 or 8");

    return FenResult{};
}
FenResult Position::setTurn(std::string_view fenTurn)
{
    if (fenTurn.size() != 1 || !turnDict.contains(fenTurn[0]))
        return std::unexpected(
            "side to move must be 'w' or 'b'");
    sideToMove = turnDict.at(fenTurn[0]);
    return FenResult{};
}
FenResult Position::setCastlingRights(std::string_view fenCastlingRights)
{
    castlingRights = 0;

    if (fenCastlingRights == "-") return FenResult{};

    for (char c : fenCastlingRights)
    {
        auto it = castlingDict.find(c);
        if (it == castlingDict.end())
            return std::unexpected(
                "castling right must be '-' or a combination of K, Q, k, q");
        if (castlingRights & it->second)
            return std::unexpected(
                std::format("castling right '{}' appears twice", c));
        castlingRights |= it->second;
    }

    return FenResult{};
}
FenResult Position::setEpSquare(std::string_view fenEpSquare)
{
    if (fenEpSquare == "-")
    {
        epSquare = NO_SQUARE;
        return FenResult{};
    }

    if (fenEpSquare.size() != 2 || fenEpSquare[0] < 'a' || fenEpSquare[0] > 'h'
        || (fenEpSquare[1] != '3' && fenEpSquare[1] != '6'))
        return std::unexpected("en passant square must be '-' or a square on rank 3 or 6");

    epSquare = mapStringToSquare(fenEpSquare);

    const Rank expectedRank = (sideToMove == WHITE) ? RANK_6 : RANK_3;
    if (rankOf(epSquare) != expectedRank)
        return std::unexpected("en passant square doesn't match the side to move");

    // e.g. White to move, ep on e6 → a black pawn must be on e5
    const Square pawnSq = (sideToMove == WHITE) ? Square(epSquare - FILES_COUNT) : Square(epSquare + FILES_COUNT);
    if (!(pieces[opposite(sideToMove)][PAWN] & squareBB(pawnSq)))
        return std::unexpected("no pawn in front of the en passant square");


    return FenResult{};
}
FenResult Position::setHalfmoveClock(std::string_view fenHalfmoveClock)
{
    if (!parseNumber(fenHalfmoveClock, halfmoveClock))
        return std::unexpected(
            "halfmove clock must be a non-negative integer");
    return FenResult{};
}
FenResult Position::setFullmoveCounter(std::string_view fenFullmoveCounter)
{
    if (!parseNumber(fenFullmoveCounter, fullmoveCounter) || fullmoveCounter < 1)
        return std::unexpected("fullmove number must be a positive integer");
    return FenResult{};
}

//isConsistent Helpers
bool Position::bitboardsDontOverlap() const
{
    Bitboard seen = 0;

    for (int c = WHITE; c < COLORS_COUNT; ++c)
    {
        for (int p = KING; p < PIECES_COUNT; ++p)
        {
            if (seen & pieces[c][p]) return false; //square already claimed
            seen |= pieces[c][p];
        }
    }
    return true;
}
bool Position::boardMatchesPieces() const
{
    for (int i = 0; i < SQUARES_COUNT; ++i)
    {
        const auto sq = static_cast<Square>(i);
        if (board[sq] != findPieceOn(sq)) return false;
    }
    return true;
}
bool Position::occupancyMatchesPieces() const
{
    Bitboard test[2] = {};
    for (int p = KING; p <= PAWN; ++p)
    {
        test[WHITE] |= pieces[WHITE][p];
        test[BLACK] |= pieces[BLACK][p];
    }
    return occupancy[WHITE] == test[WHITE] && occupancy[BLACK] == test[BLACK];
}
bool Position::oneKingEach() const { return popCount(pieces[WHITE][KING]) == 1 && popCount(pieces[BLACK][KING]) == 1; }
bool Position::noPawnsRank1or8() const
{
    return ((pieces[WHITE][PAWN] | pieces[BLACK][PAWN]) & (rankBB(RANK_1) | rankBB(RANK_8))) == 0;
}