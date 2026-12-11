#include "games.h"
#include "constants.h"

#include <algorithm>
#include <array>
#include <cstdlib>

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
    constexpr std::array<std::pair<int, int>, 4> directions = {{
        {0, 1}, {1, 0}, {1, 1}, {1, -1}}};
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
    constexpr std::array<std::pair<int, int>, 4> directions = {{
        {0, 1}, {1, 0}, {1, 1}, {1, -1}}};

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
    constexpr std::array<std::pair<int, int>, 4> directions = {{
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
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
    constexpr std::array<std::pair<int, int>, 4> directions = {{
        {0, 1}, {1, 0}, {1, 1}, {1, -1}}};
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
