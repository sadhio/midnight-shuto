#pragma once
#include "CoreMinimal.h"

struct FWalker
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<USceneComponent> Legs[2],Shins[2],Arms[2],Umbrella;
    FVector Origin,Axis;
    double Span=0,Offset=0;
    float Heading=0;
    int Role=0;
};

struct FShiftWork
{
    int FinishIndex=0;
    int Yen=0,XP=0,Deliveries=0,Served=0;
    bool Carrying=false,Pumping=false;
    float Litres=0,MessageTime=0;
    FString Message;
    FVector Destination() const;
    int Target() const {return 12+(Served%4)*4;}
    int Level() const {return XP/100+1;}
    void Load(bool Test);
    void Save(bool Test);
    void Update(FVector P,float Speed,float Dt,bool Interact,bool Test);
    FString Objective(FVector P) const;
};
