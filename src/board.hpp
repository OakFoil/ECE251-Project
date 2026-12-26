#pragma once

#include <array>
#include <cctype>
#include <cmath>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <SFML/System/Vector2.hpp>

using namespace std;

using Position = sf::Vector2u;

enum class PieceType
{
    Queen,
    King,
    Rook,
    Knight,
    Bishop,
    Pawn
};

enum class PieceColor
{
    White,
    Black
};

constexpr PieceColor nextColor(PieceColor color)
{
    return color == PieceColor::White ? PieceColor::Black : PieceColor::White;
}

struct Piece
{
    PieceType type;
    PieceColor color;
};

struct MoveRecord
{
    int moveNumber;
    PieceColor color;
    PieceType piece;
    Position from;
    Position to;
    optional<PieceType> captured;
    string coordKey;   // e.g. "e2e4" (used for opening detection)
    string notation;   // e.g. "e2-e4", "Ng1-f3", "O-O", "Qd1xh5+"
};

struct PlayerInfo
{
    string name;
    int initialRating;
    int rating;
};

class Board
{
private:
    array<array<optional<Piece>, 8>, 8> board;

    bool isPathClear(Position from, Position to) const
    {
        int dx = static_cast<int>(to.x) - static_cast<int>(from.x);
        int dy = static_cast<int>(to.y) - static_cast<int>(from.y);
        int stepX = (dx > 0) - (dx < 0);
        int stepY = (dy > 0) - (dy < 0);

        int x = static_cast<int>(from.x) + stepX,
            y = static_cast<int>(from.y) + stepY;

        while (x != static_cast<int>(to.x) || y != static_cast<int>(to.y))
        {
            if (board[y][x].has_value())
                return false;
            x += stepX;
            y += stepY;
        }
        return true;
    }

    static string squareName(Position p)
    {
        return string{static_cast<char>('a' + p.x), static_cast<char>('1' + p.y)};
    }

    static string pieceSymbol(PieceType t)
    {
        switch (t)
        {
        case PieceType::Queen:  return "Q";
        case PieceType::King:   return "K";
        case PieceType::Rook:   return "R";
        case PieceType::Knight: return "N";
        case PieceType::Bishop: return "B";
        case PieceType::Pawn:   return "";
        }
        return "";
    }

    static string pieceName(PieceType t)
    {
        switch (t)
        {
        case PieceType::Queen:  return "Queen";
        case PieceType::King:   return "King";
        case PieceType::Rook:   return "Rook";
        case PieceType::Knight: return "Knight";
        case PieceType::Bishop: return "Bishop";
        case PieceType::Pawn:   return "Pawn";
        }
        return "Piece";
    }

    static int pieceValue(PieceType t)
    {
        switch (t)
        {
        case PieceType::Queen:  return 9;
        case PieceType::Rook:   return 5;
        case PieceType::Bishop: return 3;
        case PieceType::Knight: return 3;
        case PieceType::Pawn:   return 1;
        case PieceType::King:   return 0;
        }
        return 0;
    }

    void updateEloRatings(double whiteScore)
    {
        if (ratingsUpdated)
            return;

        constexpr double K = 32.0;
        double expectedWhite = 1.0 / (1.0 + pow(10.0, (blackPlayer.rating - whitePlayer.rating) / 400.0));
        int delta = static_cast<int>(lround(K * (whiteScore - expectedWhite)));

        whitePlayer.rating += delta;
        blackPlayer.rating -= delta;
        ratingsUpdated = true;
    }

public:
    PieceColor turn = PieceColor::White;
    optional<Position> enPassant;
    bool whiteKingSide = true, whiteQueenSide = true,
         blackKingSide = true, blackQueenSide = true;

    vector<MoveRecord> history;
    PlayerInfo whitePlayer{"White", 1200, 1200};
    PlayerInfo blackPlayer{"Black", 1200, 1200};
    bool ratingsUpdated = false;

    bool canPieceMove(Position from, Position to) const
    {
        if (from == to)
            return false;

        const optional<Piece> &piece = board[from.y][from.x];
        const optional<Piece> &target = board[to.y][to.x];

        if (!piece.has_value())
            return false;
        if (target.has_value() && target->color == piece->color)
            return false;

        int dx = static_cast<int>(to.x) - static_cast<int>(from.x);
        int dy = static_cast<int>(to.y) - static_cast<int>(from.y);
        int adx = abs(dx), ady = abs(dy);

        switch (piece->type)
        {
        case PieceType::Rook:
            return (dx == 0 || dy == 0) && isPathClear(from, to);

        case PieceType::Bishop:
            return adx == ady && isPathClear(from, to);

        case PieceType::Queen:
            return (dx == 0 || dy == 0 || adx == ady) && isPathClear(from, to);

        case PieceType::Knight:
            return (adx == 1 && ady == 2) || (adx == 2 && ady == 1);

        case PieceType::King:
            return (adx <= 1 && ady <= 1) || canCastle(from, to);

        case PieceType::Pawn:
        {
            bool white = piece->color == PieceColor::White;
            int dir = white ? 1 : -1;
            unsigned startRank = white ? 1 : 6;

            if (dx == 0 && dy == dir)
                return !target.has_value();

            if (dx == 0 && dy == 2 * dir && from.y == startRank)
                return !target.has_value() && !board[from.y + dir][from.x].has_value();

            if (adx == 1 && dy == dir)
                return target.has_value() || (enPassant.has_value() && enPassant.value() == to);

            return false;
        }
        }
        return false;
    }

    void applyMove(Position from, Position to, PieceType promo)
    {
        optional<Piece> piece = board[from.y][from.x];

        if (piece->type == PieceType::Pawn && from.x != to.x && !board[to.y][to.x].has_value())
            board[from.y][to.x].reset();

        if (piece->type == PieceType::King && abs(static_cast<int>(to.x) - static_cast<int>(from.x)) == 2)
        {
            unsigned rookFrom = to.x > from.x ? 7 : 0;
            unsigned rookTo = to.x > from.x ? 5 : 3;
            board[from.y][rookTo] = board[from.y][rookFrom];
            board[from.y][rookFrom].reset();
        }

        if (piece->type == PieceType::Pawn && (to.y == 0 || to.y == 7))
            piece->type = promo;

        board[to.y][to.x] = piece;
        board[from.y][from.x].reset();
    }

    bool canCastle(Position from, Position to) const
    {
        const Piece &king = *board[from.y][from.x];
        bool white = king.color == PieceColor::White;
        unsigned rank = white ? 0 : 7;

        if (from.x != 4 || from.y != rank || to.y != rank)
            return false;

        bool kingSide = (to.x == 6);
        bool queenSide = (to.x == 2);
        if (!kingSide && !queenSide)
            return false;

        bool hasRight = white ? (kingSide ? whiteKingSide : whiteQueenSide)
                              : (kingSide ? blackKingSide : blackQueenSide);
        const optional<Piece> &rook = board[rank][kingSide ? 7 : 0];
        if (!hasRight || !rook.has_value() || rook->type != PieceType::Rook || rook->color != king.color)
            return false;

        if (!isPathClear(from, Position{kingSide ? 7u : 0u, rank}))
            return false;

        Position pass{kingSide ? 5u : 3u, rank};
        return !isInCheck(king.color) && isLegalMove(from, pass);
    }

    bool isLegalMove(Position from, Position to) const
    {
        if (!canPieceMove(from, to))
            return false;

        Board copy = *this;
        PieceColor movingColor = copy.board[from.y][from.x]->color;
        copy.applyMove(from, to, PieceType::Queen);
        return !copy.isInCheck(movingColor);
    }

    optional<Piece> &operator[](string_view strPos)
    {
        unsigned file = strPos[0] - 'a',
                 rank = strPos[1] - '1';

        return board[rank][file];
    }

    array<optional<Piece>, 8> &operator[](unsigned rank) { return board[rank]; }

    Board(string_view fen)
    {
        int rank = 7,
            file = 0;

        for (size_t i = 0; i < fen.size(); i++)
        {
            char ch = fen[i];

            if (ch == ' ')
            {
                turn = (fen[i + 1] == 'w') ? PieceColor::White : PieceColor::Black;
                return;
            }
            else if (ch == '/')
            {
                rank--;
                file = 0;
            }
            else if (ch >= '1' && ch <= '8')
                file += ch - '0';
            else
            {
                PieceType type = static_cast<PieceType>(static_cast<string_view>("qkrnbp").find(tolower(ch)));
                PieceColor color = isupper(ch) ? PieceColor::White : PieceColor::Black;
                board[rank][file] = {type, color};

                file++;
            }
        }
    }

    bool move(Position oldPos, Position newPos, PieceType promo = PieceType::Queen)
    {
        optional<Piece> &selectedPiece = board[oldPos.y][oldPos.x];

        if (!selectedPiece.has_value() ||
            selectedPiece->color != turn ||
            !isLegalMove(oldPos, newPos))
            return false;

        PieceType type = selectedPiece->type;
        PieceColor movingColor = selectedPiece->color;

        // Determine capture / castling / promotion before modifying board
        optional<PieceType> captured;
        if (board[newPos.y][newPos.x].has_value())
            captured = board[newPos.y][newPos.x]->type;
        else if (type == PieceType::Pawn && oldPos.x != newPos.x)
            captured = PieceType::Pawn; // En passant

        bool isCastle = (type == PieceType::King && abs(static_cast<int>(newPos.x) - static_cast<int>(oldPos.x)) == 2);
        bool isPromo = (type == PieceType::Pawn && (newPos.y == 0 || newPos.y == 7));

        string notation;
        if (isCastle)
            notation = (newPos.x > oldPos.x) ? "O-O" : "O-O-O";
        else
        {
            notation = pieceSymbol(type) + squareName(oldPos) + (captured.has_value() ? "x" : "-") + squareName(newPos);
            if (isPromo)
                notation += "=" + pieceSymbol(promo);
        }

        if (type == PieceType::King)
        {
            if (turn == PieceColor::White)
                whiteKingSide = whiteQueenSide = false;
            else
                blackKingSide = blackQueenSide = false;
        }
        for (Position p : {oldPos, newPos})
        {
            if (p.y == 0 && p.x == 7) whiteKingSide = false;
            if (p.y == 0 && p.x == 0) whiteQueenSide = false;
            if (p.y == 7 && p.x == 7) blackKingSide = false;
            if (p.y == 7 && p.x == 0) blackQueenSide = false;
        }

        enPassant.reset();
        if (type == PieceType::Pawn && abs(static_cast<int>(newPos.y) - static_cast<int>(oldPos.y)) == 2)
            enPassant = Position{oldPos.x, (oldPos.y + newPos.y) / 2};

        applyMove(oldPos, newPos, promo);

        turn = nextColor(turn);

        bool check = isInCheck(turn);
        bool noLegal = !hasAnyLegalMove(turn);
        if (check && noLegal)
        {
            notation += "#";
            updateEloRatings(movingColor == PieceColor::White ? 1.0 : 0.0);
        }
        else if (!check && noLegal)
        {
            updateEloRatings(0.5); // Stalemate draw
        }
        else if (check)
        {
            notation += "+";
        }

        int moveNum = static_cast<int>(history.size()) / 2 + 1;
        history.push_back(MoveRecord{
            moveNum,
            movingColor,
            type,
            oldPos,
            newPos,
            captured,
            squareName(oldPos) + squareName(newPos),
            notation
        });

        return true;
    }

    optional<Position> findKing(PieceColor color) const
    {
        for (unsigned rank = 0; rank < 8; rank++)
        {
            for (unsigned file = 0; file < 8; file++)
            {
                const auto &piece = board[rank][file];
                if (piece.has_value() && piece->type == PieceType::King && piece->color == color)
                    return Position{file, rank};
            }
        }
        return nullopt;
    }

    bool isInCheck(PieceColor color) const
    {
        optional<Position> kingPos = findKing(color);
        if (!kingPos.has_value())
            return false;

        for (unsigned rank = 0; rank < 8; rank++)
        {
            for (unsigned file = 0; file < 8; file++)
            {
                const auto &piece = board[rank][file];
                if (piece.has_value() && piece->color != color && canPieceMove({file, rank}, kingPos.value()))
                    return true;
            }
        }
        return false;
    }

    bool hasAnyLegalMove(PieceColor color) const
    {
        for (unsigned fromRank = 0; fromRank < 8; fromRank++)
        {
            for (unsigned fromFile = 0; fromFile < 8; fromFile++)
            {
                const auto &from = board[fromRank][fromFile];
                if (from.has_value() && from->color == color)
                {
                    for (unsigned toRank = 0; toRank < 8; toRank++)
                    {
                        for (unsigned toFile = 0; toFile < 8; toFile++)
                        {
                            if (isLegalMove({fromFile, fromRank}, {toFile, toRank}))
                                return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    bool isCheckmate(PieceColor color) const
    {
        return isInCheck(color) && !hasAnyLegalMove(color);
    }

    bool isStalemate(PieceColor color) const
    {
        return !isInCheck(color) && !hasAnyLegalMove(color);
    }

    // Detects the opening from the move sequence and returns {Opening Name, Strategy}
    pair<string, string> detectOpeningStrategy() const
    {
        struct OpeningEntry
        {
            vector<string> moves;
            string name;
            string strategy;
        };

        static const vector<OpeningEntry> openings = {
            {{"e2e4", "e7e5", "g1f3", "b8c6", "f1c4"},
             "Italian Game",
             "Rapidly develop minor pieces, control the center, and pressure Black's f7 square."},
            {{"e2e4", "e7e5", "g1f3", "b8c6", "f1b5"},
             "Ruy Lopez (Spanish Opening)",
             "Pressure the knight defending e5 and build long-term central space."},
            {{"e2e4", "e7e5", "g1f3", "g8f6"},
             "Petrov's Defense",
             "Solid symmetrical counterattack on e4 aiming for a balanced middlegame."},
            {{"e2e4", "c7c5"},
             "Sicilian Defense",
             "Asymmetrical counterattack on the c-file; Black fights for d4 and queenside counterplay."},
            {{"e2e4", "e7e6"},
             "French Defense",
             "Build a resilient e6-d5 pawn chain and strike White's center with c5."},
            {{"e2e4", "c7c6"},
             "Caro-Kann Defense",
             "Support d5 solidly while keeping the light-squared bishop free."},
            {{"d2d4", "d7d5", "c2c4"},
             "Queen's Gambit",
             "Challenge Black's central d5 pawn with c4 to gain central space and open lines."},
            {{"d2d4", "g8f6", "c2c4"},
             "Indian Defense",
             "Flexible hypermodern control over e4 and d5 using pieces before committing pawns."},
            {{"e2e4", "e7e5"},
             "King's Pawn Opening",
             "Open center with fast piece development and early king safety (castling)."},
            {{"d2d4", "d7d5"},
             "Queen's Pawn Opening",
             "Closed, positional battle focused on central outposts and pawn breaks."}
        };

        for (const auto &entry : openings)
        {
            if (history.size() < entry.moves.size())
                continue;
            bool match = true;
            for (size_t i = 0; i < entry.moves.size(); i++)
            {
                if (history[i].coordKey != entry.moves[i])
                {
                    match = false;
                    break;
                }
            }
            if (match)
                return {entry.name, entry.strategy};
        }

        if (history.empty())
            return {"Not Started", "Open with e4 or d4 to claim the center, develop knights/bishops, and castle early."};

        return {"Custom / Irregular Opening", "Follow opening principles: control the center, develop minor pieces, and castle early."};
    }

    // Analyzes material and returns endgame phase + strategy advice
    string analyzeEndgameStrategy() const
    {
        int whiteMat = 0, blackMat = 0;
        int queens = 0, rooks = 0, minors = 0, pawns = 0;

        for (unsigned r = 0; r < 8; r++)
        {
            for (unsigned f = 0; f < 8; f++)
            {
                if (!board[r][f].has_value())
                    continue;
                const Piece &p = *board[r][f];
                int val = pieceValue(p.type);
                if (p.color == PieceColor::White)
                    whiteMat += val;
                else
                    blackMat += val;

                if (p.type == PieceType::Queen) queens++;
                else if (p.type == PieceType::Rook) rooks++;
                else if (p.type == PieceType::Bishop || p.type == PieceType::Knight) minors++;
                else if (p.type == PieceType::Pawn) pawns++;
            }
        }

        bool isEndgame = (queens == 0 && (whiteMat <= 13 && blackMat <= 13)) || (whiteMat + blackMat <= 16);
        ostringstream out;
        out << "Material Balance: White = " << whiteMat << " | Black = " << blackMat << "\n";

        if (!isEndgame)
        {
            string phase = (history.size() < 12) ? "Opening" : "Middlegame";
            out << "Game Phase: " << phase << "\n";
            out << "Strategy: ";
            if (whiteMat > blackMat)
                out << "White is ahead in material—trade pieces to simplify into a winning endgame.";
            else if (blackMat > whiteMat)
                out << "Black is ahead in material—trade pieces to simplify into a winning endgame.";
            else
                out << "Material is equal—fight for piece activity, open files, and king safety before entering an endgame.";
            return out.str();
        }

        out << "Game Phase: Endgame (";
        if (rooks == 0 && queens == 0 && minors == 0)
        {
            out << "King & Pawn Endgame)\n"
                << "Strategy: Activate your King toward the center, push passed pawns, and use opposition.";
        }
        else if (queens == 0 && minors == 0 && rooks > 0)
        {
            out << "Rook Endgame)\n"
                << "Strategy: Place rooks behind passed pawns, keep them active on the 7th rank, and cut off the enemy King.";
        }
        else if (queens > 0)
        {
            out << "Queen Endgame)\n"
                << "Strategy: Centralize the Queen, advance passed pawns carefully, and guard against perpetual check.";
        }
        else
        {
            out << "Minor Piece Endgame)\n"
                << "Strategy: Keep Bishops on open diagonals with pawns on both wings, or place Knights on central outposts.";
        }
        return out.str();
    }

    string generateReport() const
    {
        ostringstream report;
        report << "================ CHESS GAME REPORT ================\n";

        // 1. Game State / Outcome
        report << "Game Status: ";
        if (isCheckmate(PieceColor::White))
            report << "Checkmate - Black Wins\n";
        else if (isCheckmate(PieceColor::Black))
            report << "Checkmate - White Wins\n";
        else if (isStalemate(turn))
            report << "Stalemate - Draw\n";
        else
            report << (turn == PieceColor::White ? "In Progress (White to move)\n" : "In Progress (Black to move)\n");

        // 2. Player Ratings
        report << "\n--- Player Ratings (Elo) ---\n";
        report << whitePlayer.name << ": " << whitePlayer.rating
               << " (Start: " << whitePlayer.initialRating
               << ", Change: " << (whitePlayer.rating - whitePlayer.initialRating >= 0 ? "+" : "")
               << (whitePlayer.rating - whitePlayer.initialRating) << ")\n";
        report << blackPlayer.name << ": " << blackPlayer.rating
               << " (Start: " << blackPlayer.initialRating
               << ", Change: " << (blackPlayer.rating - blackPlayer.initialRating >= 0 ? "+" : "")
               << (blackPlayer.rating - blackPlayer.initialRating) << ")\n";

        // 3. Opening Strategy
        auto [openingName, openingStrat] = detectOpeningStrategy();
        report << "\n--- Opening Strategy ---\n";
        report << "Detected Opening: " << openingName << "\n";
        report << "Strategy: " << openingStrat << "\n";

        // 4. Endgame Strategy
        report << "\n--- Endgame & Material Strategy ---\n";
        report << analyzeEndgameStrategy() << "\n";

        // 5. Game History & Captures
        report << "\n--- Game History (" << history.size() << " half-moves) ---\n";
        if (history.empty())
        {
            report << "No moves played yet.\n";
        }
        else
        {
            for (size_t i = 0; i < history.size(); i += 2)
            {
                report << history[i].moveNumber << ". " << history[i].notation;
                if (i + 1 < history.size())
                    report << "   " << history[i + 1].notation;
                report << "\n";
            }

            report << "\nCaptures:\n  White captured: ";
            bool anyWhiteCap = false, anyBlackCap = false;
            for (const auto &m : history)
            {
                if (m.captured.has_value() && m.color == PieceColor::White)
                {
                    if (anyWhiteCap) report << ", ";
                    report << pieceName(*m.captured);
                    anyWhiteCap = true;
                }
            }
            if (!anyWhiteCap) report << "None";

            report << "\n  Black captured: ";
            for (const auto &m : history)
            {
                if (m.captured.has_value() && m.color == PieceColor::Black)
                {
                    if (anyBlackCap) report << ", ";
                    report << pieceName(*m.captured);
                    anyBlackCap = true;
                }
            }
            if (!anyBlackCap) report << "None";
            report << "\n";
        }

        report << "===================================================\n";
        return report.str();
    }

    bool saveReport(string_view filename = "game_report.txt") const
    {
        ofstream file{string(filename)};
        if (!file.is_open())
            return false;
        file << generateReport();
        return true;
    }
};