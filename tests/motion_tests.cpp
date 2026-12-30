#include "assets.hpp"
#include <raymath.h>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace gui;
using enum Kind;
namespace fs=std::filesystem;
#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string("line ") + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (false)

bool near(float a,float b) { return std::abs(a-b)<.0001f; }
void interpolation() {
    auto eye=MatrixIdentity();
    Rig rig{{"arm",-1,eye,eye},{"hand",0,MatrixTranslate(1,0,0),MatrixTranslate(-1,0,0)}};
    Motion m{{Pawn,"",""},std::vector<Track>(2),10};
    auto& root=m.tracks.front();
    root.translation={{0,{1,0,0}},{10,{3,0,0}}};
    root.rotation={{0,QuaternionIdentity()},{10,QuaternionFromAxisAngle({0,0,1},PI/2)}};
    root.scale={{0,{1,1,1}},{10,{3,1,1}}};
    auto halfway=m.sample(rig,5);
    CHECK(near(halfway[1].m12,2+std::sqrt(2.f)));
    CHECK(near(halfway[1].m13,std::sqrt(2.f)));
    CHECK(near(m.sample(rig,-1)[1].m12,2));
    CHECK(near(m.sample(rig,23)[1].m13,3));
    CHECK(near(m.sample(rig,10,0)[1].m12,1));
    Playback player;
    player.tick(.25f,30);
    CHECK(near(player.frame,7.5f));
    player.seek(32,30);
    player.tick(1,30);
    CHECK(player.paused && player.frame==30);
    player.paused=false;
    player.tick(.1f,30);
    CHECK(near(player.frame,2));
    player.cycle(-1,4);
    CHECK(player.index==3 && player.frame==0);
    player.tick(1,0);
    CHECK(player.frame==0);
}

void archive(fs::path root) {
    auto dir=root/"DATA/CHAR";
    const std::map<Kind,const char*> paths{
        {Pawn,"HUH/huh.X"},{GoBetween,"CHU/CHU.X"},{Copper,"DOU/dou.X"},
        {Queen,"HON/HON.X"},{WhiteHorse,"HAK/hak.X"},{Whale,"KEI/kei.X"}};
    int moving=0,still=0;
    std::map<Kind,Rig> rigs;
    for (auto [kind,file]:paths) {
        auto& rig=rigs[kind];
        auto model=read_model(dir/file,&rig);
        CHECK(!rig.empty());
        for (auto& part:model) CHECK(part.joint>=0 && part.joint<int(rig.size()));
    }
    for (auto take:catalog()) {
        const auto& rig=rigs.at(take.kind);
        std::cout << take.file << " ";
        fs::path file=take.file;
        if (file.parent_path()=="EARLY") file=root/"MATERIAL/CHAR/[DELETED]/hohei/scenes"/file.filename();
        auto source=file.string();
        take.file=source.c_str();
        auto motion=read_motion(dir,take,rig);
        CHECK(near(motion.action_frame(0),0));
        CHECK(motion.action_frame(1)<=motion.last+.0001f);
        if (take.kind==WhiteHorse && take.action==Action::Attack) {
            CHECK(motion.last==161);
            CHECK(near(motion.action_frame(.8f),14));
        }
        auto rest=motion.sample(rig,0,0);
        for (std::size_t i=0;i<rig.size();++i) {
            auto identity=MatrixMultiply(rig[i].inverse_bind,rest[i]);
            CHECK(near(identity.m0,1) && near(identity.m5,1) && near(identity.m10,1));
            CHECK(near(identity.m12,0) && near(identity.m13,0) && near(identity.m14,0));
        }
        bool moved=false;
        auto start=motion.sample(rig,0);
        for (int f=1;f<=motion.last;++f) {
            auto pose=motion.sample(rig,float(f));
            for (std::size_t i=0;i<pose.size();++i) {
                CHECK(std::isfinite(MatrixDeterminant(pose[i])) && MatrixDeterminant(pose[i])>0);
                auto diff=MatrixToFloatV(MatrixSubtract(start[i],pose[i]));
                for (float x:diff.v) if (!near(x,0)) moved=true;
            }
        }
        std::cout << motion.last << " frames" << std::endl;
        CHECK(moved==(motion.last>0));
        if (moved) ++moving; else ++still;
        if (take.kind==Pawn && take.action==Action::Idle) {
            // The exporter includes the bind pose of the torso at frame 15.
            auto middle=motion.sample(rig,15);
            CHECK(near(middle[1].m0,rig[1].local.m0));
            CHECK(near(middle[1].m6,rig[1].local.m6));
            CHECK(near(middle[1].m1,rig[1].local.m1));
        }
    }
    CHECK(moving==41 && still==6);
}
} // namespace

int main(int argc,char** argv) {
    try {
        CHECK(argc==2);
        interpolation();
        archive(argv[1]);
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
