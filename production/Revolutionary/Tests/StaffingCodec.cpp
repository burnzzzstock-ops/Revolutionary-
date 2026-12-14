#include "Domain/Story.h"
#include "Interface/StoryJournal.h"
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <iterator>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
struct Memory {
    std::string bytes[2];int writes=0;
    disk::Record read(int i)const{return bytes[i].empty()?disk::Record{}:disk::unpack(bytes[i]);}
    bool write(int i,const std::string& value){++writes;bytes[i]=value;return true;}
};
static std::string file(const std::string& path){std::ifstream in(path,std::ios::binary);CHECK(in.good());return {std::istreambuf_iterator<char>(in),{}};}
static uint64_t fingerprint(const std::string& bytes){uint64_t h=14695981039346656037ULL;for(unsigned char c:bytes)h=(h^c)*1099511628211ULL;return h;}
static bool defaults(const Village& v){for(const auto& b:v.buildings)if(b.target!=-1)return false;for(size_t i=0;i<v.laborOrder.size();++i)if(v.laborOrder[i]!=int(i)+1)return false;return true;}
static void roundtrip(const Village& v){Village next;next.orderedMarch=false;const auto bytes=v.save();CHECK(disk::validVillage(v));CHECK(next.load(bytes));CHECK(next.save()==bytes);CHECK(next.laborOrder==v.laborOrder);for(size_t i=0;i<v.buildings.size();++i)CHECK(next.buildings[i].target==v.buildings[i].target);}
static void roundtrip(const Story& s){Story next;next.orderedMarch=false;const auto bytes=s.save();CHECK(disk::validVillage(s));CHECK(next.load(bytes));CHECK(next.save()==bytes);CHECK(next.laborOrder==s.laborOrder);disk::StoryCodec c;CHECK(c.decode(c.encode(s),next)==disk::Status::Valid);CHECK(next.save()==bytes);}
static void reject(const std::string& data){Village live;live.orderedMarch=false;live.buildings[0].target=1;const auto before=live.save();CHECK(!live.load(data));CHECK(live.save()==before);disk::VillageCodec c;CHECK(c.decode(disk::unpack(data).body,live)==disk::Status::Invalid);CHECK(live.save()==before);}
static std::string edit(std::string body,const std::string& from,const std::string& to){const auto p=body.find(from);CHECK(p!=std::string::npos);body.replace(p,from.size(),to);return body;}
static std::string nested(const Story& s,const std::string& villageRecord){
    auto body=disk::unpack(s.save()).body;
    if(body.compare(0,7,"ALDER1 ")==0)return disk::pack(1,body.substr(0,body.find('\n')+1)+villageRecord);
    const auto first=body.find('\n'),end=body.find('\n',first+1);size_t n=0;std::istringstream(body.substr(first+1,end-first-1))>>n;
    const auto chapter=disk::unpack(body.substr(end+1+n)).body;
    return disk::pack(1,body.substr(0,end+1+n)+disk::pack(1,chapter.substr(0,chapter.find('\n')+1)+villageRecord));
}
int main(int argc,char** argv){
    CHECK(argc==1||argc==3);const std::string fixtures=argc==3?argv[1]:(std::filesystem::path(__FILE__).parent_path().parent_path()/"Schemas").string();
    const std::string baseline=argc==3?argv[2]:"";
    Village fresh;fresh.orderedMarch=false;Story chapter,restored;chapter.orderedMarch=false;
    CHECK(fresh.save().size()==4204 && fingerprint(fresh.save())==0x312b45f157bfb614ULL);
    if(!baseline.empty())CHECK(fresh.save()==file(baseline+"/fresh-v3.sav"));
    CHECK(chapter.save().size()==4243 && fingerprint(chapter.save())==0xd85723eee634f0baULL);
    if(!baseline.empty())CHECK(chapter.save()==file(baseline+"/fresh-alder1.sav"));
    chapter.enableRecovery();CHECK(chapter.save().size()==4433 && fingerprint(chapter.save())==0x1d01ea66df425055ULL);
    if(!baseline.empty())CHECK(chapter.save()==file(baseline+"/fresh-alder2.sav"));
    CHECK(restored.load(chapter.save())&&defaults(restored));
    for(const char* name:{"interrupted.sav","succession.sav"}){
        Village old;old.orderedMarch=false;CHECK(old.load(file(fixtures+"/"+name)));CHECK(defaults(old));CHECK(old.pack.food==0&&old.pack.ammunition==0);roundtrip(old);
    }
    Village oldLocals;oldLocals.orderedMarch=false;std::string legacy;
    if(!baseline.empty())legacy=file(baseline+"/legacy-local-v3.sav");
    else {
        Village old;old.orderedMarch=false;CHECK(old.recruit(true)&&old.recruit(false)&&old.recruit(true));
        for(auto& person:old.people)if(person.local && person.id>24)person.name=company::makeMember(person.id,true,person.pos).name;
        for(size_t i=0;i<old.laborOrder.size();++i)old.laborOrder[i]=int(i)+1;
        legacy=old.save();
    }
    CHECK(oldLocals.load(legacy));CHECK(oldLocals.save()==legacy&&defaults(oldLocals));
    Village managed;managed.orderedMarch=false;managed.buildings[0].target=2;managed.buildings[2].target=0;std::swap(managed.laborOrder[0],managed.laborOrder[135]);
    CHECK(disk::unpack(managed.save()).body.compare(0,13,"RV-VILLAGE 4 ")==0);roundtrip(managed);
    CHECK(company::setHealth(managed,1,0));roundtrip(managed); // Civilian 1 remains valid, separate from companion 1.
    Village onlyOrder;onlyOrder.orderedMarch=false;std::swap(onlyOrder.laborOrder[4],onlyOrder.laborOrder[100]);roundtrip(onlyOrder);CHECK(disk::unpack(onlyOrder.save()).body.compare(0,13,"RV-VILLAGE 4 ")==0);
    std::swap(onlyOrder.laborOrder[4],onlyOrder.laborOrder[100]);CHECK(onlyOrder.save()==fresh.save());
    for(int target:{-2,3,INT_MAX}){Village bad;bad.orderedMarch=false;bad.buildings[0].target=target;CHECK(!disk::validVillage(bad));reject(bad.save());}
    for(int target:{0,1,INT_MAX}){Village bad;bad.orderedMarch=false;bad.buildings[4].target=target;CHECK(!disk::validVillage(bad));reject(bad.save());}
    for(int id:{-1,0,137,INT_MAX}){Village bad;bad.orderedMarch=false;bad.laborOrder[0]=id;CHECK(!disk::validVillage(bad));reject(bad.save());}
    Village duplicate;duplicate.orderedMarch=false;duplicate.laborOrder[0]=duplicate.laborOrder[1];CHECK(!disk::validVillage(duplicate));reject(duplicate.save());
    const auto raw=disk::unpack(managed.save()).body;
    reject(disk::pack(1,edit(raw,"LABOR 136","LABOR 135")));
    reject(disk::pack(1,edit(raw,"LABOR 136","LABOR 137")));
    reject(disk::pack(1,edit(raw,"LABOR 136","WORK 136")));
    reject(disk::pack(1,edit(raw,"LABOR 136","LABOR 136 1")));
    reject(disk::pack(1,edit(raw,"LABOR 136 136 ","LABOR 136 ")));
    reject(disk::pack(1,raw+"0\n"));
    auto corrupt=managed.save();corrupt[corrupt.size()/2]^=1;Village atomic;atomic.orderedMarch=false;const auto atomicBefore=atomic.save();CHECK(!atomic.load(corrupt)&&atomic.save()==atomicBefore);
    // A version-4 record with all default workforce values is noncanonical.
    auto lines=disk::unpack(fresh.save()).body;std::istringstream input(lines);std::string line,noncanonical;int lineNo=0;
    while(std::getline(input,line)){
        if(lineNo==0)line=edit(line,"RV-VILLAGE 3 ","RV-VILLAGE 4 ");
        if(lineNo>=10&&lineNo<16)line+=" -1";
        noncanonical+=line+'\n';
        if(lineNo==15){noncanonical+="LABOR 136";for(int id=1;id<=136;++id)noncanonical+=' '+std::to_string(id);noncanonical+='\n';}
        ++lineNo;
    }
    reject(disk::pack(1,noncanonical));
    Village named;named.orderedMarch=false;named.town.food=named.town.funds=named.town.arms=5000;
    CHECK(named.setStaffing(0,0));const int first=named.nextVolunteer();CHECK(first>0&&named.recruit(true));
    CHECK(named.people.back().name==named.civilianName(first));CHECK(named.recruit(false));const int second=named.nextVolunteer();CHECK(named.recruit(true));
    CHECK(named.people.back().name==named.civilianName(second));roundtrip(named);
    CHECK(company::setHealth(named,25,0));roundtrip(named);
    Village falseName=named;falseName.people.back().name="Unknown Person";reject(falseName.save());
    // Both legacy local names and new civilian names survive subsequent recruitment.
    CHECK(oldLocals.recruit(true));roundtrip(oldLocals);CHECK(oldLocals.people[24].name!=oldLocals.people.back().name);
    for(bool recovery:{false,true}){
        Story s;s.orderedMarch=false;if(recovery)s.enableRecovery();CHECK(s.setStaffing(0,1));roundtrip(s);
        const auto known=s.save();const auto futureBody=edit(disk::unpack(s.Village::save()).body,"RV-VILLAGE 4 ","RV-VILLAGE 11 ");
        const auto future=nested(s,disk::pack(1,futureBody));
        disk::StoryCodec codec;Story live;live.orderedMarch=false;const auto before=live.save();
        CHECK(codec.decode(disk::unpack(future).body,live)==disk::Status::Unsupported);CHECK(live.save()==before);
        Memory slots;slots.bytes[0]=disk::pack(8,disk::unpack(known).body);slots.bytes[1]=disk::pack(9,disk::unpack(future).body);
        disk::StoryJournal<Memory> journal(slots);const auto firstSlot=slots.bytes[0],secondSlot=slots.bytes[1];
        CHECK(journal.restore(live)==disk::Result::Unsupported);CHECK(journal.save(s)==disk::Result::Unsupported);CHECK(slots.writes==0&&slots.bytes[0]==firstSlot&&slots.bytes[1]==secondSlot&&live.save()==before);
        auto futureEnvelope=s.Village::save();futureEnvelope[4]=2;
        CHECK(codec.decode(disk::unpack(nested(s,futureEnvelope)).body,live)==disk::Status::Unsupported);
        CHECK(codec.decode(disk::unpack(nested(s,disk::pack(1,raw+"extra"))).body,live)==disk::Status::Invalid);CHECK(live.save()==before);
        slots.bytes[1]=disk::pack(9,disk::unpack(known).body);CHECK(journal.restore(live)==disk::Result::Loaded&&live.save()==s.save());
    }
    disk::VillageCodec villageCodec;Village unchanged;unchanged.orderedMarch=false;const auto before=unchanged.save();
    CHECK(villageCodec.decode(edit(raw,"RV-VILLAGE 4 ","RV-VILLAGE 11 "),unchanged)==disk::Status::Unsupported&&unchanged.save()==before);
    // Staffing and the priority permutation persist through an occupied camp and recapture.
    Story camp;camp.orderedMarch=false;camp.town.food=camp.town.funds=2000;CHECK(camp.setStaffing(0,2));CHECK(camp.build(Kind::Farm));CHECK(camp.choose(0,0));CHECK(camp.recruit(false));CHECK(camp.choose(1,0));CHECK(camp.choose(2,0));
    camp.step(haul::Leg+1);CHECK(camp.choose(3,0));camp.step(camp.hold);camp.step(haul::Leg+56);camp.enableRecovery();CHECK(camp.defend());CHECK(camp.retreat(true));roundtrip(camp);
    const auto order=camp.laborOrder;for(int event=0;event<4;++event)CHECK(camp.chooseRecovery(event,0));
    CHECK(camp.startReturn());camp.people[0].pos=Crossing;CHECK(camp.control(1));camp.step(recovery::ReturnTicks);
    CHECK(camp.recovery.recovered&&camp.buildings[0].target==2&&camp.laborOrder==order);roundtrip(camp);
    CHECK(camp.chooseRecovery(4,0));roundtrip(camp);CHECK(camp.chooseRecovery(5,0));roundtrip(camp);
    std::printf("PASS | %d staffing codec checks: exact old bytes, village1/3/4, ALDER1/2, casualties, corruptions, future protection and recovery.\n",checks);
}
