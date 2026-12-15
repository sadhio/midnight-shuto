#pragma once
#include "CoreMinimal.h"

namespace Tokyo
{
    void Graphic(USceneComponent* Parent,const TCHAR* Name,FVector P,double Yaw,double Width,double Height);
    inline const FVector Pump(9500,-17940,0);
    inline const FVector Workshop(27000,-1610,0);
    inline bool InWorkshop(FVector P){return FMath::Abs(P.X-Workshop.X)<480 && P.Y<-890 && P.Y>-2270;}
    void BuildWorkshop(USceneComponent* Root,UMaterialInterface** Mats,TArray<FTransform>* Blocks);
    inline bool InBay(FVector P){return FMath::Abs(P.X-Pump.X)<635 && FMath::Abs(P.Y-Pump.Y)<230;}
    inline const TCHAR* DistrictName(FVector P)
    {
        if(InWorkshop(P)) return TEXT("AOBA   /   MOTOR SERVICE");
        if(P.X<4500) return TEXT("MATSUKAGE");
        if(P.Y<-14000) return TEXT("HIKARI   /   24H");
        if(P.X>32000) return TEXT("KIBA   /   PORT");
        if(P.Y>14000) return TEXT("SUMIRE   /   YOKOCHO");
        return TEXT("AOBA   /   CENTRAL");
    }
    struct Segment
    {
        FVector A,B;
        FVector Closest(FVector P) const { return FMath::ClosestPointOnSegment(P,A,B); }
    };
    struct Network
    {
        TArray<Segment> Streets;
        TArray<FVector> Junctions;
        int32 OuterCount;
        Network();
        FVector Nearest(FVector P) const;
        void Build(UWorld* World) const;
    };
    const Network& City();
}
