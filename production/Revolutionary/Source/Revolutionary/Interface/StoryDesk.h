#pragma once
#include "Domain/Story.h"
#include "FieldDesk.h"

namespace rev::desk {
// No stored campaign pointer. The same code drives keyboard, mouse and CPU tests.
class StoryDesk {
  public:
    enum class Page { Title, Village, Petition, Records, Ledger };
    Page page() const { return panel; }
    bool atTitle() const { return panel == Page::Title; }
    bool holdsClock() const { return panel != Page::Village || field.holdsClock(); }
    int selectedId() const { return selected; }
    void reset() {
        *this = StoryDesk{};
        panel = Page::Village;
    }
    void notify(const std::string &text) { notice = text; }
    Frame paint(const Story &state, float mx = -1, float my = -1) const;
    bool key(Story &state, const std::string &token);
    bool click(Story &state, float x, float y);

  private:
    FieldDesk field;
    Page panel = Page::Title;
    int selected = 2;
    int expectedEvent = -1; // Bound when the ledger opens, before any decision.
    bool ledgerKey(Story &state, const std::string &token);
    std::string notice;
    void open(const Story &state, Page next);
};
} // namespace rev::desk
