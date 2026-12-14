#include "P5.h"
#include "MixedStrategy.h"
#include "PreflopRanges.h"

namespace {
// Open | Call vs Open | 3-Bet | Call 3-Bet IP | OOP | 4-Bet | Call 4-Bet
// Danach: Open in BB, 3-Bet Faktor, 4-Bet Faktor, 3-Bet-Frequenz bei Call/3-Bet-Ueberschneidung.
const ranges::Table preflopRanges{{
    {"55+ A2s+ K9s+ Q9s+ J9s+ T9s 98s ATo+ KJo+ QJo", "77+ ATs+ KJs+ QJs AQo+", "TT+ AJs+ AQo+ KQs A5s A4s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 3.0,3.0,2.3,0.8}, // UTG
    {"44+ A2s+ K8s+ Q8s+ J8s+ T8s+ 98s 87s A9o+ KTo+ QTo+ JTo", "77+ ATs+ KJs+ QJs AQo+", "TT+ AJs+ AQo+ KQs A5s A4s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 3.0,3.0,2.3,0.8}, // MP
    {"33+ A2s+ K6s+ Q7s+ J7s+ T7s+ 97s+ 86s+ 76s 65s A7o+ K9o+ Q9o+ JTo", "55+ A8s+ KTs+ QTs+ JTs T9s ATo+ KJo+", "TT+ AJs+ AQo+ KQs A5s A4s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 3.0,3.0,2.3,0.8}, // CO
    {"22+ A2s+ K2s+ Q5s+ J6s+ T6s+ 96s+ 85s+ 75s+ 64s+ 54s A2o+ K7o+ Q8o+ J8o+ T9o", "55+ A8s+ KTs+ QTs+ JTs T9s ATo+ KJo+", "TT+ AJs+ AQo+ KQs A5s A4s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 3.0,3.0,2.3,0.8}, // BTN
    {"22+ A2s+ K4s+ Q6s+ J7s+ T7s+ 97s+ 86s+ 75s+ 65s 54s A5o+ K8o+ Q9o+ J9o+", "55+ A8s+ KTs+ QTs+ JTs T9s ATo+ KJo+", "TT+ AJs+ AQo+ KQs A5s A4s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 3.0,3.0,2.3,0.8}, // SB
    {"44+ A2s+ K7s+ Q8s+ J8s+ T8s+ 98s 87s A8o+ KTo+ QTo+", "55+ A8s+ KTs+ QTs+ JTs T9s ATo+ KJo+ A9s K9s Q9s J9s 87s 76s", "TT+ AJs+ AQo+ KQs A5s A4s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 3.0,3.0,2.3,0.8}, // BB
}};
// Postflop Pot-Anteile (jeweils zufaellig eine der vier Groessen).
const std::array<std::array<double,4>,3> postflopSizes{{
    {{0.33,0.50,0.75,1.0}}, // Flop
    {{0.33,0.50,0.75,1.0}}, // Turn
    {{0.33,0.50,0.75,1.0}}  // River
}};
const MixedStyle style{0.065, 0.65, 0.51, 1.15};
}
Decision p5Action(const BotContext& ctx, std::mt19937& rng) {
    if(ctx.street==0) return ranges::decide(ctx,rng,ranges::at(preflopRanges,ctx));
    return mixedAction(ctx,rng,style,postflopSizes.at(ctx.street-1));
}
