#pragma once
#include "Relief.h"

// A place at a neighbour's table after Sawyer's patrol comes in. The same
// member goes back into the pool of volunteers for the next watch.
namespace rev::aftercare {
enum class Phase { Idle, Request, Recovering, Resolved };
enum class Choice { None, Treat, Provide, Conserve };
constexpr int RecoveryTime=10*Hz, RequestTime=ranging::RestTime-RecoveryTime;
struct State {
    Phase phase=Phase::Idle;
    Choice choice=Choice::None;
    relief::Result response=relief::Result::None;
    int sortie=0,patient=0,host=0,remaining=0,answeredAt=0;
};

inline std::string household(const State& s,const Village& v) {
    const auto name=v.civilianName(s.host);
    if(name.empty())return {};
    const auto* r=v.resident(s.host);
    return name+"   /   "+(r?r->family:name.substr(name.find_last_of(' ')+1)+" household");
}
inline std::string voice(const State& s,const Village& v) {
    const auto* m=v.find(s.patient);
    if(!m || !m->health)return {};
    using Result=relief::Result;
    const bool blunt=m->trait=="defiant" || m->trait=="pragmatic" || m->trait=="ambitious";
    switch(s.response) {
    case Result::Led:return blunt?
        "You came yourself. I owe you a turn on the line when this arm's fit.":
        "I knew your voice before I saw you through the smoke. I could stand again then.";
    case Result::Relieved:return blunt?
        "Two men and dry powder. Just in time. Pass my thanks to the pair of them.":
        "One of the two you sent tore his good shirt to bind my arm. See he gets another.";
    case Result::Declined:return blunt?
        "You kept your men here. Fair enough. Next time tell me before I go.":
        "I know you needed those men here. I'd have given a week's pay for one more musket.";
    case Result::Late:return blunt?
        "The road's longer than you reckon. We were walking home before help came.":
        "We heard feet on the road as we fell back. I'm glad to know they were ours.";
    case Result::Unanswered:return blunt?
        "Did the rider get through? Sawyer swore you'd send word one way or the other.":
        "I kept count of the shots after the rider left. At twelve I quit listening for him.";
    case Result::None:return "I got as far as the well before my knees gave way. They carried me the rest.";
    }
    return {};
}
inline std::string reply(const State& s,const Village& v) {
    const auto* m=v.find(s.patient);
    if(!m)return {};
    if(!m->health)return "We sat with him to the last.";
    if(s.phase==Phase::Request) {
        const auto first=m->name.substr(0,m->name.find(' '));
        if(s.sortie%3==2)return "I've washed "+first+"'s coat twice. Can you send the surgeon, or a sack of meal?";
        if(s.sortie%3==0)return first+" won't touch our last loaf. Send us bread or pay the surgeon to come.";
        return first+" can have my bed. Will you send a surgeon, or spare us flour to keep him here?";
    }
    if(s.phase==Phase::Recovering) {
        if(s.choice==Choice::Treat)return "The surgeon's here. Hold that lamp steady for him.";
        if(s.choice==Choice::Provide)return "Put the flour by the hearth. I'll get a little broth into him first.";
        if(s.choice==Choice::Conserve)return "Then lend me your hands at least. Help me get him up the stair.";
        return "We've waited long enough. Fetch my sewing basket.";
    }
    if(s.choice==Choice::Treat)return "He asked for his musket before the surgeon had packed his bag.";
    if(s.choice==Choice::Provide)return "He ate with the family. First time I've heard him laugh since he came in.";
    if(s.choice==Choice::Conserve)return "We made do. He knows whose linen we cut up for him.";
    return "He asked if there'd been any word. What was I to tell him?";
}
inline std::string option(Choice c) {
    switch(c) {
    case Choice::Treat:return "Call the surgeon   /   8 funds, 2 food";
    case Choice::Provide:return "Feed the household   /   6 food";
    case Choice::Conserve:return "Keep the stores   /   -2 loyalty";
    case Choice::None:return {};
    }
    return {};
}

namespace detail {
// Prefer a family whose home the player built. Otherwise draw from the
// original register. A host speaks for the household, not a reserved worker.
inline int host(const Village& v,int sortie) {
    const int count=v.workers();
    if(count<=0 || count>int(v.laborOrder.size()))return 0;
    std::vector<int> families;
    for(int i=0;i<count;++i) {
        const int id=v.laborOrder[i];
        if(v.resident(id) && !v.careBusy(id))families.push_back(id);
    }
    return families.empty()?v.laborOrder[(sortie-1)%count]:families[(sortie-1)%families.size()];
}

// The last entry for this visit doubles as a receipt. A forged choice or a
// pre-payment sickroom snapshot cannot replay a benefit on the saved roster.
inline std::string prefix(int sortie) {return "Patrol "+std::to_string(sortie)+" at ";}
inline std::string receipt(const State& s,const Village& v) {
    const auto start=prefix(s.sortie)+v.civilianName(s.host).substr(0,120)+"'s house. ";
    if(s.phase==Phase::Request)return start+"They took me in, still in my muddy boots.";
    if(s.phase==Phase::Recovering) {
        if(s.choice==Choice::Treat)return start+"Mercer sent for the surgeon.";
        if(s.choice==Choice::Provide)return start+"Mercer sent the family six rations.";
        if(s.choice==Choice::Conserve)return start+"Mercer kept the stores in reserve.";
        return start+"No word came from headquarters.";
    }
    if(s.choice==Choice::Treat)return start+"The surgeon dressed my wound. I'll remember it.";
    if(s.choice==Choice::Provide)return start+"We shared the bread the village sent.";
    if(s.choice==Choice::Conserve)return start+"They bound my arm with their own linen.";
    return start+"The family tended me alone. No one came.";
}
inline std::string lastVisit(const Member& m,int sortie) {
    const auto marker=prefix(sortie);
    for(auto i=m.history.rbegin();i!=m.history.rend();++i)
        if(i->compare(0,marker.size(),marker)==0)return *i;
    return {};
}
inline void recover(State& s,Village& v,bool clinic) {
    s.phase=Phase::Resolved;
    auto& m=v.people[s.patient-1];
    company::recordEvent(m,receipt(s,v));
    if(!m.health)return;
    const int before=m.health;
    const int gain=s.choice==Choice::Treat?30:s.choice==Choice::Provide?8:0;
    company::setHealth(v,m.id,std::min(100,before+gain+(clinic?10:0)));
    if(clinic && before+gain<100)company::recordEvent(m,"The field hospital tended me before the next watch.");
    if(s.choice==Choice::Provide)v.support=std::min(100,v.support+3);
    const int trust=s.choice==Choice::Treat?4:s.choice==Choice::Provide?0:s.choice==Choice::Conserve?-2:-3;
    m.loyalty=std::clamp(m.loyalty+trust,0,100);
    for(auto& r:v.residents)if(r.id==s.host) {
        const auto note="Took in "+m.name.substr(0,100)+" after Sawyer's patrol. "+reply(s,v);
        r.history.push_back(note);
        if(r.history.size()>32)r.history.erase(r.history.begin()+1);
        if(r.member)company::recordEvent(v.people[r.member-1],note);
        break;
    }
    v.message=m.name+"   /   Health "+std::to_string(before)+" to "+std::to_string(m.health)+
        (s.choice==Choice::Provide?"   /   Village support "+std::to_string(v.support):
                                  "   /   Loyalty "+std::to_string(m.loyalty));
}
} // namespace detail

inline std::string problem(const State& s,const Village& v,Choice c) {
    const auto* m=v.find(s.patient);
    if(s.phase!=Phase::Request || !m || !m->health || c<Choice::Treat || c>Choice::Conserve)
        return "No request awaits your word.";
    if(c==Choice::Conserve)return {};
    if(v.defense==Defense::Lost)return "The British hold the village stores.";
    if(c==Choice::Treat && (v.town.funds<8 || v.town.food<2))return "The surgeon needs 8 funds and 2 food.";
    if(c==Choice::Provide && v.town.food<6)return "Set aside 6 food for the household.";
    return {};
}
inline bool answer(State& s,Village& v,Choice c) {
    const auto refusal=problem(s,v,c);
    if(!refusal.empty()){v.message=refusal;return false;}
    auto& m=v.people[s.patient-1];
    if(detail::lastVisit(m,s.sortie)!=detail::receipt(s,v))return false;
    if(c==Choice::Treat){v.town.funds-=8;v.town.food-=2;}
    if(c==Choice::Provide)v.town.food-=6;
    s.answeredAt=s.remaining;
    s.choice=c;s.phase=Phase::Recovering;s.remaining=RecoveryTime;
    company::recordEvent(m,detail::receipt(s,v));
    v.message=v.civilianName(s.host)+"    "+reply(s,v);
    return true;
}

// Call once per simulation tick, after the patrol and courier clocks.
inline void step(State& s,Village& v,const ranging::State& p,const relief::State& courier,bool clinic=false) {
    if(v.paused)return;
    if(s.sortie!=p.sortie && s.phase!=Phase::Idle)s={};
    if(p.phase!=ranging::Phase::Rest || s.phase==Phase::Resolved)return;
    if(s.phase==Phase::Idle) {
        if(p.rest!=ranging::RestTime || !p.wounds || p.sortie<1 || v.defense==Defense::Lost)return;
        const auto* m=v.find(p.hurt);
        if(!m || !m->health || m->health==100 || !detail::lastVisit(*m,p.sortie).empty())return;
        const int host=detail::host(v,p.sortie);
        if(!host)return;
        s={Phase::Request,Choice::None,courier.result,p.sortie,p.hurt,host,RequestTime,0};
        company::recordEvent(v.people[p.hurt-1],detail::receipt(s,v));
        v.message=m->name+" is back from "+ranging::site(p)+". "+v.civilianName(host)+" asks for help.";
        return;
    }
    if(--s.remaining)return;
    if(s.phase==Phase::Request) {
        // Count the timeout tick so the consequence lands before departure.
        s.phase=Phase::Recovering;s.remaining=RecoveryTime-1;
        company::recordEvent(v.people[s.patient-1],detail::receipt(s,v));
    } else detail::recover(s,v,clinic);
}

inline std::string save(const State& s) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"VISIT1 "<<int(s.phase)<<' '<<int(s.choice)<<' '<<int(s.response)<<' '
       <<s.sortie<<' '<<s.patient<<' '<<s.host<<' '<<s.remaining<<' '<<s.answeredAt;
    return out.str();
}
inline bool valid(const State& s,const Village& v,const ranging::State& p,const relief::State& courier) {
    const auto* m=v.find(p.hurt);
    if(s.phase==Phase::Idle)return save(s)==save(State{}) &&
        (p.phase!=ranging::Phase::Rest || !m || detail::lastVisit(*m,p.sortie).empty());
    if(p.phase!=ranging::Phase::Rest || !p.wounds || s.sortie!=p.sortie || s.sortie<=0 ||
       s.response!=courier.result || s.response<relief::Result::None || s.response>relief::Result::Unanswered ||
       s.choice<Choice::None || s.choice>Choice::Conserve || s.patient!=p.hurt || !m ||
       m->force!=sawyer::Daniel || s.host<=0 || s.host>int(v.laborOrder.size()) ||
       s.answeredAt<0 || s.answeredAt>RequestTime || (s.answeredAt==0)!=(s.choice==Choice::None) ||
       detail::lastVisit(*m,s.sortie)!=detail::receipt(s,v))return false;
    if(s.phase==Phase::Request)return s.choice==Choice::None && s.remaining>0 &&
        s.remaining<=RequestTime && s.remaining==p.rest-RecoveryTime;
    const int finishesAt=std::max(1,s.answeredAt);
    if(s.phase==Phase::Recovering)return s.remaining>0 && s.remaining<=RecoveryTime &&
        p.rest==s.remaining+finishesAt && (s.choice!=Choice::None || s.remaining<RecoveryTime);
    return s.phase==Phase::Resolved && !s.remaining && p.rest<=finishesAt;
}
inline bool load(State& result,const Village& v,const ranging::State& p,const relief::State& courier,const std::string& bytes) {
    if(bytes.size()>128)return false;
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    State s;
    std::string tag;
    int phase=0,choice=0,response=0;
    if(!(in>>tag>>phase>>choice>>response>>s.sortie>>s.patient>>s.host>>s.remaining>>s.answeredAt) ||
       tag!="VISIT1" || phase<0 || phase>int(Phase::Resolved) || choice<0 || choice>int(Choice::Conserve) ||
       response<0 || response>int(relief::Result::Unanswered))return false;
    s.phase=static_cast<Phase>(phase);s.choice=static_cast<Choice>(choice);s.response=static_cast<relief::Result>(response);
    if(save(s)!=bytes || !valid(s,v,p,courier))return false;
    result=s;
    return true;
}
} // namespace rev::aftercare
