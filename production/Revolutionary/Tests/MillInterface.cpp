#include "Private/Tests/MillSmoke.h"
#include "Private/Tests/WarSmoke.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"MillInterface failed at line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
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
int main(int argc,char** argv) {
    Story s;desk::StoryDesk ui;Memory slots;disk::StoryJournal<Memory> journal(slots);
    CHECK(desk::beginRoad(s,ui));
    CHECK(desk::crossSeam(s,ui));
    CHECK(desk::reachMill(s,ui));
    CHECK(journal.save(s)==disk::Result::Saved);
    CHECK(desk::loadMill(s,ui));
    CHECK(journal.save(s)==disk::Result::Saved);
    const auto manifest=disk::unpack(s.save()).body;
    reject(s,alter(manifest,"MILL 1 ","MILL 2 "));
    reject(s,alter(manifest,"MILL 1 ","MILL 3 "),disk::Status::Unsupported);
    reject(s,alter(manifest,"MILL 1 ","MILL 1 -3 "));
    reject(s,alter(manifest,"MILL-ROAD-1","MILL-ROAD-2"),disk::Status::Unsupported);
    reject(s,manifest.substr(0,manifest.find('\n',20)+1)+s.save());
    if(argc==2)for(int k=0;k<2;++k) {
        std::ofstream output(std::string(argv[1])+(k?"/arrivalB.sav":"/arrivalA.sav"),std::ios::binary);
        CHECK(output.write(slots.slots[k].data(),std::streamsize(slots.slots[k].size())));
    }
    CHECK(desk::readMill(journal,s,ui));
    CHECK(s.millBook.trades==1 && s.millBook.returns==1);
    const auto home=s.town;
    CHECK(ui.key(s,"Enter") && s.town.timber==home.timber && s.town.funds==home.funds);
    CHECK(ui.key(s,"E") && desk::reachMill(s,ui) && desk::loadMill(s,ui) && desk::returnRoad(s,ui));
    CHECK(s.millBook.trades==2 && s.millBook.returns==2);
    std::printf("MillInterface PASS %d checks, %d ticks\n",checks,s.ticks);
}
