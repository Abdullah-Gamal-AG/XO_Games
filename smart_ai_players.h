#pragma once

#include "BoardGame_Framework.h"

#include <optional>
#include <string>
#include <utility>

template <typename T>
class RandomAI : public bgf::RandomPlayer<T> {
public:
    RandomAI(std::string name, T symbol)
        : bgf::RandomPlayer<T>(std::move(name), symbol) {}
};

template <typename T>
class SmartAI : public bgf::Player<T> {
private:
    int minimax() const;
    int evaluate_board() const;

public:
    SmartAI(std::string name, T symbol);

    std::optional<bgf::Move<T>> choose_move() override;
};
