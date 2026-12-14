// Abstract inventory accounting. No rendering or weapon-operation simulation.
#include "Company.h"
#include "GeneralBridge.h"
#include "VillageCodec.h"
#include <cstdio>
#include <fstream>
#include <string>

using namespace rev;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x); return 1; } } while(false)
static long long total(const Village& v, int Stock::* field) {
    long long result=v.town.*field+v.army.*field+v.cargo.*field+v.pack.*field;
    for(const auto& f:v.forces) result+=f.stores.*field;
    return result; // issuedAmmo is a subdivision of pack, not another stock.
}
static int issued(const Village& v) {
    int result=0; for(const auto& m:v.people) result+=m.issuedAmmo; return result;
}
struct Slots {
    std::string bytes[2];
    disk::Record read(int i) { return bytes[i].empty()?disk::Record{}:disk::unpack(bytes[i]); }
    bool write(int i,const std::string& value) { bytes[i]=value; return true; }
};

int main(int argc,char** argv) {
    Village fresh;fresh.orderedMarch=false;
    CHECK(inventory::valid(fresh) && issued(fresh)==288 && fresh.pack.ammunition==288);
    CHECK(total(fresh,&Stock::ammunition)==1488 && total(fresh,&Stock::food)==236);
    CHECK(fresh.army.ammunition==0 && fresh.army.food==0);
    CHECK(fresh.recruit(false) && fresh.people.back().issuedAmmo==6 && fresh.pack.ammunition==294);
    CHECK(total(fresh,&Stock::ammunition)==1488 && total(fresh,&Stock::food)==236);

    // Both production entry points transfer actual, nonuniform issued balances.
    for(bool host:{false,true}) {
        Village v;v.orderedMarch=false;
        CHECK(inventory::spend(v,{1,17}) && issued(v)==271 && v.pack.ammunition==271);
        const int expected=v.find(2)->issuedAmmo+6*12;
        CHECK(expected==79);
        const auto ammo=total(v,&Stock::ammunition), food=total(v,&Stock::food);
        CHECK(host?v.commission(2):company::commission(v,2));
        CHECK(v.forces.front().stores.ammunition==42+expected && v.pack.ammunition==271-expected);
        CHECK(total(v,&Stock::ammunition)==ammo && total(v,&Stock::food)==food);
        for(const auto& m:v.people) if(m.force) CHECK(m.issuedAmmo==0);
        const auto before=v.save();
        CHECK(!company::commission(v,2) && v.save()==before && inventory::valid(v));
    }

    // A casualty's recorded inventory cannot silently be spent or reissued.
    Village casualty;casualty.orderedMarch=false;
    CHECK(company::setHealth(casualty,3,0));
    CHECK(inventory::spend(casualty,{0,276}));
    CHECK(casualty.pack.ammunition==12 && casualty.find(3)->issuedAmmo==12 && issued(casualty)==12);
    const auto fallen=casualty.save();
    CHECK(!inventory::spend(casualty,{0,1}) && inventory::issue(casualty,4,12)==0 && casualty.save()==fallen);
    Village reread;reread.orderedMarch=false;
    CHECK(reread.load(fallen) && reread.find(3)->issuedAmmo==12 && !reread.find(3)->health);

    Village allocation;allocation.orderedMarch=false;
    for(auto& m:allocation.people) m.issuedAmmo=0;
    allocation.pack.ammunition=5;
    const auto free=allocation.save();
    CHECK(!inventory::spend(allocation,{0,1}) && allocation.save()==free);
    CHECK(inventory::issue(allocation,3,12)==5 && inventory::issue(allocation,3,12)==0);
    CHECK(allocation.pack.ammunition==5 && allocation.find(3)->issuedAmmo==5 && inventory::unissued(allocation)==0);
    CHECK(inventory::issue(allocation,9,-1)==0 && inventory::spend(allocation,{0,5}));
    CHECK(allocation.pack.ammunition==0 && issued(allocation)==0);

    // W06 with a NONEMPTY camp: only the carried ledger changes in the field.
    Village held;held.orderedMarch=false;
    held.army={100,0,0,0,400};
    held.blocked=true;
    CHECK(held.order(Crossing)); held.step(10*Hz);
    Village quiet=held;
    CHECK(held.defend()); held.step(18*Hz); quiet.step(18*Hz);
    CHECK(held.army.food==100 && held.army.ammunition==400);
    // The moving column contests the crossing at 12 s. Through 18 s that is
    // seven inclusive charges, with no debit to the distant camp.
    CHECK(quiet.pack.ammunition-held.pack.ammunition==21 && issued(quiet)-issued(held)==21);
    CHECK(quiet.pack.food-held.pack.food==7 && total(quiet,&Stock::ammunition)-total(held,&Stock::ammunition)==21);

    // Wagon cargo, camp stock and pack are distinct and conserved through pickup.
    Village travel;travel.orderedMarch=false;
    for(auto& m:travel.people) m.issuedAmmo=0;
    travel.pack={};
    haul::Manifest manifest;
    auto route=haul::bind(travel,manifest);
    const auto beforeAmmo=total(travel,&Stock::ammunition), beforeFood=total(travel,&Stock::food);
    CHECK(route.step(travel.count())==haul::Event::Loaded);
    const auto cargo=travel.cargo.ammunition;
    travel.blocked=true;
    const int tick=travel.wagon;
    for(int i=0;i<40;++i) CHECK(route.step(travel.count())==haul::Event::Obstructed);
    CHECK(travel.wagon==tick && travel.cargo.ammunition==cargo);
    travel.blocked=false;
    for(int i=1;i<haul::Leg;++i) route.step(travel.count());
    CHECK(!travel.cargo.ammunition && travel.army.ammunition==cargo);
    travel.band=Crossing;
    CHECK(inventory::pickup(travel,route).ammunition==0 && travel.army.ammunition==cargo);
    travel.band=Camp; manifest.campOwner=2;
    CHECK(inventory::pickup(travel,route).ammunition==0);
    manifest.campOwner=1; travel.paused=true;
    CHECK(inventory::pickup(travel,route).ammunition==0);
    travel.paused=false;
    CHECK(inventory::pickup(travel,route).ammunition==cargo && !travel.army.ammunition);
    CHECK(inventory::pickup(travel,route).ammunition==0);
    for(auto& m:travel.people) m.pos=travel.band;
    inventory::issueNearby(travel);
    CHECK(issued(travel)==cargo && inventory::unissued(travel)==0 && inventory::valid(travel));
    CHECK(total(travel,&Stock::ammunition)==beforeAmmo && total(travel,&Stock::food)==beforeFood);
    route.step(travel.count());
    CHECK(!travel.cargo.ammunition && total(travel,&Stock::ammunition)==beforeAmmo);

    Village saved;saved.orderedMarch=false;
    CHECK(inventory::spend(saved,{2,19}) && saved.commission(2));
    saved.step(103); saved.blocked=saved.paused=true;
    CHECK(saved.order(Crossing));
    Slots slots;
    disk::VillageJournal<Slots> journal(slots);
    CHECK(journal.save(saved)==disk::Result::Saved && journal.restore(reread)==disk::Result::Loaded);
    CHECK(saved.save()==reread.save() && issued(saved)==issued(reread));
    CHECK(disk::unpack(saved.save()).body.find("RV-VILLAGE 3 ")==0);
    const auto good=reread.save();
    for(int i=0;i<4;++i) {
        Village bad=saved;
        if(i==0) bad.pack.ammunition=0;
        if(i==1) bad.people.back().issuedAmmo=13;
        if(i==2) bad.people[1].issuedAmmo=1; // independent member is already consolidated
        if(i==3) bad.pack.arms=1;
        CHECK(!disk::validVillage(bad) && !reread.load(bad.save()) && reread.save()==good);
    }
    auto malformed=good;
    malformed[malformed.size()/2]^=1;
    CHECK(!reread.load(malformed) && reread.save()==good);
    saved.paused=reread.paused=saved.blocked=reread.blocked=false;
    saved.step(60*Hz); for(int i=0;i<60*Hz;++i) reread.step();
    CHECK(saved.save()==reread.save() && inventory::valid(saved));
    slots.bytes[1]=disk::pack(2,"RV-VILLAGE 2 future format");
    CHECK(journal.restore(reread)==disk::Result::Unsupported);

    Village offers;offers.orderedMarch=false;
    CHECK(offers.commission(2));
    Member applicant=company::makeMember(25,false,Depot);
    applicant.issuedAmmo=6;
    CHECK(!generals::available(offers,&applicant));
    applicant.issuedAmmo=0;
    CHECK(generals::available(offers,&applicant));
    for(int file=1;file<argc;++file) {
        std::ifstream input(argv[file],std::ios::binary);
        CHECK(input.good());
        const std::string bytes((std::istreambuf_iterator<char>(input)),{});
        Slots legacy; legacy.bytes[0]=bytes;
        disk::VillageJournal<Slots> old(legacy);
        CHECK(old.restore(reread)==disk::Result::Loaded);
        CHECK(reread.pack.food==0 && reread.pack.ammunition==0 && issued(reread)==0);
        const auto ammo=total(reread,&Stock::ammunition), food=total(reread,&Stock::food);
        const Stock stored=reread.army;
        const auto migrated=reread.save();
        CHECK(old.save(reread)==disk::Result::Saved && old.restore(saved)==disk::Result::Loaded);
        CHECK(saved.save()==migrated && saved.army.food==stored.food && saved.army.ammunition==stored.ammunition);
        CHECK(total(saved,&Stock::ammunition)==ammo && total(saved,&Stock::food)==food && issued(saved)==0);
        CHECK(legacy.bytes[0]==bytes);
    }
    std::printf("PASS carried inventory: %d checks; ID allocations, conservation, physical pickup, casualties and journal continuity.\n",checks);
}
