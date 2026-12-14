#pragma once
#include "CoreMinimal.h"

namespace Tokyo
{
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
