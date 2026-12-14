// Resident to company, ordered and legacy saves. Exercises the same UI used by Unreal.
#include "Private/Tests/ResidentsSmoke.h"
#include "Interface/ResidentsPage.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"ServiceIdentity line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static void appearance(const Story& s,int id,int key) {
    std::vector<cast::Figure> people;
    cast::project(s,people);
    int seen=0;
    for(const auto& f:people)if(cast::portrait(s,f.key)==id) {
        CHECK(f.key==key);
        ++seen;
    }
    CHECK(seen==1);
    CHECK(cast::portrait(s,cast::BritishBase+3)==0);
}
static void registerTest(bool ordered,int id) {
    Story s; s.orderedMarch=ordered;
    StoryDesk ui;CHECK(moveIn(s,ui));
    CHECK(s.civilianName(id)==(id==73?"Enoch Pike":"Reuben Fiske"));
    appearance(s,73,cast::CivilBase+73);appearance(s,75,cast::CivilBase+75);
    CHECK(ui.key(s,"L") && ui.key(s,id==73?"1":"3") && ui.key(s,"Enter"));
    CHECK(s.workerLot(id)==0);
    s.step(60*Hz);
    CHECK(s.residentWorking(id));
    appearance(s,id,cast::CivilBase+id);
    CHECK(ui.key(s,"R") && ui.key(s,"Enter"));
    CHECK(s.resident(id)->member==25 && s.workerLot(id)<0);
    CHECK(cast::portrait(s,cast::CivilBase+id)==0);
    const int other=148-id;
    CHECK(ui.key(s,"F") && ui.takeFollowResident()==id && !ui.holdsClock());
    CHECK(s.enlistResident(other) && s.resident(other)->member==26);
    appearance(s,id,25);appearance(s,other,26);
    CHECK(s.count()==26 && s.workers()==74);
    CHECK(ui.key(s,"C"));s.step(5*Hz);
    Story replay;CHECK(replay.load(s.save()) && replay.save()==s.save());
    ui.reset();
    CHECK(ui.key(replay,"L") && ui.key(replay,id==73?"1":"3") && ui.key(replay,"F"));
    CHECK(ui.takeFollowResident()==id && !ui.holdsClock());
    for(int tick=0;tick<6*Hz;++tick) {
        replay.step();s.step();CHECK(s.save()==replay.save());
        appearance(replay,id,25);appearance(replay,other,26);
    }
    for(auto& person:s.people) if(person.id==25) {
        person.force=4;
        CHECK(!homes::cannotFollow(s,id).empty());
        person.force=0;person.health=0;CHECK(!homes::cannotFollow(s,id).empty());
    }
    CHECK(ui.key(s,"L") && ui.key(s,id==73?"1":"3") && ui.key(s,"F") && ui.takeFollowResident()==-1);
    CHECK(ui.holdsClock());
}
int main() {
    for(bool ordered:{false,true})for(int id:{73,75})registerTest(ordered,id);
    Story s;StoryDesk ui;CHECK(firstShift(s,ui) && joinRoll(s,ui));
    CHECK(ui.key(s,"F") && ui.takeFollowResident()==73);
    s.step(6*Hz);CHECK(ui.key(s,"C"));
    CHECK(s.pending.x==Crossing.x || s.destination.x==Crossing.x);
    s.step(5*Hz);CHECK(s.find(25)->pos.x>12.);
    Story restored;CHECK(restored.load(s.save()));ui.reset();CHECK(ui.key(restored,"L") && ui.key(restored,"F") && ui.takeFollowResident()==73);
    restored.step(5*Hz);CHECK(std::abs(restored.band.x-Crossing.x)<.1);
    std::printf("PASS %d service checks, member 25 at %.2f %.2f, ordered=%d\n",checks,restored.find(25)->pos.x,restored.find(25)->pos.y,int(restored.orderedMarch));
}
