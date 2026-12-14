#include "Private/Tests/StorySmoke.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace rev;
using namespace rev::desk;
int checks = 0;
#define VERIFY(expr) do { if (!(expr)) { std::fprintf(stderr, "WarInterface %d: %s\n", __LINE__, #expr); \
    std::exit(1); } ++checks; } while (false)

bool contains(const Frame& frame, const std::string& text) {
    for (const auto& item : frame.items) if (item.text.find(text) != std::string::npos) return true;
    return false;
}
bool button(const Frame& frame, const std::string& token) {
    for (const auto& b : frame.buttons) if (b.key == token) return true;
    return false;
}
bool intersects(Bounds a, Bounds b) {
    return a.x < b.x+b.w && a.x+a.w > b.x && a.y < b.y+b.h && a.y+a.h > b.y;
}
void layout(const Frame& frame) {
    VERIFY(contains(frame,"War Council"));
    for (const auto& item : frame.items) {
        const auto box = item.box;
        VERIFY(box.w > 0 && box.h > 0 && box.x >= 0 && box.y >= 0 &&
               box.x+box.w <= 1600 && box.y+box.h <= 900);
        if (!item.text.empty()) {
            VERIFY(item.size >= 16);
            for (const auto& other : frame.items)
                if (!other.text.empty() && &other != &item && intersects(box, other.box)) {
                    std::fprintf(stderr,"Overlapping text: %s and %s\n",item.text.c_str(),other.text.c_str());
                    std::exit(1);
                }
        }
    }
    for (const auto& b : frame.buttons) {
        const auto box = b.box;
        VERIFY(box.h >= 40 && frame.hit(box.x+box.w/2,box.y+box.h/2) == &b);
        for (const auto& other : frame.buttons)
            if (&other != &b) VERIFY(!intersects(box, other.box) && other.key != b.key);
        for (const Fit fit : {Fit(1280,720), Fit(3840,2160)}) {
            const auto px = fit.place(box);
            VERIFY(px.h >= 32 && frame.hit((px.x+px.w/2-fit.left)/fit.scale,
                                            (px.y+px.h/2-fit.top)/fit.scale) == &b);
        }
    }
}

struct Play {
    Story s;
    StoryDesk ui;
    void press(const std::string& key) {
        VERIFY(ui.key(s,key));
    }
    void click(const std::string& key) {
        const auto frame=ui.paint(s);
        for (const auto& b : frame.buttons) if (b.key == key) {
            VERIFY(ui.click(s,b.box.x+b.box.w/2,b.box.y+b.box.h/2));
            return;
        }
        std::fprintf(stderr,"Missing button %s\n",key.c_str());
        std::exit(1);
    }
    void reopen() {
        const auto saved=s.save();
        disk::StoryCodec codec;
        const auto encoded=codec.encode(s);
        Story copy;
        VERIFY(!saved.empty() && !encoded.empty() && codec.decode(encoded,copy)==disk::Status::Valid);
        VERIFY(copy.save()==saved);
        s=std::move(copy);
        ui.reset();
        VERIFY(button(ui.paint(s),"7"));
        click("7");
        VERIFY(ui.holdsClock() && ui.page()==StoryDesk::Page::War && s.warActive());
    }
};

void finish(Play p, bool aid) {
    const int ticks=p.s.ticks;
    if (aid) {
        p.click("B");
        for(int i=1;i<7;++i) VERIFY(p.s.war.regions[i].policy==war::Policy::Investment);
        VERIFY(p.s.war.regions[0].policy==war::Policy::Sustain);
        p.click("F");
        p.click("Space");
        p.press("Enter");
        VERIFY(p.s.war.month==4);
        p.click("U");
        for(const auto& r:p.s.war.regions) VERIFY(r.policy==war::Policy::Relief);
    }
    for (int i=0;i<32 && p.s.war.outcome==war::Outcome::Ongoing;++i) {
        if (aid && i<5) p.press("F");
        const int before=p.s.war.month;
        p.press("Space");
        VERIFY(p.s.war.month>before && p.s.war.month<=before+3);
        VERIFY(p.ui.holdsClock() && p.s.ticks==ticks && p.s.validWar());
        if (i==2) p.reopen();
    }
    std::printf("%s closed at %d, result %d\n",aid?"Investment and relief":"Sustain",p.s.war.month,int(p.s.war.outcome));
    VERIFY(p.s.war.outcome==(aid?war::Outcome::Independence:war::Outcome::CrownVictory));
    p.reopen();
    const auto final=p.s.save();
    layout(p.ui.paint(p.s));
    VERIFY(contains(p.ui.paint(p.s),aid?"Independence":"Crown victory"));
    for (const auto& key:{"F","I","U","Y","Space","Enter"}) p.press(key);
    VERIFY(!final.empty() && p.s.save()==final);
    p.click("Esc");
    VERIFY(!p.ui.holdsClock());
}
} // namespace

int main() {
    Play p;
    p.press("Enter");
    VERIFY(!button(p.ui.paint(p.s),"7"));
    p.ui.key(p.s,"7");
    VERIFY(!p.s.warActive());
    p=Play{};
    VERIFY(runStorySmoke(p.s,p.ui));
    p.press("N");
    VERIFY(button(p.ui.paint(p.s),"7"));
    p.click("7");
    VERIFY(p.s.warActive() && p.ui.holdsClock() && p.s.validWar());
    const Play seed=p;
    const auto reserve=p.s.save();
    p.click("T");VERIFY(!reserve.empty() && p.s.save()==reserve);
    {
        Play together;
        auto& s = together.s;
        VERIFY(s.build(Kind::Farm) && s.choose(0,0) && s.recruit(false));
        VERIFY(s.choose(1,0) && s.choose(2,0));
        s.step(haul::Leg);
        VERIFY(s.choose(3,0));
        s.step(s.hold);
        VERIFY(s.order(Crossing) && s.defend());
        s.step(45*Hz);
        VERIFY(s.choose(4,0) && s.choose(5,1) && s.forces.empty());
        together.ui.reset();
        together.press("Tab");
        VERIFY(s.officer && !button(together.ui.paint(s),"7"));
        together.ui.key(s,"7");
        VERIFY(s.officer && !s.warActive());
        together.press("Tab");
        together.reopen(); // pre-Council ALDER1 with no commission
        layout(together.ui.paint(s));
        VERIFY(!button(together.ui.paint(s),"Y"));
        const auto idle=s.save();
        together.press("Y");
        VERIFY(!idle.empty() && idle==s.save());
        together.press("Esc");
        const int before=s.count();
        together.click("R");
        VERIFY(s.count()==before+1 && s.validWar() && !s.save().empty());
        const int support=s.support;
        together.click("P");
        together.click("1");
        VERIFY(s.support!=support && s.validWar() && s.warLastSupport==s.support);
        together.press("Esc");
        VERIFY(!together.ui.holdsClock());
        together.press("X");
        VERIFY(s.blocked);
        together.press("7");
        together.press("F");
        together.press("Enter");
        VERIFY(s.war.shipments.size()==1 && contains(together.ui.paint(s),"Road blocked"));
        together.press("Esc");
        together.press("X");
        together.press("7");
        together.press("Enter");
        VERIFY(!s.blocked && s.war.shipments.empty());
    }
    layout(p.ui.paint(p.s));
    VERIFY(p.ui.click(p.s,1,1));
    VERIFY(!p.s.paused);
    p.press("Q"); VERIFY(p.ui.selectedRegion()==6);
    p.press("E"); VERIFY(p.ui.selectedRegion()==0);
    for(int n=0;n<7;++n) {p.click(std::to_string(n+1));VERIFY(p.ui.selectedRegion()==n);}
    p.click("2");
    p.click("I");VERIFY(p.s.war.regions[1].policy==war::Policy::Investment);
    p.press("H");VERIFY(p.s.war.regions[1].policy==war::Policy::Sustain);
    p.press("R");VERIFY(p.s.war.regions[1].policy==war::Policy::Relief);
    const auto start=p.s.town;
    p.click("F");p.click("T");
    VERIFY(p.s.war.shipments.size()==2 && p.s.town.food==start.food-40 &&
           p.s.town.timber==start.timber-18 && p.s.town.funds==start.funds-44);
    const auto serial=p.s.war.companies.front().requestSerial;
    p.click("Y");VERIFY(p.s.war.companies.front().requestSerial==serial+1);
    VERIFY(contains(p.ui.paint(p.s),p.s.message));
    p.reopen(); VERIFY(p.s.war.shipments.size()==2);
    p.click("Enter");VERIFY(p.s.war.shipments.empty() && p.s.war.report.delivered==2);
    p.s.town.food=1;const auto noFood=p.s.save();
    p.click("F");VERIFY(p.s.save()==noFood && contains(p.ui.paint(p.s),"39 more food"));
    p.click("Esc");
    p.press("R");
    VERIFY(p.s.validWar() && !p.ui.holdsClock());
    p.press("B");
    VERIFY(p.s.defense==Defense::Approaching && !button(p.ui.paint(p.s),"7"));
    p.ui.key(p.s,"7");VERIFY(!p.ui.holdsClock());
    finish(seed,true);
    finish(seed,false);
    std::printf("PASS WarInterface %d checks\n",checks);
}
