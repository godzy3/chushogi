#pragma once

#include "chushogi/board.hpp"

#include <iosfwd>
#include <string>
#include <string_view>

namespace chushogi {

std::string square_name(Square s);
std::optional<Square> parse_square(std::string_view text);
std::string move_text(const Move& move);
std::optional<Move> parse_move(std::string_view text);

// 平手初期局面からの棋譜。指定手数までの再生でもファイル末尾まで検証する。
bool write_record(std::ostream& out, const Game& game);
bool read_record(std::istream& in, Game& game, std::optional<std::size_t> ply = {});

} // namespace chushogi
