#include "chushogi/board.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace chushogi;
using enum Kind;
using enum Side;

// Keep checks active in Release builds too.
#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string("line ") + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (false)

namespace {
bool has(const Board& board, Move move) {
    const auto moves = board.moves_from(move.from);
    return std::ranges::find(moves, move) != moves.end();
}

Square mirror(Square s) { return {13 - s.x, 13 - s.y}; }

void initial_position() {
    Game game;
    const auto& b = game.board();
    CHECK(game.turn() == Black && game.ply() == 0);
    int pieces = 0;
    for (int y = 1; y <= 12; ++y) {
        for (int x = 1; x <= 12; ++x) {
            auto p = b.at({x, y});
            if (!p) continue;
            ++pieces;
            CHECK(b.at(mirror({x, y})) == Piece{opposite(p->side), p->kind});
        }
    }
    CHECK(pieces == 92);
    CHECK(b.at({6,12}) == Piece{Black, King});
    CHECK(b.at({7,12}) == Piece{Black, Elephant});
    CHECK(b.at({6,11}) == Piece{Black, Kirin});
    CHECK(b.at({7,11}) == Piece{Black, Phoenix});
    CHECK(b.at({6,10}) == Piece{Black, Lion});
    CHECK(b.at({7,10}) == Piece{Black, Queen});
    CHECK(b.at({4,8}) == Piece{Black, GoBetween});
    CHECK(game.moves_from({4,9}).empty());
    CHECK(game.moves_from({4,5}).empty());
    CHECK(game.moves_from({6,10}).size() == 5);
    CHECK(has(b, {{6,10}, {5,8}}));
    CHECK(has(b, {{6,10}, {4,11}}));
    CHECK(game.moves_from({4,8}) == std::vector<Move>{{{4,8}, {4,7}}});
}

void every_piece() {
    // Empty-board destination counts from (6,6), excluding return trips.
    constexpr int counts[] = {
        1,2,4,5,6,6,7,8,8,5,11,13,13,21,22,25,26,43,24,7,8,
        6,7,13,13,22,21,17,24,43,21,22,32,32,25,26,40,37,8
    };
    static_assert(std::size(counts) == static_cast<std::size_t>(Count));
    for (int i = 0; i < static_cast<int>(Count); ++i) {
        auto kind = static_cast<Kind>(i);
        for (Square src : {Square{6,6}, {1,1}, {12,1}, {1,12}, {12,12}, {2,11}}) {
            Board black, white;
            black.place(src, Piece{Black, kind});
            white.place(mirror(src), Piece{White, kind});
            auto moves = black.moves_from(src);
            auto other = white.moves_from(mirror(src));
            CHECK(moves.size() == other.size());
            int direct = 0;
            for (const auto& m : moves) {
                CHECK(m.from == src && m.to.valid());
                CHECK(std::ranges::count(moves, m) == 1);
                Move reflected{mirror(src), mirror(m.to)};
                if (m.via) {
                    CHECK(m.via->valid() && m.to == src);
                    reflected.via = mirror(*m.via);
                } else {
                    ++direct;
                    CHECK(src != m.to);
                    CHECK(black.controls(Black, m.to));
                }
                CHECK(std::ranges::find(other, reflected) != other.end());
            }
            if (src == Square{6,6}) CHECK(direct == counts[i]);
        }
    }
}

void movement_and_blockers() {
    Board b;
    b.place({6,6}, Piece{Black, Rook});
    b.place({6,4}, Piece{Black, Pawn});
    b.place({9,6}, Piece{White, Pawn});
    CHECK(b.controls(Black, {6,4}));
    CHECK(!has(b, {{6,6},{6,4}}));
    CHECK(!has(b, {{6,6},{6,3}}));
    CHECK(has(b, {{6,6},{9,6}}));
    CHECK(!b.controls(Black, {10,6}));
    CHECK(!has(b, {{6,6},{10,6}}));
    b.place({6,6}, Piece{Black, Kirin});
    b.place({6,5}, Piece{Black, Pawn});
    b.place({6,4}, Piece{White, Pawn});
    CHECK(has(b, {{6,6},{6,4}}));
    CHECK(!has(b, {{6,6},{6,7}}));
    b.place({6,6}, Piece{Black, Phoenix});
    CHECK(has(b, {{6,6},{4,4}}));
    CHECK(!has(b, {{6,6},{5,5}}));
    b.place({6,6}, Piece{White, PromotedSilver});
    CHECK(has(b, {{6,6},{6,12}}));
    CHECK(!has(b, {{6,6},{5,5}}));
}

void game_history() {
    Game game;
    CHECK(!game.undo());
    for (Move bad : {Move{{4,5},{4,6}}, {{1,9},{1,7}}, {{1,9},{1,9}},
                     {{0,0},{1,8}}, {{1,9},{1,13}}, {{1,9},{1,8},Square{-1,0}}}) {
        CHECK(!game.play(bad));
        CHECK(game.board() == Board::initial() && game.turn() == Black && game.ply() == 0);
    }
    CHECK(game.play({{4,8},{4,7}}));
    CHECK(game.turn() == White && game.ply() == 1);
    CHECK(game.play({{4,5},{4,6}}));
    const auto before = game.board();
    CHECK(game.play({{4,7},{4,6}}));
    CHECK(!game.board().at({4,7}));
    CHECK(game.board().at({4,6}) == Piece{Black, GoBetween});
    CHECK(game.undo() && game.board() == before && game.turn() == Black);
    CHECK(game.undo() && game.undo() && !game.undo());
    CHECK(game.board() == Board::initial());
}

void lion_moves() {
    const Square src{6,6}, via{6,5}, dst{7,4};
    Board b;
    b.place(src, Piece{Black, Lion});
    Game pass(b);
    CHECK(pass.play({src,src,via}));
    CHECK(pass.turn() == White && pass.board() == b);
    CHECK(pass.undo() && pass.turn() == Black);
    b.place(via, Piece{White, Pawn});
    b.place(dst, Piece{White, Rook});
    Game game(b);
    CHECK(game.play({src,dst})); // jump over the first piece
    CHECK(game.board().at(via) == b.at(via));
    CHECK(game.undo() && game.board() == b);
    CHECK(game.play({src,dst,via})); // double capture
    CHECK(!game.board().at(via) && game.board().at(dst) == b.at(src));
    CHECK(game.ply() == 1 && game.undo() && game.board() == b);
    CHECK(game.play({src,src,via})); // igui
    CHECK(!game.board().at(via) && game.board().at(src) == b.at(src));
    CHECK(game.undo() && game.board() == b);
    b.place(via, Piece{Black, Pawn});
    CHECK(!has(b, {src,dst,via}) && has(b, {src,dst}));
}

void directional_double_moves() {
    for (Side side : {Black, White}) {
        int dy = side == Black ? -1 : 1;
        for (int dx : {-1, 0, 1}) {
            const Square src{6,6}, via{6+dx,6+dy}, dst{6+2*dx,6+2*dy};
            Board b;
            b.place(src, Piece{side, dx == 0 ? HornedFalcon : SoaringEagle});
            b.place(via, Piece{opposite(side), Pawn});
            CHECK(has(b, {src,src,via}));
            CHECK(has(b, {src,dst,via}));
            CHECK(has(b, {src,dst}));
            CHECK(!has(b, {src,{6,6+dy},via}));
            CHECK(!has(b, {src,src,Square{6+dx,6-dy}}));
            CHECK(!has(b, {src,{6+3*dx,6+3*dy}}));
        }
    }
}
} // namespace

int main() {
    try {
        initial_position();
        every_piece();
        movement_and_blockers();
        game_history();
        lion_moves();
        directional_double_moves();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    std::cout << "All engine checks passed.\n";
}
