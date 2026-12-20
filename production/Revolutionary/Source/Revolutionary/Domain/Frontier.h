#pragma once
#include "WatchTrail.h"
#include "Yard.h"
#include <locale>
#include <sstream>
#include <utility>

// Field works share the village treasury and idle labour pool. The company
// still needs to collect its ammunition through the normal supply chain.
namespace rev::frontier {
enum class Kind { Rail, Lookout, Workshop };
struct Site {
    Kind kind=Kind::Rail;
    Point pos{32,0};
    int turn=0; // Front faces +X, +Y, -X, -Y respectively.
};
struct State {
    std::vector<Site> sites;
    int remaining=0; // Only the last site may be under construction.
    int progress=0;  // Productive ticks toward one workshop shipment.
};
struct Plan { int timber, funds, hands, seconds; };
constexpr int Batch=12*Hz, Rounds=18, Limit=10;
constexpr Stock Materials{0,2,1,0,0};
constexpr Plan plan(Kind k) {
    switch(k) {
        case Kind::Rail: return {12,4,1,4};
        case Kind::Lookout: return {28,14,2,8};
        case Kind::Workshop: return {36,24,2,10};
    }
    return {};
}
inline std::string label(Kind k) {
    switch(k) {
        case Kind::Rail: return "Split-rail barricade";
        case Kind::Lookout: return "Lookout";
        case Kind::Workshop: return "Cartridge shop";
    }
    return {};
}
inline std::string details(Kind k) {
    const Plan p=plan(k);
    const char* effect=k==Kind::Rail ? "Cover up to 6 m behind the rails" :
        k==Kind::Lookout ? "Earlier warning of incoming fire" :
        "2 timber + 1 fund for 18 rounds every 12s";
    return std::to_string(p.timber)+" timber, "+std::to_string(p.funds)+" funds, "+
        std::to_string(p.hands)+(p.hands==1?" hand, ":" hands, ")+std::to_string(p.seconds)+"s  |  "+effect;
}
constexpr Point forward(int turn) {
    return turn==0 ? Point{1,0} : turn==1 ? Point{0,1} : turn==2 ? Point{-1,0} : Point{0,-1};
}
inline Point world(const Site& s,double front,double side) {
    const Point f=forward(s.turn);
    return {s.pos.x+f.x*front-f.y*side,s.pos.y+f.y*front+f.x*side};
}
inline bool ready(const State& w,const Site& s) {return !w.remaining || &s!=&w.sites.back();}
inline bool complete(const State& w,Kind k) {
    for(const auto& s:w.sites)if(s.kind==k && ready(w,s))return true;
    return false;
}
inline bool lookout(const State& w) {return complete(w,Kind::Lookout);}
inline bool cover(const State& w,Point position) {
    for(const auto& s:w.sites)if(s.kind==Kind::Rail && ready(w,s)) {
        const Point f=forward(s.turn);
        const double x=s.pos.x-position.x,y=s.pos.y-position.y;
        const double depth=x*f.x+y*f.y;
        if(depth>=0 && depth<=6 && std::abs(x*f.y-y*f.x)<=2.35)return true;
    }
    return false;
}

namespace detail {
inline home::Rect bounds(const Site& s) {
    const bool rail=s.kind==Kind::Rail;
    double x=rail?.45:s.kind==Kind::Lookout?1.55:2.15;
    double y=rail?2.35:x;
    if(s.turn%2)std::swap(x,y);
    return {s.pos.x-x,s.pos.y-y,s.pos.x+x,s.pos.y+y};
}
inline home::Rect occupied(const Building& b) {
    return b.kind==rev::Kind::Lumber?yard::footprint(b.pos):home::workplace(b);
}
inline std::string ground(const State& w,const Village* v,const Site& s) {
    const Point p=s.pos;
    if(!plan(s.kind).seconds || s.turn<0 || s.turn>3)return "Choose a plan and facing.";
    if(!(p.x>=12 && p.x<=32 && std::abs(p.y)<=12) || p.x!=std::round(p.x) || p.y!=std::round(p.y))
        return "Build between the village and the west end of the bridge.";
    const auto box=bounds(s);
    if(box.right>32.9)return "Move the entire structure onto the west bank.";
    // Rail pairs at the road leave a centre gate for the wagon and draft team.
    const bool gate=s.kind==Kind::Rail && p.y==0 && s.turn%2==0;
    if(!gate && box.low<1.65 && box.high> -1.65)
        return s.kind==Kind::Rail?"Centre the rails across the road or move clear.":"Leave the road open.";
    for(const auto& stop:trail::Sites)
        if(std::hypot(p.x-stop.pos.x,p.y-stop.pos.y)<3)return "Leave room around the trail stop.";
    if(v) {
        for(const auto& b:v->buildings)
            if(home::overlaps(box,occupied(b)))return "A village building needs this ground.";
        if(v->site.active() && home::overlaps(box,occupied({v->site.kind,v->site.pos})))
            return "Leave the building crew room.";
    }
    for(const auto& old:w.sites) {
        if(old.kind==s.kind && s.kind!=Kind::Rail)return label(s.kind)+" already built.";
        if(home::overlaps(box,bounds(old)))return "Too close to another structure.";
    }
    return w.sites.size()>=Limit?"All ten sites are in use.":"";
}
inline bool valid(const State& w,const Village* v) {
    if(w.sites.size()>Limit || w.remaining<0 || w.progress<0 || w.progress>=Batch)return false;
    State seen;
    for(const auto& s:w.sites) {
        if(!ground(seen,v,s).empty())return false;
        seen.sites.push_back(s);
    }
    if(w.remaining && (w.sites.empty() || w.remaining>plan(w.sites.back().kind).seconds*Hz))return false;
    return !w.progress || complete(w,Kind::Workshop);
}
}
inline bool valid(const State& w,const Village& v) {return detail::valid(w,&v);}
inline bool blocks(const State& w,rev::Kind k,Point p) {
    const auto lot=detail::occupied({k,p});
    for(const auto& s:w.sites)if(home::overlaps(detail::bounds(s),lot))return true;
    return false;
}
inline std::string problem(const State& w,const Village& v,Site s) {
    if(w.remaining)return "Finish the current build first.";
    if(v.defense==Defense::Lost)return "Recover the village first.";
    const auto blocked=detail::ground(w,&v,s);
    if(!blocked.empty())return blocked;
    const auto p=plan(s.kind);
    if(v.idleWorkers()<p.hands)return "Release workers from village shifts first.";
    if(v.town.timber<p.timber)return "Short "+std::to_string(p.timber-v.town.timber)+" timber.";
    if(v.town.funds<p.funds)return "Short "+std::to_string(p.funds-v.town.funds)+" funds.";
    return {};
}
inline bool build(State& w,Village& v,Site s) {
    v.message=problem(w,v,s);
    if(!v.message.empty())return false;
    const auto p=plan(s.kind);
    if(!economy::spend(v.town,{0,p.timber,p.funds,0,0}))return false;
    w.sites.push_back(s);
    w.remaining=Hz*p.seconds;
    v.message=label(s.kind)+" started. "+std::to_string(p.seconds)+"s to build.";
    return true;
}
inline bool supplied(const Village& v) {
    return economy::affordable(v.town,Materials) && v.town.ammunition<=1000000000-Rounds;
}
inline std::string status(const State& w,const Village& v) {
    if(w.remaining) {
        const auto k=w.sites.back().kind;
        if(v.idleWorkers()<plan(k).hands)return label(k)+" waiting for workers.";
        return label(k)+" ready in "+std::to_string((w.remaining+Hz-1)/Hz)+"s";
    }
    if(complete(w,Kind::Workshop)) {
        if(v.idleWorkers()<1)return "Shop needs one idle hand.";
        if(!supplied(v))return "Shop needs 2 timber, 1 fund and room in stores.";
        return "Shop delivers 18 rounds in "+std::to_string((Batch-w.progress+Hz-1)/Hz)+"s";
    }
    return lookout(w)?"Lookout on duty.":"Crew ready.";
}
// Call once per unpaused village tick. Civilian shifts have priority, so
// recruiting a hand mid-build can stall work. Never count a hand twice.
inline void step(State& w,Village& v) {
    if(v.paused || v.defense==Defense::Lost || w.sites.empty())return;
    int idle=v.idleWorkers();
    const bool shop=complete(w,Kind::Workshop);
    if(w.remaining) {
        const Kind k=w.sites.back().kind;
        idle-=plan(k).hands;
        if(idle>=0 && --w.remaining==0)v.message=label(k)+" complete.";
    }
    if(shop && idle>0 && supplied(v) && ++w.progress==Batch) {
        economy::spend(v.town,Materials);
        v.town.ammunition+=Rounds;
        w.progress=0;
    }
}

// Canonical, bounded integer records. Rebuild each footprint in order before
// committing and recheck it against the village in the enclosing save.
inline std::string encode(const State& w) {
    if(!detail::valid(w,nullptr))return {};
    std::string out="WORKS1 "+std::to_string(w.remaining)+" "+std::to_string(w.progress)+" "+std::to_string(w.sites.size());
    for(const auto& s:w.sites)out+=" "+std::to_string(int(s.kind))+" "+std::to_string(int(s.pos.x))+
        " "+std::to_string(int(s.pos.y))+" "+std::to_string(s.turn);
    return out;
}
inline bool decode(const std::string& data,State& w) {
    if(data.empty() || data.size()>256)return false;
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    State next;
    std::string version;
    int count=0;
    if(!(in>>version>>next.remaining>>next.progress>>count) || version!="WORKS1" || count<0 || count>Limit)return false;
    for(int i=0;i<count;++i) {
        int k=0,x=0,y=0,turn=0;
        if(!(in>>k>>x>>y>>turn) || k<0 || k>2)return false;
        next.sites.push_back({Kind(k),{double(x),double(y)},turn});
    }
    if(encode(next)!=data)return false;
    w=std::move(next);
    return true;
}
}
