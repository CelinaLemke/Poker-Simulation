#include "Bots/P2.h"
#include "Bots/StrategyUtils.h"
#include <cassert>
#include <iostream>

int main() {
    std::mt19937 rng(7);
    Player hero; hero.id=1; hero.chips=160; hero.totalBet=2; hero.currentBet=2;
    std::vector<std::string> board;
    std::vector<PublicPlayer> opp{{2,160,2,2,false,false},{3,160,2,2,false,false}};
    ActionContext a{0,2,4,162,true,2,0};
    BotContext ctx{hero,a,board,opp,6,0,0,2,3}; // hero button, IP
    auto act=[&](std::vector<std::string> h){hero.cards=std::move(h);return populationAction(ctx,rng).action;};
    assert(strategy::inPosition(ctx));
    assert(act({"s6","h6"})==RAISE);
    assert(populationAction(ctx,rng).raiseTo==5);
    assert(act({"s5","h5"})==FOLD);
    assert(act({"h9","h8"})==RAISE);
    assert(act({"h12","s11"})==RAISE);
    assert(act({"h7","s2"})==FOLD);
    assert(act({"h13","h9"})==RAISE);
    assert(act({"h13","h10"})==FOLD);
    a.raiseCount=1;a.highestBet=5;a.toCall=3;a.minRaiseTo=8;
    assert(act({"h10","s10"})==RAISE);
    assert(populationAction(ctx,rng).raiseTo==15);
    a.raiseCount=2;a.highestBet=18;a.toCall=16;a.minRaiseTo=30;
    assert(act({"h10","s10"})==CALL);
    assert(act({"h14","h4"})==CALL);
    assert(act({"h14","s4"})==FOLD);
    assert(act({"h14","h11"})==CALL);
    assert(act({"h14","h12"})==FOLD);
    assert(act({"h14","s14"})==RAISE);
    ctx.dealer=1; // hero OOP
    assert(!strategy::inPosition(ctx));
    assert(act({"h10","s10"})==FOLD);
    assert(act({"h13","s13"})==RAISE);
    a.raiseCount=3;
    assert(act({"h12","s12"})==FOLD);
    assert(act({"h14","s13"})==FOLD);
    assert(act({"h13","s13"})==CALL);
    // Pot odds against one short all-in, one deeper opponent. No access to
    // actual opponent cards, nor to the other player's excess side pot.
    hero.chips=10;hero.totalBet=10;hero.currentBet=0;hero.cards={"h14","h13"};
    board={"h12","h11","h10","s2","d3"};
    opp={{2,0,10,20,false,true},{3,100,40,50,false,false}};
    a.toCall=40;a.canRaise=false;ctx.pot=80;ctx.street=3;
    auto eq=strategy::estimateEquity(ctx,rng,20);
    assert(eq.call==10 && eq.contestablePot==60 && eq.equity==1.0);
    assert(populationAction(ctx,rng).action==CALL);
    hero.cards={"s4","d5"};board={"h14","h13","d11","s9","c2"};
    assert(populationAction(ctx,rng).action==FOLD);
    a.toCall=0;
    assert(populationAction(ctx,rng).action==CHECK);
    // Own flush draw, not board-only pair.
    ctx.street=1; hero.cards={"h14","h5"};board={"h2","h8","s11"};
    assert(strategy::classify(ctx).draw);
    // Standard draw odds: 9 flush outs, one card with future betting.
    hero.chips=100; hero.totalBet=10; hero.currentBet=0;
    hero.cards={"h14","h5"}; board={"h2","h8","s11"};
    opp={{2,100,10,20,false,false}}; ctx.pot=30; a.toCall=10;
    auto outs=strategy::estimateOuts(ctx);
    assert(outs.outs==9 && outs.contestablePot==40);
    assert(outs.hitChance>0.191 && outs.hitChance<0.192 && outs.potOdds==0.25);
    assert(populationAction(ctx,rng).action==FOLD);
    opp[0].allIn=true; opp[0].chips=0;
    outs=strategy::estimateOuts(ctx);
    assert(outs.hitChance>0.349 && outs.hitChance<0.350);
    assert(populationAction(ctx,rng).action==CALL);
    // Combo draw: 9 flush + 8 straight - 2 overlapping = 15.
    hero.cards={"h8","h9"}; board={"h6","h7","s13"};
    assert(strategy::estimateOuts(ctx).outs==15);
    // River has no outs.
    board.push_back("d2"); board.push_back("c3"); ctx.street=3;
    assert(strategy::estimateOuts(ctx).outs==0);
    std::cout << "Population tests passed\n";
}
