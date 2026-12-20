// Included inside the controller's refresh of WatchWorks. Coordinates are
// local to the front of each site, in metres. Preview and cover share a basis.
{
    const auto DrawFieldWork=[&](const rev::frontier::Site& Plot,bool Ghost,bool Framing)
    {
        constexpr uint32 Oak=0x553a29, Sap=0xa37850, Iron=0x413b36, Plank=0x805738;
        constexpr uint32 Linen=0xe7d6a8, Russet=0x953f2b, Shale=0x49463f, Blue=0x274657;
        const uint32 Chalk=Placeable?0x77e8b9:0xf46143;
        const auto Timber=[&](double X,double Y,double Z,double A,double B,double C,
                              uint32 Dye,double Angle=0.,double Rise=0.)
        {
            const double Facing=90.*Plot.turn+Angle;
            auto* Beam=Piece(TEXT("Cube"),rev::frontier::world(Plot,X,Y),Z,
                             FVector(A,B,C),Ghost?Chalk:Dye,Facing);
            if(Rise!=0.)Beam->SetRelativeRotation(FRotator(Rise,Facing,0.));
            if(Ghost)Beam->SetCastShadow(false);
            WatchWorks.Add(Beam);
        };
        const bool Rails=Plot.kind==rev::frontier::Kind::Rail;
        const bool Tower=Plot.kind==rev::frontier::Kind::Lookout;
        const double Edge=Rails?2.28:Tower?1.38:1.98;
        if(Ghost)
        {
            // The chevron faces the enemy. The two short lines behind it
            // indicate the ends of the protected strip.
            for(double Sign:{-1.,1.})
            {
                Timber(.88,Sign*.24,.12,.87,.105,.06,Chalk,-Sign*34.);
                if(Rails)
                {
                    Timber(-3.,Sign*2.35,.102,6.,.07,.035,Chalk);
                    Timber(-6.,Sign*1.94,.102,.07,.85,.035,Chalk);
                }
                else
                {
                    Timber(Sign*Edge,0,.1,.085,Edge*2,.05,Chalk);
                    Timber(0,Sign*Edge,.1,Edge*2,.085,.05,Chalk);
                }
            }
        }
        if(Rails)
        {
            const bool Gate=Plot.pos.y==0. && Plot.turn%2==0;
            const double Inside=Gate?1.32:.08;
            const double Run=Edge-Inside, Mid=(Edge+Inside)*.5;
            for(double Sign:{-1.,1.})
            {
                for(double End:{Inside,Edge})Timber(0,Sign*End,.6,.16,.13,1.23,Oak);
                Timber(.096,Sign*Mid,.30,.14,Run+.1,.16,Sap);
                if(!Framing)
                {
                    Timber(.12,Sign*Mid,.65,.14,Run+.1,.16,Plank);
                    Timber(.1,Sign*Mid,.99,.16,Run+.1,.17,Sap);
                    Timber(-.12,Sign*Mid,.62,FMath::Sqrt(Run*Run+.7*.7),.115,.115,Oak,
                           Sign*90.,Gate?36.:17.);
                    Timber(0,Sign*Edge,1.05,.18,.16,.06,Iron);
                }
            }
            return;
        }
        const double Foot=Tower?1.08:1.7;
        for(double X:{-Foot,Foot})for(double Y:{-Foot,Foot})
        {
            Timber(X,Y,.115,.36,.36,.25,Shale);
            const double Post=Framing?1.45:Tower?3.95:2.44;
            Timber(X,Y,Post*.5,.18,.18,Post,Oak);
        }
        if(Framing)
        {
            for(double Sign:{-1.,1.})Timber(0,Sign*Foot,1.15,Foot*2+.2,.13,.16,Sap);
            for(int32 Layer=0;Layer<4;++Layer)
                Timber(-.4,-.6,.1+Layer*.17,Foot*1.4,.69,.14,Layer%2?Plank:Sap);
            return;
        }
        if(Tower)
        {
            Timber(0,0,2.8,2.72,2.72,.21,Plank);
            for(double Sign:{-1.,1.})
            {
                Timber(0,Sign*Foot,1.51,3.12,.14,.15,Sap,0,Sign*46.);
                Timber(Sign*Foot,0,1.51,3.12,.14,.15,Plank,90.,-Sign*46.);
                Timber(0,Sign*Foot,3.75,2.38,.14,.13,Sap);
                Timber(Sign*Foot,0,3.75,2.38,.14,.13,Sap,90.);
                Timber(-1.37,.29*Sign,1.52,.08,.08,3.06,Oak);
            }
            for(int32 Rung=1;Rung<=8;++Rung)Timber(-1.39,0,.34*Rung,.075,.64,.065,Sap);
            Timber(1.08,-1.08,4.62,.085,.085,2.16,Oak);
            Timber(1.08,-.52,5.22,.05,1.1,.64,Blue);
            Timber(1.08,-.52,5.42,.06,1.1,.08,Linen);
            Timber(1.08,-.52,5.02,.06,1.1,.08,Russet);
            Timber(1.08,-1.08,5.7,.12,.12,.12,0xd7a354);
            return;
        }

        // Open-front timber shop with a pitched roof, workbench and bins.
        Timber(-Foot,0,1.24,.14,3.4,2.35,Russet);
        for(double Sign:{-1.,1.})
        {
            Timber(0,Sign*Foot,1.24,3.4,.14,2.35,Russet);
            Timber(0,Sign*Foot,2.35,3.73,.18,.16,Sap);
            Timber(0,Sign*.98,2.92,2.24,4.14,.17,Shale,90.,-Sign*27.);
            Timber(Foot,Sign*.98,2.82,2.24,.15,.18,Sap,90.,-Sign*27.);
            Timber(1.1,Sign*1.2,.42,.14,.14,.84,Oak);
        }
        Timber(0,0,3.45,4.16,.19,.13,Oak);
        Timber(1.1,0,.86,.77,2.82,.15,Sap);
        Timber(1.11,.78,1.12,.54,.76,.38,Plank);
        Timber(1.11,.78,1.32,.59,.81,.07,Iron);
        Timber(1.02,-.83,1.03,.43,.72,.2,Linen);
        Timber(Foot,0,2.3,.16,3.48,.34,Blue);
        for(double Sign:{-1.,1.})Timber(1.79,Sign*.98,2.3,.03,1.21,.06,Linen);
    };
    for(const auto& WorkSite:Works.sites)
        DrawFieldWork(WorkSite,false,!rev::frontier::ready(Works,WorkSite));
    if(Preview)DrawFieldWork(*Preview,true,false);
}
