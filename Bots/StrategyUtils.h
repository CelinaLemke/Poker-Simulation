#pragma once
#include "Bot.h"
#include <string>

namespace strategy {
// Karten im Engine-Format h14, s10 etc.
int rank(const std::string& card);
std::string handCode(const std::vector<std::string>& cards);
bool inPosition(const BotContext& ctx);
Decision checkOrFold(const BotContext& ctx);
Decision checkOrCall(const BotContext& ctx);
Decision raiseTo(const BotContext& ctx, int target);
Decision raisePot(const BotContext& ctx, double fraction);

struct MadeHand {
    bool hit;       // eigene Karten bilden ein Paar oder verbessern eine starke Hand
    bool topPairOrBetter;
    bool strong;    // eigene Two Pair oder besser
    bool draw;      // eigener Flush-/Straight-Draw, kein reiner Board-Draw
};
MadeHand classify(const BotContext& ctx);
struct EquityResult {
    double equity;    // anteilig erwartete Auszahlung am erreichbaren Pot
    double showdownEquity; // gegen alle aktiven Gegner
    double potOdds;
    double expectedPayout;
    int call;
    int contestablePot; // inklusive Call, ohne ungewinnbare Side Pots
};
// Classical outs: hit probability, not showdown equity.
struct OutsResult { int outs, call, contestablePot; double hitChance, potOdds; };
OutsResult estimateOuts(const BotContext& ctx);
double madeHandPriceLimit(const BotContext& ctx, const MadeHand& made);
EquityResult estimateEquity(const BotContext& ctx, std::mt19937& rng, int samples = 240);
}
