#include "Private/Tests/HarvestSmoke.h"
#include "Private/Tests/WarSmoke.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"HarvestInterface failed at line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
struct Memory {
    std::string slots[2];int writes=0;
    disk::Record read(int i) const {
        return slots[i].empty()?disk::Record{}:disk::unpack(slots[i]);
    }
    bool write(int i,const std::string& data) {++writes;slots[i]=data;return true;}
};
static std::string alter(std::string value,const std::string& a,const std::string& b){
    auto i=value.find(a);CHECK(i!=std::string::npos);value.replace(i,a.size(),b);return value;
}
static void reject(Story& s,const std::string& body,disk::Status code=disk::Status::Invalid) {
    const auto good=s.save();
    CHECK(!s.load(disk::pack(1,body)) && s.save()==good);
    CHECK(disk::StoryCodec{}.decode(body,s)==code && s.save()==good);
}
static void hit(Story& s,desk::StoryDesk& ui,const std::string& token) {
    const auto frame=ui.paint(s);
    for(const auto& button:frame.buttons)if(button.key==token) {
        const auto r=button.box;
        CHECK(ui.click(s,r.x+r.w/2,r.y+r.h/2));return;
    }
    CHECK(false);
}
int main(int argc,char** argv) {
    Story s;desk::StoryDesk ui;Memory slots;disk::StoryJournal<Memory> journal(slots);
    CHECK(ui.key(s,"Enter"));
    const auto fresh=s.save();
    hit(s,ui,"9");
    CHECK(ui.holdsClock());
    for(int site:{3,4,0,1,2}) {hit(s,ui,"E");CHECK(ui.farmSite==site && !s.farm.active());}
    hit(s,ui,"Esc");CHECK(s.save()==fresh);
    hit(s,ui,"9");hit(s,ui,"Enter");
    CHECK(s.farm.site==217 && !s.millBook.active() && !s.save().empty());
    const auto reserved=s.save();
    hit(s,ui,"Enter");CHECK(reserved==s.save());
    Story restored;
    CHECK(restored.load(reserved) && restored.save()==reserved && restored.load(fresh) && !restored.farm.active());
    desk::StoryDesk road;
    CHECK(desk::beginRoad(restored,road));
    Story march;
    desk::StoryDesk play;
    CHECK(desk::surveyFarm(march,play));
    CHECK(desk::startFarm(march,play));
    CHECK(!march.order({216,-13}));
    march.step(19*Hz);
    const auto before=march.save();
    CHECK(!before.empty() && restored.load(before) && restored.save()==before);
    CHECK(desk::plantFarm(march,play));
    CHECK(play.key(march,"Enter") && march.farm.seeds==2);
    auto single=march;
    auto one=play;
    hit(single,one,"1");
    for(int month=1;month<=4;++month)hit(single,one,"Space");
    CHECK(single.farm.produced==12);
    auto swap=march;
    auto temp=play;
    hit(swap,temp,"Space");hit(swap,temp,"R");hit(swap,temp,"3");
    for(int month=2;month<=4;++month)hit(swap,temp,"Space");
    CHECK(swap.farm.produced==24);
    const int tick=march.ticks;
    CHECK(march.warAdvanceSeconds(int(war::MonthSeconds)-march.war.seconds-1));
    march.step(2);
    CHECK(march.ticks==tick+2 && march.farm.month==1 && march.war.month==1);
    CHECK(play.key(march,"Esc") && play.key(march,"7") && play.key(march,"Space"));
    CHECK(march.farm.month==4 && march.farm.bin==36 && march.farm.produced==36);
    Story trial;
    desk::StoryDesk desk;
    CHECK(rev::desk::writeHarvest(journal,trial,desk));
    const auto saved=trial.save();
    CHECK(!saved.empty());
    const auto manifest=disk::unpack(saved).body;
    reject(trial,alter(manifest,"FARM 1 ","FARM 2 "),disk::Status::Unsupported);
    reject(trial,alter(manifest,"HARVEST-1","HARVEST-2"),disk::Status::Unsupported);
    reject(trial,alter(manifest,"FARM 1 216 ","FARM 1 209 "));
    auto stale=trial;
    stale.war.seconds=0;stale.war.month=5;
    CHECK(stale.save().empty());
    reject(trial,manifest.substr(0,manifest.find('\n',18)+1)+saved);
    const auto off=manifest.find('\n',18)+1;
    const auto inner=disk::unpack(manifest.substr(off));
    reject(trial,manifest.substr(0,off)+disk::pack(1,alter(inner.body,"MILL 1 ","MILL 2 ")));
    reject(trial,manifest.substr(0,off)+disk::pack(1,alter(inner.body,"MILL 1 ","MILL 3 ")),disk::Status::Unsupported);
    if(argc==2)for(int k=0;k<2;++k){
        std::ofstream file(std::string(argv[1])+(k?"/harvestB.sav":"/harvestA.sav"),std::ios::binary);
        CHECK(file.write(slots.slots[k].data(),std::streamsize(slots.slots[k].size())));
    }
    const int pending=trial.farm.cart;
    trial.paused=true;trial.step(500);CHECK(trial.farm.cart==pending);trial.paused=false;
    for(int n=0;n<pending;++n) {
        CHECK(restored.load(trial.save()) && restored.save()==trial.save());
        trial.step();CHECK(trial.farm.depot==(n==pending-1?12:0) && trial.validFarm());
    }
    CHECK(rev::desk::readHarvest(journal,s,ui));
    CHECK(s.farm.collected==12 && s.millBook.returns==1);
    std::printf("HarvestInterface PASS %d checks, %d mid-cart restores, %d food harvested, %d collected.\n",checks,pending,s.farm.produced,s.farm.collected);
}
