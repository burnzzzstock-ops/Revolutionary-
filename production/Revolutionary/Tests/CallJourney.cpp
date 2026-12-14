#include "Private/Tests/CallSmoke.h"
#include <cstdio>
#include <fstream>

using namespace rev;
struct MemoryCall {
    std::string slots[2];
    disk::Record read(int i) const {return slots[i].empty()?disk::Record{}:disk::unpack(slots[i]);}
    bool write(int i,const std::string& data) {slots[i]=data;return true;}
};
// A civilian who is unavailable for hire still has a body. Watch each
// registered adult from departure to return including a replay from disk.
static bool visible(const Story& s) {
    std::vector<cast::Figure> figures;
    cast::project(s,figures,s.occupied(),s.householdWork());
    for(int id:s.household(6)) {
        const auto at=s.residentPosition(id);
        int matches=0;
        for(const auto& f:figures)if(f.key==cast::CivilBase+id) {
            if(std::hypot(at.x-f.at.x,at.y-f.at.y)>1e-8 ||
               (s.careBusy(id) && f.task.equipped()))return false;
            ++matches;
        }
        if(matches!=1)return false;
    }
    return true;
}
static bool companyAtHome() {
    Story s;
    desk::StoryDesk ui;
    if(!desk::callAtFarm(s,ui) || !desk::grantCover(s,ui))return false;
    int home=0,cover=0,travel=0;
    for(int ticks=0;ticks<180*Hz;++ticks) {
        if(!visible(s)) {
            std::fprintf(stderr,"A household member vanished or was duplicated at tick %d.\n",s.ticks);
            return false;
        }
        if(s.care.phase==care::Phase::AtHome) {
            ++home;
            if(s.residentWorking(s.care.cover))++cover;
        } else if(s.care.phase==care::Phase::Complete) {
            if(home!=care::HomeTicks || !cover || !travel)return false;
            std::printf("Visible family PASS. %d travel ticks, %d care ticks, %d ticks of on-site cover while at home.\n",travel,home,cover);
            return true;
        } else ++travel;
        if(ticks%233==0) {
            Story replay;
            if(!replay.load(s.save()) || !visible(replay) || replay.save()!=s.save())return false;
        }
        s.step();
    }
    return false;
}
int main(int argc,char** argv) {
    if(!companyAtHome())return 6;
    MemoryCall storage;
    disk::StoryJournal<MemoryCall> journal(storage);
    Story s;
    desk::StoryDesk ui;
    if(!desk::writeCall(journal,s,ui)) {
        std::fprintf(stderr,"Save path failed at tick %d, care phase %d, panel %d.\n",s.ticks,int(s.care.phase),int(ui.page()));
        return 1;
    }
    Story reloaded;
    if(!desk::readCall(journal,reloaded)) {
        std::fprintf(stderr,"Read path failed at tick %d, care phase %d.\n",reloaded.ticks,int(reloaded.care.phase));
        return 2;
    }
    if(argc==3) {
        for(int slot=0;slot<2;++slot) {
            if(std::ifstream(argv[slot+1]).good())return 3;
            std::ofstream out(argv[slot+1],std::ios::binary);
            out<<storage.slots[slot];
            out.close();
            if(!out)return 4;
        }
    } else if(argc!=1)return 5;
    std::printf("Call journey PASS. Worker %d, relative %d, cover %d, both saves reconciled at tick %d.\n",
        reloaded.care.worker,reloaded.care.relative,reloaded.care.cover,reloaded.ticks);
}
