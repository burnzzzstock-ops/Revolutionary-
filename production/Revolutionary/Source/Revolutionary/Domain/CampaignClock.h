#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

// Portable C++17; no engine, wall clock, global state, inventory or file I/O.
namespace rev::time {
enum class Context : std::uint8_t { Campaign, Combat };
enum class RunMode : std::uint8_t { Running, Paused };
constexpr double CampaignRate = 12.0; // 300 real seconds -> 3,600 world seconds.
constexpr double DistanceLimit = 1.0e12;
inline bool finite(double n) { return std::isfinite(n); }
inline bool close(double a,double b) {
    return std::abs(a-b) <= 1.0e-8 * std::max(1.0,std::max(std::abs(a),std::abs(b)));
}
struct Frame {
    std::uint64_t sequence=0;
    double world_begin=0, world_end=0, world_seconds=0, motion_seconds=0;
    Context context=Context::Campaign;
};
inline bool valid(const Frame& f) {
    if(f.sequence==0 || (f.context!=Context::Campaign && f.context!=Context::Combat)) return false;
    const double rate=f.context==Context::Campaign?CampaignRate:1.0;
    return finite(f.world_begin)&&finite(f.world_end)&&finite(f.world_seconds)&&finite(f.motion_seconds)
        &&f.world_begin>=0&&f.world_end>=f.world_begin&&f.world_seconds>=0&&f.motion_seconds>=0
        &&close(f.world_end-f.world_begin,f.world_seconds)&&close(f.world_seconds,f.motion_seconds*rate);
}
struct ClockState { std::uint32_t version=1; std::uint64_t sequence=0; double world_seconds=0; };
class Clock {
    ClockState state_{};
public:
    ClockState snapshot() const { return state_; }
    bool restore(const ClockState& s) {
        if(s.version!=1||!finite(s.world_seconds)||s.world_seconds<0) return false;
        state_=s; return true;
    }
    bool advance(double real_seconds,double speed,RunMode mode,Context context,Frame& out) {
        if(!finite(real_seconds)||!finite(speed)||real_seconds<0||speed<0
            ||(mode!=RunMode::Running&&mode!=RunMode::Paused)
            ||(context!=Context::Campaign&&context!=Context::Combat)
            ||state_.sequence==std::numeric_limits<std::uint64_t>::max()) return false;
        const double motion=mode==RunMode::Paused?0.0:real_seconds*speed;
        const double elapsed=motion*(context==Context::Campaign?CampaignRate:1.0);
        Frame next{state_.sequence+1,state_.world_seconds,state_.world_seconds+elapsed,elapsed,motion,context};
        if(!valid(next)) return false;
        state_.sequence=next.sequence; state_.world_seconds=next.world_end; out=next; return true;
    }
};

// One monotone route coordinate, in playable metres. The two settlements occupy
// the full-scale ends; the historical-distance derivative blends from 1 to 10
// and back without discontinuous position or speed. Endpoints are configurable.
struct TravelProfile {
    double exit_begin=100,exit_end=200,entry_begin=800,entry_end=900,ratio=10;
};
inline bool valid(const TravelProfile& p) {
    return finite(p.exit_begin)&&finite(p.exit_end)&&finite(p.entry_begin)&&finite(p.entry_end)&&finite(p.ratio)
        &&p.exit_begin>=0&&p.exit_begin<p.exit_end&&p.exit_end<=p.entry_begin&&p.entry_begin<p.entry_end
        &&p.entry_end<=DistanceLimit&&p.ratio>=1&&p.ratio<=100;
}
inline double smooth(double t) { return t*t*(3-2*t); }
inline double primitive(double t) { return t*t*t-0.5*t*t*t*t; }
inline double compression_at(const TravelProfile& p,double x) {
    if(x<=p.exit_begin||x>=p.entry_end) return 1;
    if(x<p.exit_end) return 1+(p.ratio-1)*smooth((x-p.exit_begin)/(p.exit_end-p.exit_begin));
    if(x<=p.entry_begin) return p.ratio;
    return p.ratio-(p.ratio-1)*smooth((x-p.entry_begin)/(p.entry_end-p.entry_begin));
}
inline double historical_metres(const TravelProfile& p,double x) {
    // Integral of the local compression, anchored at route coordinate zero.
    if(x<=p.exit_begin) return x;
    double result=p.exit_begin;
    const double outward=p.exit_end-p.exit_begin, inward=p.entry_end-p.entry_begin;
    double d=std::min(x-p.exit_begin,outward),t=d/outward;
    result+=d+(p.ratio-1)*outward*primitive(t);
    if(x<=p.exit_end) return result;
    result+=std::min(x-p.exit_end,p.entry_begin-p.exit_end)*p.ratio;
    if(x<=p.entry_begin) return result;
    d=std::min(x-p.entry_begin,inward);t=d/inward;
    result+=d*p.ratio-(p.ratio-1)*inward*primitive(t);
    if(x>p.entry_end) result+=x-p.entry_end;
    return result;
}
inline bool playable_metres(const TravelProfile& p,double history,double& out) {
    if(!valid(p)||!finite(history)||std::abs(history)>DistanceLimit) return false;
    if(history<=p.exit_begin) { out=history; return true; }
    const double end=historical_metres(p,p.entry_end);
    if(history>=end) { out=p.entry_end+(history-end); return true; }
    double low=p.exit_begin,high=p.entry_end;
    for(int i=0;i<80;++i) {
        const double middle=low+(high-low)*0.5;
        if(historical_metres(p,middle)<history) low=middle; else high=middle;
    }
    out=low+(high-low)*0.5; return true;
}
struct TravelState {
    std::uint32_t version=1;
    TravelProfile profile{};
    std::uint64_t last_sequence=0;
    double playable=0,historical=0,world_seconds=0;
};
class Traveller {
    TravelState state_{};
public:
    TravelState snapshot() const { return state_; }
    bool attach(const TravelProfile& profile,double playable,const ClockState& clock) {
        return restore({1,profile,clock.sequence,playable,historical_metres(profile,playable),clock.world_seconds},clock);
    }
    bool restore(const TravelState& s,const ClockState& clock) {
        if(s.version!=1||clock.version!=1||!valid(s.profile)||!finite(s.playable)||!finite(s.historical)
            ||!finite(s.world_seconds)||!finite(clock.world_seconds)||s.world_seconds<0
            ||std::abs(s.playable)>DistanceLimit||std::abs(s.historical)>DistanceLimit
            ||s.last_sequence!=clock.sequence||!close(s.world_seconds,clock.world_seconds)
            ||!close(s.historical,historical_metres(s.profile,s.playable))) return false;
        state_=s; return true;
    }
    bool advance(const Frame& frame,double playable_metres_per_motion_second) {
        if(!valid(frame)||!finite(playable_metres_per_motion_second)
            ||state_.last_sequence==std::numeric_limits<std::uint64_t>::max()
            ||frame.sequence!=state_.last_sequence+1||!close(frame.world_begin,state_.world_seconds)) return false;
        TravelState next=state_;
        next.playable+=playable_metres_per_motion_second*frame.motion_seconds;
        next.historical=historical_metres(next.profile,next.playable);
        next.last_sequence=frame.sequence;next.world_seconds=frame.world_end;
        if(!finite(next.playable)||!finite(next.historical)||std::abs(next.playable)>DistanceLimit||std::abs(next.historical)>DistanceLimit) return false;
        state_=next;return true;
    }
};
// Every independent consumer owns/persists a cursor. Rejects accidental duplicate
// economy/delivery application while allowing all consumers to read one Frame.
struct Cursor { std::uint64_t sequence=0; double world_seconds=0; };
inline bool consume(const Frame& frame,Cursor& cursor) {
    if(!valid(frame)||cursor.sequence==std::numeric_limits<std::uint64_t>::max()
        ||frame.sequence!=cursor.sequence+1||!close(frame.world_begin,cursor.world_seconds)) return false;
    cursor={frame.sequence,frame.world_end};return true;
}
} // namespace rev::time
