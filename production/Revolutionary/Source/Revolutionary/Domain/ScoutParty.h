#pragma once
#include "CompanyMarch.h"
#include <iomanip>
#include <locale>
#include <sstream>

namespace rev::scouting {
constexpr int Minimum=6, Maximum=8, TrackLength=32;
struct State {
    std::vector<int> ids; // Lieutenant, sergeant, then companions in the player's order.
    bool active=false, hidden=false;
    int leader=0, speaker=0;
    std::vector<Point> track; // Recent footsteps, oldest first. Member positions live in Village.
};
inline bool contains(const State& s,int id) {
    return std::find(s.ids.begin(),s.ids.end(),id)!=s.ids.end();
}
inline bool ready(const Member* m) {
    return m && company::personal(*m) && m->health>=generals::MinHealth;
}
inline int near(const State& s,const Village& v,Point p,double metres) {
    int count=0;
    for(int id:s.ids) {
        const auto* m=v.find(id);
        if(ready(m) && inventory::nearby(m->pos,p,metres))++count;
    }
    return count;
}
inline bool refuse(Village& v,const char* why) {v.message=why;return false;}

inline bool prepare(State& s,Village& v) {
    if(s.active)return refuse(v,"The party is already out.");
    State draft;
    for(Role rank:{Role::Lieutenant,Role::Sergeant}) {
        const int id=v.officerId(rank);
        if(!ready(v.find(id)))return refuse(v,"Muster a fit lieutenant and sergeant first.");
        draft.ids.push_back(id);
    }
    auto invite=[&](int id){
        if(draft.ids.size()<Minimum && !contains(draft,id) && ready(v.find(id)))
            draft.ids.push_back(id);
    };
    for(int id:{8,4,11,12})invite(id); // People who know the ferry road.
    for(const auto& m:v.people)invite(m.id);
    s=std::move(draft);
    v.message="Choose four to six companions to join both officers.";
    return true;
}
inline bool toggle(State& s,Village& v,int id) {
    if(s.active || (s.ids.empty() && !prepare(s,v)))return false;
    const auto* m=v.find(id);
    if(!m || company::fieldOffice(m->role))return refuse(v,"Both officers must go.");
    const auto it=std::find(s.ids.begin(),s.ids.end(),id);
    if(it!=s.ids.end()) {
        s.ids.erase(it);
        v.message=m->name+" will stay with the company.";
    } else {
        if(!ready(m))return refuse(v,"Choose a fit member of your own company.");
        if(s.ids.size()>=Maximum)return refuse(v,"Eight at most. Leave someone behind first.");
        s.ids.push_back(id);
        v.message=m->name+" joins the party.";
    }
    return true;
}
namespace detail {
inline bool roster(const State& s,const Village& v) {
    if(s.ids.size()<2 || s.ids.size()>Maximum)return false;
    for(size_t i=0;i<s.ids.size();++i) {
        const auto* m=v.find(s.ids[i]);
        const Role role=i==0?Role::Lieutenant:i==1?Role::Sergeant:Role::Companion;
        if(!m || m->force || m->role!=role || std::count(s.ids.begin(),s.ids.end(),m->id)!=1)return false;
    }
    return true;
}
} // namespace detail
inline bool depart(State& s,Village& v) {
    if(s.active || v.paused || (s.ids.empty() && !prepare(s,v)))return false;
    if(!detail::roster(s,v) || s.ids.size()<Minimum)
        return refuse(v,"Choose both officers and four to six companions.");
    if(v.defense==Defense::Approaching || v.ridgeTick || !inventory::nearby(v.band,Depot,33.))
        return refuse(v,"Bring the company home before scouting.");
    if(near(s,v,Depot,33.)!=int(s.ids.size()))
        return refuse(v,"All scouts must be fit and within 33 m of the depot.");
    if(!contains(s,v.officer) && !v.control(s.ids.front()))return false;
    v.delay=0;v.destination=v.pending=v.band;
    s.active=true;s.leader=v.officer;s.track={v.find(s.leader)->pos};
    const auto lead=v.find(s.leader)->name;
    for(int id:s.ids)company::recordEvent(*company::serving(v,id),
        id==s.leader?"Led the scouts onto the wood road.":"Took the wood road with "+lead+".");
    v.message=lead+" takes the scouts out. The company holds here.";
    return true;
}
inline bool conceal(State& s,Village& v) {
    if(!s.active || v.paused || !ready(v.find(v.officer)))return false;
    s.hidden=!s.hidden;
    v.message=s.hidden?"Stay low. Hold here until I call.":"On me. Keep the road clear.";
    return true;
}
inline bool disband(State& s,Village& v) {
    if(!s.active || v.paused)return false;
    for(int id:s.ids) {
        const auto* m=v.find(id);
        if(!m || (m->health && !inventory::nearby(m->pos,Depot,9.)))
            return refuse(v,"Bring every surviving scout within 9 m of the depot.");
    }
    for(int id:s.ids)if(auto* m=company::serving(v,id))
        company::recordEvent(*m,ready(m)?"Reported back at the depot.":"Came home wounded from the wood road.");
    s={};
    v.message="Roll called at the depot. The scouts rejoin the company.";
    return true;
}

namespace detail {
inline std::string voice(const Member& m,bool hidden,int choice) {
    if(m.health<generals::MinHealth)return "Wait for me. I can walk if you give me your arm.";
    if(m.health<75)return "It burns under the strap. Don't tell them back home till I'm there.";
    switch(m.id) {
    case 1:return hidden?"Father made me sign for every barrel. How do we sign for a man?":
        choice==1?"Father knows we fed the ferry family. Said he would have done the same.":
        choice==2?"We kept the linen. Let me take the first turn tending the hurt.":
        "Father sent me out once with an empty ledger. I came back owing half the town.";
    case 2:return hidden?"Wait for the rear wheel to pass the birch. Then you can see both guards.":
        choice==1?"That boy we fed at the ferry knows my quail call. Two notes for home.":
        choice==2?"We kept the parcel for our own. I'll take the boy a loaf myself.":
        "My brother and I set snares up here. He'd laugh to see what we're hunting.";
    case 8:return hidden?"Hear that loose spoke? My girl can pick it out from the yard.":
        choice==1?"My girl took bread down to the ferry too. Guess she heard what you did.":
        choice==2?"If we need more linen, my girl cut some from her old apron.":
        "My girl draws a star on every cart I mend. Look for one on the hub.";
    case 4:return hidden?"Stand on the roots. The sticks tell tales.":
        "Hayes carved his initials in that beech. I carved mine a foot higher.";
    case 11:return hidden?"It gets this quiet when the wind dies out at sea.":
        "The ferryman gave me my first berth. Still won't take a penny off me.";
    case 12:return hidden?"That wheel's singing. Loose iron on the rim.":
        "My apprentice wants my forge. If he can mend that axle, it's his.";
    }
    if(m.trait=="cautious")return "Mark the turn home before we leave the path.";
    if(m.trait=="defiant")return "Give me the front. My kin lost their grain on this road.";
    if(m.trait=="compassionate" || m.trait=="generous")return "I'll wait for the last pair. Someone always falls behind.";
    if(m.trait=="ambitious")return "Let me lead the next watch. I know who I'd take.";
    return hidden?"Quiet now. Count the hoofbeats.":"A "+m.trade+" knows a hard day's work. This will be one.";
}
} // namespace detail

inline std::string talk(State& s,Village& v,int parcelChoice=0) {
    const auto* officer=v.find(v.officer);
    if(!s.active || !officer || v.paused)return "Take an officer to speak to your scouts.";
    const size_t n=s.ids.size();
    const auto start=std::find(s.ids.begin(),s.ids.end(),s.speaker)-s.ids.begin();
    for(size_t i=0;i<n;++i) {
        const int id=s.ids[(s.speaker?start+i+1:i)%n];
        auto* m=company::serving(v,id);
        if(!m || m==officer || !inventory::nearby(m->pos,officer->pos,8.))continue;
        s.speaker=id;
        const std::string request="Volunteered to lead a road guard for the ferry families.";
        if(id==8 && parcelChoice && ready(m) && m->pos.y<=-27. &&
           std::find(m->history.begin(),m->history.end(),request)==m->history.end()) {
            company::recordEvent(*m,request);
            return m->name+(parcelChoice==1?"  We fed them once.":"  They still need bread.")+
                   " Give me a command. I'll see the ferry carts through.";
        }
        return m->name+"  "+detail::voice(*m,s.hidden,parcelChoice);
    }
    return "No scout in earshot. Come within 8 m.";
}

// Freeze only the personal company's marching poses around one Village tick.
// This preserves its labour, food, health, ammunition and independent forces.
struct Poses {
    int tick=0;
    std::vector<std::pair<int,Point>> members;
};
inline Poses capture(const State& s,const Village& v) {
    Poses before;
    if(s.active && !v.paused) {
        before.tick=v.ticks;
        for(const auto& m:v.people)if(company::personal(m))before.members.emplace_back(m.id,m.pos);
    }
    return before;
}
namespace detail {
inline bool clear(const Village& v,Point a,Point b) {
    if(!terrain::roadClear(a,b))return false;
    auto blocked=[&](Point centre){
        const mill::House box{"house",centre.x,centre.y,4.1,4.1};
        return !mill::inside(box,a.x,a.y,0.) && mill::intersects(box,a,b,0.);
    };
    for(const auto& lot:v.buildings)if(blocked(lot.pos))return false;
    return !v.site.active() || !blocked(v.site.pos);
}
// A straggler can lose sight of the officer after a long hold. Pick a
// reachable corner on a shortest walk around the current village lots.
// The same route finder can get the wounded home without a fit officer.
inline Point detour(const Village& v,Point from,Point goal) {
    if(clear(v,from,goal))return goal;
    std::vector<Point> points{goal};
    auto corners=[&](Point centre,double dx,double dy){
        for(double x:{-dx,dx})for(double y:{-dy,dy})
            points.push_back({centre.x+x,centre.y+y});
    };
    corners({0,-6},5.45,4.75);
    for(const auto& lot:v.buildings)corners(lot.pos,4.4,4.4);
    if(v.site.active())corners(v.site.pos,4.4,4.4);
    std::vector<double> cost(points.size(),1e6);
    std::vector<bool> done(points.size(),false);
    cost[0]=0;
    Point result=from;
    double best=1e6;
    for(;;) {
        size_t next=points.size();
        double score=best;
        for(size_t i=0;i<points.size();++i)if(!done[i] && cost[i]<score) {
            const double estimate=cost[i]+march::distance(from,points[i]);
            if(estimate<score){score=estimate;next=i;}
        }
        if(next==points.size())return result;
        done[next]=true;
        const Point p=points[next];
        if(march::distance(from,p)>.001 && clear(v,from,p)) {
            best=score;result=p;
        } else for(size_t i=0;i<points.size();++i)if(!done[i]) {
            const double distance=cost[next]+march::distance(p,points[i]);
            if(distance<cost[i] && clear(v,points[i],p))cost[i]=distance;
        }
    }
}
inline void remember(State& s,Point at) {
    if(s.track.empty() || march::distance(at,s.track.back())>=.45) {
        if(s.track.size()==TrackLength)s.track.erase(s.track.begin());
        s.track.push_back(at);
    }
}
inline Point follow(const State& s,const Village& v,Point lead,int slot) {
    // Two files leave the middle free for the officer to reverse course.
    double remaining=1.12*(1+slot/2);
    Point centre=lead;
    for(auto it=s.track.rbegin();it!=s.track.rend();++it) {
        const double d=march::distance(*it,centre);
        if(d<.001)continue;
        if(remaining<=d) {
            const double x=(it->x-centre.x)/d,y=(it->y-centre.y)/d;
            const double side=slot%2?.83:-.83;
            const Point base{centre.x+x*remaining,centre.y+y*remaining};
            const Point target{base.x-y*side,base.y+x*side};
            return clear(v,base,target)?target:base;
        }
        remaining-=d;centre=*it;
    }
    return centre;
}
inline void walk(Member& m,const Village& v,Point target,double speed) {
    const Point from=m.pos;
    if(march::distance(from,target)<.09)return;
    const Point aim=detour(v,from,target);
    const double stride=std::min(speed,march::distance(from,aim));
    if(stride<=.001)return;
    const double heading=std::atan2(aim.y-from.y,aim.x-from.x);
    for(double angle:{0.,.62,-.62,1.18,-1.18,1.58,-1.58}) {
        const Point p{from.x+stride*std::cos(heading+angle),from.y+stride*std::sin(heading+angle)};
        if(!clear(v,from,p))continue;
        bool open=true;
        for(const auto& other:v.people)if(other.id!=m.id && company::personal(other) &&
            march::swept(from,p,other.pos,other.pos)<std::min(march::Gap,march::distance(from,other.pos))-1e-9) {
            open=false;break;
        }
        if(open){m.pos=p;return;}
    }
}
} // namespace detail

inline void step(State& s,Village& v,const Poses& before,double speed=1.,bool towing=false) {
    if(!s.active || v.paused || before.members.empty() || v.ticks!=before.tick+1)return;
    for(const auto& pose:before.members)if(auto* m=company::serving(v,pose.first))m->pos=pose.second;
    const bool retreat=!s.leader || (!ready(v.find(s.ids[0])) && !ready(v.find(s.ids[1])));
    if(retreat) {
        if(v.officer)v.control(0);
        s.hidden=false;s.leader=0;
    } else {
        int lead=v.officer?v.officer:s.leader;
        if(!ready(v.find(lead)))lead=ready(v.find(s.ids[0]))?s.ids[0]:s.ids[1];
        if(s.leader!=lead) {s.leader=lead;s.track.clear();}
        detail::remember(s,v.find(lead)->pos);
        if(s.hidden || towing)return;
    }
    int slot=0;
    for(int id:s.ids) {
        auto* m=company::serving(v,id);
        if(!m || (!retreat && id==s.leader))continue;
        if(retreat && inventory::nearby(m->pos,Depot,2.5))continue;
        Point target=retreat?Depot:detail::follow(s,v,v.find(s.leader)->pos,slot++);
        // The first two volunteers drawn after Sawyer leaves start inside
        // the reserve files. Clear their north end before cutting west,
        // including when the player cancels an outing at the store.
        if(m->pos.x>7.1 && m->pos.x<12. && m->pos.y> -5.0 && m->pos.y<3.5 &&
           target.x<7.1 && target.y<3.5 && v.find(8) && v.find(8)->force==8) {
            target=m->pos.y> -4.1?Point{m->pos.x>9.1?10.36:8.375,-4.55}:Point{6.57,-4.57};
        }
        const double pace=retreat || !ready(m)?2.1:inventory::nearby(m->pos,target,3.)?4.1:6.6;
        detail::walk(*m,v,target,pace*std::clamp(speed,0.,1.)/Hz);
    }
}

inline void escort(const State& s,Village& v,Point tow,double towYaw) {
    if(!s.active || !s.leader || s.hidden || v.paused)return;
    // The officer walks on the near horse's shoulder. Keep a matched file
    // to either side of the team, anchored to the wagon as it rounds bends.
    // These are live positions, so possession and saving need no extra state.
    const double angle=towYaw*.017453292519943295;
    const Point forward{std::cos(angle),std::sin(angle)};
    auto world=[&](double x,double y) {
        return Point{tow.x+x*forward.x-y*forward.y,tow.y+x*forward.y+y*forward.x};
    };
    // The space between the depot steps and the reserve line narrows to
    // two people abreast. Form up there instead of chasing slots in the wall.
    const bool home=march::distance(Depot,tow)<9.8 && tow.x>2.;
    int slot=0;
    for(int id:s.ids) {
        auto* m=company::serving(v,id);
        if(!m || id==s.leader)continue;
        const double along=3.2-1.43*((slot+1)/2),side=slot%2?1.85:-1.85;
        const auto goal=world(along,side);
        Point target=home?Point{slot%2?5.62:6.54,-2.35-(slot/2)*.91}:goal;
        // Pass the south end of the reserve line before turning down the
        // depot aisle. A diagonal approach can wedge between two companies.
        if(home && m->pos.x>7.) {
            const double lane=7.65+1.45*std::ceil((m->pos.x-7.65)/1.45)-.725;
            target=m->pos.y> -3.86?Point{lane,-4.1}:Point{6.54,-4.15};
        }
        ++slot;
        detail::walk(*m,v,target,(ready(m)?4.1:2.1)/Hz);
        // A pivot can sweep a wheel or the yoke over a slower scout.
        // Resolve to the closest open edge of the moving footprint, with
        // enough margin for shoulders. Prefer the current side at a tie.
        const double dx=m->pos.x-tow.x,dy=m->pos.y-tow.y;
        const double x=dx*forward.x+dy*forward.y,y=dy*forward.x-dx*forward.y;
        if(x<=-2.1 || x>=5. || std::abs(y)>=1.47)continue;
        double best=3.;
        Point result=m->pos;
        auto trySpot=[&](Point edge) {
            const double distance=march::distance(m->pos,edge);
            if(distance>=best || !detail::clear(v,m->pos,edge))return;
            for(const auto& other:v.people)if(other.id!=id && company::personal(other) &&
               march::distance(edge,other.pos)<march::Gap-.001)return;
            result=edge;best=distance;
        };
        for(double shift:{0.,.3,-.3,.6,-.6,.9,-.9,1.2,-1.2,1.5,-1.5,1.8,-1.8,2.1,-2.1}) {
            if(std::abs(shift)>=best)break;
            trySpot(world(x+shift,std::copysign(1.47,y)));
            trySpot(world(x+shift,-std::copysign(1.47,y)));
            trySpot(world(-2.12,y+shift));
            trySpot(world(5.,y+shift));
        }
        m->pos=result;
    }
}

inline std::string encode(const State& s) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<std::setprecision(17)<<"P1 "<<s.active<<' '<<s.hidden<<' '<<s.leader<<' '<<s.speaker<<' '<<s.ids.size();
    for(int id:s.ids)out<<' '<<id;
    out<<' '<<s.track.size();
    for(Point p:s.track)out<<' '<<p.x<<' '<<p.y;
    return out.str();
}
inline bool decode(State& out,const Village& v,const std::string& data) {
    if(data.size()>2048)return false;
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    State s;
    std::string tag;
    int count;
    if(!(in>>tag>>s.active>>s.hidden>>s.leader>>s.speaker>>count) || tag!="P1" || count<0 || count>Maximum)return false;
    s.ids.resize(count);
    for(auto& id:s.ids)if(!(in>>id))return false;
    if(!s.ids.empty() && !detail::roster(s,v))return false;
    if(!(in>>count) || count<0 || count>TrackLength)return false;
    s.track.resize(count);
    for(auto& p:s.track)if(!(in>>p.x>>p.y) || !terrain::MorrowCrossing::permits(p.x,p.y))return false;
    if(s.active) {
        if(s.ids.size()<Minimum || (s.leader!=s.ids[0] && s.leader!=s.ids[1] &&
           (s.leader || s.hidden || v.officer || ready(v.find(s.ids[0])) || ready(v.find(s.ids[1])))) ||
           (s.speaker && !contains(s,s.speaker)) || (v.officer && !contains(s,v.officer)) ||
           s.track.empty() || v.delay || v.ridgeTick || v.defense==Defense::Approaching ||
           !inventory::nearby(v.band,Depot,33.) || !inventory::nearby(v.band,v.destination,0.))return false;
    } else if(s.hidden || s.leader || s.speaker || !s.track.empty())return false;
    if(encode(s)!=data)return false;
    out=std::move(s);
    return true;
}
} // namespace rev::scouting
