// Optional visual regression sample, using the same rig, shaders and assets as the game.
#include "panel.hpp"
#include <rlgl.h>
#include <external/msf_gif.h>
#include <cmath>
#include <stdexcept>

namespace {
using namespace gui;
using enum Kind;
constexpr int width=1020,height=430;

void sample(const Interface& ui,int frame) {
    const auto& cast=*ui.cast;
    ClearBackground({18,34,42,255});
    constexpr Color paper{249,243,223,255},gold{226,188,117,255};
    int i=0;
    for (Kind kind:{Pawn,WhiteHorse,Whale}) {
        float center=170.f+340*i++;
        const auto* motion=cast.find(kind,frame>=60?Action::Attack:
                                    kind==WhiteHorse?Action::Run:Action::Walk);
        if (!motion) throw std::runtime_error("Missing preview motion");
        const auto& take=motion->take;
        auto text=[&](const char* label,float y,float size,Color color) {
            float w=MeasureTextEx(ui.face,label,size,2).x;
            DrawTextEx(ui.face,label,{std::round(center-w/2),y},size,2,color);
        };
        DrawCircleV({center,203},143,{32,52,60,255});
        DrawRing({center,203},147,148,0,360,96,{66,83,84,255});
        text(piece_name(kind),13,30,paper);
        text(take.title,357,23,gold);
        text(take.file,394,15,{170,190,189,255});
        float t=frame%60/60.f;
        if (frame<60 && kind==Pawn) t=std::fmod(t*2,1.f);
        if (frame>=60 && kind==Pawn) t=std::min(1.f,t*1.25f);
        const float yaw=kind==Pawn?.76f:kind==Whale?1.48f:1.08f;
        cast.exhibit(kind,yaw,.84f,{motion,motion->action_frame(t)},{center-width/2,-32});
    }
}
} // namespace

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(width,height,"Chu Shogi motion preview");
    if (!IsWindowReady()) return 1;
    int status=1;
    try {
        Interface ui(GetApplicationDirectory());
        if (!ui.cast) throw std::runtime_error("Character data not found");
        MsfGifState gif{};
        msf_gif_begin(&gif,width,height);
        for (int f=0;f<120;f+=2) {
            BeginDrawing();
            sample(ui,f);
            rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();
            msf_gif_frame(&gif,static_cast<unsigned char*>(image.data),f%6==2?6:7,16,width*4);
            if (f==10 || f==92) ExportImage(image,f==10?"stride.png":"strike.png");
            UnloadImage(image);
            EndDrawing();
        }
        auto result=msf_gif_end(&gif);
        if (result.data && SaveFileData("motions.gif",result.data,int(result.dataSize))) status=0;
        msf_gif_free(result);
    } catch (const std::exception& error) {
        TraceLog(LOG_ERROR,"%s",error.what());
    }
    CloseWindow();
    return status;
}
