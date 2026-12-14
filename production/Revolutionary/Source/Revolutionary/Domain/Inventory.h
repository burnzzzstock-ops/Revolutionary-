#pragma once
#include "Haul.h"
#include <algorithm>

// Abstract game inventory only. The pack is the one aggregate ledger for
// carried goods; issuedAmmo is an allocation inside it, never extra stock.
namespace rev::inventory {
constexpr int IssuedLimit = 12, PackId = 4;
constexpr haul::Goods PackLimit{600, 1800}; // Existing game-ledger limits, not a physical weight model.

inline bool personal(const Member& m) { return !m.force && m.health > 0; }
inline bool valid(const Village& v) {
    if(v.pack.food < 0 || v.pack.food > PackLimit.food || v.pack.ammunition < 0 ||
       v.pack.ammunition > PackLimit.ammunition || v.pack.timber || v.pack.funds || v.pack.arms) return false;
    long long allocated = 0;
    for(const auto& m : v.people) {
        if(m.issuedAmmo < 0 || m.issuedAmmo > IssuedLimit || (m.force && m.issuedAmmo)) return false;
        allocated += m.issuedAmmo; // Fallen people's allocations remain reserved.
    }
    return allocated <= v.pack.ammunition;
}

inline int unissued(const Village& v) {
    int available = v.pack.ammunition;
    for(const auto& m : v.people) available -= m.issuedAmmo;
    return available;
}

inline bool nearby(Point a, Point b, double reach=haul::Reach) {
    const double dx=a.x-b.x, dy=a.y-b.y;
    return std::isfinite(dx) && std::isfinite(dy) && dx*dx+dy*dy <= reach*reach;
}

// Only unallocated carried units can be issued, to a living nearby member.
inline int issue(Village& v, int id, int requested) {
    if(v.paused || requested < 0 || !valid(v)) return 0;
    for(auto& m : v.people) if(m.id==id && personal(m) && nearby(m.pos,v.band)) {
        const int moved=std::min({requested,IssuedLimit-m.issuedAmmo,unissued(v)});
        m.issuedAmmo += moved;
        return moved;
    }
    return 0;
}

inline void issueNearby(Village& v) {
    if(v.paused || !valid(v)) return;
    int available=unissued(v);
    if(!available) return;
    for(auto& m:v.people) if(personal(m) && nearby(m.pos,v.band)) {
        const int moved=std::min(available,IssuedLimit-m.issuedAmmo);
        m.issuedAmmo+=moved;
        available-=moved;
        if(!available) break;
    }
}

// The single wagon route remains authoritative. Camp-to-pack transfer requires
// the same owner and a physical pickup within haul::Reach, just like delivery.
inline haul::Goods pickup(Village& v, const haul::Route& route) {
    if(v.paused || !nearby(v.band,Camp) || !valid(v) || !route.consistent() || &route.army!=&v.army ||
       &route.town!=&v.town || &route.cargo!=&v.cargo) return {};
    const int count=v.count();
    const haul::Goods wanted{std::max(0,count*2-v.pack.food),
                             std::max(0,count*IssuedLimit-v.pack.ammunition)};
    return haul::resupply(route.camp(),{PackId,1,v.band,v.pack,PackLimit},wanted);
}

// Atomic abstract encounter expenditure. Dead/detached people's allocations
// and the remote camp are unavailable. The ledger is debited exactly once.
inline bool spend(Village& v, haul::Goods cost) {
    if(v.paused || !haul::valid(cost) || !valid(v) || v.pack.food < cost.food) return false;
    int available=0;
    for(const auto& m:v.people)
        if(personal(m) && nearby(m.pos,v.band,9.)) available+=m.issuedAmmo;
    if(available < cost.ammunition) return false;
    int remaining=cost.ammunition;
    for(auto& m:v.people) if(personal(m) && nearby(m.pos,v.band,9.)) {
        const int used=std::min(remaining,m.issuedAmmo);
        m.issuedAmmo-=used;
        remaining-=used;
    }
    v.pack.food-=cost.food;
    v.pack.ammunition-=cost.ammunition;
    return true;
}
} // namespace rev::inventory
