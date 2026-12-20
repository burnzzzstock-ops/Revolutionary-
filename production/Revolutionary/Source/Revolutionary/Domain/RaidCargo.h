#pragma once
#include "Company.h"
#include <array>
#include <locale>
#include <sstream>

// One intercepted shipment per outing. The scouting party owns movement.
// The same manifest changes hands at the wagon and at the depot. The record
// left after unloading is a receipt, never a second spendable inventory.
namespace rev::spoils {
constexpr int Scouts=8, Team=4;
constexpr Stock Shipment{48,48,40,0,192}, LodgeCost{0,18,10,0,0};
struct State {
    std::array<int,4> bundles{}; // timber, food, cartridges, trade goods
    bool wagon=false, delivered=false, lodge=false;
};
inline int used(const State& s) {
    if(s.wagon)return Team;
    return s.bundles[0]+s.bundles[1]+s.bundles[2]+s.bundles[3];
}
inline bool valid(const State& s) {
    for(int n:s.bundles)if(n<0 || n>Scouts || (s.wagon && n))return false;
    return used(s)<=Scouts && (!s.delivered || used(s)>0);
}
inline bool loaded(const State& s) {return !s.delivered && used(s)>0;}
inline bool hauling(const State& s) {return !s.delivered && s.wagon;}
inline bool empty(const State& s) {return s.wagon;} // No cargo left at the ambush site.
inline double speed(const State& s) {return hauling(s)?.55:loaded(s)?.90:1.;}
inline Stock manifest(const State& s) {
    if(s.wagon)return Shipment;
    const auto& b=s.bundles;
    return {6*b[1],6*b[0],5*b[3],0,24*b[2]};
}
inline Stock load(const State& s) {return loaded(s)?manifest(s):Stock{};}
inline Stock delivered(const State& s) {return s.delivered?manifest(s):Stock{};}
inline Stock remaining(const State& s) {
    auto left=Shipment;
    economy::spend(left,manifest(s));
    return left;
}
// Called only when the controller starts an entirely new interception.
inline void reset(State& s) {
    const bool built=s.lodge;
    s=State{};
    s.lodge=built;
}
inline std::string status(const State& s,int survivors) {
    const auto goods=manifest(s);
    const std::string mode=s.delivered?"Unloaded":s.wagon?"Wagon 55% speed":
        "Packs "+std::to_string(used(s))+"/"+std::to_string(survivors);
    return mode+"  |  "+std::to_string(goods.timber)+" timber  "+std::to_string(goods.food)+
        " food  "+std::to_string(goods.ammunition)+" rounds  "+std::to_string(goods.funds)+" funds";
}
inline bool take(State& s,Village& v,Point party,Point wagon,bool captured,int survivors,int choice) {
    if(v.paused) {v.message="Resume before loading the wagon.";return false;}
    if(v.defense==Defense::Lost) {v.message="Recover the village before taking supplies.";return false;}
    if(!valid(s) || !captured || s.delivered) {v.message="No captured shipment here.";return false;}
    if(s.wagon) {v.message="The whole wagon is already with you.";return false;}
    if(!inventory::nearby(party,wagon)) {v.message="Come within 3 m of the captured wagon.";return false;}
    if(survivors<1 || survivors>Scouts) {v.message="Bring your scouts to the wagon.";return false;}
    if(choice==5) {
        if(survivors<Team) {v.message="Four fit scouts must gather to haul the wagon.";return false;}
        // Repack any loose bundles into the same wagon before hitching it.
        s.bundles={};
        s.wagon=true;
    } else {
        if(choice<1 || choice>4) {v.message="Choose a bundle or hitch the wagon.";return false;}
        if(used(s)>=survivors) {v.message="One bundle per fit scout. Haul the wagon or return home.";return false;}
        ++s.bundles[choice-1];
    }
    v.message=status(s,survivors);
    return true;
}

namespace detail {
// A registered family hears about its own wounded recruit first. The founding
// village may have no new households yet, in which case Jonas speaks for it.
inline std::string homecoming(Village& v,Stock goods) {
    Resident* speaker=nullptr;
    const Member* kin=nullptr;
    for(auto& person:v.residents) {
        if(person.member)continue;
        if(!speaker)speaker=&person;
        for(const auto& relative:v.residents)if(relative.home==person.home && relative.member) {
            const auto* m=v.find(relative.member);
            if(m && company::personal(*m) && m->health<100) {
                speaker=&person;kin=m;break;
            }
        }
        if(kin)break;
    }
    const std::string name=speaker?speaker->name:v.civilianName(3);
    std::string line;
    if(kin)line=kin->name+" was hurt. Did anyone fetch the surgeon?";
    else if(goods.food)line="I can put the second pot on tonight.";
    else if(goods.timber)line="Set those boards aside for a roof.";
    else if(goods.funds)line="That will settle our account at the mill.";
    else line="At least the next watch will have powder.";
    if(speaker) {
        speaker->history.push_back("The scouts brought supplies home. "+line);
        if(speaker->history.size()>32)speaker->history.erase(speaker->history.begin()+1);
    }
    return name+"  "+line;
}
}
// Check the officer's exact depot reach and the local head count supplied by
// the expedition. Neither the ordinary draft team nor the company pack moves.
inline bool deliver(State& s,Village& v,Point party,int nearby=Scouts) {
    if(!valid(s) || !loaded(s)) {v.message="No captured goods to unload.";return false;}
    if(v.paused || v.defense==Defense::Lost) {v.message="The depot is closed.";return false;}
    if(!inventory::nearby(party,Depot)) {v.message="Bring the load within 3 m of the depot.";return false;}
    if(nearby<used(s)) {v.message="Wait for the other carriers to reach the depot.";return false;}
    const Stock goods=load(s);
    auto& town=v.town;
    constexpr int limit=1000000000;
    if(town.timber>limit-goods.timber || town.food>limit-goods.food ||
       town.funds>limit-goods.funds || town.ammunition>limit-goods.ammunition) {
        v.message="Make room in town stores before unloading.";return false;
    }
    town.timber+=goods.timber;
    town.food+=goods.food;
    town.ammunition+=goods.ammunition;
    town.funds+=goods.funds;
    s.delivered=true;
    const int gain=std::min(100-v.support,goods.food?4:2);
    v.support+=gain;
    if(auto* officer=company::serving(v,v.officer);officer && inventory::nearby(officer->pos,Depot))
        company::recordEvent(*officer,status(s,nearby)+" at Alder Brook.");
    v.message=detail::homecoming(v,goods);
    if(gain)v.message+="  +"+std::to_string(gain)+" support";
    return true;
}
inline bool construct(State& s,Village& v) {
    if(s.lodge) {v.message="The scouts' lodge is already standing.";return false;}
    if(!valid(s) || !economy::affordable(delivered(s),LodgeCost)) {
        v.message="Bring home 18 timber and 10 funds in one haul for the scouts' lodge.";return false;
    }
    if(v.paused || v.defense==Defense::Lost || v.defense==Defense::Approaching) {
        v.message="Resume in safety to raise the lodge.";return false;
    }
    if(v.idleWorkers()<2) {v.message="Release two idle hands for the lodge.";return false;}
    if(!economy::spend(v.town,LodgeCost)) {
        v.message="The lodge still needs 18 timber and 10 funds in stores.";return false;
    }
    s.lodge=true;
    v.message="Scouts' lodge raised. The next party can provision here.";
    return true;
}

inline std::string encode(const State& s) {
    if(!valid(s))return {};
    std::string out="CARGO1";
    for(int n:s.bundles)out+=" "+std::to_string(n);
    return out+" "+std::to_string(s.wagon)+" "+std::to_string(s.delivered)+" "+std::to_string(s.lodge);
}
inline bool decode(State& out,const std::string& data) {
    if(data.empty() || data.size()>48)return false;
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    State next;
    std::string version;
    if(!(in>>version) || version!="CARGO1")return false;
    for(int& n:next.bundles)if(!(in>>n))return false;
    if(!(in>>next.wagon>>next.delivered>>next.lodge) || encode(next)!=data)return false;
    out=next;
    return true;
}
} // namespace rev::spoils
