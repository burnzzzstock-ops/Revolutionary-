#include "Company.h"
#include "VillageCodec.h"
#include <cmath>
#include <cstdio>
#include <fstream>

using namespace rev;
#define EXPECT(x) do { if(!(x)) { std::fprintf(stderr,"FAIL %d %s\n", __LINE__, #x); return 1; } } while(false)

int main(int argc,char** argv) {
    Village v, healthy; v.orderedMarch=false; // Preserve the original v3 inventory fixture.
    EXPECT(v.control(1) && company::setHealth(v,1,0) && !v.officer);
    const auto fallen=*v.find(1);
    EXPECT(!v.control(1) && !company::setHealth(v,1,5));
    EXPECT(v.appoint(9,Role::Lieutenant) && v.control(9));
    v.step(15*Hz); healthy.step(15*Hz);
    EXPECT(v.town.food==healthy.town.food && v.carry.food==healthy.carry.food);
    EXPECT((v.pack.food-healthy.pack.food)*1000+v.carry.armyFood-healthy.carry.armyFood==60);
    EXPECT(v.council(Policy::Harvest) && v.order(Crossing));
    v.step(10*Hz);
    EXPECT(v.find(1)->health==0 && v.find(1)->history==fallen.history && v.find(1)->loyalty==fallen.loyalty);
    EXPECT(v.find(1)->pos.x==fallen.pos.x && v.find(1)->pos.y==fallen.pos.y);
    Village restored;
    EXPECT(restored.load(v.save()) && restored.officer==9 && restored.officerId(Role::Lieutenant)==9);
    EXPECT(!restored.control(1) && restored.count()==23 && restored.workers()==72);
    EXPECT(restored.commission(2) && restored.count()==16);
    EXPECT(company::setHealth(restored,2,0) && company::setHealth(restored,3,0));
    EXPECT(v.load(restored.save()) && disk::validVillage(v));
    v.step(Hz);
    const auto& force=v.forces.front();
    EXPECT(force.leader==2 && force.strategy.leader!=2 && v.find(force.strategy.leader)->force==2);
    EXPECT(!v.control(force.strategy.leader) && !v.control(2) && !v.control(1));
    EXPECT(v.fund(2,false) && !v.fund(force.strategy.leader,true));
    EXPECT(generals::deliver(v,2,{1,generals::Petition::ProtectRoute})!=generals::Reply::None);
    v.paused=true;
    const std::string snapshot=v.save();
    EXPECT(restored.load(snapshot) && disk::validVillage(restored) && restored.save()==snapshot);
    EXPECT(restored.find(1)->health==0 && restored.find(2)->health==0 && restored.find(3)->health==0);
    if(argc==2) {
        std::ofstream fixture(argv[1],std::ios::binary);
        fixture.write(snapshot.data(),static_cast<std::streamsize>(snapshot.size()));
        fixture.close();
        EXPECT(fixture.good());
    }
    Village invalid=v;
    invalid.officer=1;
    EXPECT(!restored.load(invalid.save()) && !disk::validVillage(invalid) && restored.save()==snapshot);
    invalid=v; invalid.forces[0].strategy.leader=9;
    EXPECT(!restored.load(invalid.save()) && !disk::validVillage(invalid) && restored.save()==snapshot);
    v.paused=restored.paused=false;
    EXPECT(v.defend() && restored.defend());
    v.step(60*Hz);
    for(int i=0;i<60*Hz;++i) restored.step();
    EXPECT(v.save()==restored.save() && v.find(1)->health==0);
    Village full;
    full.town={5000,5000,5000,5000,5000};
    for(int i=0;i<76;++i) EXPECT(full.recruit(false));
    EXPECT(!full.recruit(false) && company::setHealth(full,2,0) && full.recruit(false));
    EXPECT(restored.load(full.save()) && restored.count()==100 && restored.people.size()==101);
    EXPECT(restored.find(2)->health==0 && !restored.control(2));
    Village field;
    field.step(5*Hz);
    EXPECT(field.order(Crossing) && field.recruit(true) && field.recruit(false) && field.build(Kind::Farm));
    EXPECT(field.control(1) && field.control(2) && field.control(1));
    auto anchor=field.find(1)->pos;
    double nearest=100;
    for(int i=0;i<10*Hz;++i) {
        field.step();
        EXPECT(field.find(1)->pos.x==anchor.x && field.find(1)->pos.y==anchor.y);
        for(auto& m:field.people) if(m.id!=1) nearest=std::min(nearest,std::hypot(m.pos.x-anchor.x,m.pos.y-anchor.y));
        if(i==22) EXPECT(restored.load(field.save()));
        if(i>22) restored.step();
    }
    EXPECT(nearest>=.45 && field.save()==restored.save());
    for(auto& m:field.people) if(m.id!=1) EXPECT(m.pos.x>28);
    std::printf("PASS | Fallen officer, replacement, casualties, succession, petition, cap and reload. Minimum separation over 200 ticks %.6f m.\n",nearest);
}
