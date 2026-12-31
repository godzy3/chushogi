#pragma once
#include "scene.hpp"
#include <string>

namespace gui {
struct Canvas;
struct LanForm {
    bool internet=false, resume=false;
    online::Setup setup=online::Setup::NoSdk;
    std::optional<online::Invite> invite;
    std::string message;
    std::vector<std::string> addresses;
    std::size_t adapter=0;
    std::string ip, port="24680";
    bool join=false, edit_port=false;
    void input();
    std::uint16_t number() const;
};

struct Interface {
    Font face{};
    Match match;
    LanForm form;
    Side human=Side::Black;
    ai::Level level=ai::Level::Normal;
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
    double expires = 0, accept_after = 0;
    int page = 0;
    std::filesystem::path folder;
    std::filesystem::path pending_file;
    std::vector<std::filesystem::path> files;
    explicit Interface(std::filesystem::path directory);
    ~Interface();
    void input(const View& v);
    void computer_menu();
    void computer_panel(const Canvas& box);
    void start_computer(bool from_here);
    void network_menu(bool internet=false);
    void online_panel(const Canvas& box);
    void network_tick();
    void network_panel(const Canvas& box);
    void connected();
    void dismiss();
    void overlay(const View& v);
    void notify(std::string text);
    void open(Dialog d);
    void save();
    bool load(const std::filesystem::path& path);
};
} // namespace gui
