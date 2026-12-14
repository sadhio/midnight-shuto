#include "Tokyo.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"

const Tokyo::Network& Tokyo::City()
{
    static const Network Layout;
    return Layout;
}

Tokyo::Network::Network()
{
    FVector Last(0,13400,0);
    auto To=[&](FVector End){ Streets.Add({Last,End}); Last=End; };
    auto Arc=[&](double X,double Y,int Start){
        for(int I=1;I<=18;++I)
            To(FVector(X,Y,0)+FRotator(0,Start+5*I,0).Vector()*3600);
    };
    To({0,8000,0});
    To({0,-8000,0});
    To({0,-13400,0});
    Arc(3600,-13400,180);
    To({32400,-17000,0});
    Arc(32400,-13400,270);
    To({36000,13400,0});
    Arc(32400,13400,0);
    To({3600,17000,0});
    Arc(3600,13400,90);
    OuterCount=Streets.Num();
    Junctions={{18000,-17000,0},{18000,17000,0},{18000,0,0},{36000,0,0}};
    Streets.Add({Junctions[0],Junctions[1]});
    Streets.Add({Junctions[2],Junctions[3]});
}

FVector Tokyo::Network::Nearest(FVector P) const
{
    FVector Best=Streets[0].A;
    double D=DBL_MAX;
    for(const auto& Road:Streets)
    {
        const FVector Q=Road.Closest(P);
        const double Dist=(Q-P).SizeSquared();
        if(Dist<D){D=Dist; Best=Q;}
    }
    return Best;
}
