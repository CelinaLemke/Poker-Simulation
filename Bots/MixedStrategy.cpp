#include "MixedStrategy.h"
#include "StrategyUtils.h"
#include <algorithm>
#include <cmath>

Decision mixedAction(const BotContext& ctx, std::mt19937& rng, const MixedStyle& style, const std::array<double,4>& sizes) {
    using namespace strategy;
    const auto& a=ctx.action;
    // Deliberately imperfect stochastic equity heuristic, not solver GTO.
    auto roll=[&](){return std::uniform_real_distribution<double>(0,1)(rng);};
    int live=0; for(const auto& p:ctx.opponents) if(!p.folded) ++live;
    bool ip=inPosition(ctx);
    auto m=classify(ctx); auto eq=estimateEquity(ctx,rng,72);
    double threshold=std::max(style.valueThreshold,1.0/(live+1)+0.16);
    if(a.toCall && eq.equity+style.loose<eq.potOdds+0.025) return {FOLD};
    bool value=eq.showdownEquity>threshold && (m.hit||m.strong);
    bool bluff=(m.draw||!m.hit) && roll()<style.aggression*(ip?0.48:0.18);
    if(a.canRaise && ((value && roll()<std::min(0.95,0.55+style.aggression)) || (!a.toCall && bluff) || (a.toCall && m.draw && bluff && roll()<0.22))) {
        return raisePot(ctx,style.betScale*sizes[std::uniform_int_distribution<int>(0,3)(rng)]);
    }
    return checkOrCall(ctx);
}

Decision mixedOutsAction(const BotContext& ctx, std::mt19937& rng, const MixedStyle& style, const std::array<double,4>& sizes) {
    using namespace strategy;
    const auto m=classify(ctx);
    const auto odds=estimateOuts(ctx);
    double limit=madeHandPriceLimit(ctx,m);
    if(m.hit && limit>0) limit=std::clamp(limit+style.loose,0.0,1.0);
    if(ctx.action.toCall && odds.hitChance<odds.potOdds && limit<odds.potOdds) return {FOLD};
    bool value=m.strong||m.topPairOrBetter;
    auto roll=[&](){return std::uniform_real_distribution<double>(0,1)(rng);};
    if(ctx.action.canRaise && value && (!ctx.action.toCall || (m.strong && limit>=0.50 && odds.potOdds<=0.30))
       && roll()<std::min(0.95,0.40+style.aggression))
        return raisePot(ctx,style.betScale*sizes[std::uniform_int_distribution<int>(0,3)(rng)]);
    return checkOrCall(ctx);
}
