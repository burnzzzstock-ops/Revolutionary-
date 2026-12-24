#pragma once
#include "Company.h"

// The expedition ends before the depot conversation starts. Keep its witnesses
// in the existing, bounded service records so a reload cannot invent a new crew.
namespace rev::homefront {
namespace detail {
inline std::string roll(int n) {return "Brought supplies home from patrol "+std::to_string(n)+".";}
inline std::string petition(int n) {return "Patrol "+std::to_string(n)+". Asked for bread for ";}
inline bool remembers(const Member& m,const std::string& note) {
    return std::find(m.history.begin(),m.history.end(),note)!=m.history.end();
}
struct Appeal {
    int scout=0,patient=0;
    std::string beneficiary;
};
inline Appeal read(const Village& v,int n) {
    if(n<1 || n>10000000)return {};
    const auto tag=roll(n),prefix=petition(n);
    Appeal a;
    int worst=100;
    for(const auto& m:v.people) {
        if(!company::personal(m) || !remembers(m,tag))continue;
        if(m.health<worst) {a.patient=m.id;worst=m.health;}
        for(const auto& note:m.history)if(note.compare(0,prefix.size(),prefix)==0) {
            // Ambiguous memories should never pay out.
            if(a.scout || note.size()<=prefix.size()+1 || note.back()!='.')return {};
            a.scout=m.id;
            a.beneficiary=note.substr(prefix.size(),note.size()-prefix.size()-1);
        }
    }
    return a;
}
inline std::string household(const Village& v,const std::vector<int>& ids) {
    // Prefer a returning scout's own home, then a resident on the register.
    for(int id:ids)for(const auto& r:v.residents)if(r.member==id)
        for(const auto& kin:v.residents)if(kin.home==r.home && !kin.member)return kin.name;
    for(const auto& r:v.residents)if(!r.member)return r.name;
    return v.civilianName(3);
}
inline bool deny(Village& v,const char* reason) {v.message=reason;return false;}
} // namespace detail

inline void nominate(Village& v,int sorties,const std::vector<int>& ids) {
    if(sorties<1 || sorties>10000000 || ids.empty())return;
    const auto tag=detail::roll(sorties);
    for(const auto& m:v.people)if(detail::remembers(m,tag))return;
    // A different voice comes forward on successive outings with the same crew.
    std::vector<Member*> voices;
    Member* voice=nullptr;
    for(int id:ids)if(auto* m=company::serving(v,id)) {
        if(!voice)voice=m;
        if(m->role==Role::Companion)voices.push_back(m);
    }
    if(!voices.empty())voice=voices[(sorties-1)%voices.size()];
    if(!voice)return;
    const auto note=detail::petition(sorties)+detail::household(v,ids)+".";
    if(note.size()>256)return;
    for(int id:ids)if(auto* m=company::serving(v,id))
        if(!detail::remembers(*m,tag))company::recordEvent(*m,tag);
    company::recordEvent(*voice,note);
}
inline int speaker(const Village& v,int sorties) {return detail::read(v,sorties).scout;}
inline std::string request(const Village& v,int sorties) {
    const auto a=detail::read(v,sorties);
    if(!a.scout)return {};
    const auto& m=*v.find(a.scout);
    if(m.health<60)return m.name+"   My arm can wait. Can we send bread to "+a.beneficiary+" first?";
    if(detail::remembers(m,"Carried flour to "+a.beneficiary+". The commander kept faith."))
        return m.name+"   "+a.beneficiary+" sent the sack back with thanks. Shall I fill it again?";
    if(detail::remembers(m,"Went back to "+a.beneficiary+" empty-handed."))
        return m.name+"   I turned "+a.beneficiary+" away once. Can I say yes this time?";
    if(m.id==8)return m.name+"   I gave "+a.beneficiary+" my word. Can I take a sack of flour over?";
    if(m.id==4)return m.name+"   "+a.beneficiary+" fed me all winter. Let me return the kindness.";
    if(m.id==11)return m.name+"   "+a.beneficiary+" split one loaf four ways. Can we spare a sack?";
    if(m.id==12)return m.name+"   "+a.beneficiary+" offered me the good anvil for a bit of flour.";
    return m.name+"   I saw "+a.beneficiary+" at the mill with an empty sack. Can we fill it?";
}
inline std::string options(const Village& v,int sorties) {
    const auto a=detail::read(v,sorties);
    if(!a.scout)return {};
    const std::string aid=a.patient?"Treat "+v.find(a.patient)->name+" (5 funds)":"Pack rations (6 food)";
    return "7  Send bread (6 food)     8  "+aid+"     9  Keep the stores";
}

inline bool answer(Village& v,int sorties,int choice) {
    if(choice<1 || choice>3)return false;
    const auto a=detail::read(v,sorties);
    if(!a.scout)return false;
    if(v.paused || v.defense==Defense::Approaching || v.defense==Defense::Lost || v.away())
        return detail::deny(v,"Return to the depot in safety to decide.");
    if(choice==1 || (choice==2 && !a.patient)) {
        if(v.town.food<6)return detail::deny(v,"Six food needed in the depot.");
        if(choice==2 && v.pack.food>inventory::PackLimit.food-6)
            return detail::deny(v,"The company pack needs room for six food.");
    } else if(choice==2 && v.town.funds<5)return detail::deny(v,"The surgeon needs five funds.");

    auto& scout=*company::serving(v,a.scout);
    const auto note=detail::petition(sorties)+a.beneficiary+".";
    // Consume the question before treatment can append to a full service log.
    scout.history.erase(std::find(scout.history.begin(),scout.history.end(),note));
    if(choice==1) {
        v.town.food-=6;
        const int gain=std::min(4,100-v.support),trust=std::min(6,100-scout.loyalty);
        v.support+=gain;scout.loyalty+=trust;
        for(auto& r:v.residents)if(r.name==a.beneficiary) {
            r.history.push_back(scout.name+" brought flour home after the patrol.");
            if(r.history.size()>32)r.history.erase(r.history.begin()+1);
            break;
        }
        company::recordEvent(scout,"Carried flour to "+a.beneficiary+". The commander kept faith.");
        if(scout.id==8)company::recordEvent(scout,"Offered to raise an independent company at the depot.");
        v.message=a.beneficiary+" has bread. +"+std::to_string(gain)+" support. "+scout.name+
            " +"+std::to_string(trust)+" loyalty.";
    } else if(choice==2 && a.patient) {
        auto& patient=*company::serving(v,a.patient);
        const int healed=std::min(30,100-patient.health);
        v.town.funds-=5;
        company::setHealth(v,patient.id,patient.health+healed);
        company::recordEvent(scout,"The surgeon dressed "+patient.name+"'s wounds at the depot.");
        v.message=patient.name+" gained "+std::to_string(healed)+" health. "+
            (patient.health>=generals::MinHealth?"Fit for duty.":"Still recovering.");
    } else if(choice==2) {
        v.town.food-=6;v.pack.food+=6;
        company::recordEvent(scout,"Packed rations for the company instead of taking flour to "+a.beneficiary+".");
        v.message=scout.name+" packed six food for the next patrol.";
    } else {
        company::recordEvent(scout,"Went back to "+a.beneficiary+" empty-handed.");
        v.message=scout.name+"   I'll tell "+a.beneficiary+" myself. The stores stay sealed.";
    }
    return true;
}
} // namespace rev::homefront
