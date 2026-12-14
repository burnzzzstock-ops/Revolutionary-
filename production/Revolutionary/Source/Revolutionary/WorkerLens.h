#pragma once
#include <algorithm>
#include <cmath>

namespace rev::lens {
struct Point { double x=0,y=0,z=0; };
struct Box { Point low,high; };
// Return the nearest safe fraction of the ORIGINAL full 3D boom. Core boxes
// contain actual opaque art, not a padded safety volume. Units are metres.
// The caller applies the returned fraction to x, y AND z, preserving pitch.
// Use only for the low worker camera (Height < 4), not the crane/team views.
inline double clear(Point aim,Point boom,const Box& roof,double margin=.20) {
    const double origin[]={aim.x,aim.y,aim.z};
    const double direction[]={boom.x,boom.y,boom.z};
    const double low[]={roof.low.x,roof.low.y,roof.low.z};
    const double high[]={roof.high.x,roof.high.y,roof.high.z};
    double firstHit=0.,lastHit=1.;
    for(int axis=0;axis<3;++axis) {
        if(!std::isfinite(origin[axis]) || !std::isfinite(direction[axis]) ||
           !std::isfinite(low[axis]) || !std::isfinite(high[axis]) || low[axis]>=high[axis])return 0.;
        if(std::abs(direction[axis])<1e-12) {
            // A ray lying exactly on a box face is not inside opaque geometry.
            if(origin[axis]<=low[axis] || origin[axis]>=high[axis])return 1.;
            continue;
        }
        double first=(low[axis]-origin[axis])/direction[axis];
        double last=(high[axis]-origin[axis])/direction[axis];
        if(first>last)std::swap(first,last);
        firstHit=std::max(firstHit,first);lastHit=std::min(lastHit,last);
        if(firstHit>=lastHit)return 1.;
    }
    if(lastHit<=0. || firstHit>=1.)return 1.;
    if(firstHit<=0.)return 0.; // Aim is inside actual geometry. Correct the core box.
    const double length=std::sqrt(boom.x*boom.x+boom.y*boom.y+boom.z*boom.z);
    if(length<=1e-12)return 1.;
    // Smooth spatial backoff, bounded by margin. It tends to zero at the face
    // and never jumps when the aim passes into the safety margin. Outward rays
    // are already clear, including origins arbitrarily close to the core.
    const double distance=firstHit*length;
    const double padding=std::isfinite(margin)?std::max(0.,margin):.20;
    return std::clamp((distance*distance/(distance+padding))/length,0.,1.);
}
template<class Boxes>
inline double shortest(Point aim,Point boom,const Boxes& roofs,double margin=.20) {
    double fraction=1.;
    for(const auto& roof:roofs)fraction=std::min(fraction,clear(aim,boom,roof,margin));
    return fraction;
}
} // namespace rev::lens
