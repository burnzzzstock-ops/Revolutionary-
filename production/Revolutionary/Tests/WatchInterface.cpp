#include "Interface/StoryDesk.h"
#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>

using namespace rev;
using desk::StoryDesk;
namespace {
int checkpoints=0;
void restore(Story& story) {
    const auto bytes=story.save();
    assert(!bytes.empty());
    Story direct,rotating;
    const auto body=disk::StoryCodec{}.encode(story);
    if(!direct.load(bytes) || disk::StoryCodec{}.decode(body,rotating)!=disk::Status::Valid) {
        std::cerr<<"Restore failed at tick "<<story.ticks<<" checkpoint "<<checkpoints<<'\n';
        std::abort();
    }
    assert(bytes==direct.save() && bytes==rotating.save());
    assert(rotating.onWatch==story.onWatch && rotating.officer==story.officer);
    story=std::move(rotating);
    ++checkpoints;
}
void reject(Story& s,const std::string& body,disk::Status status) {
    const auto before=s.save();
    assert(disk::StoryCodec{}.decode(body,s)==status && s.save()==before);
    assert(!s.load(disk::pack(1,body)) && s.save()==before);
}
void walk(Story& g,int index) {
    const auto target=trail::Sites[index].pos;
    for(int n=0;n<120;++n) {
        const auto from=g.find(g.officer)->pos;
        const double dx=target.x-from.x,dy=target.y-from.y;
        if(std::hypot(dx,dy)<.2)return;
        const double scale=.2/std::hypot(dx,dy);
        assert(g.walk({dx*scale,dy*scale}));
        g.step();
    }
    assert(false);
}
void visit(Story& g,bool alternate=false) {
    g.message=trail::interact(g.scouts,g,g.watchPhase(),alternate);
    assert(!g.message.empty());
}
void tryFight(Story g,bool defend) {
    assert(skirmish::start(g.patrol,g));
    assert(g.watchPhase()==trail::Phase::Fight && !g.switchWatch() && g.onWatch);
    restore(g);
    g.paused=true;
    const auto paused=g.save();
    g.step(180);
    assert(!skirmish::fire(g.patrol,g,g.patrol.enemies[0].pos) && paused==g.save());
    g.paused=false;
    const int rounds=g.pack.ammunition;
    if(defend) {
        assert(skirmish::fire(g.patrol,g,g.patrol.enemies[0].pos));
        assert(g.pack.ammunition==rounds-1 && g.patrol.hits==1);
        assert(skirmish::reload(g.patrol,g));
        g.step(5);
        restore(g);
        assert(g.patrol.reload==skirmish::Reload-5);
    }
    Story replay=g;
    g.step(60);
    for(int i=0;i<60;++i)replay.step();
    assert(g.save()==replay.save());
    for(int n=0;n<2000 && g.patrol.active();++n) {
        if(defend) {
            if(!g.patrol.volleyReload)skirmish::volley(g.patrol,g);
            if(g.officer && g.patrol.loaded) {
                const auto* target=skirmish::foremost(g.patrol,g.find(g.officer)->pos,90.);
                if(target)skirmish::fire(g.patrol,g,target->pos);
            }
            if(!g.patrol.loaded && !g.patrol.reload)skirmish::reload(g.patrol,g);
        }
        g.step();
        if(n%51==0)restore(g);
    }
    assert(g.watchPhase()==(defend?trail::Phase::Won:trail::Phase::Lost));
    if(defend)assert(rounds-g.pack.ammunition==g.patrol.shots+g.patrol.volleyShots);
    else assert(g.patrol.breaches==3 && g.patrol.wounded>0);
    restore(g);
    if(g.officer==1) {
        visit(g);
        assert(g.scouts.ending==(defend?1:2));
        restore(g);
    }
    assert(g.switchWatch() && !g.onWatch && !g.officer);
    const auto patrol=skirmish::save(g.patrol);
    restore(g);
    assert(g.switchWatch() && g.onWatch && skirmish::save(g.patrol)==patrol);
    assert(skirmish::start(g.patrol,g) && g.patrol.round==2);
    restore(g);
}
}
int main() {
    StoryDesk ui;
    Story g;
    const auto original=g.save();
    assert(ui.atTitle() && ui.holdsClock());
    bool watchButton=false;
    for(const auto& b:ui.paint(g).buttons)if(b.key=="P")watchButton=true;
    assert(watchButton && ui.key(g,"P"));
    assert(g.onWatch && g.watchStarted && g.officer==1 && !ui.holdsClock());
    assert(g.find(1)->name=="Nathaniel Mercer");
    restore(g);
    assert(g.switchWatch() && !g.officer && !g.onWatch);
    assert(ui.key(g,"P") && ui.holdsClock());
    assert(ui.key(g,"Esc") && !ui.holdsClock());
    const auto count=g.buildings.size();
    assert(ui.key(g,"1") && g.buildings.size()==count+1);
    assert(g.switchWatch() && g.watchOfficer(Role::Sergeant));
    visit(g,true);
    assert(g.scouts.guide==1);
    const int food=g.pack.food;
    assert(g.watchOfficer(Role::Lieutenant));
    visit(g);
    assert(g.pack.food==food-4 && g.scouts.guide==8);
    const int trust=g.find(8)->loyalty;
    restore(g);
    walk(g,1);visit(g);
    walk(g,2);visit(g);
    assert(g.scouts.choice==1 && g.find(8)->loyalty==trust+4);
    walk(g,3);
    const int timber=g.town.timber;
    assert(frontier::build(g.works,g,{frontier::Kind::Rail,{32,0},0}));
    assert(g.town.timber==timber-12 && g.order({30,0}));
    g.step(20);restore(g);
    assert(g.works.remaining==60);
    g.step(8*Hz);
    assert(frontier::cover(g.works,g.band));
    restore(g);
    tryFight(g,false);
    tryFight(g,true);
    auto body=disk::StoryCodec{}.encode(g);
    assert(body.find("ALDER10 WATCH-1")==0);
    reject(g,body.substr(0,body.size()-1),disk::Status::Invalid);
    for(const auto& tag:{"T1 ","WORKS1 ","WATCH1 "}) {
        std::string bad=body;
        const auto point=bad.find(tag);
        assert(point!=std::string::npos);
        bad[point]='?';
        reject(g,bad,disk::Status::Invalid);
    }
    body[14]='2';
    reject(g,body,disk::Status::Unsupported);
    assert(g.load(original) && !g.watchStarted && !g.onWatch && g.save()==original);
    assert(ui.key(g,"J") && ui.page()==StoryDesk::Page::Jobs);
    std::cout<<"Long Watch passed both outcomes and "<<checkpoints<<" paired journal restores.\n";
}
