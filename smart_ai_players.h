#pragma once

#include "games.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <memory>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template <typename T>
class RandomAI : public bgf::RandomPlayer<T>
{
public:
    RandomAI(std::string name, T symbol)
        : bgf::RandomPlayer<T>(std::move(name), symbol) {}
};

template <typename T>
class SmartAI : public bgf::Player<T>
{
private:
    std::mt19937 rng_{std::random_device{}()};

    std::optional<T> opponent_symbol() const
    {
        return opponent_symbol_for(this->symbol);
    }

    int search_depth(const bgf::Board<T> &board,
                     const std::vector<bgf::Move<T>> &moves) const
    {
        const int rows = board.get_rows();
        const int columns = board.get_columns();

        if (rows == 3 && columns == 3 && moves.size() <= 9)
            return std::max(1, 9 - board.get_n_moves());
        if (rows == 3 && columns == 5 && moves.size() <= 9)
            return std::max(1, 9 - board.get_n_moves());
        if (rows == 3 && columns == 3)
            return 2;
        if (rows == 6 && columns == 7)
            return 4;
        if (rows == 9 && columns == 9)
            return 3;
        if (rows == 5 && columns == 5)
            return 4;
        if (rows == 4 && columns == 4)
            return 4;
        return 3;
    }

    std::optional<int> terminal_score(const bgf::Board<T> &board,
                                      T nextSymbol,
                                      int depth) const
    {
        const auto lastSymbol = opponent_symbol_for(nextSymbol);
        if (!lastSymbol)
            return std::nullopt;

        const bgf::Player<T> lastPlayer("Last move", *lastSymbol, bgf::PlayerType::HUMAN);
        const bool lastMoveWon = board.is_win(lastPlayer);
        const bool lastMoveLost = board.is_lose(lastPlayer);
        if (lastMoveWon)
            return *lastSymbol == this->symbol ? 100000 - depth : -100000 + depth;
        if (lastMoveLost)
            return *lastSymbol == this->symbol ? -100000 + depth : 100000 - depth;

        const bgf::Player<T> self("Smart AI", this->symbol, bgf::PlayerType::AI);
        const bgf::Player<T> opponent("Opponent", *lastSymbol, bgf::PlayerType::HUMAN);
        if (board.is_draw(self) || board.is_draw(opponent))
            return 0;
        return std::nullopt;
    }

    std::optional<T> opponent_symbol_for(T symbol) const
    {
        if constexpr (std::is_same_v<T, char>)
        {
            switch (symbol)
            {
            case 'X':
                return 'O';
            case 'O':
                return 'X';
            case 'S':
                return 'U';
            case 'U':
                return 'S';
            default:
                return std::nullopt;
            }
        }
        else if constexpr (std::is_integral_v<T>)
        {
            return symbol % 2 == 0 ? T{1} : T{2};
        }
        else
        {
            return std::nullopt;
        }
    }

    int evaluate_board(const bgf::Board<T> &board) const
    {
        if constexpr (!std::is_same_v<T, char>)
        {
            return 0;
        }
        else
        {
            const auto opponent = opponent_symbol();
            if (!opponent)
                return 0;

            const int rows = board.get_rows();
            const int columns = board.get_columns();
            const int lineLength = rows == 6 && columns == 7 ? 4 : 3;
            constexpr int weights[] = {0, 1, 8, 64, 512};
            constexpr std::pair<int, int> directions[] = {
                {0, 1}, {1, 0}, {1, 1}, {1, -1}};
            int score = 0;

            for (int row = 0; row < rows; ++row)
            {
                for (int column = 0; column < columns; ++column)
                {
                    for (const auto &direction : directions)
                    {
                        const int endRow = row + (lineLength - 1) * direction.first;
                        const int endColumn = column + (lineLength - 1) * direction.second;
                        if (!board.in_bounds(endRow, endColumn))
                            continue;

                        if (rows == 9 && columns == 9 &&
                            ((row / 3 != endRow / 3) || (column / 3 != endColumn / 3)))
                            continue;

                        int ownCount = 0;
                        int opponentCount = 0;
                        bool blocked = false;
                        for (int index = 0; index < lineLength; ++index)
                        {
                            const char cell = board.get_cell(
                                row + index * direction.first,
                                column + index * direction.second);
                            if (cell == this->symbol)
                                ++ownCount;
                            else if (cell == *opponent)
                                ++opponentCount;
                            else if (cell != ' ')
                            {
                                blocked = true;
                                break;
                            }
                        }

                        if (blocked || (ownCount > 0 && opponentCount > 0))
                            continue;
                        if (ownCount > 0)
                            score += weights[ownCount];
                        else if (opponentCount > 0)
                            score -= weights[opponentCount];
                    }
                }
            }
            return score;
        }
    }

    std::optional<int> minimax(const bgf::Board<T> &board,
                               T turnSymbol,
                               int depth,
                               int maxDepth,
                               int alpha,
                               int beta) const
    {
        const auto terminal = terminal_score(board, turnSymbol, depth);
        if (terminal)
            return terminal;
        if (depth >= maxDepth)
            return evaluate_board(board);

        const auto moves = board.get_valid_moves(turnSymbol);
        if (moves.empty())
            return 0;

        const auto nextSymbol = opponent_symbol_for(turnSymbol);
        if (!nextSymbol)
            return std::nullopt;

        const bool maximizing = turnSymbol == this->symbol;
        int bestScore = maximizing
                            ? std::numeric_limits<int>::min()
                            : std::numeric_limits<int>::max();
        for (const auto &move : moves)
        {
            auto nextBoard = board.clone();
            if (!nextBoard || !nextBoard->update_board(move))
                return std::nullopt;

            const auto score = minimax(
                *nextBoard, *nextSymbol, depth + 1, maxDepth, alpha, beta);
            if (!score)
                return std::nullopt;

            if (maximizing)
            {
                bestScore = std::max(bestScore, *score);
                alpha = std::max(alpha, bestScore);
            }
            else
            {
                bestScore = std::min(bestScore, *score);
                beta = std::min(beta, bestScore);
            }
            if (alpha >= beta)
                break;
        }
        return bestScore;
    }

public:
    SmartAI(std::string name, T symbol)
        : bgf::Player<T>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<T>> choose_move() override
    {
        const bgf::Board<T> *board = this->get_board_ptr();
        const auto opponent = opponent_symbol();
        if (!board || !opponent)
            return std::nullopt;

        const auto moves = board->get_valid_moves(this->symbol);
        if (moves.empty())
            return std::nullopt;

        const int maxDepth = search_depth(*board, moves);
        int bestScore = std::numeric_limits<int>::min();
        std::vector<bgf::Move<T>> bestMoves;
        const int beta = std::numeric_limits<int>::max();

        for (const auto &move : moves)
        {
            auto nextBoard = board->clone();
            if (!nextBoard || !nextBoard->update_board(move))
                return std::nullopt;

            const auto score = minimax(
                *nextBoard,
                *opponent,
                1,
                maxDepth,
                std::numeric_limits<int>::min(),
                beta);
            if (!score)
                return std::nullopt;

            if (*score > bestScore)
            {
                bestScore = *score;
                bestMoves.clear();
                bestMoves.push_back(move);
            }
            else if (*score == bestScore)
            {
                bestMoves.push_back(move);
            }
        }

        std::uniform_int_distribution<std::size_t> distribution(
            0, bestMoves.size() - 1);
        return bestMoves[distribution(rng_)];
    }
};

class SUSSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(const SUSBoard &board, bool myTurn) const;

public:
    SUSSmartPlayer(const std::string &name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

inline SUSSmartPlayer::SUSSmartPlayer(const std::string &name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

inline int SUSSmartPlayer::minimax(const SUSBoard &board, bool myTurn) const
{
    if (board.is_win(*this))
        return 1;
    if (board.is_lose(*this))
        return -1;
    if (board.is_draw(*this))
        return 0;

    const char opponent = get_symbol() == 'S' ? 'U' : 'S';
    const char current = myTurn ? get_symbol() : opponent;
    int best = myTurn ? -1 : 1;

    for (const auto &move : board.get_valid_moves(current))
    {
        SUSBoard next = board;
        if (!next.update_board(move))
            continue;

        const int score = minimax(next, !myTurn);
        if (myTurn)
            best = std::max(best, score);
        else
            best = std::min(best, score);

        if ((myTurn && best == 1) || (!myTurn && best == -1))
            break;
    }
    return best;
}

inline std::optional<bgf::Move<char>> SUSSmartPlayer::choose_move()
{
    const auto *board = dynamic_cast<const SUSBoard *>(get_board_ptr());
    if (!board || board->game_is_over(*this))
        return std::nullopt;

    int best = -2;
    std::optional<bgf::Move<char>> choice;
    for (const auto &move : board->get_valid_moves(get_symbol()))
    {
        SUSBoard next = *board;
        if (!next.update_board(move))
            continue;

        const int score = minimax(next, false);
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

class FourInARowSmartPlayer : public bgf::Player<char>
{
private:
    int evaluate_board(const FourInARowBoard &board) const;
    int minimax(const FourInARowBoard &board, int depth, bool myTurn,
                int alpha, int beta) const;

public:
    FourInARowSmartPlayer(const std::string &name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

inline FourInARowSmartPlayer::FourInARowSmartPlayer(
    const std::string &name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

inline int FourInARowSmartPlayer::evaluate_board(
    const FourInARowBoard &board) const
{
    int score = 0;
    constexpr int weights[] = {0, 1, 10, 100, 1000};
    constexpr int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int row = 0; row < 6; ++row)
    {
        for (int column = 0; column < 7; ++column)
        {
            for (const auto &direction : directions)
            {
                const int dx = direction[0];
                const int dy = direction[1];
                if (!board.in_bounds(row + 3 * dx, column + 3 * dy))
                    continue;

                int mine = 0;
                int enemy = 0;
                for (int index = 0; index < 4; ++index)
                {
                    const char cell =
                        board.get_cell(row + index * dx, column + index * dy);
                    if (cell == this->symbol)
                        ++mine;
                    else if (cell != ' ')
                        ++enemy;
                }
                if (enemy == 0)
                    score += weights[mine];
                if (mine == 0)
                    score -= weights[enemy];
            }
        }
    }
    return score;
}

inline int FourInARowSmartPlayer::minimax(
    const FourInARowBoard &board, int depth, bool myTurn,
    int alpha, int beta) const
{
    const char enemy = get_symbol() == 'X' ? 'O' : 'X';
    const bgf::Player<char> opponent("Opponent", enemy, bgf::PlayerType::HUMAN);

    if (board.is_win(*this))
        return 100000 + depth;
    if (board.is_win(opponent))
        return -100000 - depth;
    if (board.get_n_moves() == 42)
        return 0;
    if (depth == 0)
        return evaluate_board(board);

    const char current = myTurn ? get_symbol() : enemy;
    int best = myTurn ? -200000 : 200000;
    for (const auto &move : board.get_valid_moves(current))
    {
        FourInARowBoard next = board;
        if (!next.update_board(move))
            continue;

        const int score = minimax(next, depth - 1, !myTurn, alpha, beta);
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

inline std::optional<bgf::Move<char>> FourInARowSmartPlayer::choose_move()
{
    const auto *board =
        dynamic_cast<const FourInARowBoard *>(get_board_ptr());
    if (!board || board->game_is_over(*this))
        return std::nullopt;

    int best = -200000;
    std::optional<bgf::Move<char>> choice;
    for (const auto &move : board->get_valid_moves(get_symbol()))
    {
        FourInARowBoard next = *board;
        if (!next.update_board(move))
            continue;

        const int score = minimax(next, 5, false, best, 200000);
        if (score > best)
        {
            best = score;
            choice = move;
        }
    }
    return choice;
}

class FiveByFiveSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(const FiveByFiveBoard &board, int depth, bool myTurn) const;

public:
    FiveByFiveSmartPlayer(const std::string &name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};

inline int FiveByFiveSmartPlayer::minimax(
    const FiveByFiveBoard &board, int depth, bool myTurn) const
{
    if (depth == 0 || board.get_n_moves() == 24)
    {
        const int difference = board.X_score - board.O_score;
        return get_symbol() == 'X' ? difference : -difference;
    }

    const char enemy = get_symbol() == 'X' ? 'O' : 'X';
    const char current = myTurn ? get_symbol() : enemy;
    int best = myTurn ? -100 : 100;
    for (const auto &move : board.get_valid_moves(current))
    {
        FiveByFiveBoard next = board;
        if (!next.update_board(move))
            continue;
        const int score = minimax(next, depth - 1, !myTurn);
        best = myTurn ? std::max(best, score) : std::min(best, score);
    }
    return best;
}

inline std::optional<bgf::Move<char>> FiveByFiveSmartPlayer::choose_move()
{
    const auto *board =
        dynamic_cast<const FiveByFiveBoard *>(get_board_ptr());
    if (!board || board->game_is_over(*this))
        return std::nullopt;

    int best = -10000;
    std::optional<bgf::Move<char>> choice;
    for (const auto &move : board->get_valid_moves(get_symbol()))
    {
        FiveByFiveBoard next = *board;
        if (!next.update_board(move))
            continue;
        const int distance =
            std::abs(move.get_x() - 2) + std::abs(move.get_y() - 2);
        const int score = 10 * minimax(next, 2, false) - distance;
        if (score > best)
        {
            best = score;
            choice = move;
        }
    }
    return choice;
}

class WordSmartPlayer : public bgf::Player<char>
{
private:
    int minimax(WordBoard &board, int depth, bool myTurn) const;

public:
    WordSmartPlayer(const std::string &name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};

inline int WordSmartPlayer::minimax(
    WordBoard &board, int depth, bool myTurn) const
{
    if (board.is_win(*this))
        return myTurn ? -1 : 1;
    if (depth == 0 || board.get_n_moves() == 9)
        return 0;

    int best = myTurn ? -1 : 1;
    for (const auto &move : board.get_valid_moves(get_symbol()))
    {
        if (!board.update_board(move))
            continue;
        const int score = minimax(board, depth - 1, !myTurn);
        board.board[move.get_x()][move.get_y()] = ' ';
        --board.n_moves;
        best = myTurn ? std::max(best, score) : std::min(best, score);
        if (best == (myTurn ? 1 : -1))
            break;
    }
    return best;
}

inline std::optional<bgf::Move<char>> WordSmartPlayer::choose_move()
{
    const auto *board = dynamic_cast<const WordBoard *>(get_board_ptr());
    if (!board || board->game_is_over(*this))
        return std::nullopt;

    WordBoard trial = *board;
    int best = -2;
    std::optional<bgf::Move<char>> choice;
    for (const auto &move : board->get_valid_moves(get_symbol()))
    {
        if (!trial.update_board(move))
            continue;
        const int score = minimax(trial, 1, false);
        trial.board[move.get_x()][move.get_y()] = ' ';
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

using NormalXOSmartPlayer = SmartAI<char>;
using MisereSmartPlayer = SmartAI<char>;
using DiamondSmartPlayer = SmartAI<char>;
using FourByFourSmartPlayer = SmartAI<char>;
using PyramidSmartPlayer = SmartAI<char>;
using UltimateSmartPlayer = SmartAI<char>;
using MemorySmartPlayer = SmartAI<char>;
using NumericalSmartPlayer = SmartAI<int>;

template <typename T>
std::shared_ptr<bgf::Player<T>> make_framework_player(
    std::string name, T symbol, bgf::PlayerType type)
{
    switch (type)
    {
    case bgf::PlayerType::HUMAN:
        return std::make_shared<bgf::Player<T>>(std::move(name), symbol, type);
    case bgf::PlayerType::RANDOM:
        return std::make_shared<RandomAI<T>>(std::move(name), symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<SmartAI<T>>(std::move(name), symbol);
    }
    throw std::invalid_argument("Unsupported player type.");
}
