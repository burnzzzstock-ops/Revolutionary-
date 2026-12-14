#include "Characters/WoodlandPlan.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>

int main() {
    using namespace rev::woods;
    const auto start=std::chrono::steady_clock::now();
    const auto plants=plant();
    const auto elapsed=std::chrono::steady_clock::now()-start;
    const auto again=plant();
    assert(again.size()==plants.size());
    std::array<int,7> counts{};
    std::array<int,4> banks{},quadrants{};
    std::vector<Specimen> trees;
    double minX=0,maxX=0,minY=0,maxY=0,top=0;
    int edges=0,verge=0;
    for(std::size_t i=0;i<plants.size();++i) {
        auto p=plants[i],q=again[i];
        assert(p.kind==q.kind && p.x==q.x && p.y==q.y && p.z==q.z && p.yaw==q.yaw);
        assert(p.sx==q.sx && p.sy==q.sy && p.sz==q.sz);
        assert(p.sx>.12 && p.sy>.12 && p.sz>.09 && p.yaw>=0 && p.yaw<360);
        ++counts[int(p.kind)];
        minX=std::min(p.x,minX); maxX=std::max(p.x,maxX);
        minY=std::min(p.y,minY); maxY=std::max(p.y,maxY);
        const double ay=std::abs(p.y),river=std::abs(p.x-38);
        assert(p.x>=-118 && p.x<=134 && ay<=87 && ay>=3.45);
        assert(river>7 || ay>=6.3);
        if(river<3.5) assert((p.kind==Species::Reed || p.kind==Species::Stone) && p.z<=-.225);
        if(p.kind==Species::Reed) {
            assert(std::abs(river-3.5)<1.28 && ay>6.4);
            ++banks[(p.x>38?1:0)+(p.y>0?2:0)];
        }
        // Independent footprint and access checks, including unbuilt lots.
        auto clear=[&](double x,double y) {
            if(p.y*y<=0) return;
            assert(std::abs(p.x-x)>6.45 || std::abs(p.y-y)>6.1);
            assert(std::abs(p.x-x)>1.65 || ay>std::abs(y));
            if(x< -21) assert(std::abs(p.x-x+12.4)>6.48 || std::abs(p.y-y)>6.35);
        };
        clear(-23,-12); clear(-23,13); clear(17,15); clear(15,-12); clear(-9,12); clear(4,13);
        for(int x=-34;x<=22;x+=14) { clear(x,26); clear(x,-26); }
        assert(std::abs(p.x)>5.5 || p.y< -10.5 || p.y>0);
        assert(std::abs(p.x-56.)>5.5 || p.y<0 || p.y>11.3);
        if(p.kind<=Species::Pine) {
            assert(ay>8.6 && river>6.5 && p.z==-.01);
            if(p.x> -54 && p.x<90) assert(p.y>21.9 || p.y< -13.9);
            for(auto t:trees) assert(std::hypot(t.x-p.x,t.y-p.y)>3.32);
            trees.push_back(p);
            ++quadrants[(p.x>0?1:0)+(p.y>0?2:0)];
            if(p.x> -65 && p.x<90 && ay<39.) ++edges;
            top=std::max(top,p.sz*(p.kind==Species::Pine?12.:10.));
        }
        if(p.kind==Species::Grass && ay<7. && p.x> -60 && p.x<90) ++verge;
    }
    std::printf("Oak %d Maple %d Pine %d Shrub %d Grass %d Reed %d Stone %d\n",
        counts[0],counts[1],counts[2],counts[3],counts[4],counts[5],counts[6]);
    std::printf("Trees %zu near village %d grass verge %d ground %zu. Origins X %.2f..%.2f Y %.2f..%.2f nominal max height %.2f m; generation %.2f ms\n",
        trees.size(),edges,verge,plants.size()-trees.size(),minX,maxX,minY,maxY,top,
        std::chrono::duration<double,std::milli>(elapsed).count());
    std::fflush(stdout);
    assert(trees.size()>=450 && trees.size()<=650 && edges>=8);
    for(int n:counts) assert(n>65);
    for(int n:banks) assert(n>75);
    for(int n:quadrants) assert(n>75);
    assert(plants.size()-trees.size()<50000 && counts[4]>18000 && verge>250);
    std::puts("PASS deterministic replay, counts, spacing, river, bridge, sightlines, road and plots");
}
