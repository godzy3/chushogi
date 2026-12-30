#pragma once
#include <raylib.h>
#include <cmath>
#include <string>

namespace gui {
inline constexpr Color ink{18,34,42,255}, paper{249,243,223,255}, gold{226,188,117,255},
    jade{44,72,78,255}, subdued{170,190,189,255}, line{66,83,84,255},
    red{225,122,94,255}, raised{32,52,60,255};

// Local panel coordinates are expressed at an 840px reference height.
struct Canvas {
    Font face;
    float x, y, k;
    bool active;
    Vector2 pos(float a,float b) const { return {x+k*a,y+k*b}; }
    Rectangle rect(float a,float b,float w,float h) const { return {x+k*a,y+k*b,k*w,k*h}; }
    void text(std::string value,float a,float b,float size,Color color=paper,
              float align=0, float gap=1) const {
        auto p = pos(a,b);
        auto extent = MeasureTextEx(face,value.c_str(),size*k,gap*k);
        p.x = std::round(p.x-extent.x*align);
        p.y = std::round(p.y-extent.y/2);
        DrawTextEx(face,value.c_str(),p,size*k,gap*k,color);
    }
    void stroke(float a,float b,float c,float d,Color color,float w=1) const {
        DrawLineEx(pos(a,b),pos(c,d),w*k,color);
    }
    void circle(float a,float b,float r,Color color) const {DrawCircleV(pos(a,b),r*k,color);}
    void ring(float a,float b,float r,Color color,float w=1) const {
        DrawRing(pos(a,b),(r-w)*k,r*k,0,360,48,color);
    }
    bool hot(Rectangle r) const {
        return active && CheckCollisionPointRec(GetMousePosition(),r);
    }
    void tile(float a,float b,float r,Color color,bool up=true) const {
        Vector2 v[5] = {};
        int i=0;
        for (Vector2 p : {Vector2{0,-1},{-.69f,-.69f},{-.86f,.87f},{.86f,.87f},{.69f,-.69f}})
            v[i++]=pos(a+p.x*r*(up?1:-1),b+p.y*r*(up?1:-1));
        DrawTriangleFan(v,5,color);
    }
    bool button(std::string label,float a,float b,float w,float h,bool primary=false,
                bool enabled=true,Color color=paper) const {
        auto r = rect(a,b,w,h);
        bool hover = enabled && hot(r);
        Color fill = primary ? (hover?Color{251,213,143,255}:gold) : (hover?jade:raised);
        DrawRectangleRounded(r,.14f,6,enabled?fill:ink);
        DrawRectangleRoundedLinesEx(r,.14f,6,k,primary?gold:line);
        text(label,a+w/2,b+h/2,20,!enabled?subdued:primary?ink:color,.5f,2);
        return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    }
};

} // namespace gui
