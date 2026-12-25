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
            return adx <= 1 && ady <= 1;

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
                return target.has_value();

            return false;
        }
        }
        return false;
    }

    bool isLegalMove(Position from, Position to) const{
        if (!canPieceMove(from, to)) {
            return false;
        }
        
        Board copy = *this;
        PieceColor movingColor = copy.board[from.y][from.x]->color;
        copy.board[to.y][to.x] = copy.board[from.y][from.x];
        copy.board[from.y][from.x].reset();
        return !copy.isInCheck(movingColor);
    }

    PieceColor turn;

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

    bool move(Position oldPos, Position newPos)
    {
        optional<Piece> &selectedPiece = board[oldPos.y][oldPos.x],
                        &clickedPiece = board[newPos.y][newPos.x];

        if (!selectedPiece.has_value() ||
            selectedPiece->color != turn ||
                !isLegalMove(oldPos, newPos))
                 return false;

        clickedPiece = selectedPiece;
        selectedPiece.reset();

        turn = nextColor(turn);

        return true;
    }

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
