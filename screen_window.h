#pragma once

#include <random>
#include <string>
#include <utility>
#include <vector>

class GameWindow
{
public:
    struct GameSpec
    {
        const char *name;
        int rows;
        int columns;
        int lineLength;
    };

    void render();

private:
    static const GameSpec &gameSpec(int index);

    void renderGameArea(float width);
    void renderControlMenu(float width, float height);
    void renderBoard();
    void selectGame(int index);
    void resetBoard(bool startMatch);
    bool isPlayable(int row, int column) const;
    std::vector<std::pair<int, int>> legalMoves() const;
    bool submitMove(int row, int column);
    std::vector<std::pair<int, int>> findWinningLine(
        int row, int column, char mark) const;
    bool wouldWin(int row, int column, char mark);
    void processAi();
    std::pair<int, int> chooseAiMove();

    int selectedGame_ = 0;
    int playerTypes_[2] = {0, 0};
    std::vector<std::vector<char>> board_;
    std::vector<std::vector<bool>> winningCells_;
    std::vector<std::vector<double>> memoryRevealUntil_;
    std::vector<int> availableNumbers_;
    int currentPlayer_ = 0;
    bool matchStarted_ = false;
    bool matchFinished_ = false;
    std::string status_ = "Choose a game and press Start";
    double nextAiMoveTime_ = 0.0;
    std::mt19937 random_{std::random_device{}()};
};

int run_app();
