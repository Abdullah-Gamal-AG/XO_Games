#include "games.h"
#include "constants.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>

namespace
{
    template <typename T>
    std::vector<bgf::Move<T>> empty_cell_moves(
        const bgf::Board<T> &board, T symbol, T blank)
    {
        std::vector<bgf::Move<T>> moves;
        for (int row = 0; row < board.get_rows(); ++row)
        {
            for (int column = 0; column < board.get_columns(); ++column)
            {
                if (board.get_cell(row, column) == blank)
                    moves.emplace_back(row, column, symbol);
            }
        }
        return moves;
    }
}

NormalXOBoard::NormalXOBoard() : bgf::Board<char>(3, 3, BLANK) {}
bool NormalXOBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    board[x][y] = s;
    ++n_moves;
    return true;
}
bool NormalXOBoard::is_win(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s))
        {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}
bool NormalXOBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> NormalXOBoard::get_valid_moves(char symbol) const
{
    return empty_cell_moves(*this, symbol, BLANK);
}

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}
bool SUSBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    int points = 0;
    char s = move.get_symbol();

    if (s != 'S' && s != 'U')
        return false;

    if (!in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    board[x][y] = s;
    ++n_moves;

    if (board[x][0] == 'S' && board[x][1] == 'U' && board[x][2] == 'S')
        points++;
    if (board[0][y] == 'S' && board[1][y] == 'U' && board[2][y] == 'S')
        points++;
    if (x == y && board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S')
        points++;
    if ((x + y) == 2 && board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S')
        points++;
    if (s == 'S')
        s_score += points;
    else
        u_score += points;

    return true;
}
bool SUSBoard::is_win(const bgf::Player<char> &player) const
{
    if (n_moves != 9)
        return false;

    return player.get_symbol() == 'U' ? u_score > s_score : s_score > u_score;
}
bool SUSBoard::is_lose(const bgf::Player<char> &player) const
{
    if (n_moves != 9)
        return false;

    return player.get_symbol() == 'S' ? u_score > s_score : s_score > u_score;
}
bool SUSBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && s_score == u_score;
}
std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const
{
    return empty_cell_moves(*this, symbol, BLANK);
}

SUSSmartPlayer::SUSSmartPlayer(const std::string &name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int SUSSmartPlayer::minimax(const SUSBoard &board, bool myTurn) const
{
    if (board.is_win(*this))
        return 1;
    if (board.is_lose(*this))
        return -1;
    if (board.is_draw(*this))
        return 0;

    char opponent = get_symbol() == 'S' ? 'U' : 'S';
    char current = myTurn ? get_symbol() : opponent;

    int best = myTurn ? -1 : 1;

    for (const auto &move : board.get_valid_moves(current))
    {
        SUSBoard next = board;
        next.update_board(move);

        int score = minimax(next, !myTurn);

        if (myTurn && score > best)
            best = score;
        if (!myTurn && score < best)
            best = score;

        if (myTurn && best == 1)
            break;
        if (!myTurn && best == -1)
            break;
    }
    return best;
}
std::optional<bgf::Move<char>> SUSSmartPlayer::choose_move()
{
    const auto *board =
        dynamic_cast<const SUSBoard *>(get_board_ptr());

    if (!board || board->game_is_over(*this))
        return std::nullopt;

    int best = -2;
    std::optional<bgf::Move<char>> choice;

    for (const auto &move : board->get_valid_moves(get_symbol()))
    {
        SUSBoard next = *board;
        next.update_board(move);

        int score = minimax(next, false);

        if (score > best)
        {
            best = score;
            choice = move;
        }

        if (best == 1)
            break;
    }
    return choice;
}

FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, BLANK) {}
bool FourInARowBoard::update_board(const bgf::Move<char> &move)
{
    int y = move.get_y();
    char s = move.get_symbol();

    if (s != 'X' && s != 'O')
        return false;

    if (y < 0 || y >= columns)
        return false;

    for (int x = rows - 1; x >= 0; x--)
    {
        if (board[x][y] == BLANK)
        {
            board[x][y] = s;
            ++n_moves;
            return true;
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();

    for (int x = 0; x < 6; x++)
    {
        for (int y = 0; y <= 3; y++)
        {
            if (board[x][y] == s && board[x][y + 1] == s && board[x][y + 2] == s && board[x][y + 3] == s)
                return true;
        }
    }
    for (int x = 0; x < 3; x++)
    {
        for (int y = 0; y <= 6; y++)
        {
            if (board[x][y] == s && board[x + 1][y] == s && board[x + 2][y] == s && board[x + 3][y] == s)
                return true;
        }
    }
    for (int x = 0; x < 3; x++)
    {
        for (int y = 0; y <= 3; y++)
        {
            if (board[x][y] == s && board[x + 1][y + 1] == s && board[x + 2][y + 2] == s && board[x + 3][y + 3] == s)
                return true;
        }
    }
    for (int x = 0; x < 3; x++)
    {
        for (int y = 6; y >= 3; y--)
        {
            if (board[x][y] == s && board[x + 1][y - 1] == s && board[x + 2][y - 2] == s && board[x + 3][y - 3] == s)
                return true;
        }
    }
    return false;
}
bool FourInARowBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 42 && !is_win(player);
}
std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns); // can only place a symbol in a column in the most-bottom cell of this column => at most 7 moves

    for (int y = 0; y < columns; ++y)
    {
        if (board[0][y] == BLANK)
            moves.emplace_back(0, y, symbol);
    }
    return moves;
}
FourInARowSmartPlayer::FourInARowSmartPlayer(const std::string &name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int FourInARowSmartPlayer::evaluate_board(
    const FourInARowBoard &board) const
{
    int score = 0;
    int weights[] = {0, 1, 10, 100, 1000};
    int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int x = 0; x < 6; ++x)
        for (int y = 0; y < 7; ++y)
            for (auto &dir : directions)
            {
                int dx = dir[0], dy = dir[1];

                if (!board.in_bounds(x + 3 * dx, y + 3 * dy))
                    continue;

                int mine = 0, enemy = 0;

                for (int k = 0; k < 4; ++k)
                {
                    char cell = board.get_cell(x + k * dx, y + k * dy);

                    if (cell == get_symbol())
                        ++mine;
                    else if (cell != BLANK)
                        ++enemy;
                }

                if (!enemy)
                    score += weights[mine];
                if (!mine)
                    score -= weights[enemy];
            }

    return score;
}
int FourInARowSmartPlayer::minimax(const FourInARowBoard &board, int depth, bool myTurn, int alpha, int beta) const
{
    char enemy = get_symbol() == 'X' ? 'O' : 'X';

    bgf::Player<char> opponent("Opponent", enemy, bgf::PlayerType::HUMAN);

    if (board.is_win(*this))
        return 100000 + depth;
    if (board.is_win(opponent))
        return -100000 - depth;
    if (board.get_n_moves() == 42)
        return 0;
    if (depth == 0)
        return evaluate_board(board);

    char current = myTurn ? get_symbol() : enemy;
    int best = myTurn ? -200000 : 200000;

    for (const auto &move : board.get_valid_moves(current))
    {
        FourInARowBoard next = board;
        next.update_board(move);

        int score = minimax(next, depth - 1, !myTurn, alpha, beta);

        best = myTurn ? std::max(best, score) : std::min(best, score);

        if (myTurn)
            alpha = std::max(alpha, best);
        else
            beta = std::min(beta, best);

        if (alpha >= beta)
            break;
    }
    return best;
}
std::optional<bgf::Move<char>> FourInARowSmartPlayer::choose_move()
{
    const auto *board = dynamic_cast<const FourInARowBoard *>(get_board_ptr());

    if (!board || board->game_is_over(*this))
        return std::nullopt;

    int best = -200000;
    std::optional<bgf::Move<char>> choice;

    for (const auto &move : board->get_valid_moves(get_symbol()))
    {
        FourInARowBoard next = *board;
        next.update_board(move);

        int score = minimax(next, 5, false, best, 200000);

        if (score > best)
        {
            best = score;
            choice = move;
        }
    }
    return choice;
}

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, BLANK) {}
bool FiveByFiveBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    int points = 0;
    char s = move.get_symbol();

    if (s != 'X' && s != 'O')
        return false;
        
    if (n_moves >= 24 || !in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    board[x][y] = s;
    ++n_moves;

    for (int x = 0; x < 5; x++)
    {
        for (int y = 0; y < 5; y++)
        {
            if (y + 2 < columns && board[x][y] == s && board[x][y + 1] == s && board[x][y + 2] == s)
                points++;
            if (x + 2 < rows && board[x][y] == s && board[x + 1][y] == s && board[x + 2][y] == s)
                points++;
            if (x + 2 < rows && y + 2 < columns && board[x][y] == s && board[x + 1][y + 1] == s && board[x + 2][y + 2] == s)
                points++;
            if (x + 2 < rows && y - 2 >= 0 && board[x][y] == s && board[x + 1][y - 1] == s && board[x + 2][y - 2] == s)
                points++;
        }
    }
    if (s == 'X')
        X_score = points;
    else
        O_score = points;

    return true;
}
bool FiveByFiveBoard::is_win(const bgf::Player<char> &player) const
{
    if (n_moves != 24)
        return false;

    return player.get_symbol() == 'X' ? X_score > O_score : O_score > X_score;
}
bool FiveByFiveBoard::is_lose(const bgf::Player<char> &player) const
{
    if (n_moves != 24)
        return false;

    return player.get_symbol() == 'O' ? X_score > O_score : O_score > X_score;
}
bool FiveByFiveBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 24 && X_score == O_score;
}
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const
{
    if (n_moves >= 24)
        return {};

    return empty_cell_moves(*this, symbol, BLANK);
}
int FiveByFiveSmartPlayer::minimax(const FiveByFiveBoard &b, int depth, bool myTurn) const
{
    if (depth == 0 || b.get_n_moves() == 24)
    {
        int diff = b.X_score - b.O_score;
        return get_symbol() == 'X' ? diff : -diff;
    }

    char enemy = get_symbol() == 'X' ? 'O' : 'X';
    char current = myTurn ? get_symbol() : enemy;
    int best = myTurn ? -100 : 100;

    for (const auto &move : b.get_valid_moves(current))
    {
        FiveByFiveBoard next = b;
        next.update_board(move);

        int score = minimax(next, depth - 1, !myTurn);

        best = myTurn ? std::max(best, score) : std::min(best, score);
    }
    return best;
}
std::optional<bgf::Move<char>> FiveByFiveSmartPlayer::choose_move()
{
    const auto *b = dynamic_cast<const FiveByFiveBoard *>(get_board_ptr());

    if (!b || b->game_is_over(*this))
        return std::nullopt;

    int best = -10000;
    std::optional<bgf::Move<char>> choice;

    for (const auto &move : b->get_valid_moves(get_symbol()))
    {
        FiveByFiveBoard next = *b;
        next.update_board(move);

        int distance = std::abs(move.get_x() - 2) + std::abs(move.get_y() - 2);
        int score = 10 * minimax(next, 2, false) - distance;

        if (score > best)
        {
            best = score;
            choice = move;
        }
    }
    return choice;
}

WordBoard::WordBoard() : bgf::Board<char>(3, 3, BLANK)
{
    std::ifstream file("dic.txt");

    if (!file)
        throw std::runtime_error("Cannot open dic.txt");

    std::string word;
    while (file >> word)
    {
        dictionary.insert(word);
    }
}
bool WordBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;
    if (!std::isalpha(static_cast<unsigned char>(s)))
        return false;

    s = static_cast<char>(std::toupper(static_cast<unsigned char>(s)));

    board[x][y] = s;
    ++n_moves;
    return true;
}
bool WordBoard::is_win(const bgf::Player<char> &player) const
{
    for (int i = 0; i < 3; i++)
    {
        std::string row{board[i][0], board[i][1], board[i][2]};
        std::string column{board[0][i], board[1][i], board[2][i]};

        if (dictionary.count(row) || dictionary.count(column))
            return true;
    }

    std::string diagonal{board[0][0], board[1][1], board[2][2]};
    std::string anti_diagonal{board[0][2], board[1][1], board[2][0]};

    return dictionary.count(diagonal) || dictionary.count(anti_diagonal);
}
bool WordBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int x = 0; x < rows; ++x)
    {
        for (int y = 0; y < columns; ++y)
        {
            if (board[x][y] == BLANK)
            {
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                    moves.emplace_back(x, y, letter);
            }
        }
    }
    return moves;
}
int WordSmartPlayer::minimax(
    WordBoard &b, int depth, bool myTurn) const
{
    if (b.is_win(*this))
        return myTurn ? -1 : 1;

    if (depth == 0 || b.get_n_moves() == 9)
        return 0;

    int best = myTurn ? -1 : 1;

    for (const auto &move : b.get_valid_moves(get_symbol()))
    {
        if (!b.update_board(move))
            continue;

        int score = minimax(b, depth - 1, !myTurn);
        b.board[move.get_x()][move.get_y()] = BLANK;
        --b.n_moves;

        best = myTurn ? std::max(best, score) : std::min(best, score);

        if (best == (myTurn ? 1 : -1))
            break;
    }
    return best;
}
std::optional<bgf::Move<char>> WordSmartPlayer::choose_move()
{
    const auto *b = dynamic_cast<const WordBoard *>(get_board_ptr());

    if (!b || b->game_is_over(*this))
        return std::nullopt;

    WordBoard trial = *b;
    int best = -2;
    std::optional<bgf::Move<char>> choice;

    for (const auto &move : b->get_valid_moves(get_symbol()))
    {
        if (!trial.update_board(move))
            continue;

        int score = minimax(trial, 1, false);
        trial.board[move.get_x()][move.get_y()] = BLANK;
        --trial.n_moves;

        if (score > best)
        {
            best = score;
            choice = move;
        }
        if (best == 1)
            break;
    }
    return choice;
}

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, BLANK) {}
bool MisereBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    board[x][y] = s;
    ++n_moves;
    return true;
}
bool MisereBoard::is_win(const bgf::Player<char> &) const
{
    return false;
}
bool MisereBoard::is_lose(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s))
        {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}
bool MisereBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_lose(player);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const
{
    return empty_cell_moves(*this, symbol, BLANK);
}

bool DiamondBoard::is_diamond_cell(int row, int column) const
{
    return row >= 0 && row < rows && column >= 0 && column < columns &&
           std::abs(row - 2) + std::abs(column - 2) <= 2;
}

std::vector<DiamondBoard::DiamondLine> DiamondBoard::matching_diamond_lines(
    char symbol, int length) const
{
    constexpr std::array<std::pair<int, int>, 4> directions = {{{0, 1}, {1, 0}, {1, 1}, {1, -1}}};
    std::vector<DiamondLine> lines;

    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            for (std::size_t directionIndex = 0;
                 directionIndex < directions.size(); ++directionIndex)
            {
                DiamondLine line{static_cast<int>(directionIndex), {}};
                bool matches = true;
                for (int index = 0; index < length; ++index)
                {
                    const int cellRow =
                        row + index * directions[directionIndex].first;
                    const int cellColumn =
                        column + index * directions[directionIndex].second;
                    if (!is_diamond_cell(cellRow, cellColumn) ||
                        board[cellRow][cellColumn] != symbol)
                    {
                        matches = false;
                        break;
                    }
                    line.cells.emplace_back(cellRow, cellColumn);
                }

                if (matches)
                    lines.push_back(std::move(line));
            }
        }
    }
    return lines;
}

DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, BLANK) {}

bool DiamondBoard::update_board(const bgf::Move<char> &move)
{
    const int row = move.get_x();
    const int column = move.get_y();
    if (!is_diamond_cell(row, column) || board[row][column] != BLANK)
        return false;

    board[row][column] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char> &player) const
{
    const auto threeMarkLines = matching_diamond_lines(player.get_symbol(), 3);
    const auto fourMarkLines = matching_diamond_lines(player.get_symbol(), 4);

    for (const DiamondLine &threeMarkLine : threeMarkLines)
    {
        for (const DiamondLine &fourMarkLine : fourMarkLines)
        {
            if (threeMarkLine.direction == fourMarkLine.direction)
                continue;

            const bool linesIntersect = std::any_of(
                threeMarkLine.cells.begin(), threeMarkLine.cells.end(),
                [&fourMarkLine](const auto &cell)
                {
                    return std::find(
                               fourMarkLine.cells.begin(),
                               fourMarkLine.cells.end(),
                               cell) != fourMarkLine.cells.end();
                });
            if (linesIntersect)
                return true;
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 13 && !is_win(player);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < 5; ++row)
    {
        for (int column = 0; column < 5; ++column)
        {
            if (is_diamond_cell(row, column) && board[row][column] == BLANK)
                moves.emplace_back(row, column, symbol);
        }
    }
    return moves;
}

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, BLANK)
{
    board[0] = {'O', 'X', 'O', 'X'};
    board[rows - 1] = {'X', 'O', 'X', 'O'};
}

bool FourByFourBoard::is_orthogonally_adjacent(
    int fromRow, int fromColumn, int toRow, int toColumn) const
{
    return (fromRow == toRow && std::abs(fromColumn - toColumn) == 1) ||
           (fromColumn == toColumn && std::abs(fromRow - toRow) == 1);
}

bool FourByFourBoard::update_board(const bgf::Move<char> &move)
{
    const auto origin = move.get_origin();
    const int toRow = move.get_x();
    const int toColumn = move.get_y();
    const char symbol = move.get_symbol();
    if (!origin)
        return false;

    const int fromRow = origin->first;
    const int fromColumn = origin->second;
    if (!in_bounds(fromRow, fromColumn) || !in_bounds(toRow, toColumn) ||
        board[fromRow][fromColumn] != symbol || board[toRow][toColumn] != BLANK ||
        !is_orthogonally_adjacent(fromRow, fromColumn, toRow, toColumn))
        return false;

    board[fromRow][fromColumn] = BLANK;
    board[toRow][toColumn] = symbol;
    ++n_moves;
    return true;
}

bool FourByFourBoard::has_three_in_a_row(char symbol) const
{
    constexpr std::array<std::pair<int, int>, 4> directions = {{{0, 1}, {1, 0}, {1, 1}, {1, -1}}};

    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            for (const auto &direction : directions)
            {
                bool matches = true;
                for (int index = 0; index < 3; ++index)
                {
                    const int cellRow = row + index * direction.first;
                    const int cellColumn = column + index * direction.second;
                    if (!in_bounds(cellRow, cellColumn) ||
                        board[cellRow][cellColumn] != symbol)
                    {
                        matches = false;
                        break;
                    }
                }
                if (matches)
                    return true;
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char> &player) const
{
    return has_three_in_a_row(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char> &player) const
{
    const char nextPlayerSymbol = player.get_symbol() == 'X' ? 'O' : 'X';
    return get_valid_moves(nextPlayerSymbol).empty();
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const
{
    constexpr std::array<std::pair<int, int>, 4> directions = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    std::vector<bgf::Move<char>> moves;

    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            if (board[row][column] != symbol)
                continue;

            for (const auto &direction : directions)
            {
                const int toRow = row + direction.first;
                const int toColumn = column + direction.second;
                if (in_bounds(toRow, toColumn) && board[toRow][toColumn] == BLANK)
                    moves.emplace_back(toRow, toColumn, symbol, row, column);
            }
        }
    }
    return moves;
}

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, BLANK) {}

bool PyramidBoard::is_pyramid_cell(int row, int column) const
{
    if (!in_bounds(row, column))
        return false;

    return (row == 0 && column == 2) ||
           (row == 1 && column >= 1 && column <= 3) ||
           row == 2;
}

bool PyramidBoard::update_board(const bgf::Move<char> &move)
{
    const int row = move.get_x();
    const int column = move.get_y();
    if (!is_pyramid_cell(row, column) || board[row][column] != BLANK)
        return false;

    board[row][column] = move.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char> &player) const
{
    constexpr std::array<std::pair<int, int>, 4> directions = {{{0, 1}, {1, 0}, {1, 1}, {1, -1}}};
    const char symbol = player.get_symbol();

    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            for (const auto &direction : directions)
            {
                bool matches = true;
                for (int index = 0; index < 3; ++index)
                {
                    const int cellRow = row + index * direction.first;
                    const int cellColumn = column + index * direction.second;
                    if (!is_pyramid_cell(cellRow, cellColumn) ||
                        board[cellRow][cellColumn] != symbol)
                    {
                        matches = false;
                        break;
                    }
                }
                if (matches)
                    return true;
            }
        }
    }
    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            if (is_pyramid_cell(row, column) && board[row][column] == BLANK)
                moves.emplace_back(row, column, symbol);
        }
    }
    return moves;
}

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, BLANK) {}

bool NumericalBoard::update_board(const bgf::Move<int> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    int symbol = move.get_symbol();

    auto position = std::find(availableNumbers.begin(), availableNumbers.end(), symbol);
    if (!in_bounds(x, y) || board[x][y] != BLANK || position == availableNumbers.end())
        return false;

    if ((n_moves % 2 == 0 && symbol % 2 == 0) ||
        (n_moves % 2 != 0 && symbol % 2 != 0))
        return false;

    availableNumbers.erase(position);
    board[x][y] = symbol;
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int> &) const
{
    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] != BLANK && board[i][1] != BLANK && board[i][2] != BLANK &&
             board[i][0] + board[i][1] + board[i][2] == 15) ||
            (board[0][i] != BLANK && board[1][i] != BLANK && board[2][i] != BLANK &&
             board[0][i] + board[1][i] + board[2][i] == 15))
            return true;
    }

    return (board[0][0] != BLANK && board[1][1] != BLANK && board[2][2] != BLANK &&
            board[0][0] + board[1][1] + board[2][2] == 15) ||
           (board[0][2] != BLANK && board[1][1] != BLANK && board[2][0] != BLANK &&
            board[0][2] + board[1][1] + board[2][0] == 15);
}

bool NumericalBoard::is_draw(const bgf::Player<int> &player) const
{
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const
{
    std::vector<bgf::Move<int>> moves;
    moves.reserve(static_cast<std::size_t>(9 - n_moves) * availableNumbers.size());

    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            if (board[row][column] == BLANK)
            {
                for (int number : availableNumbers)
                {
                    if (number % 2 == symbol % 2)
                        moves.emplace_back(row, column, number);
                }
            }
        }
    }
    return moves;
}

MemoryBoard::MemoryBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool MemoryBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    board[x][y] = symbol;
    ++n_moves;
    return true;
}

bool MemoryBoard::is_win(const bgf::Player<char> &player) const
{
    char symbol = player.get_symbol();
    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
            (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol))
            return true;
    }

    return (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
           (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol);
}

bool MemoryBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const
{
    return empty_cell_moves(*this, symbol, BLANK);
}
