#pragma once
#include "Domain/Story.h"
#include "FieldDesk.h"

namespace rev::desk {
// No stored campaign pointer. The same code drives keyboard, mouse and CPU tests.
class StoryDesk {
  public:
    enum class Page { Title, Village, Petition, Records, Ledger, Jobs, Household };
    Page page() const { return panel; }
    bool atTitle() const { return panel == Page::Title; }
    bool holdsClock() const { return panel != Page::Village || field.holdsClock(); }
    int selectedId() const { return selected; }
    int selectedLot() const { return workLot; }
    int selectedWorker(const Story& s) const { return s.workerAt(workLot, workSeat); }
    bool takeCrossingView() { const bool request=crossingView; crossingView=false; return request; }
    bool takeRoadView() { const bool request=roadView; roadView=false; return request; }
    int takeFocusLot() { const int result = focusLot; focusLot = -1; return result; }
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
    int workLot = 0, workSeat = 0;
    int focusLot = -1;
    bool roadView = false, crossingView = false;
    bool ledgerKey(Story &state, const std::string &token);
    bool jobsKey(Story &state, const std::string &token);
    std::string notice;
    void open(const Story &state, Page next);
};
} // namespace rev::desk
