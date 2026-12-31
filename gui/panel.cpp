#include "panel.hpp"
#include "canvas.hpp"
#include "chushogi/record.hpp"
#include "charset.hpp"
#include <raymath.h>
#include <cmath>
#include <ctime>
#include <fstream>
#include <set>

namespace gui {
namespace fs = std::filesystem;
namespace {
Font font() {
    std::set<int> codes;
    for (int i=32; i<=126; ++i) codes.insert(i);
    for (const char* p = charset; *p;) {
        int count = 0;
        codes.insert(GetCodepointNext(p,&count));
        p += count;
    }
    std::vector<int> chars(codes.begin(),codes.end());
    for (auto path : {"C:/Windows/Fonts/yumindb.ttf","C:/Windows/Fonts/yumin.ttf"}) {
        if (!FileExists(path)) continue;
        auto f = LoadFontEx(path,44,chars.data(),static_cast<int>(chars.size()));
        if (f.texture.id && f.texture.id != GetFontDefault().texture.id) {
            SetTextureFilter(f.texture,TEXTURE_FILTER_BILINEAR);
            return f;
        }
    }
    throw std::runtime_error("Japanese font missing (Yu Mincho)");
}

std::string description(Move m) {
    std::string value = square_name(m.from) + "  >  ";
    if (m.via) value += square_name(*m.via)+"  >  ";
    return value+square_name(m.to)+(m.promote?"  成":"");
}

std::string result(const Game& game) {
    std::string winner = game.winner() == Side::Black ? "先手" : "後手";
    switch (game.ending()) {
        case Ending::Ongoing: return game.turn() == Side::Black ? "先手の番" : "後手の番";
        case Ending::Checkmate: return winner+"勝ち　詰み";
        case Ending::RoyalCapture: return winner+"勝ち　捕獲";
        case Ending::Resignation: return winner+"勝ち　投了";
        case Ending::MaterialWin: return winner+"勝ち　駒枯れ";
        default: return "持将棋";
    }
}

void crest(const Canvas& c,float a,float b) {
    c.ring(a,b,23,gold,1.4f);
    for (int i=0;i<5;++i) {
        float theta = i*PI*.4f;
        float x=std::sin(theta), y=-std::cos(theta);
        c.circle(a+x*10.7f,b+y*10.7f,7.6f,gold);
        c.stroke(a+x*5,b+y*5,a+x*12,b+y*12,ink,1.15f);
    }
    c.circle(a,b,5.7f,ink);
    c.circle(a,b,3.8f,gold);
}

void diagram(const Canvas& c, Piece piece) {
    // Derive the miniature from the same move generator used on the board.
    Board empty;
    empty.place({6,6},piece);
    auto moves = empty.moves_from({6,6});
    constexpr float step=18, cx=253, cy=285;
    for (int n=-2;n<=2;++n) {
        float t = step*n;
        c.stroke(cx-45,cy+t-9,cx+45,cy+t-9,line);
        c.stroke(cx+t-9,cy-45,cx+t-9,cy+45,line);
    }
    c.stroke(cx+45,cy-45,cx+45,cy+45,line);
    c.stroke(cx-45,cy+45,cx+45,cy+45,line);
    c.tile(cx,cy,6,gold,piece.side == Side::Black);
    for (auto move : moves) {
        if (move.via) continue;
        float dx=float(move.to.x-6),dy=float(move.to.y-6);
        float d = std::max(std::abs(dx),std::abs(dy));
        if (d<=2) c.circle(cx+dx*step,cy+dy*step,3,gold);
        if (d==3) {
            c.stroke(cx+dx*3,cy+dy*3,cx+dx*12,cy+dy*12,gold,1.5f);
            c.circle(cx+dx*12,cy+dy*12,4,gold);
        }
    }
}

void move_row(const Canvas& c,const Game& game,std::size_t i,float y) {
    c.text(std::to_string(i+1),54,y,17,subdued,1);
    c.tile(78,y,6,i%2?subdued:gold,i%2==0);
    c.text(description(game.move_at(i)),100,y,19);
}
} // namespace

Interface::Interface(fs::path directory) : face(font()), folder(std::move(directory)) {
    try {
        cast=std::make_unique<Characters>(folder/"DATA/CHAR");
    } catch (const std::exception& e) {
        std::ofstream(folder/"chushogi-character-error.log") << e.what();
    }
}
Interface::~Interface() { UnloadFont(face); }

void Interface::notify(std::string text) {
    notice = std::move(text);
    expires = GetTime()+2.7;
}
void Interface::open(Dialog d) {
    auto focus=match.selected ? match.selected : hover;
    auto piece=focus ? match.game.board().at(*focus) : std::nullopt;
    match.cancel();
    pressed.reset();
    dragging = false;
    match.dialog = d;
    page = 0;
    if (d==Dialog::Gallery) {
        page=cast->index(piece ? piece->kind : Kind::Pawn);
        playback={};
        angle=.45f;
    }
    if (d == Dialog::History && match.game.ply()) page = int((match.game.ply()-1)/10);
    if (d == Dialog::Load) {
        files.clear();
        std::error_code ec;
        for (fs::directory_iterator it(folder,ec); !ec && it!=fs::directory_iterator{}; it.increment(ec)) {
            const auto& p = it->path();
            if (p.extension()!=".csk" || it->is_symlink(ec) || !it->is_regular_file(ec)) continue;
            auto name = p.stem().u8string();
            if (name.starts_with(u8"chushogi-") && name.size()>9 && name.size()<=57 &&
                name.find_first_not_of(u8"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")==name.npos)
                files.push_back(p);
        }
        std::sort(files.rbegin(),files.rend());
    }
}
void Interface::save() {
    auto now = std::time(nullptr);
    std::tm time{};
#ifdef _MSC_VER
    localtime_s(&time,&now);
#else
    localtime_r(&now,&time);
#endif
    char stamp[32];
    std::strftime(stamp,sizeof stamp,"%Y%m%d-%H%M%S",&time);
    std::string base = std::string("chushogi-")+stamp;
    auto path = folder/(base+".csk");
    for (int n=1;fs::exists(path);++n) path = folder/(base+"-"+std::to_string(n)+".csk");
    std::ofstream out(path);
    bool ok = write_record(out,match.game);
    out.close();
    notify(ok && out ? "棋譜を保存しました" : "保存できませんでした");
}
bool Interface::load(const fs::path& path) {
    if (!match.net.offline()) return false;
    std::ifstream in(path);
    Game g;
    if (!read_record(in,g)) return false;
    match.replace(std::move(g));
    notify("棋譜を読み込みました");
    return true;
}

void Interface::input(const View& v) {
    auto& m = match;
    dialog_at_press = m.dialog != Dialog::None;
    if (characters && !dialog_at_press) motion_time=std::fmod(motion_time+GetFrameTime(),3600.f);
    if (m.animation) {
        float duration=m.animation->via || m.animation->promote ? .39f : .21f;
        if (characters) {
            duration=m.captured[0] || m.captured[1] ? .90f : .56f;
            if (m.animation->via) duration*=1.36f;
        }
        m.progress+=GetFrameTime()/duration;
        if (!dialog_at_press && IsKeyPressed(KEY_SPACE)) m.progress=1;
        if (m.progress>=1) m.animation.reset();
    }
    hover.reset();
    inspecting = false;
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (m.dialog != Dialog::None || m.selected) dismiss();
        else open(Dialog::Quit);
        return;
    }
    if (m.dialog==Dialog::Gallery) {
        const auto& clips=cast->motions(cast->kind(page));
        if (!clips.empty()) playback.tick(GetFrameTime(),clips.at(playback.index).last);
    }
    if (m.dialog==Dialog::Lan && !form.internet && m.net.offline()) form.input();
    if (m.dialog != Dialog::None) return;
    if (IsKeyPressed(KEY_O)) {network_menu(true);return;}
    if (IsKeyPressed(KEY_N)) {network_menu();return;}
    if (IsKeyPressed(KEY_A) && m.net.offline()) {computer_menu();return;}
    if (IsKeyPressed(KEY_F1)) {open(Dialog::Help);return;}
    if (IsKeyPressed(KEY_G) && cast) {hover=v.pick(GetMousePosition());open(Dialog::Gallery);return;}
    if (IsKeyPressed(KEY_TAB)) reverse = !reverse;
    if (IsKeyPressed(KEY_C) && cast) characters=!characters;
    if (IsKeyPressed(KEY_V)) camera=(camera+1)%3;
    if (m.net.offline() && IsKeyPressed(KEY_U)) {m.undo();pressed.reset();dragging=false;}
    if (IsKeyPressed(KEY_S)) save();
    if (m.net.offline() && IsKeyPressed(KEY_L)) {open(Dialog::Load);return;}
    if (!m.poll_computer()) notify("指し手がなく AI を解除しました");
    if (m.dialog==Dialog::Respond) {
        accept_after=GetTime()+.3;
        return;
    }
    const auto cursor = GetMousePosition();
    hover = v.pick(cursor);
    if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
        pressed.reset();
        dragging=false;
        m.cancel();
    }
    inspecting = hover && IsMouseButtonDown(MOUSE_RIGHT_BUTTON);
    if (inspecting || m.animation || !m.can_act()) return;
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && cursor.x<v.width-v.panel) {
        if (!hover) { m.cancel(); return; }
        auto p = m.game.board().at(*hover);
        if (p && p->side == m.game.turn() && !m.via && m.game.ending() == Ending::Ongoing) {
            pressed = hover;
            origin = cursor;
            return;
        }
        if (!m.click(*hover) && m.selected) notify("その位置には指せません");
    }
    if (pressed && !dragging && Vector2Distance(cursor,origin)>6*v.scale) {
        dragging=true;
        if (m.selected!=pressed) m.click(*pressed);
    }
    if (pressed && !IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        if (hover && (!dragging || hover!=pressed)) {
            if (!m.click(*hover)) notify("その位置には指せません");
        }
        pressed.reset();
        dragging=false;
    }
}

void Interface::overlay(const View& v) {
    auto& m=match;
    const auto& game=m.game;
    float k=v.scale;
    const bool active = m.dialog==Dialog::None;
    const float left=float(v.width-v.panel);
    Canvas c{face,left,(v.height-840*k)/2,k,active};
    Canvas board{face,0,0,k,false};
    for (int i=1;i<=12;++i) {
        auto p = v.screen(center({i,reverse?13:0}));
        auto q = v.screen(center({reverse?0:13,i}));
        auto edge = v.screen(center({i,reverse?12:1}));
        auto right = v.screen(center({reverse?1:12,i}));
        auto a = Vector2Lerp(edge,p,characters?1.27f:.84f), b=Vector2Lerp(right,q,.84f);
        Color brown=characters?paper:Color{92,57,25,215};
        board.text(std::to_string(i),a.x/k,a.y/k,16,brown,.5f);
        board.text(std::string(1,char('a'+i-1)),b.x/k,b.y/k,17,brown,.5f);
    }
    if (characters) {
        for (int y=1;y<=12;++y) for (int x=1;x<=12;++x) {
            const Square s{x,y};
            const auto p=game.board().at(s);
            if (!p || !cast->has(p->kind) || m.via==s || (m.animation && m.animation->to==s) ||
                (s==m.selected && (dragging || m.via))) continue;
            auto at=center(s);
            at.z+=(reverse?-1:1)*pitch*.323f;
            auto pos=v.screen(at);
            at.x+=pitch;
            float size=std::clamp((v.screen(at).x-pos.x)/k*.69f,30.f,40.f);
            float cx=pos.x/k,cy=pos.y/k;
            const bool black=p->side==Side::Black;
            auto fill=black?Color{12,40,46,246}:Color{95,28,24,246};
            DrawRectangleRounded(board.rect(cx-size/2,cy-8,size,16),.28f,4,fill);
            board.text(piece_name(p->kind),cx,cy,15,p->kind>=Kind::Tokin?gold:paper,.5f,0);
        }
    }
    if (inspecting && hover) arrows(game.board(),v,*hover,false);
    else if (m.selected && !m.via && !dragging) arrows(game.board(),v,*m.selected,true);

    DrawRectangle(v.width-v.panel,0,v.panel,v.height,ink);
    DrawRectangle(v.width-v.panel,0,2,v.height,gold);
    crest(c,53,57);
    c.text("中将棋",96,48,40,paper,0,7);
    c.text("CHU SHOGI",99,81,13,gold,0,5);
    bool help = c.hot(c.rect(269,35,38,38));
    c.ring(288,54,14,help?gold:subdued,1.2f);
    c.text("?",288,54,22,help?gold:paper,.5f);
    if (help && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) open(Dialog::Help);
    for (int y : {112,185,388,547}) c.stroke(28,float(y),302,float(y),line);
    c.tile(43,149,12,gold,game.turn()==Side::Black);
    const bool vs_ai=m.computer && game.ending()==Ending::Ongoing;
    c.text(vs_ai?(m.computer_turn()?"AI 思考中":"あなたの番"):result(game),66,149,
           game.ending()==Ending::Ongoing?27.f:20.f);
    c.text(std::to_string(game.ply())+" 手",302,149,20,gold,1);

    auto square = m.selected ? m.selected : hover;
    auto piece = square ? game.board().at(*square) : std::nullopt;
    auto preview = piece.value_or(Piece{Side::Black,Kind::Lion});
    c.text(m.selected?"選択中":piece?"盤上の駒":"駒の案内",29,221,17,gold);
    c.text(piece_name(preview.kind),28,268,34,paper,0,3);
    if (piece) c.text(square_name(*square)+(piece->side==Side::Black?"   先手":"   後手"),30,307,19,subdued);
    else c.text("二段移動・居食い",30,307,17,subdued);
    if (reverse) preview.side=opposite(preview.side);
    diagram(c,preview);
    std::string hint="駒を選んで移動先を指定";
    if (game.ending()!=Ending::Ongoing) hint = m.net.playing()?"終局　棋譜を保存できます":"終局　新しい対局を始められます";
    else if (m.computer_turn() && m.computer->level==ai::Level::Long && m.thinking.active()) {
        const auto cap=std::chrono::duration_cast<std::chrono::seconds>(ai::limits(ai::Level::Long).time);
        const auto elapsed=std::min(cap,m.thinking.elapsed());
        hint="長考中　"+std::to_string(elapsed.count())+" 秒 / "+std::to_string(cap.count())+" 秒";
    }
    else if (m.computer_turn()) hint="AI が次の一手を読んでいます";
    else if (m.net.interrupted()) hint="再接続を試みています";
    else if (m.net.pending()) hint="相手の確認を待っています";
    else if (m.net.offered()) hint="持将棋の返答を待っています";
    else if (m.net.playing() && !m.net.can_act()) hint="相手の手を待っています";
    else if (inspecting) hint = piece ? "緑は味方、赤は相手の利き" : "緑は先手、赤は後手の利き";
    else if (m.via) hint="二歩目を選択。同じ升で確定";
    else if (m.selected) hint=m.choices.empty()?"この駒は動けません":"移動先を選択　右クリックで解除";
    else if (piece) {
        if (auto promotion=promotion_of(preview.kind)) hint=std::string("成り先　")+piece_name(*promotion);
        else hint="右クリックで利きを表示";
    }
    c.text(hint,29,357,17,subdued);
    c.text("棋 譜",29,420,20,gold);
    bool history = c.hot(c.rect(224,400,80,40));
    c.text("一覧  >",301,420,17,history?gold:paper,1);
    if (history && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) open(Dialog::History);
    if (game.ply()==0) {
        c.tile(43,484,8,subdued);
        c.text("平手　初期局面",66,484,20,subdued);
    }
    const auto start = game.ply()>3?game.ply()-3:0;
    for (auto i=start;i<game.ply();++i) move_row(c,game,i,458+30.f*(i-start));
    const bool local=m.net.offline();
    if (m.net.playing()) {
        c.text(std::string(m.net.internet()?"ネット ":"LAN  ")+(m.net.side()==Side::Black?"先手":"後手"),29,579,18,gold);
        c.text(game.ending()!=Ending::Ongoing?"終局":m.net.can_act()?"自分の番":"待機中",173,579,18,paper,.5f);
        if (c.button("切断",224,560,78,38)) network_menu();
    } else if (m.computer) {
        c.text(m.computer->side==Side::Black?"AI 先手":"AI 後手",29,579,19,gold);
        c.text(m.computer->level==ai::Level::Easy?"入門":m.computer->level==ai::Level::Normal?"標準":
               m.computer->level==ai::Level::Deep?"じっくり":"長考",
               153,579,17,subdued,.5f);
        if (c.button("AI 設定",205,560,97,38)) computer_menu();
    } else {
        if (c.button("AI 対局",28,560,94,38,false,local,gold)) computer_menu();
        if (c.button("LAN",129,560,72,38,false,local,gold)) network_menu();
        if (c.button("ネット",208,560,94,38,false,local,gold)) network_menu(true);
    }
    if (c.button("待った",28,604,131,38,false,m.can_undo())) m.undo();
    if (c.button("新規対局",171,604,131,38,local,local)) open(Dialog::New);
    if (c.button("棋譜保存",28,648,131,38)) save();
    if (c.button("読込",171,648,131,38,false,local)) open(Dialog::Load);
    if (c.button("盤面反転",28,692,131,38)) reverse=!reverse;
    if (c.button(camera==0?"視点  斜め":camera==1?"視点  真上":"視点  旧版",171,692,131,38))
        camera=(camera+1)%3;
    if (c.button(characters?"通常駒へ":"キャラへ",28,736,131,38,false,bool(cast),gold)) characters=!characters;
    if (c.button("駒図鑑",171,736,131,38,false,bool(cast),gold)) open(Dialog::Gallery);
    if (c.button("持将棋",28,780,131,38,false,m.can_act())) open(Dialog::Draw);
    if (c.button("投了",171,780,131,38,false,m.can_act(),red)) open(Dialog::Resign);

    if (m.dialog!=Dialog::None) {
        DrawRectangle(0,0,v.width,v.height,{9,19,21,136});
        const auto d = m.dialog;
        const bool list = d==Dialog::Load || d==Dialog::History;
        const float h = d==Dialog::Gallery?760.f:list?590.f:d==Dialog::Help?616.f:d==Dialog::Computer?556.f:d==Dialog::Lan?466.f:242.f;
        // A board press that opened a promotion choice must not also confirm it.
        Canvas box{face,(v.width-500*k)/2,(v.height-h*k)/2,k,dialog_at_press && GetTime()>=accept_after};
        DrawRectangleRounded(box.rect(0,0,500,h),.05f,6,ink);
        DrawRectangleRoundedLinesEx(box.rect(0,0,500,h),.05f,6,k,gold);
        if (d==Dialog::Computer) {
            computer_panel(box);
        } else if (d==Dialog::Lan) {
            if (form.internet) online_panel(box);
            else network_panel(box);
        } else if (d==Dialog::Lost) {
            box.text(m.net.error()==lan::Error::Mismatch?"局面が一致しません":
                     m.net.error()==lan::Error::Protocol?"通信内容に誤りがあります":
                     m.net.error()==lan::Error::Timeout?"相手の応答がありません":"接続が切れました",250,52,27,paper,.5f);
            box.text("現在の局面と棋譜を手元に残します",250,107,21,subdued,.5f);
            if (box.button("ローカルに戻る",135,155,230,54,true)) dismiss();
        } else if (d==Dialog::Gallery) {
            const int n=cast->count();
            const int previous=page;
            if (box.button("<",24,294,52,54) || IsKeyPressed(KEY_LEFT) || GetMouseWheelMove()>0)
                page=(page+n-1)%n;
            if (box.button(">",424,294,52,54) || IsKeyPressed(KEY_RIGHT) || GetMouseWheelMove()<0)
                page=(page+1)%n;
            if (previous!=page) playback={};
            if (box.hot(box.rect(77,115,346,387)) && IsMouseButtonDown(MOUSE_LEFT_BUTTON))
                angle+=GetMouseDelta().x/(90*k);
            auto kind=cast->kind(page);
            box.text("駒図鑑",30,44,24,gold);
            bool tinted=kind==Kind::Copper || kind==Kind::Queen || kind==Kind::DragonKing;
            box.text(cast->generated(kind)?"補作モデル":tinted?"当時の形状・新配色":"当時のモデル",131,44,17,subdued);
            box.text(std::to_string(page+1)+" / "+std::to_string(n),470,44,19,subdued,1);
            box.text(piece_name(kind),250,97,36,paper,.5f,4);
            box.circle(250,315,163,raised);
            box.ring(250,315,168,line);
            const auto& clips=cast->motions(kind);
            const int count=int(clips.size());
            Pose pose;
            if (count) {
                if (box.button("<",30,519,58,48,false,count>1) || IsKeyPressed(KEY_UP))
                    playback.cycle(-1,count);
                if (box.button(">",412,519,58,48,false,count>1) || IsKeyPressed(KEY_DOWN))
                    playback.cycle(1,count);
                const auto& clip=clips.at(playback.index);
                box.text(clip.take.title,250,528,23,gold,.5f);
                box.text(std::to_string(playback.index+1)+" / "+std::to_string(count)+"    "+clip.take.file,
                         250,558,15,subdued,.5f);
                if (clip.last>0) {
                    if (box.hot(box.rect(25,584,351,32)) && IsMouseButtonDown(MOUSE_LEFT_BUTTON))
                        playback.seek(((GetMouseX()-box.x)/k-32)*clip.last/338,clip.last);
                    if (IsKeyPressed(KEY_SPACE)) playback.paused=!playback.paused;
                    if (IsKeyPressed(KEY_COMMA)) playback.seek(std::floor(playback.frame)-1,clip.last);
                    if (IsKeyPressed(KEY_PERIOD)) playback.seek(std::floor(playback.frame)+1,clip.last);
                    const float end=32+338*std::min(1.f,playback.frame/clip.last);
                    box.stroke(32,600,370,600,line,4);
                    box.stroke(32,600,end,600,gold,4);
                    box.circle(end,600,6,gold);
                    box.text(std::to_string(int(playback.frame))+" / "+std::to_string(int(clip.last)),
                             470,600,17,paper,1);
                } else box.text("静止ポーズ",250,600,18,subdued,.5f);
                if (box.button(playback.paused?"再生":"一時停止",30,686,209,46,false,clip.last>0))
                    playback.paused=!playback.paused;
                box.text("上下キーで動作を変更　ドラッグで回転",250,646,17,subdued,.5f);
                pose={&clip,playback.frame};
            } else {
                box.text("基本姿勢",250,551,23,gold,.5f);
                box.text("ドラッグで回転　左右キーで駒を変更",250,602,18,subdued,.5f);
            }
            cast->exhibit(kind,angle,k,pose,{0,-65*k});
            if (box.button("閉じる",count?261.f:146.f,686,209,46,true) ||
                (IsKeyPressed(KEY_G) && dialog_at_press)) m.cancel();
        } else if (list) {
            box.text(d==Dialog::Load?"棋譜の読み込み":"対局の棋譜",30,45,27,gold);
            const int count=int(d==Dialog::Load?files.size():game.ply());
            if (!count) box.text("棋譜はありません",250,270,21,subdued,.5f);
            if (GetMouseWheelMove()!=0) page=std::clamp(page+(GetMouseWheelMove()>0?-1:1),0,std::max(0,(count-1)/10));
            for (int j=0;j<10 && page*10+j<count;++j) {
                const int i=page*10+j;
                const float y=79+j*42.f;
                if (d==Dialog::History) move_row(box,game,i,y+18);
                else {
                    auto name=files[i].stem().string().substr(9);
                    if (name.size()>28) name=name.substr(0,13)+"..."+name.substr(name.size()-12);
                    if (box.button(name,28,y,444,36)) {
                        if (m.has_record()) {
                            pending_file=files[i];
                            open(Dialog::ConfirmLoad);
                        } else if (!load(files[i])) notify("読み込めない棋譜です");
                        break;
                    }
                }
            }
            if (box.button("<",30,516,54,44,false,page>0)) --page;
            box.text(std::to_string(page+1)+" / "+std::to_string(std::max(1,(count+9)/10)),159,538,19,subdued,.5f);
            if (box.button(">",230,516,54,44,false,(page+1)*10<count)) ++page;
            if (box.button("閉じる",322,516,148,44,true)) m.cancel();
        } else if (d==Dialog::Help) {
            box.text("対局の操作",32,46,29,gold);
            int j=0;
            for (auto message : {"駒をクリックして移動先を選びます。","ドラッグでも駒を動かせます。",
                "右ボタン長押しで、その升への利きを表示。","二段移動は一枚目を取った後で行き先を選択。",
                "元の升に戻ると居食い。同じ升なら一歩止め。","じっとは選択した駒をもう一度クリック。",
                "Tab  盤面反転　　 V  視点変更　　 U  待った","C  通常駒・キャラ切替　　 G  駒図鑑",
                "図鑑は左右で駒、上下で動作を変更。","空白キーで図鑑を一時停止、対局中は早送り。",
                "A  AI 対局　 N  LAN　 O  ネット対局",
                "S  棋譜保存　　 L  読込　　 Esc  取消・終了"})
                box.text(message,32,101+j++*37.f,18);
            if (box.button("閉じる",170,545,160,46,true)) m.cancel();
        } else {
            std::string title,detail,yes="はい",no="いいえ";
            switch (d) {
            case Dialog::Promote: {
                auto kind=game.board().at(m.pending->from)->kind;
                title="成りますか？";
                detail=std::string(piece_name(kind))+"    >    "+piece_name(*promotion_of(kind));
                yes="成る";no="不成";break;
            }
            case Dialog::Stay: title="じっとしますか？";detail="駒を動かさず相手に手番を渡します";break;
            case Dialog::Draw:
                title=m.computer?"AI に持将棋を提案しますか？":local?"持将棋にしますか？":"持将棋を提案しますか？";
                detail="双方の合意で引き分けとなります";yes=local && !m.computer?"合意":"提案する";break;
            case Dialog::Respond:
                title=m.computer_offer?"AI から持将棋の提案です":"持将棋の提案です";
                detail="合意すると引き分けになります";yes="合意する";no="断る";break;
            case Dialog::Disconnect: title=m.net.internet()?"ネット対局を切断しますか？":"LAN 対局を切断しますか？";detail="現在の局面と棋譜を手元に残します";yes="切断する";break;
            case Dialog::Resign: title="投了しますか？";detail=game.turn()==Side::Black?"先手の負けとなります":"後手の負けとなります";break;
            case Dialog::Quit: title="終了しますか？";detail="未保存の対局は失われます";break;
            case Dialog::ConfirmLoad: title="棋譜を読み込みますか？";detail="未保存の対局は失われます";break;
            default: title=m.computer?"二人対局を始めますか？":"新しい対局を始めますか？";detail="未保存の対局は失われます";break;
            }
            box.text(title,250,52,30,paper,.5f);
            box.text(detail,250,107,21,subdued,.5f);
            if (box.button(no,45,155,193,54)) m.decide(false);
            if (box.button(yes,260,155,193,54,true)) {
                if (d==Dialog::Quit) exit=true;
                else if (d==Dialog::ConfirmLoad) {
                    if (!load(pending_file)) {
                        m.cancel();
                        notify("読み込めない棋譜です");
                    }
                }
                else {
                    m.decide(true);
                    if (d==Dialog::Draw && m.computer)
                        notify(game.ending()==Ending::AgreedDraw?"AI が持将棋に合意しました":"AI は対局を続けます");
                }
            }
        }
        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) dismiss();
    }
    if (GetTime()<expires) {
        DrawRectangleRounded(board.rect(left/k/2-155,20,310,49),.24f,6,ink);
        board.text(notice,left/k/2,44,19,paper,.5f);
    }
}
} // namespace gui
