#include "figures.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace gui {
namespace {
using enum Kind;
constexpr Color dark{39,37,48,255}, ivory{255,233,184,255}, ochre{248,167,41,255},
    bronze{159,77,35,255}, red{206,55,32,255}, jade{31,167,153,255},
    blue{50,86,151,255}, silver{195,218,233,255}, gold{255,210,75,255};

// Closed rings along a local axis. Flat normals keep the small figures legible.
struct Sculpt {
    ModelData parts;
    void solid(Color color,Vector3 a,Vector3 b,float rx,float rz,float tip,bool round) {
        auto axis=Vector3Normalize(Vector3Subtract(b,a));
        auto u=Vector3Normalize(Vector3CrossProduct(axis,std::abs(axis.z)<.98f?Vector3{0,0,1}:Vector3{0,-1,0}));
        auto v=Vector3CrossProduct(u,axis);
        auto& part=parts.emplace_back();
        part.color=color;
        const int rows=round?6:3;
        constexpr int sides=10;
        auto point=[&](int i,int j) {
            float t=float(i)/sides, f=float(j)/rows;
            float y=round ? .5f-.5f*std::cos(PI*f) : float(j>=2);
            float radius=round ? std::sin(PI*f) : (j==1 ? 1.f : tip);
            if (!j || j==rows) radius=0;
            auto p=Vector3Lerp(a,b,y);
            p=Vector3Add(p,Vector3Scale(u,rx*radius*std::cos(2*PI*t)));
            p=Vector3Add(p,Vector3Scale(v,rz*radius*std::sin(2*PI*t)));
            return Vertex{p,{}, {t,f}};
        };
        for (int j=0;j<rows;++j) for (int i=0;i<sides;++i) {
            Vertex ring[]{point(i,j),point(i,j+1),point(i+1,j+1),point(i+1,j)};
            auto n=Vector3Normalize(Vector3CrossProduct(Vector3Subtract(ring[2].point,ring[0].point),
                                                        Vector3Subtract(ring[3].point,ring[1].point)));
            for (auto& vertex : ring) {
                vertex.normal=n;
                part.vertices.push_back(vertex);
            }
        }
    }
    void oval(Color c,Vector3 p,float x,float y,float z) {
        solid(c,{p.x,p.y-y,p.z},{p.x,p.y+y,p.z},x,z,0,true);
    }
    void rod(Color c,Vector3 a,Vector3 b,float r,float end=1) {
        solid(c,a,b,r,r,end,false);
    }
    void warrior(Kind k) {
        const Color armor=k==Silver?silver:k==SideMover?jade:gold;
        const Color cloth=k==Silver?blue:k==Tokin?red:dark;
        for (float d : {-1.f,1.f}) {
            rod(cloth,{d*.13f,.04f,0},{d*.09f,.39f,0},.082f);
            oval(dark,{d*.13f,.055f,.043f},.09f,.06f,.124f);
            rod(armor,{d*.25f,.41f,.1f},{d*.19f,.62f,0},.07f,1.28f);
            oval(cloth,{d*.25f,.38f,.11f},.066f,.074f,.069f);
            oval(armor,{d*.206f,.64f,0},.134f,.083f,.16f);
        }
        rod(cloth,{0,.27f,0},{0,.52f,0},.238f,.62f);
        rod(armor,{0,.39f,0},{0,.66f,0},.147f,1.34f);
        rod(red,{0,.396f,0},{0,.442f,0},.165f);
        oval(ivory,{0,.765f,.032f},.143f,.162f,.14f);
        for (float d : {-1.f,1.f}) oval(dark,{d*.057f,.77f,.16f},.018f,.027f,.016f);
        oval(armor,{0,.865f,-.01f},.186f,.147f,.186f);
        rod(armor,{0,.824f,0},{0,.88f,0},.229f,.76f);
        oval(red,{0,.92f,.165f},.046f,.046f,.024f);
        if (k==SideMover) {
            rod(bronze,{-.54f,.37f,.17f},{.54f,.37f,.17f},.025f);
            for (float d : {-1.f,1.f}) rod(silver,{d*.41f,.37f,.17f},{d*.68f,.37f,.17f},.083f,0);
        } else if (k==Tokin) {
            oval(red,{0,1.03f,0},.067f,.09f,.067f);
        } else {
            for (float d : {-1.f,1.f}) rod(armor,{d*.05f,.9f,.15f},{d*.29f,1.134f,.04f},.061f,0);
            rod(silver,{-.25f,.41f,.14f},{-.36f,.96f,.19f},.043f,.13f);
            rod(ochre,{-.37f,.46f,.14f},{-.15f,.46f,.14f},.024f);
        }
    }
    void wings(Color c,Color edge,float y,float span) {
        for (float d : {-1.f,1.f}) {
            rod(c,{d*.12f,y,0},{d*span,y+.24f,-.12f},.117f,.18f);
            for (int i=0;i<5;++i) {
                const float x=span*(.28f+.139f*i);
                rod(i%2?c:edge,{d*x,y+.049f*i,0},{d*(x+.1f),y+.064f*i-.09f,-.43f},.081f,.06f);
            }
        }
    }
    void beast(Kind k) {
        const Color fur=k==Lion?ochre:k==Tiger?Color{233,118,29,255}:k==Kirin?jade:
                        k==FlyingOx?Color{78,83,98,255}:bronze;
        const bool hoof=k!=Lion && k!=Tiger;
        oval(fur,{0,.39f,-.054f},.25f,.238f,.43f);
        for (float d : {-1.f,1.f}) for (float f : {-1.f,1.f}) {
            rod(fur,{d*.14f,.03f,f*.245f-.054f},{d*.14f,.419f,f*.245f-.054f},.061f,1.44f);
            oval(hoof?dark:ivory,{d*.14f,.047f,f*.245f-.031f},.082f,.063f,.103f);
        }
        rod(fur,{0,.42f,-.43f},{0,.66f,-.59f},.038f,.67f);
        oval(k==Lion?bronze:dark,{0,.665f,-.59f},.055f,.08f,.06f);
        if (k==Lion) {
            for (int i=0;i<12;++i) {
                float t=PI*i/6;
                oval(i%2?bronze:red,{.236f*std::cos(t),.594f+.24f*std::sin(t),.253f},.13f,.145f,.176f);
            }
        }
        if (k==Tiger || k==FreeBoar)
            for (int i=0;i<4;++i) oval(dark,{0,.41f,.11f-.116f*i},.245f,.239f,.031f);
        if (k==FlyingStag || k==FlyingOx) wings(cream(),silver,.51f,.73f);
        rod(fur,{0,.38f,.17f},{0,.645f,.29f},.161f,.8f);
        oval(fur,{0,.604f,.355f},.236f,.235f,.214f);
        oval(k==FreeBoar?Color{228,144,110,255}:ivory,{0,.518f,.539f},.139f,.09f,.096f);
        oval(dark,{0,.562f,.622f},.05f,.037f,.025f);
        for (float d : {-1.f,1.f}) {
            oval(fur,{d*.164f,.768f,.315f},.076f,.105f,.061f);
            oval(dark,{d*.099f,.642f,.548f},.031f,.038f,.022f);
            if (k==Kirin || k==FlyingStag) {
                rod(gold,{d*.094f,.769f,.36f},{d*.23f,1.125f,.22f},.036f,.15f);
                rod(gold,{d*.149f,.89f,.314f},{d*.308f,1.009f,.295f},.026f,0);
            }
            if (k==FlyingOx) rod(ivory,{d*.169f,.704f,.32f},{d*.458f,.893f,.326f},.084f,0);
            if (k==FreeBoar) rod(ivory,{d*.113f,.456f,.554f},{d*.202f,.599f,.625f},.046f,0);
        }
    }
    static Color cream() { return {255,249,218,255}; }
    void bird(Kind k) {
        const Color plumage=k==Phoenix?red:k==HornedFalcon?blue:bronze;
        wings(plumage,k==Phoenix?gold:silver,.426f,.8f);
        oval(plumage,{0,.37f,0},.191f,.238f,.349f);
        for (int i=-2;i<=2;++i) {
            rod(k==Phoenix && i%2 ? ochre : plumage,{0,.39f,-.18f},{i*.124f,.54f,-.77f+.075f*std::abs(i)},.084f,.15f);
        }
        oval(k==SoaringEagle?cream():plumage,{0,.605f,.221f},.156f,.174f,.174f);
        rod(gold,{0,.569f,.352f},{0,.517f,.535f},.084f,0);
        for (float d : {-1.f,1.f}) {
            oval(dark,{d*.08f,.657f,.352f},.027f,.032f,.021f);
            rod(ochre,{d*.08f,.186f,0},{d*.094f,.025f,.062f},.032f);
            oval(ochre,{d*.094f,.021f,.122f},.055f,.026f,.107f);
            if (k==HornedFalcon) rod(ivory,{d*.084f,.727f,.22f},{d*.16f,.91f,.17f},.041f,0);
        }
        if (k==Phoenix) rod(gold,{0,.725f,.21f},{0,.978f,-.01f},.068f,0);
    }
};
} // namespace

ModelData make_figure(Kind kind) {
    Sculpt shape;
    switch (kind) {
    case Silver: case Gold: case SideMover: case Tokin: shape.warrior(kind); break;
    case Lion: case Tiger: case Kirin: case FlyingStag: case FlyingOx: case FreeBoar: shape.beast(kind); break;
    case Phoenix: case HornedFalcon: case SoaringEagle: shape.bird(kind); break;
    default: throw std::invalid_argument("No procedural figure for this piece");
    }
    return std::move(shape.parts);
}

Texture2D make_finish(Kind kind) {
    // Subtle bands on armor, fine grain on fur and plumage. Seamless in U.
    const bool metal=kind==Gold || kind==Silver || kind==SideMover || kind==Tokin;
    auto image=GenImageColor(64,64,WHITE);
    for (int y=0;y<64;++y) for (int x=0;x<64;++x) {
        float grain=std::sin((x*5+y*13)*PI/32.f)*std::cos((x*11-y*17)*PI/32.f);
        float pattern=metal?std::cos(y*PI/4.f):grain;
        auto c=static_cast<unsigned char>(242+12*pattern);
        ImageDrawPixel(&image,x,y,{c,c,c,255});
    }
    auto tex=LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&tex);
    SetTextureFilter(tex,TEXTURE_FILTER_TRILINEAR);
    return tex;
}
} // namespace gui
