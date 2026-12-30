#include "characters.hpp"
#include "figures.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>

namespace gui {
namespace {
namespace fs = std::filesystem;
using enum Kind;
constexpr std::pair<Kind,const char*> models[]{
    {Pawn,"HUH/huh.X"}, {GoBetween,"CHU/CHU.X"}, {Copper,"DOU/dou.X"},
    {Silver,nullptr}, {Gold,nullptr}, {Leopard,"HYO/hyo.X"}, {Tiger,nullptr},
    {Kirin,nullptr}, {Phoenix,nullptr}, {Lance,"KYO/kyo.X"}, {ReverseChariot,"HEN/hen.X"},
    {VerticalMover,"SHU/SHU.X"}, {SideMover,nullptr}, {Bishop,"KAK/kak.X"}, {Rook,"HIS/his.X"},
    {DragonHorse,"UMA/uma.X"}, {DragonKing,"RYU/ryu.X"}, {Queen,"HON/HON.X"},
    {Lion,nullptr}, {Elephant,"ZOU/zou.X"}, {King,"SHO/sho.X"}, {Tokin,nullptr},
    {FlyingStag,nullptr}, {WhiteHorse,"HAK/hak.X"}, {Whale,"KEI/kei.X"},
    {FlyingOx,nullptr}, {FreeBoar,nullptr}, {HornedFalcon,nullptr}, {SoaringEagle,nullptr},
    {Prince,"TAI/tai.X"}
};

Kind appearance(Kind k) {
    switch (k) {
    case PromotedGoBetween: return Elephant;
    case PromotedCopper: return SideMover;
    case PromotedSilver: return VerticalMover;
    case PromotedGold: return Rook;
    case PromotedLeopard: return Bishop;
    case PromotedKirin: return Lion;
    case PromotedPhoenix: return Queen;
    case PromotedBishop: return DragonHorse;
    case PromotedRook: return DragonKing;
    default: return k;
    }
}

Texture2D texture(const fs::path& path) {
    Texture2D tex{};
    if (path.extension()==".PPM") {
        // The one P6 skin uses a fixed-size, uncompressed RGB raster.
        std::ifstream in(path,std::ios::binary);
        std::string magic,comment;
        std::getline(in,magic);
        std::getline(in,comment);
        int w=0,h=0,maxval=0;
        in >> w >> h >> maxval;
        if (magic!="P6" || !comment.starts_with('#') || w!=64 || h!=128 || maxval!=255 || in.get()!='\n')
            throw std::runtime_error("Invalid leopard texture");
        std::vector<char> rgb(w*h*3);
        if (!in.read(rgb.data(),rgb.size())) throw std::runtime_error("Incomplete leopard texture");
        tex=LoadTextureFromImage({rgb.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8});
    } else if (path.filename()=="wood_eda.bmp") {
        Image image=LoadImage(path.string().c_str());
        if (!image.data) throw std::runtime_error("Missing tree texture");
        ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        ImageColorReplace(&image,BLACK,BLANK);
        tex=LoadTextureFromImage(image);
        UnloadImage(image);
    } else tex=LoadTexture(path.string().c_str());
    if (!tex.id) throw std::runtime_error("Cannot load "+path.string());
    GenTextureMipmaps(&tex);
    SetTextureFilter(tex,TEXTURE_FILTER_TRILINEAR);
    return tex;
}

void base(Vector3 at, float radius, float height, Color color) {
    DrawCylinder(at,radius,radius,height,32,color);
}
} // namespace

// LWS2X uses rigid parts: each vertex belongs to exactly one frame.
// The spare UV slot carries its joint index. Share one program across figures.
struct Characters::Skin {
    Shader program{};
    int location=-1;
    Skin() {
        static_assert(joint_limit==24);
        program=LoadShaderFromMemory(R"(#version 330
            in vec3 vertexPosition;
            in vec3 vertexNormal;
            in vec2 vertexTexCoord;
            in vec2 vertexTexCoord2;
            in vec4 vertexColor;
            uniform mat4 mvp;
            uniform mat4 joints[24];
            out vec2 fragTexCoord;
            out vec4 fragColor;
            void main() {
                mat4 bone=joints[int(vertexTexCoord2.x)];
                vec3 n=transpose(inverse(mat3(bone))) * vertexNormal;
                n=n/max(0.00001,length(n));
                vec3 light=vec3(-0.42,0.78,0.46);
                float oldLight=0.56+0.6*max(0.0,dot(vertexNormal,light));
                float newLight=0.56+0.6*max(0.0,dot(n,light));
                fragColor=vec4(vertexColor.rgb*newLight/oldLight,vertexColor.a);
                fragTexCoord=vertexTexCoord;
                gl_Position=mvp*bone*vec4(vertexPosition,1.0);
            }
        )",nullptr);
        location=GetShaderLocation(program,"joints[0]");
    }
    ~Skin() { UnloadShader(program); }
};

// Batch the originally separate limbs into one GPU mesh per figure.
struct Characters::Figure {
    Mesh mesh{};
    Material material{};
    float height=0;
    Rig rig;
    std::vector<Motion> clips;
    Matrix normalize{};
    const Skin* skin=nullptr;
    Figure(const ModelData& data, const fs::path& dir, bool fit=true, std::optional<Kind> generated={},
           Rig joints={}, const Skin* program=nullptr) : rig(std::move(joints)),skin(program) {
        Vector3 lo{1e6f,1e6f,1e6f}, hi=Vector3Negate(lo);
        std::string bitmap;
        int count=0;
        for (const auto& part : data) {
            if (!part.bitmap.empty()) bitmap=part.bitmap;
            for (const auto& v : part.vertices) {
                lo=Vector3Min(lo,v.point);
                hi=Vector3Max(hi,v.point);
            }
            count+=int(part.vertices.size()/4)*6;
        }
        if (count==0) throw std::runtime_error("Empty character mesh");
        Vector3 size=Vector3Subtract(hi,lo);
        Vector3 pivot=fit ? Vector3{(lo.x+hi.x)/2,lo.y,(lo.z+hi.z)/2} : Vector3{};
        float scale=fit ? std::min(.152f/std::max(size.x,size.z),.179f/size.y) : 1.f;
        height=size.y*scale;
        if (skin) {
            normalize=MatrixMultiply(MatrixTranslate(-pivot.x,-pivot.y,-pivot.z),MatrixScale(scale,scale,scale));
            auto undo=MatrixInvert(normalize);
            for (auto& node : rig) node.inverse_bind=MatrixMultiply(undo,node.inverse_bind);
        }
        Texture2D tex{};
        if (generated) tex=make_finish(*generated);
        else if (!bitmap.empty()) tex=texture(dir/bitmap);
        material=LoadMaterialDefault();
        if (tex.id) SetMaterialTexture(&material,MATERIAL_MAP_DIFFUSE,tex);
        mesh.vertexCount=count;
        mesh.triangleCount=count/3;
        mesh.vertices=static_cast<float*>(MemAlloc(count*3*sizeof(float)));
        mesh.texcoords=static_cast<float*>(MemAlloc(count*2*sizeof(float)));
        mesh.colors=static_cast<unsigned char*>(MemAlloc(count*4));
        if (skin) {
            mesh.texcoords2=static_cast<float*>(MemAlloc(count*2*sizeof(float)));
            mesh.normals=static_cast<float*>(MemAlloc(count*3*sizeof(float)));
        }
        int i=0;
        for (const auto& part : data) {
            for (std::size_t j=0;j<part.vertices.size();j+=4) {
                for (int k : {0,1,2,0,2,3}) {
                    const auto& v=part.vertices[j+k];
                    auto p=Vector3Scale(Vector3Subtract(v.point,pivot),scale);
                    mesh.vertices[3*i]=p.x;
                    mesh.vertices[3*i+1]=p.y;
                    mesh.vertices[3*i+2]=p.z;
                    mesh.texcoords[2*i]=v.uv.x;
                    mesh.texcoords[2*i+1]=v.uv.y;
                    if (skin) {
                        mesh.texcoords2[2*i]=float(part.joint);
                        mesh.texcoords2[2*i+1]=0;
                        mesh.normals[3*i]=v.normal.x;
                        mesh.normals[3*i+1]=v.normal.y;
                        mesh.normals[3*i+2]=v.normal.z;
                    }
                    float diffuse=Vector3DotProduct(v.normal,{-.42f,.78f,.46f});
                    float light=fit ? .56f+.6f*std::max(0.f,diffuse) : 1.f;
                    auto tint=[&](int x){return static_cast<unsigned char>(std::min(255.f,x*light));};
                    mesh.colors[4*i]=tint(part.color.r);
                    mesh.colors[4*i+1]=tint(part.color.g);
                    mesh.colors[4*i+2]=tint(part.color.b);
                    mesh.colors[4*i+3]=part.color.a;
                    ++i;
                }
            }
        }
        UploadMesh(&mesh,false);
    }
    ~Figure() { UnloadMesh(mesh); UnloadMaterial(material); }
    void draw(Vector3 p,float angle=0,float scale=1,Pose pose={}) const {
        auto world=MatrixMultiply(MatrixScale(scale,scale,scale),MatrixRotateY(angle));
        auto mat=material;
        if (skin && pose.motion) {
            auto joints=pose.motion->sample(rig,pose.frame,pose.weight);
            for (std::size_t i=0;i<rig.size();++i)
                joints[i]=MatrixMultiply(MatrixMultiply(rig[i].inverse_bind,joints[i]),normalize);
            mat.shader=skin->program;
            rlEnableShader(mat.shader.id);
            rlSetUniformMatrices(skin->location,joints.data(),int(joints.size()));
        }
        DrawMesh(mesh,mat,MatrixMultiply(world,MatrixTranslate(p.x,p.y,p.z)));
    }
};

Characters::Characters(const fs::path& dir) {
    skin=std::make_unique<Skin>();
    std::ofstream warnings;
    auto warn=[&](const std::string& message) {
        if (!warnings.is_open()) warnings.open(dir.parent_path().parent_path()/"chushogi-motion-error.log");
        warnings<<message<<'\n';
    };
    if (skin->location<0) warn("Cannot initialize animation shader");
    for (auto [kind,name] : models) {
        if (!name) {
            figures.emplace(kind,std::make_unique<Figure>(make_figure(kind),dir,true,kind));
            continue;
        }
        const auto path=dir/name;
        Rig rig;
        const bool animated=skin->location>=0 && std::ranges::find(catalog(),kind,&Take::kind)!=catalog().end();
        auto data=read_model(path,animated?&rig:nullptr);
        // CHU/DOU/HON and UMA/RYU respectively contain byte-identical base files.
        // Only vary their costume colors in memory so they can be told apart.
        for (auto& part : data) {
            if (part.name=="Matfuku" && kind==Copper) part.color={212,112,55,255};
            if (part.name=="Matfuku" && kind==Queen) part.color={175,77,168,255};
            if (part.name=="Materi" && kind==Queen) part.color={244,201,81,255};
            if (part.name=="Mathakuku_hifu" && kind==DragonKing) part.color={82,154,238,255};
            if (part.name=="Mathakuku_kura" && kind==DragonKing) part.color={233,169,42,255};
        }
        auto figure=std::make_unique<Figure>(data,path.parent_path(),true,std::nullopt,
                                             std::move(rig),animated?skin.get():nullptr);
        if (animated) for (const auto& take:catalog()) {
            if (take.kind!=kind) continue;
            try { figure->clips.push_back(read_motion(dir,take,figure->rig)); }
            catch (const std::exception& e) { warn(std::string(take.file)+" "+e.what()); }
        }
        figures.emplace(kind,std::move(figure));
    }
    const auto map=dir/"MAP";
    ModelData grass,wood,foliage;
    for (auto& part : read_model(map/"map.X")) {
        const bool ground=part.bitmap=="fild.bmp";
        for (auto& v : part.vertices) {
            // Level the tilted field for the same picking plane as the wooden board.
            auto p=Vector3Transform(v.point,MatrixRotateX(-.13439f));
            v.point={p.x*1.23f,ground ? 0.f : p.y*.65f,p.z*1.23f};
        }
        (ground?grass:part.bitmap.empty()?wood:foliage).push_back(std::move(part));
    }
    terrain=std::make_unique<Figure>(grass,map,false);
    trunks=std::make_unique<Figure>(wood,map,false);
    leaves=std::make_unique<Figure>(foliage,map,false);
}
Characters::~Characters()=default;

bool Characters::has(Kind k) const { return figures.contains(appearance(k)); }
const std::vector<Motion>& Characters::motions(Kind k) const { return figures.at(appearance(k))->clips; }
const Motion* Characters::find(Kind k,Action action) const {
    // Identical rigs can also use the CHU locomotion takes during a match.
    if ((appearance(k)==Copper || appearance(k)==Queen) &&
        (action==Action::Walk || action==Action::Run)) k=GoBetween;
    const auto& list=motions(k);
    auto it=std::ranges::find_if(list,[&](const Motion& m){return m.take.action==action;});
    return it==list.end()?nullptr:&*it;
}
bool Characters::generated(Kind k) const { return models[index(k)].second==nullptr; }
int Characters::index(Kind kind) const {
    for (int i=0;i<count();++i) if (models[i].first==appearance(kind)) return i;
    return 0;
}
int Characters::count() const { return int(std::size(models)); }
Kind Characters::kind(int index) const { return models[index].first; }

void Characters::field() const {
    auto p=center({1,1});
    const Vector3 mid{p.x+5.5f*pitch,surface-.001f,p.z+5.5f*pitch};
    // Continue the grass beyond the original irregular boundary in wide windows.
    const auto grass=terrain->material.maps[MATERIAL_MAP_DIFFUSE].texture;
    rlSetTexture(grass.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255,255,255,255);
    for (auto d : {Vector2{-1,-1},{-1,1},{1,1},{1,-1}}) {
        rlTexCoord2f(.5f+4*d.x,.5f+4*d.y);
        rlVertex3f(mid.x+16*d.x,mid.y-.01f,mid.z+16*d.y);
    }
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    terrain->draw(mid);
    trunks->draw(mid);
    // The transparent edges of the original leaf cards must not hide grid lines.
    rlDisableDepthMask();
    leaves->draw(mid);
    rlEnableDepthMask();
    DrawPlane({mid.x,surface-.0005f,mid.z},{12*pitch,12*pitch},{18,42,30,74});
    for (int i=0;i<=12;++i) {
        float d=pitch*(i-6);
        Color ink=(i==0 || i==12)?Color{244,218,144,255}:Color{255,240,183,162};
        float w=(i==0 || i==12)?.006f:.003f;
        DrawPlane({mid.x+d,surface,mid.z},{w,12*pitch},ink);
        DrawPlane({mid.x,surface,mid.z+d},{12*pitch,w},ink);
    }
}

void Characters::piece(const Assets& wood, Piece p, Vector3 at, float lift, Pose pose,float turn,float size) const {
    auto it=figures.find(appearance(p.kind));
    if (it==figures.end()) {
        wood.piece(p,at,float(p.kind>=Tokin),lift);
        return;
    }
    const bool black=p.side==Side::Black;
    at.y+=.002f;
    base(at,.078f*size,.003f,{15,22,21,170});
    at.y+=.004f+lift;
    base(at,.072f*size,.005f,black?Color{248,208,119,255}:Color{228,132,106,255});
    at.y+=.005f;
    base(at,.064f*size,.002f,black?Color{24,65,73,255}:Color{116,41,40,255});
    at.y+=.002f;
    it->second->draw(at,(black?PI:0.f)+turn,size,pose);
}

void Characters::exhibit(Kind kind,float angle,float scale,Pose pose,Vector2 offset) const {
    const auto& figure=figures.at(appearance(kind));
    rlSetClipPlanes(.1,80);
    Camera3D camera{{0,1.2f,4},{0,0,0},{0,1,0},GetScreenHeight()/(scale*255),CAMERA_ORTHOGRAPHIC};
    BeginMode3D(camera);
    auto projection=rlGetMatrixProjection();
    projection.m12+=2*offset.x/GetScreenWidth();
    projection.m13-=2*offset.y/GetScreenHeight();
    rlSetMatrixProjection(projection);
    // Give the whale room below its fins when it pitches down.
    Vector3 foot{0,kind==Whale?-.45f:-figure->height*3,0};
    base(Vector3Add(foot,{0,-.061f,0}),.57f,.045f,{28,51,56,255});
    base(Vector3Add(foot,{0,-.019f,0}),.56f,.015f,{216,172,95,255});
    base(Vector3Add(foot,{0,-.005f,0}),.54f,.005f,{53,79,81,255});
    if (kind==Whale) foot.y=-figure->height*3;
    figure->draw(foot,angle,6,pose);
    EndMode3D();
}
} // namespace gui
