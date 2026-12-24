#include "Domain/HomeFront.h"
#include "Domain/Homestead.h"
#include "Domain/VillageCodec.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
namespace {
int checks=0;
#define CHECK(X) do {++checks;if(!(X)){std::fprintf(stderr,"HomeFront failed %d %s\n",__LINE__,#X);std::exit(1);}} while(false)
void restore(Village& v) {
    Village copy;
    const auto record=v.save();
    CHECK(!record.empty() && copy.load(record) && copy.save()==record);
    disk::VillageCodec codec;
    CHECK(codec.decode(codec.encode(v),copy)==disk::Status::Valid && copy.save()==record);
    v=std::move(copy);
}
void refused(Village& v,int n,int choice) {
    const auto record=v.save();
    CHECK(!homefront::answer(v,n,choice) && v.save()==record);
}
}
int main() {
    using namespace homefront;
    const std::vector<int> crew={1,2,8,4,11,12};
    Village v;
    CHECK(request(v,1).empty() && options(v,1).empty());
    refused(v,1,1);
    nominate(v,1,{});
    nominate(v,0,crew);
    nominate(v,1,{0,5001});
    CHECK(!speaker(v,1));
    nominate(v,1,crew);
    const auto question=request(v,1);
    CHECK(speaker(v,1)==8 && question.find(v.find(8)->name)!=std::string::npos);
    CHECK(question.find(v.civilianName(3))!=std::string::npos && request(v,2).empty());
    const auto keys=options(v,1);
    CHECK(keys.find("7  Send bread")==0 && keys.find("8  Pack rations")!=std::string::npos &&
          keys.find("9  Keep the stores")!=std::string::npos);
    const auto pending=v.save();
    nominate(v,1,{3,5,7});
    CHECK(pending==v.save());
    restore(v);
    CHECK(question==request(v,1));
    refused(v,1,0);refused(v,1,4);refused(v,2,1);
    v.paused=true;refused(v,1,1);v.paused=false;
    v.defense=Defense::Approaching;refused(v,1,2);v.defense=Defense::Quiet;
    auto empty=v;
    empty.town.food=5;
    refused(empty,1,1);refused(empty,1,2);
    empty.town.food=6;empty.pack.food=inventory::PackLimit.food-5;
    refused(empty,1,2);
    CHECK(speaker(empty,1)==8 && answer(empty,1,3));
    CHECK(empty.town.food==6 && empty.support==v.support && !speaker(empty,1));
    restore(empty);
    refused(empty,1,1);

    auto provisions=v;
    CHECK(answer(provisions,1,2));
    CHECK(provisions.pack.food==v.pack.food+6 && provisions.town.food==v.town.food-6);
    restore(provisions);refused(provisions,1,2);

    auto medical=v;
    CHECK(company::setHealth(medical,1,65) && company::setHealth(medical,4,15));
    CHECK(company::setHealth(medical,3,1)); // Worse hurt, but stayed home.
    CHECK(options(medical,1).find("8  Treat "+medical.find(4)->name)!=std::string::npos);
    medical.town.funds=4;
    refused(medical,1,2);
    medical.town.funds=5;
    CHECK(answer(medical,1,2) && medical.town.funds==0 && medical.find(4)->health==45);
    CHECK(medical.find(3)->health==1 && medical.find(1)->health==65);
    restore(medical);refused(medical,1,2);

    const auto food=v.town.food,support=v.support,loyalty=v.find(8)->loyalty;
    CHECK(answer(v,1,1) && v.town.food==food-6 && v.support==support+4 && v.find(8)->loyalty==loyalty+6);
    restore(v);refused(v,1,1);
    nominate(v,1,{2,4,12});
    CHECK(!speaker(v,1));
    nominate(v,2,crew);
    CHECK(speaker(v,2)==4 && answer(v,2,3));
    nominate(v,3,{1,2,8});
    CHECK(request(v,3).find("thanks")!=std::string::npos);
    CHECK(answer(v,3,3));

    Village family;
    CHECK(family.startHouse({-11,-12}));
    family.step(home::Duration);
    CHECK(family.residents.size()==4);
    const auto name=family.residents.front().name;
    nominate(family,1,{1,2,11,12,5,6});
    CHECK(speaker(family,1)==11 && request(family,1).find(name)!=std::string::npos);
    family.support=99;family.people[10].loyalty=98;
    CHECK(answer(family,1,1) && family.support==100 && family.find(11)->loyalty==100);
    restore(family);
    CHECK(family.residents.front().history.back().find(family.find(11)->name)!=std::string::npos);
    for(int n=2;n<80;++n) {
        nominate(family,n,{1,2,11});
        CHECK(company::setHealth(family,11,79));
        CHECK(answer(family,n,2) && family.find(11)->health==100);
        CHECK(!speaker(family,n) && family.find(11)->history.size()<=64);
        family.town.funds+=5;
        restore(family);
    }
    std::printf("PASS %d depot conversation checks, medical care, household memory and rotating scouts\n",checks);
}
