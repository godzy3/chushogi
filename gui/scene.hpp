#pragma once
#include "characters.hpp"
#include "match.hpp"
#include <optional>

namespace gui {
struct View {
    Camera3D camera{};
    int width{}, height{}, panel{};
    float scale{};
    View(int w, int h, int mode, bool reverse, bool characters=false);
    Vector2 screen(Vector3 point) const;
    Vector3 unproject(Vector2 point) const;
    std::optional<Square> pick(Vector2 point) const;
    void begin() const;
};
void draw_scene(const Assets& assets, const Characters* cast, const Match& match, const View& view,
                std::optional<Square> hover, bool dragging, bool inspecting,float clock);
void arrows(const Board& board, const View& view, Square target, bool allies_only);
} // namespace gui
