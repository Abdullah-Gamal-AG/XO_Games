#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include "screen_window.h"

#include "imgui.h"
#include "imgui_impl_opengl2.h"
#include "imgui_impl_win32.h"
#include "smart_ai_players.h"

#include <windows.h>
#include <GL/gl.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <limits>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam);

namespace
{
    constexpr ImVec4 WindowColor = ImVec4(20.0f / 255.0f, 20.0f / 255.0f, 20.0f / 255.0f, 1.0f);
    constexpr ImVec4 PanelColor = ImVec4(32.0f / 255.0f, 32.0f / 255.0f, 32.0f / 255.0f, 1.0f);
    constexpr ImVec4 CellColor = ImVec4(44.0f / 255.0f, 44.0f / 255.0f, 44.0f / 255.0f, 1.0f);
    constexpr ImVec4 BlockedColor = ImVec4(74.0f / 255.0f, 74.0f / 255.0f, 74.0f / 255.0f, 1.0f);
    constexpr ImVec4 HoverColor = ImVec4(68.0f / 255.0f, 68.0f / 255.0f, 68.0f / 255.0f, 1.0f);
    constexpr ImVec4 BorderColor = ImVec4(92.0f / 255.0f, 92.0f / 255.0f, 92.0f / 255.0f, 1.0f);
    constexpr ImVec4 TextColor = ImVec4(232.0f / 255.0f, 232.0f / 255.0f, 232.0f / 255.0f, 1.0f);
    constexpr ImVec4 DisabledTextColor = ImVec4(170.0f / 255.0f, 170.0f / 255.0f, 170.0f / 255.0f, 1.0f);
    constexpr ImVec4 XColor = ImVec4(240.0f / 255.0f, 240.0f / 255.0f, 240.0f / 255.0f, 1.0f);
    constexpr ImVec4 OColor = ImVec4(185.0f / 255.0f, 185.0f / 255.0f, 185.0f / 255.0f, 1.0f);
    constexpr ImVec4 AccentColor = ImVec4(112.0f / 255.0f, 112.0f / 255.0f, 112.0f / 255.0f, 1.0f);
    constexpr ImVec4 AccentHoverColor = ImVec4(145.0f / 255.0f, 145.0f / 255.0f, 145.0f / 255.0f, 1.0f);
    constexpr ImVec4 StartColor = ImVec4(196.0f / 255.0f, 196.0f / 255.0f, 196.0f / 255.0f, 1.0f);
    constexpr ImVec4 WinColor = ImVec4(190.0f / 255.0f, 190.0f / 255.0f, 190.0f / 255.0f, 1.0f);

    float DpiScale = 1.0f;

    const std::array<GameWindow::GameSpec, 12> GameSpecs = {{
        {"Classic Tic-Tac-Toe", 3, 3, 3},
        {"SUS", 3, 3, 3},
        {"Four in a Row", 6, 7, 4},
        {"5x5 Tic-Tac-Toe", 5, 5, 3},
        {"Word Tic-Tac-Toe", 3, 3, 3},
        {"Misere Tic-Tac-Toe", 3, 3, 3},
        {"Diamond Tic-Tac-Toe", 5, 5, 3},
        {"4x4 Tic-Tac-Toe", 4, 4, 3},
        {"Pyramid", 3, 5, 3},
        {"Numerical Tic-Tac-Toe", 3, 3, 3},
        {"Ultimate Tic-Tac-Toe", 9, 9, 3},
        {"Memory Tic-Tac-Toe", 3, 3, 3},
    }};

    constexpr std::array<const char *, 26> WordLetterOptions = {{
        "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
        "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z"}};

    void showWindowError(const wchar_t *message)
    {
        MessageBoxW(nullptr, message, L"XO Games", MB_OK | MB_ICONERROR);
    }

    LRESULT WINAPI windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (ImGui::GetCurrentContext() != nullptr &&
            ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam))
            return TRUE;

        switch (message)
        {
        case WM_SIZE:
            return 0;
        case WM_GETMINMAXINFO:
        {
            auto *limits = reinterpret_cast<MINMAXINFO *>(lParam);
            limits->ptMinTrackSize.x = static_cast<LONG>(std::lround(800.0f * DpiScale));
            limits->ptMinTrackSize.y = static_cast<LONG>(std::lround(580.0f * DpiScale));
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU)
                return 0;
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }
}

const GameWindow::GameSpec &GameWindow::gameSpec(int index)
{
    return GameSpecs[static_cast<std::size_t>(index)];
}

void GameWindow::render()
{
    if (board_.empty())
        resetBoard(false);

    processAi();

    ImGuiViewport *viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(
        ImGuiStyleVar_WindowPadding,
        ImVec2(18.0f * DpiScale, 16.0f * DpiScale));

    constexpr ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoSavedSettings;

    ImGui::Begin("XO Games##Main", nullptr, flags);
    const ImVec2 available = ImGui::GetContentRegionAvail();
    const float menuWidth = std::max(250.0f * DpiScale, available.x * 0.30f);
    const float gameWidth = available.x - menuWidth - ImGui::GetStyle().ItemSpacing.x;

    renderGameArea(gameWidth);
    ImGui::SameLine();
    renderControlMenu(menuWidth, available.y);

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void GameWindow::renderGameArea(float width)
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, WindowColor);
    ImGui::BeginChild("GameArea", ImVec2(width, 0.0f), false);

    ImGui::Dummy(ImVec2(0.0f, 4.0f * DpiScale));
    const float statusWidth = ImGui::CalcTextSize(status_.c_str()).x;
    ImGui::SetCursorPosX(std::max(0.0f, (width - statusWidth) * 0.5f));
    ImGui::PushStyleColor(ImGuiCol_Text, matchFinished_ ? WinColor : TextColor);
    ImGui::TextUnformatted(status_.c_str());
    ImGui::PopStyleColor();
    if (selectedGame_ == 1 && matchStarted_)
    {
        ImGui::Text(
            "Scores - Player 1 (S): %d  |  Player 2 (U): %d",
            susBoard_.get_s_score(), susBoard_.get_u_score());
    }
    if (selectedGame_ == 3 && matchStarted_)
    {
        ImGui::Text(
            "Three-in-a-row - Player 1 (X): %d  |  Player 2 (O): %d",
            fiveByFiveBoard_.get_x_score(), fiveByFiveBoard_.get_o_score());
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (selectedGame_ == 9 && matchStarted_ && !matchFinished_ &&
        playerTypes_[currentPlayer_] == 0)
    {
        ImGui::TextUnformatted("Choose a number:");
        for (int number : availableNumbers_)
        {
            if (number % 2 != (currentPlayer_ == 0 ? 1 : 0))
                continue;

            ImGui::SameLine();
            ImGui::PushID(number);
            const bool isSelected = selectedNumber_ == number;
            if (isSelected)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, AccentColor);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AccentHoverColor);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, AccentColor);
            }
            if (ImGui::Button(std::to_string(number).c_str(),
                              ImVec2(38.0f * DpiScale, 0.0f)))
            {
                selectedNumber_ = number;
                status_ = currentPlayer_ == 0
                              ? "Player 1's turn (X) - number " + std::to_string(number) + " selected"
                              : "Player 2's turn (O) - number " + std::to_string(number) + " selected";
            }
            if (isSelected)
                ImGui::PopStyleColor(3);
            ImGui::PopID();
        }
        ImGui::Spacing();
    }
    if (selectedGame_ == 4 && matchStarted_ && !matchFinished_ &&
        playerTypes_[currentPlayer_] == 0)
    {
        ImGui::TextUnformatted("Choose a letter:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(72.0f * DpiScale);
        ImGui::Combo(
            "##wordLetter", &selectedWordLetterIndex_,
            WordLetterOptions.data(),
            static_cast<int>(WordLetterOptions.size()));
        ImGui::Spacing();
    }

    renderBoard();

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void GameWindow::renderBoard()
{
    const GameSpec &spec = gameSpec(selectedGame_);
    const ImVec2 available = ImGui::GetContentRegionAvail();
    const float spacing = std::min(
        ImGui::GetStyle().ItemSpacing.x, ImGui::GetStyle().ItemSpacing.y);
    const float cellSize = std::max(
        18.0f * DpiScale,
        std::min((available.x - spacing * (spec.columns - 1)) / spec.columns,
                 (available.y - spacing * (spec.rows - 1)) / spec.rows));
    const float boardWidth = cellSize * spec.columns + spacing * (spec.columns - 1);
    const float boardHeight = cellSize * spec.rows + spacing * (spec.rows - 1);
    const float startX = std::max(0.0f, (available.x - boardWidth) * 0.5f);
    const float startY = std::max(0.0f, (available.y - boardHeight) * 0.5f);
    const ImVec2 origin = ImGui::GetCursorPos();
    const std::vector<std::pair<int, int>> validMoves = legalMoves();
    const bool fourInARow = selectedGame_ == 2;
    const bool fourByFour = selectedGame_ == 7;
    const bool ultimate = selectedGame_ == 10;
    const bool isMemoryGame = selectedGame_ == 11;
    const bool humanTurn = matchStarted_ && !matchFinished_ &&
                           playerTypes_[currentPlayer_] == 0;
    int hoveredColumn = -1;
    int hoveredLandingRow = -1;

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f * DpiScale);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, DpiScale);
    ImGui::PushStyleColor(ImGuiCol_Border, BorderColor);

    for (int row = 0; row < spec.rows; ++row)
    {
        for (int column = 0; column < spec.columns; ++column)
        {
            ImGui::SetCursorPos(ImVec2(
                origin.x + startX + column * (cellSize + spacing),
                origin.y + startY + row * (cellSize + spacing)));

            const char cell = board_[row][column];
            const int miniBoard = ultimate ? ultimateMiniBoard(row, column) : -1;
            const bool blocked = cell == '#' ||
                                 (ultimate && ultimateBoardClosed(miniBoard));
            const bool isWinningCell = winningCells_[row][column];
            if (!isPlayable(row, column) && !blocked)
            {
                ImGui::Dummy(ImVec2(cellSize, cellSize));
                continue;
            }

            int landingRow = -1;
            if (fourInARow)
            {
                for (const auto &move : validMoves)
                {
                    if (move.second == column)
                    {
                        landingRow = move.first;
                        break;
                    }
                }
            }
            const bool isLegal = std::find(
                                     validMoves.begin(), validMoves.end(), std::make_pair(row, column)) != validMoves.end();
            const char activeMark = currentPlayer_ == 0 ? 'X' : 'O';
            const bool isSelectedPiece =
                fourByFour && selectedPiece_ == std::make_pair(row, column);
            const bool canClick =
                humanTurn && !blocked &&
                (selectedGame_ != 9 || selectedNumber_ >= 0) &&
                (fourInARow
                     ? cell == ' ' && landingRow >= 0
                 : fourByFour
                     ? isPlayable(row, column) &&
                           (isLegal || cell == activeMark)
                     : cell == ' ' && isPlayable(row, column) && isLegal);
            const ImVec4 baseColor = blocked
                                         ? BlockedColor
                                         : (isWinningCell
                                                ? WinColor
                                                : (isSelectedPiece ? AccentColor : CellColor));
            const ImVec4 hoverColor = canClick ? HoverColor : baseColor;
            const ImVec4 activeColor = canClick ? AccentColor : baseColor;

            ImGui::PushID(row * spec.columns + column);
            ImGui::PushStyleColor(ImGuiCol_Button, baseColor);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hoverColor);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeColor);
            const bool clicked = ImGui::Button("##cell", ImVec2(cellSize, cellSize));
            const ImVec2 cellMin = ImGui::GetItemRectMin();
            const bool hovered = canClick && ImGui::IsItemHovered();
            if (fourInARow && hovered && !clicked)
            {
                hoveredColumn = column;
                hoveredLandingRow = landingRow;
            }

            char displayedCell = cell;
            if (isMemoryGame && cell != ' ' &&
                ImGui::GetTime() >= memoryRevealUntil_[row][column])
                displayedCell = ' ';

            if (displayedCell != ' ')
            {
                const float fontSize = cellSize * 0.55f;
                const ImVec2 textSize = ImGui::GetFont()->CalcTextSizeA(
                    fontSize, FLT_MAX, 0.0f, &displayedCell, &displayedCell + 1);
                const ImVec2 textPosition(
                    cellMin.x + (cellSize - textSize.x) * 0.5f,
                    cellMin.y + (cellSize - textSize.y) * 0.5f);
                const ImVec4 markColor = blocked
                                             ? DisabledTextColor
                                             : (isWinningCell
                                                    ? WindowColor
                                                    : (cell >= '0' && cell <= '9'
                                                           ? ((cell - '0') % 2 == 1 ? XColor : OColor)
                                                           : (selectedGame_ == 4
                                                                  ? TextColor
                                                                  : (cell == 'X' || cell == 'S' ? XColor : OColor))));
                ImGui::GetWindowDrawList()->AddText(
                    ImGui::GetFont(), fontSize,
                    textPosition, ImGui::ColorConvertFloat4ToU32(markColor),
                    &displayedCell, &displayedCell + 1);
            }

            if (clicked && canClick)
                submitMove(row, column);

            ImGui::PopStyleColor(3);
            ImGui::PopID();
        }
    }

    const ImVec2 boardMin(
        ImGui::GetWindowPos().x + origin.x + startX,
        ImGui::GetWindowPos().y + origin.y + startY);
    ImDrawList *drawList = ImGui::GetWindowDrawList();
    if (fourInARow && hoveredColumn >= 0 && hoveredLandingRow >= 0)
    {
        const ImVec2 landingMin(
            boardMin.x + hoveredColumn * (cellSize + spacing),
            boardMin.y + hoveredLandingRow * (cellSize + spacing));
        const ImVec2 landingMax(landingMin.x + cellSize, landingMin.y + cellSize);
        drawList->AddRect(
            landingMin, landingMax, ImGui::ColorConvertFloat4ToU32(AccentHoverColor),
            8.0f * DpiScale, 0, 3.0f * DpiScale);

        const char ghostMark = currentPlayer_ == 0 ? 'X' : 'O';
        const float fontSize = cellSize * 0.55f;
        const ImVec2 textSize = ImGui::GetFont()->CalcTextSizeA(
            fontSize, FLT_MAX, 0.0f, &ghostMark, &ghostMark + 1);
        drawList->AddText(
            ImGui::GetFont(), fontSize,
            ImVec2(landingMin.x + (cellSize - textSize.x) * 0.5f,
                   landingMin.y + (cellSize - textSize.y) * 0.5f),
            ImGui::ColorConvertFloat4ToU32(DisabledTextColor),
            &ghostMark, &ghostMark + 1);
    }

    if (selectedGame_ == 10)
    {
        const ImU32 separatorColor = ImGui::ColorConvertFloat4ToU32(AccentHoverColor);
        for (int boundary = 3; boundary < spec.columns; boundary += 3)
        {
            const float x = boardMin.x + boundary * (cellSize + spacing) - spacing * 0.5f;
            drawList->AddLine(
                ImVec2(x, boardMin.y), ImVec2(x, boardMin.y + boardHeight),
                separatorColor, 3.0f * DpiScale);
        }
        for (int boundary = 3; boundary < spec.rows; boundary += 3)
        {
            const float y = boardMin.y + boundary * (cellSize + spacing) - spacing * 0.5f;
            drawList->AddLine(
                ImVec2(boardMin.x, y), ImVec2(boardMin.x + boardWidth, y),
                separatorColor, 3.0f * DpiScale);
        }
        if (ultimateNextBoard_ >= 0 && !ultimateBoardClosed(ultimateNextBoard_))
        {
            const int boardRow = ultimateNextBoard_ / 3;
            const int boardColumn = ultimateNextBoard_ % 3;
            const ImVec2 miniBoardMin(
                boardMin.x + boardColumn * 3 * (cellSize + spacing),
                boardMin.y + boardRow * 3 * (cellSize + spacing));
            const ImVec2 miniBoardMax(
                miniBoardMin.x + 3 * cellSize + 2 * spacing,
                miniBoardMin.y + 3 * cellSize + 2 * spacing);
            drawList->AddRect(
                miniBoardMin, miniBoardMax,
                ImGui::ColorConvertFloat4ToU32(AccentHoverColor),
                8.0f * DpiScale, 0, 3.0f * DpiScale);
        }
    }

    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void GameWindow::renderControlMenu(float width, float height)
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, PanelColor);
    ImGui::PushStyleColor(ImGuiCol_Border, BorderColor);
    ImGui::BeginChild("ControlMenu", ImVec2(width, height), true);

    ImGui::TextColored(TextColor, "XO GAMES");
    ImGui::TextDisabled("Pick a game and players");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("GAME MODE");

    const ImGuiStyle &style = ImGui::GetStyle();
    const float lineHeight = ImGui::GetTextLineHeightWithSpacing();
    const float controlsHeight =
        lineHeight * 5.0f +
        (selectedGame_ == 5 ? lineHeight * 2.0f
                            : ((selectedGame_ == 6 || selectedGame_ == 7)
                                   ? lineHeight * 3.0f
                                   : 0.0f)) +
        ImGui::GetFrameHeight() * 2.0f +
        style.ItemSpacing.y * 9.0f +
        48.0f * DpiScale;
    const float listHeight = std::max(
        80.0f * DpiScale,
        ImGui::GetContentRegionAvail().y - controlsHeight);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, WindowColor);
    ImGui::BeginChild("GameList", ImVec2(0.0f, listHeight), true);
    for (int index = 0; index < static_cast<int>(GameSpecs.size()); ++index)
    {
        const bool selected = selectedGame_ == index;
        if (selected)
        {
            ImGui::PushStyleColor(ImGuiCol_Header, AccentColor);
            ImGui::PushStyleColor(ImGuiCol_Text, TextColor);
        }
        if (ImGui::Selectable(GameSpecs[static_cast<std::size_t>(index)].name, selected))
            selectGame(index);
        if (selected)
            ImGui::PopStyleColor(2);
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::Text("PLAYERS");
    ImGui::Spacing();
    ImGui::TextUnformatted(
        selectedGame_ == 1 ? "Player 1 (S)"
        : selectedGame_ == 4 ? "Player 1"
                             : "Player 1 (X)");
    const char *playerOptions[] = {"Human", "Random AI", "Smart AI"};
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    ImGui::Combo("##player1", &playerTypes_[0], playerOptions, IM_ARRAYSIZE(playerOptions));
    ImGui::Spacing();
    ImGui::TextUnformatted(
        selectedGame_ == 1 ? "Player 2 (U)"
        : selectedGame_ == 4 ? "Player 2"
                             : "Player 2 (O)");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    ImGui::Combo("##player2", &playerTypes_[1], playerOptions, IM_ARRAYSIZE(playerOptions));
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_Button, StartColor);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AccentHoverColor);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, AccentColor);
    ImGui::PushStyleColor(ImGuiCol_Text, WindowColor);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f * DpiScale);
    if (ImGui::Button(matchStarted_ ? "Restart" : "Start",
                      ImVec2(-FLT_MIN, 48.0f * DpiScale)))
        resetBoard(true);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);

    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}

void GameWindow::selectGame(int index)
{
    if (index == selectedGame_)
        return;

    selectedGame_ = index;
    resetBoard(false);
}

void GameWindow::resetBoard(bool startMatch)
{
    const GameSpec &spec = gameSpec(selectedGame_);
    board_.assign(spec.rows, std::vector<char>(spec.columns, ' '));
    winningCells_.assign(spec.rows, std::vector<bool>(spec.columns, false));
    memoryRevealUntil_.assign(spec.rows, std::vector<double>(spec.columns, 0.0));
    availableNumbers_ = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    susBoard_ = SUSBoard();
    fiveByFiveBoard_ = FiveByFiveBoard();
    wordBoard_.reset();
    if (selectedGame_ == 4)
        wordBoard_ = std::make_unique<WordBoard>();
    ultimateWinners_.fill(' ');
    ultimateNextBoard_ = -1;
    selectedPiece_ = {-1, -1};
    selectedNumber_ = -1;
    selectedWordLetterIndex_ = 0;
    currentPlayer_ = 0;
    matchStarted_ = startMatch;
    matchFinished_ = false;
    nextAiMoveTime_ = 0.0;
    status_ = startMatch
                  ? (selectedGame_ == 1
                         ? "Player 1's turn (S)"
                         : (selectedGame_ == 4 ? "Player 1's turn"
                                               : "Player 1's turn (X)"))
                  : "Choose a game and press Start";
    if (startMatch && selectedGame_ == 9)
        status_ += " - place an odd number";

    if (selectedGame_ == 7)
    {
        board_[0] = {'O', 'X', 'O', 'X'};
        board_[3] = {'X', 'O', 'X', 'O'};
    }
}

bool GameWindow::isPlayable(int row, int column) const
{
    const GameSpec &spec = gameSpec(selectedGame_);
    if (row < 0 || row >= spec.rows || column < 0 || column >= spec.columns)
        return false;

    if (selectedGame_ == 6)
        return std::abs(row - 2) + std::abs(column - 2) <= 2;
    if (selectedGame_ == 8)
        return (row == 0 && column == 2) ||
               (row == 1 && column >= 1 && column <= 3) ||
               row == 2;
    if (selectedGame_ == 10)
        return !ultimateBoardClosed(ultimateMiniBoard(row, column));

    return board_[row][column] != '#';
}

int GameWindow::ultimateMiniBoard(int row, int column) const
{
    return (row / 3) * 3 + column / 3;
}

bool GameWindow::ultimateBoardClosed(int miniBoard) const
{
    if (miniBoard < 0 || miniBoard >= static_cast<int>(ultimateWinners_.size()) ||
        ultimateWinners_[static_cast<std::size_t>(miniBoard)] != ' ')
        return true;

    const int firstRow = (miniBoard / 3) * 3;
    const int firstColumn = (miniBoard % 3) * 3;
    for (int row = firstRow; row < firstRow + 3; ++row)
    {
        for (int column = firstColumn; column < firstColumn + 3; ++column)
        {
            if (board_[row][column] == ' ')
                return false;
        }
    }
    return true;
}

bool GameWindow::ultimateMiniBoardWon(int miniBoard, char mark) const
{
    const int firstRow = (miniBoard / 3) * 3;
    const int firstColumn = (miniBoard % 3) * 3;
    for (int index = 0; index < 3; ++index)
    {
        if ((board_[firstRow + index][firstColumn] == mark &&
             board_[firstRow + index][firstColumn + 1] == mark &&
             board_[firstRow + index][firstColumn + 2] == mark) ||
            (board_[firstRow][firstColumn + index] == mark &&
             board_[firstRow + 1][firstColumn + index] == mark &&
             board_[firstRow + 2][firstColumn + index] == mark))
            return true;
    }
    return (board_[firstRow][firstColumn] == mark &&
            board_[firstRow + 1][firstColumn + 1] == mark &&
            board_[firstRow + 2][firstColumn + 2] == mark) ||
           (board_[firstRow][firstColumn + 2] == mark &&
            board_[firstRow + 1][firstColumn + 1] == mark &&
            board_[firstRow + 2][firstColumn] == mark);
}

char GameWindow::ultimateMainBoardWinner() const
{
    constexpr std::array<std::array<int, 3>, 8> lines = {{{{0, 1, 2}}, {{3, 4, 5}}, {{6, 7, 8}}, {{0, 3, 6}}, {{1, 4, 7}}, {{2, 5, 8}}, {{0, 4, 8}}, {{2, 4, 6}}}};
    for (const auto &line : lines)
    {
        const char mark = ultimateWinners_[static_cast<std::size_t>(line[0])];
        if (mark != ' ' &&
            mark == ultimateWinners_[static_cast<std::size_t>(line[1])] &&
            mark == ultimateWinners_[static_cast<std::size_t>(line[2])])
            return mark;
    }
    return ' ';
}

std::vector<std::pair<int, int>> GameWindow::legalMoves() const
{
    std::vector<std::pair<int, int>> moves;
    if (!matchStarted_ || matchFinished_)
        return moves;

    if (selectedGame_ == 7)
    {
        if (selectedPiece_.first < 0 || selectedPiece_.second < 0)
            return moves;

        for (const FourByFourMove &move : fourByFourMoves(currentPlayer_))
        {
            if (move.origin == selectedPiece_)
                moves.push_back(move.destination);
        }
        return moves;
    }

    const GameSpec &spec = gameSpec(selectedGame_);
    if (selectedGame_ == 10)
    {
        const bool forcedBoardAvailable =
            ultimateNextBoard_ >= 0 && !ultimateBoardClosed(ultimateNextBoard_);
        for (int row = 0; row < spec.rows; ++row)
        {
            for (int column = 0; column < spec.columns; ++column)
            {
                const int miniBoard = ultimateMiniBoard(row, column);
                if (board_[row][column] == ' ' &&
                    !ultimateBoardClosed(miniBoard) &&
                    (!forcedBoardAvailable || miniBoard == ultimateNextBoard_))
                    moves.emplace_back(row, column);
            }
        }
        return moves;
    }

    if (selectedGame_ == 2)
    {
        for (int column = 0; column < spec.columns; ++column)
        {
            for (int row = spec.rows - 1; row >= 0; --row)
            {
                if (board_[row][column] == ' ')
                {
                    moves.emplace_back(row, column);
                    break;
                }
            }
        }
        return moves;
    }

    for (int row = 0; row < spec.rows; ++row)
    {
        for (int column = 0; column < spec.columns; ++column)
        {
            if (isPlayable(row, column) && board_[row][column] == ' ')
                moves.emplace_back(row, column);
        }
    }
    return moves;
}

std::vector<GameWindow::FourByFourMove> GameWindow::fourByFourMoves(int player) const
{
    constexpr std::array<std::pair<int, int>, 4> directions = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    const char mark = player == 0 ? 'X' : 'O';
    std::vector<FourByFourMove> moves;

    for (int row = 0; row < 4; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            if (board_[row][column] != mark)
                continue;

            for (const auto &direction : directions)
            {
                const int destinationRow = row + direction.first;
                const int destinationColumn = column + direction.second;
                if (destinationRow >= 0 && destinationRow < 4 &&
                    destinationColumn >= 0 && destinationColumn < 4 &&
                    board_[destinationRow][destinationColumn] == ' ')
                {
                    moves.push_back({{row, column},
                                     {destinationRow, destinationColumn}});
                }
            }
        }
    }
    return moves;
}

bool GameWindow::submitMove(int row, int column)
{
    if (!matchStarted_ || matchFinished_ || playerTypes_[currentPlayer_] != 0)
        return false;

    if (selectedGame_ == 1)
    {
        if (!isPlayable(row, column) || board_[row][column] != ' ')
            return false;

        const char mark = currentPlayer_ == 0 ? 'S' : 'U';
        if (!susBoard_.update_board(bgf::Move<char>(row, column, mark)))
            return false;

        board_[row][column] = mark;
        currentPlayer_ = 1 - currentPlayer_;
        if (susBoard_.get_n_moves() == 9)
        {
            const bgf::Player<char> sPlayer(
                "Player 1", 'S', bgf::PlayerType::HUMAN);
            const bgf::Player<char> uPlayer(
                "Player 2", 'U', bgf::PlayerType::HUMAN);

            if (susBoard_.is_draw(sPlayer))
                status_ = "It's a draw!";
            else if (susBoard_.is_win(sPlayer) || susBoard_.is_lose(uPlayer))
            {
                status_ = "Player 1 (S) wins!";
                for (const auto &line : susBoard_.get_s_scoring_lines())
                {
                    for (const auto &cell : line)
                        winningCells_[cell.first][cell.second] = true;
                }
            }
            else if (susBoard_.is_win(uPlayer) || susBoard_.is_lose(sPlayer))
            {
                status_ = "Player 2 (U) wins!";
                for (const auto &line : susBoard_.get_u_scoring_lines())
                {
                    for (const auto &cell : line)
                        winningCells_[cell.first][cell.second] = true;
                }
            }
            else
                status_ = "The game is over.";
            matchFinished_ = true;
            return true;
        }

        status_ = currentPlayer_ == 0
                      ? "Player 1's turn (S)"
                      : "Player 2's turn (U)";
        return true;
    }

    if (selectedGame_ == 3)
    {
        if (!isPlayable(row, column) || board_[row][column] != ' ')
            return false;

        const char mark = currentPlayer_ == 0 ? 'X' : 'O';
        if (!fiveByFiveBoard_.update_board(
                bgf::Move<char>(row, column, mark)))
            return false;
        board_[row][column] = mark;

        if (fiveByFiveBoard_.get_n_moves() == 24)
        {
            const bgf::Player<char> xPlayer(
                "Player 1", 'X', bgf::PlayerType::HUMAN);
            const bgf::Player<char> oPlayer(
                "Player 2", 'O', bgf::PlayerType::HUMAN);

            if (fiveByFiveBoard_.is_draw(xPlayer))
                status_ = "It's a draw!";
            else if (fiveByFiveBoard_.is_win(xPlayer))
                status_ = "Player 1 (X) wins!";
            else if (fiveByFiveBoard_.is_win(oPlayer))
                status_ = "Player 2 (O) wins!";
            else
                status_ = "Five-by-five game ended without a winner.";
            matchFinished_ = true;
            return true;
        }

        currentPlayer_ = 1 - currentPlayer_;
        status_ = currentPlayer_ == 0
                      ? "Player 1's turn (X)"
                      : "Player 2's turn (O)";
        return true;
    }

    if (selectedGame_ == 4)
    {
        if (!isPlayable(row, column) || board_[row][column] != ' ')
            return false;

        const char letter = static_cast<char>('A' + selectedWordLetterIndex_);
        if (!wordBoard_->update_board(
                bgf::Move<char>(row, column, letter)))
            return false;
        board_[row][column] = letter;

        const char playerSymbol = currentPlayer_ == 0 ? 'X' : 'O';
        const bgf::Player<char> player(
            "Player", playerSymbol, bgf::PlayerType::HUMAN);
        if (wordBoard_->is_win(player))
        {
            status_ = currentPlayer_ == 0
                          ? "Player 1 forms a word and wins!"
                          : "Player 2 forms a word and wins!";
            matchFinished_ = true;
            return true;
        }
        if (wordBoard_->is_draw(player))
        {
            status_ = "It's a draw!";
            matchFinished_ = true;
            return true;
        }

        currentPlayer_ = 1 - currentPlayer_;
        status_ = currentPlayer_ == 0
                      ? "Player 1's turn"
                      : "Player 2's turn";
        return true;
    }

    if (selectedGame_ == 2)
    {
        for (int candidateRow = gameSpec(selectedGame_).rows - 1; candidateRow >= 0; --candidateRow)
        {
            if (board_[candidateRow][column] == ' ')
            {
                row = candidateRow;
                break;
            }
        }
    }

    if (selectedGame_ == 7)
    {
        if (!isPlayable(row, column))
            return false;

        const char mark = currentPlayer_ == 0 ? 'X' : 'O';
        if (board_[row][column] == mark)
        {
            selectedPiece_ = {row, column};
            status_ = currentPlayer_ == 0
                          ? "Player 1 (X): choose an adjacent empty square"
                          : "Player 2 (O): choose an adjacent empty square";
            return true;
        }

        if (selectedPiece_.first < 0 || selectedPiece_.second < 0 ||
            board_[row][column] != ' ')
            return false;

        const auto moves = fourByFourMoves(currentPlayer_);
        const auto move = std::find_if(
            moves.begin(), moves.end(),
            [this, row, column](const FourByFourMove &candidate)
            {
                return candidate.origin == selectedPiece_ &&
                       candidate.destination == std::make_pair(row, column);
            });
        if (move == moves.end())
            return false;

        board_[selectedPiece_.first][selectedPiece_.second] = ' ';
        board_[row][column] = mark;
        selectedPiece_ = {-1, -1};

        const auto winningLine = findWinningLine(row, column, mark);
        if (!winningLine.empty())
        {
            for (const auto &cell : winningLine)
                winningCells_[cell.first][cell.second] = true;
            status_ = currentPlayer_ == 0 ? "Player 1 (X) wins!" : "Player 2 (O) wins!";
            matchFinished_ = true;
            return true;
        }

        currentPlayer_ = 1 - currentPlayer_;
        status_ = currentPlayer_ == 0
                      ? "Player 1's turn (X)"
                      : "Player 2's turn (O)";
        if (fourByFourMoves(currentPlayer_).empty())
        {
            matchFinished_ = true;
            status_ = "It's a draw!";
        }
        return true;
    }

    if (selectedGame_ == 10)
    {
        const auto moves = legalMoves();
        if (std::find(moves.begin(), moves.end(), std::make_pair(row, column)) ==
            moves.end())
            return false;

        const char mark = currentPlayer_ == 0 ? 'X' : 'O';
        const int miniBoard = ultimateMiniBoard(row, column);
        board_[row][column] = mark;
        if (ultimateMiniBoardWon(miniBoard, mark))
        {
            ultimateWinners_[static_cast<std::size_t>(miniBoard)] = mark;
            constexpr std::array<std::array<int, 3>, 8> lines = {{{{0, 1, 2}}, {{3, 4, 5}}, {{6, 7, 8}}, {{0, 3, 6}}, {{1, 4, 7}}, {{2, 5, 8}}, {{0, 4, 8}}, {{2, 4, 6}}}};
            if (ultimateMainBoardWinner() == mark)
            {
                for (const auto &line : lines)
                {
                    if (ultimateWinners_[static_cast<std::size_t>(line[0])] != mark ||
                        ultimateWinners_[static_cast<std::size_t>(line[1])] != mark ||
                        ultimateWinners_[static_cast<std::size_t>(line[2])] != mark)
                        continue;

                    for (int winningBoard : line)
                    {
                        const int firstRow = (winningBoard / 3) * 3;
                        const int firstColumn = (winningBoard % 3) * 3;
                        for (int localRow = 0; localRow < 3; ++localRow)
                        {
                            for (int localColumn = 0; localColumn < 3; ++localColumn)
                                winningCells_[firstRow + localRow][firstColumn + localColumn] = true;
                        }
                    }
                    break;
                }
                status_ = currentPlayer_ == 0
                              ? "Player 1 (X) wins Ultimate Tic-Tac-Toe!"
                              : "Player 2 (O) wins Ultimate Tic-Tac-Toe!";
                matchFinished_ = true;
                return true;
            }
        }

        ultimateNextBoard_ = (row % 3) * 3 + column % 3;
        if (ultimateBoardClosed(ultimateNextBoard_))
            ultimateNextBoard_ = -1;

        currentPlayer_ = 1 - currentPlayer_;
        status_ = currentPlayer_ == 0
                      ? "Player 1's turn (X)"
                      : "Player 2's turn (O)";
        if (ultimateNextBoard_ >= 0)
        {
            constexpr std::array<const char *, 9> boardNames = {{"top-left", "top-middle", "top-right",
                                                                 "middle-left", "center", "middle-right",
                                                                 "bottom-left", "bottom-middle", "bottom-right"}};
            status_ += " - play in the ";
            status_ += boardNames[static_cast<std::size_t>(ultimateNextBoard_)];
            status_ += " board";
        }
        else
        {
            status_ += " - choose any open board";
        }

        if (legalMoves().empty())
        {
            matchFinished_ = true;
            status_ = "It's a draw!";
        }
        return true;
    }

    if (!isPlayable(row, column) || board_[row][column] != ' ')
        return false;

    char mark = currentPlayer_ == 0 ? 'X' : 'O';
    if (selectedGame_ == 9)
    {
        const auto number = std::find(
            availableNumbers_.begin(), availableNumbers_.end(), selectedNumber_);
        const int parity = currentPlayer_ == 0 ? 1 : 0;
        if (number == availableNumbers_.end() || selectedNumber_ % 2 != parity)
            return false;
        mark = static_cast<char>('0' + selectedNumber_);
        availableNumbers_.erase(number);
        selectedNumber_ = -1;
    }

    board_[row][column] = mark;
    if (selectedGame_ == 11)
        memoryRevealUntil_[row][column] = ImGui::GetTime();
    auto winningLine = findWinningLine(row, column, mark);
    if (!winningLine.empty())
    {
        for (const auto &cell : winningLine)
            winningCells_[cell.first][cell.second] = true;

        if (selectedGame_ == 5)
        {
            const int winner = 1 - currentPlayer_;
            status_ = currentPlayer_ == 0
                          ? "Player 1 (X) loses by completing a line! "
                          : "Player 2 (O) loses by completing a line! ";
            status_ += winner == 0 ? "Player 1 (X) wins!" : "Player 2 (O) wins!";
        }
        else
        {
            status_ = currentPlayer_ == 0 ? "Player 1 (X) wins!" : "Player 2 (O) wins!";
        }
        matchFinished_ = true;
        return true;
    }

    currentPlayer_ = 1 - currentPlayer_;
    status_ = currentPlayer_ == 0
                  ? "Player 1's turn (X)"
                  : "Player 2's turn (O)";
    if (selectedGame_ == 9)
        status_ += currentPlayer_ == 0 ? " - place an odd number" : " - place an even number";

    if (legalMoves().empty())
    {
        matchFinished_ = true;
        status_ = "It's a draw!";
    }
    return true;
}

std::vector<std::pair<int, int>> GameWindow::findWinningLine(
    int row, int column, char mark) const
{
    const GameSpec &spec = gameSpec(selectedGame_);
    constexpr std::array<std::pair<int, int>, 4> directions = {{{0, 1}, {1, 0}, {1, 1}, {1, -1}}};

    if (selectedGame_ == 6)
    {
        struct CandidateLine
        {
            std::size_t direction;
            int length;
            std::vector<std::pair<int, int>> cells;
        };
        std::vector<CandidateLine> lines;

        for (int length : {3, 4})
        {
            for (int startRow = 0; startRow < spec.rows; ++startRow)
            {
                for (int startColumn = 0; startColumn < spec.columns; ++startColumn)
                {
                    for (std::size_t directionIndex = 0;
                         directionIndex < directions.size(); ++directionIndex)
                    {
                        CandidateLine line{directionIndex, length, {}};
                        bool matches = true;
                        for (int index = 0; index < length; ++index)
                        {
                            const int cellRow =
                                startRow + index * directions[directionIndex].first;
                            const int cellColumn =
                                startColumn + index * directions[directionIndex].second;
                            if (!isPlayable(cellRow, cellColumn) ||
                                board_[cellRow][cellColumn] != mark)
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
        }

        for (const CandidateLine &threeMarkLine : lines)
        {
            if (threeMarkLine.length != 3)
                continue;
            for (const CandidateLine &fourMarkLine : lines)
            {
                if (fourMarkLine.length != 4 ||
                    threeMarkLine.direction == fourMarkLine.direction)
                    continue;

                std::vector<std::pair<int, int>> winningCells =
                    threeMarkLine.cells;
                for (const auto &cell : fourMarkLine.cells)
                {
                    if (std::find(winningCells.begin(), winningCells.end(), cell) ==
                        winningCells.end())
                        winningCells.push_back(cell);
                }
                return winningCells;
            }
        }
        return {};
    }

    for (const auto &direction : directions)
    {
        for (int offset = -(spec.lineLength - 1); offset <= 0; ++offset)
        {
            std::vector<std::pair<int, int>> line;
            int total = 0;
            bool matches = true;
            bool includesMove = false;

            for (int index = 0; index < spec.lineLength; ++index)
            {
                const int cellRow = row + (offset + index) * direction.first;
                const int cellColumn = column + (offset + index) * direction.second;
                if (cellRow < 0 || cellRow >= spec.rows ||
                    cellColumn < 0 || cellColumn >= spec.columns ||
                    !isPlayable(cellRow, cellColumn))
                {
                    matches = false;
                    break;
                }

                const char value = board_[cellRow][cellColumn];
                if (cellRow == row && cellColumn == column)
                    includesMove = true;

                if (selectedGame_ == 9)
                {
                    if (value < '1' || value > '9')
                    {
                        matches = false;
                        break;
                    }
                    total += value - '0';
                }
                else if (value != mark)
                {
                    matches = false;
                    break;
                }
                line.emplace_back(cellRow, cellColumn);
            }

            if (matches && includesMove &&
                (selectedGame_ != 9 || total == 15))
                return line;
        }
    }
    return {};
}

bool GameWindow::wouldWin(int row, int column, char mark)
{
    if (selectedGame_ == 9)
        return false;
    board_[row][column] = mark;
    const bool wins = !findWinningLine(row, column, mark).empty();
    board_[row][column] = ' ';
    return wins;
}

std::pair<int, int> GameWindow::chooseAiMove()
{
    if (selectedGame_ == 3)
    {
        const char symbol = currentPlayer_ == 0 ? 'X' : 'O';
        if (playerTypes_[currentPlayer_] == 2)
        {
            FiveByFiveSmartPlayer player("Computer", symbol);
            player.set_board_ptr(&fiveByFiveBoard_);
            const auto move = player.choose_move();
            return move ? std::make_pair(move->get_x(), move->get_y())
                        : std::make_pair(-1, -1);
        }

        const auto moves = fiveByFiveBoard_.get_valid_moves(symbol);
        if (moves.empty())
            return {-1, -1};
        std::uniform_int_distribution<std::size_t> distribution(
            0, moves.size() - 1);
        const auto &move = moves[distribution(random_)];
        return {move.get_x(), move.get_y()};
    }

    if (selectedGame_ == 4)
    {
        const char symbol = currentPlayer_ == 0 ? 'X' : 'O';
        if (playerTypes_[currentPlayer_] == 2)
        {
            WordSmartPlayer player("Computer", symbol);
            player.set_board_ptr(wordBoard_.get());
            const auto move = player.choose_move();
            if (!move)
                return {-1, -1};
            selectedWordLetterIndex_ = move->get_symbol() - 'A';
            return {move->get_x(), move->get_y()};
        }

        const auto moves = wordBoard_->get_valid_moves(symbol);
        if (moves.empty())
            return {-1, -1};
        std::uniform_int_distribution<std::size_t> distribution(
            0, moves.size() - 1);
        const auto &move = moves[distribution(random_)];
        selectedWordLetterIndex_ = move.get_symbol() - 'A';
        return {move.get_x(), move.get_y()};
    }

    if (selectedGame_ == 1)
    {
        const char symbol = currentPlayer_ == 0 ? 'S' : 'U';
        if (playerTypes_[currentPlayer_] == 2)
        {
            SUSSmartPlayer player("Computer", symbol);
            player.set_board_ptr(&susBoard_);
            const auto move = player.choose_move();
            return move ? std::make_pair(move->get_x(), move->get_y())
                        : std::make_pair(-1, -1);
        }

        const auto moves = susBoard_.get_valid_moves(symbol);
        if (moves.empty())
            return {-1, -1};
        std::uniform_int_distribution<std::size_t> distribution(
            0, moves.size() - 1);
        const auto &move = moves[distribution(random_)];
        return {move.get_x(), move.get_y()};
    }

    if (selectedGame_ == 7)
    {
        const auto pieceMoves = fourByFourMoves(currentPlayer_);
        if (pieceMoves.empty())
            return {-1, -1};

        const char ownMark = currentPlayer_ == 0 ? 'X' : 'O';
        if (playerTypes_[currentPlayer_] == 2)
        {
            for (const FourByFourMove &move : pieceMoves)
            {
                board_[move.origin.first][move.origin.second] = ' ';
                board_[move.destination.first][move.destination.second] = ownMark;
                const bool wins = !findWinningLine(
                                       move.destination.first,
                                       move.destination.second,
                                       ownMark)
                                       .empty();
                board_[move.destination.first][move.destination.second] = ' ';
                board_[move.origin.first][move.origin.second] = ownMark;
                if (wins)
                {
                    selectedPiece_ = move.origin;
                    return move.destination;
                }
            }
        }

        std::uniform_int_distribution<std::size_t> distribution(
            0, pieceMoves.size() - 1);
        const FourByFourMove &move = pieceMoves[distribution(random_)];
        selectedPiece_ = move.origin;
        return move.destination;
    }

    const auto moves = legalMoves();
    if (moves.empty())
        return {-1, -1};

    if (selectedGame_ == 9)
    {
        struct NumberedMove
        {
            std::pair<int, int> position;
            int number;
            int opponentWinningReplies;
            bool wins;
        };

        selectedNumber_ = -1;
        const int parity = currentPlayer_ == 0 ? 1 : 0;
        std::vector<int> availableNumbers;
        for (int number : availableNumbers_)
        {
            if (number % 2 == parity)
                availableNumbers.push_back(number);
        }
        if (availableNumbers.empty())
            return {-1, -1};

        const bool smart = playerTypes_[currentPlayer_] == 2;
        const int opponentParity = 1 - parity;
        std::vector<NumberedMove> candidates;
        for (const auto &move : moves)
        {
            for (int number : availableNumbers)
            {
                const char mark = static_cast<char>('0' + number);
                board_[move.first][move.second] = mark;
                const bool wins = !findWinningLine(move.first, move.second, mark).empty();
                int opponentWinningReplies = 0;

                if (smart && !wins)
                {
                    for (const auto &reply : moves)
                    {
                        if (reply == move)
                            continue;

                        for (int replyNumber : availableNumbers_)
                        {
                            if (replyNumber % 2 != opponentParity)
                                continue;

                            const char replyMark =
                                static_cast<char>('0' + replyNumber);
                            board_[reply.first][reply.second] = replyMark;
                            if (!findWinningLine(
                                    reply.first, reply.second, replyMark).empty())
                                ++opponentWinningReplies;
                            board_[reply.first][reply.second] = ' ';
                        }
                    }
                }

                board_[move.first][move.second] = ' ';
                candidates.push_back(
                    {move, number, opponentWinningReplies, wins});
            }
        }

        std::vector<NumberedMove> choices;
        if (!smart)
        {
            choices = std::move(candidates);
        }
        else
        {
            for (const auto &candidate : candidates)
            {
                if (candidate.wins)
                    choices.push_back(candidate);
            }

            if (choices.empty())
            {
                int fewestReplies = std::numeric_limits<int>::max();
                for (const auto &candidate : candidates)
                {
                    if (candidate.opponentWinningReplies < fewestReplies)
                    {
                        fewestReplies = candidate.opponentWinningReplies;
                        choices.clear();
                    }
                    if (candidate.opponentWinningReplies == fewestReplies)
                        choices.push_back(candidate);
                }
            }
        }

        std::uniform_int_distribution<std::size_t> distribution(
            0, choices.size() - 1);
        const NumberedMove &choice = choices[distribution(random_)];
        selectedNumber_ = choice.number;
        return choice.position;
    }

    if (selectedGame_ == 10 && playerTypes_[currentPlayer_] == 2)
    {
        const char ownMark = currentPlayer_ == 0 ? 'X' : 'O';
        for (const auto &move : moves)
        {
            board_[move.first][move.second] = ownMark;
            const bool winsMiniBoard =
                ultimateMiniBoardWon(ultimateMiniBoard(move.first, move.second), ownMark);
            board_[move.first][move.second] = ' ';
            if (winsMiniBoard)
                return move;
        }
        std::uniform_int_distribution<std::size_t> distribution(0, moves.size() - 1);
        return moves[distribution(random_)];
    }

    if (playerTypes_[currentPlayer_] == 2 && selectedGame_ != 9)
    {
        const char ownMark = currentPlayer_ == 0 ? 'X' : 'O';
        const char otherMark = currentPlayer_ == 0 ? 'O' : 'X';
        std::vector<std::pair<int, int>> safeMoves = moves;
        if (selectedGame_ == 5)
        {
            safeMoves.erase(
                std::remove_if(
                    safeMoves.begin(), safeMoves.end(),
                    [this, ownMark](const auto &move)
                    {
                        return wouldWin(move.first, move.second, ownMark);
                    }),
                safeMoves.end());
        }
        if (safeMoves.empty())
            safeMoves = moves;

        if (selectedGame_ != 5)
        {
            for (const auto &move : safeMoves)
            {
                if (wouldWin(move.first, move.second, ownMark))
                    return move;
            }
        }
        for (const auto &move : safeMoves)
        {
            if (wouldWin(move.first, move.second, otherMark))
                return move;
        }

        const int centerRow = gameSpec(selectedGame_).rows / 2;
        const int centerColumn = gameSpec(selectedGame_).columns / 2;
        auto center = std::min_element(
            safeMoves.begin(), safeMoves.end(),
            [centerRow, centerColumn](const auto &left, const auto &right)
            {
                const int leftDistance = std::abs(left.first - centerRow) +
                                         std::abs(left.second - centerColumn);
                const int rightDistance = std::abs(right.first - centerRow) +
                                          std::abs(right.second - centerColumn);
                return leftDistance < rightDistance;
            });
        return *center;
    }

    std::uniform_int_distribution<std::size_t> distribution(0, moves.size() - 1);
    return moves[distribution(random_)];
}

void GameWindow::processAi()
{
    if (!matchStarted_ || matchFinished_ || playerTypes_[currentPlayer_] == 0 ||
        ImGui::GetTime() < nextAiMoveTime_)
        return;

    const auto move = chooseAiMove();
    if (move.first >= 0)
    {
        const int activePlayer = currentPlayer_;
        const int configuredType = playerTypes_[activePlayer];
        playerTypes_[activePlayer] = 0;
        submitMove(move.first, move.second);
        playerTypes_[activePlayer] = configuredType;
        nextAiMoveTime_ = ImGui::GetTime() + 0.3;
    }
}

int run_app()
{
    ImGui_ImplWin32_EnableDpiAwareness();
    const POINT primaryMonitorPoint = {0, 0};
    DpiScale = ImGui_ImplWin32_GetDpiScaleForMonitor(
        MonitorFromPoint(primaryMonitorPoint, MONITOR_DEFAULTTOPRIMARY));
    if (!std::isfinite(DpiScale) || DpiScale <= 0.0f)
        DpiScale = 1.0f;

    const HINSTANCE instance = GetModuleHandleW(nullptr);
    const wchar_t *className = L"XO_Games_ImGui_Window";
    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_OWNDC;
    windowClass.lpfnWndProc = windowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = className;

    if (!RegisterClassExW(&windowClass))
    {
        showWindowError(L"Could not register the application window.");
        return 1;
    }

    HWND window = CreateWindowW(
        className, L"XO Games", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        static_cast<int>(std::lround(960.0f * DpiScale)),
        static_cast<int>(std::lround(680.0f * DpiScale)),
        nullptr, nullptr, instance, nullptr);
    if (window == nullptr)
    {
        UnregisterClassW(className, instance);
        showWindowError(L"Could not create the application window.");
        return 1;
    }

    HDC deviceContext = GetDC(window);
    PIXELFORMATDESCRIPTOR pixelFormat = {};
    pixelFormat.nSize = sizeof(pixelFormat);
    pixelFormat.nVersion = 1;
    pixelFormat.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pixelFormat.iPixelType = PFD_TYPE_RGBA;
    pixelFormat.cColorBits = 32;
    pixelFormat.cAlphaBits = 8;
    pixelFormat.cDepthBits = 24;
    pixelFormat.iLayerType = PFD_MAIN_PLANE;

    const int format = ChoosePixelFormat(deviceContext, &pixelFormat);
    if (format == 0 || !SetPixelFormat(deviceContext, format, &pixelFormat))
    {
        ReleaseDC(window, deviceContext);
        DestroyWindow(window);
        UnregisterClassW(className, instance);
        showWindowError(L"Could not initialize the OpenGL pixel format.");
        return 1;
    }

    HGLRC renderContext = wglCreateContext(deviceContext);
    if (renderContext == nullptr || !wglMakeCurrent(deviceContext, renderContext))
    {
        if (renderContext != nullptr)
            wglDeleteContext(renderContext);
        ReleaseDC(window, deviceContext);
        DestroyWindow(window);
        UnregisterClassW(className, instance);
        showWindowError(L"Could not initialize OpenGL.");
        return 1;
    }

    ShowWindow(window, SW_SHOWDEFAULT);
    UpdateWindow(window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGuiStyle &style = ImGui::GetStyle();
    for (ImVec4 &color : style.Colors)
        color = PanelColor;
    style.Colors[ImGuiCol_WindowBg] = WindowColor;
    style.Colors[ImGuiCol_ChildBg] = PanelColor;
    style.Colors[ImGuiCol_PopupBg] = PanelColor;
    style.Colors[ImGuiCol_Text] = TextColor;
    style.Colors[ImGuiCol_TextDisabled] = DisabledTextColor;
    style.Colors[ImGuiCol_Border] = BorderColor;
    style.Colors[ImGuiCol_Separator] = BorderColor;
    style.Colors[ImGuiCol_FrameBg] = CellColor;
    style.Colors[ImGuiCol_FrameBgHovered] = HoverColor;
    style.Colors[ImGuiCol_FrameBgActive] = AccentColor;
    style.Colors[ImGuiCol_Header] = PanelColor;
    style.Colors[ImGuiCol_HeaderHovered] = HoverColor;
    style.Colors[ImGuiCol_HeaderActive] = AccentHoverColor;
    style.Colors[ImGuiCol_Button] = CellColor;
    style.Colors[ImGuiCol_ButtonHovered] = HoverColor;
    style.Colors[ImGuiCol_ButtonActive] = AccentColor;
    style.Colors[ImGuiCol_CheckMark] = AccentHoverColor;
    style.Colors[ImGuiCol_SliderGrab] = AccentColor;
    style.Colors[ImGuiCol_SliderGrabActive] = AccentHoverColor;
    style.Colors[ImGuiCol_ScrollbarGrab] = AccentColor;
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = AccentHoverColor;
    style.Colors[ImGuiCol_ScrollbarGrabActive] = BorderColor;
    style.Colors[ImGuiCol_NavCursor] = AccentHoverColor;
    style.WindowRounding = 10.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.WindowBorderSize = 0.0f;
    style.ScaleAllSizes(DpiScale);
    style.FontScaleDpi = DpiScale;

    if (!ImGui_ImplWin32_InitForOpenGL(window))
    {
        ImGui::DestroyContext();
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(renderContext);
        ReleaseDC(window, deviceContext);
        DestroyWindow(window);
        UnregisterClassW(className, instance);
        showWindowError(L"Could not initialize the ImGui Windows backend.");
        return 1;
    }
    if (!ImGui_ImplOpenGL2_Init())
    {
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(renderContext);
        ReleaseDC(window, deviceContext);
        DestroyWindow(window);
        UnregisterClassW(className, instance);
        showWindowError(L"Could not initialize the ImGui OpenGL backend.");
        return 1;
    }

    GameWindow game;
    bool done = false;
    while (!done)
    {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            if (message.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;
        if (IsIconic(window))
        {
            Sleep(10);
            continue;
        }

        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        game.render();
        ImGui::Render();

        RECT clientRect;
        GetClientRect(window, &clientRect);
        glViewport(0, 0, clientRect.right - clientRect.left, clientRect.bottom - clientRect.top);
        glClearColor(WindowColor.x, WindowColor.y, WindowColor.z, WindowColor.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
        SwapBuffers(deviceContext);
    }

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(renderContext);
    ReleaseDC(window, deviceContext);
    DestroyWindow(window);
    UnregisterClassW(className, instance);
    return 0;
}
