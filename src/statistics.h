#ifndef STATISTICS_H
#define STATISTICS_H

#include <string>

class Statistics {
private:
    std::string statsFile;
    int gamesPlayed;
    int gamesWon;
    int gamesLost;

    void loadStats();
    void saveStats();

public:
    Statistics(const std::string& file);

    void recordGame(bool won);
    void clearStats();

    int getGamesPlayed() const { return gamesPlayed; }
    int getGamesWon() const { return gamesWon; }
    int getGamesLost() const { return gamesLost; }
};

#endif
