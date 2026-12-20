#include "RevolutionaryMode.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    constexpr int32 Rate=24000;
    enum class ECue { Musket, Volley, Redcoat, Paper, Ramrod, Lock, Impact };

    // Original mono effects. Each report has its own pressure pulse, filtered
    // powder crack and low, diffuse returns from the tree line. Only a small
    // fixed set of PCM buffers is kept. Each playback gets its own read queue.
    struct FWatchSound
    {
        TArray<int16> PCM;

        explicit FWatchSound(ECue Cue)
        {
            FRandomStream Noise(1775+int32(Cue)*319);
            const bool Report=Cue==ECue::Musket || Cue==ECue::Volley || Cue==ECue::Redcoat;
            TArray<float> Mix;
            Mix.SetNumZeroed(Report?Rate*6/5:Rate/2);
            const auto White=[&](){return 2.f*Noise.FRand()-1.f;};
            const auto Knock=[&](float Start,float Level,float Tone,float Decay)
            {
                const int32 First=int32(Start*Rate);
                float Phase=0,Smoothed=0;
                for(int32 N=First;N<Mix.Num() && Level>.0001f;++N)
                {
                    Smoothed+=.54f*(White()-Smoothed);
                    Mix[N]+=Level*(.48f*Smoothed+.32f*FMath::Sin(Phase)+.2f*FMath::Sin(2.71f*Phase));
                    Phase+=2.f*UE_PI*Tone/Rate;
                    Level*=Decay;
                }
            };
            if(Report)
            {
                const bool Far=Cue==ECue::Redcoat;
                if(Cue==ECue::Musket)Knock(0,.36f,1730,.982f);
                const float Starts[]={.022f,.036f,.078f,.092f,.133f,.221f};
                for(int32 Gun=0;Gun<(Cue==ECue::Volley?6:1);++Gun)
                {
                    const int32 First=int32(Starts[Gun]*Rate);
                    const float Level=Cue==ECue::Volley?.55f+.11f*White():1.f;
                    float Body=0,Dust=0,Rumble=0,Blast=1,Crack=1,Tail=1;
                    const float Pitch=1.f+.08f*White();
                    for(int32 N=First;N<First+Rate*9/10;++N)
                    {
                        const float T=float(N-First)*Pitch/Rate;
                        const float Raw=White();
                        Dust+=(Far?.28f:.82f)*(Raw-Dust);
                        Body+=.105f*(Dust-Body);
                        Rumble+=.023f*(Body-Rumble);
                        const float Pulse=T<.01f?(1.f-430.f*T)*FMath::Exp(-395.f*T):0.f;
                        Mix[N]+=Level*(1.15f*Pulse+Dust*Crack+3.1f*Body*Blast+1.65f*Rumble*Tail);
                        Crack*=.9962f;
                        Blast*=.99911f;
                        Tail*=.99978f;
                    }
                }
                float Return=0;
                for(int32 N=1163;N<Mix.Num();++N)
                {
                    float Echo=.23f*Mix[N-1163];
                    if(N>=3029)Echo-=.17f*Mix[N-3029];
                    if(N>=5297)Echo+=.11f*Mix[N-5297];
                    Return+=.21f*(Echo-Return);
                    Mix[N]+=Return;
                }
            }
            else if(Cue==ECue::Impact)
            {
                Knock(.018f,.88f,129,.9987f);
                Knock(.037f,.35f,306,.998f);
                Knock(.066f,.16f,702,.996f);
            }
            else if(Cue==ECue::Lock)
            {
                Knock(0,.45f,2360,.994f);
                Knock(.047f,.69f,1540,.996f);
                Knock(.053f,.51f,530,.996f);
            }
            else
            {
                const bool Ram=Cue==ECue::Ramrod;
                float Previous=0;
                for(int32 N=0;N<Rate/4;++N)
                {
                    const float Raw=White();
                    const float Fraction=float(N)/(Rate/4);
                    const float Friction=Ram?.065f:.1f;
                    Mix[N]+=Friction*(Raw-Previous)*FMath::Sin(UE_PI*Fraction);
                    Previous=Raw;
                }
                Knock(0,.29f,Ram?870.f:1810.f,.995f);
                Knock(.234f,Ram?.54f:.2f,Ram?385.f:1300.f,.996f);
                if(Ram)Knock(.329f,.36f,524,.997f);
            }
            PCM.Reserve(Mix.Num());
            for(float Sample:Mix)
                PCM.Add(int16(30000.f*Sample/(1.f+FMath::Abs(Sample))));
        }
    };

    void PlayCue(UObject* Context,ECue Cue,float Gain,float Pitch=1.f,const rev::Point* At=nullptr)
    {
        static const FWatchSound Sounds[]={
            FWatchSound(ECue::Musket),FWatchSound(ECue::Volley),FWatchSound(ECue::Redcoat),
            FWatchSound(ECue::Paper),FWatchSound(ECue::Ramrod),FWatchSound(ECue::Lock),FWatchSound(ECue::Impact)};
        const auto& PCM=Sounds[int32(Cue)].PCM;
        auto* Wave=NewObject<USoundWaveProcedural>();
        Wave->SetSampleRate(Rate);
        Wave->NumChannels=1;
        Wave->Duration=float(PCM.Num())/Rate;
        Wave->bLooping=false;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*int32(sizeof(int16)));
        UAudioComponent* Played=nullptr;
        if(At)
        {
            auto* Placement=NewObject<USoundAttenuation>();
            Placement->Attenuation.bSpatialize=true;
            Placement->Attenuation.AttenuationShapeExtents=FVector(1200,0,0);
            Placement->Attenuation.FalloffDistance=12000.f;
            Played=UGameplayStatics::SpawnSoundAtLocation(Context,Wave,FVector(At->x*100.,At->y*100.,148.),
                FRotator::ZeroRotator,Gain,Pitch,0.f,Placement);
        }
        else Played=UGameplayStatics::SpawnSound2D(Context,Wave,Gain,Pitch);
        // A starved procedural wave returns silence indefinitely. Explicitly
        // stop each auto-destroy component when its small tail has drained.
        if(Played)Played->StopDelayed(Wave->Duration/Pitch+.05f);
    }
}

void ARevolutionaryController::WatchAudio()
{
    if(!State.onWatch || !GEngine || !GEngine->UseSound()){HeardTick=-1;return;}
    const auto& Fight=State.patrol;
    const bool Rewound=HeardTick<0 || HeardWave!=Fight.round || HeardTick>Fight.elapsed;
    const bool Audible=!Rewound && !State.paused;
    if(Audible)
    {
        if(Fight.shots>HeardShots && Fight.flash)
        {
            PlayCue(this,ECue::Musket,.91f,.97f+.02f*(Fight.shots%4));
            if(Fight.hitFlash)PlayCue(this,ECue::Impact,.52f);
        }
        if(Fight.volleyShots>HeardVolley && Fight.volleyFlash)
            PlayCue(this,ECue::Volley,.89f,.98f+.012f*(Fight.elapsed%5),&State.band);
        if(Fight.wounded>HeardWound)
            PlayCue(this,ECue::Impact,Fight.hurtFlash?.83f:.34f,.87f);
        if(Fight.reload>HeardReload)PlayCue(this,ECue::Paper,.53f);
        if(HeardReload>rev::skirmish::Reload/2 && Fight.reload<=rev::skirmish::Reload/2)
            PlayCue(this,ECue::Ramrod,.61f);
        if(HeardReload && !Fight.reload && Fight.loaded)PlayCue(this,ECue::Lock,.62f);
    }
    uint32 Flashing=0;
    for(int32 Index=0;Index<int32(Fight.enemies.size());++Index)
    {
        const auto& Soldier=Fight.enemies[Index];
        if(!Soldier.flash)continue;
        const uint32 Bit=1u<<Index;
        Flashing|=Bit;
        if(Audible && !(HeardEnemies&Bit))
            PlayCue(this,ECue::Redcoat,.67f,.9f+.035f*((Index+Soldier.fired)%6),&Soldier.pos);
    }
    HeardTick=Fight.elapsed;HeardWave=Fight.round;HeardShots=Fight.shots;
    HeardVolley=Fight.volleyShots;HeardReload=Fight.reload;
    HeardWound=Fight.wounded;HeardEnemies=Flashing;
}
