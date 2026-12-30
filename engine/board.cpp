#include "chushogi/board.hpp"

#include <algorithm>
#include <stdexcept>

namespace chushogi {
namespace {

std::size_t index_of(Square s) {
    if (!s.valid()) throw std::out_of_range("square outside board");
    return static_cast<std::size_t>((s.y - 1) * board_size + s.x - 1);
}

// CBan::iMask の向きを手番に対して相対化。歩く・走る・跳ぶを分離する。
enum Direction : unsigned {
    Front = 1, FrontDiagonal = 2, Horizontal = 4, BackDiagonal = 8, Back = 16,
    Vertical = Front | Back, Orthogonal = Vertical | Horizontal,
    Diagonal = FrontDiagonal | BackDiagonal, All = Orthogonal | Diagonal
};

struct Delta { int dx, dy; Direction direction; };
constexpr Delta directions[] = {
    {-1,-1,FrontDiagonal}, {0,-1,Front}, {1,-1,FrontDiagonal},
    {-1, 0,Horizontal},                   {1, 0,Horizontal},
    {-1, 1,BackDiagonal},  {0, 1,Back},  {1, 1,BackDiagonal}
};

struct Pattern {
    unsigned step = 0;
    unsigned slide = 0;
    unsigned jump = 0;
    unsigned twice = 0;
};

constexpr Pattern movement(Kind kind) {
    using enum Kind;
    switch (kind) {
    case Pawn: return {Front};
    case GoBetween: return {Vertical};
    case Copper: return {Vertical | FrontDiagonal};
    case Silver: return {Front | Diagonal};
    case Gold: case Tokin: return {Orthogonal | FrontDiagonal};
    case Leopard: return {Vertical | Diagonal};
    case Tiger: return {Horizontal | Back | Diagonal};
    case Kirin: return {Diagonal, 0, Orthogonal};
    case Phoenix: return {Orthogonal, 0, Diagonal};
    case Lance: return {0, Front};
    case ReverseChariot: return {0, Vertical};
    case VerticalMover: case PromotedSilver: return {Horizontal, Vertical};
    case SideMover: case PromotedCopper: return {Vertical, Horizontal};
    case Bishop: case PromotedLeopard: return {0, Diagonal};
    case Rook: case PromotedGold: return {0, Orthogonal};
    case DragonHorse: case PromotedBishop: return {Orthogonal, Diagonal};
    case DragonKing: case PromotedRook: return {Diagonal, Orthogonal};
    case Queen: case PromotedPhoenix: return {0, All};
    case Lion: case PromotedKirin: return {All, 0, All, All};
    case Elephant: case PromotedGoBetween: return {Front | Horizontal | Diagonal};
    case King: case Prince: return {All};
    case FlyingStag: return {Horizontal | Diagonal, Vertical};
    case WhiteHorse: return {0, Vertical | FrontDiagonal};
    case Whale: return {0, Vertical | BackDiagonal};
    case FlyingOx: return {0, Vertical | Diagonal};
    case FreeBoar: return {0, Horizontal | Diagonal};
    case HornedFalcon: return {Front, Back | Horizontal | Diagonal, Front, Front};
    case SoaringEagle: return {FrontDiagonal, Orthogonal | BackDiagonal,
                               FrontDiagonal, FrontDiagonal};
    case Count: break;
    }
    throw std::invalid_argument("invalid piece kind");
}

Square offset(Square from, Delta d, Side side, int distance = 1) {
    const int forward = side == Side::Black ? 1 : -1;
    return {from.x + d.dx * distance, from.y + d.dy * distance * forward};
}

// 利きには走りを遮る最初の駒も含める。味方を除くのは指し手を作る段階。
template<class Visit>
void visit_targets(const Board& board, Square from, Piece piece, Visit visit) {
    const auto p = movement(piece.kind);
    if (p.twice == All) {
        // 獅子は桂馬型を含む周囲24マスへ直接跳べる。
        for (int y = from.y - 2; y <= from.y + 2; ++y) {
            for (int x = from.x - 2; x <= from.x + 2; ++x) {
                Square to{x, y};
                if (to.valid() && to != from) visit(to);
            }
        }
        return;
    }
    for (auto d : directions) {
        if (p.step & d.direction) {
            auto to = offset(from, d, piece.side);
            if (to.valid()) visit(to);
        }
        if (p.jump & d.direction) {
            auto to = offset(from, d, piece.side, 2);
            if (to.valid()) visit(to);
        }
        if (p.slide & d.direction) {
            for (int n = 1; ; ++n) {
                auto to = offset(from, d, piece.side, n);
                if (!to.valid()) break;
                visit(to);
                if (board.at(to)) break;
            }
        }
    }
}

} // namespace

Board Board::initial() {
    using enum Kind;
    // CBan::iDefaultKomaType の上側5段と、その点対称。
    constexpr Kind home[] = {Lance, Leopard, Copper, Silver, Gold, Elephant,
                             King, Gold, Silver, Copper, Leopard, Lance};
    constexpr Kind third[] = {SideMover, VerticalMover, Rook, DragonHorse, DragonKing,
                              Queen, Lion, DragonKing, DragonHorse, Rook, VerticalMover, SideMover};
    Board board;
    auto pair = [&](int x, int y, Kind kind) {
        board.place({x, y}, Piece{Side::White, kind});
        board.place({13 - x, 13 - y}, Piece{Side::Black, kind});
    };
    for (int x = 1; x <= board_size; ++x) {
        pair(x, 1, home[x - 1]);
        pair(x, 3, third[x - 1]);
        pair(x, 4, Pawn);
    }
    for (int x : {1, 12}) pair(x, 2, ReverseChariot);
    for (int x : {3, 10}) pair(x, 2, Bishop);
    for (int x : {5, 8}) pair(x, 2, Tiger);
    pair(6, 2, Phoenix);
    pair(7, 2, Kirin);
    for (int x : {4, 9}) pair(x, 5, GoBetween);
    return board;
}

std::optional<Piece> Board::at(Square square) const {
    return cells_[index_of(square)];
}

void Board::place(Square square, std::optional<Piece> piece) {
    if (piece && (piece->kind < Kind::Pawn || piece->kind >= Kind::Count))
        throw std::invalid_argument("invalid piece kind");
    cells_[index_of(square)] = piece;
}

bool Board::controls_from(Square from, Square target) const {
    if (!from.valid() || !target.valid()) return false;
    const auto piece = at(from);
    if (!piece) return false;
    bool hit = false;
    visit_targets(*this, from, *piece, [&](Square to) { hit |= to == target; });
    return hit;
}

Board::ControlMap Board::control_map(Attackers* kinds) const {
    static_assert(static_cast<int>(Kind::Count) <= 64);
    ControlMap map{};
    if (kinds) *kinds = {};
    for (int y = 1; y <= board_size; ++y) {
        for (int x = 1; x <= board_size; ++x) {
            const Square from{x, y};
            if (auto p = at(from)) {
                const int side = static_cast<int>(p->side);
                const auto bit = std::uint64_t{1} << static_cast<int>(p->kind);
                visit_targets(*this, from, *p, [&](Square to) {
                    const auto i = index_of(to);
                    ++map[side][i];
                    if (kinds) (*kinds)[side][i] |= bit;
                });
            }
        }
    }
    return map;
}

bool Board::controls(Side side, Square target) const {
    if (!target.valid()) return false;
    for (int y = 1; y <= board_size; ++y) {
        for (int x = 1; x <= board_size; ++x) {
            const Square from{x, y};
            auto piece = at(from);
            if (!piece || piece->side != side) continue;
            if (controls_from(from, target)) return true;
        }
    }
    return false;
}

std::vector<Move> Board::moves_from(Square from) const {
    if (!from.valid()) return {};
    const auto piece = at(from);
    if (!piece) return {};
    std::vector<Move> moves;
    auto friendly = [&](Square s) {
        auto occupant = at(s);
        return occupant && occupant->side == piece->side;
    };
    visit_targets(*this, from, *piece, [&](Square to) {
        if (!friendly(to)) moves.push_back({from, to});
    });

    const auto twice = movement(piece->kind).twice;
    if (!twice) return moves;
    for (auto d : directions) {
        if (!(twice & d.direction)) continue;
        auto via = offset(from, d, piece->side);
        if (!via.valid() || friendly(via)) continue;
        moves.push_back({from, from, via}); // 居食い、または空きマス経由のじっと
        if (!at(via)) continue; // 空きマスを通って進む手は直行と同じ
        for (auto next : directions) {
            // 角鷹と飛鷲が続けて進めるのは一歩目と同じ向きだけ。
            if (twice != All && (next.dx != d.dx || next.dy != d.dy)) continue;
            auto to = offset(via, next, piece->side);
            if (to.valid() && to != from && !friendly(to)) moves.push_back({from, to, via});
        }
    }
    return moves;
}

void Board::apply_unchecked(const Move& move, Piece result) {
    place(move.from, std::nullopt);
    if (move.via) place(*move.via, std::nullopt);
    place(move.to, result);
}

} // namespace chushogi
