#pragma once
#include "../BettingRound.h"
#include <random>

// Nur oeffentliche Informationen ueber andere Spieler (keine Hole Cards).
struct PublicPlayer {
    int id, chips, currentBet, totalBet;
    bool folded, allIn;
};

struct BotContext {
    const Player& player;                 // Eigene Hole Cards: player.cards
    const ActionContext& action;          // toCall, minRaiseTo, maxRaiseTo, canRaise
    const std::vector<std::string>& board; // Nur bereits aufgedeckte Karten
    const std::vector<PublicPlayer>& opponents;
    int pot;
    int street;                           // 0 Preflop, 1 Flop, 2 Turn, 3 River
    int dealer;                           // Sitzindex, 0-basiert
    int bigBlind;
    int seatCount = 6; // Anzahl Spieler, die diese Hand begonnen haben
    // Gegner stehen in Sitzreihenfolge, ohne den eigenen Sitz.
};

Decision decideAction(const BotContext& ctx, std::mt19937& rng);
const char* botName(BotType type);
