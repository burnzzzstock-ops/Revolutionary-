// Only a funded holding adds a layer. A valid road/chapter or Council slot
// remains byte-identical until the player actually purchases the survey.
    static constexpr const char* FarmTag="ALDER5 HARVEST-1\n";
    static disk::Status splitFarm(const std::string& body,std::string& crop,std::string& inner) {
        using disk::Status;
        const size_t start=std::char_traits<char>::length(FarmTag);
        if(body.compare(0,start,FarmTag))return Status::Unsupported;
        const auto eol=body.find('\n',start);
        if(eol==std::string::npos || eol-start>512)return Status::Invalid;
        crop=body.substr(start,eol-start);
        if(crop.compare(0,5,"FARM "))return Status::Invalid;
        if(crop.compare(0,7,"FARM 1 "))return Status::Unsupported;
        const auto nested=disk::unpack(body.substr(eol+1));
        if(nested.status!=Status::Valid)return nested.status;
        if(nested.generation!=1 || !nested.body.compare(0,7,"ALDER5 ") ||
           nested.body.compare(0,5,"ALDER"))return Status::Invalid;
        if(nested.body.compare(0,7,"ALDER1 ") && nested.body.compare(0,7,"ALDER2 ") &&
           nested.body.compare(0,7,"ALDER3 ") && nested.body.compare(0,7,"ALDER4 "))
            return Status::Unsupported;
        inner=nested.body;
        return Status::Valid;
    }
    bool validFarm() const {
        return regionalfarm::valid(farm,millBook,ticks) && (!farm.active() ||
            (farm.lastTick==ticks && farm.month==war.month &&
             (!farm.stage || (millBook.active() && millBook.lastTick==ticks && clearFarmSite() &&
                !(destination.x>mill::Bend && destination.y < -6.) &&
                !(delay && pending.x>mill::Bend && pending.y < -6.)))));
    }
    std::string saveFarm() const {
        if(!validFarm())return {};
        const auto road=saveRoad();
        if(!farm.active() || road.empty())return road;
        const auto crop=regionalfarm::encode(farm);
        if(crop.empty() || crop.size()>512 || crop.find('\n')!=std::string::npos)return {};
        return disk::pack(1,FarmTag+crop+"\n"+road);
    }
    bool loadFarm(const std::string& data) {
        const auto top=disk::unpack(data);
        if(top.status!=disk::Status::Valid || top.generation!=1)return false;
        if(top.body.compare(0,7,"ALDER5 "))return loadRoad(data);
        Story candidate;
        std::string crop,inner;
        if(splitFarm(top.body,crop,inner)!=disk::Status::Valid ||
           !candidate.loadRoad(disk::pack(1,inner)) ||
           !regionalfarm::decode(crop,candidate.farm,candidate.ticks) ||
           !candidate.farm.active() || candidate.saveFarm()!=data)return false;
        candidate.message="Mill Hollow farm restored. Press 9 for the field.";
        *this=std::move(candidate);
        return true;
    }
