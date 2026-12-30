#include "chushogi/ai.hpp"
#include "chushogi/record.hpp"
#include "phase7.hpp"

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

// Score the same named tactical objectives at the actual UI time limits.
void tactics() {
    std::cout << "position,level,phase7,current\n";
    auto test = [](const char* name, const Game& g, auto solves) {
        for (auto level : {ai::Level::Easy, ai::Level::Normal, ai::Level::Deep}) {
            const auto l = ai::limits(level);
            auto check = [&](std::optional<Move> move) {
                auto after = g;
                if (!move || !after.play(*move)) throw std::logic_error("invalid tactical move");
                return solves(after, *move);
            };
            const auto old = phase7::search(g, {l.depth,l.exchanges,l.time});
            const auto current = ai::search(g, l);
            std::cout << name << ',' << int(level) << ',' << check(old.move) << ','
                      << check(current.move) << std::endl;
        }
    };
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
}

struct Stats {
    int win = 0, loss = 0, draw = 0, unfinished = 0;
    bool trace = false;
    void game(Game g, Side challenger, ai::Limits limits, int cap, int id) {
        const auto start = g.ply();
        while (g.ending() == Ending::Ongoing && g.ply()-start < static_cast<unsigned>(cap)) {
            auto move = challenger == g.turn() ? ai::search(g, limits).move :
                phase7::search(g, {limits.depth, limits.exchanges, limits.time}).move;
            if (!move || !g.play(*move)) throw std::logic_error("missing or illegal move");
            if (trace) std::cerr << move_text(*move) << (g.turn() == White ? " / " : "  ");
        }
        if (trace) std::cerr << '\n';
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
    if (mode == "tactics" && argc == 2) { tactics(); return 0; }
    const bool opening = mode == "easy" || mode == "short";
    if (argc > 3 || (!opening && mode != "normal" && mode != "validation" && mode != "deep")) {
        std::cerr << "Usage: ai_arena tactics OR ai_arena easy|short|normal|validation|deep [position]\n";
        return 2;
    }
    const auto limits = mode == "short" ? ai::Limits{2,1,5s} :
        ai::limits(mode == "easy" ? ai::Level::Easy : mode == "deep" ? ai::Level::Deep : ai::Level::Normal);
    Stats stats;
    std::cout << "position,new_side,result,plies\n";
    int id = 0;
    stats.trace = argc == 3;
    for (const auto& game : opening ? openings() : endings(mode == "validation")) {
        ++id;
        if (stats.trace && argv[2] != std::to_string(id)) continue;
        for (auto side : {Black, White}) stats.game(game, side, limits, opening ? 300 : 100, id);
    }
    if (stats.trace && !stats.win && !stats.loss && !stats.draw && !stats.unfinished) {
        std::cerr << "Invalid position number\n";
        return 2;
    }
    std::cout << mode << ": W " << stats.win << " L " << stats.loss << " D " << stats.draw
              << " unfinished " << stats.unfinished << '\n';
}
