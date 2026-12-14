#pragma once
#include <vector>
#include <string>

enum class BotType { P1, P2, P3, P4, P5, P6 };

struct Player {
    int id = 0;
    int chips = 0;
    std::vector<std::string> cards;
    int currentBet = 0; // Einsatz auf dieser Street
    int totalBet = 0;   // Einsatz in dieser Hand
    bool folded = false;
    bool allIn = false;
    bool hasActed = false;
    BotType botType = BotType::P3;
};

enum PlayerAction { FOLD, CHECK, CALL, RAISE, ALL_IN };
