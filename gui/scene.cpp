#include "scene.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace gui {
View::View(int w, int h, int mode, bool reverse, bool characters) : width(w), height(h) {
    scale = std::min(h / 840.f, w / 1100.f);
    panel = static_cast<int>(330 * scale);
    const bool field=characters && mode==0;
    const float distance = mode == 2 ? 2.94f : mode == 1 ? 35.f : field ? 9.f : 6.5f;
    const float angle = mode == 2 ? 19.75f : mode == 1 ? 0.01f : field ? 29.f : 15.f;
    const float span = std::max(field?2.42f:2.74f, (field?2.64f:2.84f)*h/(w-panel)) * (mode == 2 ? 1.04f : 1.f);
    const float side = reverse ? -1.f : 1.f;
    const float offset = mode == 2 ? .16f : mode == 1 ? 0.f : .057f;
    camera.target = {0,surface,side*offset};
    camera.position = {0, surface + std::cos(angle*DEG2RAD)*distance,
                       side*(offset+std::sin(angle*DEG2RAD)*distance)};
    camera.up = {0,0,-side};
    camera.projection = CAMERA_PERSPECTIVE;
    camera.fovy = 2*std::atan(span/(2*distance))*RAD2DEG;
}

void View::begin() const {
    // Avoid depth fighting between the grid, highlights and shadows at a long focal length.
    rlSetClipPlanes((camera.position.y - surface)*.6,80);
    BeginMode3D(camera);
    auto projection = rlGetMatrixProjection();
    projection.m8 = static_cast<float>(panel)/width;
    rlSetMatrixProjection(projection);
}
Vector2 View::screen(Vector3 p) const {
    auto v = GetWorldToScreenEx(p,camera,width,height);
    v.x -= panel*0.5f;
    return v;
}
Vector3 View::unproject(Vector2 p) const {
    p.x += panel*0.5f;
    auto ray = GetScreenToWorldRayEx(p,camera,width,height);
    return Vector3Add(ray.position,Vector3Scale(ray.direction,(surface-ray.position.y)/ray.direction.y));
}
std::optional<Square> View::pick(Vector2 p) const {
    if (p.x < 0 || p.x >= width-panel || p.y < 0 || p.y >= height) return {};
    const auto d = Vector3Subtract(unproject(p),center({1,1}));
    Square s{1 + static_cast<int>(std::floor(d.x/pitch+.5f)),1 + static_cast<int>(std::floor(d.z/pitch+.5f))};
    if (!s.valid()) return {};
    return s;
}

namespace {
void tile(Square s, Color color, float amount = 0.97f) {
    auto point = center(s);
    point.y += .0006f;
    DrawPlane(point, {pitch*amount,pitch*amount}, color);
}

float ease(float t) {
    t=std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
}

// The board uses a shorter, normalized timeline. The gallery plays every
// original key at 30 fps, including long wind-ups and recovery holds.
void character_step(const Assets& assets,const Characters& cast,const Match& m,
                    Vector3 from,Vector3 to,float t,int step) {
    auto piece=m.moving;
    auto victim=m.captured[step];
    const bool finish=!m.animation->via || step==1;
    const bool promote=finish && m.animation->promote;
    if (!finish && m.captured[1]) cast.piece(assets,*m.captured[1],center(m.animation->to));
    const Vector3 delta=Vector3Subtract(to,from);
    const bool far=std::max(std::abs(delta.x),std::abs(delta.z))>pitch*1.5f;
    const auto* hit=victim?cast.find(victim->kind,Action::Hit):nullptr;
    const auto* attack=victim?cast.find(piece.kind,Action::Attack):nullptr;
    const auto* walk=far?cast.find(piece.kind,Action::Run):nullptr;
    if (!walk) walk=cast.find(piece.kind,Action::Walk);
    auto poseAt=[](const Motion* clip,float u) {
        if (!clip) return Pose{};
        return Pose{clip,clip->action_frame(u),ease(u*8)*ease((1-u)*8)};
    };
    if (victim) {
        float reaction=(t-.33f)/.43f;
        float remaining=1-ease((t-.55f)/.2f);
        if (remaining>0) cast.piece(assets,*victim,to,0,poseAt(hit,reaction),0,remaining);
    }
    float travel=ease(t);
    if (victim) {
        const float approach=far?1-pitch/Vector3Length(delta):.12f;
        travel=approach*ease(t/.37f)+(1-approach)*ease((t-.56f)/.44f);
    }
    float facing=std::atan2(delta.x,delta.z)-(piece.side==Side::Black?PI:0);
    float turn=std::remainder(facing,2*PI)*ease(t*6)*ease((1-t)*6);
    Pose pose=attack?poseAt(attack,t/.87f):poseAt(walk,t);
    float lift=(pose.motion?.005f:.069f)*std::sin(PI*t);
    if (promote) {
        float flip=std::clamp((t-.64f)/.36f,0.f,1.f);
        lift+=.085f*std::sin(flip*PI);
        turn+=2*PI*ease(flip);
        if (flip>=.5f) {
            piece.kind=promotion_of(piece.kind).value();
            pose={};
        }
    }
    cast.piece(assets,piece,Vector3Lerp(from,to,travel),lift,pose,turn);
}

void animate(const Assets& assets, const Characters* cast, const Match& match) {
    const auto move = match.animation.value();
    float t = match.progress;
    auto start = center(move.from), end = center(move.to);
    const int step=move.via && t>=.5f?1:0;
    if (move.via) {
        if (t < 0.5f) end = center(*move.via);
        else start = center(*move.via);
        t = t < .5f ? t*2 : t*2-1;
    }
    if (cast) {
        character_step(assets,*cast,match,start,end,t,step);
        return;
    }
    const float smooth = ease(t);
    const float flip = move.promote ? smooth : float(match.moving.kind >= Kind::Tokin);
    auto p=Vector3Lerp(start,end,smooth);
    float lift=(move.promote ? .15f : .09f)*std::sin(t*PI);
    assets.piece(match.moving,p,flip,lift);
}
} // namespace

void draw_scene(const Assets& assets, const Characters* cast, const Match& m, const View& v,
                std::optional<Square> hover, bool dragging, bool inspecting,float clock) {
    v.begin();
    if (cast) cast->field();
    else assets.table();
    auto draw=[&](Piece piece,Vector3 point,float lift) {
        if (!cast) {
            assets.piece(piece,point,float(piece.kind>=Kind::Tokin),lift);
            return;
        }
        Pose pose;
        if (auto idle=cast->find(piece.kind,Action::Idle)) {
            float offset=std::abs(point.x*53+point.z*19);
            pose={idle,std::fmod(clock*motion_fps+offset,idle->last+1),lift>0?1.f:.68f};
        }
        cast->piece(assets,piece,point,lift,pose);
    };
    const auto& board = m.game.board();
    if (m.game.ply()) {
        auto last = m.game.move_at(m.game.ply()-1);
        tile(last.from,{244,187,28,92});
        tile(last.to,{249,198,20,143});
    }
    if (m.selected) {
        tile(*m.selected,{239,150,15,192});
        if (m.via) tile(*m.via,{200,48,15,180});
        for (int y=1; y<=12; ++y) for (int x=1; x<=12; ++x) {
            Square s{x,y};
            if (s == m.selected && !m.via) continue;
            if (!m.destination(s) && (m.via || !m.can_continue(s) || !board.at(s))) continue;
            if (board.at(s) && s != m.selected) tile(s,{193,42,13,184});
            else {
                tile(s,{41,102,87,53});
                auto p = center(s);
                p.y += .002f;
                DrawCylinder(p,.024f,.024f,.001f,24,cast?Color{255,222,128,255}:Color{15,76,67,235});
            }
        }
    }
    if (hover && !inspecting) tile(*hover,{255,235,169,98});
    for (int y=1; y<=12; ++y) for (int x=1; x<=12; ++x) {
        Square s{x,y};
        auto p = board.at(s);
        if (!p || (m.animation && m.animation->to == s)) continue;
        if (s == m.selected && (dragging || m.via)) continue;
        if (m.via == s) continue;
        draw(*p,center(s),s == m.selected ? .04f : 0.f);
    }
    if (m.animation) animate(assets,cast,m);
    else if (m.selected && (dragging || m.via)) {
        auto piece = board.at(*m.selected).value();
        auto p = dragging ? v.unproject(GetMousePosition()) : center(*m.via);
        draw(piece,p,dragging ? .12f : .04f);
    }
    EndMode3D();
}

void arrows(const Board& board, const View& v, Square target, bool allies_only) {
    auto occupant = board.at(target);
    for (int y=1; y<=12; ++y) for (int x=1; x<=12; ++x) {
        Square s{x,y};
        auto p = board.at(s);
        if (!p || (allies_only && occupant && occupant->side != p->side) ||
            !board.controls_from(s,target)) continue;
        Vector2 a = v.screen(center(s)), b = v.screen(center(target));
        auto d = Vector2Normalize(Vector2Subtract(b,a));
        auto offset = [&](Vector2 pos, float along, float across=0.f) {
            return Vector2{pos.x+v.scale*(along*d.x-across*d.y),
                           pos.y+v.scale*(along*d.y+across*d.x)};
        };
        const Color color = p->side == (occupant ? occupant->side : Side::Black)
            ? Color{13,107,100,230} : Color{184,46,26,230};
        auto start = offset(a,12), tip = offset(b,-14), base = offset(tip,-10);
        DrawLineEx(start,base,4*v.scale,color);
        DrawTriangle(tip,offset(base,0,-6),offset(base,0,6),color);
        DrawCircleV(start,3.5f*v.scale,color);
    }
}
} // namespace gui
