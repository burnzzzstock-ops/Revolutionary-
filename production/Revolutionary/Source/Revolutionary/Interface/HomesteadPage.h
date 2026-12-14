#pragma once
#include "Domain/Story.h"
#include "Domain/Homestead.h"
#include "FieldStatus.h"
#include <cmath>

// Pure presentation. No stock, elapsed time or builder identity is kept here.
namespace rev::desk::homestead {
inline std::string locked(const Story& s) {
    if(s.officer)return "Return to command to place a house.";
    if(s.occupied())return "Work is suspended during occupation.";
    if(s.defense==Defense::Approaching)return "Wait for the defense to end before placing a house.";
    if(s.buildings.size()>=16)return "All village plots are in use.";
    if(!s.page && s.buildings.size()>=15 && !s.hasFarm())return "The last plot is reserved for a farm [1].";
    return {};
}
inline bool onGrid(Point p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::abs(p.x)<1000. && std::abs(p.y)<1000.
        && p.x==std::round(p.x) && p.y==std::round(p.y);
}
inline std::string problem(const Story& s,Point p) {
    const auto why=locked(s);
    if(!why.empty())return why;
    if(!onGrid(p))return "Choose a position on the village grid.";
    return s.houseProblem(p);
}
inline Point initial(const Story& s) {
    // Try the close road frontage first. Subsequent households can use
    // another opening instead of landing on the previous foundation.
    constexpr Point first{-11,-12};
    if(home::plotProblem(s,first).empty())return first;
    for(int y=11;y<=35;++y)for(int side:{-1,1})for(int x=-43;x<=28;++x) {
        const Point test{double(x),double(side*y)};
        if(home::plotProblem(s,test).empty())return test;
    }
    return first;
}
inline std::string builders(const Village& v) {
    const int first=v.workers()-v.idleWorkers();
    if(!v.site.active() && v.idleWorkers()<2)return "Release two hands in the Work Book [J].";
    const int a=v.site.active()?v.site.crew[0]:v.laborOrder[first];
    const int b=v.site.active()?v.site.crew[1]:v.laborOrder[first+1];
    return v.civilianName(a)+"   /   "+v.civilianName(b);
}
inline std::string stage(const Village& v) {
    if(v.defense==Defense::Approaching)return "On hold";
    if(v.site.kind==Kind::Lumber) {
        if(v.site.elapsed<home::delivery(v.site))return "Yard delivery";
        if(v.site.elapsed<home::frameAt(v.site))return "Yard foundation";
        return "Yard timber frame";
    }
    switch(v.site.stage()) {
        case 0:return "Delivery";
        case 1:return "Foundation";
        default:return "Timber frame";
    }
}
inline std::string remaining(const Village& v) {
    return seconds(home::duration(v.site)-v.site.elapsed);
}

template<class Art>
void preview(Art& a,const Story& s,Point p) {
    constexpr unsigned swatchPine=0x142c2c, swatchLeaf=0x28534b, swatchPaper=0xfff8e9, swatchMint=0xb7d0c7,
                       swatchGold=0xf3c379, swatchDark=0x0e2020, swatchClay=0x63392e;
    const auto why=problem(s,p);
    a.panel({24,24,448,454},swatchPine);
    a.block({24,24,448,3},swatchGold);
    a.line(46,43,268,"VILLAGE WORKS    /    PREVIEW",15,swatchGold,true);
    a.line(332,43,122,"CLOCK HELD",15,swatchMint,true);
    a.line(46,73,315,"New homestead",28,swatchPaper,true);
    a.line(371,80,78,seconds(home::Duration),19,swatchGold,true);
    a.block({46,118,402,1},swatchLeaf);
    a.line(46,130,400,"Cost    /    "+number(home::Timber)+" timber    "+number(home::Funds)+" funds",19,swatchPaper,true);
    a.line(46,160,400,"In store    /    "+number(s.town.timber)+" timber    "+number(s.town.funds)+" funds",16,swatchMint);
    a.line(46,191,400,"Room for "+number(home::NewResidents)+" more workers on completion",17,swatchGold,true);
    a.line(46,224,400,"2 BUILDERS    /    "+number(s.idleWorkers())+" AVAILABLE",15,swatchMint,true);
    a.line(46,250,402,builders(s),18,swatchPaper,true);
    a.block({44,288,408,68},why.empty()?swatchLeaf:swatchClay);
    a.block({44,288,4,68},swatchGold);
    if(why.empty()) {
        a.line(60,297,378,"Clear entrance and road access",17,swatchPaper,true);
        a.line(60,323,378,"Site    /    "+number(int(p.x))+", "+number(int(p.y))+" m     /     Ready to build",16,swatchPaper);
    } else a.prose(60,296,378,why,16,swatchPaper);
    a.line(46,367,405,"Move with mouse or arrows. Click to build.",16,swatchMint);
    a.block({44,401,408,60},swatchDark);
    a.button({48,405,237,52},"Enter","Build house",why);
    a.button({293,405,155,52},"Esc","Cancel");
}
} // namespace rev::desk::homestead
