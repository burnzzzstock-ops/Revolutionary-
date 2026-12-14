#include "../Source/Revolutionary/Domain/Story.h"
#include <cstdio>
using namespace rev;
#define CHECK(x) do {++checks; if(!(x)){std::fprintf(stderr,"Failure at %d: %s (run %d)\n",__LINE__,#x,i);return 1;}}while(false)

int main(){
    int checks=0;
    for(int i=0;i<128;++i) {
        if(!i){
            Story lots;
            lots.town.timber=lots.town.funds=1000;
            for(int n=0;n<9;n++) CHECK(lots.build(Kind::Lumber));
            CHECK(!lots.build(Kind::House)&&lots.build(Kind::Farm)&&lots.hasFarm());
        }
        Story g;
        CHECK(!g.choose(0,0));
        CHECK(g.build(Kind::Farm));
        CHECK(g.speaker()->name=="Joseph Carter");
        auto before=g.save();
        g.town.food=0;
        auto low=g.save();
        CHECK(!g.choose(0,0)&&low==g.save());
        CHECK(g.load(before));
        CHECK(g.choose(0,i&1));
        if(!(i&1))CHECK(g.town.food==176&&g.support==70&&g.find(5)->loyalty==61);
        auto after=g.save();
        CHECK(g.load(after)&&!g.choose(0,0)&&g.save()==after);
        CHECK(g.recruit(i&64));
        CHECK(g.choose(1,(i>>1)&1));
        g.step(35);CHECK(!g.trips);
        CHECK(g.choose(2,(i>>2)&1));
        g.step(49);CHECK(g.wagon==49&&g.cargo.food);
        if(!i) CHECK(!g.load(disk::pack(1,"ALDER1 AAAB 0 0 0\n"+g.Village::save())));
        auto boarded=g.save(); g.step(60); CHECK(g.load(boarded)&&g.save()==boarded);
        g.step(haul::Leg); CHECK(g.wagon==haul::Leg&&!g.cargo.food);
        int armyFood=g.army.food;
        CHECK(g.choose(3,(i>>3)&1));
        if(!(i&8)){
            g.paused=true;g.step(12*Hz);CHECK(g.hold==12*Hz);
            g.paused=false;g.step(30);auto hold=g.save();
            g.step(500);CHECK(g.load(hold)&&g.hold==12*Hz-30&&g.wagon==haul::Leg);
            g.step(g.hold);CHECK(g.wagon==haul::Leg);
        }else CHECK(g.army.food==armyFood-10);
        if(i==0){
            CHECK(g.defend());g.step(45*Hz);
            CHECK(g.defense==Defense::Lost&&g.blocked&&!g.choose(4,0));
            g.toggleRoute();g.step(3);CHECK(!g.blocked&&!g.closed());
            CHECK(g.load(g.save()));
        }
        CHECK(g.order(Crossing)&&g.defend());
        g.step(45*Hz);
        CHECK(g.defense==Defense::Won&&g.blocked);
        CHECK(g.choose(4,(i>>4)&1)&&!g.blocked);
        CHECK(g.control(2));
        int food=g.town.food,funds=g.town.funds,workers=g.workers();
        int wounds=g.find(2)->health;
        CHECK(g.choose(5,(i>>5)&1,2));
        CHECK(g.page==6);
        if(!(i&32)){
            CHECK(g.forces.size()==1&&g.count()==18&&g.workers()==workers);
            CHECK(g.town.food==food-28&&g.town.funds==funds-57);
            CHECK(!g.officer&&!g.control(2)&&g.find(2)->health==wounds);
            CHECK(g.letter()&&!g.letter()&&!g.answer.empty());
        }else CHECK(g.count()==25&&g.town.food==food-18&&!g.letter());
        auto final=g.save();
        Story restored;
        CHECK(restored.load(final)&&restored.save()==final&&restored.receipt==g.receipt);
        final[final.size()/2]^=1;
        CHECK(!restored.load(final)&&restored.save()==g.save());
        auto invalid=disk::pack(1,"ALDER1 B 20 0 0\n"+g.Village::save());
        CHECK(!restored.load(invalid)&&restored.save()==g.save());
        restored.step(50);g.step(50);CHECK(g.save()==restored.save());
        if(!i) {
            CHECK(g.order(Depot));
            g.step(20*Hz);
            CHECK(g.defend());g.step(45*Hz);
            CHECK(g.defense==Defense::Lost&&g.blocked);
            g.toggleRoute();g.step(5);CHECK(!g.blocked);
        }
    }
    std::printf("%d checks passed over 128 story paths.\n",checks);
}
