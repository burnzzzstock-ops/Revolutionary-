#pragma once
namespace rev::care {
enum class Phase { None, Requested, WalkingHome, AtHome, Returning, Complete, Refused, Evacuated };
enum class Choice { Home=1, Cover=2, Refuse=3 };
constexpr int HomeTicks=600, Food=2, Funds=8;
struct State {
    Phase phase=Phase::None;
    int worker=0,relative=0,cover=0,lot=-1,returnLot=-1,target=0;
    int started=0,decided=0,remaining=0,resolved=0,choice=0;
    bool reserved() const {return phase==Phase::WalkingHome || phase==Phase::AtHome;}
    bool active() const {return phase==Phase::Requested || reserved() || phase==Phase::Returning;}
};
}
