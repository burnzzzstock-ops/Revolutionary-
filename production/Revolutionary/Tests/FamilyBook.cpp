#include "Interface/StoryDesk.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

static bool contains(const Frame& f,const std::string& text) {
    for(const auto& ink:f.items)if(ink.text.find(text)!=std::string::npos)return true;
    return false;
}
static bool picture(const Frame& f,int id) {
    int count=0;
    for(const auto& ink:f.items)if(ink.plate) {
        CHECK(ink.plate==id);
        CHECK(ink.box.w>100 && ink.box.h>100);
        ++count;
    }
    return count==1;
}
static void legal(const Frame& f) {
    for(const auto& ink:f.items) {
        const auto r=ink.box;
        CHECK(r.x>=0 && r.y>=0 && r.w>0 && r.h>0 && r.x+r.w<=1600 && r.y+r.h<=900);
    }
    for(const auto& b:f.buttons) {
        const auto r=b.box;
        CHECK(r.x>=0 && r.y>=0 && r.w>0 && r.h>0 && r.x+r.w<=1600 && r.y+r.h<=900);
        CHECK(f.hit(r.x+r.w*.5f,r.y+r.h*.5f)==&b);
        for(const auto& other:f.buttons)if(&b!=&other) {
            const auto q=other.box;
            CHECK(r.x+r.w<=q.x || q.x+q.w<=r.x || r.y+r.h<=q.y || q.y+q.h<=r.y);
        }
    }
    for(const auto resolution:std::array<Point,2>{{{2560,1440},{3840,2160}}}) {
        const Fit fit(float(resolution.x),float(resolution.y));
        for(const auto& b:f.buttons) {
            const auto r=fit.place(b.box);
            CHECK(r.x>=0 && r.y>=0 && r.x+r.w<=resolution.x && r.y+r.h<=resolution.y);
        }
    }
}
static bool tap(StoryDesk& ui,Story& s,const std::string& key) {
    const auto f=ui.paint(s);
    for(const auto& b:f.buttons)if(b.key==key)
        return ui.click(s,b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f);
    return false;
}
static bool send(StoryDesk& ui,Story& s,const std::string& key,bool mouse) {
    return mouse?tap(ui,s,key):ui.key(s,key);
}
static void runFrame(StoryDesk& ui,Story& s,int ticks) {
    if(!ui.holdsClock())s.step(ticks);
}
static void roundtrip(Story& s) {
    const auto saved=s.save();CHECK(!saved.empty());
    Story copy;CHECK(copy.load(saved) && copy.save()==saved);
    disk::StoryCodec codec;Story journal;
    CHECK(codec.decode(codec.encode(s),journal)==disk::Status::Valid);
    CHECK(journal.save()==saved);
    s=std::move(copy);
}
static void family(StoryDesk& ui,Story& s,bool mouse) {
    CHECK(send(ui,s,"K",mouse));
    CHECK(ui.page()==StoryDesk::Page::Household && ui.holdsClock());
    const auto f=ui.paint(s);
    CHECK(contains(f,"Sawyer") && contains(f,"Jonas Fiske"));
    CHECK(picture(f,8));legal(f);
}
static void serviceDaniel(StoryDesk& ui,Story& s,bool mouse) {
    CHECK(send(ui,s,"I",mouse));
    CHECK(ui.page()==StoryDesk::Page::Records && ui.selectedId()==8);
    const auto f=ui.paint(s);
    CHECK(contains(f,"Daniel Sawyer") && picture(f,8));legal(f);
    CHECK(contains(f,"RECENT SERVICE"));
}
static void modal(StoryDesk& ui,Story& s,bool mouse) {
    const auto saved=s.save();
    for(const char* token:{"1","2","3","4","R","T","B","C","P","G","Y","Space","Z","Tab"}) {
        CHECK(ui.key(s,token));
        CHECK(ui.page()==StoryDesk::Page::Household && s.save()==saved);
    }
    CHECK(ui.click(s,10,10));
    CHECK(ui.click(s,1110,570));
    runFrame(ui,s,5*Hz);
    CHECK(s.save()==saved);
    CHECK(send(ui,s,"K",mouse));
    CHECK(!ui.holdsClock() && s.save()==saved);
}
static void jobLink(StoryDesk& ui,Story& s,bool mouse,int expectedLot,int expectedWorker) {
    family(ui,s,mouse);
    CHECK(send(ui,s,"J",mouse));
    CHECK(ui.page()==StoryDesk::Page::Jobs && ui.holdsClock());
    CHECK(ui.selectedLot()==expectedLot && ui.selectedWorker(s)==expectedWorker);
    legal(ui.paint(s));
    CHECK(send(ui,s,"J",mouse));
    CHECK(!ui.holdsClock() && ui.takeFocusLot()==expectedLot && ui.takeFocusLot()==-1);
    CHECK(ui.selectedWorker(s)==expectedWorker);
}

int main() {
    // Every founding identity must use its own original portrait and exact name.
    for(bool mouse:{false,true}) {
        Story s;StoryDesk ui;
        CHECK(send(ui,s,"Enter",mouse));
        CHECK(send(ui,s,"I",mouse));
        std::set<int> seen;
        for(int n=0;n<24;++n) {
            const int id=ui.selectedId();
            CHECK(id>=1 && id<=24 && seen.insert(id).second);
            CHECK(s.find(id)->name==story::profiles[id-1].name);
            const auto f=ui.paint(s);
            CHECK(contains(f,story::profiles[id-1].name) && picture(f,id));legal(f);
            CHECK(send(ui,s,"E",mouse));
        }
        CHECK(seen.size()==24);
        CHECK(send(ui,s,"I",mouse));
        for(bool paused:{false,true})for(bool slow:{false,true}) {
            s.paused=paused;s.slow=slow;
            family(ui,s,mouse);modal(ui,s,mouse);
            CHECK(s.paused==paused && s.slow==slow);
        }
        s.paused=false;s.slow=false;
        CHECK(ui.key(s,"Tab") && s.officer==1);
        family(ui,s,mouse);modal(ui,s,mouse);
        CHECK(s.officer==1 && ui.key(s,"Tab") && s.officer==0);

        jobLink(ui,s,mouse,0,3);
        CHECK(s.setStaffing(2,3) && s.setStaffing(0,2) && s.setStaffing(2,4));
        CHECK(s.workerAt(2,3)==3);
        jobLink(ui,s,mouse,2,3);
        roundtrip(s);
        jobLink(ui,s,mouse,2,3);
        CHECK(s.setStaffing(2,3) && s.nextVolunteer()==3 && s.recruit(true));
        CHECK(s.people.back().name=="Jonas Fiske" && s.jonasLot()==-1);
        family(ui,s,mouse);
        CHECK(contains(ui.paint(s),"service"));
        CHECK(send(ui,s,"J",mouse) && ui.page()==StoryDesk::Page::Jobs);
        CHECK(ui.selectedWorker(s)!=3);
        CHECK(send(ui,s,"Esc",false) && !ui.holdsClock());
        roundtrip(s);
        family(ui,s,mouse);
        CHECK(contains(ui.paint(s),"service"));
        CHECK(send(ui,s,"K",mouse));
    }

    for(bool mouse:{false,true})for(int branch=0;branch<2;++branch) {
        Story s;StoryDesk ui;
        CHECK(send(ui,s,"Enter",mouse));
        CHECK(send(ui,s,"1",mouse));
        CHECK(send(ui,s,"N",mouse) && send(ui,s,"1",mouse) && s.page==1);
        CHECK(send(ui,s,"T",mouse));
        CHECK(send(ui,s,"N",mouse) && send(ui,s,"1",mouse) && s.page==2);
        family(ui,s,mouse);
        CHECK(send(ui,s,"N",mouse));
        CHECK(send(ui,s,branch?"2":"1",mouse) && s.page==3 && s.fare()==branch+1);
        family(ui,s,mouse);
        CHECK(contains(ui.paint(s),branch?"16 food":"16 funds"));
        serviceDaniel(ui,s,mouse);
        CHECK(contains(ui.paint(s),branch?"feed":"fares"));
        CHECK(send(ui,s,"I",mouse));
        if(branch)CHECK(s.setStaffing(2,3) && s.setStaffing(0,2) && s.setStaffing(2,4));
        runFrame(ui,s,haul::Leg);
        CHECK(s.waitingCart());
        family(ui,s,mouse);
        CHECK(contains(ui.paint(s),branch?"0.04":"0.05"));
        CHECK(send(ui,s,"N",mouse) && send(ui,s,"2",mouse));
        CHECK(send(ui,s,"C",mouse) && send(ui,s,"B",mouse));
        runFrame(ui,s,45*Hz);
        CHECK(s.defense==Defense::Won);
        CHECK(send(ui,s,"N",mouse) && send(ui,s,"1",mouse) && s.page==5);

        // The household action chooses Daniel, not a stale selection elsewhere.
        family(ui,s,mouse);
        CHECK(send(ui,s,"N",mouse));
        CHECK(ui.selectedId()==8 && contains(ui.paint(s),"Daniel Sawyer"));legal(ui.paint(s));
        const int count=s.count(),workers=s.workers(),funds=s.town.funds;
        CHECK(send(ui,s,"1",mouse));
        CHECK(s.page==6 && s.leader==8 && s.find(8)->force==8);
        CHECK(s.count()==count-7 && s.workers()==workers && s.town.funds==funds-57);
        CHECK(ui.page()==StoryDesk::Page::Petition && ui.holdsClock());
        const auto commissioned=s.save();
        CHECK(ui.key(s,"1") && s.save()==commissioned);
        CHECK(send(ui,s,"Y",mouse) && s.reply==(branch?3:2));
        CHECK(s.forces[0].strategy.petition==generals::Petition::ProtectRoute);
        CHECK(s.forces[0].strategy.commitment==(branch?0:generals::AgreementSeconds));
        const auto answered=s.save();
        CHECK(ui.key(s,"Y") && s.save()==answered);
        roundtrip(s);
        CHECK(s.save()==answered);
        CHECK(send(ui,s,"G",mouse) && !ui.holdsClock());
        CHECK(ui.takeRoadView() && !ui.takeRoadView());
        CHECK(s.save()==answered && !s.control(8));

        family(ui,s,mouse);
        CHECK(contains(ui.paint(s),"Separate command") && picture(ui.paint(s),8));
        CHECK(contains(ui.paint(s),branch?"declined":"agreed"));
        serviceDaniel(ui,s,mouse);
        CHECK(contains(ui.paint(s),"independent"));
        const auto independent=s.save();
        CHECK(ui.key(s,"1") && ui.key(s,"2") && s.save()==independent);
        CHECK(s.find(8)->force==8 && s.find(8)->role==Role::General);
        CHECK(send(ui,s,"E",mouse) && s.present(ui.selectedId()) && ui.selectedId()!=8);
        family(ui,s,mouse);
        serviceDaniel(ui,s,mouse);
        CHECK(send(ui,s,"I",mouse));
        roundtrip(s);
        ui.reset();
        family(ui,s,mouse);
        serviceDaniel(ui,s,mouse);
        CHECK(picture(ui.paint(s),8) && s.find(8)->force==8);
    }

    // A lost companion's family and service record remain inspectable, read-only.
    Story fallen;StoryDesk ui;
    CHECK(ui.key(fallen,"Enter") && company::setHealth(fallen,8,0));
    family(ui,fallen,true);
    CHECK(contains(ui.paint(fallen),"Out of service"));
    serviceDaniel(ui,fallen,true);
    const auto before=fallen.save();
    CHECK(ui.key(fallen,"1") && ui.key(fallen,"2") && fallen.save()==before);
    CHECK(ui.key(fallen,"E") && fallen.present(ui.selectedId()) && ui.selectedId()!=8);
    std::printf("%d family book integration checks passed.\n",checks);
}
