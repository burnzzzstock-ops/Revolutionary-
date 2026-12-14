#include "Domain/CrossingDefense.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

static Village gathered() {
    Village v;
    v.band=v.destination=Crossing;
    CHECK(v.defend());
    for(int i=0;i<int(v.people.size());++i)
        v.people[i].pos={Crossing.x-1.1*(i/6),.4*(i%6-2.5)};
    return v;
}
static crossing::Step pulse(Village& v,bool offer,int allies=0) {
    const auto state=crossing::inspect(v,allies);
    const bool spent=offer && crossing::needsSupplies(state) && inventory::spend(v,{1,3});
    const auto before=v.save();
    const auto result=crossing::second(v,spent,allies);
    CHECK(v.save()==before);
    v.pressure=result.pressure;
    if(result.finished)v.defense=result.won?Defense::Won:Defense::Lost;
    return result;
}
static void roundtrip(Village& v) {
    const auto data=v.save();CHECK(!data.empty());
    Village copy;CHECK(copy.load(data) && copy.save()==data);
    const auto a=crossing::inspect(v),b=crossing::inspect(copy);
    CHECK(a.phaseName==b.phaseName && a.present==b.present && a.fit==b.fit &&
          a.morale==b.morale && a.led==b.led && a.front==b.front);
    v=std::move(copy);
}

int main() {
    Village v=gathered();
    auto s=crossing::inspect(v);
    CHECK(s.active && s.present==24 && s.fit==24 && s.led && s.morale>=75);
    CHECK(s.stage==crossing::Phase::Approach && !crossing::needsSupplies(s));
    CHECK(s.front==79. && !s.phaseName.empty());
    for(const auto point:std::array<std::pair<int,crossing::Phase>,4>{{
        {12*Hz,crossing::Phase::Contest},{28*Hz,crossing::Phase::Strain},
        {38*Hz,crossing::Phase::Withdrawal},{44*Hz,crossing::Phase::Withdrawal}}}) {
        v.raid=point.first;
        CHECK(crossing::inspect(v).stage==point.second);
        CHECK(crossing::needsSupplies(crossing::inspect(v)));
    }
    v.raid=20*Hz;
    const auto commander=crossing::inspect(v);
    CHECK(v.control(1));
    const auto officer=crossing::inspect(v);
    CHECK(commander.fit==officer.fit && commander.morale==officer.morale && commander.led==officer.led);
    const int ledGain=crossing::second(v,true).pressure-v.pressure;
    CHECK(ledGain>0);
    v.people[0].pos=v.people[1].pos=Depot;
    const auto unsupported=crossing::inspect(v);
    CHECK(!unsupported.led && unsupported.fit==22 && unsupported.morale<officer.morale);
    CHECK(crossing::second(v,true).pressure-v.pressure<ledGain);
    v.people[0].pos=Crossing;
    CHECK(crossing::inspect(v).led);
    v.people[0].health=39;
    CHECK(!crossing::inspect(v).led && crossing::inspect(v).present==23 && crossing::inspect(v).fit==22);
    v.people[0].health=0;
    CHECK(crossing::inspect(v).present==22);

    // Independent, fallen and distant records cannot inflate personal presence.
    Village detached=gathered();
    detached.defense=Defense::Quiet;
    CHECK(detached.commission(8));
    detached.defense=Defense::Approaching;
    detached.raid=20*Hz;
    CHECK(crossing::inspect(detached).present==17);
    const auto without=crossing::second(detached,true,0);
    const auto with=crossing::second(detached,true,7);
    CHECK(with.pressure>without.pressure);
    CHECK(crossing::inspect(detached,-10).morale==crossing::inspect(detached,0).morale);

    Village remote=gathered();remote.raid=20*Hz;
    for(auto& person:remote.people)person.pos=Depot;
    remote.pressure=10;
    CHECK(crossing::inspect(remote).fit==0 && !crossing::needsSupplies(crossing::inspect(remote)));
    CHECK(crossing::second(remote,true).pressure==8);
    remote.people[0].pos=Crossing;
    CHECK(crossing::inspect(remote).fit==1 && !crossing::needsSupplies(crossing::inspect(remote)));
    CHECK(crossing::second(remote,true).pressure==8);

    Village base=gathered();base.raid=20*Hz;base.pressure=30;
    Village hungry=base;hungry.pack.food=0;
    CHECK(crossing::inspect(hungry).morale<crossing::inspect(base).morale);
    CHECK(crossing::second(hungry,false).pressure<base.pressure);
    CHECK(crossing::second(base,true).pressure>base.pressure);
    Village lowTrust=base;
    for(auto& person:lowTrust.people)person.loyalty=0;
    CHECK(crossing::inspect(lowTrust).morale<crossing::inspect(base).morale);
    CHECK(crossing::second(lowTrust,true).pressure<crossing::second(base,true).pressure);
    Village inaccessible=base;inaccessible.band=Depot;
    CHECK(!crossing::needsSupplies(crossing::inspect(inaccessible)));
    CHECK(crossing::second(inaccessible,true).pressure<base.pressure);

    // No time, goods or identities are owned by the helper. Paused and partial
    // seconds are observations only, including the final clock boundary.
    for(int at:{1,12*Hz-1,20*Hz+1,45*Hz}) {
        Village clock=base;clock.raid=at;clock.paused=true;
        const auto snapshot=clock.save();
        const auto result=crossing::second(clock,true,7);
        CHECK(!result.finished && !result.wounds && result.pressure==clock.pressure);
        CHECK(!crossing::needsSupplies(crossing::inspect(clock)) && clock.save()==snapshot);
    }
    base.raid=20*Hz+1;
    CHECK(crossing::second(base,true).pressure==base.pressure);
    base.raid=crossing::Duration+1;
    CHECK(!crossing::second(base,true).finished);

    // Secured historical progress remains irreversible, even if everyone leaves.
    for(int progress=60;progress<=100;++progress) {
        remote.pressure=progress;remote.raid=40*Hz;
        CHECK(crossing::second(remote,false).pressure>=60);
        remote.raid=crossing::Duration;
        const auto final=crossing::second(remote,false);
        CHECK(final.finished && final.won && final.wounds==1);
    }

    for(bool supplied:{false,true}) {
        Village run=gathered();
        const int food=run.pack.food,goods=run.pack.ammunition;
        int spent=0;
        for(int second=1;second<=45;++second) {
            run.raid=second*Hz;
            const int before=run.pack.food;
            const auto result=pulse(run,supplied);
            spent+=before-run.pack.food;
            CHECK(run.pack.food==food-spent && run.pack.ammunition==goods-3*spent);
            CHECK(inventory::valid(run));
            if(second==25)CHECK(supplied?run.pressure>=25:run.pressure<25);
            if(second==18 || second==31)roundtrip(run);
            CHECK(result.finished==(second==45));
            if(result.finished)CHECK(result.won==supplied && result.wounds==(supplied?1:4));
        }
        CHECK(run.defense==(supplied?Defense::Won:Defense::Lost));
        roundtrip(run);
    }

    // One real command and begin action retain the existing automated win path.
    Village command;
    CHECK(command.order(Crossing) && command.defend());
    command.step(25*Hz);
    CHECK(command.pressure>=25);
    const int pressureAt25=command.pressure;
    roundtrip(command);
    command.step(20*Hz);
    CHECK(command.defense==Defense::Won && command.pressure>=60);
    roundtrip(command);

    // Old in-progress records have no extra derived encounter state to migrate.
    Village old=gathered();old.raid=19*Hz+7;old.pressure=22;
    roundtrip(old);
    Village restored;CHECK(restored.load(old.save()));
    for(int second=20;second<=45;++second) {
        old.raid=restored.raid=second*Hz;
        pulse(old,true);pulse(restored,true);
        CHECK(old.save()==restored.save());
    }

    // The cast gets a bounded continuous front, including a late 59->60 win.
    Village pose;
    for(int progress=0;progress<=100;++progress) {
        pose.pressure=progress;
        double previous=79.;
        for(int tick=0;tick<=crossing::Duration;++tick) {
            pose.raid=tick;
            const double x=crossing::front(pose);
            CHECK(std::isfinite(x) && x>=43.6 && x<=79.);
            CHECK(std::abs(x-previous)<.1);
            CHECK(x<=previous+.000001);
            previous=x;
        }
    }
    pose.raid=44*Hz;pose.pressure=59;const double before=crossing::front(pose);
    pose.pressure=60;
    CHECK(std::abs(crossing::front(pose)-before)<.03);
    std::printf("%d crossing encounter checks passed. C/B progress at 25s: %d, final: %d.\n",
                checks,pressureAt25,command.pressure);
}
