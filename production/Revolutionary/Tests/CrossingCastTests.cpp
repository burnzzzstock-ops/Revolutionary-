#include "Characters/AlliedPatrol.h"
#include "Characters/CartPath.h"
#include "Domain/MorrowCrossing.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace rev;
using namespace rev::cast;
using Scene = std::vector<Figure>;
#define REQUIRE(expr) do { if(!(expr)) {std::fprintf(stderr,"Crossing cast failure %d: %s\n",__LINE__,#expr); std::exit(1);} } while(false)
static double distanceOf(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y);}
static Scene columnAt(const Village& v) {
    Scene scene, result;
    project(v,scene);
    appendPatrols(v,scene);
    std::set<int> identities;
    for(const auto& actor:scene){
        REQUIRE(identities.insert(actor.key).second);
        if(actor.look==Look::British) {
            REQUIRE(actor.key>=BritishBase && actor.key<BritishBase+18);
            REQUIRE(terrain::MorrowCrossing::permits(actor.at.x,actor.at.y));
            REQUIRE(actor.at.y<0 && actor.wardrobe()==2);
            result.push_back(actor);
        }
    }
    return result;
}
static void restore(const Village& v) {
    const auto before=v.save();
    const auto frame=columnAt(v);
    Village copy;
    REQUIRE(!before.empty() && before==v.save() && copy.load(before));
    copy.paused=true;
    copy.step(2*Hz);
    const auto paused=columnAt(copy);
    REQUIRE(frame.size()==paused.size());
    for(size_t i=0;i<frame.size();++i){
        REQUIRE(frame[i].key==paused[i].key && frame[i].initialYaw==paused[i].initialYaw);
        REQUIRE(distanceOf(frame[i].at,paused[i].at)==0.);
    }
}
int main() {
    Village v;
    REQUIRE(columnAt(v).empty());
    REQUIRE(v.order(Crossing) && v.defend());
    std::array<Motion,18> motion{};
    std::set<int> walked,rested,turned;
    double step=0.,gap=100.,cartGap=100.;
    size_t prior=18;
    for(int tick=0;tick<=73*Hz;++tick) {
        const auto scene=columnAt(v);
        if(tick<=48*Hz) REQUIRE(scene.size()==18);
        REQUIRE(scene.size()<=prior);
        prior=scene.size();
        for(const auto& actor:scene) {
            auto& m=motion[actor.key-BritishBase];
            if(m.tick>=0)step=std::max(step,distanceOf(m.at,actor.at));
            m.update(actor,v.ticks);
            if(tick>30*Hz && tick<38*Hz)(m.walk?walked:rested).insert(actor.key);
            if(tick==48*Hz && m.walk && std::abs(m.yaw)<45.)turned.insert(actor.key);
            for(const auto& other:scene)if(actor.key!=other.key)
                gap=std::min(gap,distanceOf(actor.at,other.at));
            // Try every possible wagon dispatch time at the current position.
            if(actor.at.x<62.)for(const auto& pose:draft::path::table().poses) {
                const double x=actor.at.x-pose.at.x, y=actor.at.y-pose.at.y;
                const double local=pose.c*x+pose.s*y;
                const double side=-pose.s*x+pose.c*y;
                cartGap=std::min(cartGap,std::max({-1.52-local,local-4.48,std::abs(side)-1.02}));
            }
        }
        if(tick==16*Hz || tick==34*Hz || tick==45*Hz || tick==52*Hz || tick==68*Hz)restore(v);
        if(tick==35*Hz){
            Village low=v;
            low.pressure=0;
            REQUIRE(columnAt(low).front().at.x<scene.front().at.x);
        }
        if(tick==45*Hz){
            REQUIRE(v.defense==Defense::Won && v.heldAt==tick);
            Village legacy=v;
            legacy.heldAt=0;
            REQUIRE(columnAt(legacy).empty());
        }
        v.step();
    }
    std::printf("Crossing: max tick %.3f m, spacing %.3f m, wagon %.3f m, walk/rest/turn %zu/%zu/%zu\n",
                step,gap,cartGap,walked.size(),rested.size(),turned.size());
    REQUIRE(step<.30 && gap>.76 && cartGap>.38);
    REQUIRE(walked.size()==18 && rested.size()==18 && turned.size()==18 && !prior);
    REQUIRE(v.defend() && !v.heldAt && columnAt(v).size()==18);
    Village empty;
    REQUIRE(empty.defend());
    empty.step(45*Hz);
    REQUIRE(empty.defense==Defense::Lost && columnAt(empty).empty());

    Village allied;
    REQUIRE(allied.commission(2));
    Scene scene;
    project(allied,scene);
    const auto start=scene.size();
    appendPatrols(allied,scene);
    REQUIRE(scene.size()==start+7 && scene[start].wardrobe()==5);
    for(size_t i=0;i<scene.size();++i) {
        REQUIRE(scene[i].independent==(i>=start));
        if(i<start)REQUIRE(scene[i].wardrobe()<4);
        if(i>start)REQUIRE(scene[i].wardrobe()==4);
    }
}
