#include "Domain/Story.h"
#include "Interface/StoryJournal.h"
#include "Interface/WorkBook.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

static long long milli(int whole,int fraction) { return 1000LL*whole+fraction; }
static bool same(const Stock& a,const Stock& b) {
    return a.food==b.food && a.timber==b.timber && a.funds==b.funds &&
           a.arms==b.arms && a.ammunition==b.ammunition;
}
static long long food(const Story& s) {
    long long total=s.town.food+s.army.food+s.pack.food+s.cargo.food+s.recovery.camp.food;
    for(const auto& force:s.forces)total+=force.stores.food;
    return total;
}
static long long supplies(const Story& s) {
    long long total=s.town.ammunition+s.army.ammunition+s.pack.ammunition+
                    s.cargo.ammunition+s.recovery.camp.ammunition;
    for(const auto& force:s.forces)total+=force.stores.ammunition;
    return total;
}
static void roundtrip(Story& s) {
    const auto bytes=s.save();
    CHECK(!bytes.empty());
    Story copy;
    CHECK(copy.load(bytes));
    CHECK(copy.save()==bytes);
    CHECK(copy.fare()==s.fare() && copy.jonasLot()==s.jonasLot());
    for(int i=0;i<int(s.buildings.size());++i)CHECK(copy.fareBonus(i)==s.fareBonus(i));
    disk::StoryCodec codec;
    Story journal;
    CHECK(codec.decode(codec.encode(s),journal)==disk::Status::Valid);
    CHECK(journal.save()==bytes);
    auto corrupt=bytes;
    corrupt[corrupt.size()/2]^=1;
    CHECK(!copy.load(corrupt) && copy.save()==bytes);
    s=std::move(copy);
}
static Story beforeFare() {
    Story s;
    CHECK(s.fare()==0 && s.jonasLot()==0 && s.civilianName(3)=="Jonas Fiske");
    CHECK(s.build(Kind::Farm));
    CHECK(s.choose(0,0));
    CHECK(s.recruit(false));
    CHECK(s.choose(1,0));
    CHECK(s.page==2 && s.fare()==0);
    return s;
}
static Story paid(int option) {
    Story s=beforeFare();
    const auto old=s.town;
    const auto cargo=s.cargo,army=s.army,pack=s.pack;
    const auto loyalty=s.find(8)->loyalty;
    const auto events=s.find(8)->history.size();
    CHECK(s.choose(2,option));
    CHECK(s.fare()==option+1);
    CHECK(s.town.food==old.food-(option?16:0));
    CHECK(s.town.funds==old.funds-(option?0:16));
    CHECK(s.town.timber==old.timber && s.town.arms==old.arms && s.town.ammunition==old.ammunition);
    CHECK(same(cargo,s.cargo) && same(army,s.army) && same(pack,s.pack));
    CHECK(s.find(8)->loyalty==loyalty+(option?-5:5));
    CHECK(s.find(8)->history.size()==events+1);
    CHECK(s.fareBonus(0)==0 && s.fareBonus(-1)==0 && s.fareBonus(99)==0);
    const auto saved=s.save();
    CHECK(!s.choose(2,option) && !s.choose(2,1-option) && s.save()==saved);
    roundtrip(s);
    return s;
}
static void delivered(Story& s) {
    CHECK(s.trips==0 && s.wagon==0);
    s.step(haul::Leg-1);
    CHECK(s.trips==1 && s.wagon==haul::Leg-1 && s.cargo.food>0);
    CHECK(s.fareBonus(s.jonasLot())==0);
    roundtrip(s);
    s.step();
    CHECK(s.wagon==haul::Leg && s.cargo.food==0 && s.cargo.ammunition==0);
}
static void moveToLumber(Story& s) {
    CHECK(s.jonasLot()==0 && s.workerAt(0,2)==3);
    CHECK(s.setStaffing(2,3));
    CHECK(s.setStaffing(0,2));
    CHECK(s.nextVolunteer()==3 && s.jonasLot()==-1);
    CHECK(s.setStaffing(2,4));
    CHECK(s.jonasLot()==2 && s.workerAt(2,3)==3);
}
static void forecastSecond(Story& s) {
    CHECK(!s.occupied());
    s.blocked=true;
    const auto f=desk::jobs::forecast(s);
    const auto old=s.town;
    const auto oldCarry=s.carry;
    const auto cargo=s.cargo,army=s.army;
    s.step(Hz-s.ticks%Hz);
    CHECK(milli(s.town.food,s.carry.food)==std::max(0LL,milli(old.food,oldCarry.food)+f.food));
    CHECK(milli(s.town.timber,s.carry.timber)==milli(old.timber,oldCarry.timber)+f.timber);
    CHECK(milli(s.town.funds,s.carry.funds)==milli(old.funds,oldCarry.funds)+f.funds);
    CHECK(same(cargo,s.cargo) && same(army,s.army));
}
static Story departure(int option) {
    Story s=paid(option);
    delivered(s);
    CHECK(s.choose(3,1));
    CHECK(s.order(Crossing) && s.defend());
    s.step(45*Hz);
    CHECK(s.defense==Defense::Won);
    CHECK(s.choose(4,0) && s.page==5);
    return s;
}
static Story commissioned(int option,int leader,int loyalty) {
    Story s=departure(option);
    s.people[leader-1].loyalty=loyalty;
    const int count=s.count(),workers=s.workers(),funds=s.town.funds;
    const auto totalFood=food(s),totalSupplies=supplies(s);
    CHECK(s.choose(5,0,leader));
    CHECK(s.page==6 && s.leader==leader && s.find(leader)->force==leader);
    CHECK(s.count()==count-7 && s.workers()==workers);
    CHECK(s.town.funds==funds-57 && food(s)==totalFood && supplies(s)==totalSupplies);
    CHECK(s.forces.size()==1);
    const auto once=s.save();
    CHECK(!s.choose(5,0,leader) && !s.commission(leader) && s.save()==once);
    roundtrip(s);
    return s;
}
static void answer(int option,int leader,int loyalty,int reply) {
    Story s=commissioned(option,leader,loyalty);
    CHECK(s.roadTrust(leader)==(option && leader==8?85:60));
    const auto totalFood=food(s),totalSupplies=supplies(s);
    const int funds=s.town.funds,people=int(s.people.size());
    const auto labor=s.laborOrder;
    CHECK(s.reply==0 && s.letter() && s.reply==reply);
    CHECK(food(s)==totalFood && supplies(s)==totalSupplies && s.town.funds==funds);
    CHECK(int(s.people.size())==people && s.laborOrder==labor);
    CHECK(s.forces[0].strategy.petition==generals::Petition::ProtectRoute);
    CHECK(s.forces[0].strategy.lastSerial>0);
    if(reply==2)CHECK(s.forces[0].strategy.commitment==generals::AgreementSeconds);
    else CHECK(s.forces[0].strategy.commitment==0);
    const auto once=s.save();
    CHECK(!s.letter() && s.save()==once);
    roundtrip(s);
    CHECK(!s.letter() && s.save()==once);
    Story twin;
    CHECK(twin.load(once));
    s.step(2*Hz);twin.step(2*Hz);
    CHECK(s.save()==twin.save());
    roundtrip(s);
}

// At a shared tick the village produces before the cart unloads. An earlier
// arrival in the same second changes the forecast, but never the current bonus.
static void forecastAtGate(int branch,int offset) {
    auto s=paid(branch);
    if(branch)moveToLumber(s);
    s.toggleRoute();
    s.step(offset);
    s.toggleRoute();
    s.step(haul::Leg-1);
    CHECK(s.wagon==haul::Leg-1 && s.cargo.food>0 && s.trips==1);
    roundtrip(s);
    const int lot=s.jonasLot(),remaining=Hz-s.ticks%Hz;
    CHECK(lot>=0 && !s.fareDelivered() && s.fareBonus(lot)==0);
    const auto unchanged=s.save();
    const auto next=desk::jobs::forecast(s);
    CHECK(s.save()==unchanged);
    const int bonus=offset==0?0:(branch?40:50);
    const int hands=s.handsAt(lot);
    CHECK(branch?next.lots[lot].timber==120LL*hands+bonus:
                 next.lots[lot].food==220LL*hands+bonus);
    Story stopped=s;
    stopped.toggleRoute();
    CHECK(stopped.blocked);
    forecastSecond(stopped);
    CHECK(stopped.wagon==haul::Leg-1 && !stopped.fareDelivered());
    const auto foodBefore=milli(s.town.food,s.carry.food);
    const auto woodBefore=milli(s.town.timber,s.carry.timber);
    s.step(remaining);
    CHECK(s.ticks%Hz==0 && s.wagon==haul::Leg && s.fareDelivered());
    CHECK(milli(s.town.food,s.carry.food)-foodBefore==next.food);
    CHECK(milli(s.town.timber,s.carry.timber)-woodBefore==next.timber);
    CHECK(s.fareBonus(lot)==(branch?40:50));
    forecastSecond(s);
}

static void replayedRequest() {
    Story s=commissioned(0,Story::Sawyer,90);
    CHECK(s.letter() && s.reply==2);
    const auto serial=s.forces[0].strategy.lastSerial;
    CHECK(serial>0);
    // Repack the altered chapter with a valid checksum, leaving the original
    // strategy journal intact. This must fail on content, not damaged bytes.
    auto body=disk::unpack(s.saveLegacy()).body;
    const auto end=body.find('\n');
    CHECK(end!=std::string::npos && end>0 && body[end-1]=='2');
    body[end-1]='0';
    const auto invalid=disk::pack(1,body);
    CHECK(disk::unpack(invalid).status==disk::Status::Valid);
    const auto good=s.save();
    CHECK(!s.load(invalid) && s.save()==good);
    s.reply=0;
    s.answer.clear();
    const auto village=s.Village::save();
    CHECK(!s.letter() && !s.reply && s.answer.empty());
    CHECK(s.forces[0].strategy.lastSerial==serial && s.Village::save()==village);
}

static void successorAnswer(int branch,int loyalty,int expected) {
    auto s=commissioned(branch,Story::Sawyer,90);
    CHECK(company::setHealth(s,Story::Sawyer,0));
    CHECK(!s.letter());
    s.step(Hz);
    const int successor=s.roadLeader();
    CHECK(successor>0 && successor!=Story::Sawyer && s.leader==Story::Sawyer);
    s.people[successor-1].loyalty=loyalty;
    roundtrip(s);
    CHECK(s.roadLeader()==successor && s.roadTrust(successor)==generals::Trust);
    CHECK(s.letter() && s.reply==expected && !s.answer.empty());
    const auto response=s.answer;
    CHECK(response.find("my family")==std::string::npos);
    CHECK(response.find("my daughter")==std::string::npos);
    roundtrip(s);
    CHECK(s.roadLeader()==successor && s.answer==response && s.reply==expected);
    CHECK(!s.letter() && s.forces[0].strategy.lastSerial==1);
}

int main() {
    for(int branch:{0,1})for(int offset=0;offset<Hz;++offset)forecastAtGate(branch,offset);
    replayedRequest();
    successorAnswer(0,72,2);
    successorAnswer(1,72,2);
    successorAnswer(1,55,3);
    for(int branch=0;branch<2;++branch) {
        Story s=paid(branch);
        // An interrupted first outbound load does not unlock the household output.
        s.step(7*Hz);
        CHECK(s.wagon==7*Hz && s.cargo.food>0);
        const auto cargo=s.cargo;
        s.toggleRoute();CHECK(s.blocked);
        s.step(2*Hz);
        CHECK(s.wagon==7*Hz && same(cargo,s.cargo) && s.fareBonus(0)==0);
        roundtrip(s);
        s.toggleRoute();CHECK(!s.blocked);
        s.step(haul::Leg-s.wagon);
        CHECK(s.wagon==haul::Leg && s.cargo.food==0);
        CHECK(s.fareBonus(0)==(branch?0:50));
        const auto f=desk::jobs::forecast(s);
        CHECK(f.lots[0].food==220LL*s.handsAt(0)+(branch?0:50));
        const auto saved=s.save();
        s.paused=true;
        const auto paused=s.save();
        s.step(12*Hz);
        CHECK(s.save()==paused);
        CHECK(s.load(saved));
        forecastSecond(s);
        roundtrip(s);

        moveToLumber(s);
        CHECK(s.fareBonus(0)==0 && s.fareBonus(2)==(branch?40:0));
        CHECK(desk::jobs::forecast(s).lots[2].timber==120LL*s.handsAt(2)+(branch?40:0));
        forecastSecond(s);
        roundtrip(s);
        CHECK(s.setStaffing(2,3) && s.jonasLot()==-1);
        for(int i=0;i<int(s.buildings.size());++i)CHECK(s.fareBonus(i)==0);
        CHECK(s.setStaffing(0,3) && s.jonasLot()==0 && s.workerAt(0,2)==3);
        CHECK(s.fareBonus(0)==(branch?0:50));

        // His actual assigned job follows the ID, including the newly built farm.
        CHECK(s.setStaffing(6,2) && s.setStaffing(0,2));
        CHECK(s.nextVolunteer()==3 && s.setStaffing(6,3));
        CHECK(s.jonasLot()==6 && s.fareBonus(6)==(branch?0:50) && s.fareBonus(0)==0);
        roundtrip(s);
        CHECK(s.setStaffing(3,3) && s.setStaffing(6,2));
        CHECK(s.setStaffing(3,4) && s.jonasLot()==3);
        CHECK(s.fareBonus(3)==0);
        forecastSecond(s);

        // Releasing and recruiting Jonas keeps him mobilized and removes the bonus.
        CHECK(s.setStaffing(3,3) && s.nextVolunteer()==3);
        const int workers=s.workers();
        CHECK(s.recruit(true));
        CHECK(s.people.back().name=="Jonas Fiske" && s.workers()==workers-1);
        CHECK(s.jonasLot()==-1);
        for(int i=0;i<int(s.buildings.size());++i)CHECK(s.fareBonus(i)==0);
        roundtrip(s);
        CHECK(s.build(Kind::House) && s.jonasLot()==-1);
        roundtrip(s);

        Story journey=paid(branch);
        delivered(journey);
        CHECK(journey.choose(3,1));
        journey.step(haul::Leg);
        CHECK(journey.wagon==0 && journey.trips==1);
        CHECK(journey.fareBonus(0)==(branch?0:50));
        journey.step();
        CHECK(journey.trips==2 && journey.wagon==1);
        CHECK(journey.fareBonus(0)==(branch?0:50));
        roundtrip(journey);

        // Occupation keeps the assignment for return, but cannot produce remotely.
        Story occupied=paid(branch);
        delivered(occupied);
        if(branch)moveToLumber(occupied);
        const int lot=occupied.jonasLot();
        CHECK(occupied.choose(3,1));
        occupied.enableRecovery();
        CHECK(occupied.defend() && occupied.retreat(true));
        CHECK(occupied.occupied() && occupied.jonasLot()==lot && occupied.fareBonus(lot)==0);
        const auto town=occupied.town,cargoBefore=occupied.cargo;
        CHECK(!occupied.setStaffing(lot,0) && !occupied.commission(8));
        occupied.step(3*Hz);
        CHECK(same(town,occupied.town) && same(cargoBefore,occupied.cargo));
        CHECK(desk::jobs::forecast(occupied).lots[lot].food==0 &&
              desk::jobs::forecast(occupied).lots[lot].timber==0);
        roundtrip(occupied);
        for(int event=0;event<4;++event) {
            CHECK(occupied.chooseRecovery(event,0));
            CHECK(!occupied.chooseRecovery(event,0));
        }
        CHECK(occupied.startReturn());
        occupied.people[0].pos=Crossing;
        CHECK(occupied.control(1));
        occupied.step(6*Hz);
        CHECK(occupied.recovery.returnTicks==6*Hz && occupied.fareBonus(lot)==0);
        roundtrip(occupied);
        occupied.step(6*Hz);
        CHECK(occupied.recovery.recovered && !occupied.occupied());
        CHECK(occupied.fare()==branch+1 && occupied.jonasLot()==lot);
        CHECK(occupied.fareBonus(lot)==(branch?40:50));
        const auto returned=occupied.save();
        CHECK(!occupied.startReturn() && occupied.save()==returned);
        forecastSecond(occupied);
        CHECK(occupied.chooseRecovery(4,0) && occupied.chooseRecovery(5,0));
        CHECK(occupied.page==5 && occupied.fare()==branch+1);
        roundtrip(occupied);

        Story absent=beforeFare();
        CHECK(company::setHealth(absent,8,0));
        const auto history=absent.find(8)->history;
        const int loyalty=absent.find(8)->loyalty;
        CHECK(absent.choose(2,branch));
        CHECK(absent.find(8)->health==0 && absent.find(8)->loyalty==loyalty && absent.find(8)->history==history);
        CHECK(!absent.commission(8));
        delivered(absent);
        CHECK(absent.fareBonus(0)==(branch?0:50));
        roundtrip(absent);

        // Settlement belongs to the household even if Sawyer left beforehand.
        Story away=beforeFare();
        CHECK(away.commission(8));
        const auto departed=away.find(8)->history;
        const int priorTrust=away.find(8)->loyalty;
        CHECK(away.choose(2,branch));
        CHECK(away.find(8)->force==8 && away.find(8)->loyalty==priorTrust);
        CHECK(away.find(8)->history==departed && !away.commission(8));
        roundtrip(away);

        Story unpaid=beforeFare();
        if(branch)unpaid.town.food=15;else unpaid.town.funds=15;
        const auto unaffordable=unpaid.save();
        CHECK(!unpaid.choose(2,branch) && unpaid.fare()==0 && unpaid.save()==unaffordable);

        // Every sub-second arrival offset uses the live assignment in the next
        // economy second, and the same forecast survives a restart mid-second.
        for(int offset=1;offset<Hz;++offset) {
            Story partial=paid(branch);
            if(branch)moveToLumber(partial);
            partial.toggleRoute();CHECK(partial.blocked);
            partial.step(offset);
            partial.toggleRoute();CHECK(!partial.blocked);
            delivered(partial);
            CHECK(partial.ticks%Hz==offset);
            CHECK(partial.fareBonus(partial.jonasLot())==(branch?40:50));
            roundtrip(partial);
            forecastSecond(partial);
            CHECK(partial.ticks%Hz==0);
        }
    }

    // Fare memory changes the support reply, not the grant or eligibility to leave.
    answer(0,8,60,2);
    answer(1,8,84,3);
    answer(1,8,85,2);
    answer(1,12,60,2);
    for(int branch=0;branch<2;++branch) {
        Story s=commissioned(branch,8,100);
        s.forces[0].stores.food=0;
        const auto before=food(s);
        CHECK(s.letter() && s.reply==1 && food(s)==before);
        CHECK(s.forces[0].strategy.commitment==0);
        roundtrip(s);
        CHECK(!s.letter());
    }

    Story legacyReply=commissioned(0,8,90);
    // Older ALDER records can already contain a reply without a strategy request.
    legacyReply.reply=2;
    const auto oldRequest=legacyReply.forces[0].strategy.lastSerial;
    roundtrip(legacyReply);
    CHECK(!legacyReply.letter() && legacyReply.forces[0].strategy.lastSerial==oldRequest);

    Story fallen=commissioned(1,8,85);
    CHECK(company::setHealth(fallen,8,0));
    const auto beforeLetter=fallen.save();
    CHECK(!fallen.letter() && fallen.reply==0 && fallen.save()==beforeLetter);
    std::printf("%d household promise checks passed.\n",checks);
}
