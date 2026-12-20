#include "Domain/RaidCargo.h"
#include "Domain/Homestead.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace rev::spoils;
using rev::Village;
using rev::Stock;
using rev::Point;
using rev::Depot;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d  %s\n",__LINE__,#x); std::exit(1); } } while(false)
constexpr Point Cart{68,-4};
static bool same(Stock a,Stock b) {
    return a.food==b.food && a.timber==b.timber && a.ammunition==b.ammunition &&
        a.funds==b.funds && a.arms==b.arms;
}
static Stock plus(Stock a,Stock b) {
    return {a.food+b.food,a.timber+b.timber,a.funds+b.funds,a.arms+b.arms,a.ammunition+b.ammunition};
}
static void verify(const State& s) {
    CHECK(same(plus(plus(load(s),remaining(s)),delivered(s)),Shipment));
    const auto record=encode(s);
    State copy;
    CHECK(!record.empty() && decode(copy,record) && encode(copy)==record);
}
static void packs(State s,Village& v,int slots,int choice=1) {
    // Every possible mix of bundles up to the largest surviving party.
    verify(s);
    if(used(s)==slots) {
        const auto before=encode(s);
        CHECK(!take(s,v,Cart,Cart,true,slots,1) && encode(s)==before);
        return;
    }
    for(int i=choice;i<=4;++i) {
        State next=s;
        CHECK(take(next,v,Cart,Cart,true,slots,i));
        CHECK(used(next)==used(s)+1 && loaded(next) && !hauling(next) && speed(next)==.90);
        packs(next,v,slots,i);
    }
}
int main() {
    State s;
    Village v;
    const auto initial=v.save();
    CHECK(!loaded(s) && !empty(s) && !s.delivered && speed(s)==1.);
    for(int n=1;n<=Scouts;++n)packs({},v,n);
    CHECK(v.save()==initial);
    CHECK(!take(s,v,Cart,Cart,false,5,1));
    CHECK(!take(s,v,Depot,Cart,true,5,1));
    CHECK(!take(s,v,{Cart.x+3.001,Cart.y},Cart,true,5,2));
    CHECK(!take(s,v,{std::numeric_limits<double>::quiet_NaN(),0},Cart,true,5,2));
    CHECK(!take(s,v,Cart,Cart,true,5,6));
    CHECK(!take(s,v,Cart,Cart,true,0,1));
    CHECK(!take(s,v,Cart,Cart,true,3,5));
    CHECK(!deliver(s,v,Depot) && !construct(s,v));
    v.paused=true;
    CHECK(!take(s,v,Cart,Cart,true,8,5));
    v.paused=false;
    CHECK(v.save()==initial && encode(s)==encode({}));
    CHECK(take(s,v,{Cart.x-3,Cart.y},Cart,true,5,1));
    for(int i:{1,4,1,4})CHECK(take(s,v,Cart,Cart,true,5,i));
    CHECK(same(load(s),LodgeCost) && !construct(s,v));
    CHECK(!deliver(s,v,Cart) && !deliver(s,v,{3.001,0}) && !deliver(s,v,Depot,4));
    CHECK(v.save()==initial);
    const auto packed=encode(s);
    State resumed;
    CHECK(decode(resumed,packed) && deliver(resumed,v,{0,3},5));
    CHECK(same(delivered(resumed),LodgeCost) && !loaded(resumed));
    CHECK(same(v.town,plus(Village{}.town,LodgeCost)) && v.support==67);
    CHECK(v.message.find("Jonas Fiske")!=std::string::npos);
    const auto receipt=v.save();
    CHECK(!deliver(resumed,v,Depot) && !take(resumed,v,Cart,Cart,true,5,5));
    CHECK(v.save()==receipt);
    v.town.funds=9;
    CHECK(!construct(resumed,v) && v.town.timber==198);
    CHECK(v.load(receipt));
    CHECK(construct(resumed,v) && resumed.lodge && same(v.town,Village{}.town));
    CHECK(!construct(resumed,v) && same(v.town,Village{}.town));
    verify(resumed);
    reset(resumed);
    CHECK(resumed.lodge && !resumed.delivered && same(remaining(resumed),Shipment));
    verify(resumed);

    // Loading a few bundles first cannot multiply the contents of the cart.
    CHECK(take(s,v,Cart,Cart,true,5,5) && empty(s) && hauling(s) && used(s)==Team);
    CHECK(speed(s)==.55 && same(load(s),Shipment) && !take(s,v,Cart,Cart,true,5,1));
    verify(s);
    const auto cart=encode(s);
    CHECK(decode(resumed,cart));
    v.paused=true;
    CHECK(!deliver(resumed,v,Depot));
    v.paused=false;
    v.defense=rev::Defense::Lost;
    CHECK(!deliver(resumed,v,Depot));
    v.defense=rev::Defense::Quiet;
    v.town.ammunition=1000000000-Shipment.ammunition+1;
    const auto full=v.save();
    CHECK(!deliver(resumed,v,Depot) && v.save()==full && encode(resumed)==cart);
    --v.town.ammunition;
    const auto town=v.town;
    CHECK(!deliver(resumed,v,Depot,3) && deliver(resumed,v,Depot,Team));
    CHECK(!hauling(resumed) && same(v.town,plus(town,Shipment)) && v.support==71);
    CHECK(same(v.pack,Village{}.pack) && same(v.cargo,{}) && same(v.army,{}));
    verify(resumed);
    const auto unloaded=encode(resumed);
    for(const std::string bad:{"","CARGO2 1 0 0 0 0 0 0","CARGO1 8 1 0 0 0 0 0",
        "CARGO1 01 0 0 0 0 0 0","CARGO1 0 0 0 0 0 1 0","CARGO1 -1 0 0 0 0 0 0",
        "CARGO1 1 0 0 0 1 0 1","CARGO1 2 0 0 0 0 0 2","CARGO1 0 0 0 0 1 0 0 ",
        "CARGO1 2147483647 1 1 1 0 0 0","CARGO1 0 0 0 0 0 0"})
        CHECK(!decode(resumed,bad) && encode(resumed)==unloaded);

    // A real civilian recognizes their own enlisted relative across a save.
    Village family;
    CHECK(family.startHouse({-11,-12}));
    family.step(rev::home::Duration);
    CHECK(family.enlistResident(73));
    CHECK(rev::company::setHealth(family,family.resident(73)->member,38));
    CHECK(family.control(1));
    family.people[0].pos=Depot;
    family.support=99;
    const auto officer=family.find(1)->history.size();
    reset(s);
    CHECK(take(s,family,Cart,Cart,true,1,2));
    CHECK(deliver(s,family,Depot,1));
    CHECK(family.support==100 && family.find(1)->history.size()==officer+1);
    CHECK(family.message.find(family.civilianName(74))!=std::string::npos);
    CHECK(family.resident(74)->history.back().find("Enoch Pike")!=std::string::npos);
    CHECK(!construct(s,family));
    Village copy;
    CHECK(copy.load(family.save()) && copy.save()==family.save());
    std::printf("PASS %d raid cargo checks\n",checks);
}
