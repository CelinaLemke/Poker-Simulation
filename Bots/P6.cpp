#include "P6.h"
#include "MixedStrategy.h"
#include "PreflopRanges.h"

namespace {
// Open | Call vs Open | 3-Bet | Call 3-Bet IP | OOP | 4-Bet | Call 4-Bet
// Danach: Open in BB, 3-Bet Faktor, 4-Bet Faktor, 3-Bet-Frequenz bei Call/3-Bet-Ueberschneidung.
const ranges::Table preflopRanges{{
    {"66+ A5s A4s ATs+ KTs+ QTs+ JTs T9s AJo+ KQo", "66+ AJs+ KQs QJs AJo+", "TT+ AQs+ AQo+ A5s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.5}, // UTG
    {"55+ A5s A4s A9s+ K9s+ Q9s+ J9s+ T9s 98s ATo+ KJo+", "66+ AJs+ KQs QJs AJo+", "TT+ AQs+ AQo+ A5s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.5}, // MP
    {"44+ A2s+ K8s+ Q9s+ J9s+ T8s+ 98s 87s 76s A9o+ KTo+ QJo", "44+ A5s A4s ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo", "TT+ AQs+ AQo+ A5s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.5}, // CO
    {"22+ A2s+ K5s+ Q7s+ J7s+ T7s+ 97s+ 86s+ 76s 65s 54s A5o+ K8o+ Q9o+ JTo", "44+ A5s A4s ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo", "TT+ AQs+ AQo+ A5s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.5}, // BTN
    {"33+ A2s+ K7s+ Q8s+ J8s+ T8s+ 98s 87s 76s A7o+ K9o+ QTo+ JTo", "44+ A5s A4s ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo", "TT+ AQs+ AQo+ A5s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.5}, // SB
    {"55+ A2s+ K9s+ Q9s+ J9s+ T9s 98s ATo+ KJo+", "44+ A5s A4s ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo A9s K9s Q9s J9s 87s 76s", "TT+ AQs+ AQo+ A5s", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.5}, // BB
}};
// Postflop Pot-Anteile (jeweils zufaellig eine der vier Groessen).
const std::array<std::array<double,4>,3> postflopSizes{{
    {{0.33,0.50,0.75,1.0}}, // Flop
    {{0.33,0.50,0.75,1.0}}, // Turn
    {{0.33,0.50,0.75,1.0}}  // River
}};
const MixedStyle style{0.015, 0.38, 0.55, 0.9};
}
Decision p6Action(const BotContext& ctx, std::mt19937& rng) {
    if(ctx.street==0) return ranges::decide(ctx,rng,ranges::at(preflopRanges,ctx));
    return mixedAction(ctx,rng,style,postflopSizes.at(ctx.street-1));
}
