// One mesh batch per material/shape is shared with the existing work tools.
// The standing and riding poses share a figure key, costume and skeleton.
void UVillageCastComponent::PoseCourier(FRVStageFigure& Row,const FVector& Feet,double Speed,int32 Tick) {
    const FQuat Bearing=FRotator(0.,Row.DisplayYaw,0.).Quaternion();
    const auto World=[&](rev::draft::V P) {
        return Feet+Bearing.RotateVector(FVector(P.x,P.y,P.z)*100.);
    };
    const auto Seat=rev::cast::courier::sample(Tick,Speed,[&](const rev::draft::Part& Part) {
        const auto D=Part.b-Part.a;
        const FVector Axis(D.x,D.y,D.z);
        const FVector Across=FMath::Abs(Axis.Y)>.99*Axis.Size()?FVector::ForwardVector:FVector::RightVector;
        const auto Rotation=FRotationMatrix::MakeFromZY(Axis,Across).ToQuat();
        constexpr uint32 Shapes[]={2,1,0,3}; // oval, bar, block, pointed
        PropPoses.FindOrAdd((Shapes[uint32(Part.shape)]<<24)|Part.rgb).Emplace(
            Bearing*Rotation,World((Part.a+Part.b)*.5),FVector(Part.depth,Part.width,Axis.Size()));
    });
    Row.Skin->SetWorldLocation(World(Seat.root));
    PoseHands(Row,Seat.hands,1.,true,true);
}

// The patrol can fight beyond the watch. Its weapons stay with the men
// when the player opens the village or leaves on a separate expedition.
void UVillageCastComponent::PoseFieldKit(const rev::cast::road::Rank& Rank,
                                         const FVector& Feet,double Heading,bool bWalk) {
    constexpr uint32 Cylinder=1u<<24,Oval=2u<<24;
    const FQuat BodyTurn=FRotator(0.,Heading,0.).Quaternion();
    const bool Slung=bWalk && !Rank.flash;
    const auto Lock=rev::cast::road::grip(Rank.raised,Rank.flash);
    const FVector Pivot=Feet+BodyTurn.RotateVector(Slung?FVector(-18.,2.,105.):
        FVector(Lock.x,Lock.y,Lock.z)*100.);
    const auto Angle=Slung?FRotator(60.,90.,0.):
        FRotator(rev::cast::road::elevation(Rank.raised,Rank.flash),0.,0.);
    const FQuat Gun=BodyTurn*Angle.Quaternion();
    const auto Part=[&](uint32 Tint,FVector Offset,FVector Scale,double Pitch=0.) {
        PropPoses.FindOrAdd(Tint).Emplace(Gun*FRotator(Pitch,0.,0.).Quaternion(),
            Pivot+Gun.RotateVector(Offset),Scale);
    };
    Part(0x5c331c,{-15.7,0.,-4.9},{.47,.078,.128},8.);
    Part(0x835032,{44.,0.,0.},{1.03,.061,.058});
    Part(Cylinder|0x433f39,{56.5,0.,4.1},{.045,.045,1.24},-90.);
    Part(0xc7a261,{0.,4.4,2.2},{.124,.02,.064});
    if(Rank.wounded) {
        // A field dressing around the waist survives the return march.
        PropPoses.FindOrAdd(Oval|0xf4e7c6).Emplace(BodyTurn,Feet+FVector(0.,0.,108.),FVector(.318,.412,.10));
    }
    if(!Rank.british()) {
        // A small cartridge bag at the hip, and a personal neckcloth.
        const auto At=[&](double x,double y,double z) {
            return Feet+BodyTurn.RotateVector(FVector(x,y,z));
        };
        constexpr uint32 Necks[]={0x4b5250,0x903f33,0x383c55,0xdbcaab};
        PropPoses.FindOrAdd(Oval|Necks[Rank.key%4]).Emplace(
            BodyTurn,At(0.,0.,151.),FVector(.232,.245,.106));
        PropPoses.FindOrAdd(Rank.key%2?0x513722:0x765337).Emplace(
            BodyTurn,At(-7.,-21.,92.),FVector(.197,.095,.159));
        PropPoses.FindOrAdd(0x986f4a).Emplace(
            BodyTurn,At(-7.,-21.,99.),FVector(.204,.111,.04));
    }
    if(!Rank.flash)return;
    rev::cast::field::powder([&](const auto& P,bool Show) {
        if(!Show)return;
        const uint32 Shape=uint32(P.shape)<<24;
        Part(Shape|(1u<<26)|P.tint,{118.5+P.x*100.,P.y*100.,4.1+P.z*100.},{P.w,P.d,P.h},P.pitch);
    },Rank.flash,6,Rank.key);
}
