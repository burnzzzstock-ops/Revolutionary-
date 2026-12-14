#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <iterator>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::exit(1);}}while(false)
static std::string read(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);CHECK(bool(f));return {std::istreambuf_iterator<char>(f),{}};}
static std::string replace(std::string s,const std::string& a,const std::string& b){auto n=s.find(a);CHECK(n!=std::string::npos);s.replace(n,a.size(),b);return s;}
static void replay(Village v){Village copy;CHECK(copy.load(v.save()));CHECK(copy.orderedMarch==v.orderedMarch && copy.save()==v.save());for(int i=0;i<240;++i){v.step();copy.step();CHECK(v.save()==copy.save());}}
static void replay(Story s){Story copy;CHECK(copy.load(s.save()));CHECK(copy.orderedMarch==s.orderedMarch && copy.save()==s.save());for(int i=0;i<240;++i){s.step();copy.step();CHECK(s.save()==copy.save());}}
struct Memory{std::string bytes[2];int writes=0;disk::Record read(int i)const{return bytes[i].empty()?disk::Record{}:disk::unpack(bytes[i]);}bool write(int i,const std::string& s){++writes;bytes[i]=s;return true;}};
int main(int argc,char** argv){
 Village fresh;CHECK(fresh.orderedMarch);CHECK(disk::unpack(fresh.save()).body.find("RV-VILLAGE 10 ")==0);replay(fresh);
 if(argc>1){std::ofstream f(argv[1],std::ios::binary);CHECK(bool(f));f<<fresh.save();CHECK(bool(f));}
 Village legacy;legacy.orderedMarch=false;CHECK(disk::unpack(legacy.save()).body.find("RV-VILLAGE 3 ")==0);replay(legacy);
 for(bool ordered:{false,true}){
  Village v;v.orderedMarch=ordered;CHECK(v.startYard({27,-14}));v.step(117);CHECK(v.order(Crossing));v.step(19);replay(v);
  CHECK(v.control(1));replay(v);v.paused=true;replay(v);
  for(bool recovery:{false,true}){Story s;s.orderedMarch=ordered;if(recovery)s.enableRecovery();CHECK(s.startYard({27,-14}));s.step(47);replay(s);}
 }
 const auto raw=disk::unpack(fresh.save()).body;
 for(const char* mode:{"FORMATION 0","FORMATION 2","FORMATION -1","FORMATION 01","FORMATION 1 1","MARCH 1",""}){
  Village live=legacy;const auto prior=live.save();const auto bad=replace(raw,"FORMATION 1",mode);
  CHECK(!live.load(disk::pack(1,bad)) && live.save()==prior && !live.orderedMarch);
  CHECK(disk::VillageCodec{}.decode(bad,live)==disk::Status::Invalid && live.save()==prior);
 }
 for(bool recovery:{false,true}){
  Story s;if(recovery)s.enableRecovery();Story live;live.orderedMarch=false;const auto prior=live.save();
  const auto known=s.save();auto future=replace(disk::unpack(s.Village::save()).body,"RV-VILLAGE 10 ","RV-VILLAGE 13 ");
  // Rebuild every nested envelope, so unsupported detection reaches the schema.
  auto body=disk::unpack(known).body;
  if(!recovery)body=body.substr(0,body.find('\n')+1)+disk::pack(1,future);
  else{auto a=body.find('\n'),b=body.find('\n',a+1);auto n=std::stoul(body.substr(a+1,b-a-1));auto inner=disk::unpack(body.substr(b+1+n)).body;body=body.substr(0,b+1+n)+disk::pack(1,inner.substr(0,inner.find('\n')+1)+disk::pack(1,future));}
  CHECK(disk::StoryCodec{}.decode(body,live)==disk::Status::Unsupported && live.save()==prior);
  Memory m;m.bytes[0]=disk::pack(8,disk::unpack(known).body);m.bytes[1]=disk::pack(9,body);const auto old0=m.bytes[0],old1=m.bytes[1];
  disk::StoryJournal<Memory> journal(m);CHECK(journal.restore(live)==disk::Result::Unsupported);CHECK(journal.save(s)==disk::Result::Unsupported);CHECK(!m.writes&&m.bytes[0]==old0&&m.bytes[1]==old1);
 }
 const auto fixtures=std::filesystem::path(__FILE__).parent_path().parent_path()/"Schemas";
 for(const char* name:{"interrupted.sav","succession.sav"}){Village v;CHECK(v.load(read(fixtures/name))&&!v.orderedMarch);replay(v);}
 // Optional supplied records are audit inputs and are never modified.
 for(int i=2;i<argc;++i){const auto bytes=read(argv[i]);const auto record=disk::unpack(bytes);CHECK(record.status==disk::Status::Valid);if(record.body.find("ALDER")==0){Story s;CHECK(disk::StoryCodec{}.decode(record.body,s)==disk::Status::Valid);CHECK(!s.orderedMarch);CHECK(disk::unpack(s.save()).body==record.body);replay(s);}else{Village v;CHECK(disk::VillageCodec{}.decode(record.body,v)==disk::Status::Valid);CHECK(!v.orderedMarch);CHECK(disk::unpack(v.save()).body==record.body);replay(v);}}
 std::printf("PASS %d formation codec checks\n",checks);
}
