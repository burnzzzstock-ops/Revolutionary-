#pragma once
#include "Domain/Village.h"
#include <cmath>

namespace rev::cast {
struct WorkPose {
    Point at;
    double yaw;
    int stop=-1, duration=0; // Local ticks on the headland, -1 in transit.
    double outbound=0;
};

// Coordinates relative to the lot. Positive depth faces the road on either bank.
// A seat owns its lane even while idle. The person owns the phase, not the seat.
inline WorkPose workPath(const Building& b,int seat,int key,int tick,bool working,double stride=.96) {
    const double front=b.pos.y<0 ? 1. : -1.;
    const double flank=seat%2 ? 1. : -1.;
    Point a{},z{};
    int rest=32;
    if(b.kind==Kind::Farm && b.pos.x < -21.) {
        // FPlanting::Field: thirteen .86 m beds. Walk midway between planted
        // lines, clear of the boundary wall, gate, sacks and both headlands.
        const double aisle=-12.4-5.16+(2.5+seat*4-(seat==2 && b.pos.x < -30. ? 1. : 0.))*.86;
        a={aisle,-4.81+.32*seat};
        z={aisle,4.66-.19*seat};
        rest=42;
    } else if(b.kind==Kind::Lumber) {
        // The timber pile ends at 1.373 m. Stay inside the chopping blocks
        // on the open face, and well outside the posts on each gable.
        if(seat<2) {
            const double depth=2.01+seat*1.02;
            a={-1.46,depth}; z={1.46,depth};
        } else {
            a={flank*3.81,-1.98}; z={flank*3.81,2.88};
        }
    } else if(b.kind==Kind::Workshop) {
        // Two smiths on the apron, two apprentices around the gable ends.
        // Imported smithy bounds are +/-4.70 by 3.22 m at most.
        if(seat<2) {
            a={flank*.58,4.19}; z={flank*3.95,4.19};
        } else {
            a={flank*5.37,-1.72}; z={flank*5.37,3.82};
        }
        rest=53;
    } else {
        // Additional barns without a rendered crop bed. Keep the loading
        // apron behind the rail fence at |y|=19.5 and away from grain sacks.
        if(seat<2) {
            a={flank*.76,4.64}; z={flank*4.79,4.64};
        } else {
            a={-2.96,5.72}; z={2.96,5.72};
        }
    }
    const double dx=z.x-a.x,dy=(z.y-a.y)*front;
    const int leg=int(std::ceil(std::hypot(dx,dy)*Hz/stride));
    // Time to turn, work a few strokes and catch breath before walking back.
    rest+=62+key%13;
    const int half=leg+rest;
    const int time=working ? (tick%(2*half)+(key%997)*79)%(2*half) : 0;
    const bool back=time>=half;
    const int elapsed=time%half;
    const double f=elapsed>=leg ? 1. : double(elapsed)/leg;
    const double progress=back ? 1.-f : f;
    const double yaw=working ? std::atan2(dy,dx)*57.29577951308232+(back?180.:0.) : -90.*front;
    return {{b.pos.x+a.x+dx*progress,b.pos.y+front*a.y+dy*progress},yaw,
        working && elapsed>=leg ? elapsed-leg : -1,rest,std::atan2(dy,dx)*57.29577951308232};
}
}
