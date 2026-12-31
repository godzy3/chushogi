#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace chushogi {

inline constexpr int board_size = 12;
enum class Side { Black, White }; // 先手（下）、後手（上）
constexpr Side opposite(Side side) {
    return side == Side::Black ? Side::White : Side::Black;
}

// sh_tai.h の駒順。移動能力が同じでも、成った駒と元からの駒は区別する。
enum class Kind {
    Pawn, GoBetween, Copper, Silver, Gold, Leopard, Tiger, Kirin, Phoenix,
    Lance, ReverseChariot, VerticalMover, SideMover, Bishop, Rook, DragonHorse,
    DragonKing, Queen, Lion, Elephant, King,
    Tokin, PromotedGoBetween, PromotedCopper, PromotedSilver, PromotedGold,
    PromotedLeopard, FlyingStag, PromotedKirin, PromotedPhoenix, WhiteHorse,
    Whale, FlyingOx, FreeBoar, PromotedBishop, PromotedRook, HornedFalcon,
    SoaringEagle, Prince, Count
};

struct Piece {
    Side side;
    Kind kind;
    bool operator==(const Piece&) const = default;
};

// 原版と同じく左上が (1,1)。x は右、y は下に増える。
struct Square {
    int x;
    int y;
    constexpr bool valid() const {
        return x >= 1 && x <= board_size && y >= 1 && y <= board_size;
    }
    bool operator==(const Square&) const = default;
};

struct Move {
    Square from;
    Square to;
    std::optional<Square> via{}; // 二段移動。居食い・じっとでは to == from
    bool promote = false;
    bool operator==(const Move&) const = default;
};

std::optional<Kind> promotion_of(Kind kind);
enum class MoveError { None, Finished, Invalid, Promotion, ProtectedLion, CounterLion, Repetition };
enum class Ending { Ongoing, RoyalCapture, Checkmate, MaterialWin, BareDraw, Resignation, AgreedDraw };

class Board {
public:
    Board() = default; // 空盤。任意局面のテストにも使う。
    static Board initial();
    std::optional<Piece> at(Square square) const;
    void place(Square square, std::optional<Piece> piece);

    // 駒の移動能力に基づく候補。手番・獅子の取り合い等の制限は含まない。
    std::vector<Move> moves_from(Square from) const;
    // 味方の占有マスも含む直接の利き。
    bool controls(Side side, Square target) const;
    // 両陣営の各マスへの利きの数。各駒の移動先を一度ずつ列挙する。
    using ControlMap = std::array<std::array<int, board_size * board_size>, 2>;
    // Optional bit set of attacking kinds per square, collected in the same pass.
    using Attackers = std::array<std::array<std::uint64_t, board_size * board_size>, 2>;
    ControlMap control_map(Attackers* kinds = nullptr) const;
    bool controls_from(Square from, Square target) const;
    bool operator==(const Board&) const = default;

private:
    friend class Game;
    void apply_unchecked(const Move& move, Piece result);
    std::array<std::optional<Piece>, board_size * board_size> cells_{};
};

class Game {
public:
    explicit Game(Board board = Board::initial(), Side turn = Side::Black)
        : position_{board, turn, false} {}
    const Board& board() const { return position_.board; }
    Side turn() const { return position_.turn; }
    std::size_t ply() const { return history_.size(); }
    bool standard_start() const;
    Move move_at(std::size_t index) const { return history_.at(index).move; }
    const Board& board_before(std::size_t index) const { return history_.at(index).before.board; }
    Ending ending() const { return ending_; }
    bool in_check() const;
    std::optional<Side> winner() const;
    enum class Filter { All, CapturesOrPromotions };
    std::vector<Move> moves_from(Square from, Filter filter = Filter::All) const;
    MoveError try_play(const Move& move);
    bool play(const Move& move);
    bool resign();
    bool agree_draw();
    bool undo();

private:
    struct Position {
        Board board;
        Side turn;
        bool counter_lion_ban;
        bool operator==(const Position&) const = default;
    };
    struct Entry { Position before; Move move; };
    Position position_;
    Ending ending_ = Ending::Ongoing;
    std::optional<Side> winner_;
    std::vector<Entry> history_;
    // Board の候補について、指し手一覧と着手の両方から同じ判定を使う。
    MoveError evaluate(const Move& move, Position& next) const;
    bool repeats(const Move& move, const Position& next) const;
    bool has_defence() const;
    void adjudicate();
};

} // namespace chushogi
