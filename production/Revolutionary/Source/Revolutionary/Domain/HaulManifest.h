#pragma once
namespace rev::haul {
enum class Priority { Balanced, Army, Reserve };
struct Manifest {
    int serial=0; // last trip number on this route; never reset on arrival
    Priority priority=Priority::Balanced;
    int townOwner=1, campOwner=1, wagonOwner=1;
};
}
