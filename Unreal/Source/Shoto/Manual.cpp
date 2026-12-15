#include "Kitsune.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace
{
    // Road speed (cm/s) at the limiter, ordered R, N, 1..5.
    constexpr float Redline[]={680,0,1020,1560,2000,2270,2450};
    constexpr float Pull[]={420,0,725,565,440,345,280};
}

void AKitsune::Hint(const TCHAR* Message)
{
    ShiftHint=Message;
    HintTime=1.6f;
}

void AKitsune::ToggleBox()
{
    if(FMath::Abs(Speed)>3){Hint(TEXT("Detente para cambiar AT / MT"));return;}
    Manual=!Manual;
    Speed=Clutch=StallTime=0;
    Pedal=Stalled=false;
    Gear=0;
    Hint(Manual?TEXT("Manual   /   Shift + 1 para salir"):TEXT("Automatico"));
}

void AKitsune::SelectGear(int32 Next)
{
    if(!Manual || Next==Gear || Next< -1 || Next>5) return;
    if(!Pedal){Hint(TEXT("Pisa el embrague"));return;}
    if((Next<0 && FMath::Abs(Speed)>15)||(Next>0 && Speed< -15))
    {Hint(TEXT("Detente antes de invertir"));return;}
    if(Next && FMath::Abs(Speed)>Redline[Next+1]*1.015f)
    {Hint(TEXT("Reduccion bloqueada por RPM"));return;}
    Gear=Next;
    Clutch=1; // Keyboard chord may arrive in a single frame.
    StallTime=0;
    ShiftHint.Reset();
}

void AKitsune::ManualDrive(float Dt,float Gas,bool Brake)
{
    Clutch=FMath::FInterpConstantTo(Clutch,Pedal?1.f:0.f,Dt,Pedal?12.f:2.6f);
    if(Stalled && Clutch>.95f && Fuel>0)
    {
        Stalled=false;
        StallTime=0;
        Hint(TEXT("Motor encendido"));
    }
    const float Engaged=Gear?1-FMath::SmoothStep(.02f,.84f,Clutch):0;
    const float Throttle=FMath::Max(0.f,Gas);
    const float Limit=Redline[Gear+1];
    const float Ratio=Limit?FMath::Abs(Speed)/Limit:0;
    const float ShaftRPM=Ratio*7500;
    const float FreeRPM=900+Throttle*6630;
    const float Target=FMath::Lerp(FreeRPM,FMath::Max(700.f,ShaftRPM),Engaged);
    const bool Lugging=Engaged>.97f && ShaftRPM<580 && (Throttle<.13f || Gear>2);
    StallTime=Lugging?StallTime+Dt:0.f;
    if(StallTime>.28f) Stalled=true;
    RPM=FMath::FInterpTo(RPM,Stalled?0.f:FMath::Min(7600.f,Target),Dt,10.f);
    bBraking=Brake || Gas<0;
    const float Drag=42+Engaged*(98+Ratio*115)*(1-Throttle);
    if(!bBraking && !Stalled && Engaged>0 && Throttle>0 && Ratio<1)
    {
        const float Torque=.73f+.27f*FMath::Sin(FMath::Min(Ratio,1.f)*PI);
        const float Acceleration=Pull[Gear+1]*Throttle*Engaged*Torque;
        Speed=FMath::FInterpConstantTo(Speed,Gear<0?-Limit:Limit,Dt,Acceleration);
    }
    Speed=FMath::FInterpConstantTo(Speed,0.f,Dt,bBraking?(Brake?1340.f:-Gas*1260.f):Drag);
}

void AKitsune::TestManual(float Dt,float& Gas,bool& Brake)
{
    const float Prev=TestTime;
    TestTime+=FMath::Min(.1f,Dt);
    auto At=[&](float T){return Prev<T && TestTime>=T;};
    Gas=TestTime<2?0:TestTime<12?1:TestTime>=15 && TestTime<16?1:0;
    Brake=TestTime>=12 && TestTime<14.6f;
    Pedal=false;
    if(At(.15f)) SelectGear(1);
    if(At(.35f)){Pedal=true;SelectGear(1);}
    if(TestTime>=1.55f && TestTime<2) Pedal=true;
    for(int I=0;I<4;I++)
    {
        float T=3.65f+I*1.73f;
        if(At(T)){Pedal=true;SelectGear(2+I);}
    }
    if(At(9.9f)){Pedal=true;SelectGear(1);}
    if(At(10.55f)){Pedal=true;SelectGear(-1);}
    if(At(11.4f)) ToggleBox();
    if(At(12)){Pedal=true;SelectGear(0);}
    if(At(14.9f)){Pedal=true;SelectGear(-1);}
    if(At(16)){Pedal=true;SelectGear(0);}
    if(TestTime>=16) Brake=true;
    if(At(17)) ToggleBox();
    for(float Mark:{.25f,1.4f,1.95f,3.5f,5.2f,7.f,8.6f,9.2f,10.f,10.7f,11.6f,12.5f,15.9f,17.2f})
        if(At(Mark))
        {
            UE_LOG(LogTemp,Display,TEXT("MT5 %.2f manual=%d gear=%d clutch=%.2f stalled=%d speed=%.1f rpm=%.0f"),
                Mark,int(Manual),Gear,Clutch,int(Stalled),Speed*.036f,RPM);
            if(Mark==9.2f || Mark==11.6f)
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
                    (Mark==9.2f?TEXT("Quinta.png"):TEXT("Manual.png"))),true,false);
        }
    if(TestTime>17.5f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}
