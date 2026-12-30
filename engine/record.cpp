#include "chushogi/record.hpp"

#include <charconv>
#include <sstream>
#include <utility>

namespace chushogi {

std::string square_name(Square s) {
    return std::to_string(s.x) + static_cast<char>('a' + s.y - 1);
}

std::optional<Square> parse_square(std::string_view text) {
    if (text.size() < 2 || text.size() > 3 || text.front() == '0') return {};
    const char* last = text.data() + text.size() - 1;
    Square s{0, text.back() - 'a' + 1};
    auto [end, error] = std::from_chars(text.data(), last, s.x);
    if (error != std::errc{} || end != last || !s.valid()) return {};
    return s;
}

std::string move_text(const Move& move) {
    std::string result = square_name(move.from) + " ";
    if (move.via) result += square_name(*move.via) + " ";
    return result + square_name(move.to) + (move.promote ? "+" : "");
}

std::optional<Move> parse_move(std::string_view text) {
    std::istringstream input{std::string(text)};
    std::string src, dst, third, extra;
    if (!(input >> src >> dst)) return {};
    std::optional<Square> via;
    if (input >> third) {
        via = parse_square(dst);
        if (!via || input >> extra) return {};
        dst = third;
    }
    const bool promote = dst.back() == '+';
    if (promote) dst.pop_back();
    const auto from = parse_square(src);
    const auto to = parse_square(dst);
    if (!from || !to) return {};
    return Move{*from, *to, via, promote};
}

namespace {
constexpr auto header = "CHUSHOGI 1";
const char* footer(Ending ending) {
    switch (ending) {
    case Ending::RoyalCapture: return "capture";
    case Ending::Checkmate: return "mate";
    case Ending::MaterialWin: return "material";
    case Ending::BareDraw: return "bare";
    case Ending::Resignation: return "resign";
    case Ending::AgreedDraw: return "draw";
    case Ending::Ongoing: return "ongoing";
    }
    return "";
}
} // namespace

bool write_record(std::ostream& out, const Game& game) {
    if (!game.standard_start()) return false;
    out << header << '\n';
    for (std::size_t i = 0; i < game.ply(); ++i) out << move_text(game.move_at(i)) << '\n';
    out << footer(game.ending()) << '\n';
    return out.good();
}

bool read_record(std::istream& in, Game& game, std::optional<std::size_t> ply) {
    Game replay;
    std::string line;
    auto next_line = [&] {
        if (!std::getline(in, line)) return false;
        if (line.ends_with('\r')) line.pop_back();
        return true;
    };
    if (!next_line() || line != header) return false;
    while (next_line()) {
        if (auto move = parse_move(line)) {
            if (!replay.play(*move)) return false;
            continue;
        }
        if (line == "resign") replay.resign();
        if (line == "draw") replay.agree_draw();
        if (line != footer(replay.ending()) || next_line() || !in.eof() || in.bad()) return false;
        if (ply) {
            if (*ply > replay.ply()) return false;
            if (replay.ending() == Ending::Resignation || replay.ending() == Ending::AgreedDraw)
                replay.undo();
            while (replay.ply() > *ply) replay.undo();
        }
        game = std::move(replay);
        return true;
    }
    return false;
}

} // namespace chushogi
