// Shibuya Edition additions, GPL-2.0-or-later.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <map>
#include <string>
#include <vector>
#include <cstdio>
#include <limits>

namespace gui::shibuya_layout {
constexpr int max_pages = 100;
constexpr int per_page = 10;
struct Placement { int page = -1; float x = -1.f, y = -1.f; };
struct Cell { std::string id; int page; int slot; int row_count; };
struct Point { float x,y; };
struct Nav { std::string id; int page; Point p; };
inline std::map<std::string,Placement> positions;
inline std::string active_key;
inline bool editing=false, snap=false;
inline std::string selected, dragging;
inline std::vector<Nav> navigation;
inline bool good_id(const std::string &id) { return !id.empty() && id.size()<=128 && id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")==std::string::npos; }
inline float norm(float x) { return std::isfinite(x) ? std::clamp(x,0.f,1.f) : .5f; }
inline std::string file_name(const std::string &key) {
    uint64_t h=14695981039346656037ULL;
    for(unsigned char c:key) { h^=c; h*=1099511628211ULL; }
    return "shibuya-layout-"+std::to_string(h)+".txt";
}
inline void write(std::ostream &out) {
    out<<"LAYOUT1 "<<snap<<'\n'<<std::setprecision(9);
    for(const auto &[id,p]:positions) if(good_id(id)) out<<id<<' '<<p.page<<' '<<p.x<<' '<<p.y<<'\n';
}
inline bool read(std::istream &in) {
    std::string magic; int sn; if(!(in>>magic>>sn)||magic!="LAYOUT1") return false;
    std::map<std::string,Placement> tmp; std::string id; Placement p;
    while(in>>id>>p.page>>p.x>>p.y) {
        if(tmp.size()>=10000) return false;
        if(!good_id(id)||p.page< -1||p.page>=max_pages||!std::isfinite(p.x)||!std::isfinite(p.y)) continue;
        if(p.x<0||p.y<0) p.x=p.y=-1.f; else {p.x=norm(p.x);p.y=norm(p.y);}
        tmp[id]=p;
    }
    positions=std::move(tmp); snap=sn!=0; return true;
}
template<class Path> bool save(const Path &path) {
    if(active_key.empty()) return false;
    const auto dest=path/file_name(active_key), temp=path/(file_name(active_key)+".tmp");
    {std::ofstream out(temp.string(),std::ios::trunc); if(!out) return false; write(out); out.close(); if(!out) return false;}
    return std::rename(temp.string().c_str(),dest.string().c_str())==0;
}
template<class Path> bool switch_to(const Path &path,const std::string &key) {
    if(key==active_key) return false;
    active_key=key; positions.clear(); snap=false; editing=false; selected.clear(); dragging.clear(); navigation.clear();
    std::ifstream in((path/file_name(key)).string()); if(in) read(in); return true;
}
// Reserve explicit pages first, then fill remaining slots in stable library order.
inline std::vector<Cell> assign(const std::vector<std::string> &ids) {
    std::vector<int> assigned(ids.size(),-1), counts(max_pages,0);
    for(size_t i=0;i<ids.size();++i) {auto it=positions.find(ids[i]); if(it!=positions.end()&&it->second.page>=0&&it->second.page<max_pages&&counts[it->second.page]<per_page) {assigned[i]=it->second.page; ++counts[assigned[i]];}}
    int free_page=0;
    for(size_t i=0;i<ids.size();++i) if(assigned[i]<0) {
        while(free_page<max_pages-1&&counts[free_page]>=per_page) ++free_page;
        if(counts[free_page]>=per_page) {++free_page; counts.push_back(0);}
        assigned[i]=free_page; ++counts[free_page];
    }
    std::vector<int> slots(counts.size(),0); std::vector<Cell> out; out.reserve(ids.size());
    for(size_t i=0;i<ids.size();++i) {int pg=assigned[i]; int slot=slots[pg]++; int base=slot<3?0:slot<7?3:7; int cap=slot<3?3:slot<7?4:3; out.push_back({ids[i],pg,slot,std::min(cap,counts[pg]-base)});}
    return out;
}
inline int page_count(const std::vector<Cell> &cells) { int n=1; for(const auto &c:cells)n=std::max(n,c.page+1);return n; }
inline const Cell *find(const std::vector<Cell> &cells,const std::string &id) {for(const auto &c:cells)if(c.id==id)return &c;return nullptr;}
inline bool move_page(const std::vector<Cell> &cells,const std::string &id,int target) {
    const auto *c=find(cells,id); if(!c||target<0||target>=max_pages||target==c->page||!good_id(id))return false;
    int count=0;for(const auto &a:cells)if(a.page==target)++count;
    if(count>=per_page)return false;
    // Pin the actual current pages to prevent an automatic app filling the vacated slot.
    for(const auto &a:cells)if(good_id(a.id)&&a.page<max_pages)positions[a.id].page=a.page;
    positions[id]={target,-1.f,-1.f};return true;
}
inline Point coordinate(float x,float y,bool snapping) {
    x=norm(x); y=norm(y); if(snapping){x=std::round(x*12.f)/12.f;y=std::round(y*8.f)/8.f;} return {x,y};
}
inline std::string neighbor(const std::string &id,int dx,int dy) {
    const Nav *cur=nullptr;for(const auto &n:navigation)if(n.id==id){cur=&n;break;}
    if(!cur)return id;
    const Nav *best=nullptr;float score=std::numeric_limits<float>::max();
    for(const auto &n:navigation)if(n.id!=id&&n.page==cur->page){
        const float x=n.p.x-cur->p.x,y=n.p.y-cur->p.y,forward=dx*x+dy*y,lateral=std::abs(dy*x-dx*y);
        if(forward<=.015f)continue;
        const float s=forward+2.8f*lateral;
        if(s<score){score=s;best=&n;}
    }
    if(best)return best->id;
    if(dy){int delta=max_pages+10000;score=std::numeric_limits<float>::max();
        for(const auto &n:navigation){int d=(n.page-cur->page)*dy;if(d<=0)continue;float s=std::abs(n.p.x-cur->p.x)+ (dy>0?n.p.y:1.f-n.p.y)*.35f;
            if(d<delta||(d==delta&&s<score)){delta=d;score=s;best=&n;}}
    }
    return best?best->id:id;
}
} // namespace gui::shibuya_layout
