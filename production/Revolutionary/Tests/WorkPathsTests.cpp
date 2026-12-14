#include "Characters/WorkPaths.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace rev;
    using namespace rev::cast;
    int paths=0;
    auto check=[&](Building lot) {
        const int count=economy::plan(lot.kind).jobs;
        Point prev[4]{};
        int moved[4]{},rested[4]{};
        for(int t=0;t<=520;++t) {
            for(int seat=0;seat<count;++seat) {
                const int key=20001+seat+paths;
                const auto now=workPath(lot,seat,key,t,true);
                const auto replay=workPath(lot,seat,key,t,true);
                assert(now.at.x==replay.at.x && now.at.y==replay.at.y && now.yaw==replay.yaw);
                const auto idle=workPath(lot,seat,key,t,false);
                const auto first=workPath(lot,seat,key,0,false);
                assert(idle.at.x==first.at.x && idle.at.y==first.at.y);
                const double x=now.at.x-lot.pos.x, y=(now.at.y-lot.pos.y)*(lot.pos.y<0?1:-1);
                assert(std::abs(now.at.y)>3.5 && std::abs(now.at.x+42.)>.55);
                if(lot.kind==Kind::Farm && lot.pos.x < -21.) {
                    const double row=(x+12.4+5.16)/.86;
                    assert(std::abs(row-std::round(row))>.499 && row>0 && row<12 && std::abs(y)<5.35);
                } else if(lot.kind==Kind::Lumber) {
                    assert(y>1.85 || std::abs(x)>3.68);
                    assert(std::hypot(std::abs(x)-2.35,y-2.77)>.82);
                } else if(lot.kind==Kind::Workshop) {
                    assert(y>3.9 || std::abs(x)>5.25);
                } else assert(y>4.55 && y<5.9);
                if(t) {
                    const double d=std::hypot(now.at.x-prev[seat].x,now.at.y-prev[seat].y);
                    assert(d<.048001);
                    if(d>.001) ++moved[seat]; else ++rested[seat];
                }
                for(int j=0;j<seat;++j)
                    assert(std::hypot(now.at.x-prev[j].x,now.at.y-prev[j].y)>.95);
                prev[seat]=now.at;
            }
        }
        for(int j=0;j<count;++j) assert(moved[j] && rested[j]);
        paths+=count;
    };
    check({Kind::Farm,{-23,-12}}); check({Kind::Farm,{-23,13}});
    check({Kind::Lumber,{17,15}}); check({Kind::Workshop,{15,-12}});
    for(int i=0;i<10;++i)
        for(Kind kind:{Kind::Farm,Kind::Workshop,Kind::Lumber})
            check({kind,{-34.+14*(i%5),i<5?26.:-26.}});
    std::printf("PASS %d work paths x 521 frames, stride, pauses, clearance, staffing and replay\n",paths);
}
