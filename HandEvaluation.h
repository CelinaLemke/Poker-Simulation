#pragma once

#include <vector>
#include <string>

enum HandCombination {
    HIGH_CARD = 1,
    ONE_PAIR,
    TWO_PAIR,
    THREE_OF_A_KIND,
    STRAIGHT,
    FLUSH,
    FULL_HOUSE,
    FOUR_OF_A_KIND,
    STRAIGHT_FLUSH,
    ROYAL_FLUSH = 10,
};

struct HandResult{
    HandCombination combination;
    std::vector<int> ranks;
};


HandResult evaluateResult(const std::vector<std::string>& card);

int compareHands (const HandResult& hand1, const HandResult& hand2);

