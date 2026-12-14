#pragma once
#include <vector>
#include <iosfwd>
#include "Player.h"
#include "HandEvaluation.h"

struct SidePot {
    int amount;
    std::vector<int> eligiblePlayers; // Indizes im players-Vektor
};

std::vector<SidePot> buildPots(const std::vector<Player>& players);
void distributePots(std::vector<Player>& players, int& pot,
                    const std::vector<HandResult>& results, int dealer,
                    std::ostream* log = nullptr);
