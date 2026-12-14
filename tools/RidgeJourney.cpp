#include "Private/Tests/RidgeSmoke.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks=0,reopens=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"RidgeJourney failed on line %d: %s\n",__LINE__,#x); std::exit(1); }} while(false)
static void reopen(Story& s){
    const auto before=s.save();
    Story next;
    CHECK(!before.empty() && next.load(before) && before==next.save());
    CHECK(next.ridgeBook.choice==s.ridgeBook.choice && next.count()==s.count() && next.officer==s.officer);
    s=std::move(next);
    ++reopens;
}
static void roundTrip(Story& s,StoryDesk& ui){
    const int size=s.count();
    const bool repeat=s.ridgeBook.active();
    const auto post=s.ridgeBook.returnedTimber;
    const int initial=s.ridgeBook.choice;
    auto press=[&](const char* key){CHECK(ui.key(s,key));};
    press("0");
    if(!milltrade::assembled(s,milltrade::HomeSquare)){
        press("H");
        CHECK(ui.takeCompanyView());
        for(int k=0;k<180*Hz && !milltrade::assembled(s,milltrade::HomeSquare);++k)s.step();
        CHECK(milltrade::assembled(s,milltrade::HomeSquare));
        press("0");
    }
    if(!repeat)press("Enter");
    if(s.pack.food<12)press("Enter");
    CHECK(s.pack.food>=8);
    CHECK(s.ridgeBook.active());
    press("E");
    CHECK(ui.takeCompanyView() && north::climb(s));
    press("Tab");
    CHECK(s.officer && s.find(s.officer)->pos.y>20.);
    reopen(s);
    press("Tab");
    CHECK(!s.officer);
    if(!repeat){
        CHECK(north::meet(s,ui));
        CHECK(north::watch(s,ui));
        s.step(orchardeconomy::Journey);
        press("Space"); CHECK(s.paused);
        const auto before=s.save();
        s.step(10*Hz);
        CHECK(!before.empty() && before==s.save());
        reopen(s);
        press("Space"); CHECK(!s.paused);
        CHECK(north::mend(s));
    }else{
        for(int j=0;j<150*Hz && !s.ridgeArrived();++j)s.step();
        CHECK(s.ridgeArrived() && !s.ridgeClosed && s.ridgeBook.choice==initial);
    }
    reopen(s);
    press("0");
    press("T");
    CHECK(s.ridgeBook.exportTimber==4);
    press("H");
    CHECK(ui.takeCompanyView());
    for(int k=0;k<180*Hz && !milltrade::assembled(s,milltrade::HomeSquare);++k){
        s.step();
        if(k%500==0)reopen(s);
    }
    CHECK(milltrade::assembled(s,milltrade::HomeSquare));
    press("0");press("Enter");press("Esc");
    CHECK(s.ridgeBook.returnedTimber==post+4 && s.count()==size && !s.unloadRidge());
    reopen(s);
    std::printf("Ridge company of %d, exchanges %d, %d returned timber, %d missed meals, tick %d\n",
        size,s.ridgeBook.trades,s.ridgeBook.returnedTimber,s.ridgeBook.hungry,s.ticks);
}
int main(){
    Story active;
    StoryDesk ui;
    CHECK(runStorySmoke(active,ui));
    const auto leader=active.leader;
    roundTrip(active,ui);
    roundTrip(active,ui);
    CHECK(active.leader==leader && !active.control(leader));
    CHECK(ui.key(active,"7") && ui.page()==StoryDesk::Page::War);
    CHECK(ui.key(active,"Space") && active.war.month==3);
    reopen(active);
    Story large;
    StoryDesk oversight;
    // Deliberately funded stress fixture. The normal starting village cannot hire these for free.
    large.town={5000,5000,5000,5000,5000};
    CHECK(oversight.key(large,"Enter"));
    while(large.count()<100)CHECK(large.recruit(false));
    CHECK(!large.recruit(false));
    roundTrip(large,oversight);
    roundTrip(large,oversight);
    std::printf("PASS RidgeJourney %d checks, %d byte-identical reopens\n",checks,reopens);
}
