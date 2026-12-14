#pragma once

#include "games.h"

#include <array>
#include <memory>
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
    struct FourByFourMove
    {
        std::pair<int, int> origin;
        std::pair<int, int> destination;
    };

    static const GameSpec &gameSpec(int index);

    void renderGameArea(float width);
    void renderControlMenu(float width, float height);
    void renderBoard();
    void selectGame(int index);
    void resetBoard(bool startMatch);
    bool isPlayable(int row, int column) const;
    std::vector<std::pair<int, int>> legalMoves() const;
    std::vector<FourByFourMove> fourByFourMoves(int player) const;
    bool submitMove(int row, int column);
    std::vector<std::pair<int, int>> findWinningLine(
        int row, int column, char mark) const;
    bool wouldWin(int row, int column, char mark);
    void processAi();
    std::pair<int, int> chooseAiMove();
    int ultimateMiniBoard(int row, int column) const;
    bool ultimateBoardClosed(int miniBoard) const;
    bool ultimateMiniBoardWon(int miniBoard, char mark) const;
    char ultimateMainBoardWinner() const;

    int selectedGame_ = 0;
    int playerTypes_[2] = {0, 0};
    std::vector<std::vector<char>> board_;
    std::vector<std::vector<bool>> winningCells_;
    std::vector<std::vector<double>> memoryRevealUntil_;
    SUSBoard susBoard_;
    FiveByFiveBoard fiveByFiveBoard_;
    std::unique_ptr<WordBoard> wordBoard_;
    std::vector<int> availableNumbers_;
    std::array<char, 9> ultimateWinners_{};
    int ultimateNextBoard_ = -1;
    std::pair<int, int> selectedPiece_{-1, -1};
    int selectedNumber_ = -1;
    int selectedWordLetterIndex_ = 0;
    int currentPlayer_ = 0;
    bool matchStarted_ = false;
    bool matchFinished_ = false;
    std::string status_ = "Choose a game and press Start";
    double nextAiMoveTime_ = 0.0;
    std::mt19937 random_{std::random_device{}()};
};

int run_app();
