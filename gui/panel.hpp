#pragma once
#include "scene.hpp"
#include <string>

namespace gui {
struct Interface {
    Font face{};
    Match match;
    std::unique_ptr<Characters> cast;
    bool characters = false;
    Playback playback;
    float motion_time=0;
    float angle = 0;
    int camera = 0;
    bool reverse = false, exit = false;
    std::optional<Square> pressed, hover;
    bool dragging = false, inspecting = false;
    bool dialog_at_press = false;
    Vector2 origin{};
    std::string notice;
    double expires = 0;
    int page = 0;
    std::filesystem::path folder;
    std::filesystem::path pending_file;
    std::vector<std::filesystem::path> files;
    explicit Interface(std::filesystem::path directory);
    ~Interface();
    void input(const View& v);
    void overlay(const View& v);
    void notify(std::string text);
    void open(Dialog d);
    void save();
    bool load(const std::filesystem::path& path);
};
} // namespace gui
