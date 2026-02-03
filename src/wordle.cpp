#include "Wordle.h"
#include <vector>

Wordle::Wordle(const std::string& target) : targetWord(target) {}

std::string Wordle::checkGuess(const std::string& guess) {
    std::string feedback(guess.length(), 'X'); // X = not in word
    std::vector<bool> used(targetWord.length(), false);

    // Exact matches
    for (size_t i = 0; i < guess.length(); ++i) {
        if (guess[i] == targetWord[i]) {
            feedback[i] = 'G';
            used[i] = true;
        }
    }

    // Wrong-position matches
    for (size_t i = 0; i < guess.length(); ++i) {
        if (feedback[i] == 'G') continue;
        for (size_t j = 0; j < targetWord.length(); ++j) {
            if (!used[j] && guess[i] == targetWord[j]) {
                feedback[i] = 'Y';
                used[j] = true;
                break;
            }
        }
    }

    return feedback;
}

std::string Wordle::getTargetWord() const {
    return targetWord;
}
