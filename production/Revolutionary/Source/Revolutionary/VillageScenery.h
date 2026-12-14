#pragma once
#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// Cosmetic batches only. In stage space +X follows the road. All inputs are metres.
namespace rev::scenery {
class FPlanting
{
    enum EShape : uint32 { Box, Round, Taper, Crown };
    TMap<uint32,TArray<FTransform>> Groups;
    TArray<FTransform> Greens;
    TMap<uint32,FVector2D> Fields;

    void Put(EShape Shape,uint32 RGB,FVector P,FVector D,FRotator R=FRotator::ZeroRotator)
    {
        Groups.FindOrAdd((uint32(Shape)<<24)|RGB).Emplace(R,P*100.,D);
    }
    void Beam(FVector A,FVector B,double Width,uint32 RGB,EShape Shape=Round)
    {
        const FVector V=B-A;
        const FRotator R=FRotationMatrix::MakeFromZ(V.GetSafeNormal()).Rotator();
        Put(Shape,RGB,(A+B)*.5,{Width,Width,V.Size()},R);
    }
public:
    // One draw group per shape and pigment, shared across every field in a rebuild.
    void Commit(AActor* Stage, UMaterialInterface* Tint, TArray<TObjectPtr<UStaticMeshComponent>>* Lots=nullptr)
    {
        if (!Stage || !Stage->GetRootComponent() || Groups.IsEmpty()) return;
        const TCHAR* Names[]={TEXT("Cube"),TEXT("Cylinder"),TEXT("Cone"),TEXT("Sphere")};
        UStaticMesh* Shapes[4]={};
        auto* Soil=Fields.IsEmpty()?nullptr:LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/Revolutionary/Landscape/M_RV_Furrow.M_RV_Furrow"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if (Soil && !Soil->CheckMaterialUsage(MATUSAGE_InstancedStaticMeshes)) Soil=nullptr;
        if (Soil) UE_LOG(LogTemp,Display,TEXT("RV_TILLED material=%s plots=%d"),*Soil->GetName(),Fields.Num());
        if (Tint && !Tint->CheckMaterialUsage(MATUSAGE_InstancedStaticMeshes)) Tint=nullptr;
        for (auto& Pair:Groups)
        {
            const uint32 K=Pair.Key>>24, RGB=Pair.Key&0xffffffu;
            if (!Shapes[K])
            {
                const FString Path=FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Names[K],Names[K]);
                Shapes[K]=LoadObject<UStaticMesh>(nullptr,*Path);
            }
            if (!Shapes[K]) continue;
            auto* Batch=NewObject<UInstancedStaticMeshComponent>(Stage);
            Batch->SetupAttachment(Stage->GetRootComponent());
            Batch->SetMobility(EComponentMobility::Movable);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetStaticMesh(Shapes[K]);
            Batch->SetCastShadow(Pair.Value.Num()<1000 && K!=Taper);
            const auto* Center=Fields.Find(RGB);
            if (auto* MID=Batch->CreateDynamicMaterialInstance(0,Center && Soil?Soil:Tint))
            {
                if (Center && Soil)
                    MID->SetVectorParameterValue(TEXT("Approach"),FLinearColor(float(Center->X),float(Center->Y),1.f));
                else
                    MID->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
                        FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB))));
            }
            Batch->AddInstances(Pair.Value,false,false,false);
            Batch->RegisterComponent();
            if (Lots) Lots->Add(Batch);
        }
        Groups.Reset();
        Fields.Reset();
        if (!Greens.IsEmpty())
        {
            auto* Model=LoadObject<UStaticMesh>(nullptr,
                TEXT("/Game/Revolutionary/Landscape/Woodland/SM_RV_Greens.SM_RV_Greens"));
            if (Model && Model->GetMaterial(0))
            {
                auto* Beds=NewObject<UInstancedStaticMeshComponent>(Stage);
                Beds->SetupAttachment(Stage->GetRootComponent());
                Beds->SetMobility(EComponentMobility::Movable);
                Beds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Beds->SetCanEverAffectNavigation(false);
                Beds->SetStaticMesh(Model);
                Beds->SetCastShadow(true);
                Beds->AddInstances(Greens,false,false,false);
                Beds->RegisterComponent();
                if (Lots) Lots->Add(Beds);
                UE_LOG(LogTemp,Display,TEXT("RV_CROPS mesh=%s count=%d"),*Model->GetName(),Beds->GetInstanceCount());
            }
            Greens.Reset();
        }
    }

    // The occupied strip is inside the house's reserved footprint. Keep the
    // three steps, the crew approach and all four standing positions free.
    void DoorYard(double X,double Y)
    {
        const int32 Seed=FMath::RoundToInt(349*X+131*Y);
        FRandomStream Stream(Seed);
        const double Front=Y<0?1.:-1.;
        const double Hand=(Seed&1)?1.:-1.;
        const double Left=X-Hand*2.31;
        const double Right=X+Hand*2.36;
        const double Edge=Y+Front*3.43;
        for (double End:{-1.,1.})
        {
            Put(Box,0x583a29,{Right+End*.87,Edge,.35},{.09,.16,.7});
            Put(Box,0x795234,{Left,Edge+End*.36,.145},{2.34,.055,.245});
            Put(Box,0x61412a,{Left+End*1.14,Edge,.145},{.06,.69,.245});
        }
        // Firewood under one window. Dark bark, sawn ends toward the lane.
        for (int32 Row=0;Row<4;++Row)
            for (int32 N=0;N<10-Row;++N)
            {
                const double At=Right+(N-(9-Row)*.5)*.156;
                const double Tip=Y+Front*(3.64+.16*Stream.FRand());
                const double Z=.095+.138*Row;
                Beam({At,Y+Front*3.,Z},{At,Tip,Z},.155,N%2?0x583a29:0x795234);
                Beam({At,Tip,Z},{At,Tip+Front*.01,Z},.127,0xd0a56b);
            }
        Put(Box,0x513824,{Left,Edge,.1},{2.26,.66,.20});
        const uint32 Blossom[]={0xe7bd5d,0xf6e3c1,0xae5d46};
        for (int32 N=0;N<21;++N)
        {
            const FVector Root(Left+Stream.FRandRange(-1.04f,1.04f),Edge+Stream.FRandRange(-.24f,.24f),.20);
            const FVector Tip=Root+FVector(.05*Stream.FRand(),.025,.19+.27*Stream.FRand());
            Beam(Root,Tip,.014,0x657438);
            for (int32 J=0;J<4;++J)
            {
                const double Spin=J*2.4+N*.72;
                Put(Crown,J%2?0x657438:0x7b873e,Root+FVector(.067*FMath::Cos(Spin),.067*FMath::Sin(Spin),.055+.043*J),
                    {.207,.081,.033},FRotator(31.,FMath::RadiansToDegrees(Spin),0.));
            }
            const uint32 Color=Blossom[(uint32(Seed)+N%2)%3];
            for (int32 J=0;J<5;++J)
            {
                const double Angle=J*1.256637;
                Put(Crown,Color,Tip+FVector(.036*FMath::Cos(Angle),.036*FMath::Sin(Angle),.007),
                    {.055,.054,.036});
            }
            Put(Crown,0xc8ae58,Tip+FVector(0,0,.02),{.049,.048,.036});
        }
    }

    void Field(double X,double Y)
    {
        FRandomStream Seed(1775+FMath::RoundToInt(X*31.+Y*73.));
        auto Rand=[&Seed](){return double(Seed.FRand());};
        // A single coordinate system for the compacted aisle and rounded
        // beds keeps the granular clay pattern continuous along every row.
        const uint32 Earth=0x68452du+uint32(Fields.Num());
        Fields.Add(Earth,FVector2D(X,Y));
        Put(Box,Earth,{X,Y,.002},{12.25,12.05,.031});
        for (int32 Row=0;Row<13;++Row)
        {
            const double Bed=X-5.16+Row*.86;
            Put(Crown,Earth,{Bed,Y,.018},{.675,11.28,.079});
            for (int32 N=0;N<19;++N)
            {
                const double Along=Y-5.01+.555*N+.045*(Rand()-.5);
                const double Size=.76+.19*Rand()+.063*FMath::Sin(Bed+Along*.92);
                // Furrows keep the same spacing as the real workers' paths.
                if (Rand()>.037)
                    Greens.Emplace(FRotator(Rand()*5.-2.5,Rand()*360.,Rand()*6.-3.),
                        FVector(Bed+.09*(Rand()-.5),Along,.071)*100.,FVector(Size,Size,Size*(1.+.15*Rand())));
                for (int K=0;K<3;++K)
                {
                    const double Tilt=K*137.5+Rand()*40.;
                    const double R=.08+.12*Rand();
                    // Each crown grows out of a small mound. Keep the roots
                    // inside the soil even at the tapered ends of each bed.
                    const double Dx=.48*(Rand()-.5), Dy=.48*(Rand()-.5);
                    const double D=.062+.031*Rand();
                    if (!K)
                        Put(Crown,Earth,{Bed,Along,-.016},{.68+R*.32,1.31+R,.188},FRotator(0,Tilt*.18,0));
                    else
                        Put(Crown,Earth,{Bed+Dx,Along+Dy,.035},{R,R*1.6,D},FRotator(0,Tilt,0));
                }
            }
        }
    }

    void Timber(double X,double Y)
    {
        FRandomStream R(1821+FMath::RoundToInt(X*19.+Y*23.));
        const double Side=Y<0.?-1.:1.;
        const FVector Base(X,Y,0);
        Put(Box,0x9f8154,Base+FVector(0,0,.007),{8.3,6.9,.036});
        // Cantilever shelter with an open working face, braced posts and plank courses.
        for (double Dx:{-3.05,3.05})
        {
            for (double Dy:{-1.65,1.65})
            {
                const FVector Post=Base+FVector(Dx,Side*Dy,0);
                Beam(Post,Post+FVector(0,0,2.85-Dy*.17),.21,0x61412a,Box);
                Beam(Post+FVector(0,0,2.08-Dy*.17),Post+FVector(-Dx*.25,0,2.76-Dy*.17),.14,0x704e30,Box);
            }
            Beam(Base+FVector(Dx,-Side*1.9,3.17),Base+FVector(Dx,Side*1.9,2.52),.18,0x573a29,Box);
        }
        for (int32 J=0;J<15;++J)
        {
            const double D=(J-7)*.307;
            Put(Box,J%3?0x805e42:0x88694c,Base+FVector(0,Side*D,2.985-D*.17),
                {7.45,.322,.098},FRotator(0,0,Side*9.65));
        }
        for (int32 Tier=0;Tier<4;++Tier)
            for (int32 I=0;I<7-Tier;++I)
            {
                const double L=5.02+.54*R.FRand();
                const FVector P=Base+FVector(.22*R.FRand(),(I-3+Tier*.5)*.393,.24+Tier*.35);
                const FVector End(L*.5,0,0);
                Beam(P-End,P+End,.388,I%2?0x795234:0x583a29);
                Beam(P-End-FVector(.012,0,0),P-End,.328,0xd0a56b);
                Beam(P+End,P+End+FVector(.012,0,0),.328,0xd0a56b);
            }
        for (double Dx:{-2.35,2.35})
        {
            const FVector Block=Base+FVector(Dx,-Side*2.77,.26);
            Put(Round,0x61412a,Block,{.64,.63,.53});
            Put(Round,0xd0a56b,Block+FVector(0,0,.275),{.54,.53,.03});
        }
        for (int32 I=0;I<53;++I)
            Put(Box,0xc8a276,Base+FVector(R.FRandRange(-3.6f,3.6f),-Side*(2.12+R.FRand()*1.24),.036),
                {.06+.16*R.FRand(),.035,.018},FRotator(0,180.*R.FRand(),0));
    }

    // Road surface Z = .015 m. Keep bridge planks and side lanes clear.
    // At most 142 stations x 2 shoulders x 8 boxes = 2,272 instances.
    void Roads()
    {
        FRandomStream Seed(17750419);
        auto U=[&Seed]() { return double(Seed.FRand()); };
        auto Lane=[](double X,double Side)
        {
            // Reserved frontages include future north and south building lots.
            for (double Gate : {-34.,-23.,-20.,-6.,8.,22.})
                if (FMath::Abs(X-Gate)<2.04) return true;
            if (Side<0.) return FMath::Abs(X)<5.3 || FMath::Abs(X-15.)<2.04;
            return FMath::Abs(X+9.)<2.04 || FMath::Abs(X-4.)<2.04 ||
                   FMath::Abs(X-17.)<2.04 || FMath::Abs(X-56.)<3.7;
        };
        auto Reach=[&](double Start,double Stop)
        {
            constexpr double Step=1.44;
            for (double X=Start+.78; X<Stop-.76; X+=Step)
            {
                // Both wheels follow one gently meandering centreline.
                const double Offset=.16*FMath::Sin(.28*X)+.065*FMath::Sin(.72*X);
                const double Slope=.0448*FMath::Cos(.28*X)+.0468*FMath::Cos(.72*X);
                const double Yaw=FMath::RadiansToDegrees(FMath::Atan(Slope));
                const bool Worn=U()>.11;
                for (double Side : {-1.,1.})
                {
                    if (Worn || U()>.63)
                        Put(Box,U()<.68?0x95734f:0xa18059,
                            {X,Offset+Side*(.812+.016*U()),.016},
                            {.94+.46*U(),.115+.075*U(),.014},FRotator(0,Yaw,0));

                    const bool Open=Lane(X,Side);
                    if (!Open)
                    {
                        const double Edge=2.44+.105*FMath::Sin(.89*X+Side)+.09*(U()-.5);
                        // A thin irregular apron overlaps the road, with a darker
                        // inset beyond its outer edge to suggest shallow drainage.
                        Put(Box,U()<.63?0xa18059:0x95734f,
                            {X,Side*Edge,.004},{1.04+.30*U(),.32+.23*U(),.056},
                            FRotator(0,13.*(U()-.5),0));
                        if (U()>.19)
                            Put(Box,0x695c39,{X,Side*(Edge+.30),-.002},
                                {.79+.51*U(),.18+.13*U(),.042},FRotator(0,8.*(U()-.5),0));
                        if (U()>.18)
                        {
                            const double Base=X+.8*(U()-.5);
                            const double H=.10+.18*U();
                            const double Y=Side*(Edge+.38);
                            Beam({Base,Y,.0},{Base-.07,Y+.06*Side,H},.052,0x697e45,Box);
                            Beam({Base+.05,Y,.0},{Base+.15,Y-.07*Side,H*.79},.047,0x8d954c,Box);
                        }
                    }

                    // Stagger gravel along each cell. Height offsets separate
                    // its upper faces from the road, wheel marks and apron.
                    for (int32 N=0; N<3; ++N)
                    {
                        const double P=X+(N-1)*.42+.21*(U()-.5);
                        const double Y=N==0?.24+1.4*U():1.77+(Open?.10:.71)*U();
                        const double D=.058+.10*U();
                        Put(Box,U()<.56?0xc4a57b:0x95734f,
                            {P,Side*Y,.022+.005*U()},{D,D*(.53+.34*U()),.037},
                            FRotator(0,170.*U(),0));
                    }
                }
            }
        };
        Reach(-85.,33.);
        Reach(43.,130.);
    }

    // At most 800 * 6 grass boxes + 48 * 2 flower boxes = 4,896 instances.
    // Commit already disables collision/navigation. At full density each grass
    // pigment exceeds its 1,000-instance shadow cutoff. Flower dots stay low.
    void Meadow()
    {
        FRandomStream R(17750614);
        const uint32 Grass[] = {0x73834b, 0x89945b};
        const uint32 Flower[] = {0xd6cf9d, 0xaaa4b2};
        // Reserve future lots too, so later construction never grows through grass.
        const FVector Plots[] = {
            {-23,-12,0}, {-23,13,0}, {17,15,0}, {15,-12,0}, {-9,12,0}, {4,13,0},
            {-34,26,0}, {-20,26,0}, {-6,26,0}, {8,26,0}, {22,26,0},
            {-34,-26,0}, {-20,-26,0}, {-6,-26,0}, {8,-26,0}, {22,-26,0}
        };
        const auto Clear = [&Plots](double X, double Y)
        {
            // The extra verge margin contains the complete leaning tuft.
            if (X < -58. || X > 30. || FMath::Abs(Y) > 32.8 || FMath::Abs(Y) < 3.45)
                return false;
            if (FMath::Abs(X) < 4.25 && Y > -10.25 && Y < -2.)
                return false; // fixed depot and its yard
            if (X > -33. && X < -5. && FMath::Abs(FMath::Abs(Y)-19.5) < .60)
                return false; // split-rail fence line
            for (const FVector& P : Plots)
            {
                if (FMath::Abs(X-P.X) < 5.25 && FMath::Abs(Y-P.Y) < 5.50)
                    return false; // building, timber yard and farm doorstep
                if (Y*P.Y > 0. && FMath::Abs(Y) < FMath::Abs(P.Y)+5.5 && FMath::Abs(X-P.X) < 1.65)
                    return false; // road-to-lot access path
                if (P.X < -21. && FMath::Abs(X-(P.X-12.4)) < 6.50 && FMath::Abs(Y-P.Y) < 6.35)
                    return false; // existing or possible crop bed, including its rim
            }
            return true;
        };

        int32 Tufts = 0;
        int32 Flowers = 0;
        // Loose islands with gaps between them break up the lawn without another
        // surface plane. Outer pasture is fuller, the working yards remain open.
        for (int32 Patch = 0; Patch < 3200 && Tufts < 800; ++Patch)
        {
            const double X = R.FRandRange(-56.f,28.f);
            const double Y = R.FRandRange(-31.f,31.f);
            const double Swell = .42 + .17*FMath::Sin(X*.31+Y*.09)
                + .13*FMath::Cos(Y*.43-X*.12) + (FMath::Abs(Y)>18. ? .15 : 0.);
            if (R.FRand() > Swell || !Clear(X,Y)) continue;
            const double Radius = .65 + 1.45*R.FRand();
            const int32 Count = R.RandRange(6,14);
            for (int32 N = 0; N < Count && Tufts < 800; ++N)
            {
                const double Angle = R.FRand()*6.283185307179586;
                const double Distance = Radius*FMath::Sqrt(double(R.FRand()));
                const double Px = X+FMath::Cos(Angle)*Distance;
                const double Py = Y+FMath::Sin(Angle)*Distance*.72;
                if (!Clear(Px,Py)) continue;
                const double H = .16+.15*R.FRand();
                const double Turn = R.FRand()*6.283185307179586;
                for (int32 Blade = 0; Blade < 6; ++Blade)
                {
                    const double A = Turn+Blade*1.0471975512+.28*(R.FRand()-.5);
                    const double Spread = .035+.075*R.FRand();
                    const FVector Root(Px+FMath::Cos(A)*Spread,Py+FMath::Sin(A)*Spread,-.01);
                    const FVector Tip = Root+FVector(.025+FMath::Cos(A)*(.035+.085*R.FRand()),
                        .015+FMath::Sin(A)*(.035+.075*R.FRand()),H*(.65+.45*R.FRand()));
                    Beam(Root,Tip,.043+.027*R.FRand(),Grass[Blade%2],Box);
                }
                ++Tufts;
                if (Flowers < 48 && R.FRand() < .06)
                {
                    const FVector Root(Px+.08,Py-.06,-.01);
                    const FVector Head = Root+FVector(.025,-.015,H*.80);
                    Beam(Root,Head,.018,Grass[0],Box);
                    Put(Box,Flower[R.RandRange(0,3)==0 ? 1 : 0],Head,
                        {.09+.025*R.FRand(),.075+.02*R.FRand(),.045},FRotator(8,180.*R.FRand(),12));
                    ++Flowers;
                }
            }
        }
    }

    // Decorative only; call once on the static planting batch before Commit().
    // Hard ceiling before bridge omissions: 1,456 cubes and 24 low spheres.
    void FarBank()
    {
        FRandomStream R(177509);
        const uint32 Reed[]={0x69733f,0x7b8049};
        constexpr int32 Segments=104;
        constexpr double Step=170.0/Segments;
        for (int32 Bank=0;Bank<2;++Bank)
        {
            const double Edge=Bank==0?34.5:41.5;
            const double Out=Bank==0?-1.:1.; // From water toward grass.
            for (int32 I=0;I<Segments;++I)
            {
                const double Y=-85.+(I+.5)*Step;
                if (FMath::Abs(Y)<6.4) continue; // Keep bridge and approaches clear.
                const double Sway=.11*FMath::Sin(Y*.31+Bank*1.9)
                    +.07*FMath::Sin(Y*.83+Bank);
                const double Width=.78+.19*R.FRand();
                const double Along=Step*(1.02+.12*R.FRand());
                // A shallow sloping lip joins the -0.225m water to the grass.
                // Overlapping short strips break the rigid edge without deep blocks.
                Put(Box,0x9b9270,{Edge+Out*(.03+Sway),Y,-.128},
                    {Width,Along,.055},FRotator(Out*14.,R.FRandRange(-3.f,3.f),0));
                Put(Box,0xb0a27c,{Edge+Out*(.22+Sway),Y+.08*(R.FRand()-.5),-.017},
                    {.43+.24*R.FRand(),Along*.91,.025},FRotator(0,R.FRandRange(-6.f,6.f),0));

                // Sparse, uneven clumps; eight inexpensive cubes at most per clump.
                if ((I%2)==0 && R.FRand()>.28f)
                {
                    const double ClumpX=Edge+Out*(.19+.35*R.FRand());
                    for (int32 Stem=0;Stem<4;++Stem)
                    {
                        const double H=.39+.43*R.FRand();
                        const FVector Foot(ClumpX+.19*(R.FRand()-.5),Y+.48*(R.FRand()-.5),-.012);
                        const FVector Tip=Foot+FVector(Out*(.025+.06*R.FRand()),.07*(R.FRand()-.5),H);
                        const uint32 Tone=Reed[(I+Stem+Bank)%2];
                        Beam(Foot,Tip,.021,Tone,Box);
                        const FVector LeafBase=Foot+(Tip-Foot)*.39;
                        const FVector LeafTip=LeafBase+FVector(Out*(.10+.09*R.FRand()),
                            (Stem%2?1.:-1.)*(.05+.08*R.FRand()),H*.28);
                        Beam(LeafBase,LeafTip,.026,Tone,Box);
                    }
                }

                // Partly buried, flattened stones: no continuous rock wall.
                if ((I%9)==0 && R.FRand()>.23f)
                {
                    const double W=.27+.35*R.FRand(), H=.14+.13*R.FRand();
                    Put(Crown,((I/9)+Bank)%2?0x888a79:0x777f73,
                        {Edge+Out*(.10+.12*R.FRand()),Y+.31*(R.FRand()-.5),-.02+H*.30},
                        {W,W*(.65+.26*R.FRand()),H},FRotator(0,R.FRandRange(0.f,180.f),0));
                }

                // Broken, muted glints just above the water; never a bright foam stripe.
                if ((I%2)==1)
                {
                    for (int32 Fleck=0;Fleck<2;++Fleck)
                    {
                        Put(Box,Fleck?0x9bb6b3:0xb6cdca,
                            {Edge-Out*(.69+1.22*R.FRand()),Y+.63*(R.FRand()-.5),-.217},
                            {.20+.43*R.FRand(),.013+.012*R.FRand(),.003},
                            FRotator(0,R.FRandRange(-12.f,12.f),0));
                    }
                }
            }
        }
    }

    void Foothills()
    {
        FRandomStream Rand(177512);
        const uint32 Colors[]={0x354d36,0x4b623e,0x63774c,0x596f51};
        for (double Side : {-1.,1.})
        {
            // Distant rolls sit entirely beyond the playable street and river.
            for (int32 I=0;I<18;++I)
            {
                const double X=I<9?-200.+22.*I:80.+(I-9)*23.;
                Put(Crown,Colors[Rand.RandRange(0,3)],{X,Side*Rand.FRandRange(118.f,163.f),-6.},
                    {65.+30.*Rand.FRand(),100.+30.*Rand.FRand(),24.+45.*Rand.FRand()});
            }
            for (int32 I=0;I<9;++I)
            {
                Put(Crown,Colors[Rand.RandRange(0,3)],{Side*178.-5.,(I-4)*33.,-6.},
                    {88.+35.*Rand.FRand(),75.+35.*Rand.FRand(),35.+55.*Rand.FRand()});
            }
        }
    }

    void Grove()
    {
        FRandomStream R(1775);
        const uint32 Canopy[]={0x405e35,0x64783e,0x758a45,0x8b914b,0x536e4a};
        for (int32 I=0;I<212;++I)
        {
            const double X=I<140?R.FRandRange(-80.f,104.f):(I%2?-1.:1.)*R.FRandRange(65.f,118.f);
            if (FMath::Abs(X-38.)<6.) continue;
            const double Y=I<140?(I%2?1.:-1.)*R.FRandRange(34.f,61.f):(I%4<2?-1.:1.)*R.FRandRange(6.f,38.f);
            const double H=R.FRandRange(4.8f,10.5f);
            const FVector Root(X,Y,0);
            const FVector Fork=Root+FVector(.32*R.FRand(),-.2,H*.58);
            Beam(Root,Fork,.26+H*.023,0x59432f);
            const int32 ColorIndex=R.RandRange(0,4);
            for (int32 J=0;J<4;++J)
            {
                const double Angle=J*2.094+R.FRand()*.65;
                const double D=J==3?.035*H:.175*H;
                const FVector P=Root+FVector(D*FMath::Cos(Angle),D*FMath::Sin(Angle),H*(J==3?.84:.60+.11*R.FRand()));
                if (J<3) Beam(Root+FVector(0,0,H*.28),P,.16,0x59432f);
                Put(Crown,Canopy[J==3?(ColorIndex+1)%5:ColorIndex],P,{H*.42,H*.37,H*.46},FRotator(15,Angle*57.3,8));
            }
            for (int32 J=0;J<3;++J)
            {
                const FVector P=Root+FVector(R.FRandRange(-2.f,2.f),R.FRandRange(-2.f,2.f),.36);
                Put(Crown,Canopy[(ColorIndex+2)%5],P,{1.8,1.31,1.12});
            }
        }
    }
};
}
