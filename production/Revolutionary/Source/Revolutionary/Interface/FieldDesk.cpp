#include "FieldDesk.h"
#include "FieldStatus.h"
#include "HomesteadPage.h"
#include "Domain/Company.h"
#include "Domain/Haul.h"
#include <algorithm>
#include <cstdlib>
#include <utility>

namespace rev::desk {
namespace {
using S=std::string;
using A=Act;
constexpr unsigned ink=0x14272c, panel=0x1c3338, cell=0x284449, highlight=0x3e6060,
    gold=0xf1c483, paper=0xfff6df, dim=0xc0d2ce, muted=0xaeb8b5, red=0xffad93,
    sea=0x94e0bf, dark=0x102125, rule=0x53675f;
S roleName(Role r){
    switch(r){
    case Role::Lieutenant: return "Lieutenant";
    case Role::Sergeant: return "Sergeant";
    case Role::General: return "General";
    default: return "Companion";
    }
}
S defenseName(Defense d){
    switch(d){
    case Defense::Approaching: return "Raid underway";
    case Defense::Won: return "Crossing held";
    case Defense::Lost: return "Defense lost";
    default: return "Village watch";
    }
}
S money(int f){return "\xc2\xa3"+number(f);}
S officer(const Village& v,Role r){
    auto* m=v.find(v.officerId(r));
    return m?m->name:"Vacant";
}
std::vector<int> roster(const Village& v){
    std::vector<int> r;
    for(const auto& p:v.people) if(!p.force && p.health>0) r.push_back(p.id);
    return r;
}
int indexOf(const std::vector<int>& a,int id){
    auto it=std::find(a.begin(),a.end(),id);
    return it==a.end()?0:static_cast<int>(it-a.begin());
}
bool run(Village& v,A a,int id){
    switch(a){
    case A::Priority: v.priority=(v.priority+1)%3; v.message="Priority updated for the next departure.";return true;
    case A::Reopen: v.blocked=false; v.message="Road reopened."; return true;
    case A::Farm: return v.build(Kind::Farm);
    case A::Lumber: return v.build(Kind::Lumber);
    case A::Workshop: return v.build(Kind::Workshop);
    case A::House: return v.build(Kind::House);
    case A::Local: return v.recruit(true);
    case A::Outside: return v.recruit(false);
    case A::Lieutenant: case A::Sergeant: return id>0 && v.control(id);
    case A::Return: return v.control(0);
    case A::Defend: return v.defend();
    case A::CrossingOrder: return v.order(Crossing);
    case A::Recall: return v.order(Depot);
    case A::Pause: v.paused=!v.paused; return true;
    case A::Slow: v.slow=!v.slow; return true;
    case A::PromoteLt: return v.appoint(id,Role::Lieutenant);
    case A::PromoteSgt: return v.appoint(id,Role::Sergeant);
    case A::Review: case A::Sign: return v.commission(id);
    case A::Harvest: return v.council(Policy::Harvest);
    case A::Levy: return v.council(Policy::Levy);
    case A::Relief: return v.council(Policy::Relief);
    case A::Fund:
        for(const auto& f:v.forces) if(f.leader==id) return v.fund(id,!f.funded);
        return false;
    default: return false;
    }
}
struct Quote {
    S reason, cost, signature, vacancies;
    std::vector<S> names;
};

S shortage(const Stock& t,const Stock& price){
    if(t.timber<price.timber)return "Short "+number(price.timber-t.timber)+" timber";
    if(t.funds<price.funds)return "Short "+money(price.funds-t.funds);
    if(t.food<price.food)return "Short "+number(price.food-t.food)+" food";
    if(t.arms<price.arms)return "Short "+number(price.arms-t.arms)+" arm";
    if(t.ammunition<price.ammunition)return "Short "+number(price.ammunition-t.ammunition)+" rounds";
    return {};
}
S priceText(Stock price){
    S text;
    auto add=[&](S s){if(!text.empty())text+="   /   "; text+=s;};
    if(price.funds)add((price.funds<0?"+":"")+money(std::abs(price.funds)));
    if(price.timber)add(number(price.timber)+" timber");
    if(price.food)add(number(price.food)+" food");
    if(price.arms)add(number(price.arms)+" arm");
    if(price.ammunition)add(number(price.ammunition)+" rounds");
    return text;
}
Quote quote(const Village& v,A a,int id=0){
    Quote q;
    if(a==A::Review){
        using Why=company::Refusal;
        const auto plan=company::preview(v,id);
        q.cost=priceText(company::Grant);
        switch(plan.reason){
            case Why::Away:q.reason="Return to Alder Brook first.";break;
            case Why::DefenseActive:q.reason="Wait for the defense to end.";break;
            case Why::Trust:q.reason="Requires "+number(company::MinTrust)+" loyalty";break;
            case Why::Size:q.reason="Needs six other volunteers";break;
            case Why::Stores:q.reason=shortage(v.town,company::Grant);break;
            case Why::None:break;
            default:q.reason="Unavailable for this member";break;
        }
        if(!plan.ready())return q;
        q.signature=number(v.count())+"|"+q.cost;
        for(int memberId:plan.ids){
            const auto* p=v.find(memberId);
            if(!p){q.reason="Record unavailable";q.signature.clear();return q;}
            q.signature+="|"+number(memberId)+":"+p->name+":"+roleName(p->role);
            if(memberId!=id)q.names.push_back(p->name);
            if(company::fieldOffice(p->role)){
                if(!q.vacancies.empty())q.vacancies+=" and ";
                q.vacancies+=roleName(p->role);
            }
        }
    } else if(a==A::PromoteLt||a==A::PromoteSgt){
        const auto* m=v.find(id);
        if(v.defense==Defense::Approaching)q.reason="Wait for the defense to end.";
        else if(!m||!company::personal(*m)||m->role!=Role::Companion)
            q.reason="Select a companion to appoint.";
    } else if(a==A::Lieutenant||a==A::Sergeant){
        if(!company::canPossess(v,id))q.reason="Appoint an officer in Company first.";
    } else if(a==A::Defend){
        if(v.away())q.reason="Bring the company home first.";
        else if(v.defense==Defense::Approaching)q.reason="Defense already underway.";
    } else if(a==A::Recall||a==A::CrossingOrder){
        if(!v.count())q.reason="Recruit volunteers first.";
    } else if(a>=A::Farm && a<=A::House){
        const Kind kinds[]={Kind::Farm,Kind::Lumber,Kind::Workshop,Kind::House};
        const auto plan=economy::plan(kinds[int(a)-int(A::Farm)]);
        const Stock cost{0,plan.timber,plan.funds};
        q.cost=priceText(cost);
        q.reason=v.buildings.size()+int(v.site.active())>=16?"No open lot":shortage(v.town,cost);
    } else if(a==A::Local||a==A::Outside){
        auto cost=economy::recruitPrice<Stock>(a==A::Local);
        q.cost=priceText(cost);
        if(v.away())q.reason="Return to Alder Brook first.";
        else if(v.count()>=BandCap)q.reason="Company full";
        else if(v.people.size()>=BattleTarget)q.reason="Roster full";
        else if(a==A::Local&&!v.workers())q.reason="No local workers";
        else if(v.army.food>haul::CampLimit.food-cost.food||v.army.ammunition>haul::CampLimit.ammunition-cost.ammunition)
            q.reason="Camp stores full";
        else q.reason=shortage(v.town,cost);
    } else if(a>=A::Harvest && a<=A::Relief){
        if(v.cooldown){q.reason="Council meets in "+seconds(v.cooldown);return q;}
        // This API exposes the net levy through council(). The upfront fee still gates it.
        Village trial=v;
        trial.message.clear();
        if(!run(trial,a,id)){
            q.reason=a==A::Levy && v.town.funds<10?"Need "+money(10)+" before collecting the levy":trial.message;
            return q;
        }
        int change=trial.support-v.support;
        q.cost=priceText({v.town.food-trial.town.food,0,v.town.funds-trial.town.funds})+"   /   "+
            (change>0?"+":"")+number(change)+" support";
        if(a==A::Levy)q.cost+="   /   "+money(10)+" upfront";
    }
    return q;
}
struct Sheet {
    Frame f;
    float mx,my;
    void rect(float x,float y,float w,float h,unsigned c){f.items.push_back({{x,y,w,h},c,{},0,false});}
    void card(float x,float y,float w,float h,unsigned c=ink){
        f.panels.push_back({x,y,w,h});
        rect(x,y,w,h,c);rect(x,y,w,2,gold);
    }
    void line(float x,float y,float w,S s,int size=16,unsigned color=paper,bool bold=false){
        if(!s.empty())f.items.push_back({{x,y,w,float(size+6)},color,s,size,bold});
    }
    void btn(float x,float y,float w,float h,S key,A act,S title,S detail={},S reason={},int id=0,bool active=false){
        Bounds box{x,y,w,h};f.buttons.push_back({box,key,act,id,reason});
        bool ok=reason.empty(),hover=box.has(mx,my);
        rect(x,y,w,h,active?gold:hover?highlight:ok?cell:panel);
        unsigned fg=active?dark:ok?paper:muted;
        unsigned accent=active?dark:ok?gold:red;
        if(!ok||hover)rect(x,y,3,h,ok?gold:detail.empty() && ((act>=A::Prev&&act<=A::Next) || (act>=A::ForcePrev&&act<=A::ForceNext))?rule:red);
        float k=key.empty()?0:key.size()==1?32:float(15+9*key.size());
        float ty=detail.empty()?y+(h-22)/2:y+5;
        if(k)line(x+11,ty+1,k-4,key,14,accent,true);
        line(x+10+k,ty,w-19-k,title,16,fg,true);
        if(!detail.empty())line(x+10+k,y+h-24,w-18-k,detail,14,active?dark:ok?dim:red);
    }
};
}
const Button* Frame::hit(float u,float v) const{
    for(const auto& b:buttons)if(b.box.has(u,v))return &b;
    return nullptr;
}
bool Frame::covered(float u,float v) const{
    for(auto r:panels)if(r.has(u,v))return true;
    return hit(u,v)!=nullptr;
}
Frame FieldDesk::paint(const Village& v,float mx,float my,bool chapter,bool roadHeld,bool showRoute,bool battle,bool visitCamp) const{
    Sheet s{{},mx,my};
    const S pace=v.paused?"Paused":v.slow?"Slow":"Live";
    auto timeButtons=[&](float x,float y){
        s.btn(x,y,156,42,"Space",A::Pause,v.paused?"Resume":"Pause",{}, {},0,v.paused);
        s.btn(x+164,y,134,42,"Z",A::Slow,v.slow?"Normal":"Slow",{}, {},0,v.slow);
    };
    if(v.officer && !book){
        auto* m=v.find(v.officer);
        if(battle){
            s.card(1244,726,332,152);
            s.line(1261,740,299,m?roleName(m->role)+" / "+m->name:"Officer unavailable",18,gold,true);
            s.line(1261,785,122,"Health "+number(m?m->health:0),16,paper,true);
            s.btn(1390,775,169,38,"Tab",A::Return,"Command");
            timeButtons(1261,823);
            return std::move(s.f);
        }
        s.card(26,784,510,90);
        s.line(44,796,330,m?roleName(m->role)+"   /   "+m->name:"Officer unavailable",19,gold,true);
        s.line(44,835,455,"Health "+number(m?m->health:0)+"    |    "+dispatch(v)+"    |    "+pace,16);
        s.btn(378,794,142,35,"Tab",A::Return,"Command");
        s.card(1244,764,332,110);
        s.line(1262,778,296,"Carried / "+number(v.pack.food)+" food, "+number(v.pack.ammunition)+" supplies",15);
        timeButtons(1261,816);
        return std::move(s.f);
    }
    auto active=roster(v);
    int pos=indexOf(active,person);
    auto* p=active.empty()?nullptr:v.find(active[pos]);
    const S strength=number(v.count())+" / "+number(BandCap);
    if(reviewing()){
        auto q=quote(v,A::Review,person);
        bool changed=q.signature!=signature;
        s.card(402,170,796,556);
        s.line(442,199,700,"COMPANY   /   LETTER OF COMMISSION",16,gold,true);
        s.line(442,240,720,p?"Commission "+p->name+"?":"Record changed",30,paper,true);
        s.line(442,302,700,"Seven people leave your command. The general chooses their own orders.",18);
        s.line(442,338,700,"Company   "+number(v.count())+"  ->  "+number(v.count()-7)+"      |      Village pays   "+q.cost,17,gold,true);
        s.line(442,391,700,"VOLUNTEERS LEAVING WITH THE GENERAL",15,dim,true);
        for(int i=0;i<int(q.names.size());++i)s.line(442+352*(i%2),428+34*(i/2),330,q.names[i],18);
        s.line(442,545,710,changed?"Terms have changed. Cancel and review again.":
            "Recruiting starts funded. Each hire costs "+money(12)+", 2 food, 1 arm and 6 rounds.",17,changed?red:dim);
        s.line(442,579,708,!q.vacancies.empty()?"Vacant after signing   /   "+q.vacancies:"Local volunteers stay out of the workforce.",16,red);
        s.btn(442,639,240,52,"Esc",A::Cancel,"Cancel");
        s.btn(740,639,416,52,"Enter",A::Sign,"Sign commission",{},changed?"Review again":"",person,!changed);
        return std::move(s.f);
    }
    s.card(24,20,1552,82);
    s.line(46,32,222,book?"COUNCIL":"REVOLUTIONARY",17,gold,true);
    s.line(46,62,230,book?"Clock held":pace+"    /    "+defenseName(v.defense),15,dim);
    int i=0;
    auto stat=[&](S name,S value){
        float x=282+143*i++;
        s.rect(x-16,37,1,47,rule);s.line(x,33,122,name,14,dim,true);
        s.line(x,54,120,value,23,paper,true);
    };
    stat("FOOD",number(v.town.food));stat("TIMBER",number(v.town.timber));
    stat("TREASURY",money(v.town.funds));stat("ARMS",number(v.town.arms));
    stat("ROUNDS",number(v.town.ammunition));stat("ASSIGNED",number(v.workers()-v.idleWorkers())+" / "+number(v.workers()));
    stat("COMPANY",strength);
    s.btn(1292,37,264,48,"P",A::Book,book?"Return to village":"Company & council",{}, {},0,true);
    if(battle && !book){
        // The widget owns F at (1446,140). Keep the heading clear of its hit target.
        s.card(1244,125,332,585);
        s.line(1261,146,176,"Field command",21,paper,true);
        s.btn(1261,192,298,40,"C",A::CrossingOrder,"Move to crossing",{},quote(v,A::CrossingOrder).reason);
        s.btn(1261,240,298,40,"H",A::Recall,"Return to depot",{},quote(v,A::Recall).reason);
        s.line(1261,295,298,"Wagon  /  "+(roadHeld?S("Held for defense"):route(v)),16,sea,true);
        s.line(1261,322,298,"Cargo  /  "+number(v.cargo.food)+" food, "+number(v.cargo.ammunition)+" supplies",15,dim);
        s.btn(1261,354,298,40,"V",A::Priority,S("Priority  /  ")+(v.priority==1?"Army":v.priority==2?"Reserve":"Balanced"));
        s.btn(1261,402,298,40,"X",A::Reopen,roadHeld?"View petition":v.blocked?"Reopen road":"Suspend route");
        s.line(1261,458,298,"Village works    /    "+number(int(v.buildings.size()))+" plots",17,gold,true);
        const A actions[]={A::Farm,A::Lumber,A::Workshop,A::House,A::Local,A::Outside};
        const char* labels[]={"Farm","Lumber","Workshop","House","Local","Outside"};
        const char* keys[]={"1","2","3","4","R","T"};
        S price="Hover for costs  /  R or T recruits";
        for(int n=0;n<6;++n){
            if(actions[n]==A::House) {
                const auto why=v.site.active()?"":"Wait for the defense to end.";
                s.btn(1261+(n%2)*153,492+(n/2)*46,145,39,"4",A::House,v.site.active()?"Find site":"House",{},why);
                if(s.f.buttons.back().box.has(mx,my))price=v.site.active()?"Building paused during defense.":why;
                continue;
            }
            const auto q=quote(v,actions[n]);
            s.btn(1261+(n%2)*153,492+(n/2)*46,145,39,keys[n],actions[n],labels[n],{},q.reason);
            if(s.f.buttons.back().box.has(mx,my))price=q.reason.empty()?q.cost:q.reason;
        }
        s.line(1261,635,298,price,14,dim);
        s.btn(1261,660,298,38,"B",A::Defend,"Raid underway",{},quote(v,A::Defend).reason);
        s.card(1244,726,332,152);
        for(int n=0;n<2;++n){
            const Role role=n?Role::Sergeant:Role::Lieutenant;
            const A action=n?A::Sergeant:A::Lieutenant;
            const int id=v.officerId(role);
            s.btn(1261,737+n*42,298,36,n?"Q":"Tab",action,(n?"Sgt.  ":"Lt.  ")+officer(v,role),{},quote(v,action,id).reason,id);
        }
        timeButtons(1261,823);
        return std::move(s.f);
    }
    if(!book){
        const bool building=v.site.active();
        s.card(24,128,354,510);
        s.line(44,147,163,"Village works",22,paper,true);
        s.line(44,185,318,number(int(v.buildings.size()))+(building?" buildings   /   1 under way":" buildings   /   Next open lot"),16,dim);
        auto build=[&](int row,A a,S title){
            auto q=quote(v,a);
            s.btn(42,building?213+42*row:226+52*row,318,building?36:45,number(row+1),a,
                  title+"     "+(q.reason.empty()?q.cost:q.reason),{},q.reason);
        };
        build(0,A::Farm,"Farm");
        if(building && v.site.kind==Kind::Lumber)
            s.btn(42,255,318,36,"2",A::Lumber,"Find timber yard");
        else build(1,A::Lumber,"Place timber yard");
        build(2,A::Workshop,"Workshop");
        if(building) {
            s.btn(42,339,318,38,"4",A::House,"Find site   /   "+
                  (home::cargo(v.site)?number(home::cargo(v.site))+" timber on cart":
                                       number(home::material(v.site))+" timber on site"));
            s.line(44,386,310,homestead::stage(v)+"   /   "+homestead::remaining(v)+" left",17,gold,true);
            s.rect(44,415,312,5,dark);
            if(v.site.elapsed)s.rect(44,415,312.f*v.site.elapsed/home::duration(v.site),5,gold);
            s.line(44,428,314,homestead::builders(v),15,paper,true);
            s.line(44,455,318,"RECRUIT ONE",14,gold,true);
        } else {
            build(3,A::House,"Place house");
            s.line(44,450,318,"RECRUIT ONE",15,gold,true);
        }
        auto hire=[&](float y,S key,A a,S label){
            auto q=quote(v,a);
            s.btn(42,y,318,60,key,a,label,q.reason.empty()?q.cost:q.reason,q.reason);
        };
        hire(483,"R",A::Local,"Local   /   -1 worker");
        hire(552,"T",A::Outside,"Outside volunteer");
        s.card(24,662,354,144);
        s.line(44,679,310,"FIELD OFFICERS",15,gold,true);
        for(int n=0;n<2;++n){
            Role r=n?Role::Sergeant:Role::Lieutenant;
            A a=n?A::Sergeant:A::Lieutenant;
            int id=v.officerId(r);
            s.btn(42,710+n*44,318,38,n?"Q":"Tab",a,(n?"Sgt.  ":"Lt.  ")+officer(v,r),{},quote(v,a,id).reason,id);
        }
        s.card(1244,128,332,visitCamp?506:(v.blocked||chapter||showRoute)?424:374);
        s.line(1262,146,296,"Field command",24,paper,true);
        s.line(1262,190,296,dispatch(v),18,sea,true);
        s.line(1262,226,296,"Camp   /   "+number(v.army.food)+" food   "+number(v.army.ammunition)+" rounds",16,dim);
        s.line(1262,260,296,"Wagon   /   "+(roadHeld?S("Held for petition"):route(v)),16,(roadHeld||v.blocked)?red:dim);
        s.line(1262,291,296,"Cargo   /   "+number(v.cargo.food)+" food   "+number(v.cargo.ammunition)+" rounds",16,dim);
        s.btn(1261,332,298,44,"C",A::CrossingOrder,"Move to crossing",{},quote(v,A::CrossingOrder).reason);
        s.btn(1261,385,298,44,"H",A::Recall,"Return to depot",{},quote(v,A::Recall).reason);
        s.btn(1261,438,298,44,"V",A::Priority,S("Priority   /   ")+(v.priority==1?"Army":v.priority==2?"Reserve":"Balanced"));
        if(v.blocked||chapter||showRoute)s.btn(1261,491,298,44,"X",A::Reopen,roadHeld?"View petition":v.blocked?"Reopen road":"Suspend route");
        if(visitCamp){
            s.btn(1261,544,298,44,"M",A::Chapter,"Visit camp",{},quote(v,A::CrossingOrder).reason);
            s.line(1262,598,296,"Carried   /   "+number(v.pack.food)+" food   "+number(v.pack.ammunition)+" rounds",16,dim);
        }
        s.card(1244,678,332,128);
        if(v.defense==Defense::Approaching){
            s.card(1244,572,332,90);
            s.line(1262,585,296,"Defense ends in "+seconds(std::max(0,45*Hz-v.raid)),17,gold,true);
            s.line(1262,618,296,number(v.pressure)+" of 60 points",16,paper,true);
            s.rect(1262,649,294,4,rule);
            s.rect(1262,649,294*std::min(60,v.pressure)/60.f,4,sea);
        }
        s.btn(1261,694,298,42,"B",A::Defend,v.defense==Defense::Approaching?"Raid underway":"Start village defense",{},quote(v,A::Defend).reason);
        timeButtons(1261,747);
    }else{
        s.card(24,128,408,678);
        s.line(44,148,350,"Personal company",25,paper,true);
        s.line(44,193,350,"Up / Down    Select a record",15,dim);
        constexpr int page=10;
        for(int n=0;n<page;++n){
            int j=pos/page*page+n;
            if(j>=int(active.size()))break;
            auto* m=v.find(active[j]);
            s.btn(42,232+n*49,372,43,"",A::Select,m->name+"   /   "+roleName(m->role),{}, {},m->id,j==pos);
        }
        s.btn(42,744,181,42,"PgUp",A::Prev,"Previous",{},pos<page?"First page":"");
        s.btn(232,744,182,42,"PgDn",A::Next,"Next",{},(pos/page+1)*page>=int(active.size())?"Last page":"");
        s.card(452,128,576,678);
        s.line(478,152,518,"SERVICE RECORD",15,gold,true);
        if(p){
            s.line(478,191,520,p->name,30,paper,true);
            s.line(478,247,520,roleName(p->role)+"    /    "+p->trade+"    /    "+p->trait,18,dim);
            s.line(478,287,520,p->relation+"    /    "+(p->local?"Local":"Outside"),17,dim);
            s.line(478,339,520,"Health  "+number(p->health)+"      Loyalty  "+number(p->loyalty),20,sea,true);
            if(!p->history.empty())s.line(478,388,520,p->history.back(),16);
            s.rect(478,446,522,1,rule);
            s.line(478,467,520,"APPOINT IN PLACE OF",15,gold,true);
            for(int n=0;n<2;++n){
                auto a=n?A::PromoteSgt:A::PromoteLt;
                auto r=n?Role::Sergeant:Role::Lieutenant;
                s.btn(478+266*n,505,254,65,n?"G":"L",a,roleName(r),officer(v,r),quote(v,a,p->id).reason,p->id);
            }
            auto q=quote(v,A::Review,p->id);
            s.line(478,609,520,"INDEPENDENT COMMAND",15,gold,true);
            s.line(478,645,520,"This member and six volunteers leave your command.",17,dim);
            if(chapter)s.btn(478,693,520,70,"I",A::Chapter,"View petitions","Settle the last petition to commission a general.");
            else s.btn(478,693,520,70,"I",A::Review,"Review commission",q.reason.empty()?q.cost:q.reason,q.reason,p->id);
        }else s.line(478,214,520,"Recruit volunteers in the village.",20);
        s.card(1048,128,528,678);
        s.line(1072,148,475,"Council   /   "+number(v.support)+" support",24,paper,true);
        s.line(1072,193,470,v.cooldown?"Next meeting in "+seconds(v.cooldown)+" of village time":"Choose one policy",16,v.cooldown?red:dim);
        auto policy=[&](int n,A a,S label){
            auto q=quote(v,a);
            s.btn(1072,235+n*76,480,66,number(n+1),a,label,q.reason.empty()?q.cost:q.reason,q.reason);
        };
        policy(0,A::Harvest,"Protect the harvest");policy(1,A::Levy,"War levy");policy(2,A::Relief,"Relief");
        s.rect(1072,481,480,1,rule);
        s.line(1072,503,460,"INDEPENDENT GENERALS",15,gold,true);
        if(v.forces.empty()){
            s.line(1072,554,460,"No commissions signed.",19);
            s.line(1072,597,460,"Generals choose their own objectives.",17,dim);
        }else{
            std::vector<int> ids; for(auto& f:v.forces)ids.push_back(f.leader);
            int j=indexOf(ids,leader);
            const auto& f=v.forces[j];auto* m=v.find(f.strategy.leader);
            int people=0; for(const auto& u:v.people)if(u.force==f.leader && u.health>0)++people;
            s.line(1072,541,470,(m && m->health?m->name:people?"Succession pending":"No survivors")+"   /   "+number(people)+" people",20,paper,true);
            s.line(1072,578,465,f.objective.empty()?"Awaiting report":f.objective,16,sea);
            s.line(1072,607,465,number(f.stores.food)+" food    /    "+number(f.stores.ammunition)+" rounds",16,dim);
            s.btn(1072,643,480,66,"U",A::Fund,f.funded?"Suspend recruiting funds":"Resume recruiting funds","Per hire   /   "+money(12)+"   /   2 food   /   1 arm   /   6 rounds", {},f.leader);
            s.btn(1072,733,160,45,"Left",A::ForcePrev,"Prior",{},j?"":"First general");
            s.line(1254,744,105,number(j+1)+" of "+number(int(ids.size())),16,dim);
            s.btn(1384,733,168,45,"Right",A::ForceNext,"Next",{},j+1<int(ids.size())?"":"Last general");
        }
    }
    const auto* hover=s.f.hit(mx,my);
    S hint=hover&&!hover->reason.empty()?hover->reason:feedback.empty()?v.message:feedback;
    s.card(24,830,1552,48,panel);
    s.line(44,844,172,book?"COUNCIL":"DISPATCH",15,gold,true);
    s.line(216,842,1320,hint.empty()?(book?"Review terms before signing. Esc returns to the village.":"Build on an open lot or recruit a volunteer."):hint,17,hover&&!hover->reason.empty()?red:paper);
    return std::move(s.f);
}
void FieldDesk::press(Village& v,const Button& b){
    feedback=b.reason;
    if(!feedback.empty())return;
    switch(b.act){
    case A::Book:
        if(!book && v.officer && !v.control(0))return;
        book=!book;if(book)feedback="Time is held. Select a companion to review appointments or a commission.";
        if(book){auto ids=roster(v);if(!ids.empty())person=ids[indexOf(ids,person)];}
        return;
    case A::Select: person=b.id;return;
    case A::Prev: case A::Next:{
        auto ids=roster(v);
        if(!ids.empty())person=ids[std::clamp(indexOf(ids,person)+(b.act==A::Prev?-10:10),0,int(ids.size())-1)];
        return;
    }
    case A::ForcePrev: case A::ForceNext:{
        std::vector<int> ids;for(const auto& f:v.forces)ids.push_back(f.leader);
        if(!ids.empty())leader=ids[std::clamp(indexOf(ids,leader)+(b.act==A::ForcePrev?-1:1),0,int(ids.size())-1)];
        return;
    }
    case A::Review: person=b.id; signature=quote(v,A::Review,b.id).signature;return;
    case A::Cancel: signature.clear();return;
    case A::Sign:
        if(signature.empty() || signature!=quote(v,A::Review,b.id).signature)return;
        signature.clear();
        if(run(v,b.act,b.id)){
            leader=b.id;
            auto ids=roster(v);
            person=ids.empty()?0:ids.front();
        }
        return;
    default:run(v,b.act,b.id);return;
    }
}
bool FieldDesk::key(Village& v,const S& token){
    if(token.empty())return false;
    if(book && !reviewing() && (token=="Up"||token=="Down")){
        auto ids=roster(v);
        if(!ids.empty())person=ids[std::clamp(indexOf(ids,person)+(token=="Up"?-1:1),0,int(ids.size())-1)];
        feedback.clear();
        return true;
    }
    if(!reviewing() && ((token=="Esc"&&book)||(!book&&token=="P"))){
        press(v,{{},token,A::Book,0,{}});return true;
    }
    if(!book && token=="Esc" && v.officer)return v.control(0);
    auto frame=paint(v);
    for(const auto& b:frame.buttons)if(b.key==token){press(v,b);return true;}
    return book;
}
bool FieldDesk::click(Village& v,float x,float y){
    auto frame=paint(v);
    if(auto* b=frame.hit(x,y)){press(v,*b);return true;}
    return book||frame.covered(x,y);
}
}

