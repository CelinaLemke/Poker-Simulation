#include "BettingRound.h"
#include "Pot.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

static std::vector<Player> make(const std::vector<int>& stacks) {
    std::vector<Player> p(stacks.size());
    for (std::size_t i = 0; i < p.size(); ++i) { p[i].id = int(i)+1; p[i].chips = stacks[i]; }
    return p;
}
static void testPots() {
    auto p = make({100,200,300,300,151});
    int pot = 0;
    for (auto& x : p) putChips(x, x.chips, pot);
    p[4].folded = true;
    auto pots = buildPots(p);
    assert(pots.size() == 3 && pots[0].amount == 500 && pots[1].amount == 351 && pots[2].amount == 200);
    std::vector<HandResult> r{{THREE_OF_A_KIND,{14,13,12}}, {ONE_PAIR,{13,14,12,11}},
        {ONE_PAIR,{13,14,12,11}}, {HIGH_CARD,{14,13,12,11,9}}, {ROYAL_FLUSH,{}}};
    distributePots(p,pot,r,0);
    assert(pot == 0 && p[0].chips == 500 && p[1].chips == 176 && p[2].chips == 375 && p[3].chips == 0 && p[4].chips == 0);
}
static void testUncalled() {
    auto p = make({500,100});
    int pot = 0, step = 0;
    bettingRound(p,pot,0,0,2,100,[&](const ActionContext& c,const std::vector<Player>&) -> Decision {
        ++step; return {c.playerIndex == 0 ? ALL_IN : CALL};
    });
    assert(step == 2 && pot == 200 && p[0].chips == 400 && !p[0].allIn && p[1].allIn);
    resetStreet(p);
    bettingRound(p,pot,0,0,2,100,[](const ActionContext&,const std::vector<Player>&) -> Decision {
        throw std::logic_error("No more betting allowed");
    });
    assert(pot == 200);
}
static void testShortRaise(bool cumulative) {
    auto p = make({1000,150,cumulative ? 200 : 1000,1000});
    int pot = 0, step = 0;
    bettingRound(p,pot,0,0,4,100,[&](const ActionContext& c,const std::vector<Player>&) -> Decision {
        ++step;
        if (step == 1) return {RAISE,100};
        if (step == 2) return {ALL_IN};
        if (step == 3) return {cumulative ? ALL_IN : CALL};
        if (step == 4) return {CALL};
        if (step == 5) {
            assert(c.playerIndex == 0 && c.canRaise == cumulative);
            assert(c.minRaiseTo == (cumulative ? 300 : 250));
            if (cumulative) return {RAISE,300};
        }
        return {CALL};
    });
    assert(pot == (cumulative ? 950 : 600));
}
static void testFoldAndShortBlind() {
    auto p = make({1000,1000});
    int pot = 0;
    putChips(p[0],50,pot); putChips(p[1],100,pot);
    bettingRound(p,pot,0,100,2,100,[](const ActionContext&,const std::vector<Player>&) -> Decision { return {FOLD}; });
    assert(pot == 100 && p[1].chips == 950);
    distributePots(p,pot,std::vector<HandResult>(2,{HIGH_CARD,{}}),0);
    assert(p[1].chips == 1050 && p[0].chips == 950);
    p = make({1000,70}); pot = 0;
    putChips(p[0],50,pot); putChips(p[1],70,pot);
    bettingRound(p,pot,0,100,2,100,[](const ActionContext& c,const std::vector<Player>&) -> Decision {
        assert(c.toCall == 20 && !c.canRaise); return {CALL};
    });
    assert(pot == 140 && p[0].chips == 930);
}
static void testEvaluation() {
    auto a = evaluateResult({"h14","d14","s14","c14","h2","d3","s4"});
    auto b = evaluateResult({"h13","d13","s13","c13","h12","d11","s10"});
    assert(a.ranks[0] == 14 && compareHands(a,b) == 1);
    auto wheel = evaluateResult({"h14","d2","s3","c4","h5","d9","s10"});
    assert(wheel.combination == STRAIGHT && wheel.ranks[0] == 5);
    auto fh = evaluateResult({"h14","d14","s14","h13","d13","s13","c2"});
    assert(fh.combination == FULL_HOUSE && fh.ranks == std::vector<int>({14,13}));
    auto royal = evaluateResult({"h10","h11","h12","h13","h14","c2","s3"});
    assert(royal.combination == ROYAL_FLUSH && compareHands(royal,royal) == 0);
}
int main() {
    testPots(); testUncalled(); testShortRaise(false); testShortRaise(true);
    testFoldAndShortBlind(); testEvaluation();
    std::cout << "All tests passed\n";
}
