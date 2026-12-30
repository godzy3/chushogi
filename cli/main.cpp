#include "chushogi/board.hpp"

#include <charconv>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

namespace {
using namespace chushogi;

struct Label { const char* kanji; const char* ascii; };
constexpr Label labels[] = {
    {"歩","P "}, {"仲","GB"}, {"銅","C "}, {"銀","S "}, {"金","G "},
    {"豹","FL"}, {"虎","BT"}, {"麒","Kr"}, {"鳳","Ph"}, {"香","L "},
    {"反","RC"}, {"竪","VM"}, {"横","SM"}, {"角","B "}, {"飛","R "},
    {"馬","DH"}, {"龍","DK"}, {"奔","Q "}, {"獅","Ln"}, {"酔","DE"}, {"玉","K "},
    {"と","+P"}, {"酔","DE"}, {"横","SM"}, {"竪","VM"}, {"飛","R "},
    {"角","B "}, {"鹿","FS"}, {"獅","Ln"}, {"奔","Q "}, {"駒","WH"},
    {"鯨","W "}, {"牛","FO"}, {"猪","FB"}, {"馬","DH"}, {"龍","DK"},
    {"鷹","HF"}, {"鷲","SE"}, {"太","CP"}
};
static_assert(std::size(labels) == static_cast<std::size_t>(Kind::Count));

void display(const Game& game, bool ascii) {
    std::cout << "\n   ";
    for (int x = 1; x <= board_size; ++x) std::cout << std::setw(3) << x << ' ';
    std::cout << '\n';
    for (int y = 1; y <= board_size; ++y) {
        std::cout << ' ' << static_cast<char>('a' + y - 1) << ' ';
        for (int x = 1; x <= board_size; ++x) {
            const auto piece = game.board().at({x, y});
            if (!piece) {
                std::cout << "  . ";
                continue;
            }
            const auto label = labels[static_cast<std::size_t>(piece->kind)];
            std::cout << (piece->side == Side::Black ? '+' : '-')
                      << (ascii ? label.ascii : label.kanji) << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "Ply " << game.ply() << " | "
              << (game.turn() == Side::Black ? "Black (+)" : "White (-)") << " to move\n";
}

std::optional<Square> parse_square(std::string_view text) {
    if (text.size() < 2 || text.size() > 3 || text.front() == '0') return {};
    const char* last = text.data() + text.size() - 1;
    Square s{0, text.back() - 'a' + 1};
    auto [end, error] = std::from_chars(text.data(), last, s.x);
    if (error != std::errc{} || end != last || !s.valid()) return {};
    return s;
}

std::string name(Square s) {
    return std::to_string(s.x) + static_cast<char>('a' + s.y - 1);
}

void help() {
    std::cout << "Chu Shogi | Phase 1 | movement only, no promotion or adjudication\n"
                 "  moves 6j       list destinations (via>to for two steps)\n"
                 "  4h 4g          move from to\n"
                 "  from via to    two steps, use from == to to return\n"
                 "  board | undo | new | help | quit\n";
}
} // namespace

int main(int argc, char** argv) {
    const bool ascii = argc == 2 && std::string_view(argv[1]) == "--ascii";
    if (argc > 1 && !ascii) {
        std::cerr << "Usage: chushogi_cli [--ascii]\n";
        return 2;
    }
    Game game;
    help();
    display(game, ascii);
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::vector<std::string> words;
        for (std::string word; in >> word;) words.push_back(word);
        if (words.empty()) continue;
        const auto& cmd = words.front();
        if (words.size() == 1) {
            if (cmd == "quit" || cmd == "exit") break;
            if (cmd == "help") { help(); continue; }
            if (cmd == "new") game = Game{};
            else if (cmd == "undo") {
                if (!game.undo()) { std::cout << "Nothing to undo.\n"; continue; }
            } else if (cmd != "board") {
                std::cout << "Unknown command. Type help.\n";
                continue;
            }
        } else if (words.size() == 2 && cmd == "moves") {
            auto from = parse_square(words[1]);
            if (!from) { std::cout << "Invalid square.\n"; continue; }
            auto moves = game.moves_from(*from);
            std::cout << "Moves (" << moves.size() << ")";
            for (auto move : moves) {
                std::cout << ' ';
                if (move.via) std::cout << name(*move.via) << '>';
                std::cout << name(move.to);
            }
            std::cout << '\n';
            continue;
        } else if (words.size() <= 3) {
            auto from = parse_square(cmd);
            auto to = parse_square(words.back());
            auto via = words.size() == 3 ? parse_square(words[1]) : std::nullopt;
            if (!from || !to || (words.size() == 3 && !via)) {
                std::cout << "Invalid square.\n";
                continue;
            }
            if (!game.play({*from, *to, via})) {
                std::cout << "Invalid move.\n";
                continue;
            }
        } else {
            std::cout << "Too many arguments.\n";
            continue;
        }
        display(game, ascii);
    }
}
