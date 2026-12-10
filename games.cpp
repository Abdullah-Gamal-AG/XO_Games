#include "games.h"
#include "constants.h"

#include <algorithm>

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
bool MisereBoard::is_win(const bgf::Player<char> &player) const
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
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const
{
    return empty_cell_moves(*this, symbol, BLANK);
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
