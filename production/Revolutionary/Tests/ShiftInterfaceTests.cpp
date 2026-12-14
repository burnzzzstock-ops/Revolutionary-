#include "Private/Tests/BrookSmoke.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks=0;
#define VERIFY(x) do { ++checks; if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::exit(1);} }while(false)
int main() {
    for(bool mouse:{false,true})for(bool hurt:{false,true}) {
        Story s;
        StoryDesk ui;
        for(int view=0;view<(hurt?5:4);++view) {
            if(!shiftScene(s,ui,hurt,view,mouse)) {
                std::fprintf(stderr,"scene %d hurt %d mouse %d chapter %d panel %d recovery %d duty %d ticks %d\n",
                  view,hurt,mouse,s.page,int(ui.page()),s.recovery.event,int(s.shift.duty),s.ticks);
                return 1;
            }
            const auto frame=ui.paint(s);
            auto shows=[&](const std::string& text){
                for(const auto& item:frame.items)if(item.text.find(text)!=std::string::npos)return true;
                return false;
            };
            if(hurt && view==1){
                VERIFY(shows("Daniel lost 6 loyalty") && shows("at no fee"));
                VERIFY(s.canCover() && !s.canTend());
            }
            if(hurt && view==3){
                VERIFY(shows("village has "+std::to_string(s.town.food)+" food"));
                bool left=false;
                for(const auto& b:frame.buttons)if(b.key=="H")left=b.box.x==614;
                VERIFY(left && !s.canCover() && s.canTend());
            }
            for(const auto& a:frame.items) {
                const auto p=a.box;
                VERIFY(p.x>=0 && p.y>=0 && p.x+p.w<=1600 && p.y+p.h<=900);
                for(const auto& b:frame.items)if(&a!=&b && !a.text.empty() && !b.text.empty()) {
                    const auto q=b.box;
                    if(p.x<q.x+q.w && p.y<q.y+q.h && p.x+p.w>q.x && p.y+p.h>q.y)
                        std::fprintf(stderr,"Overlap %s / %s, view %d\n",a.text.c_str(),b.text.c_str(),view);
                    VERIFY(p.x>=q.x+q.w || p.y>=q.y+q.h || p.x+p.w<=q.x || p.y+p.h<=q.y);
                }
            }
            for(const auto& b:frame.buttons)VERIFY(frame.hit(b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f)==&b);
        }
    }
    // A delayed response can win but leave Jonas hurt. His rest must survive
    // a new encounter on the final page, even before the second column arrives.
    {
        Story retry;StoryDesk book;
        VERIFY(shiftScene(retry,book,true,0));
        VERIFY(book.key(retry,"K"));
        retry.step(8*Hz);
        VERIFY(book.key(retry,"C"));
        retry.step(27*Hz);
        VERIFY(retry.defense==Defense::Won && retry.shift.duty==Duty::Hurt);
        VERIFY(retry.choose(4,0) && retry.choose(5,1,2) && retry.defend());
        retry.step(Hz);
        Story loaded;
        VERIFY(loaded.load(retry.save()) && loaded.save()==retry.save() && loaded.shift.rest==45*Hz);
    }
    Story s;StoryDesk ui;
    VERIFY(startLiveWatch(s,ui));
    s.step(17*Hz);VERIFY(ui.key(s,"Tab") && s.officer==1);
    s.step(13*Hz);VERIFY(ui.key(s,"Tab") && !s.officer);
    s.step(26*Hz);
    VERIFY(s.defense==Defense::Won && s.heldAt==s.ticks-11*Hz && s.shift.duty==Duty::Finished);
    std::printf("PASS %d shift and watch interface checks\n",checks);
}
