// Included by PoseWatch. The same six slots always use the same shape
// and pigment, even as wounded soldiers leave the firing line.
{
    int32 RankCursor=0;
    const auto RankMusket=[&](rev::Point Foot,rev::Point Mark,double Raised,int32 Burst,bool British)
    {
        const double Facing=std::atan2(Mark.y-Foot.y,Mark.x-Foot.x)*57.295779513;
        const double Elevation=rev::cast::road::elevation(Raised,Burst);
        const FRotator Bearing(Elevation,Facing,0.);
        const FVector Barrel=Bearing.Vector();
        const FVector RightSide=FRotator(0.,Facing+90.,0.).Vector();
        const FVector UpSide=FVector::CrossProduct(Barrel,RightSide);
        const auto Lock=rev::cast::road::grip(Raised,Burst);
        const FVector Pivot=FVector(Foot.x,Foot.y,rev::ridge::height(Foot)+Lock.z)
            +RightSide*Lock.y+FRotator(0.,Facing,0.).Vector()*Lock.x;
        const auto RankPart=[&](const TCHAR* Form,uint32 Dye,const FVector& Center,
                                const FVector& Dimensions,double Turn,bool Show=true,bool Shadow=true)
        {
            if(RankCursor==WatchRanks.Num())
            {
                auto* NewPart=Piece(Form,{Center.X,Center.Y},Center.Z,Dimensions,Dye);
                NewPart->SetCastShadow(Shadow);
                WatchRanks.Add(NewPart);
            }
            auto* Part=WatchRanks[RankCursor++].Get();
            Part->SetVisibility(Show);
            if(Show)Part->SetRelativeTransform(FTransform(FRotator(Elevation+Turn,Facing,0.),
                Center*100.,Dimensions));
        };
        RankPart(TEXT("Cube"),0x5c331c,Pivot-Barrel*.157-UpSide*.049,FVector(.47,.078,.128),8.);
        RankPart(TEXT("Cube"),0x835032,Pivot+Barrel*.44,FVector(1.03,.061,.058),0.);
        RankPart(TEXT("Cylinder"),0x433f39,Pivot+Barrel*.565+UpSide*.041,FVector(.045,.045,1.24),-90.);
        RankPart(TEXT("Cube"),0xc7a261,Pivot+RightSide*.044+UpSide*.022,FVector(.124,.02,.064),0.);
        const FVector Muzzle=Pivot+Barrel*1.185+UpSide*.041;
        const double Age=FMath::Clamp(((British?6.:7.)-Burst)/6.,0.,1.);
        const double Plume=.115+.47*Age;
        RankPart(TEXT("Sphere"),0xffbd41,Muzzle+Barrel*.18,FVector(.48,.165,.155),0.,
            Burst>0 && Age<.32,false);
        RankPart(TEXT("Sphere"),0xcac8b9,Muzzle+Barrel*(.23+.64*Age)+FVector(0,.14*Age,.29*Age),
            FVector(Plume*1.48,Plume,Plume*.89),0.,Burst>0 && Age>.1,false);
    };
    const auto RoadLine=rev::cast::road::sample(State);
    for(int32 Index=0;Index<RoadLine.count;++Index) {
        const auto& Man=RoadLine.ranks[Index];
        if(Man.roaming)continue; // The village cast carries this kit in every view.
        RankMusket(Man.foot,Man.aim,Man.raised,Man.flash,Man.british());
    }
    const rev::skirmish::Enemy* FrontRank=nullptr;
    if(Fight.active())
    {
        for(const auto& Regular:Fight.enemies)if(Regular.alive())
        {
            if(!FrontRank || Regular.pos.x<FrontRank->pos.x)FrontRank=&Regular;
            if(RoadLine.engaged)continue;
            const double Raised=Regular.flash?1.:Regular.windup?
                FMath::Clamp((rev::skirmish::Windup+1.-Regular.windup)/7.,.15,1.):0.;
            const rev::Point Mark=Regular.windup || Regular.flash?Regular.aim:
                rev::Point{Regular.pos.x+(State.party.active?1.:-1.),Regular.pos.y};
            RankMusket(Regular.pos,Mark,Raised,Regular.flash,true);
        }
    }
    int32 Shooters=0;
    const auto* Commander=State.find(State.officer);
    for(const auto& Militia:State.people)
    {
        if((Militia.id==State.officer && (!bScoutMap || bRangerView)) || !rev::skirmish::fit(Militia) ||
           RoadLine.find(Militia.id))continue;
        const bool FiringParty=!RoadLine.engaged && FrontRank && Shooters<6 && !rev::company::fieldOffice(Militia.role) &&
            (Militia.issuedAmmo || Fight.volleyFlash) && (State.party.active?rev::scouting::contains(State.party,Militia.id):rev::inventory::nearby(Militia.pos,State.band,9.)) &&
            (!Commander || rev::inventory::nearby(Militia.pos,Commander->pos,15.)) &&
            rev::inventory::nearby(Militia.pos,FrontRank->pos,Fight.volleyFlash?46.:36.);
        if(FiringParty)++Shooters;
        const bool Shouldered=FiringParty && (!Fight.volleyReload || Fight.volleyFlash);
        const rev::Point Mark=Shouldered?FrontRank->pos:rev::Point{Militia.pos.x+1.,Militia.pos.y};
        RankMusket(Militia.pos,Mark,Shouldered?1.:0.,FiringParty?Fight.volleyFlash:0,false);
    }
    for(;RankCursor<WatchRanks.Num();++RankCursor)WatchRanks[RankCursor]->SetVisibility(false);
}
