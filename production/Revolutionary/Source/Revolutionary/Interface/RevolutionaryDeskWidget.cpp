#include "RevolutionaryDeskWidget.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"

void URevolutionaryDeskWidget::PreparePaintings()
{
    if (!Paintings.IsEmpty() || !FApp::CanEverRender()) return;
    int32 Verified=0;
    for (const TCHAR* File : {TEXT("company_portraits_sheet.jpg"),TEXT("company_13_24.jpg"),
                              TEXT("alder_brook.jpg"),TEXT("refuge.jpg"),TEXT("doorstep.jpg"),TEXT("workday.jpg"),TEXT("care.jpg"),TEXT("yard.jpg")})
    {
        UTexture2D* Plate=FImageUtils::ImportFileAsTexture2D(FPaths::Combine(FPaths::ProjectDir(),TEXT("Campaign"),File));
        const bool Sheet=Paintings.Num()<2;
        const bool Ok=Plate && Plate->GetSizeX()==(Sheet?1152:1344) && Plate->GetSizeY()==(Sheet?864:756);
        Paintings.Add(Ok?Plate:nullptr);
        if (Ok) ++Verified;
        else UE_LOG(LogTemp, Warning, TEXT("Missing campaign image or unexpected size %s"),File);
    }
    UE_LOG(LogTemp,Display,TEXT("RV_CAMPAIGN_IMAGES count=%d"),Verified);
}

// Soft smoke projected from the physical muzzle, behind the sight and
// status text. The lobes share a single alpha mask for the whole session.
void URevolutionaryDeskWidget::DrawPowder(float X,float Y,float Size,float Alpha)
{
    if(!FApp::CanEverRender() || Alpha<=0.f || Size<1.f)return;
    if(!PowderMask) {
        constexpr int32 Side=128;
        TArray64<uint8> Pixels;
        Pixels.SetNumUninitialized(Side*Side*4);
        for(int32 J=0;J<Side;++J)for(int32 I=0;I<Side;++I) {
            const float U=(I+.5f)/64.f-1.f,V=(J+.5f)/64.f-1.f;
            float Density=0.f;
            float Scale=2.7f,Weight=.65f;
            for(int32 N=0;N<5;++N) {
                Density+=Weight*FMath::PerlinNoise2D(FVector2D(U*Scale+7.,V*Scale+11.));
                Scale*=2.04f;
                Weight*=.55f;
            }
            const float Air=FMath::Clamp(1.f-U*U-V*V,0.f,1.f);
            const float Opacity=FMath::Clamp(Air*Air*(.76f+Density*1.6f),0.f,1.f);
            const int32 K=(J*Side+I)*4;
            Pixels[K]=226;Pixels[K+1]=238;Pixels[K+2]=242;
            Pixels[K+3]=uint8(Opacity*255.f);
        }
        PowderMask=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,Pixels);
        if(!PowderMask)return;
        PowderMask->UpdateResource();
    }
    Powder.items.push_back({{X-.5f*Size,Y-.45f*Size,Size,.90f*Size},0xffffff,{},0,false,-FMath::RoundToInt(Alpha*255.f)});
}

void URevolutionaryDeskWidget::ResetDesk()
{
    ClearPowder();
    Desk.reset();
    FrameData = {};
    Rider.items.clear();
    Tag.items.clear();
    bToggleTeam = bTeamCamera = false;
    LastTick = LastHover = -1;
    bConsumed = bOverPanel = false;
    InvalidateLayoutAndVolatility();
}

void URevolutionaryDeskWidget::UpdateDesk(APlayerController &PC, rev::Story &Village, bool bReadInput)
{
    int32 W = 0, H = 0;
    PC.GetViewportSize(W, H);
    if (W <= 0 || H <= 0) { bConsumed = bOverPanel = true; return; }
    PreparePaintings();
    const rev::desk::Fit Fit(static_cast<float>(W), static_cast<float>(H));
    float X = -1, Y = -1;
    if (PC.bShowMouseCursor && PC.GetMousePosition(X, Y))
    {
        X = (X - Fit.left) / Fit.scale;
        Y = (Y - Fit.top) / Fit.scale;
    }
    else
        X = Y = -1;

    // At most one action per frame. A modal cannot accept the input which opened it.
    bConsumed = false;
    const rev::desk::Bounds WagonKey{1446,140,111,40};
    const bool CanWatch=!Village.officer && !Village.occupied() && !Desk.holdsClock();
    const bool OverWagon=CanWatch && WagonKey.has(X,Y);
    const bool Survey=Desk.placingHouse();
    const bool OnMap=PC.bShowMouseCursor && X>=0 && Y>=0 && !FrameData.covered(X,Y);
    const bool Click=PC.WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (bReadInput)
    {
        if (Survey)
        {
            const int StepX=int(PC.WasInputKeyJustPressed(EKeys::Right))-int(PC.WasInputKeyJustPressed(EKeys::Left));
            const int StepY=int(PC.WasInputKeyJustPressed(EKeys::Down))-int(PC.WasInputKeyJustPressed(EKeys::Up));
            if (PC.WasInputKeyJustPressed(EKeys::RightMouseButton))
                bConsumed=Desk.key(Village,"Esc");
            else if (StepX || StepY)
            {
                const auto Current=Desk.houseAim();
                Desk.aimHouse({Current.x+StepX,Current.y+StepY});
                bConsumed=true;
            }
            else if (OnMap && (Click || PointerX!=X || PointerY!=Y))
            {
                // Stationary pointers leave keyboard selection alone. Placement is
                // always measured against the flat meadow, never a roof or a tree.
                FVector Origin,Ray;
                if (PC.DeprojectMousePositionToWorld(Origin,Ray) && Ray.Z<-.001)
                {
                    const FVector Ground=(Origin-Ray*(Origin.Z/Ray.Z))*.01;
                    bConsumed=Desk.groundHouse(Village,{Ground.X,Ground.Y},Click);
                }
                else if (Click) bConsumed=true;
            }
        }
        PointerX=X;
        PointerY=Y;
        struct FBinding
        {
            FKey Key;
            const char *Token;
        };
        static const FBinding Bindings[] = {{EKeys::Escape, "Esc"},  {EKeys::P, "P"},
                                            {EKeys::M, "M"},         {EKeys::N, "N"},         {EKeys::Y, "Y"},
                                            {EKeys::E, "E"},         {EKeys::J, "J"},         {EKeys::K, "K"}, {EKeys::O, "O"},
                                            {EKeys::Hyphen, "Minus"}, {EKeys::Equals, "Equals"},
                                            {EKeys::Subtract, "Minus"}, {EKeys::Add, "Equals"},
                                            {EKeys::Tab, "Tab"},     {EKeys::One, "1"},
                                            {EKeys::Two, "2"},       {EKeys::Three, "3"},
                                            {EKeys::Four, "4"},      {EKeys::Five, "5"},
                                            {EKeys::Six, "6"},       {EKeys::Seven, "7"}, {EKeys::Eight, "8"}, {EKeys::Nine, "9"}, {EKeys::Zero, "0"}, {EKeys::SpaceBar, "Space"},
                                            {EKeys::T, "T"},         {EKeys::C, "C"},
                                            {EKeys::R, "R"},         {EKeys::B, "B"},
                                            {EKeys::G, "G"},         {EKeys::L, "L"},
                                            {EKeys::I, "I"},         {EKeys::U, "U"},
                                            {EKeys::Q, "Q"},         {EKeys::Z, "Z"},
                                            {EKeys::H, "H"},         {EKeys::X, "X"},
                                            {EKeys::F, "F"},         {EKeys::V, "V"},         {EKeys::Enter, "Enter"},
                                            {EKeys::Up, "Up"},       {EKeys::Down, "Down"},
                                            {EKeys::Left, "Left"},   {EKeys::Right, "Right"},
                                            {EKeys::PageUp, "PgUp"}, {EKeys::PageDown, "PgDn"}};
        for (const FBinding &Bind : Bindings)
        {
            if (!bConsumed && PC.WasInputKeyJustPressed(Bind.Key) && Desk.key(Village, Bind.Token))
            {
                bConsumed = true;
                break;
            }
        }
        if (!bConsumed && CanWatch && (PC.WasInputKeyJustPressed(EKeys::F) ||
            (OverWagon && PC.WasInputKeyJustPressed(EKeys::LeftMouseButton))))
            bToggleTeam = bConsumed = true;
        if (!bConsumed && PC.bShowMouseCursor && PC.WasInputKeyJustPressed(EKeys::LeftMouseButton))
            bConsumed = Desk.click(Village, X, Y);
    }
    const auto *Hit = FrameData.hit(X, Y);
    const int32 Hover = OverWagon ? -2 : Hit ? static_cast<int32>(Hit - FrameData.buttons.data()) : -1;
    // bReadInput=false forces a refresh after external state changes even on a paused clock.
    if (!bReadInput || Survey || bConsumed || LastTick != Village.ticks || LastHover != Hover)
    {
        FrameData = Desk.paint(Village, X, Y);
        if (!Village.officer && !Village.occupied() && !Desk.holdsClock())
        {
            FrameData.items.push_back({WagonKey,OverWagon?0x386a5bu:0x284b45u,{},0,false});
            FrameData.items.push_back({{1458,150,99,26},0xf9cd79,bTeamCamera?"F   Return":"F   Follow",16,true});
        }
        LastTick = Village.ticks;
        LastHover = Hover;
        InvalidateLayoutAndVolatility();
    }
    bOverPanel = FrameData.covered(X, Y);
}

bool URevolutionaryDeskWidget::WorkerMarker(const std::string& WorkerName,float X,float Y,bool Company)
{
    if (Tag.items.empty() && WorkerName.empty()) return false;
    Tag.items.clear();
    // These bounds keep the tag between the sidebars, petition strip and watch.
    const bool Place=Company ? X>=157 && X<=1090 && Y>=274 && Y<=682 :
        X>=516 && X<=1106 && Y>=300 && Y<=569;
    if (!WorkerName.empty() && Place)
    {
        auto Block=[this](rev::desk::Bounds Box,unsigned Color)
        {
            Tag.items.push_back({Box,Color,{},0,false});
        };
        const float W=FMath::Max(141.f,33.f+11.1f*float(WorkerName.size()));
        Block({X-2,Y-27,4,27},0x163230);
        Block({X-1,Y-26,2,26},0xf9cd79);
        Block({X-W*.5f-1,Y-61,W+2,36},0xe5b866);
        Block({X-W*.5f,Y-60,W,34},Company?0x173556:0x163230);
        if (Company) Block({X-W*.5f,Y-60,5,34},0xffcc73);
        Tag.items.push_back({{X-W*.5f+13,Y-54,W-18,26},0xffedc6,WorkerName,17,true});
    }
    InvalidateLayoutAndVolatility();
    return !Tag.items.empty();
}

int32 URevolutionaryDeskWidget::NativePaint(const FPaintArgs &Args, const FGeometry &Geometry,
                                            const FSlateRect &Culling, FSlateWindowElementList &Elements,
                                            int32 Layer, const FWidgetStyle &Style, bool bParentEnabled) const
{
    int32 Top = Super::NativePaint(Args, Geometry, Culling, Elements, Layer, Style, bParentEnabled);
    const auto Local = Geometry.GetLocalSize();
    const rev::desk::Fit Fit(static_cast<float>(Local.X), static_cast<float>(Local.Y));
    if (Fit.scale <= 0)
        return Top;
    const FSlateBrush *White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
    for (const auto* Page : {&Powder,&Tag,&FrameData,&Rider})
    for (const auto &Item : Page->items)
    {
        const auto Box = Fit.place(Item.box);
        const auto PaintGeo =
            Geometry.ToPaintGeometry(FVector2f(Box.w, Box.h), FSlateLayoutTransform(FVector2f(Box.x, Box.y)));
        const auto Tint = FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Item.rgb >> 16),
                                                             static_cast<uint8>(Item.rgb >> 8),
                                                             static_cast<uint8>(Item.rgb), 255));
        ++Top;
        if (Page==&Powder && PowderMask) {
            FSlateBrush Cloud;
            Cloud.DrawAs=ESlateBrushDrawType::Image;
            Cloud.SetResourceObject(PowderMask.Get());
            FSlateDrawElement::MakeBox(Elements,Top,PaintGeo,&Cloud,ESlateDrawEffect::None,
                FLinearColor(1.f,1.f,1.f,float(-Item.plate)/255.f));
            continue;
        }
        if (Item.plate>0)
        {
            const int32 Cell=Item.plate-1;
            const int32 Atlas=Cell<24?Cell/12:Cell-22;
            if (Paintings.IsValidIndex(Atlas) && Paintings[Atlas])
            {
                FSlateBrush Picture;
                Picture.DrawAs=ESlateBrushDrawType::Image;
                Picture.SetResourceObject(Paintings[Atlas].Get());
                if (Cell<24)
                {
                    // Half-texel inset stops the adjacent portrait bleeding into the frame.
                    const float X=(Cell%4)*288.f,Y=((Cell%12)/4)*288.f;
                    Picture.SetUVRegion(FBox2f(FVector2f((X+.5f)/1152.f,(Y+.5f)/864.f),
                                               FVector2f((X+287.5f)/1152.f,(Y+287.5f)/864.f)));
                }
                FSlateDrawElement::MakeBox(Elements,Top,PaintGeo,&Picture,ESlateDrawEffect::None,FLinearColor::White);
                continue;
            }
        }
        if (Item.text.empty())
        {
            FSlateDrawElement::MakeBox(Elements, Top, PaintGeo, White, ESlateDrawEffect::None, Tint);
            continue;
        }
        const auto Font =
            FCoreStyle::GetDefaultFontStyle(Item.bold ? TEXT("Bold") : TEXT("Regular"),
                                            FMath::Max(1, FMath::RoundToInt(Item.size * Fit.scale * 0.75f)));
        const FString Label(UTF8_TO_TCHAR(Item.text.c_str()));
        Elements.PushClip(FSlateClippingZone(PaintGeo));
        FSlateDrawElement::MakeText(Elements, Top, PaintGeo, Label, Font, ESlateDrawEffect::None, Tint);
        Elements.PopClip();
    }
    return Top;
}
