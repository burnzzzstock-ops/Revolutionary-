// Included by Story. Never recursively decode a campaign inside another one.
// Active records contain one regional ledger followed by one ordinary chapter.
    static constexpr const char* WarTag="ALDER3 COUNCIL-1\n";
    static constexpr size_t WarLimit=128*1024;

    static disk::Status splitWar(const std::string& body, std::string& ledger, std::string& chapter,
                                 int& lastSupport, int& lastDefense, int& fraction) {
        using disk::Status;
        const size_t start=std::char_traits<char>::length(WarTag);
        if(body.compare(0,start,WarTag))return Status::Unsupported;
        const auto end=body.find('\n',start);
        if(end==std::string::npos || end-start>40)return Status::Invalid;
        size_t bytes=0;
        std::istringstream meta(body.substr(start,end-start));
        meta.imbue(std::locale::classic());
        if(!(meta>>bytes>>lastSupport>>lastDefense>>fraction) || !bytes || bytes>WarLimit ||
           bytes>=body.size()-end-1 || lastSupport<0 || lastSupport>100 ||
           lastDefense<int(Defense::Approaching) || lastDefense>int(Defense::Lost) ||
           fraction<0 || fraction>=Hz)return Status::Invalid;
        const std::string header=std::to_string(bytes)+" "+std::to_string(lastSupport)+" "+
                                 std::to_string(lastDefense)+" "+std::to_string(fraction);
        if(body.compare(start,end-start,header))return Status::Invalid;
        ledger=body.substr(end+1,bytes);
        if(ledger.compare(0,8,"REV-WAR "))return Status::Invalid;
        if(ledger.compare(0,10,"REV-WAR 1 "))return Status::Unsupported;
        const auto nested=disk::unpack(body.substr(end+1+bytes));
        if(nested.status!=Status::Valid)return nested.status;
        if(nested.generation!=1 || nested.body.compare(0,5,"ALDER"))return Status::Invalid;
        if(nested.body.compare(0,7,"ALDER1 ") && nested.body.compare(0,7,"ALDER2 "))
            return nested.body.compare(0,start,WarTag)?Status::Unsupported:Status::Invalid;
        chapter=nested.body;
        return Status::Valid;
    }
    std::string saveCore() const {
        if(!warActive())return warFraction==0 && validWar()?saveChapter():std::string{};
        if(!validWar() || warFraction<0 || warFraction>=Hz ||
           (war.outcome!=war::Outcome::Ongoing && warFraction))return {};
        const auto regional=war.save();
        const auto chapter=saveChapter();
        if(regional.empty() || regional.size()>WarLimit || chapter.empty())return {};
        return disk::pack(1,WarTag+std::to_string(regional.size())+" "+std::to_string(warLastSupport)+" "+
            std::to_string(int(warLastDefense))+" "+std::to_string(warFraction)+"\n"+regional+chapter);
    }
    bool loadCore(const std::string& data) {
        const auto top=disk::unpack(data);
        if(top.status!=disk::Status::Valid || top.generation!=1)return false;
        if(top.body.compare(0,7,"ALDER3 "))return loadChapter(data);
        Story candidate;
        int battle=0, supportMark=0, clock=0;
        std::string ledger,chapter;
        if(splitWar(top.body,ledger,chapter,supportMark,battle,clock)!=disk::Status::Valid)
            return false;
        if(!candidate.loadChapter(disk::pack(1,chapter)) || !candidate.war.load(ledger))return false;
        candidate.warLastSupport=supportMark;
        candidate.warLastDefense=Defense(battle);
        candidate.warFraction=clock;
        if(!candidate.warActive() || !candidate.validWar() || candidate.saveCore()!=data)return false;
        candidate.message="Village and War Council restored. Press 7 to review the campaign.";
        *this=std::move(candidate);
        return true;
    }
