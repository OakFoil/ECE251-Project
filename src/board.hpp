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

public:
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

        for (auto ch : fen)
            if (ch == ' ')
                return;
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

    bool move(Position oldPos, Position newPos)
    {
        optional<Piece> &selectedPiece = board[oldPos.y][oldPos.x],
                        &clickedPiece = board[newPos.y][newPos.x];

        if (!selectedPiece.has_value() ||
            selectedPiece->color != turn ||
            clickedPiece.has_value() && clickedPiece->color == selectedPiece->color)
            return false;

        clickedPiece = selectedPiece;
        selectedPiece.reset();

        turn = nextColor(turn);

        return true;
    }
};
