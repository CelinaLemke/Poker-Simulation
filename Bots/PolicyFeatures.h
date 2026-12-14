#pragma once
#include "StrategyUtils.h"
#include <algorithm>
#include <string>
#include <vector>

namespace policy {
inline std::string position(const BotContext& c) {
    int n=c.seatCount, d=(c.action.playerIndex-c.dealer+n)%n;
    if (n==2) return d==0 ? "BTN" : "BB"; // HU proxy, not learned from 6-max
    if (!d) return "BTN";
    if (d==1) return "SB";
    if (d==2) return "BB";
    return n-d==1 ? "CO" : n-d==2 ? "MP" : "UTG";
}
inline int price(double p) { return p<=0?0:p<=0.20?1:p<=0.34?2:p<=0.50?3:4; }
inline int handRank(char c) { return int(std::string("23456789TJQKA").find(c))+2; }
inline std::string group(const std::string& h) {
    int a=handRank(h[0]),b=handRank(h[1]);
    if(a==b) return a>=13?"premium":a>=10?"pairhi":a>=6?"pairmid":"pairlo";
    if(a==14) return std::string(b>=10?"acehi":"acelo")+h[2];
    if(a>=11 && b>=10) return std::string("broadway")+h[2];
    if(h[2]=='s' && a-b<=2) return a>=10?"connhi":"connlo";
    return h[2]=='s'?"suited":"off";
}
inline std::string strength(const BotContext& c) {
    const auto m=strategy::classify(c);
    if(m.strong) return "strong";
    if(m.topPairOrBetter) return "top";
    if(m.hit && m.draw) return "pairdraw";
    if(m.hit) return "pair";
    if(m.draw) return "draw";
    return "air";
}
// Keys from most specific to fallback, retaining action context.
inline std::vector<std::string> preKeys(const std::string& p,const std::string& h,int r,int pr) {
    auto suffix="|"+std::to_string(r)+"|"+std::to_string(pr);
    auto coarse="|"+std::to_string(r)+"|"+std::to_string(pr!=0);
    return {"pre1|"+p+"|"+h+suffix,"pre2|"+p+"|"+h+coarse,
            "pre3|"+h+suffix,"pre4|"+h+coarse,"pre5|"+p+"|"+group(h)+suffix,
            "pre6|"+group(h)+suffix,"pre7|"+group(h)+coarse};
}
inline std::vector<std::string> postKeys(int street,const std::string& s,int r,int pr,int multi,int ip) {
    auto st=std::to_string(street), rr=std::to_string(std::min(r,2));
    auto p=std::to_string(pr), m=std::to_string(multi), i=std::to_string(ip);
    auto base=st+"|"+s+"|"+rr+"|"+p;
    return {"post1|"+base+"|"+m+"|"+i,"post2|"+base+"|"+m,"post3|"+base,
            "post4|"+st+"|"+s+"|"+p,"post5|"+s+"|"+p,"post6|"+s+"|"+std::to_string(pr!=0)};
}
}
