#include "StreetLife.h"
#include "Tokyo.h"
#include "Misc/FileHelper.h"

namespace
{
    const FVector Pickup(-232,1300,0);
    const FVector Stops[]={{24700,-17228,0},{36228,6600,0},{11800,17228,0}};
    const TCHAR* Clients[]={TEXT("Rin / Hikari"),TEXT("Ken / Kiba"),TEXT("Yui / Sumire")};
    FString Profile(bool Test)
    {
        return FPaths::ProjectSavedDir()/(Test?TEXT("Tests/ShiftTest.txt"):TEXT("SaveGames/Matsukage.txt"));
    }
}

FVector FShiftWork::Destination() const
{
    return Carrying?Stops[Deliveries%3]:Pickup;
}

void FShiftWork::Load(bool Test)
{
    FString Line;
    if(!FFileHelper::LoadFileToString(Line,*Profile(Test))) return;
    TArray<FString> Fields;
    Line.ParseIntoArray(Fields,TEXT("|"),false);
    const bool Legacy=Fields.Num()==6 && Fields[0]==TEXT("MS1");
    if(!Legacy && (Fields.Num()!=7 || Fields[0]!=TEXT("MS2"))) return;
    for(int I=1;I<Fields.Num();I++) if(!Fields[I].IsNumeric()) return;
    Yen=FMath::Clamp(FCString::Atoi(*Fields[1]),0,1000000000);
    XP=FMath::Clamp(FCString::Atoi(*Fields[2]),0,100000000);
    Deliveries=FMath::Clamp(FCString::Atoi(*Fields[3]),0,10000000);
    Served=FMath::Clamp(FCString::Atoi(*Fields[4]),0,10000000);
    FinishIndex=Legacy?0:FMath::Clamp(FCString::Atoi(*Fields[6]),0,4);
    Carrying=Fields[5]==TEXT("1");
}

void FShiftWork::Save(bool Test)
{
    const FString File=Profile(Test),Tmp=File+TEXT(".tmp");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
    const FString Line=FString::Printf(TEXT("MS2|%d|%d|%d|%d|%d|%d"),Yen,XP,Deliveries,Served,int(Carrying),FinishIndex);
    if(!FFileHelper::SaveStringToFile(Line,*Tmp)||!IFileManager::Get().Move(*File,*Tmp,true))
    {
        Message=TEXT("No se pudo guardar el progreso");
        MessageTime=5;
    }
}

FString FShiftWork::Objective(FVector P) const
{
    if(Pumping) return FString::Printf(TEXT("J  Cortar    %.1f / %d L    (+/- 1 L)"),Litres,Target());
    if(MessageTime>0) return Message;
    if(Tokyo::InBay(P)) return FString::Printf(TEXT("J   Aki  /  Despachar %d L    +800 yen"),Target());
    const double D=(Destination()-P).Size();
    if(D<585) return Carrying?FString::Printf(TEXT("J   Entregar a %s"),Clients[Deliveries%3]):TEXT("J   Haru  /  Aceptar reparto");
    return FString::Printf(TEXT("%s   %.0f m"),Carrying?Clients[Deliveries%3]:TEXT("Haru / Repartos"),D*.01);
}

void FShiftWork::Update(FVector P,float Speed,float Dt,bool Interact,bool Test)
{
    MessageTime-=Dt;
    auto Say=[&](FString Text){Message=Text; MessageTime=3;};
    const bool Stopped=FMath::Abs(Speed)<1;
    auto Pay=[&](int Salary,int Experience){
        const int Old=Level();
        Yen+=Salary; XP+=Experience;
        Say(FString::Printf(TEXT("+%d yen    +%d XP%s"),Salary,Experience,Old!=Level()?TEXT("    NIVEL +1"):TEXT("")));
        Save(Test);
    };
    if(Pumping)
    {
        if(!Stopped || !Tokyo::InBay(P))
        {
            Pumping=false;
            Say(TEXT("Turno cancelado al mover el auto"));
            return;
        }
        Litres+=Dt*3;
        if(!Interact && Litres<=Target()+1) return;
        Pumping=false;
        if(FMath::Abs(Litres-Target())<=1)
        {
            Served++;
            Pay(800,25);
        }
        else Say(TEXT("Fuera del margen. J para reintentar"));
        return;
    }
    if(!Interact) return;
    if(!Stopped){Say(TEXT("Detente para trabajar"));return;}
    if(Tokyo::InBay(P))
    {
        Litres=0; Pumping=true;
        return;
    }
    if((P-Destination()).Size()>585){Say(TEXT("Acercate al punto amarillo"));return;}
    Carrying=!Carrying;
    if(Carrying)
    {
        Say(FString::Printf(TEXT("Paquete para %s"),Clients[Deliveries%3]));
        Save(Test);
    }
    else
    {
        const int Salary=1500+500*(Deliveries%3);
        Deliveries++;
        Pay(Salary,50);
    }
}
