#pragma once

#include "../src/game_manager.h"

class GameWindow {
private:
    GameManager manager;

public:
    void showMainMenu();
    void showGameBoard();
    void handleCellClick(int row, int col);
    void updateBoard();
    void showGameResult();
    void handleRestart();
};