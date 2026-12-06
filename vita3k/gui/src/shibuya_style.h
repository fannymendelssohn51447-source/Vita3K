// Shibuya Edition additions, GPL-2.0-or-later (same license as Vita3K).
#pragma once
#include <algorithm>
#include <fstream>
#include <vector>
#include <imgui.h>

namespace gui::shibuya {
inline int palette = 0;
inline bool glossy = true, motion = true, backdrop = false, rotate_wallpapers = true;
inline bool loaded = false;
inline float custom[3] = { .98f, .69f, .85f };
inline std::vector<ImFont *> fonts;
inline const char *const names[] = { "Follow theme", "Lightning / Frost", "Jirachi / Starlight", "Cinnamoroll / Cloud", "Mew / Strawberry", "Celebi / Mint", "Lavender / Dream", "Custom color" };
inline constexpr int palette_count = 8;
inline ImFont *font(int index) {
    return index >= 0 && static_cast<std::size_t>(index) < fonts.size() ? fonts[index] : nullptr;
}
template<class Path> inline void load(const Path &path) {
    if (loaded) return;
    loaded = true;
    std::ifstream in((path / "shibuya-style.txt").string());
    int p = 0, g = 1, m = 1, b = 0, r = 1;
    if (in >> p >> g >> m >> b >> r) {
        palette = std::clamp(p, 0, palette_count - 1);
        glossy = g != 0; motion = m != 0; backdrop = b != 0; rotate_wallpapers = r != 0;
        float red, green, blue;
        if (in >> red >> green >> blue) {
            custom[0] = std::clamp(red, 0.f, 1.f);
            custom[1] = std::clamp(green, 0.f, 1.f);
            custom[2] = std::clamp(blue, 0.f, 1.f);
        }
    }
}
template<class Path> inline void save(const Path &path) {
    std::ofstream out((path / "shibuya-style.txt").string(), std::ios::trunc);
    if (out) out << palette << ' ' << glossy << ' ' << motion << ' ' << backdrop << ' ' << rotate_wallpapers << ' ' << custom[0] << ' ' << custom[1] << ' ' << custom[2] << '\n';
}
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
inline ImU32 bar(ImU32 theme_bar) {
    if (palette == 0 && (theme_bar & 0x00ffffffu) != 0) return theme_bar;
    if (palette == 0 || palette == 1) return IM_COL32(32,45,70,255);
    return ImGui::ColorConvertFloat4ToU32(lighten(accent(theme_bar),.20f));
}
inline ImU32 indicator(ImU32 theme_bar, ImU32 theme_indicator) {
    if (palette == 0 && (theme_bar & 0x00ffffffu) != 0) return theme_indicator;
    if (palette == 0 || palette == 1) return IM_COL32(238,247,255,255);
    return ImGui::ColorConvertFloat4ToU32(ink(accent(theme_bar)));
}
} // namespace gui::shibuya
