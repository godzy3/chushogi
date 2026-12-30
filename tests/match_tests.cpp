#include "match.hpp"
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
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
