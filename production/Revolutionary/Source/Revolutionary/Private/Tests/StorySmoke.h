#pragma once
#include "Interface/StoryDesk.h"
#include "Interface/StoryJournal.h"

namespace rev::desk {
// The -VillageSmoke command exercises the same input dispatcher as the widget.
// No campaign slot is touched. The separate editor test uses disposable slots.
inline bool runStorySmoke(Story &s, StoryDesk &ui) {
    auto key = [&](const char *token) { return ui.key(s, token); };
    auto choose = [&](int page) {
        if (!key("N") || !ui.holdsClock() || ui.paint(s).buttons.empty())
            return false;
        return key("1") && s.page == page + 1 && ui.holdsClock() == (page == 5);
    };
    if (!ui.atTitle() || !key("Enter") || ui.holdsClock() || !key("1") || !choose(0) || !key("R") ||
        !choose(1) || !choose(2))
        return false;
    s.step(haul::Leg);
    if (!s.waitingCart() || !choose(3) || s.hold != 12 * Hz)
        return false;
    s.step(12 * Hz);
    if (!key("C") || !key("B") || s.defense != Defense::Approaching || !s.blocked)
        return false;
    s.step(5 * Hz);
    if (!key("Tab") || s.officer != 1)
        return false;
    disk::StoryCodec codec;
    const auto body = codec.encode(s);
    const auto before = s.save();
    s.step(10);
    if (codec.decode(body, s) != disk::Status::Valid || s.save() != before || s.officer != 1 || !key("Tab"))
        return false;
    s.step(40 * Hz);
    if (s.defense != Defense::Won || !choose(4) || s.blocked || !choose(5))
        return false;
    return s.count() == 18 && s.leader == 2 && !s.control(2) && key("Y") && s.reply && !s.answer.empty() &&
           key("Esc") && !ui.holdsClock() && !ui.paint(s).items.empty();
}
} // namespace rev::desk
