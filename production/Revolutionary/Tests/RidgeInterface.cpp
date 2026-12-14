#include "Private/Tests/RidgeSmoke.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"RidgeInterface line %d %s\n",__LINE__,#x); std::exit(1); } } while(false)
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
    CHECK(ui.holdsClock() && ui.page()==desk::StoryDesk::Page::Ridge && f.buttons.size()>=6);
    for(const auto& item:f.items) {
        const auto& b=item.box;
        CHECK(b.x>=0 && b.y>=0 && b.x+b.w<=1600 && b.y+b.h<=900);
    }
    for(const auto& one:f.buttons)for(const auto& two:f.buttons)if(&one!=&two) {
        const auto& a=one.box; const auto& b=two.box;
        CHECK(one.key!=two.key && (a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y));
    }
}

int main(){
    Story g; StoryDesk desk; Slots slots;
    disk::StoryJournal<Slots> journal(slots);
    CHECK(north::writeRidge(journal,g,desk));
    CHECK(north::readRidge(journal,g,desk));
    for(int i=1;i<=3;++i){
        Story s; StoryDesk ui;
        CHECK(ui.key(s,"Enter"));
        hit(s,ui,"0");layout(s,ui);
        hit(s,ui,"Enter");CHECK(s.ridgeBook.active());
        hit(s,ui,"E");CHECK(ui.takeCompanyView());
        CHECK(north::climb(s));
        const auto midway=s.save();
        CHECK(!midway.empty() && s.load(midway) && s.save()==midway);
        CHECK(north::meet(s,ui));
        layout(s,ui);
        hit(s,ui,std::to_string(i));CHECK(s.ridgeBook.choice==i);
        layout(s,ui);
        if(i!=2)hit(s,ui,"R");
        CHECK(s.ridgeBook.repair==0);
        hit(s,ui,"R");CHECK(ui.takeRidgeView() && !ui.holdsClock());
        s.step(orchardeconomy::OpenAt-1);CHECK(s.ridgeClosed);
        const auto closing=s.save();
        CHECK(!closing.empty() && s.load(closing) && s.save()==closing);
        CHECK(north::mend(s));
        s.step(orchardeconomy::Journey);
        CHECK(!orchardeconomy::busy(s.ridgeBook));
        CHECK(ui.key(s,"0"));layout(s,ui);
        hit(s,ui,"H");CHECK(ui.takeCompanyView());
        for(int k=0;k<180*Hz && !milltrade::assembled(s,milltrade::HomeSquare);++k)s.step();
        CHECK(milltrade::assembled(s,milltrade::HomeSquare));
        CHECK(ui.key(s,"0"));layout(s,ui);
        hit(s,ui,"Enter");CHECK(s.ridgeBook.unloaded && !s.unloadRidge());
        const auto received=s.save();
        CHECK(!received.empty() && s.load(received) && s.save()==received);
    }
    std::printf("RidgeInterface passed %d checks, 3 agreements, dual-slot replay and returns\n",checks);
}
