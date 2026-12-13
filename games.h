#pragma once

#include "BoardGame_Framework.h"

#include <vector>
#include <unordered_set>
#include <string>

class NormalXOBoard : public bgf::Board<char>
{

public:
    NormalXOBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSBoard : public bgf::Board<char>
{
private:
    int s_score = 0;
    int u_score = 0;

public:
    SUSBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class SUSSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(const SUSBoard &board, bool myTurn) const;

public:
    SUSSmartPlayer(const std::string &name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowBoard : public bgf::Board<char>
{
public:
    FourInARowBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class FourInARowSmartPlayer : public bgf::Player<char>
{
private:
    int evaluate_board(const FourInARowBoard &board) const;
    int minimax(const FourInARowBoard &board,
                int depth, bool myTurn,
                int alpha, int beta) const;

public:
    FourInARowSmartPlayer(const std::string &name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveByFiveBoard : public bgf::Board<char>
{
private:
    int X_score = 0;
    int O_score = 0;
    friend class FiveByFiveSmartPlayer;

public:
    FiveByFiveBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class FiveByFiveSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(const FiveByFiveBoard &b, int depth, bool myTurn) const;

public:
    FiveByFiveSmartPlayer(const std::string &name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordBoard : public bgf::Board<char>
{
private:
    std::unordered_set<std::string> dictionary;
    friend class WordSmartPlayer;

public:
    WordBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class WordSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(WordBoard &b, int depth, bool myTurn) const;

public:
    WordSmartPlayer(const std::string &name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};

class MisereBoard : public bgf::Board<char>
{
public:
    MisereBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondBoard : public bgf::Board<char>
{
private:
    struct DiamondLine
    {
        int direction;
        std::vector<std::pair<int, int>> cells;
    };

    bool is_diamond_cell(int row, int column) const;
    std::vector<DiamondLine> matching_diamond_lines(char symbol, int length) const;

public:
    DiamondBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourBoard : public bgf::Board<char>
{
private:
    bool is_orthogonally_adjacent(
        int fromRow, int fromColumn, int toRow, int toColumn) const;
    bool has_three_in_a_row(char symbol) const;

public:
    FourByFourBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidBoard : public bgf::Board<char>
{
private:
    bool is_pyramid_cell(int row, int column) const;

public:
    PyramidBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class NumericalBoard : public bgf::Board<int>
{
private:
    static constexpr int BLANK = 0;
    std::vector<int> availableNumbers{1, 2, 3, 4, 5, 6, 7, 8, 9};

public:
    NumericalBoard();
    bool update_board(const bgf::Move<int> &move) override;
    bool is_win(const bgf::Player<int> &player) const override;
    bool is_lose(const bgf::Player<int> &player) const override;
    bool is_draw(const bgf::Player<int> &player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class ObstacleBoard : public bgf::Board<char>
{
public:
    ObstacleBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityBoard : public bgf::Board<char>
{
public:
    InfinityBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class UltimateBoard : public bgf::Board<char>
{
public:
    UltimateBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class MemoryBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';

public:
    MemoryBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};
