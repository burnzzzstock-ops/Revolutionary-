#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StoryDesk.h"
#include "RevolutionaryDeskWidget.generated.h"

class APlayerController;
class UTexture2D;

// Single-player, full viewport, polled before world input. No stored simulation pointer.
UCLASS()
class URevolutionaryDeskWidget final : public UUserWidget
{
    GENERATED_BODY()
public:
    void ResetDesk();
    void ClearPowder() { Powder.items.clear(); }
    void DrawPowder(float X,float Y,float Size,float Alpha);
    bool HasPowder() const {return PowderMask && !Powder.items.empty();}
    void ShowRider(rev::desk::Frame&& View) {
        if(View.items.empty() && Rider.items.empty())return;
        Rider=std::move(View);
        InvalidateLayoutAndVolatility();
    }
    void ShowWatch(rev::desk::Frame&& View) {
        FrameData=std::move(View);
        Tag.items.clear();
        LastTick=-1;
        InvalidateLayoutAndVolatility();
    }
    bool WorkerMarker(const std::string& WorkerName={},float X=0.f,float Y=0.f,bool Company=false);
    bool TakeWagonRequest() { const bool Request=bToggleTeam; bToggleTeam=false; return Request; }
    void ShowWagonState(bool Active) { bTeamCamera=Active; LastTick=-1; }
    void UpdateDesk(APlayerController& PC, rev::Story& Village, bool bReadInput = true);
    bool AtTitle() const { return Desk.atTitle(); }
    void Notify(const std::string& Text) { Desk.notify(Text); }
    rev::desk::StoryDesk& SmokeDesk() { return Desk; }
    bool HoldsClock() const { return Desk.holdsClock(); }
    bool BlocksWorldPointer() const { return bOverPanel || HoldsClock(); }
    bool ConsumedDeskInput() const { return bConsumed; }
protected:
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry,
        const FSlateRect& Culling, FSlateWindowElementList& Elements, int32 Layer,
        const FWidgetStyle& Style, bool bParentEnabled) const override;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Paintings;
    void PreparePaintings();
    rev::desk::StoryDesk Desk;
    rev::desk::Frame FrameData;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> PowderMask;
    rev::desk::Frame Tag, Rider, Powder;
    bool bOverPanel = false;
    bool bToggleTeam = false, bTeamCamera = false;
    bool bConsumed = false;
    float PointerX = -1, PointerY = -1;
    int32 LastTick = -1;
    int32 LastHover = -1;
};
