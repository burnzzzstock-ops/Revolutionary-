// Four physical landmarks, aligned with the same points used for interaction.
// The small blue wool ties lead from the snapped axle to the keg and ferry.
{
    constexpr uint32 Wood=0x765036, LightWood=0xaa7950, Beam=0x4d3325, Band=0x433d38;
    constexpr uint32 Wool=0x2679b5, BluePaint=0x215785, Brass=0xc48a3e, Paper=0xeee1bc;
    const auto TrailPart=[&](int32 Index,double X,double Y,double Z,double Width,double Depth,
                             double Rise,uint32 Dye,double Heading=0.,double Tilt=0.,
                             const TCHAR* Shape=TEXT("Cube"))
    {
        const rev::Point Mark=rev::trail::Sites[Index].pos;
        auto* Part=Piece(Shape,{Mark.x+X,Mark.y+Y},Z,FVector(Width,Depth,Rise),Dye,Heading);
        if(Tilt!=0.)Part->SetRelativeRotation(FRotator(Tilt,Heading,0.));
        TrailProps.Add(Part);
    };
    // A letter pinned to the road face of the muster board.
    TrailPart(0,0,0,1.21,.17,.15,2.45,Beam);
    for(double Level:{1.23,1.48,1.73})TrailPart(0,0,.105,Level,1.31,.11,.24,LightWood);
    TrailPart(0,0,.17,1.49,.405,.023,.51,Paper);
    TrailPart(0,0,.19,1.7,.034,.021,.034,Band);
    TrailPart(0,0,.035,1.91,1.48,.38,.085,Beam);
    TrailPart(0,.34,0,2.19,.71,.045,.34,0x973e2c);
    TrailPart(0,.34,0,2.28,.73,.048,.044,Paper);
    TrailPart(0,-.48,-.12,.3,.65,.54,.61,Wood,-8.);
    TrailPart(0,-.48,-.12,.6,.72,.58,.065,LightWood,-8.);
    // A wheel with a missing section of rim. The child marked each spoke.
    TrailPart(1,.23,0,.47,1.09,.155,.17,Beam,0.,-21.);
    TrailPart(1,-.17,0,.625,.26,.26,.42,Wood,0.,90.,TEXT("Cylinder"));
    for(int32 N=0;N<12;++N)
    {
        const double Angle=N*30.;
        const double Axis=Angle*.017453292519943295;
        const double Y=std::cos(Axis),Z=std::sin(Axis);
        if(N!=2 && N!=3)TrailPart(1,-.14,.604*Y,.625+.604*Z,.33,.108,.082,Beam,90.,Angle+90.);
        const double Ray=Axis+.2617993877991494;
        TrailPart(1,-.14,.31*std::cos(Ray),.625+.31*std::sin(Ray),.58,.063,.063,
                  N%2?Wood:LightWood,90.,Angle+15.);
        TrailPart(1,-.178,.41*std::cos(Ray),.625+.41*std::sin(Ray),.042,.017,.067,Paper,90.,Angle+15.);
    }
    TrailPart(1,0,-.26,.62,.2,.36,.037,Wool,90.,37.);
    TrailPart(1,-.12,-.42,.34,.035,.11,.48,Wool);
    // Blue-painted cask with hoops, head and bung.
    TrailPart(2,0,0,.54,.75,.75,1.09,BluePaint,0.,0.,TEXT("Cylinder"));
    TrailPart(2,0,0,.54,.803,.803,.56,Wool,0.,0.,TEXT("Cylinder"));
    for(double H:{.09,.28,.8,1.026})
        TrailPart(2,0,0,H,.826,.826,.065,Band,0.,0.,TEXT("Cylinder"));
    TrailPart(2,0,0,1.09,.69,.69,.025,LightWood,0.,0.,TEXT("Cylinder"));
    TrailPart(2,.17,-.08,1.118,.095,.095,.036,Beam,0.,0.,TEXT("Cylinder"));
    TrailPart(2,.56,.02,.94,.09,.09,1.93,Wood);
    TrailPart(2,.56,.18,1.71,.052,.38,.26,Wool);
    // Bank-side bronze bell with an iron clapper and hemp pull.
    for(double Side:{-1.,1.})
    {
        TrailPart(3,Side*.49,0,1.09,.14,.15,2.22,Beam);
        TrailPart(3,Side*.49,0,.114,.27,.36,.245,0x777268);
        TrailPart(3,Side*.49,0,1.33,.156,.162,.14,Wool);
    }
    TrailPart(3,0,0,2.12,1.34,.21,.16,Wood);
    TrailPart(3,0,0,1.96,.09,.09,.24,Band);
    TrailPart(3,0,0,1.72,.45,.45,.46,Brass,0.,0.,TEXT("Sphere"));
    TrailPart(3,0,0,1.585,.455,.455,.23,Brass,0.,0.,TEXT("Cylinder"));
    TrailPart(3,0,0,1.464,.58,.58,.092,0xdba451,0.,0.,TEXT("Cylinder"));
    TrailPart(3,0,0,1.39,.135,.135,.18,Band,0.,0.,TEXT("Sphere"));
    TrailPart(3,0,0,1.06,.033,.033,.57,Paper,0.,0.,TEXT("Cylinder"));
    TrailPart(3,0,0,.755,.09,.09,.119,Wood,0.,0.,TEXT("Sphere"));
}
