#pragma once
#include "chushogi/board.hpp"
#include <raylib.h>
#include <filesystem>
#include <string>
#include <vector>

namespace gui {
constexpr int joint_limit=24;
constexpr float motion_fps=30.f;

struct Joint {
    std::string name;
    int parent;
    Matrix local, inverse_bind;
};
using Rig=std::vector<Joint>;

enum class Action { Idle, Walk, Run, Attack, Hit, Other };
struct Take {
    chushogi::Kind kind;
    const char* file;
    const char* title;
    Action action=Action::Other;
};
template<class T> struct Key { float frame; T value; };
struct Track {
    std::vector<Key<Quaternion>> rotation;
    std::vector<Key<Vector3>> scale, translation;
};

struct Motion {
    Take take;
    std::vector<Track> tracks;
    float last=0;
    // Local tracks are absolute. Return world-space joint matrices, parent first.
    std::vector<Matrix> sample(const Rig& rig,float frame,float weight=1) const;
    float action_frame(float progress) const;
};
struct Pose {
    const Motion* motion=nullptr;
    float frame=0;
    float weight=1;
};
Motion read_motion(const std::filesystem::path& directory,Take take,const Rig& rig);
const std::vector<Take>& catalog();

struct Playback {
    int index=0;
    float frame=0;
    bool paused=false;
    void cycle(int by,int count);
    void seek(float value,float last);
    void tick(float seconds,float last);
};
} // namespace gui
