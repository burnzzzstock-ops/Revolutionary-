#pragma once
#include "MorrowCrossing.h"
#include <array>
#include <algorithm>
#include <optional>
#include <cmath>
#include <cstdint>
#include <cstddef>
namespace rev::terrain {
// One immutable tile after load. Pass ground.i16 as raw bytes, e.g. from a UE TArray<uint8>.
class MorrowGround {
    static constexpr int n=257;
    std::array<std::int16_t,n*n> samples{};
    bool ready=false;
public:
    bool load(const void* bytes,std::size_t length) {
        if (!bytes || length!=2*n*n) return false;
        auto p=static_cast<const unsigned char*>(bytes);
        auto value=[&](int i){ int a=p[2*i]+256*p[2*i+1];return a>=32768?a-65536:a; };
        for(int i=0;i<n*n;++i) if(value(i)<-205||value(i)>1459)return false;
        if(value(128*n+166)!=-205||value(128*n+128)!=0)return false;
        for(int i=0;i<n*n;++i) samples[i]=static_cast<std::int16_t>(value(i));
        ready=true;
        return true;
    }
    std::optional<double> bed(double x,double y) const {
        if(!ready || !(x>=-128&&x<=128&&y>=-128&&y<=128)) return {};
        int i=std::min(int(x+128),255),j=std::min(int(y+128),255),a=j*n+i;
        double u=x+128-i,v=y+128-j;
        // Match the actual NW-SE triangles, including the four closed edges.
        return .01*(samples[a]*(1-std::max(u,v))+samples[a+n+1]*std::min(u,v)
            +(u>v?samples[a+1]*(u-v):samples[a+n]*(v-u)));
    }
    // Point query for rev::nav::UnrealWorld. Agent radius and obstacles belong to the nav owner.
    std::optional<double> floorAt(double x,double y,bool bridge=true) const {
        auto z=bed(x,y);
        if(!z) return {};
        using C=MorrowCrossing;
        if(std::abs(y)<=C::Reach && !C::clear(x,y,0.,bridge)) return {};
        if(bridge && x>=C::West && x<=C::East && std::abs(y)<=C::HalfWidth) return 0.;
        if(*z<=-1.) return {};
        return z;
    }
};
}
