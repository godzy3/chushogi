#include "chushogi/record.hpp"
#include "chushogi/ai.hpp"

#include <charconv>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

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

void status(const Game& game) {
    std::cout << "Ply " << game.ply() << " | ";
    if (game.ending() == Ending::BareDraw) {
        std::cout << "Draw: bare royals.\n";
    } else if (game.ending() == Ending::AgreedDraw) {
        std::cout << "Draw by agreement.\n";
    } else if (auto winner = game.winner()) {
        std::cout << (*winner == Side::Black ? "Black" : "White") << " wins by ";
        switch (game.ending()) {
        case Ending::Checkmate: std::cout << "checkmate"; break;
        case Ending::MaterialWin: std::cout << "material"; break;
        case Ending::RoyalCapture: std::cout << "royal capture"; break;
        default: std::cout << "resignation"; break;
        }
        std::cout << ".\n";
    } else {
        std::cout << (game.turn() == Side::Black ? "Black (+)" : "White (-)") << " to move\n";
    }
}

void print_board(const std::string& board) {
#ifdef _WIN32
    // A console interprets narrow output using its active code page. Write
    // Unicode directly there, leaving redirected streams in UTF-8.
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(output, &mode)) {
        std::wstring wide(board.size(), L'\0');
        const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            board.data(), static_cast<int>(board.size()), wide.data(), static_cast<int>(wide.size()));
        if (length > 0) {
            std::cout.flush();
            DWORD written;
            if (!WriteConsoleW(output, wide.data(), length, &written, nullptr) ||
                written != static_cast<DWORD>(length)) {
                std::cout.setstate(std::ios::badbit);
            }
            return;
        }
    }
#endif
    std::cout << board;
}

void display(const Game& game, bool ascii) {
    std::ostringstream board;
    board << "\n   ";
    for (int x = 1; x <= board_size; ++x) board << std::setw(3) << x << "  ";
    board << '\n';
    for (int y = 1; y <= board_size; ++y) {
        board << ' ' << static_cast<char>('a' + y - 1) << ' ';
        for (int x = 1; x <= board_size; ++x) {
            const auto piece = game.board().at({x, y});
            if (!piece) {
                board << "  .  ";
                continue;
            }
            const auto label = labels[static_cast<std::size_t>(piece->kind)];
            board << (piece->side == Side::Black ? '+' : '-')
                  << (ascii ? label.ascii : label.kanji)
                  << (piece->kind >= Kind::Tokin ? "* " : "  ");
        }
        board << '\n';
    }
    print_board(board.str());
    status(game);
}

const char* explain(MoveError error) {
    switch (error) {
    case MoveError::Finished: return "Game over. Use undo or new.";
    case MoveError::Promotion: return "Promotion not allowed.";
    case MoveError::ProtectedLion: return "Protected lion.";
    case MoveError::CounterLion: return "Counter-capture of a lion is forbidden this turn.";
    case MoveError::Repetition: return "Fourth occurrence. Choose another move.";
    default: return "Invalid move.";
    }
}

bool record_command(Game& game, const std::vector<std::string>& words) {
    const auto& cmd = words.front();
    if (words.size() != (cmd == "replay" ? 3u : 2u)) {
        std::cout << "Usage: save NAME | load NAME | replay NAME PLY\n";
        return false;
    }
    auto& slot = words[1];
    if (slot.size() > 48 || slot.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos) {
        std::cout << "Invalid record name.\n";
        return false;
    }
    auto path = "chushogi-" + slot + ".csk";
    if (cmd == "save") {
        std::ostringstream out;
        if (!write_record(out, game)) {
            std::cout << "Cannot serialize this game.\n";
            return false;
        }
        auto text = out.str();
        // Exclusive create: never overwrite an existing game.
        std::FILE* file = nullptr;
#ifdef _MSC_VER
        fopen_s(&file, path.c_str(), "wbx");
#else
        file = std::fopen(path.c_str(), "wbx");
#endif
        if (!file) {
            std::cout << "Cannot create record. Choose a new name.\n";
            return false;
        }
        auto count = std::fwrite(text.data(), 1, text.size(), file);
        if (std::fclose(file) != 0 || count != text.size()) std::cout << "Write failed.\n";
        else std::cout << "Saved " << path << '\n';
        return false;
    }
    std::optional<std::size_t> ply;
    if (cmd == "replay") {
        const auto& number = words[2];
        const auto end = number.data() + number.size();
        auto [ptr, ec] = std::from_chars(number.data(), end, ply.emplace());
        if (ec != std::errc{} || ptr != end) {
            std::cout << "Invalid ply.\n";
            return false;
        }
    }
    std::ifstream input(path, std::ios::binary);
    if (!input || !read_record(input, game, ply)) {
        std::cout << "Cannot read record or requested ply.\n";
        return false;
    }
    return true;
}

void help() {
    std::cout << "Chu Shogi | Phase 7\n"
                 "  + Black | - White | * promoted piece\n"
                 "  moves 6j       list destinations (via>to for two steps)\n"
                 "  4h 4g          move from to\n"
                 "  from via to    two steps, use from == to to return\n"
                 "  4e 4d+         promote (omit + to decline)\n"
                 "  history | save NAME | load NAME | replay NAME PLY\n"
                 "  ai black|white [easy|normal|deep|long] (computer side) | ai off\n"
                 "  resign | draw (then accept or decline)\n"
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
    std::optional<ai::Opponent> computer;
    bool draw_pending = false;
    help();
    display(game, ascii);
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::vector<std::string> words;
        for (std::string word; in >> word;) words.push_back(word);
        if (words.empty()) continue;
        const auto& cmd = words.front();
        if (words.size() == 1 && (cmd == "quit" || cmd == "exit")) break;
        if (draw_pending) {
            if (words.size() != 1 || (cmd != "accept" && cmd != "decline")) {
                std::cout << (computer ? "AI offers a draw. Type accept or decline.\n" : "Opponent: accept or decline?\n");
                continue;
            }
            draw_pending = false;
            if (cmd == "accept") game.agree_draw();
            status(game);
            continue;
        }
        if (cmd == "ai") {
            if (words.size() == 2 && words[1] == "off") {
                computer.reset();
                std::cout << "AI off.\n";
                continue;
            }
            if ((words.size() != 2 && words.size() != 3) || (words[1] != "black" && words[1] != "white") ||
                (words.size() == 3 && words[2] != "easy" && words[2] != "normal" &&
                 words[2] != "deep" && words[2] != "long")) {
                std::cout << "Usage: ai black|white [easy|normal|deep|long] | ai off\n";
                continue;
            }
            if (game.ending() != Ending::Ongoing) { status(game); continue; }
            auto side = words[1] == "black" ? Side::Black : Side::White;
            auto level = words.size() == 3 ? words[2] : "normal";
            auto start = computer && computer->side == side ? computer->start : game.ply();
            const auto next = computer && computer->side == side ? computer->next_offer : 0;
            computer = ai::Opponent{side, level == "easy" ? ai::Level::Easy :
                level == "deep" ? ai::Level::Deep :
                level == "long" ? ai::Level::Long : ai::Level::Normal, start, next};
            std::cout << "AI plays " << words[1] << " (" << level << ").\n";
        } else if (cmd == "save" || cmd == "load" || cmd == "replay") {
            if (!record_command(game, words)) continue;
            computer.reset();
        } else if (words.size() == 1) {
            if (cmd == "help") { help(); continue; }
            if (cmd == "history") {
                for (std::size_t i = 0; i < game.ply(); ++i)
                    std::cout << i + 1 << ". " << move_text(game.move_at(i)) << '\n';
                status(game);
                continue;
            }
            if (cmd == "resign") { game.resign(); status(game); continue; }
            if (cmd == "draw") {
                if (computer) {
                    if (game.ending() == Ending::Ongoing) {
                        if (computer->accepts_draw(game)) {
                            game.agree_draw();
                            std::cout << "AI accepts the draw.\n";
                        } else std::cout << "AI declines the draw.\n";
                    }
                    status(game);
                    continue;
                }
                draw_pending = game.ending() == Ending::Ongoing;
                if (draw_pending) std::cout << "Opponent: accept or decline?\n";
                else status(game);
                continue;
            }
            if (cmd == "new") { game = Game{}; computer.reset(); }
            else if (cmd == "undo") {
                if (!(computer ? computer->undo(game) : game.undo())) { std::cout << "Nothing to undo.\n"; continue; }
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
                if (move.via) std::cout << square_name(*move.via) << '>';
                std::cout << square_name(move.to) << (move.promote ? "+" : "");
            }
            std::cout << '\n';
            continue;
        } else if (words.size() <= 3) {
            auto move = parse_move(line);
            if (!move) {
                std::cout << "Invalid square.\n";
                continue;
            }
            if (auto error = game.try_play(*move); error != MoveError::None) {
                std::cout << explain(error) << '\n';
                continue;
            }
        } else {
            std::cout << "Too many arguments.\n";
            continue;
        }
        if (computer && computer->to_move(game)) {
            auto reply = ai::search(game, ai::limits(computer->level));
            if (reply.move && game.play(*reply.move)) {
                draw_pending = computer->offer_after_move(game);
                std::cout << "AI move " << move_text(*reply.move)
                          << " (depth " << reply.depth << ", nodes " << reply.nodes << ")\n";
            } else {
                computer.reset();
                std::cout << "No AI move available. AI off.\n";
            }
        }
        display(game, ascii);
        if (draw_pending) std::cout << "AI offers a draw. Type accept or decline.\n";
    }
}
