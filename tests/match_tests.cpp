#include "match.hpp"
#include "chushogi/record.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace gui;
using enum Kind;
using enum Side;

#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string("line ") + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (false)

namespace {
void lion() {
    Match m;
    Board b;
    const Square from{4,6}, via{4,5}, to{5,4};
    b.place(from,Piece{Black,Lion});
    b.place(via,Piece{White,Gold});
    b.place(to,Piece{White,Lion});
    b.place({5,1},Piece{White,Rook});
    m.replace(Game(b));
    CHECK(!m.click(via));
    CHECK(m.click(from));
    CHECK(!m.click(to)); // Protected lion, no automatic choice of a double capture.
    CHECK(m.click(via) && m.via==via);
    CHECK(m.game.ply()==0 && m.game.board()==b);
    m.cancel();
    CHECK(!m.via && !m.selected && m.game.board()==b);
    CHECK(m.click(from) && m.click(via) && m.click(to));
    CHECK(m.game.move_at(0)==Move{from,to,via} && m.game.ply()==1);
    CHECK(m.captured[0]==b.at(via) && m.captured[1]==b.at(to));
    m.undo();
    CHECK(m.game.board()==b && !m.animation);
    CHECK(m.click(from) && m.click(via) && m.click(via));
    CHECK(m.game.move_at(0)==Move{from,via}); // stop after first capture
    CHECK(m.captured[0]==b.at(via) && !m.captured[1]);
    m.undo();
    CHECK(m.click(from) && m.click(via) && m.click(from));
    CHECK(m.game.move_at(0)==Move{from,from,via} && !m.game.board().at(via));
    CHECK(m.captured[0]==b.at(via) && !m.captured[1]);
    m.undo();
    CHECK(m.click(from) && m.click(from) && m.dialog==Dialog::Stay);
    m.decide(true);
    CHECK(m.game.ply()==1 && m.game.board()==b);
    CHECK(!m.captured[0] && !m.captured[1]);
    m.undo();
    b.place({5,1},{});
    m.replace(Game(b));
    CHECK(m.click(from) && m.click(to));
    CHECK(m.game.board().at(via)==b.at(via)); // jump over instead
}

void computer() {
    using namespace std::chrono_literals;
    Match m;
    auto wait=[&] {
        auto limit=std::chrono::steady_clock::now()+4s;
        while (m.computer_turn()) {
            CHECK(m.poll_computer() && std::chrono::steady_clock::now()<limit);
            std::this_thread::sleep_for(1ms);
        }
    };
    CHECK(m.start_computer(White, ai::Level::Easy, false));
    CHECK(!m.can_undo() && m.can_act());
    CHECK(m.click({4,8}) && m.click({4,7}) && m.animation);
    CHECK(m.computer_turn() && m.can_undo() && !m.can_act());
    CHECK(!m.click({4,5}) && m.poll_computer() && m.thinking.active());
    m.commit(parse_move("4e 4f").value());
    CHECK(m.game.ply()==1 && m.animation==parse_move("4h 4g"));
    m.animation.reset();
    wait();
    CHECK(m.animation==m.game.move_at(1) && m.game.ply()==2 && m.can_act());
    m.undo();
    CHECK(m.game.ply()==0 && !m.animation && !m.thinking.active());
    m.dialog=Dialog::Resign;
    m.decide(true);
    CHECK(m.game.winner()==White);
    m.undo();
    CHECK(m.can_act() && m.game.ply()==0);

    CHECK(m.start_computer(Black, ai::Level::Easy, false));
    CHECK(m.poll_computer() && m.thinking.active());
    m.dialog=Dialog::Help;
    CHECK(m.poll_computer() && m.game.ply()==0);
    m.cancel();
    wait();
    CHECK(m.game.turn()==White && m.game.ply()==1 && !m.can_undo());
    m.undo();
    CHECK(m.game.ply()==1);
    CHECK(m.start_computer(Black, ai::Level::Long, true));
    m.commit(parse_move("4e 4f").value());
    CHECK(m.poll_computer() && m.thinking.active());
    m.undo();
    CHECK(!m.thinking.active() && m.can_act() && m.game.ply()==1);
    CHECK(m.start_computer(White, ai::Level::Deep, true));
    CHECK(m.poll_computer() && m.thinking.active());
    m.replace(Game{});
    CHECK(!m.thinking.active() && !m.computer && m.game.ply()==0);
    CHECK(m.poll_computer() && m.game.ply()==0);

    // Begin at a loaded ply, then take back only the human/AI pair.
    m.commit(parse_move("4h 4g").value());
    CHECK(m.start_computer(Black, ai::Level::Easy, true));
    CHECK(!m.can_undo());
    m.commit(parse_move("4e 4f").value());
    m.animation.reset();
    wait();
    m.undo();
    CHECK(m.game.ply()==1 && m.can_act() && !m.can_undo());
    m.stop_computer();
    CHECK(!m.computer && m.can_undo());

    Board b;
    b.place({6,6}, Piece{Black,Lion});
    b.place({6,5}, Piece{White,Prince});
    b.place({6,4}, Piece{White,King});
    b.place({1,12}, Piece{Black,King});
    m.replace(Game(b));
    CHECK(m.start_computer(Black, ai::Level::Easy, true));
    wait();
    CHECK(m.game.winner()==Black && m.animation==parse_move("6f 6e 6d"));
    CHECK(m.captured[0] && m.captured[1] && !m.can_act());
    CHECK(!m.start_computer(White, ai::Level::Easy, true));
}

void draw_against_computer() {
    Match m;
    CHECK(m.start_computer(White,ai::Level::Easy,false));
    m.dialog=Dialog::Draw;
    m.decide(true);
    CHECK(m.can_act() && !m.has_record() && m.game.turn()==Black);
    Game behind;
    for (auto line : {"6j 6h","7c 6e","8i 8h","7d 7e","9j 4e","4d 4e","10k 5f"})
        CHECK(behind.play(parse_move(line).value()));
    m.replace(behind);
    CHECK(m.start_computer(Black,ai::Level::Normal,true));
    m.dialog=Dialog::Draw;
    m.decide(false);
    CHECK(m.can_act());
    m.dialog=Dialog::Draw;
    m.decide(true);
    CHECK(m.game.ending()==Ending::AgreedDraw && !m.can_act());
    m.undo();
    CHECK(m.game.board()==behind.board() && m.game.ply()==7 && m.can_act());

    Board board;
    board.place({1,12},Piece{Black,King});
    board.place({12,1},Piece{White,King});
    board.place({3,10},Piece{Black,Gold});
    board.place({10,3},Piece{White,Gold});
    Game quiet(board);
    for (auto line : {"1l 1k","12a 12b","1k 2k","12b 11b","2k 2l","11b 11a",
                      "2l 1l","11a 12a","1l 2k","12a 11b","2k 2l"})
        CHECK(quiet.play(parse_move(line).value()));
    for (bool agree : {true,false}) {
        m.replace(quiet);
        CHECK(m.start_computer(White,ai::Level::Easy,true));
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while (m.computer_turn()) {
            CHECK(m.poll_computer() && std::chrono::steady_clock::now()<deadline);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        CHECK(m.animation && m.computer_offer && !m.can_act());
        CHECK(m.poll_computer() && m.dialog==Dialog::None);
        m.animation.reset();
        CHECK(m.poll_computer() && m.dialog==Dialog::Respond && !m.click({2,12}));
        m.decide(agree);
        CHECK(m.game.ending()==(agree ? Ending::AgreedDraw : Ending::Ongoing));
        if (agree) m.undo();
        CHECK(!m.computer_offer && m.can_act() && m.game.ply()==12);
        CHECK(!m.computer->offer_after_move(m.game));
    }
}

void choices() {
    Match m;
    CHECK(!m.has_record());
    CHECK(m.click({6,10}) && m.click({6,10}));
    CHECK(m.game.ply()==0 && !m.selected && m.dialog==Dialog::None);
    Board b;
    b.place({4,5},Piece{Black,Elephant});
    m.replace(Game(b));
    for (bool yes : {true,false}) {
        CHECK(m.click({4,5}) && m.click({4,4}));
        CHECK(m.dialog==Dialog::Promote && m.game.board()==b);
        m.decide(yes);
        CHECK(m.game.board().at({4,4})->kind==(yes?Prince:Elephant));
        CHECK(m.game.move_at(0).promote==yes);
        m.undo();
    }
    m.dialog=Dialog::Resign;
    m.decide(true);
    CHECK(m.has_record() && m.game.winner()==White && !m.click({4,5}));
    m.undo();
    CHECK(!m.has_record());
    m.dialog=Dialog::Draw;
    m.decide(true);
    CHECK(m.game.ending()==Ending::AgreedDraw);
    m.dialog=Dialog::New;
    m.decide(true);
    CHECK(m.game.board()==Board::initial());
}
} // namespace

int main() {
    try {
        lion();
        choices();
        computer();
        draw_against_computer();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
