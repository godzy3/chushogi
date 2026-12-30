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

void endgame() {
    // A white tokin in the corner cannot move diagonally backwards.
    // The approaching king can take it on the next turn even if it runs.
    Board b;
    b.place({10,10}, Piece{Black, King});
    b.place({6,7}, Piece{Black, Tokin});
    b.place({3,3}, Piece{White, King});
    b.place({12,12}, Piece{White, Tokin});
    Game chase(b);
    const ai::Limits extend{1, 0, 5s, 3};
    CHECK(ai::search(chase, {1,0,5s}).depth == 1);
    CHECK(ai::search(Game{}, extend).depth == 1);
    auto r = ai::search(chase, extend);
    CHECK(r.depth == 3 && r.move == parse("10j 11k"));
    CHECK(chase.board() == b && chase.ply() == 0 && chase.play(*r.move));
    for (Square from : {Square{3,3}, Square{12,12}}) {
        auto replies = chase.moves_from(from);
        CHECK(!replies.empty());
        for (const auto& reply : replies) {
            auto g = chase;
            CHECK(g.play(reply) && g.play(choose(g)));
            CHECK(g.ending() == Ending::MaterialWin && g.winner() == Black);
        }
    }
    // An immediate recapture of the only remaining guard yields a draw.
    Board bare;
    bare.place({1,1}, Piece{White, King});
    bare.place({1,2}, Piece{Black, Gold});
    bare.place({9,9}, Piece{Black, King});
    Game save(bare, White);
    CHECK(save.play(choose(save)) && save.ending() == Ending::BareDraw);
    CHECK(ai::limits(ai::Level::Normal).endgame_depth == 5);
    CHECK(ai::limits(ai::Level::Deep).time == 3s);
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

void exchanges() {
    // Even with a defender, a queen is too high a price for a pawn.
    Board b;
    b.place({2,6}, Piece{Black, Queen});
    b.place({6,6}, Piece{White, Pawn});
    b.place({6,5}, Piece{White, Pawn});
    b.place({6,7}, Piece{Black, Pawn});
    auto r = choose(Game(b));
    CHECK(r.from != Square{2,6} || r.to != Square{6,6});
    Board::Attackers kinds;
    auto counts = b.control_map(&kinds);
    const int index = 5*board_size+5;
    CHECK(counts[0][index] == 2 && counts[1][index] == 1);
    CHECK(kinds[0][index] == ((1ull << int(Queen)) | (1ull << int(Pawn))));
    CHECK(kinds[1][index] == (1ull << int(Pawn)));
}

void draw_policy() {
    ai::Opponent white{White, ai::Level::Normal, 0};
    CHECK(!white.accepts_draw(Game{}));
    Board b;
    b.place({1,12},Piece{Black,King});
    b.place({12,1},Piece{White,King});
    b.place({3,10},Piece{Black,Gold});
    b.place({10,3},Piece{White,Gold});
    Game g(b);
    for (auto line : {"1l 1k","12a 12b","1k 2k","12b 11b","2k 2l","11b 11a",
                      "2l 1l","11a 12a","1l 2k","12a 11b"}) CHECK(g.play(parse(line)));
    CHECK(!white.accepts_draw(g) && !white.offer_after_move(g));
    CHECK(g.play(parse("2k 2l")) && g.play(parse("11b 11a")));
    CHECK(white.offer_after_move(g) && white.accepts_draw(g));
    CHECK(!white.offer_after_move(g)); // No immediate repeat after a refusal.
    CHECK(g.agree_draw() && !white.accepts_draw(g));
    CHECK(white.undo(g) && g.ply() == 12 && g.turn() == Black);
    CHECK(!white.offer_after_move(g));

    b.place({8,8},Piece{Black,Queen});
    CHECK(white.accepts_draw(Game(b)));
    CHECK(!white.offer_after_move(Game(b)));
    b.place({12,2},Piece{Black,Rook}); // No agreement while a royal is attacked.
    CHECK(!white.accepts_draw(Game(b)));
    b.place({12,2},{});
    b.place({8,8},Piece{White,Queen});
    CHECK(!white.accepts_draw(Game(b)));
    ai::Opponent black{Black, ai::Level::Easy, 0};
    CHECK(black.accepts_draw(Game(b,White)));
    CHECK(!black.accepts_draw(Game(b,Black)));

    // The agreed outcome is replayable without saving the AI configuration.
    Game record;
    for (auto line : {"6j 6h","7c 6e","8i 8h","7d 7e","9j 4e","4d 4e","10k 5f"})
        CHECK(record.play(parse(line)));
    CHECK(black.accepts_draw(record) && record.agree_draw());
    std::stringstream file;
    Game loaded;
    CHECK(write_record(file,record) && read_record(file,loaded));
    CHECK(loaded.ending()==Ending::AgreedDraw && !loaded.winner() && loaded.ply()==7);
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
        endgame();
        history();
        exchanges();
        draw_policy();
        self_play();
        limits();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
