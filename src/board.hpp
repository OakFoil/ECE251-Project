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
};
