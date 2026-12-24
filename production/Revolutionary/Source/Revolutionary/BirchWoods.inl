// Included once by DrawRaid. All positions are metres in the existing stage.
// Field dressing has no collision and consumes no campaign random draws.
{
    FRandomStream BirchSeed(17750517);
    const auto Scatter=[&](double Low,double High){ return Low+(High-Low)*BirchSeed.FRand(); };
    constexpr uint32 Bark=0x624639, Split=0xd3a56b, Ash=0x87705a, Cut=0xedc891;
    constexpr uint32 Blue=0x245d82, Linen=0xf0e0ba;
    const auto RoadPart=[&](const TCHAR* Shape,double X,double Y,double Z,FVector Scale,
                            uint32 Dye,double Heading=0.,double Tilt=0.)
    {
        auto* Part=Piece(Shape,{X,Y},Z,Scale,Dye,Heading);
        if(Tilt!=0.)Part->SetRelativeRotation(FRotator(Tilt,Heading,0.));
        if(Z<.03)Part->SetCastShadow(false);
        RoadProps.Add(Part);
    };

    // A pale, worn strip interrupted by darker wheel marks. Overlap the
    // shoulders at bends and offset adjacent surfaces by a few millimetres.
    const auto Track=[&](rev::Point A,rev::Point B,double Width,int32 Section,bool Cart)
    {
        const double DX=B.x-A.x,DY=B.y-A.y,Length=std::hypot(DX,DY);
        const double X=(A.x+B.x)*.5,Y=(A.y+B.y)*.5;
        const double Heading=std::atan2(DY,DX)*57.29577951308232;
        const double Lift=(Section%2?0.003:0.)+(Cart?0.004:0.);
        RoadPart(TEXT("Cube"),X,Y,-.005+Lift,{Length+.34,Width,.018},
                 Section%3?0xa88b64:0xa58861,Heading);
        for(double Side:{-1.,1.})
        {
            // Rounded, irregular margins break up the long parallel edges.
            const double Edge=Side*(Width*.5-.13);
            RoadPart(TEXT("Cylinder"),X-DY*Edge/Length,Y+DX*Edge/Length,-.009+Lift,
                     {Length*1.24,Scatter(.49,.93),.016},0x92805c,Heading);
            if(Cart)
            {
                const double Wheel=Side*.69;
                RoadPart(TEXT("Cube"),X-DY*Wheel/Length,Y+DX*Wheel/Length,.011+Lift,
                         {Length+.06,Scatter(.115,.17),.008},0x826849,Heading);
            }
        }
    };
    constexpr rev::Point Approach[]={{6.,-2.1},{6.12,-7.8},{5.91,-13.6},{5.84,-16.5},
        {3.76,-18.3},{1.13,-20.6},{1.06,-24.},{1.46,-27.6},{2.42,-30.6},{2.13,-34.2}};
    for(int32 I=1;I<int32(UE_ARRAY_COUNT(Approach));++I)
        Track(Approach[I-1],Approach[I],Scatter(1.51,1.78),I,false);
    const rev::Point Hollow[]={{1.13,-20.6},{-2.3,-22.5},{-6.35,-25.2},{-10.7,-28.},{-13.7,-30.1}};
    for(int32 I=1;I<int32(UE_ARRAY_COUNT(Hollow));++I)
        Track(Hollow[I-1],Hollow[I],1.32,I,false);
    for(const auto& P:Hollow) {
        RoadPart(TEXT("Cylinder"),P.x-.65,P.y+.67,.45,{.11,.12,.91},Bark);
        RoadPart(TEXT("Cylinder"),P.x-.65,P.y+.67,.77,{.12,.13,.12},0xbe7932);
    }
    rev::Point Previous{-49.,rev::ambush::Entry.y};
    for(int32 I=0;I<10;++I)
    {
        const rev::Point Next{-41.+8.*I,rev::ambush::Entry.y+Scatter(-.145,.145)};
        Track(Previous,Next,Scatter(3.43,3.86),I,true);
        Previous=Next;
    }

    // The fork marker carries the lodge colours. Its painted arrow points
    // west, following the bend towards the birches.
    RoadPart(TEXT("Cube"),7.38,-16.47,1.24,{.13,.15,2.52},Bark);
    RoadPart(TEXT("Cube"),7.18,-16.36,1.69,{1.52,.073,.34},0x875c38);
    RoadPart(TEXT("Cube"),7.19,-16.31,1.69,{1.07,.025,.053},Linen);
    for(double Turn:{-27.,27.})
        RoadPart(TEXT("Cube"),6.77,-16.31,1.69+.061*(Turn>0.?1.:-1.),{.27,.026,.047},Linen,0.,Turn);
    RoadPart(TEXT("Cube"),7.69,-16.43,2.25,{.68,.035,.34},Blue,8.);
    RoadPart(TEXT("Cube"),7.69,-16.43,2.34,{.69,.041,.039},Linen,8.);
    RoadPart(TEXT("Cube"),8.20,-16.43,2.22,{.39,.036,.28},Blue,-14.);
    RoadPart(TEXT("Cube"),8.20,-16.43,2.31,{.39,.041,.04},Linen,-14.);

    const auto Stump=[&](double X,double Y,double Radius,double Rise)
    {
        RoadPart(TEXT("Cylinder"),X,Y,Rise*.5-.015,{Radius*2.,Radius*2.,Rise},Bark);
        RoadPart(TEXT("Cylinder"),X,Y,Rise-.006,{Radius*1.86,Radius*1.86,.025},Split);
        RoadPart(TEXT("Cylinder"),X-.02,Y+.014,Rise+.012,{Radius*1.18,Radius*1.25,.017},0xb78b59);
        for(double Angle:{18.,134.,271.})
        {
            const double Rad=Angle*.01745329252;
            RoadPart(TEXT("Cube"),X+Radius*std::cos(Rad),Y+Radius*std::sin(Rad),Rise*.16,
                     {Radius*1.83,Radius*.57,Rise*.42},Bark,Angle,-24.);
        }
    };
    // Two freshly felled trunks and a shorter top log. The eastern pile
    // ends short of the trail so the returning team can turn off the road.
    for(const auto& Log:rev::ambush::Logs)
    {
        const double X=Log.x+(Log.x>0.?1.34:-.3),Y=Log.y-.61;
        const double Slant=Log.x>0.?-4.:6.;
        const double S=std::sin(Slant*.01745329252),C=std::cos(Slant*.01745329252);
        const auto Trunk=[&](double Along,double Across,double Z,double Size,double Length,uint32 Tint)
        {
            const double CX=X+C*Along-S*Across,CY=Y+S*Along+C*Across;
            RoadPart(TEXT("Cylinder"),CX,CY,Z,{Size,Size,Length},Tint,Slant,90.);
            for(double End:{-.5,.5})
                RoadPart(TEXT("Cylinder"),CX+End*Length*C,CY+End*Length*S,Z,
                         {.89*Size,.89*Size,.026},Cut,Slant,90.);
        };
        Trunk(-.08,-.23,.20,.46,4.08,Bark);
        Trunk(.12,.20,.20,.43,4.32,Ash);
        Trunk(.19,0.,.55,.41,3.76,0xb1a18a);
        for(double Mark:{-1.17,-.98,.43,1.39})
            RoadPart(TEXT("Cylinder"),X+C*Mark,Y+S*Mark,.55,
                     {.418,.418,Scatter(.03,.09)},Ash,Slant,90.);
        RoadPart(TEXT("Cylinder"),X+.94*C,Y+.94*S,.55,{.424,.424,.16},Blue,Slant,90.);
        RoadPart(TEXT("Cube"),X+.94*C,Y+.94*S+.21,.36,{.15,.037,.46},Blue,Slant,-7.);
        Stump(X+2.76,Y+.19,.36,.42);
    }
    Stump(-25.82,-38.41,.41,.59);
    Stump(17.61,-31.29,.26,.48);

    // Reuse the rooted woodland kit. Keep the central foreground clear for
    // the command camera and all tall growth outside the two escort files.
    const TCHAR* Species[]={TEXT("Oak"),TEXT("Maple"),TEXT("Pine"),TEXT("Shrub"),
                            TEXT("Stone"),TEXT("Grass")};
    TArray<FTransform> Groves[UE_ARRAY_COUNT(Species)];
    const auto Plant=[&](int32 Kind,double X,double Y,double Mass,double Vertical)
    {
        const double Z=Kind==4?-.13*Mass:-.012;
        Groves[Kind].Emplace(FRotator(0.,Scatter(0.,360.),0.),FVector(X,Y,Z)*100.,
                             FVector(Mass,Mass*Scatter(.84,1.06),Mass*Vertical));
    };
    constexpr rev::Point Trees[]={{-46.,-39.},{-39.3,-38.9},{-32.8,-39.8},{-24.1,-39.7},
        {-16.7,-38.92},{-10.6,-39.93},{-2.8,-39.46},{6.4,-39.31},{14.8,-39.7},
        {20.9,-39.28},{27.61,-38.9},{-42.3,-30.77},{-31.7,-30.54},{-18.1,-26.15},
        {17.83,-26.42},{24.75,-30.53}};
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Trees));++I)
        Plant((I*5+I/4)%3,Trees[I].x,Trees[I].y,Scatter(.64,.96),Scatter(1.,1.18));
    for(double Side:{-1.,1.})
    {
        for(int32 I=0;I<480;++I)
        {
            const double X=Scatter(-48.,30.),D=Scatter(1.77,4.64);
            if(Side>0. && X>-.8 && X<4.55)continue;
            const double Y=rev::ambush::Entry.y+D*Side;
            Plant(5,X,Y,Scatter(.45,1.07),D<2.6?.43:.85);
            if(D>3.1 && I%6==0)
                Plant(I%18==0?4:3,X,Y,Scatter(.38,.91),Side>0.?.54:.92);
        }
        for(int32 I=1;I<int32(UE_ARRAY_COUNT(Approach));++I)
        {
            const auto A=Approach[I-1],B=Approach[I];
            for(int32 N=0;N<14;++N)
            {
                const double T=Scatter(0.,1.);
                Plant(5,A.x+(B.x-A.x)*T+Side*Scatter(.95,1.32),
                      A.y+(B.y-A.y)*T,Scatter(.44,.87),.51);
            }
        }
    }
    for(int32 K=0;K<int32(UE_ARRAY_COUNT(Species));++K)
    {
        const FString Path=FString::Printf(TEXT("/Game/Revolutionary/Landscape/Woodland/SM_RV_%s.SM_RV_%s"),
            Species[K],Species[K]);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh)continue;
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(Stage);
        Batch->SetupAttachment(Stage->GetRootComponent());
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetStaticMesh(Mesh);
        Batch->SetCastShadow(K!=5);
        Batch->AddInstances(Groves[K],false,false,false);
        Batch->RegisterComponent();
        RoadProps.Add(Batch);
    }
}
