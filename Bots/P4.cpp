#include "P4.h"
#include "MixedStrategy.h"
#include "PreflopRanges.h"

namespace {
// Open | Call vs Open | 3-Bet | Call 3-Bet IP | OOP | 4-Bet | Call 4-Bet
// Danach: Open in BB, 3-Bet Faktor, 4-Bet Faktor, 3-Bet-Frequenz bei Call/3-Bet-Ueberschneidung.
const ranges::Table preflopRanges{{
    {"66+ A8s+ KTs+ QTs+ JTs T9s ATo+ KJo+", "55+ ATs+ KTs+ QTs+ JTs T9s AJo+ KQo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.1}, // UTG
    {"44+ A5s+ K9s+ Q9s+ J9s+ T9s 98s A9o+ KTo+ QJo", "55+ ATs+ KTs+ QTs+ JTs T9s AJo+ KQo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.1}, // MP
    {"33+ A2s+ K7s+ Q8s+ J8s+ T8s+ 98s 87s 76s A7o+ K9o+ QTo+ JTo", "22+ A2s+ K8s+ Q9s+ J9s+ T9s 98s 87s ATo+ KJo+ QJo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.1}, // CO
    {"22+ A2s+ K4s+ Q6s+ J7s+ T7s+ 97s+ 86s+ 75s+ 65s 54s A5o+ K8o+ Q9o+ J9o+ T9o", "22+ A2s+ K8s+ Q9s+ J9s+ T9s 98s 87s ATo+ KJo+ QJo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.1}, // BTN
    {"22+ A2s+ K6s+ Q7s+ J8s+ T8s+ 98s 87s 76s 65s A7o+ K9o+ QTo+ JTo", "22+ A2s+ K8s+ Q9s+ J9s+ T9s 98s 87s ATo+ KJo+ QJo", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.1}, // SB
    {"44+ A2s+ K8s+ Q9s+ J9s+ T9s 98s A9o+ KTo+ QJo", "22+ A2s+ K8s+ Q9s+ J9s+ T9s 98s 87s ATo+ KJo+ QJo A9s K9s Q9s J9s 87s 76s", "TT+ AQs+ AKo", "TT+ AQs+ AKo KQs", "JJ+ AQs+ AKo", "KK+", "KK+", 2.5,3.0,2.3,0.1}, // BB
}};
// Postflop Pot-Anteile (jeweils zufaellig eine der vier Groessen).
const std::array<std::array<double,4>,3> postflopSizes{{
    {{0.33,0.50,0.75,1.0}}, // Flop
    {{0.33,0.50,0.75,1.0}}, // Turn
    {{0.33,0.50,0.75,1.0}}  // River
}};
const MixedStyle style{0.12, 0.10, 0.65, 0.75};
}
Decision p4Action(const BotContext& ctx, std::mt19937& rng) {
    if(ctx.street==0) return ranges::decide(ctx,rng,ranges::at(preflopRanges,ctx));
    return mixedOutsAction(ctx,rng,style,postflopSizes.at(ctx.street-1));
}
