#pragma once
#include "HarvestSmoke.h"
namespace rev::desk {
inline bool openOrders(Story& s,StoryDesk& ui) {
    return surveyFarm(s,ui) && startFarm(s,ui) && plantFarm(s,ui) && toAugust(s,ui) &&
        ui.key(s,"Space") && s.farm.bin==36 && ui.key(s,"O") && ui.holdsClock() &&
        ui.page()==StoryDesk::Page::Orders && !s.contracts.active();
}
inline bool orderHome(Story& s,StoryDesk& ui) {
    return ui.key(s,"2") && s.contracts.priority==harvestcontract::Priority::Home &&
        s.contracts.receipts.empty() && s.farm.crew==2 && ui.holdsClock();
}
inline bool watchThomas(Story& s,StoryDesk& ui) {
    return ui.key(s,"F") && ui.takeFreightView() && !ui.takeFreightView() && !ui.holdsClock();
}
inline bool reachShipment(Story& s,harvestcontract::Target target,int secondsLeft) {
    for(int i=0;i<=600*Hz;++i) {
        if(!s.contracts.receipts.empty()) {
            const auto& r=s.contracts.receipts.back();
            if(r.target==target && r.status==harvestcontract::Status::Outbound &&
               r.remaining==secondsLeft*Hz)return s.validOrders() && !s.save().empty();
        }
        s.step();
    }
    return false;
}
inline int homeGrain(const Story& s) {
    int result=0;
    for(const auto& r:s.contracts.receipts)
        if(r.target==harvestcontract::Target::Home && r.status==harvestcontract::Status::Delivered)
            result+=harvestcontract::payload(r);
    return result;
}
inline bool returningHome(Story& s) {
    if(s.contracts.receipts.empty())return false;
    const auto before=s.contracts.receipts.back();
    if(before.target!=harvestcontract::Target::Home || before.remaining<1 ||
       before.status!=harvestcontract::Status::Outbound || homeGrain(s))return false;
    s.step(before.remaining-1);
    if(homeGrain(s))return false;
    s.step();
    if(homeGrain(s)!=harvestcontract::payload(before) || !s.ordersBusy())return false;
    s.step(3*Hz);
    return homeGrain(s)==harvestcontract::payload(before) && s.validOrders() && !s.save().empty();
}
template<class Journal>
bool writeOrders(Journal& journal,Story& s,StoryDesk& ui) {
    return openOrders(s,ui) && journal.save(s)==disk::Result::Saved && orderHome(s,ui) &&
        watchThomas(s,ui) && reachShipment(s,harvestcontract::Target::Home,25) &&
        s.millBook.donatedFood>0 && journal.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readOrders(Journal& journal,Story& s,StoryDesk& ui) {
    Story earlier;
    ui.reset();
    if(journal.restore(earlier,true)!=disk::Result::Previous || earlier.contracts.active() ||
       earlier.farm.bin!=36 || journal.restore(s)!=disk::Result::Loaded ||
       !ui.key(earlier,"9") || !ui.key(earlier,"O") || !orderHome(earlier,ui) ||
       !watchThomas(earlier,ui) || !reachShipment(earlier,harvestcontract::Target::Home,25) ||
       earlier.save()!=s.save())return false;
    return returningHome(earlier) && returningHome(s) && earlier.save()==s.save();
}
} // namespace rev::desk
