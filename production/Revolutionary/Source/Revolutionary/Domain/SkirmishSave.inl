// Included inside rev::skirmish. Single-line, canonical, no locale dependence.
inline std::string save(const State& s) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"WATCH1 "<<int(s.outcome)<<' '<<s.round<<' '<<s.elapsed<<' '<<s.reload<<' '<<s.volleyReload
        <<' '<<s.loaded<<' '<<s.hits<<' '<<s.shots<<' '<<s.volleyShots<<' '<<s.wounded<<' '<<s.losses
        <<' '<<s.breaches<<' '<<s.flash<<' '<<s.hitFlash<<' '<<s.hurtFlash<<' '<<s.volleyFlash<<std::setprecision(17);
    for(const auto& e:s.enemies)
        out<<' '<<int(e.status)<<' '<<e.pos.x<<' '<<e.pos.y<<' '<<e.aim.x<<' '<<e.aim.y<<' '
           <<e.windup<<' '<<e.flash<<' '<<e.target<<' '<<e.cooldown<<' '<<e.fired;
    return out.str();
}

inline bool load(State& result,const Village& v,const std::string& bytes) {
    if(bytes.size()>4096)return false;
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    State s;int outcome=0;std::string tag;
    if(!(in>>tag>>outcome>>s.round>>s.elapsed>>s.reload>>s.volleyReload>>s.loaded
            >>s.hits>>s.shots>>s.volleyShots>>s.wounded>>s.losses>>s.breaches
            >>s.flash>>s.hitFlash>>s.hurtFlash>>s.volleyFlash) ||
        tag!="WATCH1" || outcome<0 || outcome>3)return false;
    if(!outcome) {
        if(bytes!=save(State{}))return false;
        result=State{};return true;
    }
    s.outcome=static_cast<Outcome>(outcome);
    const auto bounded=[](int n,int cap){return n>=0 && n<=cap;};
    if(s.round<1 || s.round>100000 || !bounded(s.elapsed,10000) ||
       !bounded(s.reload,Reload) || (s.reload && s.loaded) || !bounded(s.volleyReload,VolleyReload) ||
       !bounded(s.shots,1+s.elapsed/Reload) || !bounded(s.hits,s.shots) ||
       !bounded(s.volleyShots,6*(1+s.elapsed/VolleyReload)) || !bounded(s.wounded,36) ||
       !bounded(s.losses,s.wounded) || !bounded(s.breaches,BreachLimit) ||
       !bounded(s.flash,5) || !bounded(s.hitFlash,10) || !bounded(s.hurtFlash,12) ||
       !bounded(s.volleyFlash,7) || (s.active() && v.defense==Defense::Approaching))return false;
    int down=0,through=0,fired=0;
    for(int i=0;i<int(s.enemies.size());++i) {
        auto& e=s.enemies[i];int status=0;
        if(!(in>>status>>e.pos.x>>e.pos.y>>e.aim.x>>e.aim.y>>e.windup>>e.flash>>e.target>>e.cooldown>>e.fired)
           || !bounded(status,3) || (status==0)!=(i>=sizeFor(s.round)))return false;
        if(!status) {e=Enemy{};continue;}
        e.status=static_cast<Status>(status);
        if(!(e.pos.x>=Line && e.pos.x<=startX(i)) || std::abs(e.pos.y-lane(i,e.pos.x))>1.e-8 ||
           (e.pos.x==Line)!=(e.status==Status::Through) ||
           !bounded(e.windup,Windup+15) || !bounded(e.flash,6) || !bounded(e.cooldown,220) ||
           !bounded(e.fired,2) || (e.target && (!v.find(e.target) || std::abs(e.aim.x)>112. || std::abs(e.aim.y)>40.)) ||
           (!e.target && (e.aim.x || e.aim.y || e.windup || e.flash)) ||
           (e.windup && (e.cooldown || e.fired==2 || !inventory::nearby(e.aim,e.pos,27.))) ||
           (e.flash && !e.fired) || (!e.alive() && (e.cooldown || e.target)))return false;
        down+=e.status==Status::Down;
        through+=e.status==Status::Through;
        fired+=e.fired;
    }
    if(through!=s.breaches || s.hits>down || down>s.hits+s.volleyShots/3 || s.wounded>fired ||
       (s.outcome==Outcome::Breached)!=(through==BreachLimit) ||
       (s.outcome==Outcome::Held)!=(!left(s) && through<BreachLimit) || save(s)!=bytes)return false;
    result=s;return true;
}
