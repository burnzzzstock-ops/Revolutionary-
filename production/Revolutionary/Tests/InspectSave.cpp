#include "Interface/StoryJournal.h"
#include <cstdio>
#include <fstream>
#include <string>

// Read only. Both record families use the exact live codec, including embedded
// ALDER2 recovery constraints. Emit counts but no names or player-written text.
static int inspect(const char* path) {
    using namespace rev;
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    const auto length=in.tellg();
    if(!in || length<=0 || length>std::streamoff(disk::MaxBody+disk::Header)) {
        std::fprintf(stderr,"Unreadable or oversized save\n");
        return 1;
    }
    std::string bytes(static_cast<size_t>(length),'\0');
    in.seekg(0);
    if(!in.read(bytes.data(),static_cast<std::streamsize>(length))) return 1;
    const auto raw=disk::unpack(bytes);
    auto status=raw.status;
    Story state;
    if(status==disk::Status::Valid) {
        if(raw.body.compare(0,5,"ALDER")==0)
            status=disk::StoryCodec{}.decode(raw.body,state);
        else status=disk::VillageCodec{}.decode(raw.body,static_cast<Village&>(state));
    }
    if(status==disk::Status::Unsupported) {
        std::puts("UNSUPPORTED");
        return 2;
    }
    if(status!=disk::Status::Valid) {
        std::puts("REJECT");
        return 1;
    }
    std::printf("PASS generation=%llu tick=%d civilians=%d assigned=%d company=%d wagon=%d pending=%d\n",
        static_cast<unsigned long long>(raw.generation),state.ticks,state.workers(),
        state.workers()-state.idleWorkers(),state.count(),state.wagon,state.delay);
    return 0;
}
int main(int argc,char** argv) {
    if(argc<2) {
        std::fprintf(stderr,"Usage: InspectSave <save> [<save> ...]\n");
        return 3;
    }
    int result=0;
    for(int i=1;i<argc;++i) {
        const int code=inspect(argv[i]);
        if(code && (!result || code==1)) result=code;
    }
    return result;
}
