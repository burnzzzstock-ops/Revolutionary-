#pragma once
#include "Domain/Village.h"
#include <string>
#include <vector>

// Game thread only. All coordinates are in 1600 x 900 design units.
namespace rev::desk {
struct Bounds {
    float x,y,w,h;
    bool has(float u,float v) const { return u>=x && u<x+w && v>=y && v<y+h; }
};
struct Fit {
    float scale,left,top;
    Fit(float w,float h) : scale(w/1600<h/900?w/1600:h/900),
        left((w-1600*scale)/2),top((h-900*scale)/2) {}
    Bounds place(Bounds r) const {return {left+r.x*scale,top+r.y*scale,r.w*scale,r.h*scale};}
};
struct Ink {
    Bounds box;
    unsigned rgb;
    std::string text; // Empty for filled rectangles
    int size;
    bool bold;
    int plate = 0; // 1..24 use the original roster order. 25 is the village, 26 is the ridge camp.
};
enum class Act {
    Farm, Lumber, Workshop, House, Local, Outside, Defend, CrossingOrder, Recall,
    Lieutenant, Sergeant, Return, Pause, Slow, Book, Select, Prev, Next,
    PromoteLt, PromoteSgt, Review, Cancel, Sign, Harvest, Levy, Relief, Fund, ForcePrev, ForceNext, Priority, Reopen, Chapter,
    JobLot, JobSeat
};
struct Button {
    Bounds box;
    std::string key;
    Act act;
    int id; // stable member / leader ID
    std::string reason;
};
struct Frame {
    std::vector<Ink> items;
    std::vector<Button> buttons;
    std::vector<Bounds> panels;
    const Button* hit(float u,float v) const;
    bool covered(float u,float v) const;
};
class FieldDesk {
public:
    // Hold the clock outside Village while this is true. Never overwrite tactical pause.
    bool holdsClock() const {return book;}
    bool reviewing() const {return !signature.empty();}
    int selectedId() const {return person;}
    void reset() {*this=FieldDesk{};} // campaign replacement or load
    Frame paint(const Village& v,float mx=-1,float my=-1,
                bool chapter=false, bool roadHeld=false, bool showRoute=false, bool battle=false,
                bool visitCamp=false) const;
    // Returns whether to consume input, including clicks on disabled actions.
    bool key(Village& v,const std::string& token);
    bool click(Village& v,float x,float y);
private:
    bool book=false;
    int person=0, leader=0;
    std::string signature, feedback;
    void press(Village& v,const Button& b);
};
}
