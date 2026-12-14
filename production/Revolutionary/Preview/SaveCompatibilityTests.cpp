// CPU-only test of the actual preview persistence methods. No window, GL
// context, audio device, user profile save or generated asset is opened.
#define WinMain PreviewEntryForTest
#include "Preview.cpp"
#undef WinMain

namespace {
int assertions=0;
#define CHECK(expr) do { ++assertions; if(!(expr)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#expr); std::exit(1); } } while(false)
void writeFixture(const std::wstring& path,const std::string& bytes) {
    HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    CHECK(file!=INVALID_HANDLE_VALUE);
    DWORD count=0;
    CHECK(WriteFile(file,bytes.data(),DWORD(bytes.size()),&count,nullptr)&&count==bytes.size());
    CHECK(CloseHandle(file));
}
std::string readFixture(const std::wstring& path) {
    std::string bytes;
    CHECK(App::readFile(path,bytes));
    return bytes;
}
std::string futureVillage() {
    rev::Story story;
    auto outer=rev::disk::unpack(story.saveLegacy());
    const auto split=outer.body.find('\n')+1;
    auto village=rev::disk::unpack(outer.body.substr(split));
    const auto tag=village.body.find("RV-VILLAGE 3 ");
    CHECK(tag==0);
    village.body.replace(0,13,"RV-VILLAGE 9 ");
    return rev::disk::pack(1,outer.body.substr(0,split)+rev::disk::pack(1,village.body));
}
}

int main() {
    wchar_t absolute[32768]{};
    const auto scratch=L"preview-save-test-"+std::to_wstring(GetCurrentProcessId());
    CHECK(GetFullPathNameW(scratch.c_str(),32768,absolute,nullptr)>0);
    const std::wstring root=absolute;
    CHECK(CreateDirectoryW(root.c_str(),nullptr));
    wchar_t oldEnvironment[32768]{};
    const DWORD oldLength=GetEnvironmentVariableW(L"LOCALAPPDATA",oldEnvironment,32768);
    CHECK(oldLength<32768);
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",root.c_str()));
    App host;
    CHECK(host.setFile());
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",oldLength?oldEnvironment:nullptr));
    const auto folder=root+L"\\Revolutionary";
    CHECK(host.path==folder+L"\\ReturnFare-v3.sav");
    CHECK(host.legacy==folder+L"\\ReturnFare-v2.sav");
    CHECK(host.original==folder+L"\\ReturnFare-v1.sav");
    CHECK(!host.hasSave()&&host.restorePath().empty()&&!host.restore());

    rev::Story original;
    original.town.food=111;
    const auto oldest=original.saveLegacy();
    writeFixture(host.original,oldest);
    CHECK(host.hasSave()&&host.restorePath()==host.original&&host.restore());
    CHECK(host.g.town.food==111&&host.g.recovery.enabled);
    CHECK(readFixture(host.original)==oldest);

    rev::Story previous;
    previous.enableRecovery();previous.town.food=222;
    const auto old=previous.save();
    CHECK(old.find("RV-VILLAGE 3 ")!=std::string::npos);
    writeFixture(host.legacy,old);
    CHECK(host.restorePath()==host.legacy&&host.restore()&&host.g.save()==old);
    CHECK(host.g.setStaffing(3,3));
    const int civilian=host.g.nextVolunteer();
    CHECK(host.g.recruit(true)&&host.g.people.back().name==host.g.civilianName(civilian));
    const auto named=host.g.save();
    CHECK(named.find("RV-VILLAGE 4 ")!=std::string::npos);
    CHECK(host.persist()&&readFixture(host.path)==named);
    CHECK(readFixture(host.legacy)==old&&readFixture(host.original)==oldest);
    host.g.town.food=999;
    CHECK(host.restorePath()==host.path&&host.restore()&&host.g.save()==named);
    CHECK(host.g.staffingTarget(3)==3&&host.g.people.back().name==host.g.civilianName(civilian));
    host.g.town.food+=7;
    const auto replacement=host.g.save();
    CHECK(host.persist()&&readFixture(host.path)==replacement);
    CHECK(readFixture(host.legacy)==old&&readFixture(host.original)==oldest);

    // Existing bad or inaccessible newer paths cannot silently load old progress.
    writeFixture(host.path,"corrupt newer file");
    const auto unchanged=host.g.save();
    CHECK(host.restorePath()==host.path&&!host.restore()&&host.g.save()==unchanged);
    CHECK(DeleteFileW(host.path.c_str()));
    CHECK(CreateDirectoryW(host.path.c_str(),nullptr));
    CHECK(!host.restore()&&!host.persist()&&host.g.save()==unchanged);
    CHECK(RemoveDirectoryW(host.path.c_str()));
    writeFixture(host.path,named);
    HANDLE locked=CreateFileW(host.path.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    CHECK(locked!=INVALID_HANDLE_VALUE);
    CHECK(!host.restore()&&!host.persist()&&host.g.save()==unchanged);
    CHECK(CloseHandle(locked)&&readFixture(host.path)==named);

    const auto future=futureVillage();
    writeFixture(host.path,future);
    CHECK(!host.restore()&&!host.persist()&&host.g.save()==unchanged);
    CHECK(readFixture(host.path)==future);
    std::string envelope=rev::disk::pack(1,"future");
    envelope[4]=2;
    writeFixture(host.path,envelope);
    CHECK(!host.restore()&&!host.persist()&&readFixture(host.path)==envelope);
    CHECK(DeleteFileW(host.path.c_str()));
    writeFixture(host.legacy,"corrupt 0.6 slot");
    CHECK(host.restorePath()==host.legacy&&!host.restore()&&host.g.save()==unchanged);
    CHECK(readFixture(host.original)==oldest);
    CHECK(DeleteFileW(host.legacy.c_str()));
    CHECK(host.restorePath()==host.original&&host.restore()&&host.g.town.food==111);
    CHECK(host.persist()&&readFixture(host.original)==oldest);

    CHECK(DeleteFileW(host.path.c_str()));
    CHECK(DeleteFileW(host.original.c_str()));
    CHECK(!host.hasSave());
    CHECK(RemoveDirectoryW(folder.c_str()));
    CHECK(RemoveDirectoryW(root.c_str()));
    std::printf("PASS Preview save compatibility %d checks\n",assertions);
}
