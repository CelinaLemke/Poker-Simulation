#include "BettingRound.h"
#include <algorithm>
#include <ostream>
#include <stdexcept>

void putChips(Player& player, int amount, int& pot) {
    if (amount < 0 || amount > player.chips)
        throw std::logic_error("Invalid chip amount");
    player.chips -= amount;
    player.currentBet += amount;
    player.totalBet += amount;
    pot += amount;
    player.allIn = (player.chips == 0);
}

void resetStreet(std::vector<Player>& players) {
    for (auto& p : players) {
        p.currentBet = 0;
        p.hasActed = false;
    }
}

int activePlayers(const std::vector<Player>& players) {
    return static_cast<int>(std::count_if(players.begin(), players.end(),
                                        [](const Player& p){ return !p.folded; }));
}

// Ein Einsatz, den niemand gedeckt hat, gehoert nicht in den Pot.
static void refundUncalled(std::vector<Player>& players, int& pot, std::ostream* log) {
    int top = 0, second = 0, owner = -1;
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        int bet = players[i].currentBet;
        if (bet > top) { second = top; top = bet; owner = i; }
        else if (bet > second) second = bet;
    }
    if (owner >= 0 && top > second) {
        auto& p = players[owner];
        if (p.folded) throw std::logic_error("Uncalled bet from folded player");
        int refund = top - second;
        p.chips += refund;
        p.currentBet -= refund;
        p.totalBet -= refund;
        p.allIn = (p.chips == 0);
        pot -= refund;
        if (log) *log << "  Uncalled bet: P" << p.id << " gets " << refund << " back\n";
    }
}

void bettingRound(std::vector<Player>& players, int& pot, int startPlayer,
                  int highestBet, int numberofPlayers, int bigBlind,
                  const ActionProvider& chooseAction, std::ostream* log) {
    if (numberofPlayers != static_cast<int>(players.size()) || numberofPlayers < 2 ||
        startPlayer < 0 || startPlayer >= numberofPlayers || bigBlind <= 0)
        throw std::invalid_argument("Invalid betting round");
    int lastFullRaise = bigBlind;
    int raiseCount = 0;
    int currentPlayer = startPlayer;

    while (activePlayers(players) > 1) {
        int withChips = 0, actualHighest = 0;
        for (const auto& p : players) {
            if (!p.folded && !p.allIn) ++withChips;
            actualHighest = std::max(actualHighest, p.currentBet);
        }
        if (withChips == 0) break;
        // Gegen ausschliesslich All-in-Spieler ist kein weiterer Raise moeglich.
        int target = withChips == 1 ? actualHighest : highestBet;
        auto needsAction = [&](const Player& p) {
            return !p.folded && !p.allIn &&
                (p.currentBet < target || (withChips > 1 && !p.hasActed));
        };
        if (std::none_of(players.begin(), players.end(), needsAction)) break;
        Player& p = players[currentPlayer];
        if (needsAction(p)) {
            int toCall = std::max(0, target - p.currentBet);
            int maxRaiseTo = p.currentBet + p.chips;
            // currentBet speichert zugleich den Stand nach der letzten Aktion.
            // Mehrere kurze All-ins koennen zusammen die Action wieder oeffnen.
            bool reopened = !p.hasActed || highestBet - p.currentBet >= lastFullRaise;
            bool canRaise = withChips > 1 && reopened && maxRaiseTo > highestBet;
            int minRaiseTo = highestBet + lastFullRaise;
            ActionContext ctx{currentPlayer, toCall, minRaiseTo, maxRaiseTo, canRaise, highestBet, raiseCount};
            Decision d = chooseAction(ctx, players);
            int before = p.currentBet;
            int oldHighest = highestBet;
            const char* name = "";
            switch (d.action) {
                case FOLD:
                    p.folded = true; name = "fold"; break;
                case CHECK:
                    if (toCall != 0) throw std::logic_error("Illegal check");
                    name = "check"; break;
                case CALL:
                    putChips(p, std::min(toCall, p.chips), pot);
                    name = toCall ? "call" : "check"; break;
                case ALL_IN:
                case RAISE: {
                    int raiseTo = d.action == ALL_IN ? maxRaiseTo : d.raiseTo;
                    if (d.action == ALL_IN && raiseTo <= target) {
                        putChips(p, p.chips, pot); name = "call"; break;
                    }
                    if (!canRaise || raiseTo <= highestBet || raiseTo > maxRaiseTo ||
                        (raiseTo < minRaiseTo && raiseTo != maxRaiseTo))
                        throw std::logic_error("Illegal raise or all-in");
                    putChips(p, raiseTo - p.currentBet, pot);
                    highestBet = raiseTo;
                    ++raiseCount;
                    if (raiseTo - oldHighest >= lastFullRaise)
                        lastFullRaise = raiseTo - oldHighest;
                    name = oldHighest == 0 ? "bet" : "raise to";
                    break;
                }
                default: throw std::logic_error("Unknown action");
            }
            p.hasActed = true;
            if (log) {
                *log << "  P" << p.id << ' ' << name;
                if (d.action == RAISE || (d.action == ALL_IN && p.currentBet > oldHighest))
                    *log << ' ' << p.currentBet;
                else if (p.currentBet > before) *log << ' ' << p.currentBet - before;
                if (p.allIn) *log << " (ALL-IN)";
                *log << '\n';
            }
        }
        currentPlayer = (currentPlayer + 1) % numberofPlayers;
    }
    refundUncalled(players, pot, log);
}
