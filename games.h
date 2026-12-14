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
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSBoard : public bgf::Board<char>
{
public:
    using ScoringLine = std::array<std::pair<int, int>, 3>;

private:
    int s_score = 0;
    int u_score = 0;
    std::vector<ScoringLine> s_scoring_lines;
    std::vector<ScoringLine> u_scoring_lines;

public:
    SUSBoard();
    bool update_board(const bgf::Move<char> &move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    int get_s_score() const { return s_score; }
    int get_u_score() const { return u_score; }
    const std::vector<ScoringLine> &get_s_scoring_lines() const { return s_scoring_lines; }
    const std::vector<ScoringLine> &get_u_scoring_lines() const { return u_scoring_lines; }
};
class FourInARowBoard : public bgf::Board<char>
{
public:
    FourInARowBoard();
    bool update_board(const bgf::Move<char> &move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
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
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    int get_x_score() const { return X_score; }
    int get_o_score() const { return O_score; }
};

class WordBoard : public bgf::Board<char>
{
private:
    std::shared_ptr<const std::unordered_set<std::string>> dictionary;
    friend class WordSmartPlayer;

public:
    WordBoard();
    bool update_board(const bgf::Move<char> &move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class MisereBoard : public bgf::Board<char>
{
public:
    MisereBoard();
    bool update_board(const bgf::Move<char> &move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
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
    std::unique_ptr<bgf::Board<char>> clone() const override;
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
    std::unique_ptr<bgf::Board<char>> clone() const override;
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
    std::unique_ptr<bgf::Board<char>> clone() const override;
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
    std::unique_ptr<bgf::Board<int>> clone() const override;
    bool is_win(const bgf::Player<int> &player) const override;
    bool is_lose(const bgf::Player<int> &player) const override { return false; }
    bool is_draw(const bgf::Player<int> &player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class UltimateBoard : public bgf::Board<char>
{
private:
    std::array<char, 9> miniBoardWinners_{};
    int nextMiniBoard_ = -1;

    bool mini_board_closed(int miniBoard) const;
    bool mini_board_won(int miniBoard, char symbol) const;
    char main_board_winner() const;

public:
    UltimateBoard();
    bool update_board(const bgf::Move<char> &move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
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
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override { return false; }
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};
