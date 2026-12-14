#pragma once
#include <vector>
#include <functional>
#include <iosfwd>
#include "Player.h"

struct Decision {
    PlayerAction action;
    int raiseTo = 0; // Gesamteinsatz dieser Street, nicht der Aufpreis!
};

struct ActionContext {
    int playerIndex;
    int toCall;
    int minRaiseTo;
    int maxRaiseTo;
    bool canRaise; // auch ein kurzer All-in-Raise kann erlaubt sein
    int highestBet = 0;
    int raiseCount = 0; // Preflop: Open = 1, 3-bet = 2, 4-bet = 3
};
using ActionProvider = std::function<Decision(const ActionContext&, const std::vector<Player>&)>;

void putChips(Player& player, int amount, int& pot);
void resetStreet(std::vector<Player>& players);
int activePlayers(const std::vector<Player>& players);
void bettingRound(std::vector<Player>& players, int& pot, int startPlayer,
                  int highestBet, int numberofPlayers, int bigBlind,
                  const ActionProvider& chooseAction, std::ostream* log = nullptr);
