#pragma once
#include <array>
#include <string>
#include "Economy.h"
#include "GeneralStrategy.h"
#include "Care.h"
#include <vector>

namespace rev {
constexpr int BandCap = 100, BattleTarget = 5000, Hz = 20;
struct Point { double x=0, y=0; }; // metres. +X along the road, +Y to the right.
constexpr Point Depot{0,0}, Crossing{38,0}, Camp{56,0};
struct Stock { int food=0, timber=0, funds=0, arms=0, ammunition=0; };
enum class Role { Companion, Lieutenant, Sergeant, General };
enum class Kind { Farm, Lumber, Workshop, House };
enum class Policy { Harvest, Levy, Relief };
enum class Defense { Quiet, Approaching, Won, Lost };
// Civilian 3 is in exactly one place. A missing hand is reserved immediately
// before enlisted names at the end of the permanent labor register.
enum class Duty { Normal, Shelter, Late, Hurt, Returned, Healed, Finished };
struct Shift {
    Duty duty=Duty::Normal;
    int lot=-1, seats=0, cover=0, rest=0;
    bool away() const {return duty==Duty::Shelter || duty==Duty::Hurt;}
};
struct Site {
    Point pos{};
    int elapsed=0;
    int crew[2]={};
    Kind kind=Kind::House;
    int delivery=0;
    std::vector<Point> path{};
    bool active() const { return crew[0]!=0; }
    int stage() const;
};
struct Resident {
    int id=0,home=-1,age=18,member=0;
    std::string name,family,relation,trait,trade;
    std::vector<std::string> history;
    std::vector<Point> journey;
    int journeyLot=-1,journeyElapsed=0,journeyDuration=0;
};
// A target of -1 means every available position. All overrides are below capacity.
struct Building { Kind kind; Point pos; int target=-1; };
struct Member {
    int id=0; std::string name; bool local=true;
    int health=100, loyalty=60, force=0; Role role=Role::Companion;
    Point pos; std::string trade, trait, relation; std::vector<std::string> history;
    int issuedAmmo=0; // Allocation within Village::pack, keyed by this persistent ID.
};
struct Force { int leader=0; Stock stores; int founded=0; bool funded=true; std::string objective; generals::State strategy{}; };
struct Village {
    Village();
    Stock town{200,180,260,60,1200}, army{}, cargo{}; // army is the stationary camp.
    Stock pack{36,0,0,0,288}; // Includes issued balances; never count them twice.
    std::vector<Building> buildings;
    // The occupied positions are followed by idle hands, then future households.
    // The back of the register retains people who left the village for service.
    std::array<int,136> laborOrder{};
    std::vector<Member> people;
    std::vector<Force> forces;
    std::vector<Resident> residents;
    care::State care{};
    int careRequestCandidate() const;
    std::string careRequestProblem(int id) const;
    bool requestCare(int id=0);
    int careCoverCandidate() const;
    std::string careProblem(care::Choice choice) const;
    bool chooseCare(care::Choice choice);
    std::string careStatus() const;
    bool careBusy(int id) const;
    bool validCare() const;
    void evacuateCare();
    const Resident* resident(int id) const;
    std::vector<int> household(int lot) const;
    int workerLot(int id) const;
    Point residentPosition(int id) const;
    std::string assignmentProblem(int id,int lot) const;
    bool assignResident(int id,int lot);
    std::string enlistProblem(int id) const;
    bool enlistResident(int id);
    bool validResidents() const;
    void migrateHouseholds();
    Point band{12,0}, destination{12,0}, pending{};
    int delay=0, ticks=0, officer=0, support=65, cooldown=0;
    bool paused=false, slow=false, blocked=false;
    int ridgeTick=0, ridgeReturning=0;
    bool ridgeClosed=false;
    std::vector<Point> ridgePath;
    bool setRidgeClosed(bool closed);
    bool orderedMarch=true; // New chapters use reserved formation targets; v1-v9 retain legacy movement.
    economy::Carry carry{};
    int trips=0, priority=0;
    int wagon=0; // ticks since dispatch, 0..879, 22 s each way
    Defense defense=Defense::Quiet;
    int raid=0, pressure=0, heldAt=0;
    Shift shift{};
    Site site{};
    std::string houseProblem(Point center) const;
    bool startHouse(Point center);
    std::string yardProblem(Point center) const;
    bool startYard(Point center);
    bool validHomestead() const;
    bool reserveHand(int lot,Duty reason);
    bool coverHand();
    bool releaseHand();
    bool validShift() const;
    std::string message;
    int count() const; int workers() const;
    int staffingTarget(int index) const;
    int handsAt(int index) const;
    int presentAt(int index) const;
    int enRouteAt(int index) const;
    int productiveAt(int index) const;
    bool residentWorking(int id,bool occupied=false,economy::CartHelp help={}) const;
    economy::Report workReport(bool occupied=false,economy::CartHelp help={},int arrivalTicks=0) const;
    int idleWorkers() const;
    int workerAt(int index,int seat) const;
    int nextVolunteer() const;
    std::string civilianName(int id) const;
    bool setStaffing(int index,int target);
    const Member* find(int id) const;
    int officerId(Role role) const; // 0 if vacant
    bool away() const; // A Mill Road order, company, or detached personal officer is still east.
    bool control(int id); // 0 = overhead
    bool walk(Point delta); // metres
    bool order(Point target); // personal band only
    bool build(Kind kind); // next open village lot
    bool recruit(bool local);
    bool appoint(int id,Role role);
    bool commission(int id); // takes six companions
    bool fund(int leader,bool enable);
    bool council(Policy policy);
    bool defend();
    void step(int n=1, economy::CartHelp help={},int farmSite=0); // simulation ticks, pause respected. caller clocks slow motion
    void stepScouting(economy::CartHelp help,int farmSite,const std::vector<int>& awayIds) {
        advanceTicks(1,false,false,help,farmSite,&awayIds);
    }
    void stepRecovery(int n,bool occupied, economy::CartHelp help={},int farmSite=0); // Same movement/general clocks; no remote pickup.
    Point wagonPosition() const;
    int alliedReady() const;
    double enemyX() const;
    std::string save() const;
    bool load(const std::string& data,bool migrate=true); // validate before commit
private:
    // An accepted legacy arithmetic spelling, valid only for this exact site.
    // No gameplay clock or extra serialized state is introduced.
    bool hasSiteEncoding=false;
    Site encodedSite{};
    std::array<Point,3> encodedPoses{};
    bool recruitPerson(bool local,int civilian=0);
    bool releaseResidentWork(int id);
    void advanceCare();
    bool returnCare(bool evacuated);
    void careMemory(int id,const std::string& event);
    bool refreshJourneys();
    std::vector<int> workPresence(int arrivalTicks=0) const;
    void advanceResidents();
    void advanceHouse();
    void advanceTicks(int n,bool occupied,bool recovering,economy::CartHelp help,int farmSite=0,const std::vector<int>* awayIds=nullptr);
    std::string saveLayout(bool legacy) const; // Canonical v1 comparison during migration only.
};
}
