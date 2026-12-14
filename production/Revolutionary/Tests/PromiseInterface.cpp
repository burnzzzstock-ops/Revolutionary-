#include "Private/Tests/PromiseSmoke.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"PromiseInterface line %d %s\n",__LINE__,#x); std::exit(1); } } while(false)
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
    CHECK(ui.holdsClock() && ui.page()==desk::StoryDesk::Page::Promise && f.buttons.size()>=1);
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
    CHECK(visit::writePromise(journal,g,desk));
    CHECK(visit::readPromise(journal,g,desk));
    for(int i=1;i<=3;++i){
        Story s; StoryDesk ui;
        CHECK(visit::approach(s,ui,i) && visit::arrive(s,ui));
        hit(s,ui,"P");layout(s,ui);
        auto leave=s;auto loose=ui;
        hit(leave,loose,"X");layout(leave,loose);
        CHECK(leave.promise.outcome==ridgepromise::Outcome::Declined);
        hit(leave,loose,"Esc");hit(leave,loose,"T");CHECK(leave.ridgeBook.trades==1 && leave.support==s.support);
        hit(s,ui,"Enter");layout(s,ui);
        if(i!=1){
            CHECK(s.promise.attempts==1 && !s.ridgeBook.trades);
            auto only=s;auto ask=ui;
            hit(only,ask,"G");layout(only,ask);
            CHECK(only.promise.general==s.roadLeader() && only.promise.generalReply && !only.save().empty());
            if(!only.promise.companion)hit(only,ask,"2");
            hit(only,ask,"Enter");CHECK(only.promise.attempts==2 && !only.save().empty());
            hit(s,ui,"E");hit(s,ui,"Q");
            hit(s,ui,i==2?"1":"2");layout(s,ui);
            CHECK(s.promise.companion==1 && s.promise.paidLoyalty+s.promise.paidFunds==(i==2?8:6));
            hit(s,ui,"Enter");layout(s,ui);
        }
        CHECK(s.promise.outcome==ridgepromise::Outcome::Delivered && s.ridgeBook.trades==1);
        const auto receipt=s.save();CHECK(!receipt.empty());
        CHECK(ui.key(s,"1") && ui.key(s,"Enter") && ui.key(s,"G") && s.save()==receipt);
        hit(s,ui,"Esc");CHECK(ui.page()==StoryDesk::Page::Ridge);
        hit(s,ui,"P");layout(s,ui);CHECK(s.save()==receipt);
    }
    std::printf("PromiseInterface passed %d checks\n",checks);
}
