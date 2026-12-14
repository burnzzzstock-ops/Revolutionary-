#include "Domain/VillageCodec.h"
#include "Domain/CompanyMarch.h"
#include "Domain/Homestead.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"MillRoad %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)

static void replay(const Village& v,bool distant) {
    disk::VillageCodec codec;
    const auto raw=codec.encode(v);
    CHECK(raw.find(distant?"RV-VILLAGE 11 ":"RV-VILLAGE 10 ")==0);
    Village copy;
    CHECK(codec.decode(raw,copy)==disk::Status::Valid && copy.save()==v.save());
    auto forged=raw;forged.replace(11,2,distant?"10":"11");
    CHECK(codec.decode(forged,copy)==disk::Status::Invalid && copy.save()==v.save());
    auto next=v;next.step(13);copy.step(13);
    CHECK(copy.save()==next.save());
}

static void travel(Village& v,Point goal) {
    const auto begin=v.ticks;
    std::vector<Point> before;
    for(int t=0;t<2100;++t){
        before.clear();
        for(const auto& m:v.people)before.push_back(m.pos);
        const auto previous=v.band;
        v.step();
        CHECK(march::distance(previous,v.band)<=3.5/Hz+1e-8);
        for(size_t i=0;i<before.size();++i) {
            const auto to=v.people[i].pos;
            CHECK(march::distance(before[i],to)<=march::Stride+1e-8);
            CHECK(terrain::roadClear(before[i],to));
            if(t%5==0)for(size_t j=0;j<i;++j)
                CHECK(march::swept(before[i],to,before[j],v.people[j].pos)>=march::Gap-1e-8);
        }
        if(t==700 && v.band.x>86)replay(v,true);
        if(v.delay || march::distance(v.band,goal)>.001)continue;
        const auto targets=march::targets(v);bool arrived=true;
        for(size_t i=0;i<targets.size();++i)
            if(march::distance(targets[i],v.people[i].pos)>.03)arrived=false;
        if(arrived){
            std::printf("%d company to %.1f %.1f in %d ticks\n",v.count(),goal.x,goal.y,v.ticks-begin);
            return;
        }
    }
    CHECK(false);
}

static void route(Point from,Point to) {
    for(int k=0;k<20 && march::distance(from,to)>1e-8;++k) {
        const auto turn=terrain::roadWaypoint(from,to);
        CHECK(march::distance(from,turn)>1e-8);
        CHECK(terrain::roadClear(from,turn));
        from=turn;
    }
    CHECK(march::distance(from,to)<=1e-8);
}

int main(){
    using Span=terrain::MorrowCrossing;
    CHECK(mill::height(38,0)>.069 && mill::height(38,5)==0);
    CHECK(mill::height(232,0)>3.21 && mill::height(196,8)==3.2);
    CHECK(!Span::segment(85,16,213,0));
    CHECK(!Span::segment(236,0,236,-16));
    CHECK(!Span::permits(244.01,0) && !Span::permits(100,3.26));
    CHECK(Span::permits(244,18) && Span::permits(mill::Door.x,mill::Door.y));
    for(int x=-48;x<=244;x+=4)for(int y=-40;y<=40;y+=2) {
        const Point p{double(x),double(y)};
        if(!Span::permits(x,y))continue;
        bool open=true;
        for(const auto& b:mill::Roadside)if(mill::inside(b,x,y,.23))open=false;
        if(open){route(p,mill::Square);route(mill::Square,p);}
    }
    for(int count:{25,100}){
        Village v;v.town={5000,5000,5000,5000,5000};
        while(v.count()<count)CHECK(v.recruit(false));
        CHECK(v.band.x==12 && v.ticks==0);
        replay(v,false);
        CHECK(!v.order({230,-7}) && !v.order({118,10}));
        CHECK(v.order(mill::Square));replay(v,true);
        travel(v,mill::Square);
        CHECK(!v.recruit(true));
        replay(v,true);
        CHECK(v.order({12,0}) && v.delay==260);
        replay(v,true);
        travel(v,{12,0});replay(v,false);
        for(auto goal:{Point{243,17},Point{198,-16},Point{202,9},mill::Square}){
            CHECK(v.order(goal));travel(v,goal);replay(v,true);
        }
        if(count==25){
            CHECK(v.control(1));
            for(int n=0;n<10;++n)CHECK(v.walk({0,-.14}));
            CHECK(march::distance(v.find(1)->pos,mill::Door)<1.5);
            CHECK(!v.walk({0,-1.1}));replay(v,true);
            CHECK(v.control(0));
        }
        CHECK(v.order({-10,30}));travel(v,{-10,30});replay(v,false);
        if(count==100){
            for(auto goal:{Point{20,-6},mill::Square,Point{12,0}}){
                CHECK(v.order(goal));travel(v,goal);replay(v,goal.x>mill::Join);
            }
        }
    }
    // Local transactions cannot move seven volunteers to a different map
    // position, open a raid from the mill, or charge an absent recruit.
    Village homeward;
    CHECK(homeward.startHouse({-11,-12}));homeward.step(home::Duration);
    CHECK(homeward.enlistProblem(73).empty() && !homeward.away());
    CHECK(homeward.order(mill::Square) && homeward.away());
    CHECK(!homeward.defend() && !homeward.recruit(false) && !homeward.commission(8));
    CHECK(company::preview(homeward,8).reason==company::Refusal::Away);
    homeward.step(1400);CHECK(homeward.band.x==mill::Square.x);
    CHECK(homeward.control(1));CHECK(homeward.order({12,0}));homeward.step(1800);
    CHECK(homeward.band.x==12 && homeward.find(1)->pos.x>mill::Join && homeward.away());
    const auto frozen=homeward.save();
    CHECK(!homeward.enlistProblem(73).empty() && !homeward.enlistResident(73));
    CHECK(!homeward.defend() && !homeward.commission(8) && !homeward.recruit(true));
    CHECK(homeward.save()==frozen);replay(homeward,true);
    CHECK(homeward.control(0));homeward.step(1500);
    CHECK(!homeward.away() && homeward.enlistResident(73));
    CHECK(homeward.commission(8) && homeward.defend());
    CHECK(!homeward.order(mill::Square) && !homeward.order({86,0}));
    CHECK(homeward.order(Crossing));replay(homeward,false);
    Village boundary;
    CHECK(boundary.order({85,0}));boundary.step(520);
    CHECK(boundary.control(1) && boundary.defend());
    CHECK(!boundary.walk({1.,0}) && !boundary.away());
    Village old;old.orderedMarch=false;
    CHECK(old.order(mill::Square) && old.orderedMarch);
    replay(old,true);
    std::printf("PASS MillRoad %d checks\n",checks);
}
