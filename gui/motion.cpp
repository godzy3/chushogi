#include "motion.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace gui {
namespace {
template<class T, class Blend>
T value(const std::vector<Key<T>>& keys,float frame,T fallback,Blend blend) {
    if (keys.empty()) return fallback;
    auto b=std::ranges::upper_bound(keys,frame,{},&Key<T>::frame);
    if (b==keys.begin()) return b->value;
    auto a=b-1;
    if (b==keys.end()) return a->value;
    return blend(a->value,b->value,(frame-a->frame)/(b->frame-a->frame));
}
} // namespace

std::vector<Matrix> Motion::sample(const Rig& rig,float frame,float weight) const {
    if (tracks.size()!=rig.size()) throw std::invalid_argument("Animation rig mismatch");
    std::vector<Matrix> world(rig.size());
    weight=std::clamp(weight,0.f,1.f);
    for (std::size_t i=0;i<rig.size();++i) {
        const auto& joint=rig[i];
        const auto& t=tracks[i];
        // All animated base frames have unit scale. Keep their rest transform
        // on any channel not supplied by the exporter.
        auto rest=QuaternionNormalize(QuaternionFromMatrix(joint.local));
        Vector3 p{joint.local.m12,joint.local.m13,joint.local.m14};
        Vector3 one{1,1,1};
        auto q=value(t.rotation,frame,rest,QuaternionSlerp);
        auto s=value(t.scale,frame,one,Vector3Lerp);
        auto pos=value(t.translation,frame,p,Vector3Lerp);
        if (weight<1) {
            q=QuaternionSlerp(rest,q,weight);
            s=Vector3Lerp(one,s,weight);
            pos=Vector3Lerp(p,pos,weight);
        }
        auto local=MatrixMultiply(MatrixScale(s.x,s.y,s.z),QuaternionToMatrix(QuaternionNormalize(q)));
        local.m12=pos.x; local.m13=pos.y; local.m14=pos.z;
        world[i]=joint.parent<0 ? local : MatrixMultiply(local,world.at(joint.parent));
    }
    return world;
}

float Motion::action_frame(float progress) const {
    using enum chushogi::Kind;
    progress=std::clamp(progress,0.f,1.f);
    // HAK and KEI concentrate their action in frames 0..14. Retain the
    // long recovery in the gallery but keep the strike visible during play.
    if ((take.kind==WhiteHorse || take.kind==Whale) && last>=59)
        return progress<=.80f ? progress*17.5f : 14+(progress-.80f)*225;
    return progress*last;
}

void Playback::cycle(int by,int count) {
    if (count<=0) return;
    index=(index+by+count)%count;
    frame=0;
    paused=false;
}
void Playback::seek(float value,float last) {
    frame=std::clamp(value,0.f,last);
    paused=true;
}
void Playback::tick(float seconds,float last) {
    if (!paused && last>0) frame=std::fmod(frame+seconds*motion_fps,last+1);
}

const std::vector<Take>& catalog() {
    using enum chushogi::Kind;
    using enum Action;
    // Names follow the conversion scripts in MATERIAL/CHAR where available.
    // The early pawn takes use a separate directory to avoid name collisions.
    static const std::vector<Take> takes{
        {Pawn,"HUH/huh_01.X","待機",Idle},
        {Pawn,"HUH/huh_10.X","歩行",Walk},
        {Pawn,"HUH/huh_12.X","攻撃",Attack},
        {Pawn,"HUH/huh_13.X","被撃",Hit},
        {Pawn,"HUH/huh_04.X","左 45 度"},
        {Pawn,"HUH/huh_05.X","左 90 度"},
        {Pawn,"HUH/huh_02.X","左 135 度"},
        {Pawn,"HUH/huh_03.X","左 180 度"},
        {Pawn,"HUH/huh_08.X","右 45 度"},
        {Pawn,"EARLY/huh_12.X","右 90 度・旧版"},
        {Pawn,"HUH/huh_06.X","右 135 度"},
        {Pawn,"HUH/huh_07.X","右 180 度"},
        {Pawn,"HUH/huh_15.X","攻撃・別版 1"},
        {Pawn,"HUH/huh_16.X","被撃・別版 1"},
        {Pawn,"HUH/huh_17.X","待機・別版"},
        {Pawn,"HUH/huh_18.X","攻撃・別版 2"},
        {Pawn,"HUH/huh_19.X","被撃・別版 2"},
        {Pawn,"EARLY/huh_03.X","待機・旧版 1"},
        {Pawn,"EARLY/huh_04.X","待機・旧版 2"},
        {Pawn,"EARLY/huh_13.X","歩行・旧版"},
        {GoBetween,"CHU/CHU_01.X","待機",Idle},
        {GoBetween,"CHU/chu_02.X","歩行",Walk},
        {GoBetween,"CHU/chu_06.X","走行",Run},
        {GoBetween,"CHU/chu_09.X","動作 09"},
        {GoBetween,"CHU/chu_03.X","姿勢 03"},
        {GoBetween,"CHU/chu_04.X","姿勢 04"},
        {GoBetween,"CHU/chu_05.X","姿勢 05"},
        {GoBetween,"CHU/chu_07.X","姿勢 07"},
        {GoBetween,"CHU/chu_08.X","姿勢 08"},
        {Copper,"DOU/dou_01.X","待機",Idle},
        {Queen,"HON/HON_01.X","待機",Idle},
        {WhiteHorse,"HAK/hak_02.X","待機",Idle},
        {WhiteHorse,"HAK/hak_12.X","歩行",Walk},
        {WhiteHorse,"HAK/hak_07.X","走行",Run},
        {WhiteHorse,"HAK/hak_06.X","攻撃",Attack},
        {WhiteHorse,"HAK/hak_03.X","被撃",Hit},
        {WhiteHorse,"HAK/hak_04.X","転倒"},
        {WhiteHorse,"HAK/hak_05.X","威嚇"},
        {WhiteHorse,"HAK/hak_08.X","反転"},
        {WhiteHorse,"HAK/hak_09.X","左 90 度"},
        {WhiteHorse,"HAK/hak_10.X","右 90 度"},
        {WhiteHorse,"HAK/hak_11.X","うなだれ"},
        {Whale,"KEI/kei_01.X","待機",Idle},
        {Whale,"KEI/kei_05.X","遊泳",Walk},
        {Whale,"KEI/kei_03.X","攻撃",Attack},
        {Whale,"KEI/kei_02.X","被撃",Hit},
        {Whale,"KEI/kei_04.X","基本姿勢"}
    };
    return takes;
}
} // namespace gui
