#pragma once
#include "CastFrame.h"
#include "Domain/Story.h"
#include <array>

// One frame of the road fight. The bodies, two-handed grips and muzzle flashes
// all use the same simulation samples, even if the player pauses during a shot.
namespace rev::cast::road {
constexpr int PursuerBase=39000,OpponentBase=40000,WoodBase=41000,CounterBase=42000;
inline double elevation(double raised,int flash) {
    return 55.-56.*raised+(flash>3?2.5*(flash-3):0.);
}
inline craft::V grip(double raised,int flash) {
    return {flash>3?.18:.255,.29-.12*raised,1.01+.375*raised};
}

struct Rank {
    int key=0;
    Point foot{},aim{};
    double raised=0.;
    int flash=0;
    bool scout=false,roaming=false,mounted=false,wounded=false;
    bool british() const {return key>=PursuerBase;}
    double yaw() const {return std::atan2(aim.y-foot.y,aim.x-foot.x)*57.295779513;}
    craft::Hands hands() const {
        const double angle=elevation(raised,flash)/57.295779513;
        const craft::V axis{std::cos(angle),0.,std::sin(angle)};
        const auto pivot=grip(raised,flash);
        craft::Hands h;
        h.left=pivot+axis*.22;
        h.right=pivot-axis*.04;
        h.tip=pivot+axis*1.185;
        h.tail=pivot-axis*.34;
        h.bend=6.*raised;
        h.nod=7.*raised;
        h.twist=-12.*raised;
        return h;
    }
};

struct Line {
    // A battle at the fork may continue behind the player on the wagon road.
    // Reserve another complete encounter plus the men escorting a rider.
    std::array<Rank,36+counter::Strength+sawyer::Opponents+2*company::PartySize+2+scouting::Maximum> ranks{};
    int count=0,away=0;
    bool engaged=false;
    const Rank* find(int key) const {
        for(int i=0;i<count;++i)if(ranks[i].key==key)return &ranks[i];
        return nullptr;
    }
    void append(std::vector<Figure>& out) const {
        for(int i=0;i<count;++i) {
            const auto& p=ranks[i];
            if(p.scout)continue; // Already part of the player's projected company.
            const Look uniform=p.british()?Look::British:p.key==Story::Sawyer?Look::Officer:Look::Militia;
            out.push_back({p.key,uniform,p.foot,p.yaw(),p.raised==0.,-1,!p.british(),{},true});
        }
    }
};

inline Line sample(const Story& s) {
    Line line;
    const auto regulars=[&](const skirmish::State& battle,int base,Point target) {
        int key=base;
        for(const auto& red:battle.enemies) {
            ++key;
            if(!red.alive())continue;
            if(line.count>=int(line.ranks.size()))break;
            const double raised=red.flash?1.:red.windup?
                std::clamp((skirmish::Windup+1.-red.windup)/7.,.15,1.):0.;
            line.ranks[line.count++]={key,red.pos,raised?red.aim:target,raised,red.flash,false,base==WoodBase || base==CounterBase};
        }
    };
    const auto& stand=s.counterattack;
    const auto& patrol=s.rangingPatrol;
    const auto& message=s.courier;
    // Show just one instance of each volunteer. Dispatch moves a real man
    // out of the ranks until his horse returns or the patrol regroups.
    const auto courier=[&](int id) {
        if(!id || !relief::away(message,id) || line.find(id))return;
        const auto* person=s.find(id);
        if(!person || person->health<=0 || person->force!=Story::Sawyer)return;
        const auto at=relief::position(message,id),dir=relief::heading(message);
        line.away=Story::Sawyer;
        line.ranks[line.count++]={id,at,{at.x+dir.x,at.y+dir.y},0.,0,false,true,id==message.rider};
    };
    courier(message.rider);
    for(int id:message.guards)courier(id);
    if(ranging::visible(patrol)) {
        line.away=Story::Sawyer;
        if(patrol.fight.active())regulars(patrol.fight,WoodBase,ranging::centre(patrol));
        const Point dir=ranging::heading(patrol);
        int fit=0;
        for(int id:patrol.ids) {
            const auto* person=s.find(id);
            if(!person || person->force!=Story::Sawyer || person->health<=0 || line.find(id))continue;
            if(line.count>=int(line.ranks.size()))break;
            const auto at=ranging::position(patrol,id);
            const bool able=person->health>=generals::MinHealth;
            // The same men turn back for a covering shot. A rider or escort
            // already on the road remains represented by just that one figure.
            const bool cover=stand.active() && stand.alliedFlash &&
                std::find(stand.allies.begin(),stand.allies.end(),id)!=stand.allies.end();
            const int flash=cover?stand.alliedFlash:able && fit++<patrol.lastVolley?patrol.flash:0;
            const bool raised=flash || (able && ranging::preparing(patrol));
            const auto aim=cover?stand.alliedAim:raised?patrol.aim:Point{at.x+dir.x,at.y+dir.y};
            line.ranks[line.count++]={id,at,aim,raised?1.:0.,flash,false,true,false,person->health<100};
        }
    }
    if(!s.party.active)return line;
    const auto& team=s.detachment;
    if(!team.ids.empty())line.away=Story::Sawyer;
    line.engaged=s.pursuit.active() || s.aiding() || stand.active();
    if(stand.active())regulars(stand.fight,CounterBase,stand.centre);
    if(s.pursuit.active())regulars(s.pursuit.fight,PursuerBase,s.pursuit.lastSeen);
    if(team.fight.active())regulars(team.fight,OpponentBase,sawyer::position(team,Story::Sawyer));
    if(sawyer::visible(team)) {
        int fit=0;
        for(int id:team.ids) {
            const auto* person=s.find(id);
            if(!person || person->force!=Story::Sawyer || person->health<generals::MinHealth)continue;
            if(line.count>=int(line.ranks.size()))break;
            if(line.find(id))continue;
            const auto at=sawyer::position(team,id);
            const int flash=(fit++<team.lastVolley)?team.flash:0;
            const bool raised=flash || (team.fight.elapsed>=3*Hz && sawyer::preparing(team));
            const double side=team.west?-1.:1.;
            const bool won=team.fight.outcome==skirmish::Outcome::Held;
            const Point bearing=team.fight.active()?Point{at.x+side,at.y}:
                Point{at.x-.055*side,at.y+(won?-.09:side<0.?-.015:.09)};
            const auto mark=raised?team.aim:bearing;
            line.ranks[line.count++]={id,at,mark,raised?1.:0.,flash};
        }
    }
    // A supporting volunteer turns toward the nearest live target in his
    // own range. Orders and reloads here apply only to the player's scouts.
    if(line.engaged) {
        const auto& fight=s.fieldFight();
        for(int id:s.party.ids) {
            const auto* scout=s.find(id);
            if(!scouting::ready(scout) || company::fieldOffice(scout->role) ||
               (!scout->issuedAmmo && !fight.volleyFlash))continue;
            const skirmish::Enemy* target=nullptr;
            double closest=(s.aiding()?24.:32.)+(fight.volleyFlash?4.:0.);
            for(const auto& red:fight.enemies)if(red.alive()) {
                const double distance=march::distance(red.pos,scout->pos);
                if(distance<=closest){closest=distance;target=&red;}
            }
            if(!target || (fight.volleyReload && !fight.volleyFlash))continue;
            if(line.count>=int(line.ranks.size()))break;
            line.ranks[line.count++]={id,scout->pos,target->pos,1.,fight.volleyFlash,true};
        }
    }
    return line;
}
} // namespace rev::cast::road
