#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

// The two immutable RVSL records were written by 448ec846e91ba917793bf9e815c5ca7d6b9097b7.
// Fresh Story, startHouse({-11,-12}), step(home::Duration), save(), then
// enableRecovery() and save() again. Never regenerate them with the current writer.
using namespace rev;
using namespace rev::disk;
static int checks=0;
#define CHECK(expr) do { ++checks; if(!(expr)){std::fprintf(stderr,"Household upgrade line %d: %s\n",__LINE__,#expr);std::exit(1);} }while(false)

struct Memory {
    std::string slots[2];
    Record read(int i) const {return slots[i].empty()?Record{}:unpack(slots[i]);}
    bool write(int i,const std::string& bytes) {slots[i]=bytes;return true;}
};

static void upgrade(const std::string& root,int version) {
    const auto path=root+"/completed-alder"+std::to_string(version)+"-v6.sav";
    std::ifstream input(path,std::ios::binary);
    if(!input)std::fprintf(stderr,"Missing fixture %s\n",path.c_str());
    CHECK(input.good());
    const std::string bytes{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
    CHECK(bytes.size()==(version==1?4788u:4978u));
    const auto legacy=unpack(bytes);
    CHECK(legacy.status==Status::Valid && legacy.generation==1);
    const auto tag="ALDER"+std::to_string(version)+" ";
    CHECK(legacy.body.find(tag)==0 && legacy.body.find("RV-VILLAGE 6 ")!=std::string::npos);

    Story direct,decoded,replay;
    StoryCodec codec;
    CHECK(direct.load(bytes));
    CHECK(codec.nestedVillageStatus(legacy.body)==Status::Valid);
    CHECK(codec.decode(legacy.body,decoded)==Status::Valid);
    CHECK(direct.recovery.enabled==(version==2) && direct.ticks==60*Hz);
    CHECK(!direct.site.active() && direct.buildings.size()==7 && direct.buildings[6].kind==Kind::House);
    CHECK(direct.buildings[6].pos.x==-11 && direct.buildings[6].pos.y==-12);
    const auto ids=direct.household(6);
    CHECK(ids.size()==4 && direct.validResidents());
    for(int i=0;i<4;++i) {
        const auto* r=direct.resident(ids[i]);
        CHECK(ids[i]==73+i && r && r->home==6 && !r->member);
        CHECK(r->name==direct.civilianName(ids[i]) && direct.workerLot(ids[i])<0);
    }
    const auto canonical=direct.save();
    const auto body=codec.encode(decoded);
    CHECK(decoded.save()==canonical && unpack(canonical).body==body);
    CHECK(body.find(tag)==0 && body.find("RV-VILLAGE 7 ")!=std::string::npos);
    CHECK(replay.load(canonical) && replay.save()==canonical && replay.household(6)==ids);
    Memory store;
    store.slots[0]=bytes;
    StoryJournal<Memory> journal(store);
    Story live;
    CHECK(journal.restore(live)==Result::Loaded && live.save()==canonical);
    CHECK(journal.save(live)==Result::Saved && store.slots[0]==bytes);
    CHECK(store.read(1).generation==2 && store.read(1).body==body);
    CHECK(journal.restore(live,true)==Result::Previous && live.save()==canonical);
    CHECK(journal.restore(live)==Result::Loaded && live.save()==canonical);
    CHECK(live.assignResident(ids.front(),0) && replay.assignResident(ids.front(),0));
    live.step(3*Hz+7);
    replay.step(3*Hz+7);
    CHECK(live.workerLot(ids.front())==0 && !live.save().empty() && live.save()==replay.save());
    CHECK(journal.save(live)==Result::Saved && journal.restore(decoded)==Result::Loaded);
    CHECK(decoded.save()==live.save() && decoded.household(6)==ids);
    std::printf("PASS ALDER%d completed home v6 -> v7 and rotating saves\n",version);
}
int main(int argc,char** argv) {
    CHECK(argc<=2);
    for(int version:{1,2})upgrade(argc==2?argv[1]:"Schemas",version);
    std::printf("PASS %d household migration checks\n",checks);
}
