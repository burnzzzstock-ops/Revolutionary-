// A single outer manifest keeps the old chapter and Council journals intact.
// Framing is bounded and cannot contain another road ledger.
    static constexpr const char* RoadTag="ALDER4 MILL-ROAD-1\n";
    static disk::Status splitRoad(const std::string& body,std::string& manifest,std::string& inner) {
        using disk::Status;
        const size_t start=std::char_traits<char>::length(RoadTag);
        if(body.compare(0,start,RoadTag))return Status::Unsupported;
        const auto eol=body.find('\n',start);
        if(eol==std::string::npos || eol-start>512)return Status::Invalid;
        manifest=body.substr(start,eol-start);
        if(manifest.compare(0,5,"MILL "))return Status::Invalid;
        if(manifest.compare(0,7,"MILL 1 ") && manifest.compare(0,7,"MILL 2 "))return Status::Unsupported;
        const auto nested=disk::unpack(body.substr(eol+1));
        if(nested.status!=Status::Valid)return nested.status;
        if(nested.generation!=1 || !nested.body.compare(0,start,RoadTag))
            return Status::Invalid;
        if(nested.body.compare(0,5,"ALDER"))return Status::Invalid;
        if(nested.body.compare(0,7,"ALDER1 ") && nested.body.compare(0,7,"ALDER2 ") &&
           nested.body.compare(0,7,"ALDER3 "))return Status::Unsupported;
        inner=nested.body;
        return Status::Valid;
    }
    std::string saveRoad() const {
        if(!milltrade::valid(millBook,ticks))return {};
        const auto core=saveCore();
        if(!millBook.active() || core.empty())return core;
        const auto book=milltrade::encode(millBook);
        if(book.empty() || book.size()>512 || book.find('\n')!=std::string::npos)return {};
        return disk::pack(1,RoadTag+book+"\n"+core);
    }
    bool loadRoad(const std::string& data) {
        const auto top=disk::unpack(data);
        if(top.status!=disk::Status::Valid || top.generation!=1)return false;
        if(top.body.compare(0,7,"ALDER4 "))return loadCore(data);
        Story candidate;
        std::string book,inner;
        if(splitRoad(top.body,book,inner)!=disk::Status::Valid ||
           !candidate.loadCore(disk::pack(1,inner)) ||
           !milltrade::decode(book,candidate.millBook,candidate.ticks) ||
           !candidate.millBook.active() || candidate.saveRoad()!=data)return false;
        candidate.message=candidate.millBook.carrying()?"Return cargo aboard. Open Mill Road [8] to bring it home.":
            "Mill Hollow account restored. Press 8 for the road.";
        *this=std::move(candidate);
        return true;
    }
