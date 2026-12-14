#include "../Bots/P1.h"
#include "../Bots/P3.h"
#include "../Bots/P4.h"
#include "../Bots/P5.h"
#include "../Bots/P6.h"
#include "../Bots/PolicyFeatures.h"
#include "../Bots/PluribusData.h"
#include <cassert>
#include <iostream>
int main() {
    assert(policy::data.size()==7562);
    assert(policy::foldMatrix.size()==1009);
    Player p; p.id=1; p.chips=168; p.currentBet=2; p.totalBet=2; p.cards={"h14","d14"};
    std::vector<PublicPlayer> opp{{2,168,2,2,false,false},{3,168,2,2,false,false}};
    std::vector<std::string> board;
    std::mt19937 rng(42);
    for(int street=0;street<4;++street) {
        if(street==1) board={"c14","s9","h3"};
        if(street==2) board.push_back("d4");
        if(street==3) board.push_back("c5");
        for(bool canRaise:{false,true}) for(int owed:{0,2,50}) {
            ActionContext a{0,owed,2+owed+2,170,canRaise,2+owed,owed?1:0};
            BotContext ctx{p,a,board,opp,6+owed,street,0,2,3};
            for(int i=0;i<20;++i) for(auto fn:{pAction,p3Action,p4Action,p5Action,p6Action}) {
                auto d=fn(ctx,rng);
                assert(d.action!=CHECK || owed==0);
                assert(d.action!=FOLD || owed>0);
                assert(d.action!=RAISE || (canRaise && d.raiseTo>=a.minRaiseTo && d.raiseTo<=a.maxRaiseTo));
                assert(d.action!=ALL_IN || canRaise || p.chips<=owed);
            }
        }
    }
    // 6-max: button 0, UTG 3. TT always opens for every bot and each position.
    opp={{2,168,0,0,false,false},{3,168,0,0,false,false},{4,168,0,0,false,false},{5,168,0,0,false,false},{6,168,0,0,false,false}};
    p.cards={"h10","d10"}; p.currentBet=0; p.totalBet=0; p.chips=170;
    board.clear(); ActionContext a{0,2,4,170,true,2,0};
    BotContext ctx{p,a,board,opp,3,0,0,2,6};
    for(int seat=0;seat<6;++seat) {
        a.playerIndex=seat;
        for(int i=0;i<20;++i) for(auto fn:{pAction,p3Action,p4Action,p5Action,p6Action})
            assert(fn(ctx,rng).action==RAISE);
    }
    a.playerIndex=3; p.cards={"h13","h6"}; // UTG K6s: 67% open
    int raised=0;
    for(int i=0;i<2000;++i) raised+=pAction(ctx,rng).action==RAISE;
    assert(raised>1240 && raised<1440);
    p.cards={"h7","d2"};
    for(int i=0;i<100;++i) assert(pAction(ctx,rng).action==FOLD);
    std::cout<<"Policy tests OK\n";
}
