#pragma once
#include "Domain/Story.h"
#include "RidgePage.h"
#include <cmath>

namespace rev::desk::road {
inline bool west(const Story& s) { return s.band.x < (mill::Square.x+milltrade::HomeSquare.x)/2; }
inline std::string count(int value) { return std::to_string(value); }
inline double progress(const Story& s) {
    return std::clamp((s.band.x-milltrade::HomeSquare.x)/(mill::Square.x-milltrade::HomeSquare.x),0.,1.);
}
inline std::string where(const Story& s,bool bookOpen=false) {
    if(s.delay)return "Courier   /   "+count((s.delay+Hz-1)/Hz)+" s";
    if(s.paused)return bookOpen?"Paused   /   Esc then Space":"Paused  /  Space";
    if(s.ridgeTick || s.ridgeClosed)return hills::clockLine(s);
    if(s.band.x>=228)return "Mill Hollow";
    if(s.band.x>196)return "Mill lane";
    if(s.band.x>86)return "Mill Road";
    if(s.band.x>43)return "East bank";
    return s.band.x>32?"Morrow Crossing":"Alder Brook";
}
template<class Art> void strip(Art& a,const Story& s) {
    const bool journey=mill::extended(s) || s.millBook.carrying();
    const float y=s.officer?138.f:239.f;
    a.panel({398,y,journey?825.f:s.officer?188.f:369.f,46},0x142c2c);
    a.button({404,y+5,176,36},"8","Mill Road");
    if(!s.officer && s.defense!=Defense::Approaching) {
        const std::string label=s.farm.stage==1?"Building":s.farm.cart?"Hauling":s.farm.depot?"Collect":s.farm.bin?"Harvest":"Farm";
        a.button({586.f,y+5,158,36},"9",label);
    }
    if(!s.officer && s.defense!=Defense::Approaching) {
        if(!journey)a.panel({754,y,180,46},0x142c2c);
        a.button({760,y+5,167,36},"0",s.ridgeClosed?"Washout":"Ridge");
    }
    if(!journey)return;
    if(!s.officer && s.defense!=Defense::Approaching) {
        const bool north=s.ridgeTick || s.ridgeClosed || s.pending.y>100.;
        const auto& cargo=s.ridgeBook;
        const double done=north?double(s.ridgeTick)/ridge::PaceTicks:progress(s);
        a.line(940,y+5,176,where(s),15,0xfff8e9,true);
        a.block({941,y+31,147,3},0x54746a);
        a.block({941,y+31,float(147*done),3},0xf3c379);
        std::string load=count(s.pack.food)+" food";
        if(cargo.active() && (!cargo.unloaded || hills::due(cargo)))load=count(hills::cargoTimber(cargo))+" timber";
        else if(s.millBook.carrying())load="12 timber";
        a.line(1117,y+11,99,load,15,0xf3c379,true);
        return;
    }
    const float start=s.officer?598.f:760.f;
    const float meter=s.officer?828.f:918.f;
    const float span=s.officer?156.f:76.f;
    a.line(start,y+11,meter-start-4,where(s),16,0xfff8e9,true);
    a.block({meter,y+21,span,4},0x54746a);
    a.block({meter,y+21,float(span*progress(s)),4},0xf3c379);
    a.block({meter+float(span*progress(s))-3,y+16,7,14},0xfff8e9);
    a.line(1005,y+11,211,s.millBook.carrying()?"12 timber  /  8 funds":count(s.pack.food)+" food carried",16,0xf3c379,true);
}
template<class Art> void book(Art& a,const Story& s,const std::string& notice) {
    constexpr unsigned roadPine=0x142c2c, roadPaper=0xf3e6cc, roadGold=0xf3c379, roadWhite=0xfff8e9,
                       roadLeaf=0x28534b, roadRule=0xc5b391, roadRust=0x8a3821, roadSepia=0x755432, roadInk=0x1c3533;
    const auto& m=s.millBook;
    const auto n=[](int v){return std::to_string(v);};
    const bool home=west(s);
    const auto problem=milltrade::problem(m,s,home,s.occupied());
    const std::string need=s.officer?"Return to command first.":"";
    a.panel({146,68,1308,760},roadPine);
    a.block({146,68,1308,4},roadGold);
    a.line(195,97,605,"Mill Road",36,roadWhite,true);
    a.line(195,154,630,"MASSACHUSETTS     /     COMPANY ACCOUNT",16,roadGold,true);
    a.line(863,108,330,"Time held   /   "+where(s,true),18,roadWhite,true);
    a.button({1214,98,190,48},"Esc","Close");
    if(!s.officer) {
        a.button({405,98,192,48},"0","Ridge");
        a.button({620,98,215,48},"9","Mill farm");
    }
    a.block({146,201,1308,467},roadPaper);
    a.line(195,229,310,"Alder Brook",26,roadInk,true);
    a.line(630,229,398,n(s.count())+" in your company",22,roadLeaf,true);
    a.line(1112,229,309,"Mill Hollow",26,roadInk,true);
    a.block({206,302,1179,5},roadRule);
    const float here=206+float(1179*progress(s));
    a.block({206,302,here-206,5},roadLeaf);
    for(const float x:{206.f,345.f,442.f,1385.f})a.block({x-4,295,9,19},roadInk);
    a.block({here-8,290,16,28},roadRust);
    a.line(195,330,195,"Company yard",16,roadSepia,true);
    a.line(395,330,620,"Brook and camp     /     East through the woods",16,roadSepia);
    a.line(1112,330,298,"Ruth Bell's store",16,roadSepia,true);
    a.block({195,369,1209,2},roadRule);
    auto stock=[&](float x,int food,int timber,int funds){
        a.line(x,393,340,n(food)+" food",21,roadInk,true);
        a.line(x,431,340,n(timber)+" timber   /   "+n(funds)+" funds",18,roadInk);
    };
    stock(195,s.town.food,s.town.timber,s.town.funds);
    stock(1112,m.food,m.timber,m.funds);
    a.line(630,393,423,n(s.pack.food)+" food in the pack",21,roadInk,true);
    a.line(630,431,451,m.carrying()?"Aboard    12 timber and 8 funds":"Settled returns    "+n(m.returns),18,roadLeaf,true);
    a.block({195,475,1209,2},roadRule);
    a.line(195,499,1190,"Four food for twelve timber and eight funds",23,roadInk,true);
    a.prose(195,544,1200,"Ruth keeps the store. Gideon cuts timber, Mercy mills grain and Thomas hauls the load. Feed their households and bring the proceeds back to Alder Brook.",18,roadInk);
    a.line(195,613,1197,s.officer?"Walk to the store door with the company nearby. Return to command to send orders.":
        "Send a courier, watch your company arrive, then reopen this account with 8. Every trip takes about a minute.",17,roadSepia);
    a.line(195,691,1200,!notice.empty()?notice:!problem.empty()?problem:
        home?(m.carrying()?"Your return load can now go into the village stores.":"Use your town's food to fill the travel pack."):
        "Your company is here. Hand Ruth four food from the pack.",18,roadGold,true);
    a.button({195,747,249,50},"E","March to Mill Hollow",need);
    a.button({459,747,236,50},"H","March home",need);
    a.button({710,747,259,50},"F","Follow company",need);
    a.button({984,747,420,50},"Enter",home?(m.carrying()?"Unload timber and funds":"Pack food from town"):"Trade 4 food with Ruth",problem);
}
} // namespace rev::desk::road
