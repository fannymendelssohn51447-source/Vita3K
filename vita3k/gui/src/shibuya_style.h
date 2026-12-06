// Shibuya Edition additions, GPL-2.0-or-later (same license as Vita3K).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <fstream>
#include <vector>
#include <imgui.h>

namespace gui::shibuya {
inline int palette = 0;
inline bool glossy = true, motion = true, backdrop = false, rotate_wallpapers = true;
inline bool loaded = false;
inline float custom[3] = { .98f, .69f, .85f };
inline std::vector<ImFont *> fonts;
inline constexpr int font_count = 10;
inline std::array<std::vector<ImFont *>, font_count> couture_fonts;
inline const char *const font_names[] = {"Original Vita", "Android regular", "Nunito", "Quicksand", "Comfortaa", "Montserrat", "Poppins", "Raleway", "Josefin Sans", "Custom font"};
inline const char *const font_files[] = {"", "", "Nunito.ttf", "Quicksand.ttf", "Comfortaa.ttf", "Montserrat.ttf", "Poppins.ttf", "Raleway.ttf", "JosefinSans.ttf", "Custom.ttf"};
inline const char *const finish_names[] = {"Classic Vita", "Crystal", "Pearlescent", "Strawberry", "Milky", "Iridescent", "Golden", "Jelly", "Matte", "Imported finish"};
inline int finish = 1, font_choice = 2, animation = 0;
inline float gloss = 1.f, opacity = .46f, diameter = 89.f, shadow = 1.f, inset = .82f, glow = .6f;
inline float label_size_factor = 1.f, label_shadow = .75f, bar_alpha = 1.f, dim = 0.f, spacing = 1.f;
inline bool labels = true, custom_label = false, profiles = true;
inline float label_rgb[3] = {1.f,1.f,1.f};
inline float imported[6] = {.65f,.82f,1.f,.8f,.65f,.7f}; // RGB, gloss, opacity, rim
inline std::string active_profile;
inline std::string message;
inline constexpr const char *asset_dir = "/sdcard/Android/data/org.vita3k.emulator.debug/files/shibuya-assets";
inline ImFont *choice_font(int family, int level) {
    if (family == 1) return level >= 0 && static_cast<std::size_t>(level) < fonts.size() ? fonts[level] : nullptr;
    if (family < 2 || family >= font_count) return nullptr;
    const auto &v = couture_fonts[family];
    return level >= 0 && static_cast<std::size_t>(level) < v.size() ? v[level] : nullptr;
}
inline const char *const names[] = { "Follow theme", "Lightning / Frost", "Jirachi / Starlight", "Cinnamoroll / Cloud", "Mew / Strawberry", "Celebi / Mint", "Lavender / Dream", "Custom color" };
inline constexpr int palette_count = 8;
inline ImFont *font(int index) {
    if (font_choice == 0) return nullptr;
    if (auto *f = choice_font(font_choice, index)) return f;
    return choice_font(1, index);
}
// Retain the v1.0 prefix so existing preferences can be imported.
inline void write_style(std::ostream &out) {
    out << palette << ' ' << glossy << ' ' << motion << ' ' << backdrop << ' ' << rotate_wallpapers << ' ' << custom[0] << ' ' << custom[1] << ' ' << custom[2] << '\n';
    out << "COUTURE1 " << finish << ' ' << font_choice << ' ' << animation << ' ' << gloss << ' ' << opacity << ' ' << diameter << ' ' << shadow << ' ' << inset << ' ' << glow << ' ' << label_size_factor << ' ' << label_shadow << ' ' << bar_alpha << ' ' << dim << ' ' << spacing << ' ' << labels << ' ' << custom_label << ' ' << profiles;
    for (float v : label_rgb) out << ' ' << v;
    for (float v : imported) out << ' ' << v;
    out << '\n';
}
inline float safe(float v, float lo=0.f, float hi=1.f) { return std::isfinite(v) ? std::clamp(v,lo,hi) : lo; }
inline bool read_style(std::istream &in) {
    int p,g,m,b,r; float red,green,blue;
    if (!(in >> p >> g >> m >> b >> r >> red >> green >> blue)) return false;
    palette=std::clamp(p,0,palette_count-1); glossy=g!=0; motion=m!=0; backdrop=b!=0; rotate_wallpapers=r!=0;
    custom[0]=safe(red); custom[1]=safe(green); custom[2]=safe(blue);
    std::string marker;
    if (!(in >> marker) || marker != "COUTURE1") return true;
    int f,ft,a,l,cl,pr; float v[11], rgb[3], imp[6];
    if (!(in >> f >> ft >> a)) return true;
    for (float &x : v) if (!(in >> x)) return true;
    if (!(in >> l >> cl >> pr)) return true;
    for (float &x : rgb) if (!(in >> x)) return true;
    for (float &x : imp) if (!(in >> x)) return true;
    finish=std::clamp(f,0,9); font_choice=std::clamp(ft,0,font_count-1); animation=std::clamp(a,0,3);
    gloss=safe(v[0]); opacity=safe(v[1],.1f,1.f); diameter=safe(v[2],60.f,110.f); shadow=safe(v[3]); inset=safe(v[4],.58f,1.f); glow=safe(v[5]); label_size_factor=safe(v[6],.7f,1.3f); label_shadow=safe(v[7]); bar_alpha=safe(v[8],.25f,1.f); dim=safe(v[9],0.f,.65f); spacing=safe(v[10],.72f,1.f);
    labels=l!=0; custom_label=cl!=0; profiles=pr!=0;
    for(int i=0;i<3;++i) label_rgb[i]=safe(rgb[i]);
    for(int i=0;i<6;++i) imported[i]=safe(imp[i]);
    return true;
}
inline std::string profile_file(const std::string &key) {
    uint64_t hash=14695981039346656037ULL;
    for(unsigned char c:key) { hash^=c; hash*=1099511628211ULL; }
    return "shibuya-profile-"+std::to_string(hash)+".txt";
}
template<class Path> inline void save(const Path &path) {
    std::ofstream out((path / "shibuya-style.txt").string(),std::ios::trunc); if(out) write_style(out);
    if(profiles && !active_profile.empty()) { std::ofstream profile((path / profile_file(active_profile)).string(),std::ios::trunc); if(profile) write_style(profile); }
}
template<class Path> inline void load(const Path &path) {
    if(loaded) return;
    loaded=true;
    std::ifstream in((path / "shibuya-style.txt").string()); read_style(in);
}
template<class Path> inline void switch_profile(const Path &path,const std::string &key) {
    if(active_profile==key) return;
    if(!active_profile.empty() && profiles) save(path);
    active_profile=key;
    if(profiles) { std::ifstream in((path / profile_file(key)).string()); const bool enabled=profiles; read_style(in); profiles=enabled; }
}
inline void reset_couture() {
    finish=1; font_choice=2; animation=0; gloss=1.f; opacity=.46f; diameter=89.f; shadow=1.f; inset=.82f; glow=.6f;
    label_size_factor=1.f; label_shadow=.75f; bar_alpha=1.f; dim=0.f; spacing=1.f; labels=true; custom_label=false; glossy=true; motion=true;
}
inline bool import_finish() {
    std::ifstream in(std::string(asset_dir)+"/custom.finish"); float v[6];
    for(float &x:v) if(!(in>>x) || !std::isfinite(x) || x<0.f || x>1.f) return false;
    for(int i=0;i<6;++i) imported[i]=v[i];
    finish=9; gloss=imported[3]; opacity=std::max(.1f,imported[4]); return true;
}
inline bool export_profile() { std::ofstream out(std::string(asset_dir)+"/appearance.txt",std::ios::trunc); if(!out) return false; write_style(out); return static_cast<bool>(out); }
inline bool import_profile() { std::ifstream in(std::string(asset_dir)+"/appearance.txt"); return read_style(in); }
inline ImVec4 accent(ImU32 theme_bar) {
    switch (palette) {
    case 1: return ImVec4(.62f,.80f,.99f,1.f);
    case 2: return ImVec4(1.f,.89f,.56f,1.f);
    case 3: return ImVec4(.66f,.88f,1.f,1.f);
    case 4: return ImVec4(1.f,.68f,.83f,1.f);
    case 5: return ImVec4(.67f,.93f,.79f,1.f);
    case 6: return ImVec4(.83f,.75f,1.f,1.f);
    case 7: return ImVec4(.40f+.60f*custom[0],.40f+.60f*custom[1],.40f+.60f*custom[2],1.f);
    default: {
        auto c = ImGui::ColorConvertU32ToFloat4(theme_bar);
        if (c.x+c.y+c.z < .15f) return ImVec4(.72f,.82f,.98f,1.f);
        return ImVec4(.55f+.45f*c.x,.55f+.45f*c.y,.55f+.45f*c.z,1.f);
    }
    }
}
inline ImVec4 ink(const ImVec4 &a) { return ImVec4(.15f+.17f*a.x,.12f+.17f*a.y,.20f+.17f*a.z,1.f); }
inline ImVec4 lighten(const ImVec4 &a, float t) { return ImVec4(a.x+(1.f-a.x)*t,a.y+(1.f-a.y)*t,a.z+(1.f-a.z)*t,a.w); }
inline ImU32 bar_base(ImU32 theme_bar) {
    if (palette == 0 && (theme_bar & 0x00ffffffu) != 0) return theme_bar;
    if (palette == 0 || palette == 1) return IM_COL32(32,45,70,255);
    return ImGui::ColorConvertFloat4ToU32(lighten(accent(theme_bar),.20f));
}
inline ImU32 bar(ImU32 theme_bar) { return (bar_base(theme_bar) & 0x00ffffffu) | (static_cast<ImU32>(bar_alpha*255.f)<<24); }
inline ImU32 indicator(ImU32 theme_bar, ImU32 theme_indicator) {
    if (palette == 0 && (theme_bar & 0x00ffffffu) != 0) return theme_indicator;
    if (palette == 0 || palette == 1) return IM_COL32(238,247,255,255);
    return ImGui::ColorConvertFloat4ToU32(ink(accent(theme_bar)));
}
// Analytic glass: tapered curved bands, layered edge reflection and a specular cap.
struct Shell { ImVec4 tint; float specular, rim, fill; };
inline Shell shell(const ImVec4 &accent_color) {
    switch(finish) {
    case 0: return {{.87f,.94f,1.f,1.f},.95f,.85f,.72f};
    case 1: return {{.72f,.89f,1.f,1.f},1.f,1.f,.52f};
    case 2: return {{.94f,.82f,.98f,1.f},.85f,.9f,.95f};
    case 3: return {{1.f,.57f,.75f,1.f},.9f,.8f,.85f};
    case 4: return {{.95f,.98f,1.f,1.f},.75f,.72f,1.f};
    case 5: return {{.79f,.74f,1.f,1.f},.9f,1.f,.76f};
    case 6: return {{1.f,.84f,.43f,1.f},.95f,.9f,.85f};
    case 7: return {{.65f,.96f,.78f,1.f},.95f,.65f,.8f};
    case 8: return {accent_color,0.f,.1f,.95f};
    default:return {{imported[0],imported[1],imported[2],1.f},1.f,imported[5],.85f};
    }
}
inline ImU32 rgba(float r,float g,float b,float a) { return ImGui::ColorConvertFloat4ToU32(ImVec4(safe(r),safe(g),safe(b),safe(a))); }
inline void band(ImDrawList *dl, ImVec2 c,float rx,float ry,float y0,float y1,ImU32 color) {
    const float a=rx*std::sqrt(std::max(0.f,1.f-y0*y0)), b=rx*std::sqrt(std::max(0.f,1.f-y1*y1));
    dl->AddQuadFilled(ImVec2(c.x-a,c.y+y0*ry),ImVec2(c.x+a,c.y+y0*ry),ImVec2(c.x+b,c.y+y1*ry),ImVec2(c.x-b,c.y+y1*ry),color);
}
inline void arc(ImDrawList *dl,ImVec2 c,float r,float a,float b,ImU32 color,float width) {
    if(r<=0 || width<=0) return;
    dl->PathArcTo(c,r,a,b,24); dl->PathStroke(color,ImDrawFlags_None,width);
}
inline void glass_base(ImDrawList *dl, ImVec2 c,float r,float unit,const ImVec4 &accent_color,float fade) {
    if(!glossy) return;
    const auto m=shell(accent_color);
    for(int i=6;i>=1;--i) dl->AddCircleFilled(ImVec2(c.x,c.y+4.f*unit),r+i*.65f*unit,rgba(0,0,.04f,shadow*.055f*fade),48);
    dl->AddCircleFilled(c,r,rgba(m.tint.x*.63f,m.tint.y*.70f,m.tint.z*.82f,opacity*m.fill*fade),64);
    for(int i=0;i<28;++i) {
        float y0=-1.f+2.f*i/28.f,y1=-1.f+2.f*(i+1)/28.f;
        float light=(1.f-y0)*.5f;
        const float k=.58f+.42f*light;
        band(dl,c,r-.45f*unit,r-.45f*unit,y0,y1,rgba(m.tint.x*k,m.tint.y*k,m.tint.z*k,opacity*.62f*fade));
    }
}
inline void glass_top(ImDrawList *dl,ImVec2 c,float r,float unit,const ImVec4 &accent_color,float fade,bool focused) {
    if(!glossy) return;
    const auto m=shell(accent_color); const float g=gloss*m.specular*fade;
    if(g>0.f) {
        // Convex, tapered upper reflection; dark lower lens gradient, not a flat ellipse sticker.
        for(int i=0;i<24;++i) {
            float y0=-1.f+2.f*i/24.f,y1=-1.f+2.f*(i+1)/24.f;
            float a=(1.f-(y0+1.f)*.5f); a=a*a;
            band(dl,ImVec2(c.x-r*.06f,c.y-r*.43f),r*.78f,r*.43f,y0,y1,rgba(1,1,1,g*(.08f+.62f*a)));
        }
        for(int i=0;i<12;++i) {
            float y0=.08f+.88f*i/12.f,y1=.08f+.88f*(i+1)/12.f;
            band(dl,c,r*.97f,r*.97f,y0,y1,rgba(.06f,.09f,.19f,g*.24f*y0*y0));
        }
        dl->AddCircleFilled(ImVec2(c.x-r*.39f,c.y-r*.69f),r*.065f,rgba(1,1,1,.9f*g),24);
        arc(dl,c,r*.94f,3.55f,5.38f,rgba(1,1,1,.86f*g),std::max(1.f,1.75f*unit));
        arc(dl,c,r*.91f,.50f,2.62f,rgba(m.tint.x,m.tint.y,m.tint.z,.8f*g),std::max(1.f,2.1f*unit));
        if(finish==5) {
            arc(dl,c,r*.95f,0.f,1.52f,rgba(.97f,.65f,.88f,.8f*g),2.f*unit);
            arc(dl,c,r*.95f,1.55f,3.12f,rgba(.50f,.95f,1.f,.8f*g),2.f*unit);
        }
    }
    dl->AddCircle(c,r-.65f*unit,rgba(1,1,1,m.rim*.72f*fade),64,std::max(.8f,1.1f*unit));
    dl->AddCircle(c,r-2.15f*unit,rgba(.16f,.23f,.34f,m.rim*.26f*fade),64,std::max(.6f,.8f*unit));
    if(focused && glow>0.f) for(int i=3;i>=1;--i) dl->AddCircle(c,r+(i*1.8f)*unit,rgba(accent_color.x,accent_color.y,accent_color.z,glow*.55f/i),64,2.f*unit);
}
} // namespace gui::shibuya
