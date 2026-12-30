#pragma once

#include "chushogi/board.hpp"
#include "motion.hpp"
#include <raylib.h>
#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace gui {
using namespace chushogi;
struct Vertex { Vector3 point, normal; Vector2 uv; };
struct Part {
    Color color;
    int joint = -1;
    std::string name;
    std::string bitmap;
    std::vector<Vertex> vertices;
};
using ModelData = std::vector<Part>;
ModelData read_model(const std::filesystem::path& path, Rig* rig=nullptr);

// The 18 promoted states use the backs of the original 21 physical pieces.
int model_index(Kind kind);
const char* piece_name(Kind kind);
inline constexpr float surface = 1.815284f;
inline constexpr float pitch = 0.1798f;
Vector3 center(Square s);

class Assets {
public:
    explicit Assets(const std::filesystem::path& dir);
    ~Assets();
    Assets(const Assets&) = delete;
    Assets& operator=(const Assets&) = delete;
    void table() const;
    void piece(Piece p, Vector3 base, float flip, float lift = 0) const;
    std::size_t texture_count() const { return textures_.size(); }
private:
    std::array<ModelData, 23> models_;
    std::map<std::string, Texture2D> textures_;
    Texture2D shadow_{};
    void draw(int index, float side = 1, float flip = 0, float light = 1) const;
};
} // namespace gui
