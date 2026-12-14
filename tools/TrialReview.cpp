#include "Private/Tests/WarSmoke.h"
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
    if (argc != 2)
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
}
