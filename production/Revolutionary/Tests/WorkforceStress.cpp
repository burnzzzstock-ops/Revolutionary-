#include "Characters/CastFrame.h"
#include "Domain/Company.h"
#ifdef NDEBUG
#error Keep assertions enabled for this test.
#endif
#include <cassert>
#include <set>
#include <random>
#include <cstdio>
using namespace rev;
using namespace rev::cast;
static int states=0, transitions=0, shortage=0,gained=0,localCount=0, outsider=0;
static int backfills=0;
struct Oracle {
    std::set<int> current,departed;
    int census=72;
    Oracle(){ for(int i=1;i<=72;++i) current.insert(i); }
    void audit(const Village& v) const {
        ++states;
        assert(v.workers()==int(current.size()));
        assert(v.workers()+int(departed.size())==census);
        std::set<int> reg,atWork;
        for(int i=0;i<136;++i) {
            int id=v.laborOrder[i];
            assert(id>=1 && id<=136 && reg.insert(id).second);
            assert(current.count(id)==unsigned(i<v.workers()));
            assert(departed.count(id)==unsigned(i>=136-int(departed.size())));
        }
        int slots=0;
        for(int i=0;i<int(v.buildings.size());++i){
            auto& b=v.buildings[i];
            int target=b.target<0?economy::plan(b.kind).jobs:b.target;
            const int expected=std::clamp(v.workers()-slots,0,target);
            assert(v.handsAt(i)==expected && v.workerAt(i,-1)==0 && v.workerAt(i,expected)==0);
            slots+=target;
            for(int j=0;j<expected;++j) {
                int id=v.workerAt(i,j);
                assert(current.count(id) && atWork.insert(id).second);
            }
        }
        assert(int(atWork.size())+v.idleWorkers()==v.workers());
        assert(!v.workers()? v.nextVolunteer()==0: current.count(v.nextVolunteer()));
        if(v.idleWorkers()) assert(!atWork.count(v.nextVolunteer()));
        std::set<std::pair<double,double>> coords;
        std::vector<Figure> actors;
        project(v,actors);
        for(auto& f:actors) if(f.look==Look::Civilian) {
            assert(atWork.erase(f.key-CivilBase)==1);
            assert(coords.insert({f.at.x,f.at.y}).second);
            assert(f.lot>=0 && f.lot<int(v.buildings.size()));
            bool found=false;
            for(int i=0;i<v.handsAt(f.lot);i++)found|=v.workerAt(f.lot,i)==f.key-CivilBase;
            assert(found);
        }
        assert(atWork.empty());
    }
    void enlist(Village& v,bool local) {
        int worker=v.nextVolunteer(); auto old=v.laborOrder;
        const auto food=v.town.food, money=v.town.funds, n=v.count();
        if(v.recruit(local)) {
            assert(n+1==v.count() && v.town.food==food-2 && v.town.funds==money-(local?2:12));
            if(local) {
                assert(current.erase(worker)==1 && departed.insert(worker).second);
                assert(v.people.back().name==v.civilianName(worker)); ++localCount;
            } else {assert(v.laborOrder==old); ++outsider;}
        } else assert(old==v.laborOrder && v.town.food==food && v.town.funds==money);
    }
    void adjust(Village& v,int i,bool fill) {
        int now=v.handsAt(i),hand=fill?v.nextVolunteer():v.workerAt(i,now-1);
        if(fill && !v.idleWorkers()) return;
        int idle=v.idleWorkers();
        if(!v.setStaffing(i,now+(fill?1:-1))) return;
        ++transitions;
        if(fill) assert(v.workerAt(i,now)==hand);
        else if(idle==v.idleWorkers()) {++backfills;assert(!idle);}
        else assert(v.nextVolunteer()==hand);
    }
    void build(Village& v,Kind k) {
        int before=v.idleWorkers();
        if(v.build(k) && k==Kind::House) {
            for(int i=0;i<4;++i) assert(current.insert(++census).second);
            if(!before) ++gained;
        }
    }
};
// Audit assignments independently of the order and identity logic in Village.
int main(){
    Village base;
    std::set<std::string> names;
    for(int i=1;i<=136;++i) names.insert(base.civilianName(i));
    assert(names.size()==136);
    for(int i=0;i<59;++i) assert(base.recruit(true));
    assert(base.workers()==13 && base.idleWorkers()==0 && base.handsAt(3)==3);
    int released=base.workerAt(0,2);
    assert(base.setStaffing(0,2));
    assert(base.workerAt(3,3)==released && !base.idleWorkers());
    assert(base.build(Kind::House) && base.idleWorkers()==4);
    Village q; assert(company::setHealth(q,4,0));assert(q.recruit(true));
    auto a=q.people[23].pos,b=q.people.back().pos;
    assert(std::hypot(a.x-b.x,a.y-b.y)>.75);
    for(int seed=0;seed<80;++seed) {
        Village v;
        Oracle oracle;
        std::mt19937 rng(seed);
        v.town={10000,10000,10000,1000,20000};
        for(int j=0;j<54+(seed%19);++j)oracle.enlist(v,true);
        oracle.audit(v);
        for(int turn=0;turn<220;++turn) {
            int oldTick=v.ticks;
            int i=rng()%v.buildings.size();
            switch(rng()%12){
                case 0:oracle.build(v,Kind(rng()%4));break;
                case 1:oracle.enlist(v,true);break;
                case 2:oracle.enlist(v,false);break;
                case 3:company::setHealth(v,1+rng()%v.people.size(),0);break;
                case 4:v.commission(1+rng()%v.people.size());break;
                case 5:{int n=1+rng()%44;v.paused=rng()%2;v.step(n);if(!v.paused)oldTick+=n;break;}
                default:oracle.adjust(v,i,rng()%2);break;
            }
            assert(oldTick==v.ticks);
            if(!v.idleWorkers())++shortage;
            oracle.audit(v);
        }
    }
    assert(states==17680 && transitions>0 && localCount>0 && outsider>0 && gained>0 && backfills>0);
    std::printf("PASS states=%d shifts=%d local=%d outside=%d zero-idle=%d houses-after-zero-idle=%d releases-with-no-new-reserve=%d\n",states,transitions,localCount,outsider,shortage,gained,backfills);
}
