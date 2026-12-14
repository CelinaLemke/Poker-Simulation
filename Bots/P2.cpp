#include "P2.h"
#include "StrategyUtils.h"
#include <algorithm>
#include <cmath>
#include "PreflopRanges.h"

namespace {
using namespace strategy;
// Deine Vorgaben; identisch pro Position als Ausgangspunkt, jede Zeile editierbar.
// Open | Call vs Open (nur IP) | 3-Bet | Call 3-Bet IP | OOP | 4-Bet | Call 4-Bet | Sizes
const ranges::Table preflopRanges{{
    {"66+ A4s A5s K9s Q9s J9s 98s ATo+ KJo+ QJo", "TT+ AJs AQo KQs A5s A4s", "TT+ AQs+ AQo+", "TT+ AJs AQo KQs A5s A4s", "", "KK+", "KK+", 2.5,3.0,2.3,1.0}, // UTG
    {"66+ A4s A5s K9s Q9s J9s 98s ATo+ KJo+ QJo", "TT+ AJs AQo KQs A5s A4s", "TT+ AQs+ AQo+", "TT+ AJs AQo KQs A5s A4s", "", "KK+", "KK+", 2.5,3.0,2.3,1.0}, // MP
    {"66+ A4s A5s K9s Q9s J9s 98s ATo+ KJo+ QJo", "TT+ AJs AQo KQs A5s A4s", "TT+ AQs+ AQo+", "TT+ AJs AQo KQs A5s A4s", "", "KK+", "KK+", 2.5,3.0,2.3,1.0}, // CO
    {"66+ A4s A5s K9s Q9s J9s 98s ATo+ KJo+ QJo", "TT+ AJs AQo KQs A5s A4s", "TT+ AQs+ AQo+", "TT+ AJs AQo KQs A5s A4s", "", "KK+", "KK+", 2.5,3.0,2.3,1.0}, // BTN
    {"66+ A4s A5s K9s Q9s J9s 98s ATo+ KJo+ QJo", "TT+ AJs AQo KQs A5s A4s", "TT+ AQs+ AQo+", "TT+ AJs AQo KQs A5s A4s", "", "KK+", "KK+", 2.5,3.0,2.3,1.0}, // SB
    {"66+ A4s A5s K9s Q9s J9s 98s ATo+ KJo+ QJo", "TT+ AJs AQo KQs A5s A4s", "TT+ AQs+ AQo+", "TT+ AJs AQo KQs A5s A4s", "", "KK+", "KK+", 2.5,3.0,2.3,1.0}, // BB
}};
// Pot-Anteile Flop, Turn, River (starke Hand), Top Pair.
const std::array<double,3> strongSizes{0.65,0.75,0.90};
const std::array<double,3> topPairSizes{0.45,0.45,0.45};
Decision preflop(const BotContext& ctx,std::mt19937& rng) {
    auto cfg=ranges::at(preflopRanges,ctx);
    if(!inPosition(ctx)) cfg.callOpen.clear();
    return ranges::decide(ctx,rng,cfg);
}
}

Decision populationAction(const BotContext& ctx, std::mt19937& rng) {
    using namespace strategy;
    if (ctx.street == 0) return preflop(ctx,rng);
    const auto made=classify(ctx);
    const auto odds=estimateOuts(ctx);
    const double priceLimit=madeHandPriceLimit(ctx,made);
    if(ctx.action.toCall && odds.hitChance<odds.potOdds && priceLimit<odds.potOdds) return {FOLD};
    // Value bets only; draws call only when the direct price is right.
    if(ctx.action.canRaise && !ctx.action.toCall && made.topPairOrBetter)
        return raisePot(ctx,(made.strong?strongSizes:topPairSizes).at(ctx.street-1));
    if(ctx.action.canRaise && ctx.action.toCall && made.strong && priceLimit>=0.50 && odds.potOdds<=0.30)
        return raisePot(ctx,strongSizes.at(ctx.street-1));
    return checkOrCall(ctx);
}
