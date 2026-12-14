#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <numeric>
#include <stdexcept>
#include "HandEvaluation.h"
#include "Player.h"
#include "BettingRound.h"
#include "Pot.h"
#include "Bots/Bot.h"
#include <array>
#include <iomanip>
#include <sstream>
#include <limits>

// Kartenformat: h(hearts), d(diamonds), s(spades), c(clubs), Rang 2 bis 14.
std::vector<std::string> createDeck() {
    std::vector<std::string> deck;
    for (char suit : std::string("hdsc"))
        for (int rank = 2; rank <= 14; ++rank)
            deck.push_back(std::string(1, suit) + std::to_string(rank));
    return deck;
}
void shuffleDeck(std::vector<std::string>& deck, std::mt19937& rng) {
    std::shuffle(deck.begin(), deck.end(), rng);
}
std::vector<std::string> dealTableCards(const std::vector<std::string>& deck) {
    return {deck.begin(), deck.begin() + 5};
}
std::vector<std::vector<std::string>> dealPlayerCards(const std::vector<std::string>& deck, int n) {
    std::vector<std::vector<std::string>> cards;
    for (int k = 0; k < n; ++k) cards.push_back({deck[5 + 2*k], deck[6 + 2*k]});
    return cards;
}
std::string displayCard(const std::string& card) {
    int rank = std::stoi(card.substr(1));
    return rank >= 10 ? std::string(1, card[0]) + std::string("TJQKA")[rank-10] : card;
}
const char* handName(HandCombination combination) {
    static const char* names[] = {"", "High Card", "One Pair", "Two Pair", "Three of a Kind",
        "Straight", "Flush", "Full House", "Four of a Kind", "Straight Flush", "Royal Flush"};
    return names[combination];
}
std::vector<Player> makePlayers(const std::vector<int>& stacks) {
    std::vector<Player> players(stacks.size());
    for (std::size_t i = 0; i < stacks.size(); ++i) {
        if (stacks[i] <= 0) throw std::invalid_argument("Starting stacks must be positive");
        players[i].id = static_cast<int>(i) + 1;
        players[i].chips = stacks[i];
    }
    return players;
}

std::vector<int> simulateHand(std::vector<Player>& players, int dealer, int smallBlind, int bigBlind,
                  const std::vector<std::string>& table, const ActionProvider& chooseAction,
                  std::mt19937* botRng = nullptr, std::ostream* output = &std::cout, int displaySeats = 0) {
    struct NullBuffer : std::streambuf { int overflow(int c) override { return traits_type::not_eof(c); } };
    NullBuffer nullBuffer; std::ostream nullStream(&nullBuffer);
    std::ostream& out = output ? *output : nullStream;
    const int n = static_cast<int>(players.size());
    int startChips = 0, pot = 0;
    std::vector<int> startingStacks;
    for (const auto& p : players) {
        startingStacks.push_back(p.chips);
        startChips += p.chips;
    }
    // Start zeigt die tatsaechlich gezahlten Blinds. Heads-up: Dealer ist SB.
    int sb = n == 2 ? dealer : (dealer + 1) % n;
    int bb = (sb + 1) % n;
    putChips(players[sb], std::min(smallBlind, players[sb].chips), pot);
    putChips(players[bb], std::min(bigBlind, players[bb].chips), pot);
    struct StreetEntry {
        int net = 0;
        int gross = 0;
        std::string actions;
        void add(const std::string& action) {
            if (!actions.empty()) actions += '/';
            actions += action;
        }
        std::string text() const {
            return std::to_string(net) + (actions.empty() ? "" : " " + actions);
        }
    };
    std::vector<std::array<StreetEntry, 5>> ledger(n);
    for (int k = 0; k < n; ++k) {
        ledger[k][0].net = players[k].totalBet;
        if (k == sb) ledger[k][0].add("SB");
        if (k == bb) ledger[k][0].add("BB");
    }
    std::vector<int> potHistory{pot};
    std::array<std::string, 4> revealed{};
    for (int street = 0; street < 4; ++street) {
        std::vector<int> beforeBet;
        for (const auto& p : players) beforeBet.push_back(p.totalBet);
        if (activePlayers(players) > 1) {
            if (street > 0) {
                resetStreet(players);
                int first = street == 1 ? 0 : street + 1;
                int end = street + 2;
                for (int i = first; i < end; ++i) {
                    if (!revealed[street].empty()) revealed[street] += ' ';
                    revealed[street] += displayCard(table[i]);
                }
            }
            std::vector<std::string> visibleBoard;
            if (street > 0) visibleBoard.assign(table.begin(), table.begin() + street + 2);
            ActionProvider provider = [&](const ActionContext& a, const std::vector<Player>& p) {
                Decision d;
                if (!botRng) {
                    d = chooseAction(a, p); // feste Demo
                } else {
                    std::vector<PublicPlayer> opponents;
                    for (int i = 0; i < n; ++i) {
                        if (i == a.playerIndex) continue;
                        const auto& other = p[i];
                        opponents.push_back({other.id, other.chips, other.currentBet,
                            other.totalBet, other.folded, other.allIn});
                    }
                    BotContext ctx{p[a.playerIndex], a, visibleBoard, opponents, pot,
                                   street, dealer, bigBlind, n};
                    d = decideAction(ctx, *botRng);
                }
                // Der Provider liefert die legalisierte Entscheidung. Die Engine
                // prueft und verbucht sie. Der Nettoeinsatz wird unten aus totalBet
                // gelesen; gross dient nur zur Kennzeichnung der Rueckerstattung.
                auto& e = ledger[a.playerIndex][street+1];
                const auto& me = p[a.playerIndex];
                int paid = 0;
                switch (d.action) {
                    case FOLD: e.add("F"); break;
                    case CHECK: e.add("Ch"); break;
                    case CALL:
                        paid = std::min(a.toCall, me.chips);
                        e.add(a.toCall ? "C" : "Ch"); break;
                    case RAISE:
                        paid = d.raiseTo - me.currentBet;
                        e.add("R"); break;
                    case ALL_IN:
                        paid = me.chips;
                        e.add(paid <= a.toCall ? "C" : "R"); break;
                }
                if (paid > 0 && paid == me.chips) e.actions += "(AI)";
                e.gross += paid;
                return d;
            };
            bettingRound(players, pot, street == 0 ? (bb+1)%n : (dealer+1)%n,
                         street == 0 ? bigBlind : 0, n, bigBlind, provider, nullptr);
        }
        int streetNet = 0;
        int balance = pot;
        for (int k = 0; k < n; ++k) {
            auto& e = ledger[k][street+1];
            e.net = players[k].totalBet - beforeBet[k];
            int refund = e.gross - e.net;
            if (refund < 0) throw std::logic_error("Action ledger mismatch");
            if (refund > 0) e.add("U" + std::to_string(refund));
            streetNet += e.net;
            balance += players[k].chips;
        }
        if (potHistory.back() + streetNet != pot || balance != startChips)
            throw std::logic_error("Street ledger balance failed");
        potHistory.push_back(pot);
    }
    std::vector<HandResult> results(n, {HIGH_CARD, {}});
    if (activePlayers(players) > 1) {
        for (int k = 0; k < n; ++k) {
            if (players[k].folded) continue;
            auto sevenCards = players[k].cards;
            sevenCards.insert(sevenCards.end(), table.begin(), table.end());
            results[k] = evaluateResult(sevenCards);

        }
    }
    std::vector<int> beforePayout;
    for (const auto& p : players) beforePayout.push_back(p.chips);
    distributePots(players, pot, results, dealer, nullptr);
    std::vector<int> winners;
    auto cell = [&](const auto& value, int width) { out << std::left << std::setw(width) << value; };
    constexpr int seatWidth=13, cardWidth=11;
    std::array<int, 6> widths{11,11,11,11,11,11};
    for (const auto& row : ledger)
        for (int j=0; j<5; ++j)
            widths[j] = std::max(widths[j], int(row[j].text().size())+2);
    for (int j=1; j<=3; ++j)
        widths[j+1] = std::max(widths[j+1], int(revealed[j].size())+2);
    // Board cards appear directly above the street on which they are revealed.
    cell("",seatWidth); cell("",cardWidth); cell("",widths[0]); cell("",widths[1]);
    for (int i=1;i<=3;++i) cell(revealed[i].empty()?"-":revealed[i],widths[i+1]);
    out << '\n';
    cell("Player",seatWidth); cell("Hand",cardWidth);
    const std::array<const char*,6> labels{"Start","Preflop","Flop","Turn","River","Total"};
    for (int j=0; j<6; ++j) cell(labels[j],widths[j]);
    out << '\n';
    int endChips = 0, paidOut = 0;
    for (int k = 0; k < n; ++k) {
        endChips += players[k].chips;
        paidOut += players[k].chips - beforePayout[k];
        if (players[k].chips > beforePayout[k]) winners.push_back(k);
    }
    if (!displaySeats) displaySeats = n;
    for (int id = 1; id <= displaySeats; ++id) {
        auto it=std::find_if(players.begin(),players.end(),[&](const Player& p){return p.id==id;});
        const int stack = it == players.end() ? 0 : startingStacks[it - players.begin()];
        cell("P" + std::to_string(id) + " (" + std::to_string(stack) + ")", seatWidth);
        if (it==players.end()) {
            cell("-",cardWidth);
            for(int j=0;j<6;++j) cell(0,widths[j]);
        } else {
            int k=int(it-players.begin());
            cell(displayCard(it->cards[0])+" "+displayCard(it->cards[1]),cardWidth);
            for (int j=0; j<5; ++j) cell(ledger[k][j].text(),widths[j]);
            cell(it->chips - beforePayout[k],widths[5]);
        }
        out << '\n';
    }
    cell("Pot",seatWidth); cell("",cardWidth);
    for (int j=0; j<5; ++j) cell(potHistory[j],widths[j]);
    cell(pot,widths[5]); out << '\n';
    if (startChips != endChips || pot != 0 || paidOut != potHistory.back()) throw std::logic_error("Chip conservation failed");
    out << "Winner: ";
    for (std::size_t j=0;j<winners.size();++j) {
        int k=winners[j];
        if(j) out << ", ";
        out << 'P' << players[k].id << " (+" << players[k].chips-beforePayout[k] << "c)";
    }
    out << '\n';
    std::vector<int> winnerIds;
    for (int k : winners) winnerIds.push_back(players[k].id);
    return winnerIds;
}

// Reproduzierbares Szenario: P1 gewinnt Main Pot, P2/P3 teilen Side Pot.
void demo() {
    auto players = makePlayers({100, 301, 301, 301});
    players[0].cards = {"h14", "d14"};
    players[1].cards = {"h13", "d12"};
    players[2].cards = {"s13", "s12"};
    players[3].cards = {"h10", "d10"};
    std::vector<std::string> table = {"c14", "s11", "d9", "c4", "h2"};
    // Dealer P4: P1 SB, P2 BB, P3 agiert zuerst. P4 callt, foldet am Flop.
    int step = 0;
    ActionProvider script = [&](const ActionContext& ctx, const std::vector<Player>&) -> Decision {
        ++step;
        if (step <= 4) return {CALL};
        if (ctx.playerIndex == 1) return {ALL_IN};
        if (ctx.playerIndex == 2) return {CALL};
        if (ctx.playerIndex == 3) return {FOLD};
        throw std::logic_error("Unexpected demo action");
    };
    simulateHand(players, 3, 50, 100, table, script);
    if (players[0].chips != 400 || players[1].chips != 201 || players[2].chips != 201 || players[3].chips != 201)
        throw std::logic_error("Demo payout mismatch");
}

int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string(argv[1]) == "--demo") { demo(); return 0; }
        if (argc > 1 && std::string(argv[1]) == "--help") {
            std::cout << "Usage: poker [maxHands=0] [seed] [--quiet]\n0 = until one player remains; positive = safety limit\n";
            return 0;
        }
        long long maxHands = argc > 1 ? std::stoll(argv[1]) : 0;
        unsigned seed = argc > 2 ? static_cast<unsigned>(std::stoul(argv[2])) : std::random_device{}();
        bool verbose = !(argc > 3 && std::string(argv[3]) == "--quiet");
        if (maxHands < 0) throw std::invalid_argument("maxHands must be >= 0");
        std::mt19937 deckRng(seed), botRng(seed ^ 0x9e3779b9U);
        constexpr int BUY_IN=170, SMALL_BLIND=1, BIG_BLIND=2;
        const std::array<BotType,6> lineup = {BotType::P1,BotType::P2,BotType::P3,BotType::P4,BotType::P5,BotType::P6};
        std::array<int,6> stacks; stacks.fill(BUY_IN);
        std::array<long long,6> played{}, won{};
        int dealerSeat=0;
        long long hands=0;
        auto alive=[&](){return std::count_if(stacks.begin(),stacks.end(),[](int c){return c>0;});};
        std::cout << "NL2 | 6 seats | buy-in 170c | blinds 1c/2c | no rake/rebuy\nSeed: " << seed << '\n';
        for (int i=0;i<6;++i) std::cout << 'P' << i+1 << ' ' << botName(lineup[i]) << '\n';
        while (alive()>1 && (!maxHands || hands<maxHands)) {
            ++hands;
            std::vector<Player> players;
            int dealer=-1;
            for (int seat=0;seat<6;++seat) if (stacks[seat]>0) {
                Player p; p.id=seat+1; p.chips=stacks[seat]; p.botType=lineup[seat];
                if (seat==dealerSeat) dealer=int(players.size());
                players.push_back(p); ++played[seat];
            }
            if (dealer<0) throw std::logic_error("Dealer must be live");
            auto deck=createDeck(); shuffleDeck(deck,deckRng);
            auto cards=dealPlayerCards(deck,int(players.size()));
            for (std::size_t k=0;k<players.size();++k) players[k].cards=cards[k];
            if (verbose) std::cout << "\n=== Hand " << hands << " | Button P" << dealerSeat+1 << " ===\n";
            auto winners = simulateHand(players,dealer,SMALL_BLIND,BIG_BLIND,dealTableCards(deck),{},&botRng,verbose?&std::cout:nullptr,6);
            for(int id:winners) ++won[id-1];
            for (const auto& p:players) {
                int seat=p.id-1; stacks[seat]=p.chips;
            }
            if (std::accumulate(stacks.begin(),stacks.end(),0)!=6*BUY_IN) throw std::logic_error("Session balance failed");
            // Physischer Button wandert zum naechsten besetzten Sitz.
            do { dealerSeat=(dealerSeat+1)%6; } while(!stacks[dealerSeat]);
        }
        std::cout << "\n=== Session after " << hands << " hands ===\nPlayer   Winrate\n";
        for(int i=0;i<6;++i) {
            std::cout << 'P' << i+1 << "       " << std::fixed << std::setprecision(2)
                << (played[i] ? 100.0*won[i]/played[i] : 0.0) << "%\n";
        }
        if (alive()==1) {
            for(int i=0;i<6;++i) if(stacks[i]) std::cout << "Session winner: P" << i+1 << '\n';
        } else std::cout << "Hand limit reached; no session winner yet.\n";
    } catch (const std::exception& e) { std::cerr << "Error: " << e.what() << '\n'; return 1; }
}
