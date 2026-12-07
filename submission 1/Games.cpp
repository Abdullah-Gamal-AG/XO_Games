#include "Games.h"

#include <algorithm>
#include <iomanip>
#include <limits>
#include <iostream>

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, BLANK) {}

bool NumericalBoard::update_board(const bgf::Move<int> &move)
{
  int x = move.get_x();
  int y = move.get_y();
  int s = move.get_symbol();

  auto position = std::find(availableNumbers.begin(), availableNumbers.end(), s);

  if (!in_bounds(x, y) || board[x][y] != BLANK || position == availableNumbers.end())
    return false;

  if (n_moves % 2 == 0 && s % 2 == 0)
    return false;
  if (n_moves % 2 != 0 && s % 2 != 0)
    return false;

  availableNumbers.erase(position);
  board[x][y] = s;
  ++n_moves;
  return true;
}

bool NumericalBoard::is_win(const bgf::Player<int> &player) const
{

  for (int i = 0; i < 3; ++i)
  {
    if (((board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0) && (board[i][0] + board[i][1] + board[i][2] == 15)) ||
        ((board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0) && (board[0][i] + board[1][i] + board[2][i] == 15)))
    {
      return true;
    }
  }

  return (((board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0) && (board[0][0] + board[1][1] + board[2][2] == 15)) ||
          ((board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0) && (board[0][2] + board[1][1] + board[2][0] == 15)));
}

bool NumericalBoard::is_draw(const bgf::Player<int> &player) const
{
  return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const
{
  std::vector<bgf::Move<int>> moves;
  moves.reserve(9 - n_moves);

  for (int i = 0; i < rows; ++i)
  {
    for (int j = 0; j < columns; ++j)
    {
      if (board[i][j] == BLANK)
      {
        for (int number : availableNumbers)
        {
          if (number % 2 == symbol % 2)
            moves.emplace_back(i, j, number);
        }
      }
    }
  }
  return moves;
}

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {}

std::array<std::shared_ptr<bgf::Player<int>>, 2>
NumericalConsoleUI::setup_players()
{
  auto make_player = [](const std::string &label, int symbol)
      -> std::shared_ptr<bgf::Player<int>>
  {
    int choice;

    std::cout << label << ":\n"
              << "1. Human\n"
              << "2. Random Computer\n"
              << "Choose: ";

    while (!(std::cin >> choice) || (choice != 1 && choice != 2))
    {
      std::cin.clear();
      std::cin.ignore(
          std::numeric_limits<std::streamsize>::max(), '\n');
      std::cout << "Enter 1 or 2: ";
    }

    if (choice == 2)
    {
      return std::make_shared<bgf::RandomPlayer<int>>(
          label, symbol);
    }

    return std::make_shared<bgf::Player<int>>(
        label, symbol, bgf::PlayerType::HUMAN);
  };

  return {
      make_player("Player 1 (odd)", 1),
      make_player("Player 2 (even)", 2)};
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(
    const bgf::Player<int> &player)
{
  int row, column, number;

  std::cout << player.get_name()
            << ", enter row, column, and number: ";

  while (!(std::cin >> row >> column >> number))
  {
    std::cin.clear();
    std::cin.ignore(
        std::numeric_limits<std::streamsize>::max(), '\n');
    std::cout << "Enter three numbers: row, column, number: ";
  }

  return bgf::Move<int>(row, column, number);
}

void NumericalConsoleUI::display_board_matrix(
    const std::vector<std::vector<int>> &matrix) const
{
  std::cout << "\n    ";
  for (int column = 0; column < 3; ++column)
    std::cout << std::setw(4) << column;
  std::cout << "\n   ---------------\n";

  for (int row = 0; row < 3; ++row)
  {
    std::cout << std::setw(2) << row << " |";

    for (int column = 0; column < 3; ++column)
    {
      if (matrix[row][column] == 0)
        std::cout << std::setw(3) << "";
      else
        std::cout << std::setw(3) << matrix[row][column];
      std::cout << " |";
    }

    std::cout << "\n   ---------------\n";
  }

  std::cout << std::endl;
}

// -------------------------------------------------------------------------------------------------------------------------

MemoryBoard::MemoryBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool MemoryBoard::update_board(const bgf::Move<char> &move)
{
  int x = move.get_x();
  int y = move.get_y();
  char s = move.get_symbol();

  if (!in_bounds(x, y) || board[x][y] != BLANK)
  {
    return false;
  }

  board[x][y] = s;
  ++n_moves;
  return true;
}

bool MemoryBoard::is_win(const bgf::Player<char> &player) const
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

bool MemoryBoard::is_draw(const bgf::Player<char> &player) const
{
  return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const
{
  std::vector<bgf::Move<char>> moves;
  moves.reserve(9 - n_moves);

  for (int i = 0; i < rows; ++i)
  {
    for (int j = 0; j < columns; ++j)
    {
      if (board[i][j] == BLANK)
      {
        moves.emplace_back(i, j, symbol);
      }
    }
  }

  return moves;
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const
{
  auto display = board;
  for (auto &row : display)
  {
    for (char &cell : row)
    {
      if (cell != BLANK)
        cell = '#';
    }
  }
  return display;
}

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MemoryConsoleUI::setup_players()
{
  auto make_player = [](const std::string &label, char symbol)
      -> std::shared_ptr<bgf::Player<char>>
  {
    int choice;

    std::cout << label << ":\n"
              << "1. Human\n"
              << "2. Random Computer\n"
              << "Choose: ";

    while (!(std::cin >> choice) || (choice != 1 && choice != 2))
    {
      std::cin.clear();
      std::cin.ignore(
          std::numeric_limits<std::streamsize>::max(), '\n');
      std::cout << "Enter 1 or 2: ";
    }

    if (choice == 2)
    {
      return std::make_shared<bgf::RandomPlayer<char>>(
          label, symbol);
    }

    return std::make_shared<bgf::Player<char>>(
        label, symbol, bgf::PlayerType::HUMAN);
  };

  return {
      make_player("Player X", 'X'),
      make_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(
    const bgf::Player<char> &player)
{
  int row, column;

  std::cout << player.get_name() << ", enter row and column: ";

  while (!(std::cin >> row >> column))
  {
    std::cin.clear();
    std::cin.ignore(
        std::numeric_limits<std::streamsize>::max(), '\n');
    std::cout << "Enter row and column: ";
  }

  return bgf::Move<char>(row, column, player.get_symbol());
}