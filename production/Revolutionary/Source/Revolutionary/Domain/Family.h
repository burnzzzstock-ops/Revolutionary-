#pragma once
#include "Village.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <utility>

namespace rev::family {
using Time = std::int64_t; // Absolute in-world seconds since campaign start.
constexpr int Elias = -1, Council = 0, Nathaniel = 1;
enum class Condition { Fit, Wounded, Prisoner, Dead };
enum class Rule { Founder, Regent, Successor, CouncilOnly };
enum class Cause { None, Encounter, Complications, Captivity, LegacyFallen };
enum class Act {
    AcceptExposure, Recall, Control, Incapacitate, Evacuate, LostUnrescued,
    Release, Exchange, Death, AssignWork, FinishWork, Appoint, Independent, Enlist
};
struct Change {
    Act act{};
    int id{};
    Time value{}; // Duration, role, force key or local flag according to act.
};
struct Event { std::uint64_t sequence{}; Time at{}; Change change{}; };
struct Seed {
    int id{};
    Role role{};
    int force{};
    bool local{}, fallen{};
};
struct Snapshot {
    int version=1;
    std::vector<Seed> initial;
    int initialControl=0;
    std::vector<Event> history;
    Time now=0;
};
struct Person {
    int id{};
    Role role{};
    int force{};
    bool local{};
    Condition condition=Condition::Fit;
    Time readyAt=0;
    bool evacuated=false, working=false;
    Cause cause=Cause::None;
    Time deathAt=-1; // Legacy records do not invent a date.
};

class Household {
    Snapshot data;
    std::map<int,Person> people;
    int sovereign=Elias, current=Elias, pov=0;
    bool exposed=false;

    static bool office(Role r) { return r==Role::Lieutenant || r==Role::Sergeant; }
    static bool free(const Person& p) {
        return !p.force && !p.working && p.condition==Condition::Fit;
    }
    bool occupied(Role role) const {
        for (const auto& entry:people) {
            const auto& p=entry.second;
            if (p.role==role && !p.force && p.condition!=Condition::Dead) return true;
        }
        return false;
    }
    bool insert(Seed s) {
        if (s.id<=0 || people.count(s.id) || s.force<0 ||
            (!office(s.role) && s.role!=Role::Companion && s.role!=Role::General) ||
            (s.force && office(s.role)) ||
            (s.role==Role::General && s.force!=s.id) ||
            (!s.force && !s.fallen && (slots()>=BandCap || (office(s.role) && occupied(s.role))))) return false;
        Person p{s.id,s.role,s.force,s.local};
        if (s.fallen) { p.condition=Condition::Dead; p.cause=Cause::LegacyFallen; }
        people.emplace(p.id,p);
        return true;
    }
    int best(bool succession) const {
        auto son=find(Nathaniel);
        if (succession && son && free(*son)) return Nathaniel;
        for (auto role:{Role::Lieutenant,Role::Sergeant}) {
            for (const auto& entry:people) {
                const auto& p=entry.second;
                if (p.role==role && free(p) && (succession || p.id!=current)) return p.id;
            }
        }
        return Council;
    }
    void reconcile() {
        const auto* ruler=find(sovereign);
        if (ruler && free(*ruler)) current=sovereign;
        else {
            current=best(true);
            if (!ruler || ruler->condition==Condition::Dead) sovereign=current;
        }
        if (pov && !canControl(pov)) pov=best(false);
    }
    bool seed(const std::vector<Seed>& entries,int controlled) {
        Person founder;
        founder.id=Elias;
        people.emplace(Elias,founder);
        int previous=0;
        for (const auto& s:entries) {
            if (s.id<=previous || !insert(s)) return false;
            previous=s.id;
        }
        for (const auto& e:people) {
            auto force=e.second.force;
            if (force && (!find(force) || find(force)->role!=Role::General)) return false;
        }
        if (controlled && !canControl(controlled)) return false;
        data.initial=entries;
        data.initialControl=pov=controlled;
        return true;
    }
    bool transition(Change c) {
        const auto v=c.value;
        if (c.act==Act::Enlist) {
            if ((v!=0 && v!=1) || c.id<=people.rbegin()->first) return false;
            return insert({c.id,Role::Companion,0,v==1,false});
        }
        if (c.act==Act::Control) {
            if (v || c.id==pov || (c.id && !canControl(c.id))) return false;
            pov=c.id;
            return true;
        }
        auto it=people.find(c.id);
        if (it==people.end() || it->second.force) return false;
        auto& p=it->second;
        const bool founder=p.id==Elias;
        const bool hurt=p.condition==Condition::Wounded;
        const bool captive=p.condition==Condition::Prisoner;
        if (p.condition==Condition::Dead) return false;
        switch(c.act) {
        case Act::AcceptExposure:
        case Act::Recall:
            if (!founder || !free(p) || c.act==(exposed?Act::AcceptExposure:Act::Recall) ||
                v!=(exposed?0:1)) return false;
            exposed=!exposed;
            break;
        case Act::Incapacitate:
            if (!free(p) || (founder && !exposed) || v<=0 ||
                v>std::numeric_limits<Time>::max()-data.now) return false;
            p.condition=Condition::Wounded;
            p.readyAt=data.now+v;
            p.evacuated=false;
            if (founder) exposed=false;
            break;
        case Act::Evacuate:
        case Act::LostUnrescued:
            if (v || !hurt || p.evacuated) return false;
            if (c.act==Act::Evacuate) p.evacuated=true;
            else p.condition=Condition::Prisoner;
            break;
        case Act::Release:
        case Act::Exchange:
            if (v || !captive) return false;
            p.evacuated=p.readyAt>data.now;
            p.condition=p.evacuated?Condition::Wounded:Condition::Fit;
            if (!p.evacuated) p.readyAt=0;
            break;
        case Act::Death:
            if (v!=int(captive?Cause::Captivity:hurt?Cause::Complications:Cause::Encounter) ||
                (!hurt && !captive && (!free(p) || (founder && !exposed)))) return false;
            p.condition=Condition::Dead;
            p.cause=static_cast<Cause>(v);
            p.deathAt=data.now;
            p.readyAt=0;
            p.evacuated=false;
            if (founder) exposed=false;
            break;
        case Act::AssignWork:
            if (v || !available(p.id)) return false;
            p.working=true;
            break;
        case Act::FinishWork:
            if (v || !p.working) return false;
            p.working=false;
            break;
        case Act::Appoint:
            if ((v!=int(Role::Lieutenant) && v!=int(Role::Sergeant)) ||
                !available(p.id) || p.role!=Role::Companion || occupied(static_cast<Role>(v))) return false;
            p.role=static_cast<Role>(v);
            break;
        case Act::Independent:
            if (!available(p.id) || v<=0 || v>std::numeric_limits<int>::max()) return false;
            if (v!=p.id && (!find(int(v)) || find(int(v))->role!=Role::General)) return false;
            p.role=v==p.id?Role::General:Role::Companion;
            p.force=int(v);
            break;
        default: return false;
        }
        return true;
    }
public:
    static const char* warning() {
        return "Elias may be wounded, captured or killed in the field. A loss of command starts succession.";
    }
    bool begin(const std::vector<Member>& members,int controlled=0) {
        std::vector<Seed> entries;
        for (const auto& m:members) {
            if (m.health<0 || m.health>100) return false;
            entries.push_back({m.id,m.role,m.force,m.local,m.health==0});
        }
        std::sort(entries.begin(),entries.end(),[](const Seed& a,const Seed& b){return a.id<b.id;});
        Household temp;
        if (!temp.seed(entries,controlled)) return false;
        *this=std::move(temp);
        return true;
    }
    const Person* find(int id) const {
        auto it=people.find(id);
        return it==people.end()?nullptr:&it->second;
    }
    int slots() const {
        int count=0;
        for (const auto& entry:people)
            count+=entry.first>0 && !entry.second.force && entry.second.condition!=Condition::Dead;
        return count;
    }
    bool available(int id) const {
        const auto* p=find(id);
        return id>0 && id!=current && id!=pov && p && free(*p);
    }
    bool canControl(int id) const {
        const auto* p=find(id);
        return id>0 && id!=current && p && office(p->role) && free(*p);
    }
    int careDemand() const {
        int demand=0;
        for (const auto& e:people) demand+=e.second.condition==Condition::Wounded;
        return demand;
    }
    int leader() const { return current; }
    int holder() const { return sovereign; }
    int control() const { return pov; }
    bool inField() const { return exposed; }
    Rule rule() const {
        if (!current) return Rule::CouncilOnly;
        if (current!=sovereign) return Rule::Regent;
        return current==Elias?Rule::Founder:Rule::Successor;
    }
    Time time() const { return data.now; }
    std::uint64_t next() const { return data.history.size()+1; }
    bool advanceTo(Time t) {
        if (t<data.now || !find(Elias)) return false;
        if (t==data.now) return true;
        // Resolve simultaneous returns together. Process different deadlines in
        // date order so fast-forward cannot change a permanent succession.
        while (data.now<t) {
            Time deadline=t;
            for (const auto& e:people)
                if (e.second.condition==Condition::Wounded)
                    deadline=std::min(deadline,e.second.readyAt);
            data.now=deadline;
            for (auto& e:people) {
                auto& p=e.second;
                if (p.condition==Condition::Wounded && p.readyAt==deadline) {
                    p.condition=Condition::Fit;
                    p.evacuated=false;
                    p.readyAt=0;
                }
            }
            reconcile();
        }
        return true;
    }
    bool apply(std::uint64_t sequence,Change c) {
        if (!find(Elias) || sequence!=next() || !transition(c)) return false;
        reconcile();
        data.history.push_back({sequence,data.now,c});
        return true;
    }
    Snapshot snapshot() const { return data; }
    // The outer campaign codec authenticates the versioned payload and clock.
    // Replay instead of trusting redundant leader, pose or duty fields.
    bool restore(const Snapshot& record) {
        Household temp;
        if (record.version!=1 || !temp.seed(record.initial,record.initialControl)) return false;
        for (const auto& event:record.history)
            if (!temp.advanceTo(event.at) || !temp.apply(event.sequence,event.change)) return false;
        if (!temp.advanceTo(record.now)) return false;
        *this=std::move(temp);
        return true;
    }
};
}
