#include "Characters/SaddleMotion.h"
#include "Characters/AlliedPatrol.h"
#include "Characters/RoadCast.h"
#include <cassert>
#include <set>
#include <cstdio>
#include <vector>
using namespace rev;
static void geometry(){
  using namespace rev::cast;
  std::vector<unsigned> order;
  double maxSlip=0;
  int planted=0;
  for(double speed:{0.,3.25,6.25})for(int t=0;t<20*Hz;++t){
    std::vector<unsigned> keys;
    std::vector<draft::V> feet,grips;
    auto inspect=[&](const draft::Part& p){
      const auto d=p.b-p.a;
      assert(d.x*d.x+d.y*d.y+d.z*d.z>1.e-7 && p.width>0 && p.depth>0);
      for(auto v:{p.a,p.b})assert(v.x>-2. && v.x<1.8 && std::abs(v.y)<.6 && v.z>=-1.e-7 && v.z<2.36);
      keys.push_back((unsigned(p.shape)<<24)|p.rgb);
      if(p.rgb==0x312820)feet.push_back(p.a);
      if(p.width==.018)grips.push_back(p.b);
    };
    auto seat=courier::sample(t,speed,inspect);
    if(order.empty()) order=keys;
    assert(keys==order && feet.size()==4 && grips.size()==2*draft::ReinSegments);
    size_t i=0;
    for(auto hand:{seat.hands.left,seat.hands.right}) {
      auto delta=grips[(++i)*draft::ReinSegments-1]-seat.root-draft::V{hand.x,hand.y,hand.z};
      assert(std::hypot(delta.x,delta.y,delta.z)<1.e-6);
    }
    for(double side:{-1.,1.})for(int front=0;front<2;++front){
      bool canter=speed>4.5;
      const auto pace=canter?2.25:1.8;
      const auto a=courier::hoof(t*pace/Hz,speed/pace,side,front,canter);
      const auto b=courier::hoof((t+1)*pace/Hz,speed/pace,side,front,canter);
      if(speed>0 && a.z<=1.e-10 && b.z<=1.e-10){++planted;maxSlip=std::max(maxSlip,std::abs(b.x+speed/Hz-a.x));}
    }
  }
  std::printf("PASS courier mount: %zu parts; %d stance samples; max slip %.6fm\n",order.size(),planted,maxSlip);
  assert(maxSlip<.00001 && planted>300);
}

// Exercise the renderer's input rather than a copy of the movement formula.
// The company leaving town, the messenger and the relief use their roll IDs.
static void exercise(bool dispatch) {
    Story s;
    assert(s.commission(Story::Sawyer));
    bool moving=false,waiting=false,sent=false,battle=false,regrouped=false,wounded=false;
    int fires=0,replies=0;
    for(int step=0;step<150*Hz;++step) {
        s.Village::step();
        ranging::step(s.rangingPatrol,s);
        auto& message=s.courier;
        relief::step(message,s.rangingPatrol,s,false);
        auto& patrol=s.rangingPatrol;
        assert(ranging::visible(patrol) && !s.party.active && !s.onWatch);
        const auto line=cast::road::sample(s);
        assert(line.away==Story::Sawyer && line.find(Story::Sawyer));
        std::vector<cast::Figure> frame;
        cast::project(s,frame);
        cast::appendPatrols(s,frame,line.away);
        line.append(frame);
        std::set<int> scene;
        for(const auto& row:frame)assert(scene.insert(row.key).second);
        int horses=0,enemies=0;
        for(int j=0;j<line.count;++j) {
            const auto& row=line.ranks[j];
            assert(row.roaming && scene.count(row.key) && line.find(row.key)==&row && std::isfinite(row.yaw()));
            if(row.british()) {
                ++enemies;
                battle=true;
                replies+=row.flash>0;
            } else {
                const auto* member=s.find(row.key);
                assert(member && member->force==Story::Sawyer && member->health>0);
                const bool away=relief::away(message,row.key);
                const auto target=away?relief::position(message,row.key):ranging::position(patrol,row.key);
                assert(target.x==row.foot.x && target.y==row.foot.y);
                assert(row.mounted==(away && row.key==message.rider));
                if(row.mounted) {
                    assert(!row.raised && !row.flash);
                    ++horses;
                }
                wounded|=row.wounded;
                fires+=row.flash>0;
            }
        }
        assert(horses==int(relief::away(message,message.rider)));
        assert(enemies==skirmish::left(patrol.fight));
        for(int id:patrol.ids)assert(scene.count(id));
        if(message.phase==relief::Phase::Riding)moving=true;
        if(message.phase==relief::Phase::Waiting) {
            assert(horses==1 && !relief::speed(message));
            waiting=true;
            if(dispatch)assert(relief::answer(message,s,s.party,relief::Choice::Send));
        } else if(message.phase==relief::Phase::Dispatch) {
            for(int id:message.guards)assert(scene.count(id) && !line.find(id)->mounted);
            sent=true;
        }
        if(patrol.phase==ranging::Phase::Rest) {
            assert(!horses);
            regrouped=true;
            break;
        }
    }
    assert(moving && waiting && sent==dispatch && wounded && battle && regrouped && fires && replies);
    std::printf("PASS one figure per identity, dispatch=%d, muzzle flash samples %d/%d\n",int(dispatch),fires,replies);
}
int main() {
    geometry();
    exercise(false);
    exercise(true);
}
