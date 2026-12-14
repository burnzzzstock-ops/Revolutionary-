#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

// Alder Brook, in stage metres. Generate once for the static instance batches.
// The source assets are rooted at grade. No simulation or save state is consumed.
namespace rev::woods {
enum class Species { Oak, Maple, Pine, Shrub, Grass, Reed, Stone };
struct Specimen { Species kind; double x,y,z,yaw,sx,sy,sz; };

namespace plan {
struct Site { double x,y; };
inline constexpr Site Lots[]={
    {-23,-12},{-23,13},{17,15},{15,-12},{-9,12},{4,13},
    {-34,26},{-20,26},{-6,26},{8,26},{22,26},
    {-34,-26},{-20,-26},{-6,-26},{8,-26},{22,-26}
};

// Additional clearance is measured outside each entire working area. Reserve
// future construction and crop beds now, so planting needn't change on a build.
inline bool openLand(double x,double y,double margin) {
    const double ay=std::abs(y), river=std::abs(x-38.);
    if(x< -118 || x>134 || ay>87 || ay<3.45+margin || river<3.71+margin) return false;
    // Both draft teams swing off the centerline at the stops.
    if(((x> -3.-margin && x<8.+margin) || (x>48.-margin && x<59.+margin)) && ay<7.+margin) return false;
    if(river<7.5+margin && ay<6.35+margin) return false;
    if(std::abs(x)<5.6+margin && y<0 && y> -10.6-margin) return false;
    if(std::abs(x-56.)<5.6+margin && y>0 && y<11.4+margin) return false;
    if(x> -43.-margin && x< -5.+margin && std::abs(ay-19.5)<.7+margin) return false;
    if(x> -43.-margin && x< -14.+margin && std::abs(ay-4.55)<.66+margin) return false;
    if(std::abs(x+42.)<.76+margin && ay<32.+margin) return false;
    if(ay>32.5+margin || x>29.+margin || x< -53.-margin) return true;
    for(const auto& lot:Lots) {
        if(y*lot.y<=0) continue;
        const double dx=std::abs(x-lot.x),dy=std::abs(y-lot.y);
        if(dx<6.58+margin && dy<6.18+margin) return false;
        if(dx<1.68+margin && ay<std::abs(lot.y)) return false;
        if(lot.x< -21. && std::abs(x-lot.x+12.4)<6.52+margin && dy<6.42+margin) return false;
    }
    return true;
}

struct Seed {
    std::uint32_t state;
    double roll() {
        // Fixed unsigned arithmetic instead of implementation-specific distributions.
        state^=state<<13; state^=state>>17; state^=state<<5;
        return double(state>>8)/16777216.;
    }
    double range(double lo,double hi) { return lo+(hi-lo)*roll(); }
    Site scatter(double x,double y,double a,double b) {
        const double angle=roll()*6.283185307179586, r=std::sqrt(roll());
        return {x+r*a*std::cos(angle),y+r*b*std::sin(angle)};
    }
};

inline void canopy(std::vector<Specimen>& out) {
    Seed rng{17750419};
    auto sapling=[&](double x,double y,bool edge) {
        if(!openLand(x,y,3.05) || std::abs(y)<8.7) return;
        // Keep the bridge, company store, officer and low tracking camera clear.
        if(x> -54 && x<90 && std::abs(y)<(y>0?22.:14.)) return;
        const double maturity=rng.range(edge?.74:.78,edge?1.04:1.31);
        for(const auto& other:out) {
            const double dx=x-other.x,dy=y-other.y;
            const double spacing=2.28*(maturity+other.sx);
            if(dx*dx+dy*dy<spacing*spacing) return;
        }
        // Groves of related trees, with more conifers on the outer ridges.
        const double pocket=std::sin(.081*x+.13*y)+.7*std::sin(.153*x-.087*y);
        const double pine=edge?.05:.37+.18*pocket;
        const Species tree=rng.roll()<pine ? Species::Pine :
            (rng.roll()<.54-.21*pocket?Species::Oak:Species::Maple);
        out.push_back({tree,x,y,-.01,rng.roll()*360,maturity,maturity*rng.range(.91,1.07),
                       maturity*rng.range(.91,1.12)});
    };
    // Selected shade trees at the western paddock and river bends. Avoid a
    // symmetrical avenue and leave the overhead foreground open near town.
    constexpr Site shade[]={{-48,-10},{-53,-16},{-56,10},{-60,17},{-61,-26},
        {-29,-36},{-11,-37},{2,-39},{14,-36},{29,-20},{30,27},{46,-18},
        {48,25},{54,-23},{65,-17},{68,23},{74,-24},{78,29},{89,-13}};
    for(auto p:shade) sapling(p.x,p.y,true);
    // Two staggered, wandering belts on each side of the valley. Scattered
    // secondary stands fill the distance without closing the road corridor.
    for(int layer=0;layer<3;++layer) {
        for(double side:{-1.,1.}) {
            for(double x=-106.+rng.roll()*5.;x<119.;x+=rng.range(4.6,7.5)) {
                const double ripple=5.*std::sin(x*.078+side)+2.5*std::sin(x*.207);
                const double y=side*(46.+layer*8.7+ripple+rng.range(-3.,3.));
                sapling(x,y,false);
            }
            for(double y=-65.+rng.roll()*5.;y<68.;y+=rng.range(4.6,7.3)) {
                const double x=(side>0?104.:-86.)+side*(layer*8.4+4.7*std::sin(.14*y)+rng.range(-3.,3.));
                sapling(x,y,false);
            }
        }
    }
    for(int attempt=0;attempt<3200 && out.size()<597;++attempt) {
        const double x=rng.range(-115.,132.),y=rng.range(-79.,79.);
        const double fringe=std::abs(y)+4.7*std::sin(.083*x+.05*y)+2.3*std::sin(.24*x);
        if(fringe<39. && x> -73.+6.*std::cos(.19*y) && x<94.+6.*std::sin(.23*y)) continue;
        if(fringe<51. && x> -85. && x<107. && rng.roll()<.61) continue;
        sapling(x,y,false);
    }
}

inline void scrub(std::vector<Specimen>& out) {
    Seed rng{17750708};
    // Local clumps along outcrops. A common strike and partial burial connect
    // the individual pieces. Avoid high silhouettes anywhere near the road.
    for(int i=0;i<238;++i) {
        const double x=rng.range(-94.,112.),y=rng.range(-59.,59.);
        if(!openLand(x,y,1.55) || std::abs(y)<9.) continue;
        const bool stone=i%4==0;
        const double angle=rng.roll()*180., mass=rng.range(.72,1.39);
        const int count=3+int(rng.roll()*5);
        for(int j=0;j<count;++j) {
            const Site p=rng.scatter(x,y,3.8,2.7);
            if(!openLand(p.x,p.y,1.08) || std::abs(p.y)<7.5) continue;
            const double scale=mass*(j==0?1.:rng.range(.37,.86));
            if(stone && j<4)
                out.push_back({Species::Stone,p.x,p.y,-.01-.19*scale,angle+rng.range(0.,32.),
                               1.43*scale,scale,rng.range(.67,1.12)*scale});
            else
                out.push_back({Species::Shrub,p.x,p.y,-.01,rng.roll()*360,
                               scale,scale*rng.range(.78,1.12),scale*rng.range(.68,1.06)});
        }
    }
}

inline void banks(std::vector<Specimen>& out) {
    Seed rng{17750903};
    for(double side:{-1.,1.}) {
        const double edge=38.+side*3.5;
        for(double y=-84.;y<84.;y+=rng.range(1.45,4.65)) {
            const int count=6+int(rng.roll()*18);
            const double tide=rng.range(-.62,.32);
            const double size=rng.range(.72,1.17);
            for(int j=0;j<count;++j) {
                const Site p=rng.scatter(tide,y,.62,2.2);
                if(std::abs(p.y)<6.45) continue;
                const double s=size*rng.range(.62,1.19);
                if(j<2 && rng.roll()<.61) {
                    const double d=rng.range(-.46,.55);
                    out.push_back({Species::Stone,edge+side*d,p.y,d<0?-.30:-.10,rng.roll()*360,
                                   .88*s,.63*s,.45*s});
                } else {
                    out.push_back({Species::Reed,edge+side*p.x,p.y,p.x<0?-.25:-.01,
                                   rng.roll()*360,s,s,s*rng.range(.87,1.14)});
                }
            }
        }
    }
}

inline void meadow(std::vector<Specimen>& out) {
    Seed rng{17750614};
    // Patch centres and individual tufts are sampled separately. One tuft per
    // 20 cm cell bounds overdraw even where several drifts overlap.
    constexpr int width=1260,height=870;
    std::vector<bool> used(width*height);
    const auto start=out.size();
    for(int patch=0;patch<4750 && out.size()-start<37500;++patch) {
        const bool close=patch%3!=0;
        const double x=close?rng.range(-60.,79.):rng.range(-101.,119.);
        const double y=close?rng.range(-37.,37.):rng.range(-58.,58.);
        const double density=.71+.14*std::sin(.26*x+.12*y)+.13*std::cos(.39*y-.095*x);
        if(rng.roll()>density) continue;
        const double reach=rng.range(.68,3.05),size=rng.range(.61,1.22);
        const int count=10+int(rng.roll()*19);
        for(int j=0;j<count;++j) {
            const Site p=rng.scatter(x,y,reach*1.28,reach*.78);
            if(!openLand(p.x,p.y,.12)) continue;
            const int idx=int((p.y+87.)*5)*width+int((p.x+118.)*5);
            if(used[idx]) continue;
            used[idx]=true;
            const double s=size*rng.range(.74,1.17);
            const double clipped=std::abs(p.y)<6. ? .52:1.;
            out.push_back({Species::Grass,p.x,p.y,-.01,rng.roll()*360,
                           s,s*rng.range(.85,1.15),s*clipped*rng.range(.64,1.12)});
        }
    }
}
}

inline std::vector<Specimen> plant() {
    std::vector<Specimen> forest;
    forest.reserve(42000);
    plan::canopy(forest);
    plan::scrub(forest);
    plan::banks(forest);
    plan::meadow(forest);
    return forest;
}
}
