#pragma once
#include "RecoveryContent.h"
#include "Company.h"
#include "MorrowCrossing.h"
#include <array>
#include <sstream>
#include <iomanip>
#include <set>

// Abstract campaign accounting and clocks. No engine objects or tactical orders
// for independent commands. Issued balances are allocations, never extra goods.
namespace rev::recovery {
constexpr Point Refuge{-28,-30};
constexpr int ShiftTicks=90*Hz, ReturnTicks=12*Hz, RoofTicks=16*Hz;
enum class Phase { None, Withdrawal, WinterCamp, Retake, ReturnHome, Complete };
enum class Outcome { None, Withdrawn, Occupied };
struct Allocation { int id=0, amount=0; };
struct State {
    bool enabled=false;
    Outcome outcome=Outcome::None;
    Phase phase=Phase::None;
    int event=-1, entered=0, occupiedTicks=0;
    bool recovered=false, returning=false;
    int recoveredAt=0, returnTicks=0, repairHold=0;
    Stock camp{};
    int foodFraction=0;
    std::vector<int> members;
    std::vector<Allocation> allocations;
    std::array<int,6> choices{{-1,-1,-1,-1,-1,-1}}, settled{};
    std::array<std::array<int,3>,2> shiftWorkers{};
    std::array<int,2> shiftStarted{}, shiftFood{};
    int shiftRemaining=0;
    bool active() const { return outcome!=Outcome::None; }
    bool occupied() const { return outcome==Outcome::Occupied && !recovered; }
};
inline bool contains(const std::vector<int>& ids,int id) {
    return std::find(ids.begin(),ids.end(),id)!=ids.end();
}
inline bool near(Point a,Point b,double reach) {
    return std::hypot(a.x-b.x,a.y-b.y)<=reach;
}
inline void next(State& s) {
    s.event=-1;
    for(int i=0;i<6;++i) {
        if(s.outcome==Outcome::Withdrawn && (i==2 || i==3))continue;
        if(s.choices[i]>=0)continue;
        if(i>=4 && !s.recovered){s.phase=Phase::Retake;return;}
        s.event=i;
        s.phase=i<2?Phase::Withdrawal:i<4?Phase::WinterCamp:Phase::ReturnHome;
        return;
    }
    s.phase=Phase::Complete;
}
inline int reserved(const Village& v,const State& s) {
    int n=0;
    for(const auto& a:s.allocations) {
        const auto* p=v.find(a.id);
        if(!p || !company::personal(*p))n+=a.amount;
    }
    return n;
}
inline bool canSpend(const Village& v,const State& s,Stock cost) {
    if(cost.timber || cost.funds || cost.arms || cost.food<0 || cost.ammunition<0)return false;
    const auto& goods=s.occupied()?s.camp:v.pack;
    int held=0;
    if(s.occupied())held=reserved(v,s);
    else for(const auto& p:v.people)if(!p.force && !p.health)held+=p.issuedAmmo;
    return goods.food>=cost.food && goods.ammunition-held>=cost.ammunition;
}
inline bool spend(Village& v,State& s,Stock cost) {
    if(!canSpend(v,s,cost))return false;
    auto& goods=s.occupied()?s.camp:v.pack;
    int allocated=0;
    if(s.occupied())for(const auto& a:s.allocations)allocated+=a.amount;
    else for(const auto& p:v.people)allocated+=p.issuedAmmo;
    int debit=std::max(0,cost.ammunition-(goods.ammunition-allocated));
    if(s.occupied()) {
        for(auto& a:s.allocations)if(const auto* p=v.find(a.id);p && company::personal(*p)) {
            const int n=std::min(debit,a.amount);a.amount-=n;debit-=n;
        }
    } else for(auto& p:v.people)if(company::personal(p)) {
        const int n=std::min(debit,p.issuedAmmo);p.issuedAmmo-=n;debit-=n;
    }
    goods.food-=cost.food;goods.ammunition-=cost.ammunition;
    return true;
}
inline void regroup(Village& v,Point center) {
    v.officer=0;v.delay=0;v.band=v.destination=v.pending=center;
    int i=0;
    for(auto& p:v.people)if(company::personal(p)) {
        p.pos={center.x+(i%10-4)*.85,center.y+(i/10-4)*.85};++i;
    }
}
inline bool busy(const State& s,int id) {
    if(!s.shiftRemaining || s.event<2 || s.event>3)return false;
    const auto& workers=s.shiftWorkers[s.event-2];
    return id>0 && std::find(workers.begin(),workers.end(),id)!=workers.end();
}

inline std::string encode(const State& s) {
    std::ostringstream o;o.imbue(std::locale::classic());
    o<<s.enabled<<' '<<int(s.outcome)<<' '<<int(s.phase)<<' '<<s.event<<' '<<s.entered<<' '<<s.occupiedTicks<<' '
     <<s.recovered<<' '<<s.returning<<' '<<s.recoveredAt<<' '<<s.returnTicks<<' '<<s.repairHold<<'\n';
    o<<s.camp.food<<' '<<s.camp.timber<<' '<<s.camp.funds<<' '<<s.camp.arms<<' '<<s.camp.ammunition<<' '<<s.foodFraction<<'\n';
    o<<s.members.size();for(int id:s.members)o<<' '<<id;o<<'\n';
    o<<s.allocations.size();for(auto a:s.allocations)o<<' '<<a.id<<' '<<a.amount;o<<'\n';
    for(int i=0;i<6;++i)o<<s.choices[i]<<' '<<s.settled[i]<<'\n';
    for(int i=0;i<2;++i)o<<s.shiftWorkers[i][0]<<' '<<s.shiftWorkers[i][1]<<' '<<s.shiftWorkers[i][2]<<' '
        <<s.shiftStarted[i]<<' '<<s.shiftFood[i]<<'\n';
    o<<s.shiftRemaining<<'\n';return o.str();
}
inline bool decode(const std::string& data,State& out) {
    std::istringstream in(data);in.imbue(std::locale::classic());State s;int outcome=0,phase=0,n=0;
    if(!(in>>s.enabled>>outcome>>phase>>s.event>>s.entered>>s.occupiedTicks>>s.recovered>>s.returning
         >>s.recoveredAt>>s.returnTicks>>s.repairHold) || outcome<0 || outcome>2 || phase<0 || phase>5)return false;
    s.outcome=Outcome(outcome);s.phase=Phase(phase);
    if(!(in>>s.camp.food>>s.camp.timber>>s.camp.funds>>s.camp.arms>>s.camp.ammunition>>s.foodFraction>>n) || n<0 || n>BandCap)return false;
    for(int i=0;i<n;++i){int id=0;if(!(in>>id))return false;s.members.push_back(id);}
    if(!(in>>n) || n<0 || n>BattleTarget)return false;
    for(int i=0;i<n;++i){Allocation a;if(!(in>>a.id>>a.amount))return false;s.allocations.push_back(a);}
    for(int i=0;i<6;++i)if(!(in>>s.choices[i]>>s.settled[i]))return false;
    for(int i=0;i<2;++i)if(!(in>>s.shiftWorkers[i][0]>>s.shiftWorkers[i][1]>>s.shiftWorkers[i][2]>>s.shiftStarted[i]>>s.shiftFood[i]))return false;
    if(!(in>>s.shiftRemaining) || encode(s)!=data)return false;
    out=std::move(s);return true;
}

template<class Story>
bool valid(const Story& v) {
    const auto& s=v.recovery;
    if(v.page<0 || v.page>6 || v.trail.size()!=size_t(v.page))return false;
    if(!s.active()){State blank;blank.enabled=s.enabled;return encode(s)==encode(blank);}
    if(!s.enabled || s.entered<0 || s.entered>v.ticks || s.occupiedTicks<0 || s.occupiedTicks>v.ticks-s.entered ||
       s.recoveredAt<0 || s.recoveredAt>v.ticks || s.returnTicks<0 || s.returnTicks>=ReturnTicks ||
       s.repairHold<0 || s.repairHold>RoofTicks || s.foodFraction<0 || s.foodFraction>999 ||
       s.camp.food<0 || s.camp.food>600 || s.camp.ammunition<0 || s.camp.ammunition>1800 ||
       s.camp.timber || s.camp.funds || s.camp.arms || s.shiftRemaining<0 || s.shiftRemaining>ShiftTicks)return false;
    State expected=s;next(expected);
    if(s.phase!=expected.phase || s.event!=expected.event || s.recovered!=(s.phase==Phase::ReturnHome || s.phase==Phase::Complete))return false;
    bool gap=false;int last=s.entered;
    for(int i=0;i<6;++i) {
        const int c=s.choices[i];
        if(s.outcome==Outcome::Withdrawn && (i==2 || i==3)) {if(c!=-1 || s.settled[i])return false;continue;}
        if(c==-1){gap=true;if(s.settled[i])return false;continue;}
        if(gap || c<0 || c>3 || (c==2 && i>=2) || (c==3 && (i<2 || i>3)) ||
           s.settled[i]<last || s.settled[i]>v.ticks)return false;
        last=s.settled[i];
        if(i>=4 && s.settled[i]<s.recoveredAt)return false;
    }
    if(s.recovered ? s.recoveredAt<s.entered : s.recoveredAt!=0)return false;
    if(s.outcome==Outcome::Occupied && s.occupiedTicks!=(s.recovered?s.recoveredAt:v.ticks)-s.entered)return false;
    const int beforeReturn=s.outcome==Outcome::Occupied?3:1;
    if(s.recovered && s.recoveredAt-s.settled[beforeReturn]<ReturnTicks)return false;
    if(s.returning && (s.phase!=Phase::Retake || !v.count()))return false;
    if(s.returnTicks>v.ticks-s.settled[beforeReturn])return false;
    if(!s.returning && s.returnTicks)return false;
    if(s.repairHold && (s.phase!=Phase::Complete || s.choices[5]!=1 || !v.blocked || v.page!=5))return false;
    if(s.choices[5]>=0 && s.repairHold!=(s.choices[5]==1?std::max(0,RoofTicks-(v.ticks-s.settled[5])):0))return false;
    if(s.phase!=Phase::Complete && (v.page!=4 || v.hold || !v.blocked))return false;
    if(s.phase==Phase::Complete && (v.page<5 || v.trail[4]!=char('A'+s.choices[5])))return false;
    if(!s.recovered && (v.defense!=Defense::Lost || !v.blocked))return false;
    if(s.recovered && (s.phase!=Phase::Complete || v.page==5) && v.defense!=Defense::Won)return false;
    std::set<int> members,allocations;
    int previous=0;
    for(int id:s.members) {
        const auto* p=v.find(id);
        if(id<=previous || !p || (s.occupied() && p->force) || !members.insert(id).second)return false;
        previous=id;
    }
    int allocated=0;
    previous=0;
    for(auto a:s.allocations) {
        const auto* p=v.find(a.id);
        if(a.id<=previous || !p || a.amount<0 || a.amount>12 || !allocations.insert(a.id).second || (s.occupied() && p->force))return false;
        previous=a.id;
        allocated+=a.amount;
        if(s.occupied() && p->issuedAmmo)return false;
    }
    if(allocated>s.camp.ammunition)return false;
    if(s.occupied()) {
        if(v.pack.food || v.pack.ammunition || v.carry.armyFood)return false;
        for(const auto& p:v.people)if(company::personal(p) && !members.count(p.id))return false;
    } else if(s.camp.food || s.camp.ammunition || s.foodFraction || !s.allocations.empty())return false;
    if(s.outcome==Outcome::Withdrawn && (!s.members.empty() || s.occupiedTicks))return false;
    for(int i=0;i<2;++i) {
        const bool used=s.shiftStarted[i]!=0;
        if(s.shiftFood[i]<0 || s.shiftFood[i]>2 || s.shiftStarted[i]<0 || s.shiftStarted[i]>v.ticks)return false;
        if(used && (s.outcome!=Outcome::Occupied || s.shiftStarted[i]<s.entered))return false;
        if(used && s.shiftStarted[i]<s.settled[i+1])return false;
        if(used!=(s.choices[i+2]==3 || (s.event==i+2 && s.shiftRemaining>0)))return false;
        int hands=0;bool alive=false;std::set<int> unique;
        for(int id:s.shiftWorkers[i])if(id) {
            if(!members.count(id) || !unique.insert(id).second)return false;
            if(const auto* p=v.find(id);p && company::personal(*p))alive=true;
            ++hands;
        }
        if(used ? hands<1 : (hands || s.shiftFood[i]))return false;
        if(s.choices[i+2]==3 && s.settled[i+2]-s.shiftStarted[i]<ShiftTicks)return false;
        if(s.event==i+2 && s.shiftRemaining && v.ticks-s.shiftStarted[i]<ShiftTicks-s.shiftRemaining)return false;
        if(s.event==i+2 && s.shiftRemaining && alive && s.shiftRemaining!=ShiftTicks-(v.ticks-s.shiftStarted[i]))return false;
    }
    if(s.shiftRemaining && (s.phase!=Phase::WinterCamp || s.returning || !s.occupied() || busy(s,v.officer)))return false;
    return true;
}
} // namespace rev::recovery
