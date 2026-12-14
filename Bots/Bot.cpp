#include "Bot.h"
#include "P1.h"
#include "P2.h"
#include "P3.h"
#include "P4.h"
#include "P5.h"
#include "P6.h"
#include <stdexcept>

Decision decideAction(const BotContext& ctx, std::mt19937& rng) {
    switch (ctx.player.botType) {
        case BotType::P1: return pAction(ctx, rng);
        case BotType::P2: return populationAction(ctx, rng);
        case BotType::P3: return p3Action(ctx, rng);
        case BotType::P4: return p4Action(ctx, rng);
        case BotType::P5: return p5Action(ctx, rng);
        case BotType::P6: return p6Action(ctx, rng);
    }
    throw std::logic_error("Unknown bot type");
}

const char* botName(BotType type) {
    switch (type) {
        case BotType::P1: return "Pluribus";
        case BotType::P2: return "Simulation";
        case BotType::P3: return "Tight-aggressive";
        case BotType::P4: return "Loose-passive";
        case BotType::P5: return "Loose-aggressive";
        case BotType::P6: return "Balanced mixed";
    }
    throw std::logic_error("Unknown bot type");
}
