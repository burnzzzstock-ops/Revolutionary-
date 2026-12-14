#pragma once
#include "PromiseVisit.h"

namespace rev::desk::visit {
inline bool offer(Story& s,StoryDesk& ui){
    return ui.key(s,"P") && ui.page()==StoryDesk::Page::Promise && s.promise.active() &&
        !s.promise.attempts && !s.ridgeBook.trades;
}
inline bool refuse(Story& s,StoryDesk& ui){
    return ui.key(s,"Enter") && s.promise.attempts==1 &&
        s.promise.outcome==ridgepromise::Outcome::Refused && !s.ridgeBook.trades;
}
inline bool sign(Story& s,StoryDesk& ui){
    const auto before=s.support;
    const auto* m=s.find(1);
    if(!m || m->loyalty!=89 || !ui.key(s,"1") || s.promise.companion!=1 || !ui.key(s,"Enter"))return false;
    return s.promise.outcome==ridgepromise::Outcome::Delivered && s.promise.attempts==2 &&
        s.promise.supportAward==4 && s.support==before+4 && s.ridgeBook.trades==1 && s.find(1)->loyalty==81;
}
inline bool deliver(Story& s,StoryDesk& ui){
    if(!sign(s,ui) || !ui.key(s,"Esc") || !goHome(s,ui))return false;
    const auto before=s.town;
    return ui.key(s,"Enter") && s.town.timber==before.timber+4 && s.town.funds==before.funds+2 &&
        !s.unloadRidge() && !s.save().empty();
}
template<class Journal> bool writePromise(Journal& j,Story& s,StoryDesk& ui){
    return approach(s,ui) && arrive(s,ui) && offer(s,ui) && j.save(s)==disk::Result::Saved &&
        refuse(s,ui) && j.save(s)==disk::Result::Saved;
}
template<class Journal> bool readPromise(Journal& j,Story& s,StoryDesk& ui){
    Story prior;
    StoryDesk other;
    ui.reset();other.reset();
    return j.restore(prior,true)==disk::Result::Previous && j.restore(s)==disk::Result::Loaded &&
        other.key(prior,"0") && offer(prior,other) && refuse(prior,other) &&
        ui.key(s,"0") && ui.key(s,"P") && ui.page()==StoryDesk::Page::Promise &&
        s.save()==prior.save() && deliver(prior,other) && deliver(s,ui) && s.save()==prior.save();
}
}
