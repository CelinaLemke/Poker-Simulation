#include "StrategyUtils.h"
#include "../HandEvaluation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace strategy {
int rank(const std::string& card) { return std::stoi(card.substr(1)); }
std::string handCode(const std::vector<std::string>& cards) {
    if (cards.size() != 2) throw std::invalid_argument("Need two hole cards");
    int a = rank(cards[0]), b = rank(cards[1]);
    const std::string ranks = "23456789TJQKA";
    std::string code{ranks[std::max(a,b)-2], ranks[std::min(a,b)-2]};
    if (a != b) code += cards[0][0] == cards[1][0] ? 's' : 'o';
    return code;
}
bool inPosition(const BotContext& ctx) {
    // Postflop-Aktionsreihenfolge: links vom Button bis Button.
    // Heads-up gilt ebenfalls: BB zuerst, Button/SB zuletzt.
    auto order = [&](int seat) { return (seat - ctx.dealer - 1 + ctx.seatCount) % ctx.seatCount; };
    int own = order(ctx.action.playerIndex), j = 0;
    for (int i = 0; i < ctx.seatCount; ++i) {
        if (i == ctx.action.playerIndex) continue;
        const auto& p = ctx.opponents.at(j++);
        if (!p.folded && !p.allIn && order(i) > own) return false;
    }
    return true;
}
Decision checkOrFold(const BotContext& ctx) { return {ctx.action.toCall ? FOLD : CHECK}; }
Decision checkOrCall(const BotContext& ctx) { return {ctx.action.toCall ? CALL : CHECK}; }
Decision raiseTo(const BotContext& ctx, int target) {
    const auto& a = ctx.action;
    if (!a.canRaise) return checkOrCall(ctx);
    int legal = std::min(a.maxRaiseTo, std::max(a.minRaiseTo, target));
    return legal == a.maxRaiseTo ? Decision{ALL_IN} : Decision{RAISE, legal};
}
Decision raisePot(const BotContext& ctx, double fraction) {
    int call = std::min(ctx.action.toCall, ctx.player.chips);
    // Raise um einen Anteil des Pots NACH Call, auf Gesamteinsatz dieser Street.
    int target = ctx.player.currentBet + call + std::max(1, int(std::lround((ctx.pot + call)*fraction)));
    return raiseTo(ctx,target);
}
MadeHand classify(const BotContext& ctx) {
    auto cards = ctx.board;
    cards.insert(cards.end(),ctx.player.cards.begin(),ctx.player.cards.end());
    auto result = evaluateResult(cards);
    int a = rank(ctx.player.cards[0]), b = rank(ctx.player.cards[1]);
    int high = 0;
    bool matched = false;
    for (const auto& c : ctx.board) {
        int r = rank(c); high = std::max(high,r); matched |= (r == a || r == b);
    }
    bool contributes = false;
    // Jede 5-Karten-Kombination OHNE eigene Karten bzw. mit nur einer eigenen
    // Karte ist fuer die Kategorie relevant, nicht ein Kicker auf einem Board-Paar.
    if (result.combination >= TWO_PAIR) {
        if (result.combination == TWO_PAIR) contributes = a == b || matched;
        else if (result.combination == THREE_OF_A_KIND) contributes = a == result.ranks[0] || b == result.ranks[0];
        else if (result.combination == FOUR_OF_A_KIND) contributes = a == result.ranks[0] || b == result.ranks[0];
        else if (result.combination == FULL_HOUSE) contributes = a == result.ranks[0] || b == result.ranks[0] || a == result.ranks[1] || b == result.ranks[1];
        else {
            // Straight/Flush: muss tatsaechlich besser als das fertige Board sein.
            contributes = ctx.board.size() < 5 || compareHands(result,evaluateResult(ctx.board)) > 0;
        }
        if (ctx.board.size() == 5 && compareHands(result,evaluateResult(ctx.board)) <= 0) contributes = false;
    }
    bool draw = false;
    if (ctx.board.size() < 5 && result.combination < STRAIGHT) {
        for (char suit : std::string("hdsc")) {
            int total = 0, own = 0;
            for (const auto& c : cards) total += c[0] == suit;
            for (const auto& c : ctx.player.cards) own += c[0] == suit;
            if (total == 4 && own > 0) draw = true;
        }
        std::array<bool,15> present{}, boardRanks{};
        for (const auto& c : cards) present[rank(c)] = true;
        for (const auto& c : ctx.board) boardRanks[rank(c)] = true;
        present[1] = present[14]; boardRanks[1] = boardRanks[14];
        for (int start = 1; start <= 10; ++start) {
            int all = 0, board = 0;
            for (int r = start; r < start+5; ++r) { all += present[r]; board += boardRanks[r]; }
            if (all == 4 && board < 4) draw = true;
        }
    }
    bool top = (a == b && a > high) || a == high || b == high;
    // Ein Pocket Pair auf gepaartem Board ist nicht automatisch starke Two Pair.
    bool strong = contributes && result.combination >= TWO_PAIR;
    if (result.combination == TWO_PAIR) {
        int r1 = result.ranks[0], r2 = result.ranks[1];
        strong = a != b && ((a == r1 && b == r2) || (a == r2 && b == r1));
    }
    return {a == b || matched || contributes, top || strong, strong, draw};
}

OutsResult estimateOuts(const BotContext& ctx) {
    const int call=std::min(ctx.action.toCall,ctx.player.chips);
    const int cap=ctx.player.totalBet+call;
    int reachable=cap;
    for(const auto& opp:ctx.opponents) reachable+=std::min(cap,opp.totalBet);
    const double odds=call ? double(call)/std::max(call,reachable) : 0.0;
    if(ctx.board.size()>=5 || ctx.board.size()<3) return {0,call,reachable,0.0,odds};
    auto known=ctx.board;
    known.insert(known.end(),ctx.player.cards.begin(),ctx.player.cards.end());
    auto now=evaluateResult(known);
    int a=rank(ctx.player.cards[0]), b=rank(ctx.player.cards[1]);
    std::array<int,15> counts{}, boardCounts{};
    for(const auto& c:known) ++counts[rank(c)];
    for(const auto& c:ctx.board) ++boardCounts[rank(c)];
    counts[1]=counts[14]; boardCounts[1]=boardCounts[14];
    std::array<bool,15> straightOut{};
    if(now.combination<STRAIGHT) for(int start=1;start<=10;++start) {
        int missing=0, n=0, own=0;
        for(int r=start;r<start+5;++r) {
            if(!counts[r]) { missing=r; ++n; }
            else if(!boardCounts[r]) ++own;
        }
        if(n==1 && own>0) straightOut[missing==1?14:missing]=true;
    }
    int outs=0;
    for(char suit:std::string("hdsc")) {
        int suited=0, own=0;
        for(const auto& c:known) suited+=c[0]==suit;
        for(const auto& c:ctx.player.cards) own+=c[0]==suit;
        bool flushOut=now.combination<FLUSH && suited==4 && own>0;
        for(int r=2;r<=14;++r) {
            std::string c=std::string(1,suit)+std::to_string(r);
            if(std::find(known.begin(),known.end(),c)!=known.end()) continue;
            bool pairOut=false;
            if(now.combination<=ONE_PAIR && (r==a || r==b)) {
                // Set/trips or own two pair, no speculative overcard outs.
                pairOut=counts[r]==2 || (a!=b && counts[r]==1 && (boardCounts[a]>0||boardCounts[b]>0));
            }
            if(flushOut||straightOut[r]||pairOut) ++outs; // no double counting
        }
    }
    const int unseen=52-int(known.size());
    double chance=double(outs)/unseen;
    int able=0; for(const auto& p:ctx.opponents) if(!p.folded&&!p.allIn&&p.chips>0) ++able;
    if(ctx.board.size()==3 && (call>=ctx.player.chips || able==0))
        chance=1.0-double(unseen-outs)*(unseen-outs-1)/(double(unseen)*(unseen-1));
    return {outs,call,reachable,chance,odds};
}

// Conservative, editable price ceilings for made hands; NOT true equity.
double madeHandPriceLimit(const BotContext& ctx, const MadeHand& made) {
    if(!made.hit) return 0.0;
    auto cards=ctx.board;
    cards.insert(cards.end(),ctx.player.cards.begin(),ctx.player.cards.end());
    const auto hand=evaluateResult(cards);
    int live=0; for(const auto& p:ctx.opponents) if(!p.folded) ++live;
    double limit=0.0;
    if(made.strong) switch(hand.combination) {
        case ROYAL_FLUSH: case STRAIGHT_FLUSH: case FOUR_OF_A_KIND: limit=1.0; break;
        case FULL_HOUSE: limit=0.55; break;
        case FLUSH: limit=0.40; break;
        case STRAIGHT: limit=0.33; break;
        case THREE_OF_A_KIND: limit=0.36; break;
        default: limit=0.26;
    } else if(made.topPairOrBetter) limit=0.20;
    return std::max(0.0,limit-0.035*std::max(0,live-1));
}

EquityResult estimateEquity(const BotContext& ctx, std::mt19937& rng, int samples) {
    if (samples < 1) throw std::invalid_argument("Need equity samples");
    int call = std::min(ctx.action.toCall,ctx.player.chips);
    int cap = ctx.player.totalBet + call;
    // Bei Check ohne bisherigen Einsatz ist der Pot in normalen Hold'em-Haenden
    // leer; fuer Value-Entscheidungen trotzdem Showdown-Equity simulieren.
    std::vector<int> levels{cap};
    std::vector<const PublicPlayer*> live;
    for (const auto& p : ctx.opponents) {
        if (p.totalBet > 0 && p.totalBet < cap) levels.push_back(p.totalBet);
        if (!p.folded) live.push_back(&p);
    }
    std::sort(levels.begin(),levels.end());
    levels.erase(std::unique(levels.begin(),levels.end()),levels.end());
    struct Layer { int amount; std::vector<int> rivals; };
    std::vector<Layer> layers;
    int prev = 0, reachable = 0;
    for (int level : levels) {
        if (level <= prev) continue;
        int n = 1;
        Layer layer{0,{}};
        for (const auto& p : ctx.opponents) if (p.totalBet >= level) ++n;
        for (int i = 0; i < int(live.size()); ++i) {
            // Nicht-all-in-Spieler mit offenem Call koennen spaeter in diese
            // Schicht einzahlen. Keine kuenftigen Einzahlungen zum Pot addieren.
            if (live[i]->totalBet >= level || (!live[i]->allIn && live[i]->totalBet + live[i]->chips >= level))
                layer.rivals.push_back(i);
        }
        layer.amount = (level-prev)*n;
        reachable += layer.amount;
        layers.push_back(std::move(layer)); prev = level;
    }
    std::vector<std::string> deck;
    for (char suit : std::string("hdsc")) for (int r=2;r<=14;++r) {
        auto c=std::string(1,suit)+std::to_string(r);
        if (std::find(ctx.board.begin(),ctx.board.end(),c)==ctx.board.end() &&
            std::find(ctx.player.cards.begin(),ctx.player.cards.end(),c)==ctx.player.cards.end()) deck.push_back(c);
    }
    double payout = 0, allShare = 0;
    auto share = [](const HandResult& hero,const std::vector<HandResult>& opp,const std::vector<int>& ids) {
        int ties = 1;
        for (int i : ids) { int cmp = compareHands(hero,opp[i]); if (cmp < 0) return 0.0; if (cmp == 0) ++ties; }
        return 1.0/ties;
    };
    std::vector<int> all;
    for (int i=0;i<int(live.size());++i) all.push_back(i);
    for (int sample=0;sample<samples;++sample) {
        // Teil-Fisher-Yates: nur benoetigte unbekannte Karten ziehen.
        int needed = int(5-ctx.board.size()+2*live.size());
        for (int i=0;i<needed;++i) {
            int j=std::uniform_int_distribution<int>(i,int(deck.size())-1)(rng);
            std::swap(deck[i],deck[j]);
        }
        auto board=ctx.board; int cursor=0;
        while(board.size()<5) board.push_back(deck[cursor++]);
        auto heroCards=board; heroCards.insert(heroCards.end(),ctx.player.cards.begin(),ctx.player.cards.end());
        auto hero=evaluateResult(heroCards);
        std::vector<HandResult> opp;
        for (std::size_t i=0;i<live.size();++i) {
            auto cards=board; cards.push_back(deck[cursor++]); cards.push_back(deck[cursor++]);
            opp.push_back(evaluateResult(cards));
        }
        allShare += share(hero,opp,all);
        for (const auto& layer: layers) payout += layer.amount*share(hero,opp,layer.rivals);
    }
    payout /= samples;
    return {reachable ? payout/reachable : allShare/samples,
            allShare/samples, reachable ? double(call)/reachable : 0.0, payout,call,reachable};
}
}
