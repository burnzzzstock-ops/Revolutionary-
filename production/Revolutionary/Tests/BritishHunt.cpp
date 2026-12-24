#include "Domain/BritishHunt.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
namespace {
int checks=0,restores=0;
#define CHECK(x) do {++checks; if(!(x)){std::fprintf(stderr,"BritishHunt %d: %s\n",__LINE__,#x); std::exit(1);}} while(false)
struct Outing {
    Village village;
    scouting::State party;
    ambush::State op;
    spoils::State cargo;
    hunt::State pursuit;
    explicit Outing(double where=4.) {
        CHECK(scouting::depart(party,village));
        op.wagon={where,-35.};
        op.phase=ambush::Phase::Captured;
        op.fight.outcome=skirmish::Outcome::Held;
        int n=0;
        for(int id:party.ids) {
            company::serving(village,id)->pos={where+(n/2)*.9,-35.+.9*(n%2)};
            ++n;
        }
    }
    void take(int choice=5,int raids=1) {
        CHECK(spoils::take(cargo,village,village.find(village.officer)->pos,op.wagon,true,6,choice));
        CHECK(hunt::start(pursuit,village,party,op,cargo,raids));
        CHECK(!hunt::start(pursuit,village,party,op,cargo,raids));
        CHECK(pursuit.active() && pursuit.fight.round==raids);
        CHECK(skirmish::left(pursuit.fight)==hunt::strength(raids));
        restore();
    }
    void restore() {
        const auto bytes=hunt::save(pursuit);
        hunt::State check;
        CHECK(hunt::load(check,village,party,bytes) && hunt::save(check)==bytes);
        pursuit=check;
        ++restores;
    }
    void advance(int n) {
        for(int i=0;i<n && pursuit.active();++i) {
            hunt::step(pursuit,village,party,cargo);
            restore();
        }
    }
};
void triggerAndSave() {
    Outing a;
    auto& v=a.village;
    a.restore();
    CHECK(!hunt::start(a.pursuit,v,a.party,a.op,a.cargo,1));
    a.op.fight.loaded=false;
    a.op.fight.reload=9;
    a.op.fight.volleyReload=24;
    a.take();
    auto& f=a.pursuit.fight;
    CHECK(!f.loaded && f.reload==9 && f.volleyReload==24);
    CHECK(!hunt::volley(a.pursuit,v,a.party));
    CHECK(!hunt::fire(a.pursuit,v,a.party,f.enemies[0].pos));
    const auto before=hunt::save(a.pursuit);
    v.paused=true;
    a.advance(12);
    CHECK(before==hunt::save(a.pursuit));
    v.paused=false;
    a.advance(9);
    CHECK(f.loaded && f.volleyReload==15);
    a.advance(35);
    CHECK(f.enemies[0].windup && f.enemies[0].target==v.officer);
    Outing copy=a;
    a.advance(40);
    for(int i=0;i<40;++i)hunt::step(copy.pursuit,copy.village,copy.party,copy.cargo);
    CHECK(hunt::save(a.pursuit)==hunt::save(copy.pursuit));
    CHECK(v.save()==copy.village.save());
    CHECK(f.wounded>0);
    const auto bytes=hunt::save(a.pursuit);
    for(int variant=0;variant<11;++variant) {
        auto bad=a.pursuit;
        auto& e=bad.fight.enemies[0];
        switch(variant) {
        case 0:bad.lost=-1;break;
        case 1:e.fired=500;break;
        case 2:e.target=999;break;
        case 3:e.pos.y=-56.;break;
        case 4:bad.fight.round=-1;break;
        case 5:e.windup=-1;break;
        case 6:bad.fight.enemies[15].target=4;break;
        case 7:bad.fight.shots=55;break;
        case 8:bad.fight.reload=42;break;
        case 9:bad.fight.outcome=skirmish::Outcome::Held;break;
        case 10:e.fired=2;break;
        }
        CHECK(!hunt::load(a.pursuit,v,a.party,hunt::save(bad)));
        CHECK(bytes==hunt::save(a.pursuit));
    }
    CHECK(!hunt::load(a.pursuit,v,a.party,bytes+" "));
    CHECK(!hunt::load(a.pursuit,v,a.party,bytes.substr(0,bytes.size()-1)));
}
void fightBack() {
    Outing a(-12.);
    a.take();
    auto& v=a.village;
    auto& f=a.pursuit.fight;
    const int reserves=v.find(3)->issuedAmmo,rounds=v.pack.ammunition;
    CHECK(hunt::fire(a.pursuit,v,a.party,f.enemies[0].pos));
    CHECK(!hunt::fire(a.pursuit,v,a.party,f.enemies[0].pos));
    CHECK(f.hits==1 && rounds-v.pack.ammunition==1);
    CHECK(hunt::reload(a.pursuit,v,a.party));
    CHECK(!hunt::reload(a.pursuit,v,a.party));
    a.restore();
    CHECK(hunt::volley(a.pursuit,v,a.party));
    CHECK(!a.pursuit.active() && !skirmish::left(f));
    CHECK(!hunt::volley(a.pursuit,v,a.party));
    CHECK(v.pack.ammunition==rounds-5 && v.find(3)->issuedAmmo==reserves && inventory::valid(v));
    CHECK(spoils::hauling(a.cargo) && !a.cargo.delivered);
    a.restore();
}
void exposure() {
    for(bool wagon:{false,true}) {
        Outing a;
        a.take(wagon?5:1,2);
        a.party.hidden=true;
        a.advance(hunt::ShakeTicks);
        CHECK(a.pursuit.active()==wagon);
        if(!wagon)CHECK(a.pursuit.lost==hunt::ShakeTicks && !a.pursuit.fight.wounded);
        else {
            CHECK(!a.pursuit.lost);
            a.advance(60);
            CHECK(a.pursuit.fight.wounded>0);
        }
    }
    Outing a;
    a.take(1);
    a.party.hidden=true;
    a.advance(14);
    CHECK(a.pursuit.lost==14);
    CHECK(spoils::take(a.cargo,a.village,a.op.wagon,a.op.wagon,true,6,5));
    a.advance(1);
    CHECK(a.pursuit.heavy && !a.pursuit.lost);
    CHECK(a.pursuit.active());
    a.village.people[0].pos={6.,-9.};
    a.advance(1);
    CHECK(!a.pursuit.active() && skirmish::left(a.pursuit.fight)==3);
}
void delay() {
    for(double x:{-44.,-25.,-15.,0.,9.8,27.}) {
        Outing a(x);
        auto& v=a.village;
        a.take(5,7);
        CHECK(company::setHealth(v,v.officer,generals::MinHealth));
        a.advance(hunt::MaxTicks+1);
        CHECK(!a.pursuit.active() && a.pursuit.fight.elapsed==hunt::MaxTicks);
        CHECK(a.pursuit.fight.losses>=1 && a.pursuit.fight.wounded>=1);
        CHECK(v.officer==2 && ambush::relief(v,a.party)==2);
        CHECK(scouting::near(a.party,v,a.op.wagon,10.)>=spoils::Team);
        CHECK(v.find(3)->health==100 && inventory::valid(v));
    }
}
} // namespace
int main() {
    triggerAndSave();
    fightBack();
    exposure();
    delay();
    std::printf("British pursuit passed %d checks including %d field restores.\n",checks,restores);
}
