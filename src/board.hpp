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

constexpr PieceColor nextColor(PieceColor color) { return color == PieceColor::White
                                                              ? PieceColor::Black
                                                              : PieceColor::White; }

struct Piece
{
    PieceType type;
    PieceColor color;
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

        int x = from.x + stepX,
            y = from.y + stepY;

        while (x != static_cast<int>(to.x) || y != static_cast<int>(to.y))
        {
            if (board[y][x].has_value())
                return false;
            x += stepX;
            y += stepY;
        }
        return true;
    }
public:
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
            return (adx <= 1 && ady <= 1) || canCastle(from, to);//changed from "return adx <= 1 && ady <= 1;" Zeyad

        case PieceType::Pawn:
        {
            bool white = piece->color == PieceColor::White;
            int dir = white ? 1 : -1;
            unsigned startRank = white ? 1 : 6;

            if (dx == 0 && dy == dir)                       // one step forward
                return !target.has_value();

            if (dx == 0 && dy == 2 * dir && from.y == startRank) // two steps from start
                return !target.has_value() && !board[from.y + dir][from.x].has_value();

            if (adx == 1 && dy == dir)                      // diagonal capture
                return target.has_value() || (enPassant.has_value() && enPassant.value() == to);//changed from "return target.has_value();" Zeyad

            return false;
        }
        }
        return false;
    }
    // Moves the pieces only. It handles en passant, castling and promotion.
    void applyMove(Position from, Position to, PieceType promo)//Added by Zeyad 
    {
        optional<Piece> piece = board[from.y][from.x];

        // En passant: a pawn moves diagonally to an empty square -> remove the captured pawn
        if (piece->type == PieceType::Pawn && from.x != to.x && !board[to.y][to.x].has_value())
            board[from.y][to.x].reset();

        // Castling: the king moves two squares -> move the rook too
        if (piece->type == PieceType::King && abs(static_cast<int>(to.x) - static_cast<int>(from.x)) == 2)
        {
            unsigned rookFrom = to.x > from.x ? 7 : 0;
            unsigned rookTo = to.x > from.x ? 5 : 3;
            board[from.y][rookTo] = board[from.y][rookFrom];
            board[from.y][rookFrom].reset();
        }

        // Promotion: a pawn reached the last row -> change it to the chosen piece
        if (piece->type == PieceType::Pawn && (to.y == 0 || to.y == 7))
            piece->type = promo;

        board[to.y][to.x] = piece;
        board[from.y][from.x].reset();
    }

    // Can the king castle from 'from' to 'to'?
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

        // 1) The king and the rook did not move before, and the rook is still there
        bool hasRight = white ? (kingSide ? whiteKingSide : whiteQueenSide)
                              : (kingSide ? blackKingSide : blackQueenSide);
        const optional<Piece> &rook = board[rank][kingSide ? 7 : 0];
        if (!hasRight || !rook.has_value() || rook->type != PieceType::Rook || rook->color != king.color)
            return false;

        // 2) The squares between the king and the rook are empty
        if (!isPathClear(from, Position{kingSide ? 7u : 0u, rank}))
            return false;

        // 3) The king is not in check, and he does not pass through an attacked square
        Position pass{kingSide ? 5u : 3u, rank};
        return !isInCheck(king.color) && isLegalMove(from, pass);
    }//Till here Zeyad
    bool isLegalMove(Position from, Position to) const{
        if (!canPieceMove(from, to)) {
            return false;
        }
        
        Board copy = *this;
        PieceColor movingColor = copy.board[from.y][from.x]->color;
            copy.applyMove(from, to, PieceType::Queen);//changed by Zeyad
        return !copy.isInCheck(movingColor);
    }

    PieceColor turn;
    // the square where en passant capture is possible (empty if none)
        optional<Position> enPassant; // Added by Zeyad
    bool whiteKingSide = true, whiteQueenSide = true, 
    // castling rights: true = still allowed
         blackKingSide = true, blackQueenSide = true; // Till here Zeyad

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

       bool move(Position oldPos, Position newPos, PieceType promo = PieceType::Queen)//changed the whole 'move' zeyad
    {
        optional<Piece> &selectedPiece = board[oldPos.y][oldPos.x];

        if (!selectedPiece.has_value() ||
            selectedPiece->color != turn ||
            !isLegalMove(oldPos, newPos))
            return false;

        PieceType type = selectedPiece->type;  // save the type before the piece moves

        // If the king moved, he loses both castling rights
        if (type == PieceType::King)
        {
            if (turn == PieceColor::White)
                whiteKingSide = whiteQueenSide = false;
            else
                blackKingSide = blackQueenSide = false;
        }
        // If a rook moved from its corner (or was captured there), that side loses its right
        for (Position p : {oldPos, newPos})
        {
            if (p.y == 0 && p.x == 7) whiteKingSide = false;
            if (p.y == 0 && p.x == 0) whiteQueenSide = false;
            if (p.y == 7 && p.x == 7) blackKingSide = false;
            if (p.y == 7 && p.x == 0) blackQueenSide = false;
        }

        // En passant: if a pawn moved two squares, remember the square it jumped over
        enPassant.reset();
        if (type == PieceType::Pawn && abs(static_cast<int>(newPos.y) - static_cast<int>(oldPos.y)) == 2)
            enPassant = Position{oldPos.x, (oldPos.y + newPos.y) / 2};

        applyMove(oldPos, newPos, promo);

        turn = nextColor(turn);

        return true;
    }//till here zeyad

    optional<Position> findKing(PieceColor color) const {
        for (unsigned rank = 0; rank < 8; rank++) {
            for (unsigned file = 0; file < 8; file++ ) {
                const auto &piece = board[rank][file];
                
                if (piece.has_value() && piece->type == PieceType::King && piece->color == color) {
                    return Position{file, rank};
                }
            }
        }
        return nullopt;
    }

    bool isInCheck(PieceColor color) const {
        optional<Position> kingPos = findKing(color);
        if (!kingPos.has_value()) {
            return false;
        }
        for (unsigned rank = 0; rank < 8; rank++) {
            for (unsigned file = 0; file < 8; file++ ) {
                const auto &piece = board[rank][file];
                
                if (piece.has_value() && piece->color != color && canPieceMove({file, rank}, kingPos.value())) {
                    return true;
                }
            }
        }
        return false;
    }

    bool hasAnyLegalMove(PieceColor color) const{
        for (unsigned fromRank = 0; fromRank < 8; fromRank++) {
            for (unsigned fromFile = 0; fromFile < 8; fromFile++) {
                
                const auto &from = board[fromRank][fromFile];

                if (from.has_value() && from->color == color) {
                    for (unsigned toRank = 0; toRank < 8; toRank ++) {
                        for (unsigned toFile = 0; toFile < 8; toFile ++) {
                            
                            if (isLegalMove({fromFile, fromRank}, {toFile, toRank})) {
                                return true;
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    bool isCheckmate(PieceColor color) const {
        if (isInCheck(color) && !hasAnyLegalMove(color)) {
            return true;
        }
        return false;
    }

    bool isStalemate(PieceColor color) const {
        if (!isInCheck(color) && !hasAnyLegalMove(color)) {
            return true;
        }
        return false;
    }

};
