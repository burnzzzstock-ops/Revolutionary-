// CPU-only capacity and resupply checks. Run through tools/Test-Frontage.ps1.
// Uses the same original parcels and ordinary game actions as Frontage.cpp.
#include "Domain/Homestead.h"
#include "Domain/Story.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace rev;
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) {                                                                \
      std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                \
      std::exit(1);                                                            \
    }                                                                          \
  } while (false)
static void reload(Story &s) {
  const auto bytes = s.save();
  Story copy;
  CHECK(copy.load(bytes) && copy.save() == bytes);
  s = copy;
}
static Story houses(const std::vector<Point> &places) {
  Story s;
  for (Point p : places) {
    CHECK(s.startHouse(p));
    s.step(home::Duration);
    reload(s);
  }
  return s;
}
static void capacity(const std::vector<Point> &places) {
  auto s = houses(places);
  int waited = 0;
  while (s.buildings.size() < 15) {
    if (s.build(Kind::Lumber))
      continue;
    if (economy::affordable(s.town, {0, 25, 15, 0, 0})) {
      // Any legal kind that opens the farm objective defeats a soft lock.
      CHECK(s.build(Kind::Farm));
      CHECK(s.choose(0, 0));
      reload(s);
      return;
    }
    CHECK(waited++ < 600);
    s.step(Hz);
  }
  const auto before = s.save();
  CHECK(!s.build(Kind::Lumber));
  CHECK(s.save() == before);
  CHECK(!s.startHouse({-11, -12}));
  while (!economy::affordable(s.town, {0, 35, 20, 0, 0})) {
    CHECK(waited++ < 600);
    s.step(Hz);
  }
  CHECK(s.build(Kind::Farm));
  CHECK(s.hasFarm() && s.buildings.size() == 16);
  CHECK(s.choose(0, 0));
  reload(s);
}
int main() {
  Story initial;
  int capacityChecks = 0;
  for (int x = -43; x <= 28; ++x)
    for (int y = -35; y <= 35; ++y) {
      const Point p{double(x), double(y)};
      if (initial.houseProblem(p).empty()) {
        capacity({p});
        ++capacityChecks;
      }
    }
  const std::array<Point, 3> edge{{{-12, -15}, {28, 15}, {28, -15}}};
  for (int a = 0; a < 3; ++a)
    for (int b = 0; b < 3; ++b)
      for (int c = 0; c < 3; ++c)
        if (a != b && b != c && a != c) {
          capacity({edge[a], edge[b], edge[c]});
          ++capacityChecks;
        }
  auto s = houses({{-11, -12}, {28, 15}, {28, -14}});
  CHECK(s.build(Kind::Farm) && s.choose(0, 0) && s.recruit(true));
  CHECK(s.choose(1, 0) && s.choose(2, 0));
  s.step(haul::Leg);
  CHECK(s.choose(3, 0));
  s.step(s.hold);
  reload(s);
  CHECK(capacityChecks == 42);
  std::printf("Three-house example before defense: town food %d, carried food "
              "%d, camp food %d, tick %d.\n",
              s.town.food, s.pack.food, s.army.food, s.ticks);
  auto direct = s;
  CHECK(direct.order(Crossing) && direct.defend());
  direct.step(45 * Hz);
  CHECK(direct.defense == Defense::Lost);
  reload(direct);
  CHECK(s.order(Camp));
  s.step(20 * Hz);
  std::printf(
      "After a physical 20-second camp visit: carried food %d, camp food %d.\n",
      s.pack.food, s.army.food);
  CHECK(s.order(Crossing) && s.defend());
  s.step(45 * Hz);
  CHECK(s.defense == Defense::Won);
  reload(s);
  std::printf("Same chapter: immediate C/B loses at %d progress; camp resupply "
              "then C/B wins at %d.\n",
              direct.pressure, s.pressure);
  std::printf("PASS %d near-capacity house/lumber/farm sequences and the "
              "resupply comparison.\n",
              capacityChecks);
}
