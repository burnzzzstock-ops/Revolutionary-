#include "Private/Tests/OrdersSmoke.h"
#include "Interface/GrainPage.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>

using namespace rev;
namespace freight=harvestcontract;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"OrdersInterface line %d %s\n",__LINE__,#x); std::exit(1); } } while(false)
struct Slots {
    std::string data[2];
    disk::Record read(int i)const{return data[i].empty()?disk::Record{}:disk::unpack(data[i]);}
    bool write(int i,const std::string& text){data[i]=text;return true;}
};
static void hit(Story& s,desk::StoryDesk& ui,const std::string& key) {
    const auto frame=ui.paint(s);
    for(const auto& b:frame.buttons)if(b.key==key){
        const auto& box=b.box;
        CHECK(ui.click(s,box.x+box.w/2,box.y+box.h/2));
        return;
    }
    CHECK(false);
}
static void layout(const Story& s,const desk::StoryDesk& ui) {
    const auto f=ui.paint(s);
    CHECK(ui.holdsClock() && ui.page()==desk::StoryDesk::Page::Orders && f.buttons.size()>=6);
    for(const auto& item:f.items) {
        const auto& b=item.box;
        CHECK(b.x>=0 && b.y>=0 && b.x+b.w<=1600 && b.y+b.h<=900);
    }
    for(const auto& one:f.buttons)for(const auto& two:f.buttons)if(&one!=&two) {
        const auto& a=one.box; const auto& b=two.box;
        CHECK(one.key!=two.key && (a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y));
    }
}
int main(int argc,char** argv){
    using desk::StoryDesk;
    using freight::Priority;
    using freight::Target;
    Story s; StoryDesk ui; Slots slots;
    disk::StoryJournal<Slots> journal(slots);
    CHECK(desk::writeOrders(journal,s,ui));
    CHECK(desk::readOrders(journal,s,ui));
    Story backup;
    CHECK(journal.restore(backup,true)==disk::Result::Previous);
    if(argc==2)for(int k=0;k<2;++k){
        std::ofstream out(std::string(argv[1])+(k?"/ordersB.sav":"/ordersA.sav"),std::ios::binary);
        CHECK(out.write(slots.data[k].data(),std::streamsize(slots.data[k].size())));
    }
    ui.reset();s=backup;
    hit(s,ui,"9");hit(s,ui,"O");layout(s,ui);
    hit(s,ui,"1");CHECK(s.farm.crew==2 && s.contracts.priority==Priority::Households);
    hit(s,ui,"9");hit(s,ui,"3");CHECK(s.farm.crew==2);
    hit(s,ui,"T");CHECK(!s.farm.cart);
    hit(s,ui,"O");hit(s,ui,"R");hit(s,ui,"9");hit(s,ui,"3");
    CHECK(s.farm.crew==3);
    hit(s,ui,"O");hit(s,ui,"3");hit(s,ui,"F");
    CHECK(ui.takeFreightView() && s.contracts.leader==2 && s.contracts.priority==Priority::Independent);
    CHECK(desk::reachShipment(s,Target::Independent,110));
    const auto load=s.contracts.receipts.back();
    hit(s,ui,"9");hit(s,ui,"O");hit(s,ui,"2");layout(s,ui);
    CHECK(s.contracts.priority==Priority::Home);
    CHECK(s.contracts.receipts.back().target==Target::Independent && s.contracts.receipts.back().leader==2);
    hit(s,ui,"F");
    s.step(load.remaining+60*Hz);
    const auto& delivered=s.contracts.receipts.back();
    CHECK(delivered.serial==load.serial && delivered.status==freight::Status::Delivered);
    CHECK(delivered.petition>0 && freight::payload(delivered)==freight::payload(load));
    const int gift=freight::payload(delivered);
    CHECK(desk::reachShipment(s,Target::Home,1));
    s.step(Hz-1);
    const auto before=s.save();
    CHECK(!before.empty() && journal.save(s)==disk::Result::Saved);
    s.step();const auto after=s.save();
    CHECK(!after.empty() && journal.save(s)==disk::Result::Saved);
    Story old,current;
    CHECK(journal.restore(old,true)==disk::Result::Previous && old.save()==before);
    CHECK(journal.restore(current)==disk::Result::Loaded && current.save()==after);
    old.step();CHECK(old.save()==after);
    CHECK(desk::homeGrain(current)>0);
    const int credited=desk::homeGrain(current);
    current.step(125*Hz);old.step(125*Hz);
    CHECK(current.save()==old.save() && desk::homeGrain(current)==credited);
    s=backup;ui.reset();hit(s,ui,"9");hit(s,ui,"O");hit(s,ui,"2");hit(s,ui,"F");
    s.step(1000*Hz);
    hit(s,ui,"9");hit(s,ui,"O");layout(s,ui);
    CHECK(s.contracts.receipts.size()>4);
    const auto stored=s.save();
    hit(s,ui,"PgDn");layout(s,ui);hit(s,ui,"PgUp");
    CHECK(!stored.empty() && s.save()==stored);
    std::printf("OrdersInterface PASS %d checks. Ward %d food, next home load %d. Unload replay exact.\n",checks,gift,credited);
}
