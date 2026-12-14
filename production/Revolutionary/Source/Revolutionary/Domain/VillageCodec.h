#pragma once
#include "Journal.h"
#include "MorrowCrossing.h"
#include "OrchardRoad.h"
#include "Domain/GeneralSave.h"
#include "Inventory.h"
#include <cmath>
#include <unordered_map>

namespace rev::disk {
inline bool validPosition(Point p) {
    return std::isfinite(p.x) && std::isfinite(p.y) &&
           p.x >= -48 && p.x <= 86 && p.y >= -40 && p.y <= 40;
}
inline bool validTarget(Point p) {
    return ridge::legal(p);
}
inline bool validStock(const Stock& s) {
    for (int n : {s.food, s.timber, s.funds, s.arms, s.ammunition})
        if (n < 0 || n > 1000000000) return false;
    return true;
}

// Validate relationships as a graph, without calling gameplay methods or
// rebuilding people. Health and force live only on the persistent member.
inline bool validVillage(const Village& v) {
    if(!ridge::valid(v)||!v.validResidents() || !v.validCare())return false;
    std::array<bool,136> workers{};
    for(int id:v.laborOrder) {
        if(id<1 || id>int(workers.size()) || workers[id-1]) return false;
        workers[id-1]=true;
    }
    for(const auto& b:v.buildings) {
        const int capacity=economy::plan(b.kind).jobs;
        if(capacity<0 || b.target < -1 || (b.target>=0 && b.target>=capacity)) return false;
    }
    if (!validStock(v.town) || !validStock(v.army) || !validStock(v.cargo) || !inventory::valid(v) ||
        v.army.food > 600 || v.army.ammunition > 1800 || !v.carry.valid() || v.trips < 0 || (v.wagon && !v.trips) || v.priority < 0 || v.priority > 2 ||
        v.cargo.food > 12 || v.cargo.ammunition > 80 || v.cargo.timber || v.cargo.funds || v.cargo.arms ||
        v.wagon < 0 || v.wagon >= 44*Hz ||
        ((v.wagon > 0 && v.wagon < 22*Hz) != (v.cargo.food > 0 || v.cargo.ammunition > 0)))
        return false;
    if (v.people.size() < 24 || v.people.size() > 5000 || v.buildings.size() < 6 ||
        v.buildings.size() > 16 || v.workers() < 0 || v.ticks >= 2000000000 || v.trips > v.ticks ||
        v.raid < 0 || v.raid > 45*Hz || v.pressure < 0 || v.pressure > 100 ||
        (v.defense == Defense::Quiet && (v.raid || v.pressure)) ||
        (v.defense == Defense::Approaching && v.raid >= 45*Hz) ||
        (v.defense == Defense::Won && (v.raid != 45*Hz || v.pressure < 60)) ||
        (v.defense == Defense::Lost && (v.raid != 45*Hz || v.pressure >= 60))) return false;
    if (!validTarget(v.band) || !validTarget(v.destination) || !validTarget(v.pending) ||
        v.delay < 0 || v.delay > mill::Courier || (!v.orderedMarch && mill::extended(v)) || v.ticks < 0 || v.support < 0 || v.support > 100 || v.cooldown < 0 || v.cooldown > 30*Hz ||
        v.defense < Defense::Quiet || v.defense > Defense::Lost) return false;
    for (const auto& b : v.buildings)
        if (b.kind < Kind::Farm || b.kind > Kind::House || !validPosition(b.pos)) return false;

    std::unordered_map<int,int> membership, living;
    for (const auto& f : v.forces) {
        if (f.leader <= 0 || !validStock(f.stores) || f.founded < 0 || f.founded > v.ticks ||
            !generals::consistent(v,f,f.strategy) || !membership.emplace(f.leader,0).second) return false;
    }
    std::unordered_map<int,const Member*> people;
    int serial = 0, active = 0, lieutenant = 0, sergeant = 0;
    for (const auto& m : v.people) {
        if (m.id != ++serial || !people.emplace(m.id,&m).second || m.name.empty() ||
            m.trade.empty() || m.trait.empty() || m.relation.empty() || m.history.empty() ||
            m.health < 0 || m.health > 100 || m.loyalty < 0 || m.loyalty > 100 ||
            !validTarget(m.pos) || m.role < Role::Companion || m.role > Role::General)
            return false;
        if (m.force != 0) {
            auto owner = membership.find(m.force);
            if (owner == membership.end() || m.role != (m.id == m.force ? Role::General : Role::Companion)) return false;
            ++owner->second;
            if (m.health && ++living[m.force] > generals::SliceRoster) return false;
        } else {
            if (m.role == Role::General) return false;
            if (!m.health) continue; // Historical offices never occupy a live slot.
            if (++active > BandCap) return false;
            if (m.role == Role::Lieutenant && ++lieutenant > 1) return false;
            if (m.role == Role::Sergeant && ++sergeant > 1) return false;
        }
    }
    for (const auto& f : v.forces) {
        const auto founder = people.find(f.leader);
        const auto commander = people.find(f.strategy.leader);
        if (membership.at(f.leader) < 7 || founder == people.end() ||
            founder->second->force != f.leader || founder->second->role != Role::General ||
            commander == people.end() || commander->second->force != f.leader) return false;
    }
    if (!v.officer) return true;
    const auto it = people.find(v.officer);
    return it != people.end() && it->second->health > 0 && !it->second->force &&
           (it->second->role == Role::Lieutenant || it->second->role == Role::Sergeant);
}

struct VillageCodec {
    std::string encode(const Village& v) const {
        if (!v.validShift() || !v.validHomestead() || !validVillage(v)) return {};
        // Village emits a complete record with generation 1. Only the
        // journal owns the on-disk generation. Never nest RVSL headers.
        auto r = unpack(v.save());
        if (r.status != Status::Valid || r.generation != 1) return {};
        return std::move(r.body);
    }
    Status decode(const std::string& bytes, Village& scratch) const {
        if (bytes.empty() || bytes.size() > MaxBody) return Status::Invalid;
        if (bytes.compare(0,11,"RV-VILLAGE ") == 0 &&
            bytes.compare(0,13,"RV-VILLAGE 1 ") != 0 &&
            bytes.compare(0,13,"RV-VILLAGE 3 ") != 0 &&
            bytes.compare(0,13,"RV-VILLAGE 4 ") != 0 &&
            bytes.compare(0,13,"RV-VILLAGE 5 ") != 0 &&
            bytes.compare(0,13,"RV-VILLAGE 6 ") != 0 &&
            bytes.compare(0,13,"RV-VILLAGE 7 ") != 0 &&
            bytes.compare(0,13,"RV-VILLAGE 8 ") != 0 &&
            bytes.compare(0,13,"RV-VILLAGE 9 ") != 0 &&
            bytes.compare(0,14,"RV-VILLAGE 10 ") != 0 &&
            bytes.compare(0,14,"RV-VILLAGE 11 ") != 0 &&
            bytes.compare(0,14,"RV-VILLAGE 12 ") != 0) return Status::Unsupported;
        Village next;
        if (!next.load(pack(1,bytes)) || !validVillage(next)) return Status::Invalid;
        scratch=std::move(next);
        return Status::Valid;
    }
};
template<class Store> using VillageJournal = Journal<Village, Store, VillageCodec>;
}
