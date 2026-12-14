#include "P1.h"
#include "PreflopRanges.h"
#include "PluribusData.h"
#include <array>
#include <cmath>
#include <map>

namespace {
// Editierbare Open-Raise-Frequenzen in Prozent. Nicht gelistete Haende = 0.
// Die Handbezeichnung aus der gelieferten Tabelle ist massgeblich.
const std::map<std::string,std::map<std::string,int>> openRanges = {
    {"UTG", {
        {"AA",100}, {"AKs",100}, {"AQs",100}, {"AJs",100}, {"ATs",100}, {"A9s",100}, {"A8s",100}, {"A7s",100}, {"A6s",100}, {"A5s",100}, {"A4s",100}, {"A3s",100}, {"A2s",100},
        {"AKo",100}, {"KK",100}, {"KQs",100}, {"KJs",100}, {"KTs",100}, {"K9s",100}, {"K8s",100}, {"K7s",100}, {"K6s",67},
        {"AQo",100}, {"KQo",100}, {"QQ",100}, {"QJs",100}, {"QTs",100}, {"Q9s",100},
        {"AJo",100}, {"KJo",55}, {"QJo",31}, {"JJ",100}, {"JTs",100}, {"J9s",100},
        {"ATo",100}, {"KTo",21}, {"JTo",18}, {"TT",100}, {"T9s",100}, {"T8s",25},
        {"T9o",100}, {"99",100}, {"98s",40},
        {"88",100},
        {"77",100}, {"76s",60},
        {"66",100}, {"65s",50},
        {"55",100},
        {"44",100},
    }},
    {"MP", {
        {"AA",100}, {"AKs",100}, {"AQs",100}, {"AJs",100}, {"ATs",100}, {"A9s",100}, {"A8s",100}, {"A7s",100}, {"A6s",50}, {"A5s",100}, {"A4s",100}, {"A3s",100}, {"A2s",88},
        {"AKo",100}, {"KK",100}, {"KQs",100}, {"KJs",100}, {"KTs",100}, {"K9s",75}, {"K8s",67}, {"K7s",83}, {"K6s",80}, {"K5s",67},
        {"AQo",100}, {"KQo",80}, {"QQ",100}, {"QJs",100}, {"QTs",100}, {"Q9s",100}, {"Q8s",75},
        {"AJo",73}, {"KJo",94}, {"QJo",80}, {"JJ",100}, {"JTs",100}, {"J9s",75},
        {"ATo",57}, {"KTo",31}, {"QTo",22}, {"JTo",40}, {"TT",100}, {"T9s",50}, {"T8s",83},
        {"A9o",15}, {"T9o",100}, {"99",100}, {"98s",78},
        {"88",100}, {"87s",71},
        {"77",100}, {"76s",100},
        {"66",100}, {"65s",40},
        {"55",100},
        {"44",100},
        {"33",57},
    }},
    {"CO", {
        {"AA",100}, {"AKs",100}, {"AQs",100}, {"AJs",100}, {"ATs",100}, {"A9s",100}, {"A8s",100}, {"A7s",86}, {"A6s",71}, {"A5s",83}, {"A4s",100}, {"A3s",100}, {"A2s",75},
        {"AKo",100}, {"KK",100}, {"KQs",100}, {"KJs",100}, {"KTs",100}, {"K9s",100}, {"K8s",33}, {"K7s",57}, {"K6s",100}, {"K5s",100}, {"K4s",67}, {"K3s",50},
        {"AQo",100}, {"KQo",94}, {"QQ",100}, {"QJs",100}, {"QTs",100}, {"Q9s",100}, {"Q8s",100}, {"Q7s",50}, {"Q6s",63}, {"Q5s",33},
        {"AJo",56}, {"KJo",86}, {"QJo",67}, {"JJ",100}, {"JTs",100}, {"J9s",75}, {"J8s",75}, {"J7s",57},
        {"ATo",67}, {"KTo",88}, {"QTo",73}, {"JTo",65}, {"TT",100}, {"T9s",100}, {"T8s",100}, {"T7s",100},
        {"A9o",56}, {"T9o",7}, {"99",100}, {"98s",80}, {"97s",43},
        {"A8o",68}, {"88",100}, {"87s",67}, {"86s",67},
        {"77",100}, {"76s",67},
        {"66",100}, {"65s",100},
        {"55",80}, {"54s",40},
        {"44",60},
        {"33",64},
        {"22",55},
    }},
    {"BTN", {
        {"AA",100}, {"AKs",100}, {"AQs",100}, {"AJs",100}, {"ATs",100}, {"A9s",86}, {"A8s",100}, {"A7s",100}, {"A6s",100}, {"A5s",100}, {"A4s",100}, {"A3s",100}, {"A2s",100},
        {"AKo",100}, {"KK",100}, {"KQs",100}, {"KJs",100}, {"KTs",100}, {"K9s",100}, {"K8s",67}, {"K7s",100}, {"K6s",67}, {"K5s",100}, {"K4s",43}, {"K3s",50}, {"K2s",40},
        {"AQo",100}, {"KQo",100}, {"QQ",100}, {"QJs",100}, {"QTs",80}, {"Q9s",100}, {"Q8s",100}, {"Q7s",33}, {"Q6s",63}, {"Q5s",100}, {"Q4s",67}, {"Q3s",20}, {"Q2s",17},
        {"AJo",100}, {"KJo",100}, {"QJo",89}, {"JJ",100}, {"JTs",100}, {"J9s",88}, {"J8s",33}, {"J7s",50}, {"J6s",25}, {"J5s",75}, {"J4s",25},
        {"ATo",94}, {"KTo",53}, {"QTo",33}, {"JTo",57}, {"TT",100}, {"T9s",75}, {"T8s",100}, {"T6s",75}, {"T5s",50},
        {"A9o",31}, {"K9o",56}, {"Q9o",25}, {"J9o",8}, {"T9o",37}, {"99",86}, {"98s",100}, {"97s",50}, {"96s",17},
        {"A8o",44}, {"K8o",50}, {"T8o",45}, {"98o",46}, {"88",100}, {"87s",100}, {"86s",100}, {"85s",38},
        {"A7o",53}, {"77",100}, {"76s",83}, {"75s",50},
        {"A6o",47}, {"66",85}, {"65s",100}, {"64s",33},
        {"A5o",33}, {"55",100}, {"54s",100},
        {"A4o",40}, {"44",100},
        {"A3o",30}, {"33",100},
        {"22",100},
    }},
    {"SB", {
        {"AA",100}, {"AKs",100}, {"AQs",100}, {"AJs",100}, {"ATs",100}, {"A9s",100}, {"A8s",100}, {"A7s",100}, {"A6s",82}, {"A5s",50}, {"A4s",100}, {"A3s",100}, {"A2s",57},
        {"AKo",100}, {"KK",100}, {"KQs",100}, {"KJs",75}, {"KTs",100}, {"K9s",100}, {"K8s",75}, {"K7s",71}, {"K5s",100}, {"K2s",33},
        {"AQo",100}, {"KQo",80}, {"QQ",100}, {"QJs",100}, {"QTs",100}, {"Q9s",63}, {"Q8s",43}, {"Q7s",50}, {"Q4s",43}, {"Q3s",46},
        {"AJo",100}, {"KJo",60}, {"QJo",46}, {"JJ",100}, {"JTs",100}, {"J9s",100}, {"J8s",13}, {"J7s",25}, {"J4s",50},
        {"ATo",75}, {"KTo",36}, {"QTo",20}, {"JTo",40}, {"TT",100}, {"T9s",71}, {"T8s",71}, {"T7s",25}, {"T5s",50}, {"T3s",33}, {"T2s",67},
        {"A9o",27}, {"K9o",26}, {"Q9o",38}, {"J9o",23}, {"T9o",47}, {"99",100}, {"98s",100}, {"95s",43}, {"94s",50}, {"93s",29},
        {"A8o",35}, {"K8o",8}, {"Q8o",41}, {"J8o",10}, {"T8o",13}, {"98o",41}, {"88",100}, {"87s",67}, {"86s",25}, {"85s",33}, {"84s",25},
        {"A7o",24}, {"K7o",25}, {"Q7o",25}, {"J7o",38}, {"T7o",15}, {"97o",20}, {"87o",25}, {"77",100}, {"76s",100}, {"75s",33}, {"74s",40},
        {"A6o",50}, {"K6o",33}, {"Q6o",20}, {"76o",14}, {"66",100}, {"65s",100}, {"64s",100}, {"63s",43},
        {"A5o",21}, {"K5o",18}, {"Q5o",24}, {"65o",29}, {"55",100}, {"54s",100}, {"53s",20},
        {"A4o",18}, {"K4o",24}, {"44",100}, {"43s",25},
        {"A3o",20}, {"33",83},
        {"A2o",29}, {"22",78},
    }},
    {"BB", {
        {"AA",100}, {"AKs",100}, {"AQs",100}, {"AJs",100}, {"ATs",100}, {"A9s",100}, {"A8s",100}, {"A7s",100}, {"A6s",100}, {"A5s",100}, {"A4s",100}, {"A3s",100}, {"A2s",50},
        {"AKo",100}, {"KK",100}, {"KQs",67}, {"KJs",67}, {"KTs",57}, {"K9s",100}, {"K8s",100}, {"K7s",88}, {"K6s",100}, {"K5s",75}, {"K4s",80}, {"K3s",88}, {"K2s",100},
        {"AQo",100}, {"KQo",90}, {"QQ",100}, {"QJs",71}, {"QTs",75}, {"Q9s",100}, {"Q8s",86}, {"Q7s",89}, {"Q6s",75}, {"Q5s",71}, {"Q4s",100}, {"Q3s",75}, {"Q2s",100},
        {"AJo",80}, {"KJo",96}, {"QJo",77}, {"JJ",100}, {"JTs",86}, {"J9s",100}, {"J8s",67}, {"J7s",86}, {"J6s",33}, {"J5s",100}, {"J4s",100}, {"J3s",67}, {"J2s",43},
        {"ATo",100}, {"KTo",75}, {"QTo",73}, {"JTo",83}, {"TT",100}, {"T9s",100}, {"T8s",50}, {"T7s",57}, {"T6s",100}, {"T5s",100}, {"T4s",75}, {"T3s",29}, {"T2s",57},
        {"A9o",80}, {"K9o",60}, {"Q9o",57}, {"J9o",73}, {"T9o",78}, {"99",67}, {"98s",100}, {"97s",40}, {"96s",100}, {"95s",57}, {"94s",50}, {"93s",56}, {"92s",20},
        {"A8o",77}, {"K8o",75}, {"Q8o",50}, {"J8o",27}, {"T8o",56}, {"98o",54}, {"88",67}, {"87s",75}, {"86s",100}, {"85s",100}, {"84s",50}, {"83s",33}, {"82s",60},
        {"A7o",67}, {"K7o",46}, {"Q7o",43}, {"J7o",18}, {"T7o",27}, {"97o",38}, {"87o",45}, {"77",100}, {"76s",100}, {"75s",100}, {"74s",100}, {"73s",60},
        {"A6o",74}, {"Q6o",16}, {"J6o",22}, {"96o",31}, {"86o",25}, {"76o",73}, {"66",100}, {"65s",86}, {"64s",80}, {"63s",67}, {"62s",43},
        {"A5o",58}, {"K5o",55}, {"95o",7}, {"85o",27}, {"75o",36}, {"65o",67}, {"55",100}, {"54s",75}, {"53s",100}, {"52s",100},
        {"A4o",69}, {"K4o",39}, {"Q4o",9}, {"J4o",24}, {"T4o",10}, {"94o",28}, {"84o",27}, {"74o",25}, {"64o",35}, {"54o",100}, {"44",86}, {"43s",75}, {"42s",80},
        {"A3o",50}, {"Q3o",10}, {"T3o",20}, {"93o",18}, {"83o",12}, {"53o",44}, {"43o",16}, {"33",85}, {"32s",100},
        {"A2o",62}, {"K2o",12}, {"T2o",20}, {"72o",14}, {"62o",11}, {"52o",17}, {"22",100},
    }},
};
// 0 = historische Groesse benutzen; sonst fester Wert in BB bzw. Multiplikator.
struct SizeSettings { double openBB, threeBet, fourBet; };
const std::map<std::string,SizeSettings> sizesByPosition = {
    {"UTG",{0,0,0}}, {"MP",{0,0,0}}, {"CO",{0,0,0}},
    {"BTN",{0,0,0}}, {"SB",{0,0,0}}, {"BB",{0,0,0}}
};
// Optionale eigene Antworten gegen Raises. false = historische Policy verwenden.
// Open-Feld bleibt leer, da die Prozentmatrix oben Vorrang hat.
// Felder: Open, Call vs Open, 3-Bet, Call 3-Bet IP, OOP, 4-Bet, Call 4-Bet, Sizes.
const bool useCustomResponses=false;
const ranges::Table customResponses{{
    {}, // UTG
    {}, // MP
    {}, // CO
    {}, // BTN
    {}, // SB
    {}  // BB
}};
// Faktoren fuer die historischen Pot-Fraktionen auf Flop, Turn, River.
const std::array<double,3> postflopScale{1.0,1.0,1.0};
struct Mix { std::array<double,3> p{0.65,0.30,0.05}; bool found=false; };
Mix mixFor(const std::vector<std::string>& keys) {
    Mix m;
    // Hierarchical shrinkage: sparse exact cells borrow from broader cells.
    for(auto it=keys.rbegin();it!=keys.rend();++it) {
        auto x=policy::data.find(*it);
        if(x==policy::data.end()) continue;
        const auto& c=x->second; double n=c.fold+c.passive+c.raise;
        const double prior=m.found?8.0:0.0;
        m.p={(c.fold+prior*m.p[0])/(n+prior),
             (c.passive+prior*m.p[1])/(n+prior),
             (c.raise+prior*m.p[2])/(n+prior)};
        m.found=true;
    }
    return m;
}
}
Decision pAction(const BotContext& ctx, std::mt19937& rng) {
    using namespace strategy;
    const auto& a=ctx.action;
    const int call=std::min(a.toCall,ctx.player.chips);
    // Price proxy matches the historical logs; cap for inaccessible side pots.
    int cap=ctx.player.totalBet+call, reachable=cap;
    for(const auto& opp:ctx.opponents) reachable+=std::min(cap,opp.totalBet);
    double odds=call?double(call)/std::max(call,reachable):0.0;
    int pr=policy::price(odds), r=std::min(a.raiseCount,3), live=0;
    for(const auto& opp:ctx.opponents) if(!opp.folded) ++live;
    std::string pos=policy::position(ctx), h=handCode(ctx.player.cards);
    if(ctx.street==0 && r>0 && useCustomResponses)
        return ranges::decide(ctx,rng,ranges::at(customResponses,ctx));
    auto keys=ctx.street==0?policy::preKeys(pos,h,r,pr):
        policy::postKeys(ctx.street,policy::strength(ctx),r,pr,live>1,inPosition(ctx));
    auto m=mixFor(keys);
    if(ctx.street==0 && r==0) {
        const auto& range=openRanges.at(pos);
        auto it=range.find(h);
        int pct=it==range.end()?0:it->second;
        // BB hat keine echte RFI-Situation; diese Zeile dient als Isolation gegen Limper.
        bool open=a.canRaise && std::uniform_int_distribution<int>(1,100)(rng)<=pct;
        if(!open) return checkOrFold(ctx);
    } else {
        if(!call) { m.p[1]+=m.p[0]; m.p[0]=0; }
        if(!a.canRaise) { m.p[1]+=m.p[2]; m.p[2]=0; }
        int selected=std::discrete_distribution<int>(m.p.begin(),m.p.end())(rng);
        if(selected==0) return checkOrFold(ctx);
        if(selected==1) return checkOrCall(ctx);
    }
    // Sample a historical size quantile: BB for opens, multiplier for re-raises,
    // pot fraction after call postflop.
    double fraction=ctx.street==0 ? (r==0?2.5:3.0) : 0.6;
    for(const auto& k:keys) {
        auto x=policy::data.find(k);
        if(x!=policy::data.end() && x->second.raise>=3) {
            const auto& c=x->second;
            std::array<double,3> sizes{c.q25,c.q50,c.q75};
            fraction=sizes[std::uniform_int_distribution<int>(0,2)(rng)]; break;
        }
    }
    if(ctx.street==0) {
        auto cfg=sizesByPosition.at(pos);
        double overrideSize=r==0?cfg.openBB:r==1?cfg.threeBet:cfg.fourBet;
        if(overrideSize>0) fraction=overrideSize;
        int unit=r==0 ? ctx.bigBlind : a.highestBet;
        return raiseTo(ctx,int(std::lround(unit*fraction)));
    }
    return raisePot(ctx,std::max(0.01,fraction*postflopScale.at(ctx.street-1)));
}
