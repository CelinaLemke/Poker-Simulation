#pragma once
#include "PolicyFeatures.h"
#include <array>
#include <cmath>
#include <sstream>
#include <string>

namespace ranges {
// Beispiele: TT+ = TT,JJ,QQ,KK,AA; ATo+ = ATo,AJo,AQo,AKo.
inline bool contains(const std::string& range, const std::string& hand) {
    std::istringstream input(range); std::string token;
    const std::string ranks="23456789TJQKA";
    while(input>>token) {
        if(token==hand) return true;
        if(token.back()!='+') continue;
        token.pop_back();
        if(token.size()!=hand.size()) continue;
        if(token.size()==2 && hand[0]==hand[1] && token[0]==token[1] && ranks.find(hand[0])>=ranks.find(token[0])) return true;
        if(token.size()==3 && hand[0]==token[0] && hand[2]==token[2] && ranks.find(hand[1])>=ranks.find(token[1])) return true;
    }
    return false;
}
struct PositionRange {
    std::string open, callOpen, threeBet, call3BetIP, call3BetOOP, fourBet, call4Bet;
    double openBB=2.5, threeBetMultiplier=3.0, fourBetMultiplier=2.3;
    double threeBetChance=1.0; // wenn Hand auch in Call-Range: Raise mit dieser Wahrscheinlichkeit
};
using Table=std::array<PositionRange,6>; // UTG, MP, CO, BTN, SB, BB
inline const PositionRange& at(const Table& table,const BotContext& ctx) {
    const auto p=policy::position(ctx);
    return table.at(p=="UTG"?0:p=="MP"?1:p=="CO"?2:p=="BTN"?3:p=="SB"?4:5);
}
inline Decision decide(const BotContext& ctx,std::mt19937& rng,const PositionRange& cfg) {
    using namespace strategy;
    const auto& a=ctx.action;
    auto h=handCode(ctx.player.cards);
    bool ip=inPosition(ctx);
    auto has=[&](const std::string& r){return contains(r,h);};
    if(a.raiseCount==0) {
        if(has(cfg.open) && a.canRaise) return raiseTo(ctx,int(std::lround(cfg.openBB*ctx.bigBlind)));
        return checkOrFold(ctx);
    }
    if(a.raiseCount==1) {
        bool call=has(cfg.callOpen), raise=has(cfg.threeBet);
        if(raise && a.canRaise && (!call || std::bernoulli_distribution(cfg.threeBetChance)(rng)))
            return raiseTo(ctx,int(std::lround(cfg.threeBetMultiplier*a.highestBet)));
        return call||raise?checkOrCall(ctx):checkOrFold(ctx);
    }
    if(a.raiseCount==2) {
        if(has(cfg.fourBet) && a.canRaise) return raiseTo(ctx,int(std::lround(cfg.fourBetMultiplier*a.highestBet)));
        return has(cfg.fourBet)||has(ip?cfg.call3BetIP:cfg.call3BetOOP)?checkOrCall(ctx):checkOrFold(ctx);
    }
    return has(cfg.call4Bet)?checkOrCall(ctx):checkOrFold(ctx);
}
}
