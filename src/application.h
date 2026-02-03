#ifndef APPLICATION_H
#define APPLICATION_H

#include "Wordle.h"
#include "Statistics.h"

#include <bobcat_ui/bobcat_ui.h>
#include <bobcat_ui/window.h>
#include <bobcat_ui/button.h>
#include <bobcat_ui/textbox.h>

#include <vector>
#include <fstream>
#include <random>
#include <algorithm>
#include <string>
#include <sstream>
#include <iostream>

#include <FL/Fl.H>
#include <FL/fl_ask.H> // fl_choice
#include <FL/Fl_PNG_Image.H>

namespace bobcat {

class Application : public Application_ {
private:
    Window* window;

    Button* playButton;
    Button* instructionsButton;
    Button* statsButton;
    Button* quitButton;
    Button* backToMainButton;

    Button* clearStatsButton;
    Button* enterButton;
    Button* deleteButton;
    Button* giveUpButton;

    TextBox* heading;

    TextBox* instructionsText1;
    TextBox* instructionsText2;
    TextBox* instructionsText3;
    TextBox* instructionsText4;
    TextBox* instructionsText5;
    TextBox* instructionsText6;

    TextBox* feedback;

    TextBox* stats1;
    TextBox* stats2;
    TextBox* stats3;
    TextBox* stats4;

    Wordle* game;
    Statistics* statsManager;

    std::vector<std::vector<TextBox*>> grid;
    std::vector<Button*> keyboard;
    std::vector<std::string> words;

    int currentRow = 0;
    int currentCol = 0;
    int wordLength = 5;
    int maxAttempts = 6;

    std::string statsFile = "stats.csv";
    std::string currentGuess;
    std::string currentView;

private:
    // ---------- Helpers ----------
    std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\n\r");
        size_t last  = str.find_last_not_of(" \t\n\r");
        if (first == std::string::npos || last == std::string::npos) return "";
        return str.substr(first, (last - first + 1));
    }

    void loadWords() {
        words.clear();

        std::ifstream file("words.txt");
        std::string word;

        if (!file.is_open()) {
            std::cerr << "Error: Could not open words.txt!\n";
            return;
        }

        while (file >> word) {
            word = trim(word);
            if ((int)word.length() == wordLength) {
                std::transform(word.begin(), word.end(), word.begin(), ::toupper);
                words.push_back(word);
            }
        }
        file.close();

        std::cout << "Loaded " << words.size() << " words.\n";
    }

    std::string getRandomWord() {
        if (words.empty()) loadWords();
        if (words.empty()) return "ERROR"; // fallback to avoid crash

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, (int)words.size() - 1);
        return words[dis(gen)];
    }

    bool isWordInList(const std::string& word) {
        std::string up = word;
        std::transform(up.begin(), up.end(), up.begin(), ::toupper);

        for (const auto& w : words) {
            if (w == up) return true;
        }
        return false;
    }

    void resetGridUI() {
        for (auto& row : grid) {
            for (auto* cell : row) {
                cell->label("-");
                cell->color(FL_WHITE);
                cell->redraw();
            }
        }
    }

    void startNewGame() {
        if (words.empty()) loadWords();

        std::string randomWord = getRandomWord();
        if (randomWord == "ERROR") {
            showMessage("No words loaded. Make sure words.txt exists.");
            return;
        }

        delete game;
        game = new Wordle(randomWord);

        currentRow = 0;
        currentCol = 0;
        currentGuess.clear();

        resetGridUI();

        std::cout << "New game started with target word: " << randomWord << "\n";
    }

    // ---------- UI Setup ----------
    void setupGrid() {
        int cellSize = 40;
        int gridStartX = (400 - wordLength * cellSize) / 2;
        int gridStartY = 80;

        for (int row = 0; row < maxAttempts; ++row) {
            std::vector<TextBox*> gridRow;
            for (int col = 0; col < wordLength; ++col) {
                TextBox* cell = new TextBox(gridStartX + col * cellSize,
                                            gridStartY + row * cellSize,
                                            cellSize - 5,
                                            cellSize - 5,
                                            "-");
                cell->box(FL_BORDER_BOX);
                cell->labelsize(16);
                cell->align(FL_ALIGN_CENTER);
                gridRow.push_back(cell);
            }
            grid.push_back(gridRow);
        }
    }

    void setupRow(const std::vector<std::string>& row, int y) {
        int buttonSize = 30;
        int xOffset = (400 - (int)row.size() * (buttonSize + 10)) / 2;

        for (const std::string& key : row) {
            Button* button = new Button(xOffset, y, buttonSize, buttonSize, key.c_str());
            keyboard.push_back(button);
            xOffset += buttonSize + 10;
        }
    }

    void setupKeyboard(int y) {
        std::vector<std::string> row1 = {"Q","W","E","R","T","Y","U","I","O","P"};
        std::vector<std::string> row2 = {"A","S","D","F","G","H","J","K","L"};
        std::vector<std::string> row3 = {"Z","X","C","V","B","N","M"};

        setupRow(row1, y);
        setupRow(row2, y + 50);
        setupRow(row3, y + 100);

        for (Button* key : keyboard) {
            key->callback([](Widget* w, void* app) {
                static_cast<Application*>(app)->handleKeyboardClick(w);
            }, this);
        }
    }

    // ---------- Event Handlers ----------
    void handleKeyboardClick(Widget* sender) {
        if (currentCol >= wordLength) return;

        Button* key = dynamic_cast<Button*>(sender);
        if (!key) return;

        std::string letter = key->label();
        grid[currentRow][currentCol]->label(letter.c_str());
        currentGuess += letter;
        currentCol++;
    }

    void handleDeleteClick(Widget*) {
        if (currentCol <= 0) return;

        currentCol--;
        currentGuess.pop_back();
        grid[currentRow][currentCol]->label("-");
    }

    void handleEnterClick(Widget*) {
        if (!game) {
            showMessage("No game started yet. Press Play Game.");
            return;
        }

        if ((int)currentGuess.length() != wordLength) {
            showMessage("Complete the word before pressing Enter.");
            return;
        }

        if (!isWordInList(currentGuess)) {
            showMessage("Word does not exist in the word list. Try again!");
            return;
        }

        std::string guessUp = currentGuess;
        std::transform(guessUp.begin(), guessUp.end(), guessUp.begin(), ::toupper);

        std::string feedbackStr = game->checkGuess(guessUp);

        for (int i = 0; i < wordLength; ++i) {
            TextBox* cell = grid[currentRow][i];
            cell->label(guessUp.substr(i, 1).c_str());

            if (feedbackStr[i] == 'G') cell->color(fl_rgb_color(0, 200, 0));
            else if (feedbackStr[i] == 'Y') cell->color(fl_rgb_color(255, 215, 0));
            else cell->color(fl_rgb_color(169, 169, 169));

            cell->redraw();
        }

        if (feedbackStr == std::string(wordLength, 'G')) {
            statsManager->recordGame(true);
            showMessage("Congratulations! You won!");
            startNewGame();
            return;
        }

        currentRow++;
        currentCol = 0;
        currentGuess.clear();

        if (currentRow >= maxAttempts) {
            statsManager->recordGame(false);
            showMessage(("Game Over! The correct word was: " + game->getTargetWord()).c_str());
            startNewGame();
        }
    }

    void handleGiveUpClick(Widget*) {
        if (!game) {
            showMessage("No game to give up on. Press Play Game.");
            return;
        }

        int response = fl_choice(
            "Do you really want to give up?",
            "No", "Yes", nullptr
        );

        if (response == 1) {
            std::string answer = game->getTargetWord();
            statsManager->recordGame(false);
            showMessage(("You gave up. The word was: " + answer).c_str());
            startNewGame();
        }
    }

    void clearStatisticsHandler(Widget*) {
        int response = fl_choice(
            "Are you sure you want to clear all statistics?",
            "No", "Yes", nullptr
        );

        if (response == 1) {
            statsManager->clearStats();
            showMessage("Statistics cleared successfully!");
            // Refresh the stats view if we’re on it
            if (currentView == "stats") showStats();
        }
    }

    void handleNavigationClick(Widget* sender) {
        if (sender == playButton) {
            // KEY FIX: ensure game exists before entering game screen
            if (!game) startNewGame();
            setCurrentView("game");
        } else if (sender == instructionsButton) {
            setCurrentView("instructions");
        } else if (sender == statsButton) {
            setCurrentView("stats");
        } else if (sender == quitButton) {
            window->hide();
        } else if (sender == backToMainButton) {
            setCurrentView("menu");
        }
    }

    // ---------- Views ----------
    void setCurrentView(const std::string& view) {
        currentView = view;
        updateDisplay();
    }

    void hideAll() {
        heading->hide();

        playButton->hide();
        instructionsButton->hide();
        statsButton->hide();
        quitButton->hide();
        backToMainButton->hide();

        clearStatsButton->hide();
        enterButton->hide();
        deleteButton->hide();
        giveUpButton->hide();

        instructionsText1->hide();
        instructionsText2->hide();
        instructionsText3->hide();
        instructionsText4->hide();
        instructionsText5->hide();
        instructionsText6->hide();

        stats1->hide();
        stats2->hide();
        stats3->hide();
        stats4->hide();

        feedback->hide();

        for (auto& row : grid) for (auto* cell : row) cell->hide();
        for (auto* key : keyboard) key->hide();
    }

    void showMenu() {
        heading->label("Main Menu");
        heading->show();

        playButton->show();
        instructionsButton->show();
        statsButton->show();
        quitButton->show();
    }

    void showInstructions() {
        heading->label("");
        heading->show();

        instructionsText1->label("- Each guess must be a valid five-letter word.");
        instructionsText2->label("- Tile colors show how close your guess was.");
        instructionsText3->label("- Green = correct letter in correct spot.");
        instructionsText4->label("- Yellow = letter exists but wrong spot.");
        instructionsText5->label("- Gray = letter not in the word.");
        instructionsText6->label("- Reset app for a new puzzle. Have fun!");

        TextBox* arr[] = {instructionsText1,instructionsText2,instructionsText3,instructionsText4,instructionsText5,instructionsText6};
        int sizes[] = {10,10,10,10,10,10};

        for (int i = 0; i < 6; i++) {
            arr[i]->labelsize(sizes[i]);
            arr[i]->align(FL_ALIGN_CENTER);
            arr[i]->show();
        }

        backToMainButton->show();
    }

    void showStats() {
        heading->label("");
        heading->show();

        // IMPORTANT: label() wants const char*, so build std::string first then c_str()
        std::string s1 = "Games Played: " + std::to_string(statsManager->getGamesPlayed());
        std::string s2 = "Wins: " + std::to_string(statsManager->getGamesWon());
        std::string s3 = "Losses: " + std::to_string(statsManager->getGamesLost());
        std::string s4 = "<3 Memories Made: " + std::to_string(statsManager->getGamesPlayed());

        stats1->label(s1.c_str());
        stats2->label(s2.c_str());
        stats3->label(s3.c_str());
        stats4->label(s4.c_str());

        TextBox* arr[] = {stats1, stats2, stats3, stats4};
        for (int i = 0; i < 4; i++) {
            arr[i]->labelsize(14);
            arr[i]->align(FL_ALIGN_CENTER);
            arr[i]->show();
        }

        clearStatsButton->show();
        backToMainButton->show();
    }

    void showGame() {
        heading->label("");
        heading->show();

        enterButton->show();
        deleteButton->show();
        giveUpButton->show();
        backToMainButton->show();

        for (auto& row : grid) for (auto* cell : row) cell->show();
        for (auto* key : keyboard) key->show();
    }

    void updateDisplay() {
        hideAll();

        if (currentView == "menu") showMenu();
        else if (currentView == "instructions") showInstructions();
        else if (currentView == "stats") showStats();
        else if (currentView == "game") showGame();
    }

    // ---------- Setup ----------
    void setup() {
        heading = new TextBox(10, 20, 380, 25, "Heading");
        heading->align(FL_ALIGN_CENTER);
        heading->labelsize(20);

        playButton = new Button(20, 80, 360, 30, "Play Game");
        instructionsButton = new Button(20, 150, 360, 30, "View Instructions");
        statsButton = new Button(20, 220, 360, 30, "View Statistics");
        quitButton = new Button(20, 290, 360, 30, "Quit");

        backToMainButton = new Button(20, 5, 360, 30, "Back to Main Menu");
        clearStatsButton = new Button(120, 350, 160, 30, "Clear Stats");

        enterButton = new Button(100, 450, 100, 30, "Enter");
        deleteButton = new Button(220, 450, 100, 30, "Delete");
        giveUpButton = new Button(10, 50, 80, 40, "Give Up?");

        instructionsText1 = new TextBox(20, 30, 360, 25, "");
        instructionsText2 = new TextBox(20, 60, 360, 25, "");
        instructionsText3 = new TextBox(20, 90, 360, 25, "");
        instructionsText4 = new TextBox(20, 120, 360, 25, "");
        instructionsText5 = new TextBox(20, 150, 360, 25, "");
        instructionsText6 = new TextBox(20, 180, 360, 25, "");

        stats1 = new TextBox(20, 80, 360, 25, "");
        stats2 = new TextBox(20, 120, 360, 25, "");
        stats3 = new TextBox(20, 160, 360, 25, "");
        stats4 = new TextBox(20, 200, 360, 25, "");

        feedback = new TextBox(20, 550, 360, 30, "");

        // Callbacks
        playButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleNavigationClick(w);
        }, this);
        instructionsButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleNavigationClick(w);
        }, this);
        statsButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleNavigationClick(w);
        }, this);
        quitButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleNavigationClick(w);
        }, this);
        backToMainButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleNavigationClick(w);
        }, this);

        clearStatsButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->clearStatisticsHandler(w);
        }, this);

        enterButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleEnterClick(w);
        }, this);

        deleteButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleDeleteClick(w);
        }, this);

        giveUpButton->callback([](Widget* w, void* app) {
            static_cast<Application*>(app)->handleGiveUpClick(w);
        }, this);

        statsManager = new Statistics(statsFile);
        game = nullptr;

        loadWords();
        setupGrid();
        setupKeyboard(300);

        currentView = "menu";
    }

public:
    Application() {
        theme();
        window = new Window(100, 100, 400, 500, "Wordle Game");
        setup();
        setCurrentView(currentView);
        Fl::redraw();
        window->show();
    }

    ~Application() {
        delete game;
        delete statsManager;

        for (auto& row : grid) for (auto* cell : row) delete cell;
        for (auto* key : keyboard) delete key;
    }
};

} // namespace bobcat

#endif
