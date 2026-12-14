#pragma once

// Pixel-snapped text from installed Windows fonts. No bitmap or internet assets.
namespace ui {
using std::string;
using std::to_string;
using scene::Color;
constexpr Color pine=0x122524, dark=0x102020, antique=0xebc880, cream=0xfff5da,
                silver=0xc1d4cb, sage=0x98cba3, red=0xff9e78, mint=0xbde2c2;
void paint(Color c,int a=255) { glColor4ub((c>>16)&255,(c>>8)&255,c&255,(GLubyte)a); }
void rect(double x,double y,double w,double h,Color c,int a=255) {
    paint(c,a); glBegin(GL_QUADS); glVertex2d(x,y); glVertex2d(x+w,y); glVertex2d(x+w,y+h); glVertex2d(x,y+h); glEnd();
}
void diamond(double x,double y,double span,Color c) {
    paint(c);glBegin(GL_QUADS);glVertex2d(x,y-span);glVertex2d(x+span,y);glVertex2d(x,y+span);glVertex2d(x-span,y);glEnd();
}
void panel(double x,double y,double w,double h) {
    rect(x+2,y+3,w,h,0x0e1d16,65);rect(x,y,w,h,dark,239);rect(x,y,3,h,antique);
}
void start(double w,double h) {
    glDisable(GL_DEPTH_TEST);glDisable(GL_FOG);glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,h,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
}
struct Font {
    GLuint tex=0;
    int cw=0,ch=0,widths[96]={},pixels=0;
    double scale=1;
    bool init(double s,int height,bool book,int weight) {
        scale=s;
        pixels=std::max(10,int(std::round(s*height)));
        const int W=1024,H=512;
        HDC dc=CreateCompatibleDC(nullptr);
        if(!dc)return false;
        BITMAPINFO info={};
        info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=W;info.bmiHeader.biHeight=-H;
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
        unsigned char* bmp=nullptr;
        HBITMAP canvas=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&bmp,nullptr,0);
        HFONT faceFont=CreateFontW(-pixels,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,book?L"Georgia":L"Segoe UI");
        if(!canvas||!faceFont||!bmp){if(canvas)DeleteObject(canvas);if(faceFont)DeleteObject(faceFont);DeleteDC(dc);return false;}
        auto prev=SelectObject(dc,canvas),last=SelectObject(dc,faceFont);
        SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);PatBlt(dc,0,0,W,H,BLACKNESS);
        TEXTMETRICW tm{};GetTextMetricsW(dc,&tm);
        cw=W/16;ch=H/6;
        for(int i=0;i<96;i++){
            wchar_t ch0=(wchar_t)(i+32);
            SIZE dim{};GetTextExtentPoint32W(dc,&ch0,1,&dim);
            widths[i]=int(dim.cx);
            TextOutW(dc,(i%16)*cw+2,(i/16)*ch+(ch-int(tm.tmHeight))/2,&ch0,1);
        }
        GdiFlush();
        std::vector<unsigned char> alpha(W*H);
        for(int i=0;i<W*H;i++)alpha[i]=bmp[4*i+1];
        SelectObject(dc,last);SelectObject(dc,prev);DeleteObject(faceFont);DeleteObject(canvas);DeleteDC(dc);
        if(!tex)glGenTextures(1,&tex);
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,W,H,0,GL_ALPHA,GL_UNSIGNED_BYTE,alpha.data());
        return tex && glGetError()==GL_NO_ERROR;
    }
    int glyph(unsigned char c)const{return c>=32&&c<127?c-32:31;}
    double width(const string& str,double spacing=0) const {
        double t=0;
        for(unsigned char c:str)t+=widths[glyph(c)]/scale+spacing;
        return t;
    }
    void draw(double x,double y,const string& str,Color c=cream,int align=0,double spacing=0,double limit=0) const {
        string fitted=str;
        if(limit>0 && width(fitted,spacing)>limit) {
            while(!fitted.empty()&&width(fitted+"...",spacing)>limit)fitted.pop_back();
            fitted+="...";
        }
        x-=align*width(fitted,spacing)*.5;
        paint(c);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,tex);glBegin(GL_QUADS);
        double b=std::round(scale*y-ch*.5)/scale;
        for(unsigned char code:fitted) {
            int i=glyph(code);
            double a=std::round(scale*x-2)/scale;
            int clip=std::min(cw,widths[i]+4);
            double u=(i%16)*cw/1024.,v=(i/16)*ch/512.,u2=u+clip/1024.,v2=v+ch/512.;
            double x2=a+clip/scale,y2=b+ch/scale;
            glTexCoord2d(u,v);glVertex2d(a,b);glTexCoord2d(u2,v);glVertex2d(x2,b);
            glTexCoord2d(u2,v2);glVertex2d(x2,y2);glTexCoord2d(u,v2);glVertex2d(a,y2);
            x+=widths[i]/scale+spacing;
        }
        glEnd();glDisable(GL_TEXTURE_2D);
    }
};
struct Button {double x,y,w,h;int key;bool hit(double a,double b)const{return a>=x&&a<=x+w&&b>=y&&b<=y+h;}};
struct Overlay {
    Font small,regular,caption,body,head,title;
    double scale=0,w=0,h=0,mx=0,my=0;
    std::vector<Button> buttons;
    bool resize(int width,int height) {
        double target=std::min({double(width)/1312.,double(height)/685.,2.});
        w=width/target;h=height/target;
        if(std::abs(scale-target)<.035) {
            w=width/scale;h=height/scale;
            return true;
        }
        scale=target;
        return small.init(scale,13,false,600)&&regular.init(scale,15,false,400)
            &&caption.init(scale,16,false,600)&&body.init(scale,18,false,600)
            &&head.init(scale,23,true,400)&&title.init(scale,29,true,400);
    }
    int action(int x,int y)const{
        for(const auto& b:buttons)if(b.hit(x/scale,y/scale))return b.key;
        return 0;
    }
    void star(double x,double y)const{
        glPushMatrix();glTranslated(x,y,0);paint(antique);
        glBegin(GL_TRIANGLE_FAN);glVertex2d(0,0);
        for(int i=0;i<=16;i++){double a=i*scene::pi/8,r=i%2?4.:i%4?10.:17.;glVertex2d(r*std::cos(a),r*std::sin(a));}
        glEnd();glPopMatrix();diamond(x,y,3,dark);
    }
    bool button(double x,double y,double width,const string& key,const string& label,int code,bool prominent=false) {
        Button b{x,y,width,41,code};buttons.push_back(b);
        bool hot=b.hit(mx,my);
        Color bg=hot?0xfce0a7:prominent?0xe8be73:0x243b38;
        rect(x,y,width,41,bg);
        rect(x,y+40,width,1,hot?cream:0x52655b);
        double s=std::max(21.,small.width(key)+12);
        rect(x+9,y+9,s,23,hot||prominent?0xc99e54:pine);
        small.draw(x+9+s/2,y+20,key,hot||prominent?dark:antique,1);
        caption.draw(x+17+s,y+20,label,hot||prominent?dark:cream,0,0,width-s-20);
        return hot;
    }
    void marker(const scene::View& cam,scene::V pos,const string& str,Color c)const{
        auto pt=cam.screen(pos);double x=pt.x/scale,y=pt.y/scale;
        double wide=small.width(str,.6)+24;
        if(x<wide*.5||x>w-wide*.5||y<112||y>h-116)return;
        rect(x-wide*.5,y-37,wide,25,pine,230);
        small.draw(x,y-25,str,c,1,.6);
        rect(x-.75,y-12,1.5,10,c);diamond(x,y-2,3,c);
    }
    void handbook(const rev::Story& g) {
        rect(0,0,w,h,0x091714,140);
        double x=w/2-490,y=h/2-277;
        panel(x,y,980,554);
        title.draw(x+31,y+36,"The village ledger");
        small.draw(x+938,y+38,"F1    RETURN",antique,2,1.);
        rect(x+30,y+70,920,1,0x4b655e);
        auto line=[&](double px,int row,const string& key,const string& info){
            double cy=y+101+row*28;
            small.draw(px,cy,key,antique);
            regular.draw(px+88,cy,info,cream,0,0,353);
        };
        double a=x+31,b=x+504;
        line(a,0,"WASD","Pan or walk. Use the mouse to look around.");
        line(a,1,"WHEEL","Zoom in command view. Home resets the view.");
        line(a,2,"RIGHT","Send the company to a point in command view.");
        line(a,3,"TAB / Q","Enter or leave officer view / switch officer.");
        line(a,4,"SPACE / Z","Tactical pause / quarter speed.");
        line(a,5,"F5 / F9","Save / reload the latest village.");
        if(g.occupied()){
            line(a,6,"N","Open the refuge journal. Close to advance time.");
            line(a,7,"1 / 2 / 3","Choose a proposal or an available fallback.");
        }else{
        line(a,6,"1 / 2 / 3 / 4","Build a farm, timber yard, workshop or house.");
        line(a,7,"R / T","Recruit a worker / pay for an outside recruit.");
        }
        line(a,8,"I / P","Company records / appoint the next sergeant.");
        line(a,9,"N / G","Petitions / commission after the chapter.");
        line(a,10,"U","Toggle funding for the newest general.");
        if(g.recovery.active()){
            line(a,11,"O","Review the recovery journal.");
            line(a,12,"N / C / F","Return options / crossing / fall back.");
        }else{
        line(a,11,"H / L / J","Protect the harvest, raise a levy or give relief.");
        line(a,12,"X / B / C","Toggle road / start defense / rally at bridge.");
        }
        if(g.occupied())line(b,11,"REFUGE",to_string(g.recovery.camp.food)+" food   /   "+to_string(g.recovery.camp.ammunition)+" supplies");
        else line(b,11,"V","Wagon policy     "+string(g.priority==1?"Camp first":g.priority==2?"Keep reserves":"Balanced"));
#ifdef PREVIEW_AUDIO
        if(g.occupied())line(b,12,"M","Toggle audio.");
        else line(b,12,"K / M","Collect supplies at camp / toggle audio.");
#endif
        line(b,0,"FOUNDER","Elias Mercer   /   Village headquarters");
        auto profile=[&](int row,rev::Role role,const string& label) {
            auto p=g.find(g.officerId(role));
            line(b,row,label,p?p->name+"   /   "+to_string(p->health)+" health   /   "+to_string(p->loyalty)+" loyalty":"Vacant");
            if(p)line(b,row+1,"",p->relation+"   /   "+p->trade+"   /   "+p->trait);
        };
        profile(1,rev::Role::Lieutenant,"LT");
        profile(3,rev::Role::Sergeant,"SGT");
        line(b,5,"SUPPORT",to_string(g.support)+"%   /   Council ready in "+to_string((g.cooldown+19)/20)+"s");
        line(b,6,"CAMP",to_string(g.army.food)+" food   /   "+to_string(g.army.ammunition)+" supplies");
        line(b,7,"WAGON",to_string(g.cargo.food)+" food   /   "+to_string(g.cargo.ammunition)+" supplies");
        line(b,8,"ALLIES",to_string(g.forces.size())+(g.forces.size()==1?" independent command":" independent commands"));
        if(!g.forces.empty()){
            auto& f=g.forces.back();auto p=g.find(f.strategy.leader);
            line(b,9,"LATEST",p && p->health?p->name+"   /   "+(f.funded?"funded":"unfunded"):"No active commander");
            line(b,10,"OBJECTIVE",f.objective);
        }
        rect(x+30,y+467,920,1,0x4b655e);
        if(g.recovery.active() && (g.recovery.phase!=rev::recovery::Phase::Complete || g.recovery.repairHold))regular.draw(x+31,y+494,g.recoveryObjective(),cream,0,0,917);
        else regular.draw(x+31,y+494,"Carried   "+to_string(g.pack.food)+" food, "+to_string(g.pack.ammunition)+" supplies.    K collects from camp. Rally on the bridge for 60 points in 45 seconds.",cream);
        regular.draw(x+31,y+521,"Commissioned allies choose their own objectives. They stay mobilized and leave your direct control.",silver);
    }
    void draw(const rev::Story& g,const scene::View& cam,double mouseX,double mouseY,bool help,const string& notice) {
        start(w,h);buttons.clear();
        const bool first=g.officer!=0,battle=g.defense==rev::Defense::Approaching;
        mx=first?-1:mouseX/scale;my=first?-1:mouseY/scale;
        bool showingToast=!notice.empty();
        const auto& r=g.recovery;
        const bool recovering=r.active() && (r.phase!=rev::recovery::Phase::Complete || r.repairHold);
        const bool opening=r.enabled && !r.active() && g.page==4 && !g.hold && (battle||g.defense==rev::Defense::Quiet);
        if(!first){
            if(g.occupied())marker(cam,scene::at(rev::recovery::Refuge,2.),"REFUGE",antique);
            auto cp=cam.screen(scene::at(rev::Crossing,1.));
            auto wp=cam.screen(scene::at(g.wagonPosition(),2.22));
            if(!battle&&std::abs(cp.x-wp.x)>116*scale&&std::hypot(g.band.x-38.,g.band.y)>7.)
                marker(cam,scene::at(rev::Crossing,1.),"CROSSING",antique);
            marker(cam,scene::at(g.wagonPosition(),2.22),g.blocked?"HALTED":"WAGON",g.blocked?red:cream);
        }
        const double top=first?57:74;
        rect(0,0,w,top,pine,245);rect(0,top-2,w,2,0xc6a05d);
        star(34,top*.5);
        if(first) {
            const auto* p=g.find(g.officer);
            if(p){
                head.draw(63,26,p->name);
                small.draw(315,28,p->role==rev::Role::Lieutenant?"LIEUTENANT":"SERGEANT",antique,0,1.);
                caption.draw(463,28,to_string(p->health)+" health",mint);
                caption.draw(593,28,to_string(p->loyalty)+" loyalty",silver);
            }
            small.draw(w-204,28,"BAND    "+to_string(g.count())+" / 100",cream,2,1);
        } else {
            title.draw(63,26,"Revolutionary");
            small.draw(65,54,g.occupied()?"RIDGE CAMP":"MASSACHUSETTS",antique,0,2.3);
            struct Stat{const char* label;int value;};
            Stat info[]={{"FOOD",g.town.food},{"TIMBER",g.town.timber},{"FUNDS",g.town.funds},{"EQUIPMENT",g.town.arms},{"SUPPLIES",g.town.ammunition},{"WORKERS",g.workers()},{"BAND",g.count()}};
            if(g.occupied()){
                info[0]={"FOOD",r.camp.food};info[1]={"SUPPLIES",r.camp.ammunition};
                info[2]={"ESCAPED",int(r.members.size())};info[3]={"SUPPORT",g.support};
                info[4]={"AWAY (S)",r.occupiedTicks/rev::Hz};info[5]={"SHIFT (S)",(r.shiftRemaining+19)/20};
            }
            double gap=(w-435)/7.;
            for(int i=0;i<7;i++){
                double x=256+i*gap;
                rect(x,17,1,40,0x425950);
                small.draw(x+17,21,info[i].label,antique,0,1);
                head.draw(x+17,48,to_string(info[i].value)+(i==6?" / 100":""),cream);
            }
        }
        char tick[40];int time=g.ticks/rev::Hz;
        std::snprintf(tick,sizeof tick,"%02d:%02d",time/60,time%60);
        rect(w-177,top*.5-15,1,30,0x425950);
        small.draw(w-158,top*.5,(g.paused||help)?"PAUSED":g.slow?"SLOW":"LIVE",(g.paused||help)?antique:sage,0,1.2);
        body.draw(w-26,top*.5,tick,cream,2);
        double base=h-91;
        if(recovering){
            const double span=std::min(732.,w-442.);
            const double at=(w-span)/2;
            panel(at,top+16,span,76);
            small.draw(at+18,top+36,g.occupied()?"AFTER THE CROSSING   /   OCCUPIED":"AFTER THE CROSSING",antique,0,1.3);
            caption.draw(at+18,top+62,g.recoveryObjective(),cream,0,0,span-36);
            if(r.returning || r.shiftRemaining || r.repairHold){
                double done=r.returning?r.returnTicks/double(rev::recovery::ReturnTicks):
                    r.shiftRemaining?1.-r.shiftRemaining/double(rev::recovery::ShiftTicks):1.-r.repairHold/double(rev::recovery::RoofTicks);
                rect(at+18,top+79,span-36,5,0x4b655e);rect(at+18,top+79,(span-36)*std::clamp(done,0.,1.),5,sage);
            }
            if(!first)buttons.push_back({at,top+16,span,76,'N'});
        }else if(battle) {
            double x=w/2-222,y=top+16;
            panel(x,y,444,68);
            caption.draw(x+18,y+19,"Hold the crossing",cream);
            caption.draw(x+426,y+19,to_string(std::max(0,45-g.raid/rev::Hz))+"s   /   "+to_string(g.pressure)+" of 60",antique,2);
            rect(x+18,y+39,408,8,0x3e514b);
            rect(x+18,y+39,408*std::clamp(g.pressure/60.,0.,1.),8,sage);
        } else if(!first){
            panel(22,top+20,315,81);
            small.draw(39,top+42,"THE RETURN FARE   /   N",antique,0,1.5);
            string stage=opening?"Defend or withdraw":g.page==6?"Village record":g.scene().title;
            head.draw(39,top+73,stage,cream,0,0,275);
            buttons.push_back({22,top+20,315,81,'N'});
            button(22,top+109,153,"I","Company",'I');
            button(183,top+109,154,"K","To camp",'K');
            if(r.active())button(22,top+159,315,"O","Recovery record",'O');
        }
        if(battle&&opening&&!first)button(22,top+18,227,"N","Leave the crossing",'N');
        if(!first) {
            double x=22,y=base-86;
            panel(x,y,297,70);
            small.draw(x+17,y+19,recovering?"WAGON STRANDED   /   N":g.closed()?"WAGON WAITING  /  N":g.blocked?"ROAD CLOSED   /   X TO REOPEN":g.wagon>=440?"WAGON RETURNING":"SUPPLY ROAD",g.blocked?red:antique,0,1);
            string cargo=to_string(g.cargo.food)+" food     "+to_string(g.cargo.ammunition)+" supplies";
            regular.draw(x+17,y+42,cargo,cream);
            rect(x+17,y+57,261,3,0x526a61);
            double dist=std::clamp(g.wagonPosition().x/56.,0.,1.);
            rect(x+17,y+57,261*dist,3,mint);
            diamond(x+17+261*dist,y+58,4,cream);
        }
        if(g.delay>0&&!first) {
            string s="COURIER   /   "+to_string((g.delay+19)/20)+"s";
            rect(w-193,top+20,170,35,pine,230);small.draw(w-108,top+37,s,antique,1,1.);
        }
        rect(0,base,w,91,dark,245);rect(0,base,w,1,0x9c875a);
        string tip;
        if(!first){
            double gap=(w-44)/9.,y=base+13;
            auto slot=[&](int n,const char* key,const char* name,int code,const string& detail,bool highlight=false) {
                if(button(22+n*gap,y,gap-7,key,name,code,highlight))tip=detail;
            };
            if(recovering){
                slot(0,"N","Journal",'N',g.recoveryObjective(),true);
                slot(1,"I","Company",'I',"Read service records.");
                slot(2,"TAB","Officer",VK_TAB,"Take the field as a serving officer.");
                slot(3,"F1","Ledger",VK_F1,"Inspect the separate stores.");
                slot(4,"F5","Save",VK_F5,"Save the recovery chapter.");
                slot(5,"F9","Load",VK_F9,"Restore the last save.");
                slot(6,"Space",g.paused?"Resume":"Pause",VK_SPACE,"Toggle tactical pause.");
                if(r.returning){
                    slot(7,"F","Fall back",'F',"Regroup at the refuge and reset the hold.");
                    slot(8,"C","To bridge",'C',"Order the personal company to the crossing.",true);
                }
                regular.draw(24,h-18,tip.empty()?"N  Journal       WASD  Pan       Wheel  Zoom       Space  Pause":tip,silver,0,0,w-510);
            }else{
            slot(0,"1","Farm",'1',"Farm    35 timber, 20 funds, 3 jobs.");
            slot(1,"2","Timber",'2',"Timber yard    25 timber, 15 funds, 4 jobs.");
            slot(2,"3","Workshop",'3',"Workshop    55 timber, 45 funds, 4 jobs.");
            slot(3,"4","House",'4',"House    30 timber, 15 funds, 4 new workers.");
            slot(4,"R","Local",'R',"Enlist one worker    2 funds, 2 food, 1 equipment, 6 supplies.");
            slot(5,"T","Outsider",'T',"Preserve local labor    12 funds, 2 food, 1 equipment, 6 supplies.");
            slot(6,"TAB","Officer",VK_TAB,"Take the field as an appointed officer.");
            slot(7,"F1","Ledger",VK_F1,"See the council, appointments, controls and independent commands.");
            if(!battle && (g.page<4||g.page==5||(g.page==4&&(g.hold||g.defense==rev::Defense::Won))))
                slot(8,"N","Petitions",'N',g.objective().empty()?"Settle the next village petition.":g.objective(),true);
            else if(!battle)slot(8,"B","Defend",'B',"Start a 45-second defense of the crossing.",true);
            else slot(8,"C","To bridge",'C',"Send only the personal company to hold the crossing.",true);
            regular.draw(24,h-18,tip.empty()?"C  To bridge      K  To camp      WASD  Pan      Wheel  Zoom      Home  Recenter":tip,silver,0,0,w-510);
            }
        } else {
            head.draw(25,base+28,"Field command",cream);
            if(!battle){
                small.draw(w-24,base+24,g.blocked?"WAGON STOPPED":"CROSSING    "+to_string(int(std::hypot(g.find(g.officer)->pos.x-38,g.find(g.officer)->pos.y)))+" m",antique,2,1.1);
            }
            regular.draw(25,base+64,recovering?"WASD  Walk    Tab  Overhead    N  Journal    C  To bridge    F  Fall back":"WASD  Walk     Mouse  Look     Q  Switch officer     Tab  Overhead     C  Send band to bridge     F1  Ledger",silver);
            rect(w*.5-3,h*.5-1,6,2,cream,195);rect(w*.5-1,h*.5-3,2,6,cream,195);
        }
        regular.draw(w-24,h-18,"Space  Pause     Z  Slow     F5  Save     F9  Load",antique,2);
        if(showingToast){
            double wide=std::min(w-680.,caption.width(notice)+40.);
            double y=base-51.;
            rect((w-wide)*.5,y,wide,37,pine,238);
            caption.draw(w*.5,y+18,notice,cream,1,0,wide-28.);
        }
        if(help)handbook(g);
    }
};
} // namespace ui
