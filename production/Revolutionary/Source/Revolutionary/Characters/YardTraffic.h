#pragma once
#include "Domain/Homestead.h"
#include "Domain/Company.h"
#include <algorithm>
#include <cmath>

namespace rev::cast::yardtraffic {
inline double ease(double value) {
    value=std::clamp(value,0.,1.);return value*value*(3.-2.*value);
}
// Pure projection. Call for personal figures only, after excluding v.officer.
// The destination/pending order is deliberately not a switch: the company
// eases out of the courtesy pose as its authoritative centre actually moves.
inline Point position(const Village& v,const Member& person,bool occupied=false) {
    const auto& site=v.site;
    if(occupied || !site.active() || site.kind!=Kind::Lumber ||
       site.pos.x<20 || site.pos.x>28 || site.pos.y> -11 || site.pos.y< -16 ||
       person.force || person.health<=0 || person.id==v.officer)return person.pos;
    const double elapsed=site.elapsed/double(Hz);
    const double arrival=home::delivery(site)/double(Hz);
    const double time=ease(elapsed/5.)*(1.-ease((elapsed-arrival)/5.));
    const double fromStart=std::hypot(v.band.x-12.,v.band.y);
    const double area=1.-ease((fromStart-8.)/12.);
    // Rear ranks beyond the original 30-person footprint are not in this study.
    // Smoothly taper them rather than changing all figures on a recruitment tick.
    // The ordered three-file column is longer than the legacy six-file ranks.
    // Keep its starting 24/25 people together while the cart passes.
    const double rear=ease((person.pos.x-v.band.x+(v.orderedMarch?11.:7.25))/1.45);
    return {person.pos.x,person.pos.y+5.3*time*area*rear};
}
}
