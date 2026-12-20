// DrawRaid owns the lifetime of LodgeProps. Local +Y faces the depot road.
// Keep the lower floor open east to west for the house cart at world y=-5.
{
    constexpr uint32 LodgeOak=0x583926, LodgePine=0xa57047, LodgeAsh=0x7c5136;
    constexpr uint32 LodgeBlue=0x205980, LodgeChalk=0xe3cea7, LodgeSlate=0x464949;
    constexpr uint32 LodgeBrick=0x934e38, LodgeIron=0x373635, LodgeGold=0xe5ad52;
    const auto LodgePiece=[&](double X,double Y,double Z,double Width,double Depth,double HeightM,
                              uint32 Color,double Heading=0.,double Rise=0.,const TCHAR* Shape=TEXT("Cube"))
    {
        auto* Timber=Piece(Shape,{-11.+X,-4.3+Y},Z,FVector(Width,Depth,HeightM),Color,Heading);
        if(Rise!=0.)Timber->SetRelativeRotation(FRotator(Rise,Heading,0.));
        LodgeProps.Add(Timber);
    };

    // The sleeping loft spans the unloading bay. Two knee braces face the road.
    LodgePiece(0,-.33,2.33,4.42,3.26,.21,LodgeOak);
    LodgePiece(0,-.23,2.86,4.17,2.86,.89,LodgeChalk);
    for(double End:{-1.,1.})
    {
        for(double Face:{-1.87,1.14})
        {
            LodgePiece(End*2.06,Face,.14,.34,.24,.30,0x73685b);
            LodgePiece(End*2.06,Face,1.77,.18,.18,3.04,LodgeOak);
        }
        LodgePiece(End*1.72,1.14,1.94,.92,.15,.14,LodgeAsh,0.,End*43.);
        LodgePiece(End*1.39,1.14,1.13,1.27,.11,2.25,LodgeAsh);
        LodgePiece(End*.71,1.14,1.16,.15,.18,2.28,LodgeOak);
        LodgePiece(End*1.36,1.22,1.45,.84,.08,.94,LodgeChalk);
        LodgePiece(End*1.36,1.27,1.45,.71,.04,.80,0x433d32);
        LodgePiece(End*1.36,1.30,1.45,.046,.045,.86,LodgePine);
        LodgePiece(End*1.36,1.30,1.45,.77,.045,.05,LodgePine);
        LodgePiece(End*1.36,1.23,2.86,.68,.09,.58,LodgeBlue);
        LodgePiece(End*1.36,1.29,2.86,.06,.04,.61,LodgeChalk);
        // Stepped gables behind the rakes, with the roof pitched across Y.
        for(int32 Course=0;Course<6;++Course)
            LodgePiece(End*2.06,-.23,3.33+Course*.155,.16,2.89-Course*.49,.158,
                       Course%2?LodgePine:LodgeAsh);
        LodgePiece(0,-.23+End*.84,3.72,2.02,4.79,.14,LodgeSlate,90.,-End*30.);
        LodgePiece(0,-.23+End*1.69,3.20,4.83,.115,.17,LodgePine);
        for(double Side:{-1.,1.})
            LodgePiece(Side*2.36,-.23+End*.84,3.71,2.01,.12,.21,LodgeOak,90.,-End*30.);
    }
    LodgePiece(0,-.23,4.245,4.91,.19,.145,LodgeOak);
    LodgePiece(0,1.35,2.32,1.64,.10,.34,LodgeBlue);
    for(double Angle:{-29.,29.})LodgePiece(0,1.42,2.32,.61,.05,.055,LodgeChalk,0.,Angle);
    LodgePiece(0,1.39,.075,1.39,.49,.15,0x807769);

    // Brick flue and a blue rally flag with a pale stripe and gold finial.
    LodgePiece(1.46,-.78,4.01,.53,.50,1.64,LodgeBrick);
    LodgePiece(1.46,-.78,4.76,.65,.62,.15,LodgeSlate);
    LodgePiece(1.46,-.78,4.87,.35,.33,.09,LodgeIron);
    LodgePiece(-1.98,1.14,4.10,.078,.078,2.38,LodgeOak);
    LodgePiece(-1.98,1.14,5.31,.17,.17,.17,LodgeGold,0.,0.,TEXT("Sphere"));
    LodgePiece(-1.55,1.17,4.81,.88,.052,.62,LodgeBlue,4.);
    LodgePiece(-.87,1.13,4.77,.51,.052,.54,LodgeBlue,-16.);
    LodgePiece(-1.55,1.17,4.99,.88,.063,.055,LodgeChalk,4.);
    LodgePiece(-.87,1.13,4.95,.51,.063,.055,LodgeChalk,-16.);

    // A coopered keg, slatted chest and rolled canvas on the unloading apron.
    LodgePiece(-1.47,1.59,.41,.69,.69,.82,LodgePine,0.,0.,TEXT("Cylinder"));
    for(double Ring:{.12,.65})LodgePiece(-1.47,1.59,Ring,.72,.72,.063,LodgeIron,0.,0.,TEXT("Cylinder"));
    LodgePiece(1.48,1.58,.28,1.09,.64,.56,LodgePine);
    LodgePiece(1.48,1.58,.57,1.14,.69,.07,LodgeAsh);
    for(double Fastener:{1.13,1.83})LodgePiece(Fastener,1.58,.31,.065,.71,.62,LodgeIron);
    LodgePiece(1.48,1.58,.78,.32,.32,.97,LodgeChalk,0.,90.,TEXT("Cylinder"));
}
