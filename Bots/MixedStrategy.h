#pragma once
#include "Bot.h"
#include <array>

struct MixedStyle {
    double loose, aggression, valueThreshold, betScale;
};
Decision mixedAction(const BotContext& ctx, std::mt19937& rng, const MixedStyle& style, const std::array<double,4>& sizes);

// P3/P4: classic outs and price, no Monte Carlo.
Decision mixedOutsAction(const BotContext& ctx, std::mt19937& rng, const MixedStyle& style, const std::array<double,4>& sizes);
