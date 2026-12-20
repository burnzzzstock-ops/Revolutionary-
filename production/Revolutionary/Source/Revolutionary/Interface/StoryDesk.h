#pragma once
#include "Domain/Story.h"
#include "FieldDesk.h"

namespace rev::desk {
// No stored campaign pointer. The same code drives keyboard, mouse and CPU tests.
class StoryDesk {
  public:
    enum class Page { Title, Village, Petition, Records, Ledger, Jobs, Household, Residents, Call, War, Mill, Farm, Orders, Ridge, Promise, Winter };
    bool birchRequested=false;
    bool takeRidgeView() { const bool request=ridgeView; ridgeView=false; return request; }
    bool takeFreightView() { const bool request=freightView; freightView=false; return request; }
    int farmSite=2; // Survey index. Only the purchased site belongs in a save.
    Page page() const { return panel; }
    bool atTitle() const { return panel == Page::Title; }
    bool holdsClock() const { return placing || panel != Page::Village || field.holdsClock(); }
    // The host projects a one-metre grid cursor. Only confirmation mutates the village.
    bool placingHouse() const { return placing; }
    bool placingYard() const { return placing && survey==Kind::Lumber; }
    Kind surveyKind() const { return survey; }
    std::string placementProblem(const Story& state) const;
    bool placementValid(const Story& state) const { return placing && placementProblem(state).empty(); }
    int clearYardSites() const { return int(yardSites.size()); }
    void aimHouse(Point center) { if(placing) houseCenter=center; }
    Point houseAim() const { return houseCenter; }
    bool groundHouse(Story& state, Point terrain, bool click);
    bool takeHouseView() { const bool request=houseView; houseView=false; return request; }
    int selectedId() const { return selected; }
    int selectedRegion() const { return district; }
    int selectedLot() const { return workLot; }
    int selectedWorker(const Story& s) const { return s.workerAt(workLot, workSeat); }
    bool takeCrossingView() { const bool request=crossingView; crossingView=false; return request; }
    bool takeCompanyView() { const bool requested=companyView; companyView=false; return requested; }
    bool takeRoadView() { const bool request=roadView; roadView=false; return request; }
    int takeFocusLot() { const int result = focusLot; focusLot = -1; return result; }
    bool openResidents(Story& state, int lot);
    bool openCall(Story& state);
    int takeFollowResident() { const int result=followResident; followResident=-1; return result; }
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
    int district = 0, delegation = 0;
    int expectedEvent = -1; // Bound when the ledger opens, before any decision.
    int workLot = 0, workSeat = 0;
    int pendingYardLot=-1;
    int focusLot = -1;
    int residentLot=-1, residentSeat=0, residentWork=-1, followResident=-1;
    std::string enlistReview;
    Page callReturn=Page::Village;
    bool callHistory=false;
    int callHistoryPage=0;
    std::string callReview;
    bool callKey(Story& state,const std::string& token);
    bool residentsKey(Story& state, const std::string& token);
    int grainLeader=0, receiptPage=0;
    bool freightView=false, ridgeView=false;
    int guarantor=1, petitioner=0;
    bool promiseKey(Story& state,const std::string& token);
    bool ridgeKey(Story& state,const std::string& token);
    bool companyView = false, roadView = false, crossingView = false;
    bool placing = false, houseView = false;
    Kind survey=Kind::House;
    std::vector<Point> yardSites;
    Point houseCenter{};
    bool ledgerKey(Story &state, const std::string &token);
    bool jobsKey(Story &state, const std::string &token);
    std::string notice;
    void open(const Story &state, Page next);
};
} // namespace rev::desk
