#include "chushogi/ai.hpp"
#include "chushogi/record.hpp"
#include "baseline.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
using namespace chushogi;
using enum Side;
using enum Kind;
using namespace std::chrono_literals;

std::vector<Game> openings() {
    std::vector<Game> games;
    for (auto first : {"", "4h 4g", "9h 9g", "1i 1h", "2i 2h", "3i 3h",
                       "5i 5h", "6i 6h", "7i 7h", "8i 8h", "6j 6h", "6j 5h"}) {
        games.emplace_back();
        if (*first && !games.back().play(parse_move(first).value())) throw std::logic_error(first);
    }
    return games;
}

std::vector<Game> endings(bool validation) {
    std::vector<Game> games;
    for (auto kind : {Gold, Silver, Leopard, Copper, GoBetween, Tiger}) {
        Board b;
        if (validation) {
            b.place({7,10},Piece{Black,King});
            b.place({6,3},Piece{White,King});
            b.place({4,8},Piece{Black,kind});
            b.place({9,5},Piece{White,kind});
            b.place({8,7},Piece{Black,Pawn});
            b.place({5,6},Piece{White,Pawn});
            games.emplace_back(b,White);
            continue;
        }
        b.place({4,9},Piece{Black,King});
        b.place({9,4},Piece{White,King});
        b.place({7,8},Piece{Black,kind});
        b.place({6,5},Piece{White,kind});
        b.place({3,6},Piece{Black,Pawn});
        b.place({10,7},Piece{White,Pawn});
        games.emplace_back(b);
    }
    return games;
}

// Separate positions for a final check after tuning. Change the paths
// to promotion, the spacing between kings, and the number of escorts.
std::vector<Game> extra_endings() {
    std::vector<Game> games;
    auto pair = [&](Kind kind, Square king, Square guard, Side turn, std::optional<Square> pawn = {}) {
        Board b;
        auto place = [&](Kind k, Square s) {
            b.place(s, Piece{Black,k});
            b.place({board_size + 1 - s.x, board_size + 1 - s.y}, Piece{White,k});
        };
        place(King, king);
        place(kind, guard);
        if (pawn) place(Pawn, *pawn);
        games.emplace_back(b, turn);
    };
    pair(Tokin, {4,8}, {9,8}, Black);
    pair(PromotedGoBetween, {7,8}, {10,7}, White);
    pair(Pawn, {3,7}, {8,8}, Black);
    pair(Copper, {6,9}, {5,7}, White, Square{9,6});
    pair(Tiger, {9,7}, {8,8}, Black, Square{3,6});
    pair(Silver, {5,9}, {8,6}, White, Square{4,7});
    return games;
}

// Balanced material with open lines, long-range attacks and promotion races.
std::vector<Game> mixed_positions() {
    std::vector<Game> games;
    for (auto attacker : {Lion, Queen, DragonKing, DragonHorse, HornedFalcon, SoaringEagle}) {
        Board b;
        auto pair = [&](Kind kind, Square s) {
            b.place(s, Piece{Black,kind});
            b.place({board_size+1-s.x,board_size+1-s.y}, Piece{White,kind});
        };
        pair(King, {5,11});
        pair(Gold, {6,10});
        pair(Elephant, {4,10});
        pair(attacker, {7,9});
        pair(Rook, {3,9});
        pair(Pawn, {3,7});
        pair(Pawn, {6,8});
        pair(Kirin, {8,8});
        games.emplace_back(b);
    }
    return games;
}

// Compare long thinking with the strongest level available in the old AI.
void tactics(bool long_only) {
    std::cout << "position,level,baseline,current\n";
    auto test = [long_only](const char* name, const Game& g, auto solves) {
        for (auto level : {ai::Level::Easy, ai::Level::Normal, ai::Level::Deep, ai::Level::Long}) {
            if ((level == ai::Level::Long) != long_only) continue;
            const auto l = ai::limits(level);
            auto check = [&](std::optional<Move> move) {
                auto after = g;
                if (!move || !after.play(*move)) throw std::logic_error("invalid tactical move");
                return solves(after, *move);
            };
            const auto previous = long_only ? baseline::Level::Deep : static_cast<baseline::Level>(level);
            const auto old = baseline::search(g, baseline::limits(previous));
            const auto current = ai::search(g, l);
            std::cout << name << ',' << int(level) << ',' << check(old.move) << ','
                      << check(current.move) << std::endl;
        }
    };
    Board corner;
    corner.place({10,10}, Piece{Black,King});
    corner.place({6,7}, Piece{Black,Tokin});
    corner.place({3,3}, Piece{White,King});
    corner.place({12,12}, Piece{White,Tokin});
    test("trap-tokin", Game(corner), [](const Game&, Move m) {
        return m == parse_move("10j 11k").value();
    });

    Board b;
    b.place({1,1}, Piece{White,King});
    b.place({12,12}, Piece{Black,King});
    b.place({4,4}, Piece{Black,Lion});
    b.place({7,7}, Piece{White,Rook});
    test("mate", Game(b), [](const Game& g, Move) { return g.ending()==Ending::Checkmate; });
    b.place({6,8}, Piece{White,Elephant});
    Game defence(b);
    if (!defence.play(parse_move("4d 3c").value())) throw std::logic_error("invalid check");
    test("new-prince", defence, [](const Game& g, Move m) { return g.board().at(m.to)->kind==Prince; });
    b.place({6,8}, {});
    b.place({2,1}, Piece{White,Prince});
    b.place({4,4}, {});
    b.place({3,2}, Piece{Black,Lion});
    test("two-royals", Game(b), [](const Game& g, Move) { return g.winner()==Black; });

    Board pawn;
    pawn.place({6,2}, Piece{Black,Pawn});
    pawn.place({6,1}, Piece{White,GoBetween});
    test("last-rank", Game(pawn), [](const Game&, Move m) { return m.promote; });

    Board trade;
    trade.place({2,6}, Piece{Black,Queen});
    trade.place({6,6}, Piece{White,Pawn});
    trade.place({6,5}, Piece{White,Pawn});
    trade.place({6,7}, Piece{Black,Pawn});
    test("protected-pawn", Game(trade), [](const Game&, Move m) {
        return m.from != Square{2,6} || m.to != Square{6,6};
    });
    Game opening;
    for (auto s : {"6j 6h","7c 6e","8i 8h","7d 7e"})
        if (!opening.play(parse_move(s).value())) throw std::logic_error("invalid opening");
    test("avoid-horse-for-go-between", opening, [](const Game&, Move m) {
        return m != parse_move("9j 4e").value();
    });
    // Either queen would appear to be defended on 6f. A lion can take
    // the capturing queen without staying on the defended square.
    Board bait;
    bait.place({2,6}, Piece{Black, Queen});
    bait.place({6,11}, Piece{Black, PromotedPhoenix});
    bait.place({6,6}, Piece{White, Bishop});
    bait.place({7,5}, Piece{White, Lion});
    test("lion-igui", Game(bait), [](const Game&, Move m) {
        return m.to != Square{6,6};
    });

    Board shadow;
    shadow.place({1,3}, Piece{Black, Lion});
    shadow.place({7,7}, Piece{Black, Queen});
    shadow.place({1,1}, Piece{White, Queen});
    shadow.place({3,3}, Piece{White, Lion});
    shadow.place({3,2}, Piece{White, Gold});
    test("lion-hidden-guard", Game(shadow), [](const Game&, Move m) {
        return m == parse_move("1c 1a").value();
    });
}

// With an unopposed file the last pawn must move immediately.
void races() {
    std::cout << "plies,side,old_deep,new_easy,new_deep,new_long,long_depth\n";
    for (int rank = 8; rank <= 11; ++rank) {
        for (auto side : {Black, White}) {
            auto at = [&](int x, int y) {
                return side == Black ? Square{x,y} : Square{board_size+1-x,board_size+1-y};
            };
            Board b;
            b.place(at(1,12), Piece{side, King});
            b.place(at(4,rank), Piece{side, Pawn});
            b.place(at(rank+1,4), Piece{opposite(side), King});
            Game game(b, side);
            Move push{at(4,rank), at(4,rank-1)};
            auto old = baseline::search(game, baseline::limits(baseline::Level::Deep));
            auto easy = ai::search(game, ai::limits(ai::Level::Easy));
            auto deep = ai::search(game, ai::limits(ai::Level::Deep));
            auto longer = ai::search(game, ai::limits(ai::Level::Long));
            const int plies = 2 * (rank - 4) - 1;
            std::cout << plies << ',' << (side == Black ? "black" : "white") << ','
                      << (old.move == push) << ',' << (easy.move == push) << ','
                      << (deep.move == push) << ',' << (longer.move == push) << ','
                      << longer.depth << std::endl;
        }
    }
}

struct Stats {
    int win = 0, loss = 0, draw = 0, unfinished = 0;
    bool trace = false;
    void game(Game g, Side challenger, ai::Limits limits, baseline::Limits old, int cap, int id) {
        const auto start = g.ply();
        int depth[2]{}, turns[2]{};
        while (g.ending() == Ending::Ongoing && g.ply()-start < static_cast<unsigned>(cap)) {
            auto record = [&](int player, auto result) {
                ++turns[player];
                depth[player] += result.depth;
                return result.move;
            };
            const auto move = challenger == g.turn() ? record(0, ai::search(g, limits))
                                                     : record(1, baseline::search(g, old));
            if (!move || !g.play(*move)) throw std::logic_error("missing or illegal move");
            if (trace) std::cerr << move_text(*move) << (g.turn() == White ? " / " : "  ");
        }
        if (trace) {
            std::cerr << "\ndepth_sum/turns current=" << depth[0] << '/' << turns[0]
                      << " baseline=" << depth[1] << '/' << turns[1] << '\n';
        }
        const char* result;
        if (g.ending() == Ending::Ongoing) { ++unfinished; result = "limit"; }
        else if (!g.winner()) { ++draw; result = "draw"; }
        else if (g.winner() == challenger) { ++win; result = "win"; }
        else { ++loss; result = "loss"; }
        std::cout << id << ',' << (challenger == Black ? "black" : "white") << ','
                  << result << ',' << g.ply()-start << std::endl;
    }
};
} // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc >= 2 ? argv[1] : "";
    if ((mode == "tactics" || mode == "long-tactics") && argc == 2) {
        tactics(mode == "long-tactics");
        return 0;
    }
    if (mode == "races" && argc == 2) { races(); return 0; }
    const bool opening = mode == "easy" || mode == "short";
    const bool rapid = mode == "rapid" || mode == "rapid-validation" ||
                       mode == "rapid-extra" || mode == "rapid-mixed";
    const bool ending = mode == "normal" || mode == "validation" || mode == "deep" ||
                        mode == "deep-validation" || mode == "deep-extra";
    const bool full = mode == "long-mixed";
    if (argc > 3 || (!opening && !ending && !rapid && !full)) {
        std::cerr << "Usage: ai_arena tactics|long-tactics|races OR ai_arena "
                     "easy|short|normal|validation|deep|deep-validation|deep-extra|"
                     "rapid|rapid-validation|rapid-extra|rapid-mixed|long-mixed [position]\n";
        return 2;
    }
    const auto level = mode == "easy" ? ai::Level::Easy :
                       mode.starts_with("deep") || rapid || full ? ai::Level::Deep : ai::Level::Normal;
    auto limits = mode == "short" ? ai::Limits{2,1,5s} : ai::limits(rapid || full ? ai::Level::Long : level);
    auto old = mode == "short" ? baseline::Limits{2,1,5s} :
               baseline::limits(static_cast<baseline::Level>(level));
    if (rapid) limits.time = old.time = 200ms;
    Stats stats;
    std::cout << "position,new_side,result,plies\n";
    int id = 0;
    stats.trace = argc == 3;
    const auto positions = opening ? openings() : mode.ends_with("mixed") ? mixed_positions() :
                           mode.ends_with("extra") ? extra_endings() :
                           endings(mode.ends_with("validation"));
    for (const auto& game : positions) {
        ++id;
        if (stats.trace && argv[2] != std::to_string(id)) continue;
        const int cap = opening ? 300 : full ? 24 : 100;
        for (auto side : {Black, White}) stats.game(game, side, limits, old, cap, id);
    }
    if (stats.trace && !stats.win && !stats.loss && !stats.draw && !stats.unfinished) {
        std::cerr << "Invalid position number\n";
        return 2;
    }
    std::cout << mode << ": W " << stats.win << " L " << stats.loss << " D " << stats.draw
              << " unfinished " << stats.unfinished << '\n';
}
