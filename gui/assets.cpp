#include "assets.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace gui {
namespace {
// ASCII LWS2X files in DATA/NORMAL and DATA/CHAR.
class Reader {
    std::string_view text;
public:
    explicit Reader(std::string_view data) : text(data) {}
    void skip() {
        text.remove_prefix(std::min(text.size(), text.find_first_not_of(" \n\t\r;,")));
    }
    bool empty() { skip(); return text.empty(); }
    bool take(std::string_view token) {
        skip();
        if (!text.starts_with(token)) return false;
        text.remove_prefix(token.size());
        return true;
    }
    void expect(std::string_view token) {
        if (!take(token)) throw std::runtime_error("X: expected " + std::string(token));
    }
    std::string until(char delimiter) {
        skip();
        auto n = text.find(delimiter);
        if (n == text.npos) throw std::runtime_error("X: incomplete token");
        auto value = text.substr(0,n);
        text.remove_prefix(n+1);
        return std::string(value.substr(0, value.find_last_not_of(" \t\r\n")+1));
    }
    template<class T> T number() {
        skip();
        T v{};
        const auto [end,ec] = std::from_chars(text.data(), text.data()+text.size(), v);
        if (ec != std::errc{} || !std::isfinite(v)) throw std::runtime_error("X: invalid number");
        text.remove_prefix(end-text.data());
        return v;
    }
    int count() {
        int n = number<int>();
        if (n < 0 || n > 65536) throw std::runtime_error("X: invalid count");
        return n;
    }
    Vector3 point() {
        // Direct3D left-handed -> raylib right-handed.
        return {number<float>(), number<float>(), -number<float>()};
    }
    unsigned char channel() {
        return static_cast<unsigned char>(255 * std::clamp(number<float>(),0.f,1.f)+0.5f);
    }
    std::vector<Vector3> points() {
        std::vector<Vector3> values(count());
        for (auto& v : values) v = point();
        return values;
    }
    std::vector<std::vector<int>> faces() {
        std::vector<std::vector<int>> result(count());
        for (auto& face : result) {
            const int n = count();
            if (n < 3 || n > 16) throw std::runtime_error("X: invalid polygon");
            face.resize(n);
            for (int& i : face) i = count();
        }
        return result;
    }
};

// Same order and individual scales as lpNormalList / lpNormalScale in sh_norm.cpp.
constexpr const char* names[] = {
    "FUHYOU","CHUNIN","DOUSHO","GINSHO","KINSHO","MOUHYOU","MOUKO","KIRIN","HOUOU",
    "KYOSHA","HENSHA","SHUGYOU","OUGYOU","KAKUGYOU","HISHA","RYOUMA","RYUOU",
    "HONNO","SISI","SUIZOU","OUSHOU","shougiban","tatami"
};
constexpr float scales[] = {
    1,1.04f,1.08f,1.12f,1.12f,1.12f,1.12f,1.16f,1.16f,1.04f,1.08f,1.04f,
    1.04f,1.12f,1.12f,1.16f,1.16f,1.16f,1.16f,1.16f,1.20f
};
constexpr const char* labels[] = {
    "歩兵","仲人","銅将","銀将","金将","猛豹","盲虎","麒麟","鳳凰","香車","反車","竪行",
    "横行","角行","飛車","龍馬","龍王","奔王","獅子","酔象","玉将","と金","酔象","横行",
    "竪行","飛車","角行","飛鹿","獅子","奔王","白駒","鯨鯢","飛牛","奔猪","龍馬","龍王",
    "角鷹","飛鷲","太子"
};
static_assert(std::size(labels) == static_cast<int>(Kind::Count));
} // namespace

namespace {
using Materials = std::map<std::string,Part>;
Materials read_materials(Reader& r) {
    std::map<std::string,Part> materials;
    while (r.take("Material")) {
        const auto name = r.until('{');
        auto& mat = materials[name];
        mat.name = name;
        mat.color = {r.channel(),r.channel(),r.channel(),r.channel()};
        for (int i=0; i<7; ++i) r.number<float>(); // power, specular, emissive
        if (r.take("TextureFilename")) {
            r.expect("{"); r.expect("\"");
            mat.bitmap = r.until('"');
            if (mat.bitmap!="mou_kawa.PPM" && (!mat.bitmap.ends_with(".bmp") ||
                mat.bitmap.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.") != std::string::npos))
                throw std::runtime_error("X: invalid bitmap name");
            r.expect("}");
        }
        r.expect("}");
    }
    return materials;
}

void read_mesh(Reader& r, const Materials& materials, Matrix world, ModelData& result, int joint) {
    r.until('{'); // optional mesh name
    auto points = r.points();
    const auto faces = r.faces();
    r.expect("MeshMaterialList"); r.expect("{");
    ModelData model(r.count());
    std::vector<int> groups(r.count());
    for (auto& index : groups) index = r.count();
    if (groups.size()==1 && model.size()==1) groups.resize(faces.size(),groups.front());
    for (auto& part : model) {
        r.expect("{");
        part = materials.at(r.until('}'));
        part.joint = joint;
    }
    r.expect("}"); r.expect("MeshNormals"); r.expect("{");
    auto normals = r.points();
    const auto indices = r.faces();
    r.expect("}");
    std::vector<Vector2> uv(points.size());
    if (r.take("MeshTextureCoords")) {
        r.expect("{");
        uv.resize(r.count());
        for (auto& t : uv) t = {r.number<float>(),r.number<float>()};
        r.expect("}");
    }
    r.expect("}");
    for (auto& v : points) v=Vector3Transform(v,world);
    auto normal=MatrixTranspose(MatrixInvert(world));
    normal.m12=normal.m13=normal.m14=0;
    for (auto& n : normals) n=Vector3Normalize(Vector3Transform(n,normal));
    if (groups.size()!=faces.size() || indices.size()!=faces.size() || uv.size()!=points.size())
        throw std::runtime_error("X: inconsistent mesh data");
    for (std::size_t i=0; i<faces.size(); ++i) {
        auto& vertices = model.at(groups[i]).vertices;
        const auto& face = faces[i];
        for (std::size_t j=2; j<face.size(); j+=2) {
            // Reverse winding along with the Z reflection. Separate hard edges
            // from smoothed corners using the original per-corner normals.
            for (auto k : {std::size_t{0},std::min(j+1,face.size()-1),j,j-1}) {
                auto v = face[k];
                vertices.push_back({points.at(v),normals.at(indices[i].at(k)),uv.at(v)});
            }
        }
    }
    for (auto& part : model) result.push_back(std::move(part));
}

void read_nodes(Reader& r, const Materials& materials, Matrix parent, ModelData& result, int depth,
                Rig* rig, int joint) {
    if (depth>32) throw std::runtime_error("X: too many nested frames");
    while (!r.empty()) {
        if (r.take("Mesh")) read_mesh(r,materials,parent,result,joint);
        else if (r.take("Frame")) {
            auto name=r.until('{');
            r.expect("FrameTransformMatrix"); r.expect("{");
            // Row-vector DirectX matrices, with Z reflected on both sides.
            float m[16];
            for (float& v : m) v=r.number<float>();
            r.expect("}");
            Matrix local{m[0],m[4],-m[8],m[12], m[1],m[5],-m[9],m[13],
                        -m[2],-m[6],m[10],-m[14], m[3],m[7],-m[11],m[15]};
            Matrix world=MatrixMultiply(local,parent);
            int child=-1;
            if (rig) {
                if (rig->size()>=joint_limit) throw std::runtime_error("X: too many joints");
                child=int(rig->size());
                rig->push_back({name,joint,local,MatrixInvert(world)});
            }
            read_nodes(r,materials,world,result,depth+1,rig,child);
            r.expect("}");
        } else break;
    }
}
} // namespace

ModelData read_model(const std::filesystem::path& path, Rig* rig) {
    std::ifstream in(path, std::ios::binary);
    std::string data{std::istreambuf_iterator<char>(in), {}};
    const auto start = data.find("\nMaterial ");
    if (!data.starts_with("xof 0302txt ") || start == data.npos)
        throw std::runtime_error("Cannot load LWS2X file: " + path.string());
    Reader r(std::string_view(data).substr(start));
    const auto materials = read_materials(r);
    ModelData result;
    if (rig) rig->clear();
    read_nodes(r,materials,MatrixIdentity(),result,0,rig,-1);
    if (result.empty() || !r.empty()) throw std::runtime_error("X: unexpected content in "+path.string());
    return result;
}

Motion read_motion(const std::filesystem::path& directory, Take take,const Rig& rig) {
    // Use only the AnimationSet. Several CHU exports contain invalid normals
    // in their duplicate mesh, while the base model and keys are intact.
    std::ifstream in(directory/take.file,std::ios::binary);
    std::string data{std::istreambuf_iterator<char>(in),{}};
    auto pos=data.find("\nAnimationSet ");
    if (pos==data.npos || !data.starts_with("xof 0302txt "))
        throw std::runtime_error("X: missing animation set");
    Reader r(std::string_view(data).substr(pos));
    r.expect("AnimationSet");
    r.until('{');
    Motion motion{take,std::vector<Track>(rig.size())};
    std::vector<bool> found(rig.size());
    while (r.take("Animation")) {
        r.until('{');
        r.expect("{");
        auto name=r.until('}');
        if (auto prefix=name.find("_vrt_");prefix!=name.npos) name.replace(prefix,5,"_cpr_");
        auto it=std::ranges::find(rig,name,&Joint::name);
        if (it==rig.end()) throw std::runtime_error("X: unknown joint "+name);
        const auto index=it-rig.begin();
        if (found[index]) throw std::runtime_error("X: repeated joint");
        found[index]=true;
        auto& track=motion.tracks[index];
        while (r.take("AnimationKey")) {
            r.expect("{");
            int type=r.count(), count=r.count();
            if (!count || type>2 || (type==0 && !track.rotation.empty()) ||
                (type==1 && !track.scale.empty()) || (type==2 && !track.translation.empty()))
                throw std::runtime_error("X: invalid channel");
            for (int j=0;j<count;++j) {
                float frame=float(r.count());
                if (r.count()!=(type==0?4:3)) throw std::runtime_error("X: invalid animation key");
                motion.last=std::max(motion.last,frame);
                if (type==0) {
                    // DirectX retained-mode stores (w,x,y,z) in the inverse
                    // rotation convention. Conjugate and reflect Z together.
                    float w=r.number<float>();
                    auto v=r.point();
                    Quaternion q{v.x,v.y,v.z,w};
                    if (QuaternionLength(q)<.001f) throw std::runtime_error("X: invalid rotation");
                    track.rotation.push_back({frame,QuaternionNormalize(q)});
                } else if (type==1) {
                    Vector3 s{r.number<float>(),r.number<float>(),r.number<float>()};
                    if (std::min({s.x,s.y,s.z})<=0) throw std::runtime_error("X: invalid scale");
                    track.scale.push_back({frame,s});
                } else track.translation.push_back({frame,r.point()});
            }
            r.expect("}");
        }
        // Early HUH_04 contains 27 before 26. HUH_12 repeats frame 30.
        // Keep the final value for a duplicate timestamp without editing the file.
        auto order=[]<class T>(std::vector<Key<T>>& keys) {
            std::ranges::stable_sort(keys,{},&Key<T>::frame);
            auto first=std::unique(keys.rbegin(),keys.rend(),[](auto a,auto b){return a.frame==b.frame;});
            keys.erase(keys.begin(),first.base());
        };
        order(track.rotation);
        order(track.scale);
        order(track.translation);
        r.expect("}");
    }
    r.expect("}");
    if (!r.empty() || std::ranges::find(found,false)!=found.end())
        throw std::runtime_error("X: incomplete animation");
    return motion;
}

int model_index(Kind kind) {
    if (kind < Kind::Tokin) return static_cast<int>(kind);
    for (int i=0; i<21; ++i) if (promotion_of(static_cast<Kind>(i)) == kind) return i;
    throw std::invalid_argument("No model for piece");
}
const char* piece_name(Kind kind) { return labels[static_cast<int>(kind)]; }
Vector3 center(Square s) {
    return {0.0075f+(s.x-6.5f)*pitch, surface, -0.0067f+(s.y-6.5f)*pitch};
}

Assets::Assets(const std::filesystem::path& dir) {
    for (int i=0; i<23; ++i)
        models_[i] = read_model(dir / (std::string(names[i])+".X"));
    for (const auto& model : models_) for (const auto& part : model) {
        if (part.bitmap.empty() || textures_.contains(part.bitmap)) continue;
        auto tex = LoadTexture((dir/part.bitmap).string().c_str());
        if (!tex.id) throw std::runtime_error("Cannot load " + part.bitmap);
        GenTextureMipmaps(&tex);
        SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(tex, TEXTURE_WRAP_CLAMP);
        textures_.emplace(part.bitmap,tex);
    }
    // Soft contact shadow following the original pentagonal footprint.
    auto image = GenImageColor(96,96,BLANK);
    for (int y=0;y<96;++y) for (int x=0;x<96;++x) {
        float u = std::abs(x-47.5f), v = y-47.5f;
        float distance = std::max({u-24-v*0.16f, v-28, u*0.31f-v-30});
        ImageDrawPixel(&image,x,y,ColorAlpha({54,23,4,255},std::clamp(0.32f-distance*0.035f,0.f,0.55f)));
    }
    shadow_ = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(shadow_,TEXTURE_FILTER_BILINEAR);
}
Assets::~Assets() {
    for (auto& [key,t] : textures_) UnloadTexture(t);
    UnloadTexture(shadow_);
}

void Assets::draw(int index, float side, float flip, float light) const {
    const float c = std::cos(flip*PI), s = std::sin(flip*PI);
    for (const auto& part : models_[index]) {
        rlSetTexture(part.bitmap.empty() ? rlGetTextureIdDefault() : textures_.at(part.bitmap).id);
        rlBegin(RL_QUADS);
        for (const Vertex& v : part.vertices) {
            const auto n = v.normal;
            const float up = n.y*c + n.x*s;
            const float dot = 0.91f*up + side*(0.27f*n.z - 0.32f*(n.x*c-n.y*s));
            const float intensity = light*(0.53f+0.47f*std::clamp(dot,0.f,1.f));
            auto tint = [&](unsigned char x){return static_cast<unsigned char>(x*intensity);};
            rlColor4ub(tint(part.color.r),tint(part.color.g),tint(part.color.b),part.color.a);
            rlTexCoord2f(v.uv.x,v.uv.y);
            rlVertex3f(v.point.x,v.point.y,v.point.z);
        }
        rlEnd();
    }
    rlSetTexture(0);
}

void Assets::table() const {
    for (int i=-2; i<2; ++i) {
        rlPushMatrix();
        rlTranslatef((i+0.5f)*3.02f,-0.15f,0);
        rlRotatef(90,0,1,0);
        draw(22,1,0,0.76f);
        rlPopMatrix();
    }
    // Fade the board's shadow into the original tatami without baking it into the BMP.
    for (int i=0; i<24; ++i) {
        const float size = 2.44f + .032f*i;
        DrawPlane({.065f,.09f+.002f*i,.055f}, {size,size}, {24,14,5,13});
    }
    draw(21);
}

void Assets::piece(Piece p, Vector3 base, float flip, float lift) const {
    const int index = model_index(p.kind);
    const float scale = scales[index], side = p.side == Side::Black ? 1.f : -1.f;
    rlPushMatrix();
    rlTranslatef(base.x,base.y+0.001f,base.z);
    rlRotatef(side < 0 ? 180.f : 0.f,0,1,0);
    rlScalef(scale,scale,scale);
    rlPushMatrix();
    rlTranslatef(0.005f*side,0,0.005f*side);
    rlSetTexture(shadow_.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255,255,255,lift>0.05f?110:240);
    rlTexCoord2f(0,0); rlVertex3f(-.108f,0,-.108f);
    rlTexCoord2f(0,1); rlVertex3f(-.108f,0, .108f);
    rlTexCoord2f(1,1); rlVertex3f( .108f,0, .108f);
    rlTexCoord2f(1,0); rlVertex3f( .108f,0,-.108f);
    rlEnd();
    rlSetTexture(0);
    rlPopMatrix();
    // Turn a promoted piece over on its long axis, then rest its sloping face flat.
    rlTranslatef(0, .002f + .027f*flip + lift,0);
    rlRotatef(-6.7f*flip,1,0,0);
    rlRotatef(180*flip,0,0,1);
    draw(index,side,flip);
    rlPopMatrix();
}
} // namespace gui
