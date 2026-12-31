#include "panel.hpp"
#include "chushogi/record.hpp"
#include <rlgl.h>
#include <chrono>
#include <fstream>
#include <stdexcept>

namespace {
using namespace gui;
namespace fs = std::filesystem;

void frame(Interface& ui, const Assets& assets, const View& v, const char* output=nullptr) {
    BeginDrawing();
    ClearBackground({27,34,35,255});
    draw_scene(assets,ui.characters?ui.cast.get():nullptr,ui.match,v,ui.hover,ui.dragging,ui.inspecting,ui.motion_time);
    ui.overlay(v);
    if (output) {
        rlDrawRenderBatchActive();
        auto image = LoadImageFromScreen();
        bool saved = ExportImage(image,output);
        UnloadImage(image);
        if (!saved) throw std::runtime_error("Screenshot export failed");
    }
    EndDrawing();
}

void verify_record(Interface& ui) {
    // Keep test records separate from the player's files beside the executable.
    const auto original=ui.folder;
    const auto id=std::chrono::steady_clock::now().time_since_epoch().count();
    ui.folder=fs::current_path()/("verify-record-"+std::to_string(id));
    if (!fs::create_directory(ui.folder)) throw std::runtime_error("Cannot create test directory");
    const auto board=ui.match.game.board();
    const auto ply=ui.match.game.ply();
    if (!ply) throw std::runtime_error("Expected moves before saving a test game");
    const auto last=ui.match.game.move_at(ply-1);
    ui.save();
    ui.match.replace(Game{});
    ui.open(Dialog::Load);
    if (ui.files.size()!=1 || !ui.load(ui.files.front()) || ui.match.game.board()!=board ||
        ui.match.game.ply()!=ply || ui.match.game.move_at(ply-1)!=last || ui.match.computer)
        throw std::runtime_error("GUI record round trip failed");
    fs::remove(ui.files.front());
    fs::remove(ui.folder);
    ui.folder=original;
    ui.expires=0;
}

void verify_lan(Interface& host,const Assets& assets) {
    Interface guest(host.folder);
    const auto ip="127.0.0.1";
    auto& h=host.match;
    auto& c=guest.match;
    const View v(GetScreenWidth(),GetScreenHeight(),0,false);
    host.camera=0;
    h.replace(Game{});
    for (auto ui:{&host,&guest}) {
        ui->form.addresses={ip};
        ui->open(Dialog::Lan);
    }
    guest.form.join=true;
    guest.form.ip=ip;
    for (auto invalid:{"", "0", "65536", "1a"}) {
        guest.form.port=invalid;
        if (guest.form.number()) throw std::runtime_error("Invalid port accepted");
    }
    guest.form.port="24680";
    frame(guest,assets,v,"lan.png");
    // Render the two EOS forms without loading credentials or making a network request.
    host.form.internet=true;
    host.form.setup=online::Setup::Available;
    frame(host,assets,v,"online.png");
    host.form.join=true;
    frame(host,assets,v,"online-join.png");
    host.form={}; host.form.addresses={ip};
    if (!h.net.start(true,ip,0)) throw std::runtime_error("Loopback listener failed");
    guest.form.port=std::to_string(h.net.port());
    if (!c.net.start(false,ip,guest.form.number())) throw std::runtime_error("Loopback connect failed");
    auto wait=[&](auto ready) {
        const auto limit=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while (!ready()) {
            if (std::chrono::steady_clock::now()>limit) throw std::runtime_error("LAN UI timeout");
            host.network_tick();
            guest.network_tick();
            WaitTime(.001);
        }
    };
    wait([&]{return h.net.state()==lan::State::Approval && c.net.state()==lan::State::Waiting;});
    frame(host,assets,v,"lan-host.png");
    if (!h.net.approve()) throw std::runtime_error("Approval failed");
    host.connected();
    wait([&]{return c.net.playing();});
    if (!guest.reverse || host.reverse || c.dialog!=Dialog::None || h.dialog!=Dialog::None)
        throw std::runtime_error("LAN seat selection failed");
    host.expires=guest.expires=0;
    h.click({4,8}); h.click({4,7});
    wait([&]{return c.game.ply()==1;});
    c.animation.reset();
    frame(guest,assets,View(v.width,v.height,0,true),"lan-play.png");
    c.click({4,5}); c.click({4,6});
    wait([&]{return c.game.ply()==2;});
    h.animation.reset();
    if (!h.net.offer_draw()) throw std::runtime_error("Draw offer failed");
    wait([&]{return c.dialog==Dialog::Respond;});
    guest.dismiss();
    wait([&]{return h.net.can_act() && !c.net.offered();});
    host.open(Dialog::Disconnect);
    h.decide(true);
    wait([&]{return c.dialog==Dialog::Lost;});
    guest.dismiss();
    if (!c.net.offline() || !h.net.offline() || c.game.board()!=h.game.board() || c.game.ply()!=2)
        throw std::runtime_error("LAN game lost on disconnect");
}

void verify_computer(Interface& ui,const Assets& assets) {
    auto& m=ui.match;
    m.replace(Game{});
    const View v(GetScreenWidth(),GetScreenHeight(),0,false);
    ui.expires=0;
    ui.computer_menu();
    frame(ui,assets,v,"ai.png");
    ui.start_computer(false);
    if (ui.reverse || !m.can_act() || !m.click({4,8}) || !m.click({4,7}))
        throw std::runtime_error("AI opening failed");
    ui.network_menu();
    if (m.dialog==Dialog::Lan || !m.computer_turn() || m.can_act())
        throw std::runtime_error("AI mode conflict");
    ui.expires=0;
    m.animation.reset();
    ui.input(v);
    if (!m.thinking.active()) throw std::runtime_error("AI worker did not start");
    frame(ui,assets,v,"ai-thinking.png");
    const auto limit=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while (m.computer_turn()) {
        if (!m.poll_computer() || std::chrono::steady_clock::now()>limit)
            throw std::runtime_error("AI reply timeout");
        WaitTime(.001);
    }
    if (!m.can_act() || m.game.ply()!=2 || m.animation!=m.game.move_at(1))
        throw std::runtime_error("AI reply not animated");
    m.animation.reset();
    frame(ui,assets,v,"ai-play.png");
    ui.open(Dialog::Draw);
    frame(ui,assets,v,"ai-draw.png");
    m.decide(true);
    if (!m.can_act() || m.game.ply()!=2) throw std::runtime_error("AI accepted an opening draw");
    verify_record(ui);
    ui.computer_menu();
    ui.human=Side::White;
    ui.level=ai::Level::Long;
    frame(ui,assets,v,"ai-long.png");
    ui.start_computer(true);
    if (!ui.reverse || m.game.ply()!=2 || !m.computer_turn() || !m.poll_computer())
        throw std::runtime_error("AI resume from record failed");
    ui.expires=0;
    frame(ui,assets,View(v.width,v.height,0,ui.reverse),"ai-long-thinking.png");
    m.stop_computer();
    if (m.thinking.active() || !m.can_act()) throw std::runtime_error("AI cancellation failed");

    Board ending;
    ending.place({1,12},Piece{Side::Black,Kind::King});
    ending.place({12,1},Piece{Side::White,Kind::King});
    ending.place({3,10},Piece{Side::Black,Kind::Gold});
    ending.place({10,3},Piece{Side::White,Kind::Gold});
    Game quiet(ending);
    for (auto line : {"1l 1k","12a 12b","1k 2k","12b 11b","2k 2l","11b 11a",
                      "2l 1l","11a 12a","1l 2k","12a 11b","2k 2l"})
        if (!quiet.play(parse_move(line).value())) throw std::runtime_error("Invalid endgame");
    m.replace(std::move(quiet));
    ui.human=Side::Black;
    ui.level=ai::Level::Easy;
    ui.start_computer(true);
    ui.expires=0;
    const auto timeout=GetTime()+3;
    while (m.computer_turn()) {
        if (!m.poll_computer() || GetTime()>timeout) throw std::runtime_error("Endgame reply failed");
        WaitTime(.001);
    }
    m.animation.reset();
    ui.input(v);
    if (m.dialog!=Dialog::Respond) throw std::runtime_error("Missing AI draw offer");
    frame(ui,assets,v,"ai-offer.png");
    ui.dismiss();
    if (!m.can_act() || m.game.ply()!=12) throw std::runtime_error("Could not decline AI offer");
}

void verify(Interface& ui, const Assets& assets) {
    if (assets.texture_count()!=47) throw std::runtime_error("Unexpected texture count");
    if (!ui.cast) throw std::runtime_error("Missing characters");
    int generated=0;
    std::size_t loaded=0;
    for (int i=0;i<ui.cast->count();++i) {
        auto kind=ui.cast->kind(i);
        if (ui.cast->index(kind)!=i) throw std::runtime_error("Duplicate gallery entry");
        generated+=ui.cast->generated(kind);
        loaded+=ui.cast->motions(kind).size();
    }
    if (loaded!=catalog().size()) throw std::runtime_error("Incomplete animation collection");
    if (generated!=13 || ui.cast->count()!=30) throw std::runtime_error("Wrong gallery inventory");
    for (int i=0;i<int(Kind::Count);++i) {
        auto kind=static_cast<Kind>(i);
        if (!ui.cast->has(kind) || std::string_view(piece_name(ui.cast->kind(ui.cast->index(kind))))!=piece_name(kind))
            throw std::runtime_error("Wrong character assigned");
    }
    for (bool field : {false,true}) for (int mode=0;mode<3;++mode) for (bool reversed : {false,true}) {
        ui.characters=field;
        ui.camera=mode;
        ui.reverse=reversed;
        View view(GetScreenWidth(),GetScreenHeight(),mode,reversed,field);
        frame(ui,assets,view);
        for (int y=1;y<=12;++y) for (int x=1;x<=12;++x) {
            Square s{x,y};
            if (view.pick(view.screen(center(s)))!=s) throw std::runtime_error("Camera picking failed");
        }
    }
    auto& m=ui.match;
    ui.characters=ui.reverse=false;
    ui.camera=0;
    View v(GetScreenWidth(),GetScreenHeight(),0,false);
    frame(ui,assets,v,"preview.png");
    ui.characters=true;
    View field(v.width,v.height,0,false,true);
    frame(ui,assets,field,"characters.png");
    m.click({6,10});
    frame(ui,assets,field,"character-selected.png");
    m.cancel();
    ui.open(Dialog::Gallery);
    frame(ui,assets,field,"gallery.png");
    ui.playback={2,15,true};
    frame(ui,assets,field,"attack.png");
    ui.page=ui.cast->index(Kind::WhiteHorse);
    ui.playback={2,8,true};
    frame(ui,assets,field,"run.png");
    ui.page=ui.cast->index(Kind::GoBetween);
    ui.playback={1,11,true};
    frame(ui,assets,field,"walk.png");
    ui.playback={};
    ui.page=ui.cast->index(Kind::Lion);
    frame(ui,assets,field,"lion.png");
    ui.page=ui.cast->index(Kind::Phoenix);
    frame(ui,assets,field,"phoenix.png");
    m.cancel();
    Board duel;
    duel.place({6,7},Piece{Side::Black,Kind::Pawn});
    duel.place({6,6},Piece{Side::White,Kind::Pawn});
    m.replace(Game(duel));
    if (!m.click({6,7}) || !m.click({6,6}) || !m.animation || !m.captured[0])
        throw std::runtime_error("Pawn capture playback failed");
    m.progress=.49f;
    frame(ui,assets,field,"capture.png");
    m.undo();
    if (m.animation || m.game.board()!=duel) throw std::runtime_error("Animation undo failed");
    m.replace(Game{});
    ui.characters=false;
    m.click({6,10});
    frame(ui,assets,v,"selected.png");
    m.cancel();
    for (auto s : {"4h 4g","4e 4f","4g 4f","1d 1e","4f 4e","1e 1f"}) {
        if (!m.game.play(parse_move(s).value())) throw std::runtime_error("Invalid opening");
    }
    m.click({4,5}); m.click({4,4});
    if (m.dialog != Dialog::Promote) throw std::runtime_error("Promotion choice missing");
    frame(ui,assets,v,"choice.png");
    m.decide(true);
    if (m.game.ply()!=7 || !m.game.move_at(6).promote) throw std::runtime_error("Promotion failed");
    verify_record(ui);
    frame(ui,assets,v,"promoted.png");
    ui.characters=true;
    frame(ui,assets,field,"character-promoted.png");
    ui.characters=false;
    ui.camera=2;
    ui.reverse=true;
    frame(ui,assets,View(v.width,v.height,2,true),"legacy.png");
    ui.characters=true;
    frame(ui,assets,View(v.width,v.height,2,true,true),"character-reverse.png");
    ui.characters=false;
    ui.reverse=false;
    ui.camera=1;
    Board samples;
    for (int i=0; i<21; ++i) {
        Kind kind=static_cast<Kind>(i);
        Square pos{2+i%10,2+3*(i/10)};
        samples.place(pos,Piece{Side::Black,kind});
        if (auto promoted=promotion_of(kind)) {
            if (model_index(*promoted)!=i) throw std::runtime_error("Wrong promoted model");
            samples.place({pos.x,pos.y+1},Piece{Side::Black,*promoted});
        }
    }
    m.replace(Game(samples));
    frame(ui,assets,View(v.width,v.height,1,false),"models.png");
    ui.characters=true;
    ui.camera=0;
    frame(ui,assets,View(v.width,v.height,0,false,true),"cast.png");
    ui.characters=false;
    ui.camera=1;
    ui.open(Dialog::Help);
    frame(ui,assets,View(v.width,v.height,1,false),"help.png");
    verify_lan(ui,assets);
    verify_computer(ui,assets);
}
} // namespace

int main(int argc,char** argv) {
    const bool capture = argc==2 && std::string_view(argv[1])=="--verify";
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_ALWAYS_RUN | (capture? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(1280,840,"中将棋  |  CHU SHOGI");
    if (!IsWindowReady()) return 1;
    SetWindowMinSize(960,640);
    SetExitKey(KEY_NULL);
    const fs::path folder=GetApplicationDirectory();
    int status = 0;
    try {
        Assets assets(folder / "DATA/NORMAL");
        Interface ui(folder);
        if (capture) verify(ui,assets);
        else {
            const int monitor = GetCurrentMonitor();
            const int w=GetMonitorWidth(monitor), h=GetMonitorHeight(monitor);
            if (h<930 || w<1300) {
                const int height=std::clamp(h-92,640,840);
                const int width=std::clamp(height*32/21,960,std::max(960,w-32));
                SetWindowSize(width,height);
                SetWindowPosition((w-width)/2,std::max(30,(h-height)/2));
            }
            SetTargetFPS(60);
            while (!ui.exit) {
                ui.network_tick();
                if (WindowShouldClose()) {
                    if (ui.match.dialog==Dialog::Lan) ui.dismiss();
                    if (!ui.match.has_record() && ui.match.net.offline()) break;
                    ui.open(Dialog::Quit);
                }
                if (IsWindowMinimized()) { WaitTime(0.1); PollInputEvents(); continue; }
                View v(GetScreenWidth(),GetScreenHeight(),ui.camera,ui.reverse,ui.characters);
                ui.input(v);
                frame(ui,assets,v);
            }
        }
    } catch (const std::exception& e) {
        std::ofstream(folder / "chushogi-error.log") << e.what();
        if (!capture) {
            SetTargetFPS(30);
            while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
                BeginDrawing();
                ClearBackground({18,34,42,255});
                DrawText("Could not open the game",42,60,30,RAYWHITE);
                DrawText(e.what(),42,124,19,ORANGE);
                EndDrawing();
            }
        }
        status=2;
    }
    CloseWindow();
    return status;
}
