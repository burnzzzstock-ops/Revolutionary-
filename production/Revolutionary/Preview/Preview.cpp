// Revolutionary • a portable native test host for the common Village simulation.
// Renderer only. Never link this WinMain into the UE module.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <GL/gl.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <chrono>
#include <iterator>
#ifdef near
#undef near // Win32 segmented-pointer macro collides with recovery::near.
#endif
#include "Domain/Story.h"
#include "Interface/StoryJournal.h"
#include "Scene.h"
#include "Overlay.h"
#include "Audio.h"
#include "StoryOverlay.h"
#include "Paintings.h"
#include "RecoveryOverlay.h"
#include "RecoveryChecks.h"


namespace {
using namespace scene;
using std::string;
using std::wstring;
using rev::Role;
using rev::Policy;
using rev::Defense;

struct App {
    HWND window=nullptr;
    HDC dc=nullptr;
    HGLRC gl=nullptr;
    bool active=false,help=false,smoke=false,running=true;
    int w=0,h=0,mx=0,my=0;
    bool held[256]={};
    double yaw=.21,pitch=-.055,zoom=94.,timer=7.,remainder=0.;
    Point anchor{9,0};
    View camera{};
    Mesh landscape,buildings,actors;
    string notice;
    ui::Overlay hud;
    Sound sound;
    rev::Story g;
    bool title=true, journal=false, records=false, recoverySmoke=false;
    int selected=2;
    GLuint art[4]={};
    string error;
    bool modal() const {return help || journal || records || title;}
    size_t houses=0;
    wstring path,legacy,original;
    string journalNotice;
    int journalEvent=-1;
    bool history=false;
    void say(const string& s,double duration=3.) { notice=s;timer=duration; }
    bool looking() const { return active && !smoke && g.officer!=0 && !modal(); }
    void center() {
        if(!looking()||w<100||h<100)return;
        POINT p{w/2,h/2};
        ClientToScreen(window,&p);
        SetCursorPos(p.x,p.y);
        SetCursor(nullptr);
    }
    void resize() {
        RECT rect{}; GetClientRect(window,&rect);w=int(rect.right);h=int(rect.bottom);
    }
    void resetCamera() { anchor={9,0};zoom=94.;yaw=.21;pitch=-.055; }
    bool setFile() {
        if(smoke) {
            path=L"preview-smoke-"+std::to_wstring(GetCurrentProcessId())+L".tmp";
            return GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES;
        }
        wchar_t root[32768];
        DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",root,32768);
        if(!n||n>=32768)return false;
        wstring folder=wstring(root)+L"\\Revolutionary";
        if(!CreateDirectoryW(folder.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        original=folder+L"\\ReturnFare-v1.sav";
        legacy=folder+L"\\ReturnFare-v2.sav";
        path=folder+L"\\ReturnFare-v3.sav";
        return true;
    }
    static bool readFile(const wstring& from,string& data) {
        HANDLE file=CreateFileW(from.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        LARGE_INTEGER bytes{};DWORD got=0;
        bool ok=GetFileSizeEx(file,&bytes)&&bytes.QuadPart>0&&bytes.QuadPart<32*1024*1024;
        if(ok) {
            data.resize((size_t)bytes.QuadPart);
            ok=ReadFile(file,data.data(),(DWORD)data.size(),&got,nullptr)&&got==data.size();
        }
        CloseHandle(file);
        return ok;
    }
    wstring restorePath() const {
        if(path.empty())return {};
        // An existing newer slot is authoritative even when it cannot be read.
        // Legacy paths are opened read-only, and only genuinely absent paths
        // allow trying an older generation.
        for(const auto* slot:{&path,&legacy,&original}) {
            if(slot->empty())continue;
            if(GetFileAttributesW(slot->c_str())!=INVALID_FILE_ATTRIBUTES)return *slot;
            const DWORD error=GetLastError();
            if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return *slot;
        }
        return {};
    }
    bool persist() {
        if(path.empty())return false;
        string data=g.save(); rev::Story candidate;
        if(data.empty()||!candidate.load(data))return false;
        const DWORD existing=GetFileAttributesW(path.c_str());
        if(existing!=INVALID_FILE_ATTRIBUTES) {
            string previous;
            if(!readFile(path,previous))return false;
            const auto record=rev::disk::unpack(previous);
            if(record.status==rev::disk::Status::Unsupported)return false;
            if(record.status==rev::disk::Status::Valid &&
               rev::disk::StoryCodec{}.decode(record.body,candidate)==rev::disk::Status::Unsupported)return false;
        } else {
            const DWORD error=GetLastError();
            if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return false;
        }
        wstring temp=path+L"."+std::to_wstring(GetCurrentProcessId())+L".new";
        HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        DWORD written=0;
        bool ok=WriteFile(file,data.data(),(DWORD)data.size(),&written,nullptr)&&written==data.size()&&FlushFileBuffers(file);
        CloseHandle(file);
        if(ok)ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|(smoke?0:MOVEFILE_REPLACE_EXISTING))!=FALSE;
        if(!ok)DeleteFileW(temp.c_str());
        return ok;
    }
    bool hasSave() const {
        return !restorePath().empty();
    }
    bool restore() {
        if(path.empty())return false;
        const wstring from=restorePath();
        string data;
        if(from.empty()||!readFile(from,data)||!g.load(data))return false;
        if(!g.recovery.enabled)g.enableRecovery();
        history=false;journalEvent=g.recovery.event;
        houses=0;remainder=0;resetCamera();
        if(ui::unfinishedRecovery(g))anchor=g.band;
        selected=g.present(2)?2:g.nextCandidate(0,1);
        return true;
    }
    bool recoveryPage() const {
        return history || ui::openingDecision(g) || ui::unfinishedRecovery(g);
    }
    void recoveryTransition() {
        history=false; journalEvent=g.recovery.event; journalNotice.clear();
        hud.buttons.clear(); std::fill(std::begin(held),std::end(held),false);
        if(ui::unfinishedRecovery(g))anchor=g.band;
        if(ui::unfinishedRecovery(g)){
            journal=true;records=false;
            if(!smoke)SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));
        }else{
            journal=false;
            say(g.recoveryReceipt()+"   Open N to continue.",7.);
        }
    }
    void recoveryKey(int k) {
        auto& r=g.recovery;
        using Phase=rev::recovery::Phase;
        if(ui::openingDecision(g)){
            if(k!='1' && k!='2' && k!='B')return;
            // Pre-battle withdrawal enters the same encounter as B with no intervening ticks.
            if(g.defense==Defense::Quiet){
                if(!g.defend()){journalNotice=g.message;return;}
                if(k=='B'){
                    journal=false;anchor={34,0};zoom=std::min(zoom,69.);
                    say(g.message,4.8);return;
                }
            }
            if(k!='B' && g.retreat(k=='2'))recoveryTransition();
            else if(k!='B')journalNotice=g.message;
            return;
        }
        if(!ui::unfinishedRecovery(g))return;
        if(r.phase==Phase::Retake){
            if(k=='B' && !r.returning){
                if(!g.startReturn()){journalNotice=g.recoveryObjective();return;}
                journal=false;anchor=g.band;zoom=94.;
                say("Heading to the bridge. F falls back to the refuge.",6.);
            } else if(k=='C' && r.returning){
                if(g.order(rev::Crossing)){journal=false;anchor={34,0};zoom=80.;say(g.message);}
                else journalNotice=g.message;
            } else if(k=='F' && r.returning && g.fallBack()){
                journal=false;anchor=g.band;say("Back at the refuge. N opens the journal.",5.);
            }
            return;
        }
        if(r.event<0 || journalEvent!=r.event || r.shiftRemaining || r.repairHold || k<'1'||k>'3')return;
        if(k=='3' && g.canCampShift()){
            if(g.startCampShift()){
                journal=false;anchor=g.band;say(g.recoveryObjective(),5.);
            }else journalNotice=g.recoveryObjective();
            return;
        }
        if(k=='3' && r.phase!=Phase::Withdrawal)return;
        const auto terms=g.recoveryOffer(journalEvent,k-'1');
        if(!terms.reason.empty()){journalNotice=terms.reason;return;}
        if(!g.chooseRecovery(journalEvent,k-'1')){journalNotice=g.recoveryObjective();return;}
        recoveryTransition();
        if(r.repairHold){journal=false;say(g.recoveryObjective(),6.);}
    }

    void sendCompany(Point target) {
        if(!g.order(target) && g.recovery.active() && !g.recovery.recovered && !g.recovery.returning)
            say("Open N and settle the recovery entries before setting out.");
        else say(g.message);
    }
    void key(int k) {
        bool lookingBefore=looking();
        int lt=g.officerId(Role::Lieutenant),sg=g.officerId(Role::Sergeant);
        if(title) {
            if(k==VK_RETURN) {g.enableRecovery();title=false;say(g.message,6.);}
            if(k==VK_F9) {
                if(restore()){title=false;say("Village restored.");}
                else error="No valid chapter save was found.";
            }
            if(k==VK_ESCAPE)running=false;
            hud.buttons.clear();
        } else if(!help && (k==VK_F5 || k==VK_F9)){
            const bool loading=k==VK_F9;
            bool ok=loading?restore():persist();
            journalNotice=loading?(ok?"Village restored.":"No valid village save found."):
                (ok?"Village saved.":"Save failed. Existing file preserved.");
            if(loading && ok){journal=records=false;std::fill(std::begin(held),std::end(held),false);}
            say(journalNotice);hud.buttons.clear();
        } else if(!help && (journal||records||k=='N'||k=='I'||(k=='O'&&g.recovery.active()))) {
            journalNotice.clear();
            if(k==VK_ESCAPE || (journal&&k=='N') || (records&&k=='I')) journal=records=false;
            else if(k=='N'||k=='I'||(k=='O'&&g.recovery.active())){
                history=k=='O';journal=k!='I';records=!journal;
                journalEvent=g.recovery.event;
                if(!g.present(selected))selected=g.nextCandidate(0,1);
            } else if(journal && recoveryPage())recoveryKey(k);
            else if((k=='Q'||k=='E') && (records||g.page==5))
                selected=g.nextCandidate(selected,k=='Q'?-1:1);
            else if(journal&&k=='Y')g.letter();
            else if(k=='1'||k=='2'){
                if(records) {
                    if(!g.busy(selected) && g.appoint(selected,k=='1'?Role::Lieutenant:Role::Sergeant)) {
                        records=false;say(g.message);
                    }
                } else if(g.choose(g.page,k-'1',selected)){
                    if(g.page<6) {journal=false;say(g.receipt,6.);}
                }
            }
            hud.buttons.clear();
            std::fill(std::begin(held),std::end(held),false);
        } else if(k==VK_F1 || (help&&k==VK_ESCAPE)) {
            help=!help;
            std::fill(std::begin(held),std::end(held),false);
        } else if(help) return;
        else if(g.occupied() && ((k>='1'&&k<='4') || k=='R' || k=='T' || k=='G' ||
                k=='H'||k=='J'||k=='L'||k=='K'||k=='V')){
            say("Alder Brook is occupied. Open the refuge journal with N.");
        } else if(ui::unfinishedRecovery(g) && (k=='X'||k=='B'||k=='G'||k=='F')){
            if(k=='F'&&g.recovery.returning)recoveryKey('F');
            else {journal=true;history=false;journalNotice.clear();journalEvent=g.recovery.event;hud.buttons.clear();}
        } else switch(k) {
        case '1':case '2':case '3':case '4':
            if(g.build(Kind(k-'1'))) {
                Point site=g.buildings.back().pos;
                anchor={std::clamp(site.x,-20.,22.),site.y*.5};
            }
            say(g.message);break;
        case 'R':case 'T':g.recruit(k=='R');say(g.message);break;
        case 'B':
            history=false;journalNotice.clear();journalEvent=g.recovery.event;
            if(g.page<4 || g.page==5 || (g.page==4&&(g.hold||g.defense==Defense::Won))){journal=true;break;}
            if(g.defend()&&!g.officer){
                anchor={34,0};
                zoom=std::min(zoom,69.);
            }
            say(g.message,4.8);break;
        case 'C':sendCompany(rev::Crossing);break;
        case 'K':sendCompany(rev::Camp);break;
        case 'M':
            if(!sound.ready){say("No audio device or embedded audio bank.");break;}
            sound.mute=!sound.mute;
            say(sound.mute?"Village audio muted.":"Village audio on.");break;
        case 'V':
            g.priority=(g.priority+1)%3;
            say(g.priority==1?"Wagon priority. Camp first.":g.priority==2?"Wagon priority. Keep more at home.":"Wagon priority. Balanced.");break;
        case 'X':g.toggleRoute();say(g.message);break;
        case 'G':if(g.page<6){history=false;journalNotice.clear();journalEvent=g.recovery.event;journal=true;break;}g.commission(sg);say(g.message,5.);break;
        case 'P': {
            int id=0;
            for(auto& p:g.people)if(!p.force&&p.role==Role::Companion&&p.health>0&&!g.busy(p.id)){id=p.id;break;}
            say(g.appoint(id,Role::Sergeant)?g.message:"No available companion.");break;
        }
        case 'U':
            if(g.forces.empty())say("No independent command to support.");
            else {auto& f=g.forces.back();g.fund(f.leader,!f.funded);say(g.message);}
            break;
        case 'H':case 'J':case 'L':
            g.council(k=='H'?Policy::Harvest:k=='L'?Policy::Levy:Policy::Relief);
            say(g.message);break;
        case VK_TAB:case 'Q':case VK_ESCAPE: {
            if(k==VK_ESCAPE&&!g.officer)break;
            int id=(k==VK_ESCAPE||(k==VK_TAB&&g.officer))?0:
                g.officer==lt&&g.officer?sg:g.officer==sg&&g.officer?lt:lt?lt:sg;
            if(id && g.busy(id)) {say("This officer is working a camp shift.");break;}
            if(id==0&&((g.officer==0&&k==VK_TAB)||k=='Q')){say("Appoint an eligible field officer first.");break;}
            if(id&&g.officer==0){yaw=.21;pitch=-.055;}
            if(!g.control(id))say(g.message);
            else timer=0;
            break;
        }
        case VK_HOME:resetCamera();break;
        case VK_SPACE:g.paused=!g.paused;say(g.paused?"Tactical pause. Orders may still be queued.":"Time resumed.");break;
        case 'Z':g.slow=!g.slow;say(g.slow?"Quarter speed.":"Normal speed.");break;
        }
        if(lookingBefore!=looking()) {
            SetCursor(looking()?nullptr:LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));
            center();
        }
    }
    void click(bool right,int x,int y) {
        if(active && (journal||records||title)) {
            if(!right)if(int shortcut=hud.action(x,y))key(shortcut);
            return;
        }
        if(!active||help||g.officer||!w||!h)return;
        if(!right){
            if(int shortcut=hud.action(x,y))key(shortcut);
        } else if(y>74*hud.scale&&y<h-91*hud.scale&&!camera.first&&camera.h>0) {
            Point target=camera.pick(x,y);
            if(std::abs(target.x-38.)<=5. && std::abs(target.y)<=1.5)target=rev::Crossing;
            sendCompany(target);
        }
    }
    void progress(double dt) {
        if(!active||modal())return;
        timer=std::max(0.,timer-dt);
        double left=double(held['D'])-held['A'],up=double(held['W'])-held['S'];
        double heading=g.officer?yaw:-1.21;
        V d=across(heading)*up+across(heading+pi*.5)*left;
        d=d.unit();
        if(!g.officer){
            double speed=dt*zoom*(held[VK_SHIFT]?.58:.32);
            anchor.x=std::clamp(anchor.x+d.x*speed,-48.,86.);
            anchor.y=std::clamp(anchor.y+d.y*speed,-40.,40.);
        } else if(looking()) {
            POINT p{};
            if(GetCursorPos(&p)&&ScreenToClient(window,&p)){
                yaw+=(p.x-w/2)*.0021;
                pitch=std::clamp(pitch-(p.y-h/2)*.0021,-1.23,1.15);
                if(p.x!=w/2||p.y!=h/2)center();
            }
        }
        if(g.paused)return;
        remainder+=dt*(g.slow?.25:1.)*rev::Hz;
        while(remainder>=1.) {
            remainder-=1.;
            if(g.officer&&(left||up)) {
                double step=(held[VK_SHIFT]?5.:3.4)/rev::Hz;
                auto before=g.find(g.officer)->pos;
                if(!g.walk({d.x*step,d.y*step})){
                    if(!g.walk({d.x*step,0}))g.walk({0,d.y*step});
                }
                auto pos=g.find(g.officer)->pos;
                sound.step(std::hypot(pos.x-before.x,pos.y-before.y),std::abs(pos.x-38)<=5&&std::abs(pos.y)<=1.5);
            }
            string before=g.message;
            const auto phase=g.recovery.phase;
            const int event=g.recovery.event;
            const bool repairing=g.recovery.repairHold>0;
            const bool shift=g.recovery.shiftRemaining>0;
            const bool wasLooking=looking();
            g.step();
            if(wasLooking&&!looking())SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));
            if(phase!=g.recovery.phase || event!=g.recovery.event || (shift&&!g.recovery.shiftRemaining)||
               (repairing&&!g.recovery.repairHold)){
                recoveryTransition();
                if(journal)break;
            } else if(before!=g.message)say(g.message,4.);
        }
    }
    void sky() {
        ui::start(w,h);
        glBegin(GL_QUADS);
        ui::paint(0x78aabb);glVertex2i(0,0);glVertex2i(w,0);
        ui::paint(0xffedc4);glVertex2i(w,h*2/3);glVertex2i(0,h*2/3);
        glEnd();
        ui::rect(0,h*2/3,w,h,0xffedc4);
    }
    bool frame() {
        if(w<100||h<100)return true;
        if(!hud.resize(w,h))return false;
        glViewport(0,0,w,h);
        glClearColor(.85f,.9f,.93f,1.f);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        const rev::Member* p=g.find(g.officer);
        if(p) {
            sky();
            bool crossing=std::abs(p->pos.x-38)<=5&&std::abs(p->pos.y)<=1.5;
            camera.set(w,h,at(p->pos,crossing?1.76:1.64),yaw,pitch,zoom,true);
            GLfloat fog[]={.896f,.854f,.729f,1.f};
            glFogi(GL_FOG_MODE,GL_LINEAR);glFogfv(GL_FOG_COLOR,fog);
            glFogf(GL_FOG_START,15.f);glFogf(GL_FOG_END,141.f);glEnable(GL_FOG);
        } else {
            camera.set(w,h,at(anchor),-1.21,-.779,zoom,false);
            glDisable(GL_FOG);
        }
        glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
        landscape.draw();
        if(houses!=g.buildings.size()) {
            buildings.data.clear();
            for(auto& b:g.buildings)house(buildings,at(b.pos),b.kind);
            houses=g.buildings.size();
        }
        buildings.draw();
        moving(actors,g,(g.ticks+remainder)/rev::Hz,g.occupied());
        actors.draw();
        hud.draw(g,camera,mx,my,help,timer>0?notice:string());
        if(modal()){
            hud.mx=mx/hud.scale;hud.my=my/hud.scale;
            if(title)ui::titlePage(hud,art[0],hasSave(),error);
            else if(journal&&recoveryPage())ui::recoveryPanel(hud,g,art[3],art[1],art[2],journalNotice);
            else if(journal)ui::storyPanel(hud,g,g.leader>12?art[2]:art[1],selected);
            else if(records)ui::roster(hud,g,selected>12?art[2]:art[1],selected);
        }
        return glGetError()==GL_NO_ERROR;
    }
    bool capture(const wchar_t* name) {
        if(!frame())return false;
        int stride=(3*w+3)&~3;
        std::vector<unsigned char> px(size_t(h)*stride);
        glPixelStorei(GL_PACK_ALIGNMENT,4);
        glReadBuffer(GL_BACK);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,px.data());
        if(glGetError()!=GL_NO_ERROR)return false;
        int low=255,high=0;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++) {
            auto* rgb=&px[y*stride+x*3];std::swap(rgb[0],rgb[2]);
            low=std::min(low,int(rgb[1]));high=std::max(high,int(rgb[1]));
        }
        if(high-low<90)return false;
        BITMAPFILEHEADER header{};
        header.bfType=0x4d42;header.bfOffBits=sizeof header+sizeof(BITMAPINFOHEADER);
        header.bfSize=header.bfOffBits+DWORD(px.size());
        BITMAPINFOHEADER info{};
        info.biSize=sizeof info;info.biWidth=w;info.biHeight=h;info.biPlanes=1;
        info.biBitCount=24;info.biCompression=BI_RGB;info.biSizeImage=DWORD(px.size());
        FILE* f=_wfopen(name,L"wb");
        if(!f)return false;
        bool ok=std::fwrite(&header,sizeof header,1,f)==1&&std::fwrite(&info,sizeof info,1,f)==1&&
                std::fwrite(px.data(),px.size(),1,f)==1;
        return std::fclose(f)==0&&ok;
    }
    int verify() {
        if(path.empty())return 11;
        if(!capture(L"title.bmp"))return 32;
        active=true;
        key(VK_RETURN);
        g.step(9*rev::Hz);
        timer=0;
        if(!capture(L"command.bmp"))return 12;
        active=true;
        auto pick=camera.screen(at(rev::Crossing));
        click(true,int(pick.x),int(pick.y));
        if(!g.delay||std::abs(g.pending.x-38)>.01)return 13;
        int initial=g.count(),labor=g.workers();
        key('R');key('T');key('1');
        if(g.count()!=initial+2||g.workers()!=labor-1||g.buildings.size()!=7)return 14;
        key('N');
        if(!journal || !capture(L"petition.bmp"))return 33;
        key('1');key('N');key('2');key('N');key('1');
        if(g.page!=3 || journal)return 34;
        key('I');for(int i=0;i<12;i++)key('E');
        if(selected!=14 || !capture(L"roster.bmp"))return 35;
        key('I');selected=2;
        key(VK_SPACE);int old=g.ticks;g.step(20);
        if(old!=g.ticks||!g.paused)return 15;
        key(VK_SPACE);key(VK_TAB);
        if(g.officer!=1)return 16;
        key('Q');if(g.officer!=2)return 17;
        key('Q');if(g.officer!=1)return 18;
        for(int frameIndex=1;frameIndex<=34;++frameIndex) {
            g.step();
            auto atOfficer=g.find(g.officer)->pos;
            for(const auto& person:g.people) if(person.id!=g.officer && !person.force && person.health>0) {
                if(std::hypot(person.pos.x-atOfficer.x,person.pos.y-atOfficer.y)<.45) return 30;
            }
            if(frameIndex==23 && !capture(L"stationary.bmp"))return 31;
        }
        if(!g.walk({0,-1.15})||!g.walk({0,-.7}))return 27;
        g.step(65);
        if(!capture(L"officer.bmp"))return 19;
        auto state=g.save();key(VK_F5);
        if(notice!="Village saved.")return 20;
        key(VK_TAB);g.step(100);key(VK_F9);
        bool exact=g.save()==state&&g.officer==1&&notice=="Village restored.";
        DeleteFileW(path.c_str());
        if(!exact)return 21;
        key(VK_TAB);g.step(rev::haul::Leg);
        key('N');key('1');
        if(!g.hold||g.page!=4)return 36;
        g.step(g.hold);key('B');
        if(g.officer||g.defense!=Defense::Approaching)return 22;
        g.step(29*rev::Hz);
        timer=0;
        if(!capture(L"defense.bmp"))return 28;
        g.step(17*rev::Hz);
        if(g.defense!=Defense::Won)return 23;
        key('N');key('2');key('N');
        if(!journal||!capture(L"commission.bmp"))return 37;
        key('1');key('Y');
        if(g.page!=6||g.answer.empty()||!capture(L"reply.bmp"))return 38;
        key('N');key('P');key('U');key('H');
        if(g.forces.size()!=1||g.forces.front().funded||!g.officerId(Role::Sergeant)||!g.cooldown)return 24;
        key(VK_F1);
        if(!help||!capture(L"ledger.bmp"))return 25;
        return 0;
    }
};
App app;

LRESULT CALLBACK events(HWND window,UINT msg,WPARAM key,LPARAM param) {
    switch(msg) {
    case WM_CLOSE:app.running=false;return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    case WM_SIZE:if(app.window)app.resize();return 0;
    case WM_ACTIVATE:
        app.active=LOWORD(key)!=WA_INACTIVE;
        std::fill(std::begin(app.held),std::end(app.held),false);
        if(app.active)app.center();
        else SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));
        return 0;
    case WM_SETCURSOR:if(app.looking()&&LOWORD(param)==HTCLIENT){SetCursor(nullptr);return TRUE;} break;
    case WM_KEYDOWN:
        if(key<256)app.held[key]=true;
        if(!(param&(1L<<30)))app.key(int(key));
        return 0;
    case WM_KEYUP:if(key<256)app.held[key]=false;return 0;
    case WM_MOUSEMOVE:app.mx=GET_X_LPARAM(param);app.my=GET_Y_LPARAM(param);return 0;
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:app.click(msg==WM_RBUTTONDOWN,GET_X_LPARAM(param),GET_Y_LPARAM(param));return 0;
    case WM_MOUSEWHEEL:
        if(!app.g.officer&&!app.modal())app.zoom=std::clamp(app.zoom*std::pow(.88,GET_WHEEL_DELTA_WPARAM(key)/120.),30.,118.);
        return 0;
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(param)->ptMinTrackSize=POINT{1060,650};return 0;
    }
    return DefWindowProcW(window,msg,key,param);
}

int run(HINSTANCE instance,int show) {
    SetProcessDPIAware();
    WNDCLASSW wc{};wc.style=CS_OWNDC;wc.lpfnWndProc=events;
    wc.lpszClassName=L"RevolutionaryVillagePreview";wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&wc))return 2;
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int wide=app.smoke?1600:std::clamp(int(work.right-work.left)-130,1060,1920);
    int tall=app.smoke?900:std::clamp(std::min(int(work.bottom-work.top)-145,wide*9/16),610,1080);
    RECT rect{0,0,wide,tall};DWORD style=WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&rect,style,FALSE);
    int width=rect.right-rect.left,height=rect.bottom-rect.top;
    app.window=CreateWindowExW(0,wc.lpszClassName,L"Revolutionary   |   The Return Fare",
        style,(work.right+work.left-width)/2,(work.bottom+work.top-height)/2,width,height,nullptr,nullptr,instance,nullptr);
    if(!app.window)return 3;
    app.resize();
    app.dc=GetDC(app.window);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize=sizeof pfd;pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;pfd.iLayerType=PFD_MAIN_PLANE;
    int idx=ChoosePixelFormat(app.dc,&pfd);
    if(!idx||!SetPixelFormat(app.dc,idx,&pfd))return 4;
    app.gl=wglCreateContext(app.dc);
    if(!app.gl||!wglMakeCurrent(app.dc,app.gl))return 5;
    terrain(app.landscape);
    for(int i=0;i<4;++i)if(!(app.art[i]=ui::loadPainting(501+i)))return 29;
    if(!app.setFile()&&app.smoke)return 11;
    app.notice=app.g.message;
    if(!app.sound.init(app.smoke)&&app.smoke)return 26;
    if(app.smoke){int result=app.verify();return result||!app.recoverySmoke?result:recoveryChecks(app,true);}
    ShowWindow(app.window,show);UpdateWindow(app.window);
    using clock=std::chrono::steady_clock;
    auto last=clock::now();
    while(app.running) {
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT)return 0;
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(!app.running)break;
        if(IsIconic(app.window)){Sleep(80);last=clock::now();continue;}
        auto now=clock::now();double dt=std::chrono::duration<double>(now-last).count();
        double goal=app.active?1./60.:.15;
        if(dt<goal) {Sleep(1);continue;}
        last=now;
        app.progress(std::min(.16,dt));
        app.sound.update(app.g,app.active&&!app.modal());
        if(!app.frame())return 6;
        if(!SwapBuffers(app.dc))return 7;
    }
    return 0;
}
} // namespace

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int show) {
    if(args&&std::strstr(args,"--cpu-recovery")){
        app.smoke=true;
        if(!app.setFile())return 11;
        return recoveryChecks(app,false);
    }
    app.recoverySmoke=args&&std::strstr(args,"--smoke-recovery");
    app.smoke=args&&std::strstr(args,"--smoke");
    auto com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int code=run(instance,show);
    if(SUCCEEDED(com))CoUninitialize();
    if(app.gl){wglMakeCurrent(nullptr,nullptr);wglDeleteContext(app.gl);}
    if(app.dc)ReleaseDC(app.window,app.dc);
    if(app.window)DestroyWindow(app.window);
    if(code&&!app.smoke) {
        wstring message=L"The OpenGL preview stopped at graphics check "+std::to_wstring(code)+L".";
        MessageBoxW(nullptr,message.c_str(),L"Revolutionary",MB_OK|MB_ICONERROR);
    }
    return code;
}
