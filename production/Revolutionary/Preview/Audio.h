#pragma once
// Embedded PCMs from the original procedural audio bank. No system volume changes.
#ifdef PREVIEW_AUDIO
#include <mmsystem.h>
struct Sound {
    struct Wave {
        const short* pcm=nullptr;
        unsigned frames=0;
        bool open(int id,int channels) {
            HRSRC handle=FindResourceW(nullptr,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
            if(!handle)return false;
            auto raw=static_cast<const unsigned char*>(LockResource(LoadResource(nullptr,handle)));
            DWORD n=SizeofResource(nullptr,handle);
            if(!raw||n<46||std::memcmp(raw,"RIFF",4)||std::memcmp(raw+8,"WAVEfmt ",8)||std::memcmp(raw+36,"data",4))return false;
            unsigned rate=0,bytes=0;
            std::memcpy(&rate,raw+24,4);std::memcpy(&bytes,raw+40,4);
            if(raw[20]!=1||raw[22]!=channels||rate!=48000||raw[34]!=16||bytes!=n-44||bytes%(2*channels))return false;
            pcm=reinterpret_cast<const short*>(raw+44);frames=bytes/(2*channels);
            return frames>0;
        }
    };
    Wave village,cart,dirt[5],boards[5];
    Wave* sole=nullptr;
    unsigned stepCursor=0,townCursor=0,wagonCursor=0;
    int stride=0;
    double walked=0,level=0;
    bool mute=false,ready=false;
    HWAVEOUT output=nullptr;
    static constexpr int chunk=1536;
    struct Bus { short data[chunk*2]={};WAVEHDR head{}; };
    Bus buffers[5]{};
    int oldest=0;
    bool init(bool silent) {
        if(!village.open(1101,2)||!cart.open(1102,1))return false;
        for(int i=0;i<5;i++)if(!dirt[i].open(1111+i,1)||!boards[i].open(1121+i,1))return false;
        if(silent){
            short scratch[chunk*2]={};
            step(.97,true);mix(scratch,1);
            for(short v:scratch)if(v)return true;
            return false;
        }
        WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,48000,48000*4,4,16,0};
        if(waveOutOpen(&output,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)return false;
        for(auto& b:buffers){
            b.head.lpData=(LPSTR)b.data;b.head.dwBufferLength=sizeof b.data;
            if(waveOutPrepareHeader(output,&b.head,sizeof b.head)!=MMSYSERR_NOERROR)return false;
        }
        ready=true;return true;
    }
    void step(double metres,bool wood) {
        walked+=metres;
        if(walked<.92)return;
        walked-=.92;
        sole=(wood?boards:dirt)+stride++%5;stepCursor=0;
    }
    void mix(short* wave,double rolling) {
        for(int i=0;i<chunk;i++){
            level+=std::clamp(rolling-level,-1./7200,1./7200);
            double center=cart.pcm[wagonCursor]*level*.34;
            if(sole&&stepCursor<sole->frames)center+=sole->pcm[stepCursor++]*.62;
            for(int c=0;c<2;c++){
                double out=village.pcm[townCursor*2+c]*.42+center;
                wave[i*2+c]=short(std::clamp(out,-32000.,32000.));
            }
            if(++townCursor>=village.frames)townCursor=0;
            if(level>0&&++wagonCursor>=cart.frames)wagonCursor=0;
        }
    }
    void update(const rev::Village& v,bool active) {
        if(!ready)return;
        double velocity=!v.blocked&&v.wagon>0?.46:0;
        if(auto actor=v.find(v.officer)) {
            const auto cartPos=v.wagonPosition();
            double distance=std::hypot(actor->pos.x-cartPos.x,actor->pos.y-cartPos.y);
            velocity=!v.blocked&&v.wagon>0?std::max(0.,1.-distance/28.):0;
        }
        for(int i=0;i<5;i++) {
            Bus& b=buffers[oldest];
            if(b.head.dwFlags&WHDR_INQUEUE)break;
            if(active&&!v.paused&&!mute)mix(b.data,velocity);
            else std::fill(std::begin(b.data),std::end(b.data),short(0));
            if(waveOutWrite(output,&b.head,sizeof b.head)!=MMSYSERR_NOERROR){ready=false;break;}
            oldest=(oldest+1)%5;
        }
    }
    ~Sound(){
        if(output) {
            waveOutReset(output);
            for(auto& b:buffers)if(b.head.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(output,&b.head,sizeof b.head);
            waveOutClose(output);
        }
    }
};
#else
struct Sound {
    bool ready=false,mute=false;
    bool init(bool){return true;}
    void step(double,bool){}
    void update(const rev::Village&,bool){}
};
#endif

