#pragma once
#include "HomesteadPage.h"
#include "Domain/Yard.h"

namespace rev::desk::timberyard {
inline std::string locked(const Story& s) {
    if(s.officer)return "Return to command to place a timber yard.";
    if(s.occupied())return "Work is suspended during occupation.";
    if(s.defense==Defense::Approaching)return "Wait for the defense to end before placing a timber yard.";
    if(s.site.active())return "Finish the current construction before choosing another site.";
    if(s.buildings.size()>=16)return "All village plots are in use.";
    if(!s.page && s.buildings.size()>=15 && !s.hasFarm())return "The last plot is reserved for a farm [1].";
    return {};
}
inline std::string problem(const Story& s,Point p) {
    const auto why=locked(s);
    if(!why.empty())return why;
    if(!homestead::onGrid(p))return "Choose a position on the village grid.";
    return s.yardProblem(p);
}
inline Point initial(const Story& s) {
    constexpr Point first{27,-14};
    if(yard::plotProblem(s,first).empty())return first;
    for(int y=11;y<=35;++y)for(int side:{-1,1})for(int x=-43;x<=28;++x) {
        const Point p{double(x),double(side*y)};
        if(yard::plotProblem(s,p).empty())return p;
    }
    return first;
}
inline int metres(const std::vector<Point>& path) {
    double length=0;
    for(size_t i=1;i<path.size();++i)length+=std::hypot(path[i].x-path[i-1].x,path[i].y-path[i-1].y);
    return int(std::ceil(length));
}
// Survey time is held. Cache this geometry list once, not on each painted frame.
inline std::vector<Point> clearSites(const Story& s) {
    std::vector<Point> east,west,result;
    for(int y=11;y<=35;++y)for(int side:{-1,1})for(int x=-43;x<=28;++x) {
        const Point p{double(x),double(side*y)};
        if(yard::plotProblem(s,p).empty())(x<0?west:east).push_back(p);
    }
    const auto sortNear=[](std::vector<Point>& points,Point anchor) {
        std::stable_sort(points.begin(),points.end(),[anchor](Point a,Point b) {
            return std::hypot(a.x-anchor.x,a.y-anchor.y)<std::hypot(b.x-anchor.x,b.y-anchor.y);
        });
    };
    sortNear(east,{27,-14});sortNear(west,{-11,-12});
    for(size_t i=0;i<std::max(east.size(),west.size());++i) {
        if(i<east.size())result.push_back(east[i]);
        if(i<west.size())result.push_back(west[i]);
    }
    return result;
}
template<class Art>
void preview(Art& a,const Story& s,Point p,int clearCount) {
    constexpr unsigned yardPine=0x142c2c,yardLeaf=0x28534b,yardPaper=0xfff8e9,yardMint=0xb7d0c7,
        yardGold=0xf3c379,yardDark=0x0e2020,yardClay=0x63392e;
    const auto why=problem(s,p);
    const bool geometry=homestead::onGrid(p) && yard::plotProblem(s,p).empty();
    const auto route=geometry?yard::deliveryPath(s,p):std::vector<Point>{};
    const int delivery=route.empty()?0:yard::deliveryTicks(route);
    a.panel({24,24,448,516},yardPine);
    a.block({24,24,448,3},yardGold);
    a.line(46,43,268,"VILLAGE WORKS    /    SURVEY",15,yardGold,true);
    a.line(332,43,122,"CLOCK HELD",15,yardMint,true);
    a.line(46,73,400,"The timber yard",28,yardPaper,true);
    a.block({46,116,402,1},yardLeaf);
    a.line(46,132,400,"Cost    /    "+number(yard::Timber)+" timber    "+number(yard::Funds)+" funds",19,yardPaper,true);
    a.line(46,162,400,"In store    /    "+number(s.town.timber)+" timber    "+number(s.town.funds)+" funds",16,yardMint);
    a.line(46,198,400,"2 BUILDERS    /    "+number(s.idleWorkers())+" AVAILABLE",15,yardMint,true);
    a.line(46,224,402,homestead::builders(s),18,yardPaper,true);
    a.line(46,258,400,geometry?"Cart route    /    "+number(metres(route))+" m    /    "+seconds(delivery):
        "Cart route    /    Choose a clear site",17,yardGold,true);
    a.line(46,286,400,geometry?"Ready in "+seconds(delivery+30*Hz)+" including 30s of building":
        "Delivery first, then 30s of building",16,yardMint);
    a.line(46,317,400,"4 work places    /    Starts without a crew",17,yardPaper,true);
    a.line(46,343,400,"Assign in J. Each arrived hand earns 0.12 timber/s.",15,yardMint);
    a.block({44,376,408,67},why.empty()?yardLeaf:yardClay);
    a.block({44,376,4,67},yardGold);
    if(why.empty()) {
        a.line(60,385,378,"Storage, work places and delivery path clear",16,yardPaper,true);
        a.line(60,411,378,"Site    /    "+number(int(p.x))+", "+number(int(p.y))+" m    /    Ready to build",16,yardPaper);
    } else a.prose(60,384,378,why,16,yardPaper);
    a.button({46,450,116,29},"Q","Prior",clearCount?"":"No clear grid site remains.");
    a.button({170,450,116,29},"E","Next",clearCount?"":"No clear grid site remains.");
    a.line(298,454,152,clearCount?number(clearCount)+" clear sites":"No clear sites",15,yardMint,true);
    a.block({44,482,408,48},yardDark);
    a.button({48,486,237,40},"Enter","Build timber yard",why);
    a.button({293,486,155,40},"Esc","Cancel");
}
} // namespace rev::desk::timberyard
