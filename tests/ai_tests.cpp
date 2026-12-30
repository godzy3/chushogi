#include "chushogi/ai.hpp"
#include "chushogi/record.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace chushogi;
using namespace std::chrono_literals;
using enum Kind;
using enum Side;
#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string("line ") + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (false)

namespace {
Move parse(const char* text) { return parse_move(text).value(); }
Move choose(const Game& g, int depth = 1) {
    auto r = ai::search(g, {depth, 0, 5s});
    CHECK(r.move && r.depth && r.nodes);
    auto legal = g.moves_from(r.move->from);
    CHECK(std::ranges::find(legal, *r.move) != legal.end());
    return *r.move;
}

void tactics() {
    Board b;
    b.place({1,1}, Piece{White, King});
    b.place({12,12}, Piece{Black, King});
    b.place({1,7}, Piece{Black, Rook});
    b.place({9,7}, Piece{White, Lion});
    Game capture(b);
    CHECK(capture.play(choose(capture)));
    CHECK(capture.winner() == Black && capture.ending() == Ending::RoyalCapture);
    CHECK(!ai::search(capture, ai::limits(ai::Level::Normal)).move);

    Game evade(b, White);
    CHECK(evade.play(choose(evade)));
    CHECK(evade.ending() == Ending::Ongoing || evade.winner() == White);
    for (int x = 1; x <= board_size; ++x) {
        for (int y = 1; y <= board_size; ++y) {
            if (evade.board().at({x,y}) == Piece{White, King})
                CHECK(!evade.board().controls(Black, {x,y}));
        }
    }

    // Taking a king alone does not win when a prince remains. Take both.
    Board pair;
    pair.place({6,6}, Piece{Black, Lion});
    pair.place({6,5}, Piece{White, Prince});
    pair.place({6,4}, Piece{White, King});
    pair.place({1,12}, Piece{Black, King});
    Game two(pair);
    CHECK(choose(two) == parse("6f 6e 6d"));
    CHECK(two.play(choose(two)) && two.winner() == Black);

    Board promote;
    promote.place({6,8}, Piece{White, Elephant});
    Game white(promote, White);
    CHECK(choose(white).promote);

    Board trade;
    trade.place({1,6}, Piece{Black, Queen});
    trade.place({7,6}, Piece{White, Pawn});
    trade.place({7,5}, Piece{White, Gold});
    Game trap(trade);
    CHECK(choose(trap, 2).to != Square{7,6});
}

void history() {
    Board b;
    b.place({3,3}, Piece{Black,Lion});
    b.place({1,1}, Piece{White,PromotedKirin});
    b.place({1,5}, Piece{White,Rook});
    Game protected_lion(b);
    CHECK(choose(protected_lion).to != Square{1,1});

    Board chasing;
    chasing.place({1,4}, Piece{Black,Rook});
    chasing.place({1,1}, Piece{White,Lion});
    chasing.place({5,4}, Piece{Black,Lion});
    chasing.place({5,6}, Piece{Black,VerticalMover});
    chasing.place({9,4}, Piece{White,Rook});
    Game game(chasing);
    CHECK(game.play(parse("1d 1a")));
    CHECK(choose(game) != parse("9d 5d"));
    CHECK(game.ply() == 1 && game.try_play(parse("9d 5d")) == MoveError::CounterLion);

    Board quiet;
    quiet.place({1,8}, Piece{Black,GoBetween});
    quiet.place({12,5}, Piece{White,GoBetween});
    Game cycle(quiet);
    const char* moves[] = {"1h 1g","12e 12f","1g 1h","12f 12e"};
    for (int i = 0; i < 10; ++i) CHECK(cycle.play(parse(moves[i%4])));
    CHECK(choose(cycle) != parse(moves[2]));
    CHECK(cycle.ply() == 10 && cycle.turn() == Black);
}

void self_play() {
    Game g;
    for (int i = 0; i < 10 && g.ending() == Ending::Ongoing; ++i) {
        const auto& b = g.board();
        if (i == 0 || i == 9) {
            auto map = b.control_map();
            for (int y = 1; y <= board_size; ++y)
                for (int x = 1; x <= board_size; ++x)
                    for (auto side : {Black, White})
                        CHECK(b.controls(side,{x,y}) ==
                            (map[static_cast<int>(side)][(y-1)*board_size+x-1] > 0));
        }
        CHECK(g.play(choose(g)));
    }
    std::stringstream record;
    Game replay;
    CHECK(g.ply() >= 2 && write_record(record, g) && read_record(record, replay));
    CHECK(g.board() == replay.board() && g.turn() == replay.turn() && g.ending() == replay.ending());
}

void limits() {
    Game g;
    std::stop_source stop;
    stop.request_stop();
    CHECK(!ai::search(g, ai::limits(ai::Level::Deep), stop.get_token()).move);
    CHECK(!ai::search(Game(Board{}), ai::limits(ai::Level::Normal)).move);
    const auto start = std::chrono::steady_clock::now();
    auto r = ai::search(g, ai::limits(ai::Level::Normal));
    CHECK(r.move && g.play(*r.move));
    std::cout << "Opening " << move_text(*r.move) << " depth " << r.depth << " nodes " << r.nodes
              << " elapsed " << std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - start).count() << "ms\n";
    auto fallback = ai::search(g, {4, 1, 0ms});
    CHECK(!fallback.depth && fallback.move && g.play(*fallback.move));
}
} // namespace

int main() {
    try {
        tactics();
        history();
        self_play();
        limits();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
