#include "Characters/AlliedPatrol.h"
#include "Characters/CartPath.h"
#include "Characters/RoadCast.h"
#include "Domain/Story.h"
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace rev;
using namespace rev::cast;
using View=std::vector<Figure>;
#define CHECK(expr) do { if(!(expr)) {std::fprintf(stderr,"Patrol failure %d: %s\n",__LINE__,#expr); std::exit(1);} } while(false)
static double gap(Point p,Point q) {return std::hypot(p.x-q.x,p.y-q.y);}
static View visible(const Village& v) {
    View view;
    project(v,view);
    const auto players=view.size();
    appendPatrols(v,view);
    std::set<int> keys;
    for(auto& row:view)CHECK(keys.insert(row.key).second);
    CHECK(view.size()<=players+24);
    view.erase(view.begin(),view.begin()+players);
    for(const auto& row:view){
        const auto* m=v.find(row.key);
        CHECK(m && m->health>0 && m->force>0 && m->id!=v.officer);
        CHECK(std::abs(row.at.y)>2.4);
        if(row.at.x>=33.)CHECK(std::abs(row.at.y)<4.05);
        for(const auto& other:view)if(other.key!=row.key)CHECK(gap(row.at,other.at)>.88);
    }
    return view;
}
static void same(const View& a,const View& b) {
    CHECK(a.size()==b.size());
    for(size_t i=0;i<a.size();++i)
        CHECK(a[i].key==b[i].key && a[i].look==b[i].look && gap(a[i].at,b[i].at)==0 && a[i].initialYaw==b[i].initialYaw);
}
static void reload(Story& s){
    const auto before=s.save();
    const auto old=visible(s);
    CHECK(!before.empty() && s.save()==before);
    Story copy;
    CHECK(copy.load(before) && copy.save()==before);
    same(old,visible(copy));s=copy;
}
static Story start(int choice) {
    Story s;
    CHECK(visible(s).empty());
    CHECK(s.build(Kind::Farm) && s.choose(0,0) && s.recruit(false) && s.choose(1,0) && s.choose(2,choice));
    s.step(haul::Leg);
    CHECK(s.choose(3,1) && s.order(Crossing) && s.defend());
    s.step(45*Hz);
    CHECK(s.defense==Defense::Won && s.choose(4,0));
    s.people[Story::Sawyer-1].loyalty=72;
    CHECK(s.choose(5,0,Story::Sawyer) && s.letter());
    CHECK(s.reply==(choice?3:2));
    return s;
}
static void forkVisuals(bool west) {
    Story s;
    s.enableRecovery();
    s.people[Story::Sawyer-1].loyalty=90;
    CHECK(s.commission(Story::Sawyer) && s.switchWatch());
    scouting::State roll;
    CHECK(scouting::prepare(roll,s) && s.leaveBrook(roll,west));
    CHECK(s.detachment.fight.active());
    int friendlyFire=0,hostileFire=0;
    for(int i=0;i<=sawyer::Last+sawyer::Exit;++i) {
        const auto line=road::sample(s);
        CHECK(line.away==Story::Sawyer);
        View frame;
        project(s,frame);
        appendPatrols(s,frame,line.away);
        line.append(frame);
        std::set<int> ids;
        for(const auto& person:frame) {
            CHECK(ids.insert(person.key).second);
            if(const auto* member=s.find(person.key);member && member->force==Story::Sawyer) {
                CHECK(person.independent && person.wardrobe()==(person.key==Story::Sawyer?5:4));
                CHECK(gap(person.at,sawyer::position(s.detachment,person.key))==0.);
            }
        }
        int fired=0;
        for(int j=0;j<line.count;++j) {
            const auto& soldier=line.ranks[j];
            CHECK(line.find(soldier.key)==&soldier);
            CHECK(std::isfinite(soldier.yaw()));
            if(!soldier.flash)continue;
            const auto hands=soldier.hands();
            CHECK(soldier.raised==1. && std::abs(craft::length(hands.left-hands.right)-.26)<.00001);
            if(soldier.british())++hostileFire;
            else {++friendlyFire;++fired;}
        }
        if(i==sawyer::First) {
            CHECK(fired==company::PartySize);
            Story support=s;
            CHECK(support.supportVolley());
            const auto exchange=road::sample(support);
            int replies=0;
            for(int j=0;j<exchange.count;++j)if(exchange.ranks[j].scout) {
                CHECK(exchange.ranks[j].flash==7);
                ++replies;
            }
            CHECK(replies==support.detachment.fight.volleyShots);
            // Following the wagon must leave both sides of his fight visible.
            support.op.phase=ambush::Phase::Captured;
            const auto behind=road::sample(support);
            CHECK(!behind.engaged && behind.find(Story::Sawyer));
            CHECK(behind.count==company::PartySize+skirmish::left(support.detachment.fight));
            s.paused=true;
            s.step(3*Hz);
            CHECK(road::sample(s).find(Story::Sawyer)->flash==line.find(Story::Sawyer)->flash);
            s.paused=false;
        }
        s.step();
    }
    CHECK(friendlyFire && hostileFire && !road::sample(s).count);
    // The watch and the pursuit use different render keys, so a dropped
    // escort cannot lend its walking pose or its muzzle flash to a hunter.
    s.pursuit.fight.outcome=skirmish::Outcome::Fighting;
    s.pursuit.lastSeen={1.,-21.};
    auto& red=s.pursuit.fight.enemies[0];
    red.status=skirmish::Status::Advancing;
    red.pos={1.,-30.};
    auto line=road::sample(s);
    CHECK(line.engaged && line.count>=1 && line.ranks[0].key==road::PursuerBase+1);
    CHECK(std::abs(line.ranks[0].yaw()-90.)<.001);
    red.aim={7.,-30.};
    red.flash=6;
    line=road::sample(s);
    CHECK(line.ranks[0].yaw()==0. && line.ranks[0].flash==6);
    s.party.active=false;
    CHECK(!road::sample(s).count);
}
int main() {
    forkVisuals(false);
    forkVisuals(true);
    double peak=0,closest=100;
    for(int choice:{0,1}) {
        auto s=start(choice);
        auto previous=visible(s);
        CHECK(previous.size()==7 && previous[0].key==Story::Sawyer && previous[0].look==Look::Officer);
        const auto initial=previous.front().at;
        Motion motion;
        motion.update(previous.front(),s.ticks);
        bool walking=false,reached=false;
        for(int i=1;i<=59*Hz;++i) {
            s.step();
            auto next=visible(s);
            CHECK(next.size()==previous.size());
            for(size_t j=0;j<next.size();++j) {
                CHECK(next[j].key==previous[j].key);
                peak=std::max(peak,gap(next[j].at,previous[j].at));
            }
            motion.update(next.front(),s.ticks);
            walking|=motion.walk;
            reached|=next.front().at.x>=37.99;
            if(i==Hz+8 || i==19*Hz || i==31*Hz+4){
                s.paused=true;
                s.step(3*Hz);
                same(next,visible(s));
                reload(s);
                s.paused=false;
            }
            previous=next;
        }
        CHECK(walking && reached==!choice && initial.x<10.);
        CHECK(company::setHealth(s,Story::Sawyer,0));
        auto waiting=visible(s);
        CHECK(waiting.size()==6);
        for(auto& row:waiting)CHECK(row.look!=Look::Officer && row.key!=Story::Sawyer);
        s.step(Hz);
        auto active=visible(s);
        CHECK(s.roadLeader()!=Story::Sawyer && active.front().key==s.roadLeader() && active.front().look==Look::Officer);
        reload(s);
        for(auto& m:s.people)if(m.force)CHECK(company::setHealth(s,m.id,0));
        CHECK(visible(s).empty());
    }
    Village v;
    v.town={10000,10000,10000,1000,10000};
    for(int id:{8,13,22}) {
        v.people[id-1].loyalty=93;
        CHECK(v.commission(id));
    }
    auto three=visible(v);
    CHECK(three.size()==14 && three[0].key==8 && three[7].key==13);
    CHECK(three[0].at.y>0 && three[7].at.y<0);
    auto again=three;
    appendPatrols(v,again);
    same(again,three);
    auto loss=v;
    for(auto& m:loss.people)if(m.force==8)CHECK(company::setHealth(loss,m.id,0));
    const auto replacement=visible(loss);
    CHECK(replacement.size()==14 && replacement.front().key==13 && replacement[7].key==22);
    CHECK(gap(replacement.front().at,three[7].at)==0.);
    v.step(6*60*Hz);
    auto many=visible(v);
    CHECK(many.size()==24 && many[0].key==8 && many[12].key==13);
    for(int j=0;j<2;++j) {
        int last=0;
        for(auto& m:v.people)if(m.force==v.forces[j].leader)last=m.id;
        CHECK(last>24);
        v.people[last-1].loyalty=100;
        CHECK(company::setHealth(v,v.forces[j].leader,0));
        v.step(Hz);
        CHECK(visible(v)[j*12].key==last);
    }
    // Cross product of all patrol locations and every possible cart phase,
    // including a stopped cart. Use a padded wagon-to-horse envelope.
    for(int i=0;i<draft::Lap;++i){
        const auto& pose=draft::cartPose(i);
        for(int col=0;col<2;++col)for(int seat=0;seat<12;++seat)for(int m=0;m<=380;++m){
            const auto at=patrol::place(m*.1,col,seat);
            const double x=at.x-pose.at.x,y=at.y-pose.at.y;
            const double ahead=pose.c*x+pose.s*y,side=pose.c*y-pose.s*x;
            const double d=std::max({-1.55-ahead,ahead-4.5,std::abs(side)-1.05});
            closest=std::min(closest,d);
        }
    }
    std::printf("Peak per tick %.3fm, closest wagon envelope %.3fm\n",peak,closest);
    std::fflush(stdout);
    CHECK(peak<.20 && closest>.38);
    std::puts("PASS patrol, both fork battles, supporting volleys, pursuing redcoats, loaded poses, pause, election, cap, clearance");
}
