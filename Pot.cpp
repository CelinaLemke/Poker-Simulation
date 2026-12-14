#include "Pot.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <ostream>

std::vector<SidePot> buildPots(const std::vector<Player>& players) {
    std::vector<int> levels;
    for (const auto& p : players)
        if (p.totalBet > 0) levels.push_back(p.totalBet);
    std::sort(levels.begin(), levels.end());
    levels.erase(std::unique(levels.begin(), levels.end()), levels.end());

    std::vector<SidePot> pots;
    int previous = 0;
    for (int level : levels) {
        int contributors = 0;
        std::vector<int> eligible;
        for (int i = 0; i < static_cast<int>(players.size()); ++i) {
            if (players[i].totalBet >= level) {
                ++contributors; // Folded-Spieler zahlen weiterhin in den Pot.
                if (!players[i].folded) eligible.push_back(i);
            }
        }
        if (eligible.empty()) throw std::logic_error("Pot without eligible player");
        int amount = (level - previous) * contributors;
        // Identische Gewinnergruppen koennen in einem Pot zusammengefasst werden.
        if (!pots.empty() && pots.back().eligiblePlayers == eligible)
            pots.back().amount += amount;
        else
            pots.push_back({amount, eligible});
        previous = level;
    }
    return pots;
}

void distributePots(std::vector<Player>& players, int& pot,
                    const std::vector<HandResult>& results, int dealer,
                    std::ostream* log) {
    int n = static_cast<int>(players.size());
    if (n < 2 || dealer < 0 || dealer >= n || results.size() != players.size())
        throw std::invalid_argument("Invalid showdown");
    int committed = 0;
    int live = 0, lastLive = -1;
    for (int i = 0; i < n; ++i) {
        committed += players[i].totalBet;
        if (!players[i].folded) { ++live; lastLive = i; }
    }
    if (committed != pot || live == 0) throw std::logic_error("Invalid pot balance");
    if (live == 1) {
        players[lastLive].chips += pot;
        if (log) *log << "P" << players[lastLive].id << " wins " << pot << " (everyone else folded)\n";
        pot = 0;
        return;
    }
    auto pots = buildPots(players);
    for (std::size_t k = 0; k < pots.size(); ++k) {
        const auto& side = pots[k];
        std::vector<int> winners;
        for (int i : side.eligiblePlayers) {
            int cmp = winners.empty() ? 1 : compareHands(results[i], results[winners.front()]);
            if (cmp > 0) { winners.clear(); winners.push_back(i); }
            else if (cmp == 0) winners.push_back(i);
        }
        // Odd chip: erster Gewinner links vom Dealer, dann im Uhrzeigersinn.
        auto seatOrder = [=](int i) { return (i - dealer - 1 + n) % n; };
        std::sort(winners.begin(), winners.end(), [&](int a, int b){ return seatOrder(a) < seatOrder(b); });
        int share = side.amount / static_cast<int>(winners.size());
        int remainder = side.amount % static_cast<int>(winners.size());
        if (log) {
            if (k == 0) *log << "Main Pot"; else *log << "Side Pot " << k;
            *log << ": " << side.amount << (winners.size() > 1 ? " (SPLIT)" : "") << '\n';
        }
        for (int i : winners) {
            int payout = share + (remainder > 0 ? 1 : 0);
            if (remainder > 0) --remainder;
            players[i].chips += payout;
            if (log) *log << "  P" << players[i].id << " wins " << payout << '\n';
        }
        pot -= side.amount;
    }
    if (pot != 0) throw std::logic_error("Pot not fully distributed");
}
