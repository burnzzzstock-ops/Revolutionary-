#pragma once
// Renderer input only. No simulation mutation, asset pointers or save fields.
#include "Domain/Village.h"
#include "Domain/Homestead.h"
#include "WorkPaths.h"
#include "WorkMotion.h"
#include "HousePaths.h"
#include "YardTraffic.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rev::cast {
enum class Look { Militia, Officer, British, Civilian };
constexpr int BritishBase = 10000, CivilBase = 20000;
constexpr double Stride = .96; // metres in the exported one-second walk cycle
struct Figure {
    int key;
    Look look;
    Point at;
    double initialYaw;
    bool working = true;
    int lot = -1; // Stable worker ID lives in key. The job site can change.
    bool independent = false; // A coat change never creates a second person.
    craft::Cue task{};
    bool onStation=false;
    int wardrobe() const {
        if (independent && look == Look::Militia) return 4;
        if (independent && look == Look::Officer) return 5;
        return int(look);
    }
};
// Household IDs survive reassignment and enlistment. A company roll number
// may refer to somebody else after loading a different chapter, so resolve it
// against the active register instead of caching it by roll number alone.
inline int portrait(const Village& village,int key) {
    for (int identity:{73,75}) {
        const auto* adult=village.resident(identity);
        if (adult && key==(adult->member?adult->member:CivilBase+identity))
            return identity;
    }
    return 0;
}
struct Motion {
    int tick = -1;
    Point at{};
    double yaw = 0, stridePhase = 0, seconds = 0;
    bool walk = false;
    void update(const Figure &person, int now) {
        const double dx = person.at.x - at.x, dy = person.at.y - at.y;
        const double travel = std::hypot(dx, dy);
        const double seed = (person.key * 137 % 997) / 997.;
        if (tick < 0 || now < tick || now - tick > Hz || travel > 2.) {
            walk = false;
            yaw = person.initialYaw;
            stridePhase = seed;
        } else if (tick != now) {
            walk = person.working && travel > (person.look == Look::British ? .004 : .001);
            if (walk) {
                yaw = std::atan2(dy, dx) * 57.29577951308232;
                stridePhase = std::fmod(stridePhase + travel / Stride, 1.);
            }
        }
        // A rank can shift backwards a half-step without an about-face.
        if (person.look == Look::British) yaw = person.initialYaw;
        if (person.onStation && !walk)yaw=person.initialYaw;
        if (!person.onStation && person.look==Look::Civilian && !person.working && !walk && travel<.001 && now>tick) {
            // Ease back toward the conversation after the last walking step.
            const double turn=std::remainder(person.initialYaw-yaw,360.);
            yaw+=std::clamp(turn,-7.5,7.5);
        }
        at = person.at;
        tick = now;
        seconds = walk ? stridePhase : std::fmod(now / double(Hz) + seed * 3., 3.);
    }
};

namespace column {
constexpr int Count = 18;
inline double ease(double t) {
    t = std::clamp(t, 0., 1.);
    return t*t*(3.-2.*t);
}
// Walk the clear verge around the entire wagon sweep. The north side
// narrows to less than one body width between the team and smithy crates.
inline double verge(double x) {
    return 1.82 + 5.60 * ease((x-44.)/10.) * (1.-ease((x-55.75)/10.75));
}
inline void append(const Village &v, std::vector<Figure> &out) {
    const bool held = v.defense == Defense::Won && v.heldAt > 0 && v.ticks >= v.heldAt;
    if (!held && v.defense != Defense::Approaching) return;
    const double away = held ? (v.ticks-v.heldAt)/double(Hz) : 0.;
    if (away > 28.) return;
    const double time = v.raid/double(Hz);
    const double front = v.enemyX();
    const double check = ease((time-24.)/6.);
    for (int j=0; j<Count; ++j) {
        const int rank=j/3, file=j%3;
        const double seed=((j*37+11)%53)/53.;
        // Each marcher has a longer pause at the lip. Freeze that last
        // position into the retreat, including on the first frame of a load.
        const double beat = std::sin(time*(1.57+.62*seed)+seed*6.28);
        const double shift = std::clamp(beat*1.45, -1., 1.);
        const double lag = (5-rank)*.165 + seed*.21;
        const double turn = ease((away-lag)/.68);
        const double run = std::max(0., away-lag-.49);
        const double travel = (1.69+.029*rank) * (run-.28*(1.-std::exp(-run/.28)));
        const double x = front+.22+rank*1.27 + (.085+.06*check)*shift + travel;
        if (x > 86.) continue;
        const double width = 1.18 + .09*ease((50.-x)/5.);
        const double y = -verge(x)-file*width-.075*std::sin(time*1.31+seed*11.);
        const double tangent = std::atan2(verge(x-.1)-verge(x+.1),.2)*57.29577951308232;
        const double face = tangent + 180.*(1.-turn) + (seed-.5)*(6.+check*15.)*(1.-turn);
        out.push_back({BritishBase+j,Look::British,{x,y},face});
    }
}
} // namespace column

inline void project(const Village &v, std::vector<Figure> &out, bool occupied=false,
                    economy::CartHelp help={}) {
    out.clear();
    for (const auto &p : v.people) {
        if (p.force || p.health <= 0 || p.id == v.officer)
            continue;
        const bool officer = p.role == Role::Lieutenant || p.role == Role::Sergeant;
        out.push_back({p.id, officer ? Look::Officer : Look::Militia, yardtraffic::position(v,p,occupied), 0});
    }
    column::append(v, out);
    if(occupied)return; // Closed village worksites do not produce civilian work animations.
    if (v.site.active()) {
        for(int seat=0;seat<2;++seat) {
            const auto at=home::crewPosition(v.site,seat);
            auto forward=home::cartForward(v.site);
            if(v.site.elapsed>=home::delivery(v.site))
                forward={v.site.pos.x-at.x,v.site.pos.y-at.y};
            // Once clear of the unloaded cart, each builder dresses boards
            // facing inward at a separate bench. This is a construction task,
            // never an extra staffed seat or a source of timber income.
            const bool atBench=v.site.kind==Kind::Lumber &&
                v.site.elapsed>=home::delivery(v.site)+3*Hz && v.defense!=Defense::Approaching;
            const auto task=atBench?craft::station(Kind::Lumber,v.site.crew[seat],v.site.elapsed):craft::Cue{};
            const double facing=atBench?(at.x<v.site.pos.x?0.:180.):
                std::atan2(forward.y,forward.x)*57.29577951308232;
            out.push_back({CivilBase+v.site.crew[seat],Look::Civilian,at,facing,
                v.defense!=Defense::Approaching,-1,false,task,atBench});
        }
    }
    const auto production=v.workReport(false,help);
    // Match paid seats to people already present. A resident on the road
    // reserves a position without using up a workshop's paid place.
    std::array<int,137> stations{};
    std::array<bool,137> producing{};
    for(int i=0;i<int(production.lots.size());++i) {
        int remaining=production.lots[i].productive;
        for(int j=0;j<v.handsAt(i);++j) {
            const int id=v.workerAt(i,j);
            if(id<1 || id>=int(stations.size()))continue;
            stations[id]=j;
            const auto* hand=v.resident(id);
            if(hand && (hand->member || hand->journeyLot!=i || hand->journeyElapsed<hand->journeyDuration))continue;
            if(remaining>0){producing[id]=true;--remaining;}
        }
    }
    for(const auto& resident:v.residents) {
        if(v.site.active() && (v.site.crew[0]==resident.id || v.site.crew[1]==resident.id))continue;
        WorkPose pose{};
        if(!residentPose(v,resident.id,pose))continue;
        const int lot=v.workerLot(resident.id);
        const bool walking=resident.journeyElapsed<resident.journeyDuration;
        if (lot<0 && !walking) {
            // Each pair turns toward one another at the door. Preserve the same
            // handedness on the opposite frontage, including after a reload.
            const double side=v.buildings[resident.home].pos.y<0?1.:-1.;
            const double facing[]={39.,148.,56.,139.};
            pose.yaw=side*facing[(resident.id-1)%4];
        }
        const bool arrived=lot>=0 && !walking && resident.journeyLot==lot;
        craft::Cue task{};
        if(arrived) {
            const auto& b=v.buildings[lot];
            pose.yaw=workPath(b,stations[resident.id],CivilBase+resident.id,0,false).outbound;
            if(producing[resident.id])task=craft::station(b.kind,resident.id,v.ticks);
        }
        out.push_back({CivilBase+resident.id,Look::Civilian,pose.at,pose.yaw,
            walking,lot>=0?lot:resident.home,false,task,arrived});
    }
    economy::Staffing crew{};
    crew.idle = v.workers();
    for (size_t i = 0; i < v.buildings.size(); ++i) {
        const auto &b = v.buildings[i];
        const int jobs = economy::assign(crew, b.kind, b.target);
        if (jobs <= 0)
            continue;
        // Identity follows the worker between plots.
        // and travel parallel to its frontage, with a pause at each endpoint.
        for (int j = 0; j < jobs; ++j) {
            const int key = CivilBase + v.laborOrder[crew.employed()-jobs+j];
            if(v.resident(key-CivilBase))continue;
            const bool working = producing[key-CivilBase];
            const auto path = workPath(b,j,key,v.ticks,working,Stride);
            out.push_back({key,Look::Civilian,path.at,craft::facing(path,b.kind,key),working,int(i),false,
                craft::atBench(b.kind,key,path.stop,path.duration),path.stop>=0});
        }
    }
}
} // namespace rev::cast
