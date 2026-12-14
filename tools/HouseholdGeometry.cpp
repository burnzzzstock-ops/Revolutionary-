// CPU-only geometry sweep. Run with tools/Test-Households.ps1.
// No assets, player saves, graphics APIs or output files are opened here.
#include "Characters/HousePaths.h"
#include "Domain/Homestead.h"
#include "Domain/Village.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using namespace rev;
int checks = 0;
int homes = 0;
int residents = 0;
int laterRouteChanges = 0;

void require(bool condition, const char* message, Point plot = {}, int id = 0) {
    ++checks;
    if (!condition) {
        std::fprintf(stderr, "HouseholdGeometry FAIL: %s; plot=(%.2f,%.2f), resident=%d\n",
                     message, plot.x, plot.y, id);
        std::exit(1);
    }
}

double distance(Point a, Point b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

bool sameRoute(const std::vector<Point>& a, const std::vector<Point>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (distance(a[i], b[i]) >= 1e-9) return false;
    return true;
}

std::vector<Village> workplaceLayouts() {
    const Village seed;
    std::vector<Village> layouts{seed};
    for (Kind firstKind : {Kind::Farm, Kind::Lumber, Kind::Workshop}) {
        Village first = seed;
        require(first.build(firstKind), "first ordinary workplace could not open");
        layouts.push_back(first);
        for (Kind secondKind : {Kind::Farm, Kind::Lumber, Kind::Workshop}) {
            Village second = first;
            require(second.build(secondKind), "second ordinary workplace could not open");
            layouts.push_back(second);
        }
    }
    return layouts;
}

void checkHome(const Village& initial, Point plot) {
    Village village = initial;
    require(village.startHouse(plot), "accepted plot could not start", plot);
    village.step(home::Duration);
    require(!village.site.active() && village.residents.size() == 4,
            "house did not finish with four residents", plot);
    ++homes;
    const auto boxes = cast::housepath::obstacles(village);
    for (const auto& person : village.residents) {
        ++residents;
        const Point at = village.residentPosition(person.id);
        require(std::isfinite(at.x) && std::isfinite(at.y), "nonfinite yard position", plot, person.id);
        for (const auto& box : boxes)
            require(!cast::housepath::inside(at, box), "yard position inside a solid", plot, person.id);
        for (const auto& other : village.residents)
            if (other.id < person.id)
                require(distance(at, village.residentPosition(other.id)) >= 1.05,
                        "household members less than 1.05 metres apart", plot, person.id);

        Village assigned = village;
        require(assigned.assignResident(person.id, 2), "lumber assignment rejected", plot, person.id);
        require(distance(at, assigned.residentPosition(person.id)) < 1e-9,
                "assignment teleported its resident", plot, person.id);
        const auto route = assigned.resident(person.id)->journey;
        const auto bytes = assigned.save();
        Village restored;
        require(restored.load(bytes) && restored.save() == bytes,
                "assigned journey failed canonical reload", plot, person.id);

        // This is diagnostic, not a save validity rule. A route records history;
        // future construction can legitimately change a fresh shortest path.
        for (Kind kind : {Kind::Farm, Kind::Lumber, Kind::Workshop}) {
            Village later = assigned;
            if (!later.build(kind)) continue;
            const auto recomputed = cast::houseRoute(later, route.front(), route.back());
            if (!sameRoute(route, recomputed)) ++laterRouteChanges;
        }
    }
}
} // namespace

int main() {
    const auto layouts = workplaceLayouts();
    for (size_t layout = 0; layout < layouts.size(); ++layout) {
        // The initial map includes half-metre boundary placements. Other
        // ordinary workplace layouts use the actual one-metre keyboard grid.
        const int stride = layout == 0 ? 1 : 2;
        for (int x = -86; x <= 56; x += stride)
            for (int y = -70; y <= 70; y += stride) {
                const Point plot{x / 2., y / 2.};
                if (layouts[layout].houseProblem(plot).empty()) checkHome(layouts[layout], plot);
            }
    }
    require(homes >= 36 && residents >= 144, "sweep did not cover the original frontage cases");
    std::printf("HouseholdGeometry PASS: %d checks, %zu layouts, %d homes, %d resident cases.\n",
                checks, layouts.size(), homes, residents);
    std::printf("Later shortest-route changes: %d (diagnostic only).\n", laterRouteChanges);
}
