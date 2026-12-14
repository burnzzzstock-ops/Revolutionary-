#include "Private/Tests/WarSmoke.h"
#include "Private/Tests/MillSmoke.h"
#include <filesystem>
#include <fstream>
#include <cstdio>
namespace fs = std::filesystem;
using namespace rev;
struct Trial {
    fs::path root;
    disk::Record read(int i) const {
        std::ifstream f(root /
                            (i ? "Revolutionary_Workforce_v1_B.sav" : "Revolutionary_Workforce_v1_A.sav"),
                        std::ios::binary);
        if (!f)
            return {};
        return disk::unpack(std::string(std::istreambuf_iterator<char>(f), {}));
    }
};
int main(int argc, char **argv) {
    if (argc != 2 && argc != 3)
        return 1;
    Trial demo{fs::path(argv[1])};
    disk::StoryJournal<Trial> journal(demo);
    Story old, current, reference;
    desk::StoryDesk a, b, c;
    a.reset();
    b.reset();
    if (journal.restore(old, true) != disk::Result::Previous ||
        journal.restore(current) != disk::Result::Loaded || !desk::openWar(reference, c) ||
        !desk::warFork(reference, c) || old.save() != reference.save() || !desk::lastWagon(reference, c) ||
        current.save() != reference.save())
        return 2;
    if (!a.key(old, "7") || !b.key(current, "7") || !desk::closeWar(old, a, false) ||
        !desk::closeWar(current, b, true))
        return 3;
    std::printf("PASS trial. Shift+F9 control %d, F9 control %d. Two real saves read-only.\n",
                old.war.regions[0].control, current.war.regions[0].control);
    if (argc == 3) {
        Trial mill{fs::path(argv[2])};
        disk::StoryJournal<Trial> road(mill);
        Story home, arrival;
        desk::StoryDesk account, late;
        if (!desk::readMill(road, home, account) || home.millBook.returns != 1 || home.millBook.carrying())
            return 4;
        // Give the player time to read the village before reopening the road book.
        if (road.restore(arrival, true) != disk::Result::Previous)
            return 5;
        late.reset();
        arrival.step(15 * Hz);
        if (!late.key(arrival, "8") || !desk::loadMill(arrival, late) ||
            !desk::returnRoad(arrival, late) || arrival.millBook.returns != 1)
            return 6;
        std::printf("PASS Mill Road trial. Both slots return one load. Delayed exchange reached x=%.2f.\n",
                    arrival.band.x);
    }
}
