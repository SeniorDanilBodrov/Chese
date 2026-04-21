#include <algorithm>
#include <cctype>
#include <clocale>
#include <cstdlib>
#include <iostream>
#include <locale>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

enum class Color { White, Black };

class Board;

class Piece {
private:
    Color color_;

public:
    explicit Piece(Color color) : color_(color) {}
    virtual ~Piece() {}

    Color color() const { return color_; }
    virtual char symbol() const = 0;
    virtual bool canMove(const Board& board, int fromX, int fromY, int toX, int toY) const = 0;
    virtual string name() const = 0;
};

class Board {
private:
    vector<unique_ptr<Piece> > pieces_;
    Piece* cells_[8][8];

public:
    Board() { clear(); }

    void clear() {
        pieces_.clear();
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                cells_[y][x] = nullptr;
            }
        }
    }

    bool inBounds(int x, int y) const {
        return x >= 0 && x < 8 && y >= 0 && y < 8;
    }

    Piece* at(int x, int y) const {
        if (!inBounds(x, y)) {
            return nullptr;
        }
        return cells_[y][x];
    }

    bool isEmpty(int x, int y) const {
        return at(x, y) == nullptr;
    }

    bool hasEnemy(int x, int y, Color color) const {
        Piece* p = at(x, y);
        return p != nullptr && p->color() != color;
    }

    bool hasFriendly(int x, int y, Color color) const {
        Piece* p = at(x, y);
        return p != nullptr && p->color() == color;
    }

    bool isPathClear(int fromX, int fromY, int toX, int toY) const {
        int stepX = (toX > fromX) ? 1 : (toX < fromX ? -1 : 0);
        int stepY = (toY > fromY) ? 1 : (toY < fromY ? -1 : 0);

        int x = fromX + stepX;
        int y = fromY + stepY;
        while (x != toX || y != toY) {
            if (!isEmpty(x, y)) {
                return false;
            }
            x += stepX;
            y += stepY;
        }
        return true;
    }

    bool place(unique_ptr<Piece> piece, int x, int y) {
        if (!inBounds(x, y) || !isEmpty(x, y)) {
            return false;
        }
        cells_[y][x] = piece.get();
        pieces_.push_back(move(piece));
        return true;
    }

    bool movePiece(int fromX, int fromY, int toX, int toY, string& reason) {
        if (!inBounds(fromX, fromY) || !inBounds(toX, toY)) {
            reason = "Координаты вне доски.";
            return false;
        }
        if (fromX == toX && fromY == toY) {
            reason = "Начальная и конечная позиции совпадают.";
            return false;
        }

        Piece* moving = at(fromX, fromY);
        if (!moving) {
            reason = "На начальной позиции нет фигуры.";
            return false;
        }
        if (hasFriendly(toX, toY, moving->color())) {
            reason = "Нельзя бить свою фигуру.";
            return false;
        }
        if (!moving->canMove(*this, fromX, fromY, toX, toY)) {
            reason = "Ход не соответствует правилам для выбранной фигуры.";
            return false;
        }

        Piece* target = at(toX, toY);
        if (target != nullptr) {
            for (vector<unique_ptr<Piece> >::iterator it = pieces_.begin(); it != pieces_.end(); ++it) {
                if (it->get() == target) {
                    pieces_.erase(it);
                    break;
                }
            }
        }

        cells_[toY][toX] = moving;
        cells_[fromY][fromX] = nullptr;
        reason = "Ход выполнен.";
        return true;
    }

    int countKings(Color color) const {
        int count = 0;
        for (size_t i = 0; i < pieces_.size(); ++i) {
            const Piece* p = pieces_[i].get();
            if (toupper(p->symbol()) == 'K' && p->color() == color) {
                ++count;
            }
        }
        return count;
    }

    void print() const {
        cout << "\n    a b c d e f g h\n";
        cout << "  +-----------------+\n";
        for (int y = 7; y >= 0; --y) {
            cout << y + 1 << " | ";
            for (int x = 0; x < 8; ++x) {
                Piece* p = at(x, y);
                if (!p) {
                    cout << ". ";
                } else {
                    char s = p->symbol();
                    cout << s << ' ';
                }
            }
            cout << "| " << y + 1 << '\n';
        }
        cout << "  +-----------------+\n";
        cout << "    a b c d e f g h\n\n";
    }

    void setupClassic();
};

class King : public Piece {
public:
    explicit King(Color color) : Piece(color) {}

    char symbol() const { return color() == Color::White ? 'K' : 'k'; }
    string name() const { return "Король"; }

    bool canMove(const Board&, int fromX, int fromY, int toX, int toY) const {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        return dx <= 1 && dy <= 1;
    }
};

class Queen : public Piece {
public:
    explicit Queen(Color color) : Piece(color) {}

    char symbol() const { return color() == Color::White ? 'Q' : 'q'; }
    string name() const { return "Ферзь"; }

    bool canMove(const Board& board, int fromX, int fromY, int toX, int toY) const {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        bool line = fromX == toX || fromY == toY;
        bool diagonal = dx == dy;
        return (line || diagonal) && board.isPathClear(fromX, fromY, toX, toY);
    }
};

class Rook : public Piece {
public:
    explicit Rook(Color color) : Piece(color) {}

    char symbol() const { return color() == Color::White ? 'R' : 'r'; }
    string name() const { return "Ладья"; }

    bool canMove(const Board& board, int fromX, int fromY, int toX, int toY) const {
        bool line = fromX == toX || fromY == toY;
        return line && board.isPathClear(fromX, fromY, toX, toY);
    }
};

class Bishop : public Piece {
public:
    explicit Bishop(Color color) : Piece(color) {}

    char symbol() const { return color() == Color::White ? 'B' : 'b'; }
    string name() const { return "Слон"; }

    bool canMove(const Board& board, int fromX, int fromY, int toX, int toY) const {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        return dx == dy && board.isPathClear(fromX, fromY, toX, toY);
    }
};

class Knight : public Piece {
public:
    explicit Knight(Color color) : Piece(color) {}

    char symbol() const { return color() == Color::White ? 'N' : 'n'; }
    string name() const { return "Конь"; }

    bool canMove(const Board&, int fromX, int fromY, int toX, int toY) const {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        return (dx == 2 && dy == 1) || (dx == 1 && dy == 2);
    }
};

class Pawn : public Piece {
public:
    explicit Pawn(Color color) : Piece(color) {}

    char symbol() const { return color() == Color::White ? 'P' : 'p'; }
    string name() const { return "Пешка"; }

    bool canMove(const Board& board, int fromX, int fromY, int toX, int toY) const {
        int direction = (color() == Color::White) ? 1 : -1;
        int startRank = (color() == Color::White) ? 1 : 6;
        int dx = toX - fromX;
        int dy = toY - fromY;

        if (dx == 0 && dy == direction && board.isEmpty(toX, toY)) {
            return true;
        }

        if (dx == 0 && dy == 2 * direction && fromY == startRank && board.isEmpty(toX, toY) &&
            board.isEmpty(fromX, fromY + direction)) {
            return true;
        }

        if (abs(dx) == 1 && dy == direction && board.hasEnemy(toX, toY, color())) {
            return true;
        }

        return false;
    }
};

void Board::setupClassic() {
    clear();
    for (int x = 0; x < 8; ++x) {
        place(unique_ptr<Piece>(new Pawn(Color::White)), x, 1);
        place(unique_ptr<Piece>(new Pawn(Color::Black)), x, 6);
    }

    place(unique_ptr<Piece>(new Rook(Color::White)), 0, 0);
    place(unique_ptr<Piece>(new Knight(Color::White)), 1, 0);
    place(unique_ptr<Piece>(new Bishop(Color::White)), 2, 0);
    place(unique_ptr<Piece>(new Queen(Color::White)), 3, 0);
    place(unique_ptr<Piece>(new King(Color::White)), 4, 0);
    place(unique_ptr<Piece>(new Bishop(Color::White)), 5, 0);
    place(unique_ptr<Piece>(new Knight(Color::White)), 6, 0);
    place(unique_ptr<Piece>(new Rook(Color::White)), 7, 0);

    place(unique_ptr<Piece>(new Rook(Color::Black)), 0, 7);
    place(unique_ptr<Piece>(new Knight(Color::Black)), 1, 7);
    place(unique_ptr<Piece>(new Bishop(Color::Black)), 2, 7);
    place(unique_ptr<Piece>(new Queen(Color::Black)), 3, 7);
    place(unique_ptr<Piece>(new King(Color::Black)), 4, 7);
    place(unique_ptr<Piece>(new Bishop(Color::Black)), 5, 7);
    place(unique_ptr<Piece>(new Knight(Color::Black)), 6, 7);
    place(unique_ptr<Piece>(new Rook(Color::Black)), 7, 7);
}

bool parseSquare(const string& input, int& x, int& y) {
    if (input.size() != 2) {
        return false;
    }
    char file = static_cast<char>(tolower(input[0]));
    char rank = input[1];
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
        return false;
    }
    x = file - 'a';
    y = rank - '1';
    return true;
}

bool parseMove(const string& moveText, int& fromX, int& fromY, int& toX, int& toY) {
    if (moveText.size() != 5 || moveText[2] != '-') {
        return false;
    }
    return parseSquare(moveText.substr(0, 2), fromX, fromY) && parseSquare(moveText.substr(3, 2), toX, toY);
}

unique_ptr<Piece> makePiece(char pieceCode, Color color) {
    switch (toupper(pieceCode)) {
        case 'K':
            return unique_ptr<Piece>(new King(color));
        case 'Q':
            return unique_ptr<Piece>(new Queen(color));
        case 'R':
            return unique_ptr<Piece>(new Rook(color));
        case 'B':
            return unique_ptr<Piece>(new Bishop(color));
        case 'N':
            return unique_ptr<Piece>(new Knight(color));
        case 'P':
            return unique_ptr<Piece>(new Pawn(color));
        default:
            return unique_ptr<Piece>();
    }
}

bool configureCustom(Board& board) {
    board.clear();
    cout << "\nРежим ручной расстановки.\n";
    cout << "Формат: <цвет> <фигура> <позиция>\n";
    cout << "Цвет: w или b. Фигура: K Q R B N P. Позиция: a1..h8\n";
    cout << "Команды: готово - завершить, очистить - очистить доску.\n\n";

    while (true) {
        board.print();
        cout << "настройка> ";
        string line;
        getline(cin, line);
        if (!cin) {
            return false;
        }

        if (line == "готово") {
            if (board.countKings(Color::White) != 1 || board.countKings(Color::Black) != 1) {
                cout << "Ошибка: на доске должен быть ровно один белый и один черный король.\n";
                continue;
            }
            return true;
        }
        if (line == "очистить") {
            board.clear();
            continue;
        }

        istringstream iss(line);
        char colorCode, pieceCode;
        string square;
        if (!(iss >> colorCode >> pieceCode >> square)) {
            cout << "Неверный формат. Пример: w K e1\n";
            continue;
        }

        Color color;
        colorCode = static_cast<char>(tolower(colorCode));
        if (colorCode == 'w') {
            color = Color::White;
        } else if (colorCode == 'b') {
            color = Color::Black;
        } else {
            cout << "Неизвестный цвет.\n";
            continue;
        }

        int x, y;
        if (!parseSquare(square, x, y)) {
            cout << "Некорректная позиция.\n";
            continue;
        }

        unique_ptr<Piece> piece = makePiece(pieceCode, color);
        if (!piece) {
            cout << "Некорректный код фигуры.\n";
            continue;
        }

        if (!board.place(move(piece), x, y)) {
            cout << "Клетка занята или вне доски.\n";
            continue;
        }
    }
}

void gameLoop(Board& board) {
    while (true) {
        board.print();
        cout << "Введите ход (например e2-e4), настройка, сброс, выход: ";
        string input;
        getline(cin, input);
        if (!cin) {
            break;
        }

        if (input == "выход") {
            break;
        }
        if (input == "сброс") {
            board.setupClassic();
            continue;
        }
        if (input == "настройка") {
            configureCustom(board);
            continue;
        }

        int fx, fy, tx, ty;
        if (!parseMove(input, fx, fy, tx, ty)) {
            cout << "Неверный формат хода. Используйте вид e2-e4.\n";
            continue;
        }

        string reason;
        if (board.movePiece(fx, fy, tx, ty, reason)) {
            cout << "OK: " << reason << "\n";
        } else {
            cout << "Ошибка: " << reason << "\n";
        }
    }
}

int main() {
    try {
        setlocale(LC_ALL, "");
        locale::global(locale(""));
        system("chcp 65001 > nul");
        cout.imbue(locale());
        cin.imbue(locale());
        cerr.imbue(locale());

        Board board;
        board.setupClassic();
        cout << "Проверка корректности ходов в шахматах\n";
        cout << "Команды: ход(e2-e4), настройка, сброс, выход\n";
        gameLoop(board);
        cout << "Работа завершена.\n";
    } catch (const exception& ex) {
        cerr << "Критическая ошибка: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
