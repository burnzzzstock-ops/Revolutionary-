#include "Private/Tests/TradesSmoke.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"On site %d %s\n",__LINE__,#x);return EXIT_FAILURE;}}while(false)
int main() {
    rev::Story village;
    rev::desk::StoryDesk desk;
    int id=0;
    for(int view=0;view<4;++view) {
        CHECK(rev::desk::visitTrade(village,desk,view));
        if(!view) {id=rev::desk::neighbor(village);continue;}
        CHECK(rev::desk::neighbor(village)==id);
        int samples=0;
        const int lot=village.workerLot(id);
        for(int t=0;t<7*rev::Hz;++t) {
            std::vector<rev::cast::Figure> people;
            rev::cast::project(village,people,village.occupied());
            int found=0;
            for(const auto& p:people)if(p.key==rev::cast::CivilBase+id) {
                ++found;
                CHECK(p.onStation && !p.working && p.lot==lot);
                CHECK(p.at.x==village.residentPosition(id).x && p.at.y==village.residentPosition(id).y);
                if(p.task.active()) {
                    ++samples;
                    CHECK(p.task.job==village.buildings[lot].kind && village.residentWorking(id));
                }
                if(!t)std::printf("Trade %d, name %s, at %.2f %.2f yaw %.2f tick %d\n",lot,village.civilianName(id).c_str(),p.at.x,p.at.y,p.initialYaw,village.ticks);
            }
            CHECK(found==1);
            village.step();
        }
        CHECK(samples>80 && samples<7*rev::Hz);
    }
    // With only Jonas at the yard, his delivered cart bonus covers a
    // second workshop hand. The visible crew must use that same forecast.
    rev::Story s;
    CHECK(s.build(rev::Kind::Farm));CHECK(s.choose(0,0));CHECK(s.recruit(false));
    CHECK(s.choose(1,0));CHECK(s.choose(2,1));s.step(rev::haul::Leg);
    CHECK(s.fare()==2 && s.fareDelivered());
    CHECK(s.setStaffing(2,1));
    const int timberHand=s.workerAt(2,0);
    auto jonas=std::find(s.laborOrder.begin(),s.laborOrder.end(),rev::Story::Jonas);
    auto timber=std::find(s.laborOrder.begin(),s.laborOrder.end(),timberHand);
    std::iter_swap(jonas,timber);
    CHECK(s.jonasLot()==2);
    s.town.timber=0;s.carry.timber=0;s.blocked=true;
    const auto bytes=s.save();CHECK(!bytes.empty());rev::Story copy;CHECK(copy.load(bytes) && copy.save()==bytes);
    std::vector<rev::cast::Figure> frame;
    rev::cast::project(copy,frame,copy.occupied(),copy.householdWork());
    int paid=0;
    for(const auto& person:frame)if(person.lot==3 && person.working)++paid;
    CHECK(paid==2 && paid==copy.productiveAt(3));
    std::puts("PASS. Three saved commutes, 420 on-site ticks, persistent identity and workshop bonus.");
}
