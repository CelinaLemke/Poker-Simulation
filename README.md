# Poker Engine – NL2 Strategy Simulation

A C++17 poker simulation framework designed to evaluate different decision-making strategies in a six-player No-Limit Texas Hold'em environment.

The project incorporates empirical Pluribus strategy data extracted and analyzed as part of my bachelor's thesis.

## Player Architecture

| Agent | Strategy |
|---|---|
| P1 | Pluribus-inspired empirical strategy |
| P2 | NL2 population model – ABC poker |
| P3 | Tight Aggressive – Outs & Pot Odds |
| P4 | Loose Passive – Outs & Pot Odds |
| P5 | Loose Aggressive – Monte Carlo |
| P6 | Balanced Mixed – Monte Carlo |

## Simulation Environment

- 6-max No-Limit Texas Hold'em
- Starting stack: 85 BB (€1.70)
- Blinds: €0.01 / €0.02
- Fixed blinds, no rake and no rebuys
- Sessions continue until one player remains

## Engine Features

- Hand evaluation and comparison
- All-in, split pot and side pot handling
- Position-dependent preflop ranges
- Configurable betting sizes and strategies
- Monte Carlo equity estimation
- Outs and pot odds calculation
- Reproducible simulations using random seeds
- Batch simulations and winrate analysis

## Research Objective

To investigate the performance of a data-driven, Pluribus-inspired poker agent against simplified NL2 population strategies and randomized heuristic agents.


## Disclaimer

This project is an experimental research framework, not an implementation of the original Pluribus AI or a full GTO solver. The population models are simplified strategic approximations.

The project was developed with the assistance of AI and remains a work in progress. Its implementation, strategy models, and simulation methodology are subject to further refinement and validation.
