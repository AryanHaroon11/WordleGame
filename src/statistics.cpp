#include "Statistics.h"
#include <fstream>
#include <iostream>

Statistics::Statistics(const std::string& file)
    : statsFile(file), gamesPlayed(0), gamesWon(0), gamesLost(0) {
    loadStats();
}

void Statistics::recordGame(bool won) {
    gamesPlayed++;
    if (won) gamesWon++;
    else gamesLost++;
    saveStats();
}

void Statistics::clearStats() {
    gamesPlayed = 0;
    gamesWon = 0;
    gamesLost = 0;
    saveStats();
}

void Statistics::loadStats() {
    std::ifstream file(statsFile);
    if (!file.is_open()) {
        // Not fatal: file may not exist yet
        return;
    }
    file >> gamesPlayed >> gamesWon >> gamesLost;
    file.close();
}

void Statistics::saveStats() {
    std::ofstream file(statsFile, std::ios::trunc);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open statistics file to save!\n";
        return;
    }
    file << gamesPlayed << " " << gamesWon << " " << gamesLost << "\n";
    file.close();
}
