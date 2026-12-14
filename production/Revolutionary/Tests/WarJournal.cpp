#include "Private/Tests/WarSmoke.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"WarJournal failed at line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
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
int main(int argc,char** argv){
    Story s; desk::StoryDesk ui;
    Memory slots;disk::StoryJournal<Memory> journal(slots);
    CHECK(desk::writeWar(journal,s,ui));
    const auto sent=s.save();
    {
        Story injured;
        desk::StoryDesk book;
        CHECK(desk::openWar(injured,book));
        for(auto& man:injured.people)if(man.force==2 && man.id!=2){man.health=55;break;}
        injured.syncWar();
        for(int month=0;month<8;++month) {
            CHECK(month%2?injured.warAdvanceSeconds(int(war::MonthSeconds)):injured.warMonth());
            const auto snapshot=injured.save();
            Story restored;
            CHECK(injured.war.companies[0].readiness<=93 && !snapshot.empty() &&
                  restored.load(snapshot) && restored.save()==snapshot);
            injured=std::move(restored);
        }
    }
    CHECK(slots.writes==2 && s.war.shipments.size()==1);
    CHECK(desk::readWar(journal,s,ui));
    CHECK(s.war.outcome==war::Outcome::Independence);
    const auto win=s.save();
    CHECK(!win.empty() && s.load(win) && s.save()==win);
    CHECK(!s.warMonth() && !s.warSend(0,{1,0,0}) && s.save()==win);
    CHECK(s.load(sent));
    if(argc==2){std::ofstream f(argv[1],std::ios::binary);f<<sent;CHECK(bool(f));}
    const auto body=disk::unpack(sent).body;
    CHECK(body.find(Story::WarTag)==0);
    reject(s,alter(body,"COUNCIL-1","COUNCIL-2"),disk::Status::Unsupported);
    reject(s,alter(body,"REV-WAR 1","REV-WAR 2"),disk::Status::Unsupported);
    reject(s,alter(body,"REV-WAR 1","XXX-WAR 1"));
    reject(s,body.substr(0,body.size()-1));
    reject(s,body+" ");
    const auto head=body.find('\n')+1;
    reject(s,body.substr(0,head)+"0"+body.substr(head));
    reject(s,body.substr(0,head)+"9999999 0 0 0\n");
    std::string raw,chapter;
    int support=0,defense=0,frac=0;
    CHECK(Story::splitWar(body,raw,chapter,support,defense,frac)==disk::Status::Valid);
    auto outer=[&](const std::string& ledger,const std::string& story) {
        return Story::WarTag+std::to_string(ledger.size())+" "+std::to_string(support)+" "+
               std::to_string(defense)+" "+std::to_string(frac)+"\n"+ledger+disk::pack(1,story);
    };
    auto fake=s.war;
    fake.personalIds.pop_back();reject(s,outer(fake.save(),chapter));
    fake=s.war;fake.companies[0].people+=1;reject(s,outer(fake.save(),chapter));
    fake=s.war;fake.legacyBoundary="duplicate";reject(s,outer(fake.save(),chapter));
    frac=Hz;reject(s,outer(raw,chapter));frac=0;
    ++support;reject(s,outer(raw,chapter));--support;
    reject(s,outer(raw,body));
    reject(s,outer(raw,"ALDER4 other"),disk::Status::Unsupported);
    reject(s,outer(raw,"ALDER2 other\n"),disk::Status::Unsupported);
    CHECK(slots.read(1).status==disk::Status::Valid);
    slots.slots[1]=disk::pack(9,alter(body,"REV-WAR 1","REV-WAR 2"));
    CHECK(journal.save(s)!=disk::Result::Saved && slots.writes==2);
    const auto clock=s.war.seconds;
    s.step(1);CHECK(s.warFraction==12 && s.war.seconds==clock);
    Story loaded;CHECK(loaded.load(s.save()));
    s.step(5*60*Hz-1);loaded.step(5*60*Hz-1);
    CHECK(s.war.seconds==clock+3600 && !s.warFraction && s.save()==loaded.save() && !s.save().empty());
    s.paused=true;s.step(Hz);CHECK(s.war.seconds==clock+3600);
    s.paused=false;CHECK(s.defend());
    const auto attack=s.save();
    CHECK(!attack.empty() && loaded.load(attack) && !loaded.warMonth());
    loaded.step(Hz);CHECK(loaded.war.seconds==clock+3601);
    loaded.step(44*Hz);CHECK(loaded.war.lastEncounter==2 && loaded.validWar());
    s.step(45*Hz);CHECK(s.save()==loaded.save() && !s.save().empty());
    std::printf("PASS %d council journal checks. Both endings, pause, 12x and 1x, second encounter.\n",checks);
}
