#include "WorkerLens.h"
#include <array>
#include <cstdio>
#include <cstdlib>
using namespace rev::lens;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::exit(1);}}while(false)
static Box box(double x,double y,double hx,double hy,double top=6.) {
    return {{x-hx,y-hy,0.},{x+hx,y+hy,top}};
}
static Point boom(double degrees) {
    const double radians=degrees*3.14159265358979323846/180.;
    return {-std::sin(radians)*1.35*3.18,std::cos(radians)*1.35*3.18,1.35};
}
int main() {
    const std::array<Box,8> roofs{{box(0,-6,4.9,3.8),box(56,7,5,3.8),
        box(-23,-12,5.05,3.95),box(-23,13,5.05,3.95),
        box(17,15,3.68,1.70),box(15,-12,4.70,3.22),
        box(-9,12,4.7,4),box(4,13,4.7,4)}};
    // Actual logged craft positions from OnSiteTests and the End
    // angles selected by ResidentsScene::FrameCraft. Actor yaw is not orbit.
    const Point aim[]={{-31.53,-16.17,.98},{20.81,16.98,.98},{20.37,-13.72,.98}};
    const double orbit[]={46.,-115.,-61.};
    for(int scene=0;scene<3;++scene) {
        const auto view=boom(orbit[scene]);
        const double fraction=shortest(aim[scene],view,roofs);
        std::printf("showcase=%d orbit=%.0f fraction=%.9f horizontal=%.3fm pitch=%.3fdeg\n",scene,orbit[scene],fraction,
            std::hypot(view.x,view.y)*fraction,std::atan2(view.z,std::hypot(view.x,view.y))*180./3.14159265358979323846);
        CHECK(fraction==1.);
        for(int offset=-8;offset<=8;++offset)CHECK(shortest(aim[scene],boom(orbit[scene]+offset),roofs)==1.);
    }
    const Box wall=box(0,0,2,2);
    CHECK(clear({2.01,0,1},{4,0,1},wall)==1.); // Inside safety margin, moving away.
    CHECK(clear({-2.01,0,1},{-4,0,1},wall)==1.);
    CHECK(clear({0,2.01,1},{0,4,1},wall)==1.);
    CHECK(clear({2,0,1},{4,0,0},wall)==1.); // Exactly on face, outward.
    CHECK(clear({-3,2,1},{6,0,1},wall)==1.); // Tangent, parallel face.
    CHECK(clear({-3,0,7},{6,0,0},wall)==1.); // Above roof.
    CHECK(clear({-3,0,1},{0,1,0},wall)==1.); // Parallel outside.
    CHECK(clear({0,0,1},{4,0,1},wall)==0.); // Bad aim inside core is explicit.
    const Point incoming{6,0,1};
    const double fraction=clear({-3,0,1},incoming,wall);
    CHECK(fraction>0 && fraction<1./6.);
    CHECK(-3+incoming.x*fraction<-2.);
    CHECK(std::abs(std::atan2(incoming.z*fraction,std::hypot(incoming.x*fraction,incoming.y*fraction))-
                   std::atan2(incoming.z,std::hypot(incoming.x,incoming.y)))<1e-12);
    // Move smoothly through the safety margin while looking inward.
    double prior=1.;
    for(int i=200;i>0;--i) {
        const double gap=i*.001;
        const double f=clear({-2-gap,0,1},{4,0,1},wall);
        CHECK(f>=0. && f<prior);prior=f;
    }
    auto reversed=roofs;std::reverse(reversed.begin(),reversed.end());
    for(int degree=0;degree<360;++degree) {
        CHECK(shortest(aim[2],boom(degree),roofs)==shortest(aim[2],boom(degree),reversed));
        const double f=shortest(aim[2],boom(degree),roofs);CHECK(f>=0. && f<=1.);
    }
    std::printf("PASS %d lens checks\n",checks);
}
