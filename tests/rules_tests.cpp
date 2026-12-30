#include "chushogi/record.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace chushogi;
using enum Kind;
using enum Side;

#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string("line ") + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (false)

namespace {
Move parse(const char* text) { return parse_move(text).value(); }

void rejected(Game& g, Move m, MoveError expected) {
    auto before = g.board();
    auto turn = g.turn();
    auto ply = g.ply();
    CHECK(g.try_play(m) == expected);
    CHECK(g.board() == before && g.ply() == ply && g.turn() == turn);
    CHECK(std::ranges::count(g.moves_from(m.from), m) == 0);
    CHECK(std::ranges::count(g.moves_from(m.from, Game::Filter::CapturesOrPromotions), m) == 0);
}

void tactical_moves() {
    // Compare the fast path with playing every legal move. Include captures
    // on the first leg only, double captures, igui, passes and quiet promotions.
    auto count = [](const Board& b) {
        int pieces = 0;
        for (int y = 1; y <= board_size; ++y)
            for (int x = 1; x <= board_size; ++x)
                pieces += b.at({x,y}).has_value();
        return pieces;
    };
    auto compare = [&](const Game& game, Square from) {
        const auto before = count(game.board());
        std::vector<Move> expected;
        for (auto move : game.moves_from(from)) {
            Game next = game;
            CHECK(next.play(move));
            if (move.promote || count(next.board()) < before) expected.push_back(move);
        }
        CHECK(!expected.empty());
        CHECK(game.moves_from(from, Game::Filter::CapturesOrPromotions) == expected);
    };
    Board b;
    b.place({6,6}, Piece{Black,Lion});
    b.place({6,5}, Piece{White,Silver});
    b.place({7,4}, Piece{White,Gold});
    compare(Game(b), {6,6});
    b.place({8,5}, Piece{Black,Bishop});
    compare(Game(b), {8,5});
    b.place({7,11}, Piece{White,Pawn});
    compare(Game(b,White), {7,11});
}

void promotion() {
    int count = 0;
    for (int i = 0; i < static_cast<int>(Count); ++i) {
        if (auto kind = promotion_of(static_cast<Kind>(i))) {
            CHECK(!promotion_of(*kind));
            ++count;
        }
    }
    CHECK(count == 18);
    Board b;
    b.place({5,5}, Piece{Black, Elephant});
    b.place({3,8}, Piece{White, Silver});
    Game game(b);
    CHECK(game.play(parse("5e 5d+")));
    CHECK(game.board().at({5,4}) == Piece{Black, Prince});
    CHECK(game.play(parse("3h 3i+")));
    CHECK(game.board().at({3,9}) == Piece{White, PromotedSilver});
    rejected(game, parse("5d 5c+"), MoveError::Promotion);
    CHECK(game.undo() && game.undo() && game.board() == b);
    CHECK(game.play(parse("5e 5d")) && game.play(parse("3h 3i")));
    rejected(game, parse("5d 5c+"), MoveError::Promotion);
    CHECK(game.play(parse("5d 4e")) && game.play(parse("3i 3j")));
    CHECK(game.play(parse("4e 4d+")));
    for (auto k : {Pawn, GoBetween, Lance}) {
        Board edge;
        edge.place({5,2}, Piece{Black,k});
        Game g(edge);
        if (k == Pawn) CHECK(g.play(parse("5b 5a+")) && g.undo());
        else rejected(g, parse("5b 5a+"), MoveError::Promotion);
        CHECK(g.play(parse("5b 5a")));
        CHECK(g.board().moves_from({5,1}).empty() == (k != GoBetween));
        edge.place({5,1}, Piece{White,Gold});
        CHECK(Game(edge).play(parse("5b 5a+")));
    }
    Board exit;
    exit.place({6,3}, Piece{Black,Rook});
    exit.place({6,6}, Piece{White,Pawn});
    CHECK(Game(exit).play(parse("6c 6f+")));
    rejected(game, parse("3j 3k+"), MoveError::Promotion);
}

void lion_protection() {
    Board b;
    b.place({3,3}, Piece{Black,Lion});
    b.place({1,1}, Piece{White,PromotedKirin});
    CHECK(Game(b).play(parse("3c 1a")));
    b.place({7,7}, Piece{White,Bishop});
    Game shadow(b);
    CHECK(!b.controls(White,{1,1}));
    rejected(shadow, parse("3c 1a"), MoveError::ProtectedLion);
    b.place({7,7}, {});
    b.place({1,5}, Piece{White,Rook});
    for (auto k : {Pawn, GoBetween, Silver, Tokin, Lion}) {
        b.place({2,2}, Piece{White,k});
        Game g(b);
        rejected(g, parse("3c 1a"), MoveError::ProtectedLion);
        if (k == Pawn || k == GoBetween)
            rejected(g, parse("3c 2b 1a"), MoveError::ProtectedLion);
        else {
            CHECK(g.play(parse("3c 2b 1a")));
            CHECK(g.play(parse("1e 1a"))); // 獅子で取ったので先獅子にならない
        }
    }
    CHECK(Game(b).play(parse("3c 2b 3c"))); // 足のある隣接獅子の居食い
    Board sole;
    sole.place({3,3}, Piece{Black,Lion});
    sole.place({2,2}, Piece{White,GoBetween});
    sole.place({2,1}, Piece{White,Lion});
    Game g(sole);
    rejected(g, parse("3c 2b 2a"), MoveError::ProtectedLion);
}

void counter_lion() {
    Board b;
    b.place({1,4}, Piece{Black,Rook});
    b.place({1,1}, Piece{White,Lion});
    b.place({5,4}, Piece{Black,Lion});
    b.place({5,9}, Piece{White,Rook});
    Game unsupported(b);
    CHECK(unsupported.play(parse("1d 1a")) && unsupported.play(parse("5i 5d")));
    b.place({5,6}, Piece{Black,VerticalMover});
    b.place({5,9}, {});
    b.place({9,4}, Piece{White,Rook});
    b.place({3,2}, Piece{White,PromotedKirin});
    b.place({4,3}, Piece{Black,Silver});
    Game game(b);
    CHECK(game.play(parse("1d 1a")));
    rejected(game, parse("9d 5d"), MoveError::CounterLion);
    CHECK(game.play(parse("3b 4c 5d"))); // 補足編ケース3
    CHECK(game.undo());
    rejected(game, parse("9d 5d"), MoveError::CounterLion);
    CHECK(game.play(parse("9d 8d")) && game.play(parse("1a 1b")));
    CHECK(game.play(parse("8d 5d")));
    Board kirin;
    kirin.place({4,6}, Piece{Black,Kirin});
    kirin.place({4,4}, Piece{White,Lion});
    kirin.place({4,8}, Piece{Black,Rook});
    kirin.place({8,4}, Piece{White,Rook});
    Game promoted(kirin);
    CHECK(promoted.play(parse("4f 4d+")));
    rejected(promoted, parse("8d 4d"), MoveError::CounterLion);
}

void endings() {
    Board b;
    b.place({1,1}, Piece{White,King});
    b.place({2,1}, Piece{White,Prince});
    b.place({3,2}, Piece{Black,Lion});
    b.place({12,12}, Piece{Black,King});
    b.place({7,7}, Piece{White,Rook});
    Game g(b);
    CHECK(g.play(parse("3b 1a")) && g.ending() == Ending::Ongoing);
    CHECK(g.undo() && g.play(parse("3b 2a 1a")));
    CHECK(g.ending() == Ending::RoyalCapture && g.winner() == Black);
    rejected(g, parse("7g 7h"), MoveError::Finished);
    CHECK(g.undo() && !g.winner() && g.board() == b);
    b.place({2,1}, {});
    b.place({3,2}, {});
    b.place({4,4}, Piece{Black,Lion});
    Game mate(b);
    CHECK(mate.play(parse("4d 3c")));
    CHECK(mate.ending() == Ending::Checkmate && mate.winner() == Black);
    CHECK(mate.undo() && !mate.winner());
    b.place({6,8}, Piece{White,Elephant});
    Game escape(b);
    CHECK(escape.play(parse("4d 3c")) && escape.ending() == Ending::Ongoing);
    CHECK(escape.play(parse("6h 6i+")));
    CHECK(escape.play(parse("3c 1a")) && escape.ending() == Ending::Ongoing);
    b.place({6,8}, {});
    b.place({7,7}, {});
    b.place({1,1}, Piece{White,Prince});
    b.place({8,1}, Piece{Black,Lance}); // 死に駒
    Game recapture(b);
    CHECK(recapture.play(parse("4d 2b")) && recapture.ending() == Ending::Ongoing);
    CHECK(recapture.play(parse("1a 2b")) && recapture.ending() == Ending::BareDraw);
    CHECK(!recapture.winner());
    Game material(b);
    CHECK(material.play(parse("4d 5e")) && material.ending() == Ending::MaterialWin);
    CHECK(material.winner() == Black);
    b.place({4,4}, Piece{Black,Pawn});
    Game pawn(b);
    CHECK(pawn.play(parse("4d 4c")) && pawn.ending() == Ending::Ongoing);
    b.place({4,4}, {});
    b.place({4,5}, Piece{Black,Pawn});
    Game tokin(b);
    CHECK(tokin.play(parse("4e 4d+")) && tokin.ending() == Ending::MaterialWin);
}

void repetition() {
    Board b;
    b.place({3,3}, Piece{Black,Lion});
    b.place({9,9}, Piece{White,Lion});
    Game passes(b);
    for (int i = 0; i < 2; ++i) {
        CHECK(passes.play(parse("3c 3d 3c")));
        CHECK(passes.play(parse("9i 9j 9i")));
    }
    rejected(passes, parse("3c 4c 3c"), MoveError::Repetition);
    CHECK(passes.undo() && passes.play(parse("9i 9h")));
    CHECK(passes.play(parse("3c 4c 3c")));
    Board quiet;
    quiet.place({1,8}, Piece{Black,GoBetween});
    quiet.place({12,5}, Piece{White,GoBetween});
    Game neutral(quiet);
    const char* back_and_forth[] = {"1h 1g","12e 12f","1g 1h","12f 12e"};
    for (int i = 0; i < 10; ++i) CHECK(neutral.play(parse(back_and_forth[i%4])));
    rejected(neutral, parse("1g 1h"), MoveError::Repetition);
    CHECK(neutral.play(parse("1g 1f")));
    // 後手だけが飛車で追う。連続王手の場合と一般駒への当たりを検証。
    for (auto target : {King, Gold}) {
        Board chase;
        chase.place({1,1}, Piece{Black,target});
        chase.place({1,6}, Piece{White,Rook});
        chase.place({12,12}, Piece{White,King});
        chase.place({12,6}, Piece{Black,Pawn});
        Game g(chase);
        const char* cycle[] = {"1a 2a","1f 2f","2a 1a","2f 1f"};
        for (int i = 0; i < 11; ++i) CHECK(g.play(parse(cycle[i%4])));
        rejected(g, parse(cycle[3]), MoveError::Repetition);
        CHECK(g.play(parse("2f 3f")));
    }
}

void records() {
    Game g;
    for (auto s : {"6j 6h","1d 1e","6h 6f","1e 1f","6f 6d","1f 1g","6d 6c 7b","1g 1h","7b 7a"})
        CHECK(g.play(parse(s)));
    std::ostringstream saved;
    CHECK(write_record(saved, g));
    Game load;
    std::istringstream input(saved.str());
    CHECK(read_record(input, load) && load.board() == g.board() && load.winner() == Black);
    std::istringstream again(saved.str());
    CHECK(read_record(again, load, 6) && load.ply() == 6 && !load.winner());
    CHECK(load.play(g.move_at(6)));
    auto before = load.board();
    for (auto bad : {"CHUSHOGI 1\n4h 4g\n", "CHUSHOGI 1\n4h 4f\nongoing\n",
                     "CHUSHOGI 1\n4h 4g+\nongoing\n", "CHUSHOGI 1\nresign\n1i 1h\n",
                     "CHUSHOGI 1\nmate\n", "CHUSHOGI 3\nongoing\n"}) {
        std::istringstream stream(bad);
        CHECK(!read_record(stream, load, 0) && load.board() == before && load.ply() == 7);
    }
    CHECK(load.resign() && load.winner() == Black);
    CHECK(load.undo() && load.agree_draw() && !load.winner());
    CHECK(!load.resign());
    CHECK(load.undo() && load.ending() == Ending::Ongoing);
    Game promoted;
    for (auto s : {"4h 4g","4e 4f","4g 4f","1d 1e","4f 4e","1e 1f","4e 4d+"})
        CHECK(promoted.play(parse(s)));
    CHECK(promoted.resign());
    std::stringstream log;
    CHECK(write_record(log, promoted));
    CHECK(read_record(log, load) && load.ending() == Ending::Resignation);
    CHECK(load.board().at({4,4}) == Piece{Black,PromotedGoBetween});
    CHECK(load.undo() && load.undo() && load.ply() == 6 && !load.winner());
    CHECK(load.play(parse("4e 4d")) && load.board().at({4,4}) == Piece{Black,GoBetween});
    CHECK(!parse_move("4e+ 4d") && !parse_move("4e 4d++") && !parse_move("4e +"));
}
} // namespace

int main() {
    try {
        promotion();
        tactical_moves();
        lion_protection();
        counter_lion();
        endings();
        repetition();
        records();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
