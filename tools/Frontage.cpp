// CPU-only sweep of the original 36 keyboard-grid house sites. From repo root:
// pwsh ./tools/Test-Frontage.ps1 -Compiler clang++.exe -OutDir
// <scratch-directory> No injected goods, people or progression. Every state
// uses live game actions.
#include "Domain/Homestead.h"
#include "Domain/Story.h"
#include "Interface/HomesteadPage.h"
#include "Interface/StoryJournal.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <vector>

using namespace rev;
static long checks = 0, roundtrips = 0, activeFarm = 0, completedFarm = 0,
            chapters = 0;
static std::array<long, 4> prefixes{};
static std::vector<Point> sites;
static std::set<int> corners;
static long issueCount = 0;
static int normalLosses = 0;

#define CHECK(x)                                                               \
  do {                                                                         \
    ++checks;                                                                  \
    if (!(x)) {                                                                \
      std::fprintf(stderr, "HARNESS FAIL %d: %s\n", __LINE__, #x);             \
      std::exit(2);                                                            \
    }                                                                          \
  } while (false)
static std::string sequence(const std::vector<int> &path) {
  std::ostringstream out;
  for (int index : path)
    out << '(' << sites[index].x << ',' << sites[index].y << ") ";
  return out.str();
}
static void issue(const std::vector<int> &path, const std::string &reason) {
  const std::string text = sequence(path) + reason;
  ++issueCount;
  std::printf("ISSUE %s\n", text.c_str());
}
static bool reload(Story &story, const std::vector<int> &path,
                   const char *point) {
  const auto saved = story.save();
  Story restored;
  ++roundtrips;
  if (!restored.load(saved) || restored.save() != saved) {
    issue(path, std::string("save/reload rejected at ") + point);
    return false;
  }
  disk::StoryCodec codec;
  Story journal;
  CHECK(codec.decode(codec.encode(story), journal) == disk::Status::Valid &&
        journal.save() == saved);
  story = std::move(restored);
  return true;
}
static bool farm(Story &story, const std::vector<int> &path,
                 const char *phase) {
  if (story.hasFarm())
    return true;
  if (!story.build(Kind::Farm)) {
    issue(path, std::string("required farm rejected ") + phase + " / " +
                    story.message);
    return false;
  }
  CHECK(story.hasFarm());
  return true;
}
static void chapter(Story story, const std::vector<int> &path) {
  if (!farm(story, path, "before chapter"))
    return;
  if (!story.choose(0, 0) || !story.recruit(true) || !story.choose(1, 0) ||
      !story.choose(2, 0)) {
    issue(path, "opening petitions or local recruit cannot proceed");
    return;
  }
  story.step(haul::Leg);
  if (!story.choose(3, 0)) {
    issue(path, "first delivery/passage petition cannot proceed");
    return;
  }
  story.step(story.hold);
  CHECK(reload(story, path, "before defense"));
  // Ordinary immediate rally is diagnostic. If building time used its carried
  // food, a physical camp visit is a legitimate way to change that situation.
  auto immediate = story;
  CHECK(immediate.order(Crossing) && immediate.defend());
  immediate.step(45 * Hz);
  if (immediate.defense != Defense::Won)
    ++normalLosses;
  CHECK(story.order(Camp));
  story.step(20 * Hz);
  CHECK(story.order(Crossing) && story.defend());
  story.step(45 * Hz);
  if (story.defense != Defense::Won) {
    issue(path, "defense lost even after actual camp resupply");
    return;
  }
  if (!story.choose(4, 0) || !story.choose(5, 0, Story::Sawyer) ||
      !story.letter()) {
    issue(path, "post-defense repair/commission/letter cannot proceed");
    return;
  }
  CHECK(story.page == 6 && story.reply == 2);
  if (reload(story, path, "completed chapter"))
    ++chapters;
}
static void visit(const Story &prior, std::vector<int> path, int depth) {
  if (depth == 3)
    return;
  for (int index = 0; index < int(sites.size()); ++index) {
    auto story = prior;
    if (!desk::homestead::problem(story, sites[index]).empty())
      continue;
    auto next = path;
    next.push_back(index);
    CHECK(story.startHouse(sites[index]));
    ++prefixes[next.size()];
    CHECK(reload(story, next, "dispatch"));
    const auto active = story.save();
    CHECK(!story.startHouse(sites[(index + 1) % sites.size()]) &&
          story.save() == active);

    auto during = story;
    if (farm(during, next, "during active delivery")) {
      ++activeFarm;
      CHECK(reload(during, next, "active site plus farm"));
      during.step(home::Duration);
      CHECK(!during.site.active() && during.hasFarm());
      CHECK(reload(during, next, "farm plus completed home"));
    }
    story.step(home::Delivery + 7);
    CHECK(story.site.stage() == 1);
    CHECK(reload(story, next, "foundation"));
    story.step(home::Duration - home::Delivery - 7);
    CHECK(!story.site.active());
    CHECK(reload(story, next, "completion"));
    auto after = story;
    if (farm(after, next, "after completion")) {
      ++completedFarm;
      CHECK(after.choose(0, 0));
      CHECK(reload(after, next, "first petition unlocked"));
    }
    const bool allCorners = std::all_of(
        next.begin(), next.end(), [](int n) { return corners.count(n) > 0; });
    if (next.size() == 1 || allCorners)
      chapter(story, next);
    visit(story, next, depth + 1);
  }
}
int main(int argc, char **argv) {
  CHECK(argc == 2);
  Story fresh;
  for (int x = -43; x <= 28; ++x)
    for (int y = -35; y <= 35; ++y) {
      const Point p{double(x), double(y)};
      if (desk::homestead::problem(fresh, p).empty())
        sites.push_back(p);
    }
  CHECK(sites.size() == 36);
  for (int group = 0; group < 3; ++group) {
    std::vector<int> indices;
    for (int i = 0; i < int(sites.size()); ++i) {
      const int g = sites[i].x < 0 ? 0 : sites[i].y < 0 ? 1 : 2;
      if (g == group)
        indices.push_back(i);
    }
    CHECK(!indices.empty());
    for (int axis = 0; axis < 2; ++axis)
      for (int direction : {-1, 1}) {
        const auto best =
            std::min_element(indices.begin(), indices.end(), [&](int a, int b) {
              const double av = axis ? sites[a].y : sites[a].x,
                           bv = axis ? sites[b].y : sites[b].x;
              return direction * av < direction * bv;
            });
        corners.insert(*best);
      }
  }
  std::puts("Sweeping 36 original keyboard-grid centers through three ordered "
            "house placements.");
  std::fflush(stdout);
  visit(fresh, {}, 0);
  const auto withoutFarm = prefixes;
  CHECK(withoutFarm[1] == 36 && withoutFarm[2] == 706 &&
        withoutFarm[3] == 3420);
  std::puts("House-first sweep complete. Checking the farm-first opening.");
  std::fflush(stdout);
  Story farmFirst;
  CHECK(farmFirst.build(Kind::Farm));
  visit(farmFirst, {}, 0);
  CHECK(prefixes[1] == 72 && prefixes[2] == 1412 && prefixes[3] == 6840);

  // The active job retains its two names and cannot be canceled by placing
  // another home. Paused simulation and defense cannot consume its work clock.
  auto alarm = farmFirst;
  CHECK(alarm.choose(0, 0) && alarm.recruit(true) && alarm.choose(1, 0) &&
        alarm.choose(2, 0));
  alarm.step(haul::Leg);
  CHECK(alarm.choose(3, 0));
  alarm.step(alarm.hold);
  CHECK(alarm.startHouse(sites.front()));
  alarm.step(31 * Hz);
  const int elapsed = alarm.site.elapsed, a = alarm.site.crew[0],
            b = alarm.site.crew[1];
  alarm.paused = true;
  const auto frozen = alarm.save();
  alarm.step(home::Duration);
  CHECK(alarm.save() == frozen);
  alarm.paused = false;
  CHECK(alarm.order(Crossing) && alarm.defend());
  alarm.step(45 * Hz);
  CHECK(alarm.site.elapsed == elapsed && alarm.site.crew[0] == a &&
        alarm.site.crew[1] == b);
  CHECK(reload(alarm, {}, "defense-frozen site"));

  std::ofstream report(argv[1]);
  CHECK(bool(report));
  report << "{\n  \"candidate_centers\": [";
  for (size_t i = 0; i < sites.size(); ++i) {
    if (i)
      report << ',';
    report << '[' << sites[i].x << ',' << sites[i].y << ']';
  }
  report << "],\n  \"ordered_sequences_house_first\": [" << withoutFarm[1]
         << ',' << withoutFarm[2] << ',' << withoutFarm[3] << "],\n"
         << "  \"ordered_sequences_farm_first\": ["
         << prefixes[1] - withoutFarm[1] << ',' << prefixes[2] - withoutFarm[2]
         << ',' << prefixes[3] - withoutFarm[3] << "],\n"
         << "  \"active_site_farm_checks\": " << activeFarm
         << ",\n  \"completed_site_farm_checks\": " << completedFarm << ",\n"
         << "  \"completed_chapters_with_real_resupply\": " << chapters
         << ",\n  \"immediate_rally_losses\": " << normalLosses << ",\n"
         << "  \"save_reload_checks\": " << roundtrips
         << ",\n  \"assertions\": " << checks + 1 << ",\n"
         << "  \"issues\": " << issueCount << "\n}\n";
  report.flush();
  CHECK(bool(report));
  std::printf("House-first sequences %ld/%ld/%ld. Farm-first %ld/%ld/%ld.\n",
              withoutFarm[1], withoutFarm[2], withoutFarm[3],
              prefixes[1] - withoutFarm[1], prefixes[2] - withoutFarm[2],
              prefixes[3] - withoutFarm[3]);
  std::printf("%ld active farm checks, %ld completed farm checks, %ld chapter "
              "completions, %d immediate-rally losses.\n",
              activeFarm, completedFarm, chapters, normalLosses);
  std::printf("%ld save roundtrips, %ld assertions, %ld issues.\n", roundtrips,
              checks, issueCount);
  return issueCount == 0 ? 0 : 1;
}
