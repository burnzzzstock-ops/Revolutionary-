#pragma once

#include "Company.h"
#include <array>
#include <cmath>
#include <locale>
#include <sstream>

namespace rev::trail {
enum class Phase { Before, Fight, Won, Lost };
struct Site { Point pos; const char* name; };
inline constexpr std::array<Site,4> Sites{{
    {{14,-3}, "Muster post"}, {{23,5}, "Snapped axle"},
    {{30,-5}, "Blue keg"}, {{31,3}, "Ferryman's bell"}
}};

// A four-ration parcel leaves the pack exactly once. While in transit it
// stays with a person, including when control changes or that person falls.
struct State {
    int guide=0, found=0, choice=0, aid=0, ending=0, carrier=0;
};
constexpr int Rations=4;
inline int carried(const State& s) {return s.carrier ? Rations : 0;}

namespace detail {
struct Voice {
    int id, preference;
    const char *before, *fight, *won, *lost;
};
// Founding IDs, independent of rank and formation slot. Each has a stake
// in the argument over the parcel. The choice survives changing speakers.
inline constexpr Voice Voices[]={
    {2,1,"A man with two sound legs left that cart. A smaller foot kept pace.",
         "There's a child by the water. Keep him down till the smoke lifts!",
         "Listen. The boy's trying my quail call again.",
         "I taught the boy a quail call. Two notes. We wait for two."},
    {1,2,"Father made me weigh the first loaf I ever sold. Who weighs the last?",
         "I knew every name at muster. Why can't I say them now?",
         "I'll write to Father myself. Start with the names.",
         "Leave me the book. Father will want to know who came back."},
    {8,1,"My girl marks every spoke in chalk. See if she marked that wheel.",
         "That's my little girl's whistle! No, a bird. A bird.",
         "There's chalk on the bell rope. She came this far to fetch me.",
         "I promised her an empty cart by dusk. We'll need it for the hurt."},
    {4,2,"The bell hangs on a pin I cut. Crooked. Don't tell Hayes.",
         "Hear those planks? I can feel every boot in my teeth.",
         "Thirty men could shake that beam. One little hand set it singing.",
         "A bent pin I can mend. Fetch the men off the boards."},
    {11,1,"A blue rag round a keg means there's a boat waiting. My first berth.",
          "I miss the sound of gulls. Said I'd never say that.",
          "The ferryman's boy wants a berth. I'll speak to my captain.",
          "Give me a line and a free hand. I'll get us back across."},
    {12,2,"That iron on the hub is mine. No one paid me for the second hoop.",
          "My hand's jumping like the first time I held a hot rivet.",
          "The boy offered me a penny for the hoop. I told him we were square.",
          "Keep my forge slips dry. There's a winter's wages in that pocket."}
};
inline const Voice* voice(int id) {
    for(const auto& item:Voices)if(item.id==id)return &item;
    return nullptr;
}
inline bool close(const Member& player,const Member* m) {
    return m && m->id!=player.id && company::personal(*m) &&
           inventory::nearby(player.pos,m->pos,8.);
}
inline int companion(const State& s,const Village& v,const Member& player,bool cycle) {
    constexpr int count=int(std::size(Voices));
    const auto* current=voice(s.guide);
    const int start=current ? int(current-Voices)+(cycle?1:0) : 0;
    for(int i=0;i<count;++i) {
        const int id=Voices[(start+i)%count].id;
        if(close(player,v.find(id)))return id;
    }
    return 0;
}
inline std::string speak(State& s,const Village& v,const Member& player,Phase phase,bool cycle) {
    int id=companion(s,v,player,cycle);
    if(!id) {
        const auto* last=v.find(s.guide);
        if(last && !last->health)return last->name+" fell. No answer comes.";
        return "Out of earshot. Come within 8 m of a comrade.";
    }
    s.guide=id;
    const auto& line=*voice(id);
    return v.find(id)->name+"  "+(phase==Phase::Before ? line.before :
        phase==Phase::Fight ? line.fight : phase==Phase::Won ? line.won : line.lost);
}
inline int site(Point p) {
    for(int i=0;i<int(Sites.size());++i)
        if(inventory::nearby(p,Sites[i].pos))return i;
    return -1;
}
inline int next(const State& s) {
    return s.found==0 ? 0 : s.found==1 ? 1 : s.found==3 ? 2 : 3;
}
inline std::string distance(Point p,Point target) {
    const double dx=target.x-p.x,dy=target.y-p.y;
    const double d=std::hypot(dx,dy);
    std::string dir;
    if(std::abs(dy)>.38*d)dir+=dy<0?"N":"S";
    if(std::abs(dx)>.38*d)dir+=dx<0?"W":"E";
    return "  "+std::to_string(int(std::ceil(d)))+" m "+dir;
}
inline const Member* patient(const State& s,const Village& v,const Member& player,Phase phase) {
    if(s.choice!=2 || !s.carrier || phase==Phase::Before)return nullptr;
    const Member* best=nullptr;
    double limit=haul::Reach;
    for(const auto& person:v.people)if(company::personal(person) && person.health<100) {
        const double d=std::hypot(player.pos.x-person.pos.x,player.pos.y-person.pos.y);
        if(d<=limit && (!best || d<limit || person.health<best->health)) {
            best=&person;limit=d;
        }
    }
    return best;
}
inline bool after(Phase phase) {return phase==Phase::Won || phase==Phase::Lost;}
inline std::string tell(const State& s,const Village& v,const Member& player,Phase phase) {
    if(s.ending)return s.ending==1?"The bell rang twice. Crossing held.":"One toll for retreat. The roll is closed.";
    if(s.carrier && s.carrier!=player.id) {
        const auto& owner=*v.find(s.carrier);
        return "Satchel with "+owner.name+distance(player.pos,owner.pos)+
            (inventory::nearby(player.pos,owner.pos)?"  E take":"");
    }
    if(const auto* hurt=patient(s,v,player,phase))return "E tend "+hurt->name+" (+25 max)";
    const int goal=next(s);
    const bool here=site(player.pos)==goal;
    if(goal==3 && !after(phase)) {
        if(s.carrier)return "E near wounded after contact. Ring the bell after battle.";
        return "Ring the bell after battle"+distance(player.pos,Sites[3].pos);
    }
    if(!here)return Sites[goal].name+distance(player.pos,Sites[goal].pos);
    if(goal==0)return inventory::nearby(player.pos,v.band,6.)?
        "E draw 4 pack food":"Bring the company within 6 m of the post.";
    if(goal==1)return "E inspect the broken wheel";
    if(goal==2) {
        std::string options="E ferry family (+5 support)   Q field kit (+25 health)";
        if(const auto* m=v.find(s.guide);m && company::personal(*m))
            options+="  |  "+m->name+(voice(m->id)->preference==1?" backs E":" backs Q");
        return options;
    }
    return s.carrier?"E ring bell and leave unused food (+2 support)":"E ring the ferryman's bell";
}
} // namespace detail

inline std::string hint(const State& s,const Village& v,Phase phase) {
    const auto* player=v.find(v.officer);
    if(!player)return "Take an officer to follow the trail.";
    if(v.paused)return "Resume to walk the trail.";
    auto prompt=detail::tell(s,v,*player,phase);
    if(s.found==3 && detail::site(player->pos)==2 && s.carrier==player->id)return prompt;
    const int id=detail::companion(s,v,*player,false);
    if(id)prompt+="  |  Q talk / cycle";
    return prompt;
}

inline std::string interact(State& s,Village& v,Phase phase,bool alternate=false) {
    using namespace detail;
    if(v.paused || !company::canPossess(v,v.officer))return hint(s,v,phase);
    const auto& player=*v.find(v.officer);
    const int here=site(player.pos);
    const bool choosing=here==2 && s.found==3 && s.carrier==player.id;
    if(alternate && !choosing)return speak(s,v,player,phase,true);
    if(s.carrier && s.carrier!=player.id) {
        const auto& owner=*v.find(s.carrier);
        if(!inventory::nearby(player.pos,owner.pos))return tell(s,v,player,phase);
        s.carrier=player.id;
        return player.name+" takes the satchel from "+owner.name+".";
    }
    if(const auto* hurt=patient(s,v,player,phase)) {
        const int amount=std::min(25,100-hurt->health);
        company::setHealth(v,hurt->id,hurt->health+amount);
        s.aid=hurt->id;s.carrier=0;
        auto& m=*company::serving(v,s.aid);
        m.loyalty=std::min(100,m.loyalty+3);
        company::recordEvent(m,"Received the ferry parcel and a dressing on the Long Watch.");
        return m.name+"  A clean strip of linen and a meal. +"+std::to_string(amount)+" health.";
    }
    if(s.ending || here!=next(s) || (here==3 && !after(phase))) {
        if(companion(s,v,player,false) || s.ending)return speak(s,v,player,phase,false);
        return tell(s,v,player,phase);
    }
    if(here==0) {
        if(!inventory::nearby(player.pos,v.band,6.))return "Bring the company within 6 m to draw food.";
        if(!inventory::spend(v,{Rations,0}))return "The company needs 4 carried food for the ferry.";
        s.carrier=player.id;s.found=1;
        s.guide=companion(s,v,player,false);
        company::recordEvent(*company::serving(v,player.id),"Drew four rations for the ferryman's missing cart.");
        const std::string lead=s.guide?v.find(s.guide)->name+"  ":"";
        return lead+"Four rations packed. The ferryman lost a wheel south of the road.";
    }
    if(here==1) {
        s.found=3;
        return "A child's chalk marks on every spoke. Blue wool trails north to a keg by the brook.";
    }
    if(here==2) {
        s.found=7;s.choice=alternate?2:1;
        if(!alternate) {s.carrier=0;v.support=std::min(100,v.support+5);}
        std::string result=alternate?"Kept food and linen for one wound.":"Four rations stowed for the family.";
        if(auto* m=company::serving(v,s.guide)) {
            const bool agrees=voice(m->id)->preference==s.choice;
            m->loyalty=std::clamp(m->loyalty+(agrees?4:-2),0,100);
            company::recordEvent(*m,result+(agrees?" Backed the decision.":" Disagreed at the ferry."));
            result+="  "+m->name+(agrees?" backs you.":" disagrees.");
        }
        return result;
    }
    s.found=15;s.ending=phase==Phase::Won?1:2;
    if(s.carrier) {s.carrier=0;v.support=std::min(100,v.support+2);}
    company::recordEvent(*company::serving(v,player.id),s.ending==1?
        "Rang twice for the people returning over the bridge.":"Sounded the retreat at the ferry bell.");
    if(s.aid)return v.find(s.aid)->name+(v.find(s.aid)->health?
        " lived to hear the bell.":" never heard the bell.");
    return s.ending==1?"Two rings. A boy on the bank answers with two stones and a grin.":
                      "One long toll. A small hand unties the boat for the retreat.";
}

inline std::string encode(const State& s) {
    return "T1 "+std::to_string(s.guide)+" "+std::to_string(s.found)+" "+
        std::to_string(s.choice)+" "+std::to_string(s.aid)+" "+
        std::to_string(s.ending)+" "+std::to_string(s.carrier);
}
inline bool decode(State& out,const Village& v,const std::string& data) {
    if(data.size()>64)return false;
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    State s;
    std::string version;
    if(!(in>>version>>s.guide>>s.found>>s.choice>>s.aid>>s.ending>>s.carrier) ||
        encode(s)!=data || (s.guide && (!detail::voice(s.guide)||!v.find(s.guide))) ||
        (s.aid && !v.find(s.aid)) || (s.carrier && !v.find(s.carrier)) ||
        (s.found!=0 && s.found!=1 && s.found!=3 && s.found!=7 && s.found!=15) ||
        s.choice<0 || s.choice>2 || (s.choice!=0)!=(s.found>=7) ||
        (s.aid && s.choice!=2) || s.ending<0 || s.ending>2 || (s.ending!=0)!=(s.found==15) ||
        (s.carrier!=0)!=(s.found>0 && s.choice!=1 && !s.aid && !s.ending))return false;
    out=s;
    return true;
}
} // namespace rev::trail
