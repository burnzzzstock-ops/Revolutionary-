#pragma once
#include "OrdersSmoke.h"
#include "PromiseSmoke.h"

namespace rev::desk::wintertest {
inline bool agenda(Story &s, StoryDesk &ui) {
    return ui.key(s, "9") && ui.key(s, "O") && ui.key(s, "P") && ui.page() == StoryDesk::Page::Winter;
}
inline bool harvest(Story &s, StoryDesk &ui, int crew = 3) {
    if (!visit::approach(s, ui) || !visit::arrive(s, ui) || !visit::offer(s, ui) || !visit::refuse(s, ui) ||
        !visit::deliver(s, ui) || !ui.key(s, "Enter") || !ui.key(s, "Esc") || !ui.key(s, "7") ||
        !s.warActive() || !ui.key(s, "Esc") || !ui.key(s, "8") || !ui.key(s, "Enter") || !ui.key(s, "9") ||
        !ui.key(s, "Q") || !startFarm(s, ui) || !plantFarm(s, ui))
        return false;
    if (crew != 3 && !ui.key(s, std::to_string(crew)))
        return false;
    for (int month = 1; month <= 4; ++month)
        if (!ui.key(s, "Space") || s.war.month != month)
            return false;
    return s.farm.bin == 12 * crew && ui.key(s, "O") && ui.key(s, "P") &&
           ui.page() == StoryDesk::Page::Winter && winter::problem(s).empty();
}
inline bool runCart(Story &s, StoryDesk &ui, bool onTime) {
    if (!ui.key(s, "1") || s.winterShare.choice != winter::Choice::Mill)
        return false;
    if (!onTime && (!ui.key(s, "Esc") || !ui.key(s, "2")))
        return false;
    if (!ui.key(s, "F") || !ui.takeFreightView() || ui.holdsClock())
        return false;
    for (int k = 0; k < 600 * Hz && !s.winterShare.finish && s.winterShare.missed < 0; ++k)
        s.step();
    return onTime ? s.winterShare.finish == 1 && s.find(1)->loyalty == 86
                  : s.winterShare.missed == 3 && !s.winterShare.finish && s.find(1)->loyalty == 75 &&
                        homeGrain(s) == 10;
}
inline bool redeem(Story &s, StoryDesk &ui) {
    if (!agenda(s, ui) || !ui.key(s, "1") || !ui.key(s, "F") || !ui.takeFreightView() || ui.holdsClock())
        return false;
    for (int k = 0; k < 600 * Hz && !s.winterShare.finish; ++k)
        s.step();
    return s.winterShare.finish == 4 && s.find(1)->loyalty == 78 && s.winterShare.loss == 6 &&
           s.winterShare.gain == 3 && s.millBook.donatedFood == 20 && !s.save().empty();
}
template <class Journal> bool writeWinter(Journal &j, Story &s, StoryDesk &ui) {
    return harvest(s, ui) && j.save(s) == disk::Result::Saved && runCart(s, ui, false) &&
           j.save(s) == disk::Result::Saved;
}
template <class Journal> bool readWinter(Journal &j, Story &s, StoryDesk &ui) {
    Story prior;
    StoryDesk other;
    other.reset();
    ui.reset();
    if (j.restore(prior, true) != disk::Result::Previous || j.restore(s) != disk::Result::Loaded ||
        !agenda(prior, other) || !runCart(prior, other, false) || prior.save() != s.save())
        return false;
    return redeem(s, ui) && redeem(prior, other) && prior.save() == s.save();
}
} // namespace rev::desk::wintertest
