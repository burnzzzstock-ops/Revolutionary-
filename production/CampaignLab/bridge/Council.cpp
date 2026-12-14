#include "Bridge.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iomanip>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace game {
using namespace std;
static const char *months[] = {"",     "January", "February",  "March",   "April",    "May",     "June",
                               "July", "August",  "September", "October", "November", "December"};
static const char *policies[] = {"Sustain", "Relief", "Invest"};
static bool done(istringstream &in) {
    in >> ws;
    return in.eof();
}
static bool readFile(const string &name, string &bytes) {
    ifstream f(name, ios::binary | ios::ate);
    if (!f || f.tellg() < 1 || f.tellg() > streamoff(disk::MaxBody + disk::Header))
        return false;
    bytes.resize(size_t(f.tellg()));
    f.seekg(0);
    return bool(f.read(bytes.data(), streamsize(bytes.size())));
}
static string slot(int number) {
    return "Council-" + to_string(number) + ".rvw";
}
static string snapshot(const Bridge &b) {
    auto bytes = b.save();
    Bridge probe;
    if (bytes.empty() || !probe.resume(bytes))
        return {};
    for (int i = 1; i <= 999; ++i) {
        string name = slot(i);
#ifdef _WIN32
        HANDLE file = CreateFileA(name.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) {
            if (GetLastError() == ERROR_FILE_EXISTS)
                continue;
            return {};
        }
        DWORD written = 0;
        bool good = WriteFile(file, bytes.data(), DWORD(bytes.size()), &written, nullptr) &&
                    written == bytes.size() && FlushFileBuffers(file);
        good = CloseHandle(file) && good;
#else
        auto *f = std::fopen(name.c_str(), "wbx");
        if (!f) {
            if (errno == EEXIST)
                continue;
            return {};
        }
        bool good = std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
        good = std::fclose(f) == 0 && good;
#endif
        string check;
        if (!good || !readFile(name, check) || bytes != check || !probe.resume(check))
            return {};
        return name;
    }
    return {};
}
static void help() {
    cout << R"GAME(
  map               Review the regions, companies and wagons
  invest 3          Pennsylvania builds farms with its own timber and funds
  relief 1          Spend 8 food and 4 funds per month to grow home support
  sustain 4         Virginia stops spending on new farms or relief
  invest all        Set all distant regions to invest (skip home)
  relief all        Set relief everywhere, including Massachusetts
  send 1 40 0 20    From the town to a region: area, food, timber, funds
  ask 2 3           Ask commander 2 to assist region 3 next month
  next 4            Advance 4 months, up to 12. Enter alone advances one
  save              Make a NEW Council-N.rvw here, never overwrite
  quit              Leave. Save first to keep your decisions.

  Hold five regions at 60 control for a year. Victories can trigger from
  month 24. Five occupied regions for a year can end the cause.
  At month 96 the side with a majority prevails (four at 60 wins).
  Below 25 control, occupation halts deliveries through that region.
  Farms cost 18 timber and 24 funds. Winter halves remote crop yields.
  Home stores are limited to the chapter stock. Use 'send 1' for home aid.
  The village clock stays frozen. Sending goods spends its stock once.
)GAME";
}
static void show(const Bridge &b) {
    auto &c = b.war;
    auto &town = b.story.town;
    cout << "\n  " << months[c.calendarMonth()] << " " << c.year() << "   |   Month " << c.month
         << "/96   |   " << c.goodMonths << "/12 held   " << c.badMonths << "/12 occupied\n"
         << "  Alder Brook: " << town.food << " food, " << town.timber << " timber, " << town.funds
         << " funds    Personal company: " << c.personalIds.size() << "/100\n"
         << "  #  District          Support  Control    Food Timber  Funds Farms  Policy\n";
    for (int i = 0; i < 7; ++i) {
        auto &r = c.regions[i];
        cout << "  " << i + 1 << "  " << left << setw(17) << w::RegionNames[i] << right << setw(6)
             << r.support << setw(9) << r.control << setw(8) << r.stores.food << setw(7) << r.stores.timber
             << setw(7) << r.stores.funds << setw(6) << (i ? to_string(r.farms) : "-") << "  "
             << policies[int(r.policy)]
             << (r.occupied        ? "  OCCUPIED"
                 : r.control >= 60 ? "  held"
                                   : "")
             << "\n";
    }
    if (c.companies.empty())
        cout << "  No independent commander left the village.\n";
    for (const auto &a : c.companies) {
        cout << "  #" << a.commander << " " << b.story.find(a.commander)->name << " | " << a.people
             << " independent, " << w::RegionNames[a.region] << ", loyalty " << a.loyalty << ", readiness "
             << a.readiness;
        if (a.request >= 0)
            cout << ", asked for " << w::RegionNames[a.request];
        cout << "\n";
    }
    for (const auto &a : c.shipments) {
        bool blocked = false;
        for (int j = 0; j <= a.to; ++j)
            blocked |= c.regions[j].occupied;
        cout << "  Wagon " << a.serial << " to " << w::RegionNames[a.to] << " with " << a.cargo.food << "/"
             << a.cargo.timber << "/" << a.cargo.funds << " in " << a.remaining << " month(s)"
             << (blocked ? "  HELD" : "") << "\n";
    }
    if (c.outcome != w::Outcome::Ongoing)
        cout << "\n  " << (c.outcome == w::Outcome::Independence ? "INDEPENDENCE" : "CROWN VICTORY")
             << "  |  " << months[c.calendarMonth()] << " " << c.year()
             << "\n  The campaign has ended. Use save, map or quit.\n";
}
static bool act(Bridge &b, string line) {
    auto &c = b.war;
    istringstream in(line);
    string cmd;
    in >> cmd;
    if (cmd == "help" || cmd == "?") {
        help();
        return true;
    }
    if (cmd == "map") {
        show(b);
        return true;
    }
    if (cmd == "save" && done(in)) {
        auto name = snapshot(b);
        cout << (name.empty() ? "  Save failed. Check free space, permissions and slot count."
                              : "  Verified " + name)
             << "\n";
        return true;
    }
    if (c.outcome != w::Outcome::Ongoing)
        return false;
    if (cmd == "next" || cmd.empty()) {
        int n = 1;
        if (!done(in) && (!(in >> n) || !done(in) || n < 1 || n > 12))
            return false;
        int deliveries = 0, shortfall = 0;
        for (int i = 0; i < n && c.outcome == w::Outcome::Ongoing; ++i) {
            if (!c.advance(w::MonthSeconds))
                return false;
            deliveries += c.report.delivered;
            shortfall += c.report.shortage;
        }
        cout << "  Delivered " << deliveries << " shipment(s). Unmet food need " << shortfall << ".\n";
        show(b);
        return true;
    }
    if (cmd == "invest" || cmd == "sustain" || cmd == "relief") {
        string area;
        if (!(in >> area) || !done(in))
            return false;
        auto p = cmd == "invest"   ? w::Policy::Investment
                 : cmd == "relief" ? w::Policy::Relief
                                   : w::Policy::Sustain;
        if (area == "all") {
            for (int i = p == w::Policy::Investment ? 1 : 0; i < 7; ++i)
                if (!c.setPolicy(i, p))
                    return false;
            cout << "  " << policies[int(p)]
                 << (p == w::Policy::Investment ? " in six distant districts." : " across all districts.")
                 << "\n";
            return true;
        }
        if (area.size() != 1 || area[0] < '1' || area[0] > '7' || !c.setPolicy(area[0] - '1', p))
            return false;
        cout << "  " << w::RegionNames[area[0] - '1'] << " adopted " << policies[int(p)] << ".\n";
        return true;
    }
    if (cmd == "send") {
        int i;
        w::Stock x;
        if (!(in >> i >> x.food >> x.timber >> x.funds) || !done(in) || i < 1 || i > 7)
            return false;
        if (!b.send(i - 1, x, c.lastShipment + 1))
            return false;
        cout << "  Wagon " << c.lastShipment << " dispatched to " << w::RegionNames[i - 1]
             << ". Town stores debited.\n";
        return true;
    }
    if (cmd == "ask") {
        int id, i;
        if (!(in >> id >> i) || !done(in) || i < 1 || i > 7)
            return false;
        for (auto &a : c.companies)
            if (a.commander == id) {
                const bool ok = c.petition(id, i - 1, a.requestSerial + 1);
                cout << "  " << b.story.find(id)->name
                     << (ok ? " accepted your request." : " declined your request.") << "\n";
                return true;
            }
    }
    return false;
}
} // namespace game
int main(int argc, char **argv) {
    using namespace game;
    cout << "\n  REVOLUTIONARY   /   THE WAR COUNCIL     0.16  -  standalone campaign test\n"
         << "  Seven strategic regions, after the six petitions in Alder Brook.\n"
         << "  Files you open here remain unchanged. Use 'save' for a separate copy.\n";
    Bridge b;
    string path, line;
    if (argc > 1)
        path = argv[1];
    else {
        cout << "\n  Enter = start with Isaac Ward and a completed village\n"
             << "  Or type a Council save number, or drop a .sav or .rvw here and press Enter\n  > "
             << flush;
        if (!getline(cin, path))
            return 0;
        if (!path.empty() && path.size() <= 3 && path.find_first_not_of("0123456789") == string::npos) {
            int index = 0;
            istringstream(path) >> index;
            path = slot(index);
        }
        if (path.size() >= 2 && path[0] == '"' && path.back() == '"')
            path = path.substr(1, path.size() - 2);
    }
    string bytes;
    if (path.empty())
        bytes = completed();
    else if (!readFile(path, bytes))
        cout << "  Could not read the file.\n";
    if (bytes.empty() || (!b.resume(bytes) && !b.begin(bytes))) {
        cout << "  Open a verified Council save or a completed six-petition village with\n"
             << "  no occupation or unresolved defense. Press Enter to close.\n";
        getline(cin, line);
        return 1;
    }
    help();
    show(b);
    while (cout << "\n  Council (help/Enter) > " << flush, getline(cin, line)) {
        if (line == "quit" || line == "exit")
            break;
        if (!act(b, line))
            cout << "  Cannot carry out that choice. Check funds, district and syntax with help.\n";
    }
    return 0;
}
