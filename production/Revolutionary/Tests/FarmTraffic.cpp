#include "Characters/FarmTraffic.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
namespace farm=rev::regionalfarm;
namespace draw=rev::farmtraffic;
static int checks=0;
#define CHECK(expr) do{++checks;if(!(expr)){std::fprintf(stderr,"FarmTraffic %d: %s\n",__LINE__,#expr);std::exit(1);}}while(false)
static double gap(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y);}
static void replay(const farm::State& f,int tick) {
    farm::State copy;CHECK(farm::decode(farm::encode(f),copy,tick));
    CHECK(draw::phase(f)==draw::phase(copy));
    CHECK(draw::foliage(f)==draw::foliage(copy));
    const auto a=draw::cart(f),b=draw::cart(copy);
    CHECK(a.live==b.live && a.travel==b.travel && !gap(a.at,b.at) && !gap(a.forward,b.forward));
    for(int i=0;i<4;++i){
        const auto p=draw::resident(f,i,tick),q=draw::resident(copy,i,tick);
        CHECK(p.key==q.key && !gap(p.at,q.at) && p.task.phase==q.task.phase && p.initialYaw==q.initialYaw);
    }
}
int main() {
    CHECK(draw::phase({})==draw::Phase::Survey);
    for(int site=215;site<=219;++site){
        Village v;
        milltrade::State stock;
        farm::State f;
        CHECK(farm::purchase(f,v,site));CHECK(draw::phase(f)==draw::Phase::Reserved);
        CHECK(v.order(mill::Square));v.step(1400);CHECK(farm::advance(f,stock,v));
        CHECK(milltrade::exchange(stock,v));CHECK(farm::deliver(f,v));
        const auto& plan=farm::plan(site);CHECK(plan.valid && plan.layout.crowns.size()==67);
        Point last[4]{};
        int jobs[4]={},carts=0,stages=0;
        auto check=[&](bool transition=false){
            const auto phase=draw::phase(f);
            stages|=1<<int(phase);
            const auto cart=draw::cart(f);
            if(cart.live){
                ++carts;
                CHECK(gap(cart.at,farm::cartPosition(f))<1e-9);
                CHECK(mill::permits(cart.at.x,cart.at.y,1.5));
                CHECK(std::abs(gap(cart.forward,{})-1.)<1e-9);
                for(const auto& p:v.people)CHECK(gap(p.pos,cart.at)>1.0);
            }
            for(int i=0;i<4;++i) {
                const auto w=draw::resident(f,i,v.ticks);
                CHECK(w.key==30001+i && w.look==cast::Look::Civilian);
                CHECK(mill::permits(w.at.x,w.at.y,.23));
                CHECK(!mill::inside(mill::farmBarn(site),w.at.x,w.at.y,.23));
                if(!transition)CHECK(gap(w.at,last[i])<.156);
                for(int j=0;j<i;++j)CHECK(gap(w.at,last[j])>.47);
                for(const auto& p:v.people)CHECK(gap(p.pos,w.at)>.55);
                if(f.stage==2)for(const auto& c:plan.layout.crowns)CHECK(gap(c,w.at)>.48);
                if(w.task.equipped()){
                    CHECK(i>0 && farm::workers(f)[i-1]==milltrade::Residents[i].id);
                    if(w.task.job==Kind::Farm && w.task.active())++jobs[i];
                }
                last[i]=w.at;
            }
            if(v.ticks%137==0)replay(f,v.ticks);
        };
        auto run=[&](int ticks){
            while(ticks-->0){v.step();CHECK(farm::advance(f,stock,v));check();}
        };
        check(true);run(plan.deliveryTicks/2);
        v.paused=true;const auto snapshot=farm::encode(f);v.step(100);
        CHECK(farm::advance(f,stock,v) && farm::encode(f)==snapshot);v.paused=false;
        run(farm::duration(f)-f.elapsed);
        CHECK(f.stage==2 && stages==60);
        CHECK(farm::assign(f,3) && farm::sow(f,v));CHECK(draw::foliage(f)==1);
        run(800);
        for(int i=1;i<4;++i)CHECK(jobs[i]>0);
        for(int month=1;month<=3;++month)CHECK(farm::season(f,stock,month));
        CHECK(draw::foliage(f)>1);
        CHECK(farm::season(f,stock,4) && f.bin==36 && !draw::foliage(f));
        CHECK(farm::haulHarvest(f,v));check(true);run(plan.deliveryTicks+400);
        CHECK(!draw::cart(f).live && f.depot==12 && f.bin==24);
        CHECK(carts==2*plan.deliveryTicks);
        CHECK(farm::assign(f,0));run(200);replay(f,v.ticks);
    }
    std::printf("PASS FarmTraffic %d checks\n",checks);
}
