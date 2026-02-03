#ifndef WORDLE_H
#define WORDLE_H

#include <string>

class Wordle {
private:
    std::string targetWord;

public:
    Wordle(const std::string& target);
    std::string checkGuess(const std::string& guess);
    std::string getTargetWord() const;
};

#endif
