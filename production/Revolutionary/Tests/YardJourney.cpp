#include "Private/Tests/YardSmoke.h"
#include <cstdio>
#include <fstream>
using namespace rev;
struct YardDisk {
    std::string slots[2];
    disk::Record read(int i) const {return slots[i].empty()?disk::Record{}:disk::unpack(slots[i]);}
    bool write(int i,const std::string& data) {slots[i]=data;return true;}
};
int main(int argc,char** argv) {
    YardDisk memory;
    disk::StoryJournal<YardDisk> journal(memory);
    Story s;
    desk::StoryDesk ui;
#define REQUIRE(x) do {if(!(x)){std::fprintf(stderr,"YardJourney failure at %d tick=%d buildings=%d phase=%d site=%d\n",__LINE__,s.ticks,int(s.buildings.size()),int(s.care.phase),s.site.elapsed);return 1;}}while(false)
    REQUIRE(desk::openYard(s,ui));
    auto before=s.save();
    ui.aimHouse({15.,-12.});
    REQUIRE(!ui.placementValid(s) && ui.key(s,"Enter") && ui.placingYard());
    REQUIRE(ui.key(s,"E") && ui.takeHouseView() && ui.placementValid(s) &&
            ui.houseAim().x==27 && ui.houseAim().y==-14 && s.save()==before);
    s=Story{};ui=desk::StoryDesk{};
    REQUIRE(desk::writeYard(journal,s,ui));
    const int travel=s.site.delivery;
    std::printf("Yard route %.3f m, %d waypoints, %d ticks to arrival, %d to completion. Crew %d and %d.\n",
        yard::pathLength(s.site.path),int(s.site.path.size()),travel,home::duration(s.site),s.site.crew[0],s.site.crew[1]);
    Story restored;
    REQUIRE(desk::readYard(journal,restored));
    s=Story{}; ui=desk::StoryDesk{};
    REQUIRE(desk::openYard(s,ui) && desk::dispatchYard(s,ui));
    s.step(21);
    const auto noHomes=s.save();
    REQUIRE(desk::raiseYard(s));
    const auto ready=s.save();
    s=Story{}; ui=desk::StoryDesk{};
    REQUIRE(desk::employSawyer(s,ui));
    REQUIRE(desk::reliefSawyer(s,ui));
    const auto relief=s.save();
    Story second;
    REQUIRE(second.load(relief));
    REQUIRE(desk::finishSawyer(s) && desk::finishSawyer(second) && second.save()==s.save());
    std::printf("Yard journey PASS worker %d, cover %d, plot 8. Restored generations converged at %d. Returned at %d.\n",
        s.care.worker,s.care.cover,restored.ticks,s.ticks);
    const std::string samples[]={memory.slots[0],memory.slots[1],noHomes,ready,relief,s.save()};
    if(argc==7)for(int n=0;n<6;++n) {
        REQUIRE(!samples[n].empty() && !std::ifstream(argv[n+1]).good());
        std::ofstream out(argv[n+1],std::ios::binary);
        out<<samples[n];
        out.close();
        REQUIRE(out);
    }
    else REQUIRE(argc==1);
}
