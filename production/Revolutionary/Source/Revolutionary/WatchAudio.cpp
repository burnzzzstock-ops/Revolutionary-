#include "RevolutionaryMode.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include <cmath>

namespace
{
    constexpr int32 Rate=24000;
    enum class ECue { Musket, Volley, Redcoat, Paper, Ramrod, Lock, Impact,
                      Hooves, Axle, Birds, Leaves, Loading, Unload };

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
            Mix.SetNumZeroed(Report?Rate*6/5:Cue>=ECue::Birds?Rate:Rate/2);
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
            // Frequency glides and short, softened attacks distinguish the
            // wooden axle, the birds above the road and the depot bell.
            const auto Glide=[&](float Start,float Duration,float Level,float Low,float High,float Bend)
            {
                float Phase=0;
                const int32 First=int32(Start*Rate),Count=int32(Duration*Rate);
                for(int32 N=0;N<Count && N+First<Mix.Num();++N)
                {
                    const float T=float(N)/Count;
                    const float Arc=FMath::Sin(UE_PI*T);
                    Phase+=2.f*UE_PI*(Low+(High-Low)*T+Bend*Arc)/Rate;
                    Mix[N+First]+=Level*Arc*Arc*(FMath::Sin(Phase)+.18f*FMath::Sin(2.f*Phase));
                }
            };
            if(Cue==ECue::Hooves)
            {
                Knock(0,.68f,108,.9982f);
                Knock(.014f,.31f,415,.993f);
                Knock(.153f,.49f,146,.998f);
                Knock(.172f,.21f,510,.992f);
            }
            else if(Cue==ECue::Axle)
            {
                Knock(.016f,.28f,84,.9991f);
                Glide(0,.28f,.13f,262,167,54);
                Glide(.095f,.26f,.052f,542,331,-33);
                Knock(.263f,.19f,221,.998f);
            }
            else if(Cue==ECue::Birds)
            {
                Glide(.014f,.117f,.12f,2260,3120,350);
                Glide(.171f,.21f,.09f,3080,2040,390);
                Glide(.59f,.121f,.055f,2140,2880,620);
            }
            else if(Cue==ECue::Leaves)
            {
                float Wind=0,Leaf=0;
                for(int32 N=0;N<Mix.Num();++N)
                {
                    const float T=float(N)/Rate;
                    Leaf+=.51f*(White()-Leaf);
                    Wind+=.19f*(Leaf-Wind);
                    Mix[N]=.14f*(Leaf-Wind)*FMath::Sin(UE_PI*T)*(.6f+.4f*FMath::Sin(33.f*T));
                }
            }
            else if(Cue==ECue::Loading)
            {
                Knock(.011f,.58f,138,.9985f);
                Knock(.076f,.39f,222,.997f);
                Knock(.22f,.32f,1170,.996f);
                Knock(.249f,.26f,1830,.995f);
            }
            else if(Cue==ECue::Unload)
            {
                Knock(.01f,.62f,104,.9989f);
                Knock(.18f,.45f,178,.9986f);
                for(int32 N=Rate/4;N<Rate;++N)
                {
                    const float T=float(N-Rate/4)/Rate;
                    Mix[N]+=.23f*FMath::Exp(-6.2f*T)*
                        (FMath::Sin(2.f*UE_PI*735.f*T)+.32f*FMath::Sin(2.f*UE_PI*1610.f*T));
                }
            }
            else if(Report)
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
            FWatchSound(ECue::Paper),FWatchSound(ECue::Ramrod),FWatchSound(ECue::Lock),FWatchSound(ECue::Impact),
            FWatchSound(ECue::Hooves),FWatchSound(ECue::Axle),FWatchSound(ECue::Birds),
            FWatchSound(ECue::Leaves),FWatchSound(ECue::Loading),FWatchSound(ECue::Unload)};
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
            const bool Nearby=Cue>=ECue::Hooves;
            Placement->Attenuation.AttenuationShapeExtents=FVector(Nearby?650.:1200.,0,0);
            Placement->Attenuation.FalloffDistance=Nearby?4600.f:12000.f;
            const double Z=Cue==ECue::Birds?540.:Cue==ECue::Hooves?18.:148.;
            Played=UGameplayStatics::SpawnSoundAtLocation(Context,Wave,FVector(At->x*100.,At->y*100.,Z),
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
    if(!State.onWatch || !GEngine || !GEngine->UseSound()){HeardTick=RaidSound=-1;return;}
    // The encounter clock stops at capture. Use chapter time for the tow and
    // listen for changes in the manifest even between simulation ticks.
    const bool Towing=rev::spoils::hauling(State.loot);
    const int32 Cargo=Towing?rev::spoils::Scouts+1:
        rev::spoils::loaded(State.loot)?rev::spoils::used(State.loot):0;
    const int32 Now=State.ticks;
    if(!State.paused && RaidSound>=0 && RaidSound<=Now)
    {
        if(State.hasRangers() && Now>RaidSound) {
            const auto& Line=State.rangingPatrol;
            const auto& Post=State.courier;
            const auto Location=rev::ranging::centre(Line);
            if(Line.flash && Now-RaidSound>=7-Line.flash)PlayCue(this,ECue::Volley,.64f,.93f,&Location);
            if((Post.phase==rev::relief::Phase::Riding || Post.phase==rev::relief::Phase::Dispatch ||
                Post.phase==rev::relief::Phase::Guiding || Post.phase==rev::relief::Phase::Returning) && Now/6>RaidSound/6) {
                const auto At=rev::relief::position(Post,Post.rider);
                PlayCue(this,ECue::Hooves,.41f,1.02f+.04f*(Now/6%3),&At);
            }
            if(!State.aiding())for(const auto& Foe:Line.fight.enemies)
                if(Foe.flash && Now-RaidSound>=7-Foe.flash)PlayCue(this,ECue::Redcoat,.48f,.95f,&Foe.pos);
        }
        if(Cargo>HeardCargo)
            PlayCue(this,ECue::Loading,.44f,.92f+.018f*Cargo,&State.op.wagon);
        if(HeardCargo && State.loot.delivered)
            PlayCue(this,ECue::Unload,.46f,1.f,&rev::Depot);
        if(State.party.active && Now>RaidSound)
        {
            FRandomStream Variation(Now);
            const auto PitchShift=[&](){return .89f+.22f*Variation.FRand();};
            const auto Crossed=[&](int32 Period){return Now/Period!=RaidSound/Period;};
            // Begin a short pair of beats at the current team location.
            // Never replay a backlog of missed steps after a frame hitch.
            if(State.op.active() || (Towing && !rev::inventory::nearby(State.tow,HeardTow,.01)))
            {
                const auto Cart=Towing?State.tow:State.op.wagon;
                const double Heading=Towing?State.towYaw*.017453292519943295:0.;
                const rev::Point TeamAt{Cart.x+2.6*std::cos(Heading),Cart.y+2.6*std::sin(Heading)};
                const bool Bolting=!Towing && State.op.revealed;
                if(Crossed(Bolting?7:9))
                    PlayCue(this,ECue::Hooves,Bolting?.37f:.29f,PitchShift(),&TeamAt);
                if(Crossed(31) && Variation.FRand()>.23f)
                    PlayCue(this,ECue::Axle,.33f,PitchShift(),&Cart);
            }
            const auto Here=State.scoutPosition();
            if(State.counterattack.alliedFlash && Now-RaidSound>=7-State.counterattack.alliedFlash) {
                const auto Line=rev::ranging::centre(State.rangingPatrol);
                PlayCue(this,ECue::Volley,.74f,.91f,&Line);
            }
            if(State.detachment.flash && rev::sawyer::visible(State.detachment) &&
                Now-RaidSound>=7-State.detachment.flash) {
                const auto Line=rev::sawyer::position(State.detachment,8);
                PlayCue(this,ECue::Volley,.72f,.94f,&Line);
            }
            if(Here.y< -16. && !State.pursuit.active() && !(State.op.active() && State.op.revealed))
            {
                const rev::Point Trees{Here.x+32.*Variation.FRand()-16.,Here.y-3.-9.*Variation.FRand()};
                if(Crossed(139) && Variation.FRand()>.32f)
                    PlayCue(this,ECue::Birds,.21f,PitchShift(),&Trees);
                if(Crossed(59) && Variation.FRand()>.4f)
                    PlayCue(this,ECue::Leaves,.32f,PitchShift(),&Trees);
            }
        }
    }
    HeardTow=State.tow;
    HeardCargo=Cargo;
    RaidSound=Now;
    const auto& Fight=State.fieldFight();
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
        {
            const auto Origin=State.party.active?State.scoutPosition():State.band;
            PlayCue(this,ECue::Volley,.89f,.98f+.012f*(Fight.elapsed%5),&Origin);
        }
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
