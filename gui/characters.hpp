#pragma once
#include "assets.hpp"
#include <memory>

namespace gui {
// One model per surviving base file. Promoted pieces can share a model.
class Characters {
public:
    explicit Characters(const std::filesystem::path& dir);
    ~Characters();
    bool has(Kind kind) const;
    bool generated(Kind kind) const;
    void field() const;
    void piece(const Assets& wood, Piece p, Vector3 at, float lift=0, Pose pose={},float turn=0,float size=1) const;
    const std::vector<Motion>& motions(Kind kind) const;
    const Motion* find(Kind kind,Action action) const;
    int count() const;
    int index(Kind kind) const;
    Kind kind(int index) const;
    void exhibit(Kind kind,float angle,float scale,Pose pose,Vector2 offset) const;
private:
    struct Skin;
    std::unique_ptr<Skin> skin;
    struct Figure;
    std::map<Kind,std::unique_ptr<Figure>> figures;
    std::unique_ptr<Figure> terrain, trunks, leaves;
};
} // namespace gui
