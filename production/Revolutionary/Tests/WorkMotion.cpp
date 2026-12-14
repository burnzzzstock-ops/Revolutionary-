#include "Characters/CastFrame.h"
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace rev;
using namespace rev::cast;
using namespace rev::craft;
static int checks=0;
#define VERIFY(x) do {++checks;if(!(x)){std::fprintf(stderr,"WorkMotion line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)

static void inspect(Kind kind,double span,int solids) {
    const auto start=sample({kind,0.,1.});
    Hands prior=start;
    double motion=0.;
    for(int i=0;i<=360;++i) {
        const Cue cue{kind,i/360.,1.};
        const auto h=sample(cue);
        VERIFY(std::abs(length(h.tip-h.tail)-span)<1e-9);
        VERIFY(length(h.left-h.right)>.14);
        VERIFY(length(h.tip-prior.tip)<.012 && length(h.tail-prior.tail)<.012);
        motion+=length(h.tip-prior.tip);
        prior=h;
        // Shoulder and wrist centres from the 22-bone Alder Brook source.
        for(double side:{-1.,1.}) {
            const double lean=h.bend*.0174532925199433;
            const V shoulder{.356*std::sin(lean),.198*side,1.01+.356*std::cos(lean)};
            const V wrist=(side<0?h.left:h.right)-V{.032,-.023*side,-.044};
            VERIFY(length(wrist-shoulder)>.09 && length(wrist-shoulder)<.565);
        }
        int count=0;
        pieces(cue,h,[&](const Piece& p){
            ++count;
            VERIFY(p.depth>0 && p.width>0 && length(p.b-p.a)>.01);
            for(auto x:{p.a,p.b})VERIFY(x.z>=0 && x.z<1.55 && x.x>.02 && x.x<1.08 && std::abs(x.y)<.30);
        });
        VERIFY(count==solids);
    }
    VERIFY(motion>.35 && length(prior.tip-start.tip)<1e-10);
    VERIFY(length(prior.left-start.left)<1e-10 && length(prior.right-start.right)<1e-10);
    VERIFY(!atBench(kind,1,-1,112).active() && !atBench(kind,1,112,112).active());
}
static Figure get(const Village& v,int id) {
    std::vector<Figure> frame;
    project(v,frame);
    for(const auto& f:frame)if(f.key==CivilBase+id)return f;
    std::abort();
}
static void arrivals(int plot) {
    Village home;
    VERIFY(home.startHouse({-11,-12}));
    home.step(home::Duration);
    const int id=home.household(6).front();
    VERIFY(!get(home,id).task.active());
    VERIFY(home.assignResident(id,plot));
    const int ticks=home.resident(id)->journeyDuration;
    VERIFY(ticks>0);
    for(int i=0;i<ticks;++i){
        VERIFY(!get(home,id).task.active() && !home.residentWorking(id));
        home.step();
    }
    VERIFY(home.residentWorking(id));
    int rests=0,working=0;
    for(int i=0;i<260;++i) {
        const auto worker=get(home,id);
        VERIFY(worker.onStation && worker.lot==plot);
        if(worker.task.active()) {
            VERIFY(worker.task.job==home.buildings[plot].kind);
            if(!working) {
                Village restored;
                VERIFY(restored.load(home.save()));
                auto other=get(restored,id);
                VERIFY(other.task.phase==worker.task.phase && other.initialYaw==worker.initialYaw);
                restored.paused=true;
                restored.step(120);
                VERIFY(get(restored,id).task.phase==worker.task.phase);
            }
            ++working;
        } else ++rests;
        home.step();
    }
    VERIFY(working>150 && rests>=20);
    if(plot==3) {
        home.town.funds=home.carry.funds=0;
        VERIFY(!home.residentWorking(id));
        for(int i=0;i<150;++i){++home.ticks;VERIFY(!get(home,id).task.active());}
    }
    VERIFY(home.assignResident(id,plot==0?2:0));
    VERIFY(!get(home,id).task.active());
}
int main() {
    inspect(Kind::Farm,1.365,9);
    inspect(Kind::Lumber,.19,11);
    inspect(Kind::Workshop,.272,6);
    std::set<int> workers;
    Village v;
    std::vector<Figure> frame;
    Motion motion[15];
    for(int i=0;i<670;++i){
        project(v,frame);
        for(const auto& f:frame)if(f.look==Look::Civilian) {
            const int id=f.key-CivilBase;
            VERIFY(id>0 && id<=14);
            motion[id].update(f,v.ticks);
            if(f.task.active()) {
                VERIFY(f.working && !motion[id].walk && f.task.job==v.buildings[f.lot].kind);
                workers.insert(id);
            }
        }
        v.step();
    }
    VERIFY(workers.size()==14);
    project(v,frame,true);
    for(const auto& f:frame)VERIFY(!f.task.active());
    for(int plot:{0,2,3})arrivals(plot);
    std::printf("PASS %d work motion checks, three tools, arrival, paid work, rest, reload and pause\n",checks);
}
