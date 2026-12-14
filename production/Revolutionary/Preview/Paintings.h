#pragma once
#include <wincodec.h>
namespace ui {
template<class T> struct ScopedImage {
    T* p=nullptr;
    ~ScopedImage(){ if(p)p->Release(); }
};
inline GLuint loadPainting(int id){
    HMODULE mod=GetModuleHandleW(nullptr);
    auto info=FindResourceW(mod,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
    if(!info)return 0;
    HGLOBAL file=LoadResource(mod,info);
    BYTE* buffer=static_cast<BYTE*>(LockResource(file));
    const DWORD bytes=SizeofResource(mod,info);
    if(!bytes||!buffer)return 0;
    ScopedImage<IWICImagingFactory> factory;
    ScopedImage<IWICStream> stream;
    ScopedImage<IWICBitmapDecoder> decoder;
    ScopedImage<IWICBitmapFrameDecode> frame;
    ScopedImage<IWICFormatConverter> converter;
    UINT w=0,h=0;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
        IID_IWICImagingFactory,reinterpret_cast<void**>(&factory.p)))||
        FAILED(factory.p->CreateStream(&stream.p))||
        FAILED(stream.p->InitializeFromMemory(buffer,bytes))||
        FAILED(factory.p->CreateDecoderFromStream(stream.p,nullptr,WICDecodeMetadataCacheOnLoad,&decoder.p))||
        FAILED(decoder.p->GetFrame(0,&frame.p))||FAILED(frame.p->GetSize(&w,&h))||!w||!h||w>4096||h>4096||
        FAILED(factory.p->CreateFormatConverter(&converter.p))||
        FAILED(converter.p->Initialize(frame.p,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,
               nullptr,0,WICBitmapPaletteTypeCustom)))return 0;
    std::vector<BYTE> px(w*h*4);
    if(FAILED(converter.p->CopyPixels(nullptr,w*4,UINT(px.size()),px.data())))return 0;
    GLuint tex=0;
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    return tex;
}

inline void titlePage(Overlay& h, GLuint painting, bool hasSave, const string& error){
    h.buttons.clear();
    start(h.w,h.h);
    const double w=h.w,H=h.h;
    const double width=std::max(w,H*16./9.),height=width*9./16.;
    const double x=(w-width)*.5, y=(H-height)*.5;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,painting);
    paint(0xffffff);
    glBegin(GL_QUADS);
    glTexCoord2d(0,0);glVertex2d(x,y);
    glTexCoord2d(1,0);glVertex2d(x+width,y);
    glTexCoord2d(1,1);glVertex2d(x+width,y+height);
    glTexCoord2d(0,1);glVertex2d(x,y+height);glEnd();
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    paint(0x071714,248);glVertex2d(0,0);
    paint(0x071714,0);glVertex2d(w*.69,0);glVertex2d(w*.69,H);
    paint(0x071714,248);glVertex2d(0,H);glEnd();
    const double left=w*.065,top=H*.5-210;
    h.star(left+15,top+12);
    h.small.draw(left+48,top+11,"R E V O L U T I O N A R Y",antique,0,2);
    glPushMatrix();glTranslated(left,top+97,0);glScaled(2.24,2.24,1);
    h.title.draw(0,0,"The Return Fare");glPopMatrix();
    rect(left,top+156,380,1,antique);
    h.caption.draw(left,top+188,"Alder Brook, Massachusetts     /     May 1775");
    h.body.draw(left,top+238,"Your son signed a promise in the family name.");
    h.body.draw(left,top+265,"The village has come to collect.");
    h.button(left,top+321,360,"ENTER","Begin a new chapter",VK_RETURN,true);
    if(hasSave)h.button(left,top+374,360,"F9","Continue from your last save",VK_F9);
    if(!error.empty())h.caption.draw(left,top+444,error,red);
    h.regular.draw(left,H-42,"Fictional campaign     /     Windows preview     /     Esc to quit",silver);
}
inline void roster(Overlay& h, const rev::Story& g,GLuint atlas,int id){
    h.buttons.clear();start(h.w,h.h);
    rect(0,0,h.w,h.h,0x0b1815,175);
    const double x=h.w*.5-484,y=h.h*.5-255;
    panel(x,y,968,510);
    h.small.draw(x+34,y+33,"THE COMPANY    /    SERVICE RECORD",antique,0,1.6);
    h.button(x+815,y+14,128,"I","Close",'I');
    const auto *m=g.find(id);
    if(!m)return;
    correspondence::likeness(h,atlas,m,x+38,y+91,280);
    h.title.draw(x+364,y+106,m->name);
    string rank=m->role==rev::Role::Lieutenant?"Lieutenant":m->role==rev::Role::Sergeant?"Sergeant":"Companion";
    h.caption.draw(x+364,y+153,rank+"    /    "+m->trade+"    /    "+m->trait,antique);
    h.body.draw(x+364,y+203,"Loyalty  "+to_string(m->loyalty)+"     Health  "+to_string(m->health),mint);
    if(id<=24) {
        auto& bio=rev::story::profiles[id-1];
        correspondence::prose(h.head,"\""+string(bio.line)+"\"",x+364,y+235,552,82,28,cream);
    }
    if(!m->history.empty())correspondence::prose(h.regular,m->history.back(),x+364,y+342,552,62,21,silver);
    h.button(x+32,y+431,143,"Q","Previous",'Q');
    h.button(x+184,y+431,130,"E","Next",'E');
    if(g.busy(id))h.caption.draw(x+364,y+451,"On a camp shift. Appointments resume after work.",antique);
    else if(g.defense==rev::Defense::Approaching)h.caption.draw(x+364,y+451,"Appointments resume after the defense.",antique);
    else{
        h.button(x+364,y+431,266,"1","Appoint lieutenant",'1');
        h.button(x+645,y+431,270,"2","Appoint sergeant",'2');
    }
}
}
