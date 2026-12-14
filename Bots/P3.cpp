#include "P3.h"
#include "MixedStrategy.h"
#include "PreflopRanges.h"

namespace {
// Open | Call vs Open | 3-Bet | Call 3-Bet IP | OOP | 4-Bet | Call 4-Bet
// Danach: Open in BB, 3-Bet Faktor, 4-Bet Faktor, 3-Bet-Frequenz bei Call/3-Bet-Ueberschneidung.
const ranges::Table preflopRanges{{
    {"77+ ATs+ KJs+ QJs JTs AJo+ KQo", "88+ AJs+ KQs AQo+", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.6}, // UTG
    {"66+ A9s+ KTs+ QTs+ JTs T9s ATo+ KJo+ QJo", "88+ AJs+ KQs AQo+", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.6}, // MP
    {"55+ A5s A4s A8s+ K9s+ Q9s+ J9s+ T9s 98s ATo+ KJo+ QJo", "66+ ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.6}, // CO
    {"44+ A2s+ K7s+ Q8s+ J8s+ T8s+ 98s 87s 76s A8o+ KTo+ QTo+ JTo", "66+ ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.6}, // BTN
    {"55+ A2s+ K8s+ Q9s+ J9s+ T9s 98s 87s A9o+ KTo+ QJo", "66+ ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.6}, // SB
    {"66+ A5s A4s ATs+ KTs+ QTs+ JTs ATo+ KJo+", "66+ ATs+ KTs+ QTs+ JTs T9s 98s AJo+ KQo A9s K9s Q9s J9s 87s 76s", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.6}, // BB
}};
// Postflop Pot-Anteile (jeweils zufaellig eine der vier Groessen).
const std::array<std::array<double,4>,3> postflopSizes{{
    {{0.33,0.50,0.75,1.0}}, // Flop
    {{0.33,0.50,0.75,1.0}}, // Turn
    {{0.33,0.50,0.75,1.0}}  // River
}};
const MixedStyle style{-0.045, 0.30, 0.60, 1.0};
}
Decision p3Action(const BotContext& ctx, std::mt19937& rng) {
    if(ctx.street==0) return ranges::decide(ctx,rng,ranges::at(preflopRanges,ctx));
    return mixedOutsAction(ctx,rng,style,postflopSizes.at(ctx.street-1));
}
