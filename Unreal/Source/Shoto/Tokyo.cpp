#include "Tokyo.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/TextRenderComponent.h"

void Tokyo::Graphic(USceneComponent* Parent,const TCHAR* Name,FVector P,double Yaw,double Width,double Height)
{
    const FString Path=FString::Printf(TEXT("/Game/Shoto/Signs/M_%s.M_%s"),Name,Name);
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path);
    if(!Mat) return;
    auto* Face=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Face->SetupAttachment(Parent);
    Face->SetMobility(Parent->Mobility);
    Face->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    Face->SetMaterial(0,Mat);
    Face->SetCastShadow(false);
    Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    const FVector F=FRotator(0,Yaw,0).Vector();
    Face->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXY(FVector(F.Y,-F.X,0),-FVector::UpVector).ToQuat(),
        P,FVector(Width/100,Height/100,1)));
    Face->RegisterComponent();
}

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
    // Extend the usable shoulder through both entries to the filling station.
    const FVector Service(Workshop.X,FMath::Clamp(P.Y,-1780.,0.),0);
    if((P-Service).SizeSquared()<D){Best=Service;D=(P-Service).SizeSquared();}
    FVector Bay(FMath::Clamp(P.X,6620.,12380.),FMath::Clamp(P.Y,-17965.,-17000.),0);
    return (P-Bay).SizeSquared()<D?Bay:Best;
}

void Tokyo::Network::Build(UWorld* World) const
{
    UMaterialInterface* Mats[23]={};
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
        for(FName Tag:It->Tags)
            if(Tag.ToString().StartsWith(TEXT("RoadMat")))
            {
                int Index=FCString::Atoi(*Tag.ToString().Right(2));
                if(Index<15) Mats[Index]=It->GetStaticMeshComponent()->GetMaterial(0);
            }
    auto Surface=[&](int Slot,const TCHAR* Name,int Fallback){
        const FString Path=FString::Printf(TEXT("/Game/Shoto/Acabados/M_%s.M_%s"),Name,Name);
        auto* Finish=LoadObject<UMaterialInterface>(nullptr,*Path);
        Mats[Slot]=Finish?Finish:Mats[Fallback];
    };
    Surface(3,TEXT("Ame"),3);
    Surface(7,TEXT("Mosaic"),6);
    Surface(9,TEXT("Shutter"),0);
    Surface(13,TEXT("Showcase"),2);
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
        if(It->ActorHasTag("RoadMat03")) It->GetStaticMeshComponent()->SetMaterial(0,Mats[3]);
    AActor* District=World->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(District);
    District->SetRootComponent(Root);
    Root->SetMobility(EComponentMobility::Static);
    Root->RegisterComponent();
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UInstancedStaticMeshComponent* Groups[23]={};
    TArray<FTransform> Blocks[23];
    BuildWorkshop(Root,Mats,Blocks);
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Globe=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Mats[20]=Mats[0];
    Mats[21]=Mats[4];
    Mats[22]=Mats[14];
    for(int I=0;I<23;++I)
    {
        auto* G=NewObject<UInstancedStaticMeshComponent>(District);
        G->SetupAttachment(Root);
        G->SetMobility(EComponentMobility::Static);
        G->SetStaticMesh(I==22?Globe:I>=20?Cylinder:Cube);
        G->SetMaterial(0,Mats[I]);
        G->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        G->SetCastShadow(I==0 || I==6 || I==7 || (I>=15 && I<=20));
        Groups[I]=G;
        UE_LOG(LogTemp,Display,TEXT("TOKYO_MAT %d %s"),I,*GetNameSafe(Mats[I]));
    }
    FRandomStream Rand(1996);
    auto Glow=[&](FVector P,FLinearColor Color,float Power,float Radius){
        auto* L=NewObject<UPointLightComponent>(District);
        L->SetupAttachment(Root);
        L->SetMobility(EComponentMobility::Movable);
        L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetRelativeLocation(P);
        L->SetLightColor(Color);
        L->SetIntensity(Power);
        L->SetAttenuationRadius(Radius);
        L->SetSourceRadius(47);
        L->SetMaxDrawDistance(7200);
        L->SetCastShadows(false);
        L->RegisterComponent();
    };
    auto Sign=[&](FVector P,double Yaw,const TCHAR* Name,float Size){
        auto* Label=NewObject<UTextRenderComponent>(District);
        Label->SetupAttachment(Root);
        Label->SetRelativeLocationAndRotation(P,FRotator(0,Yaw,0));
        Label->SetText(FText::FromString(Name));
        Label->SetWorldSize(Size);
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->RegisterComponent();
    };
    Blocks[0].Emplace(FRotator::ZeroRotator,FVector(18000,0,-70),FVector(1200,1100,1));
    // Approach sign above the tunnel exit, with its supports outside the carriageway.
    Blocks[0].Emplace(FRotator::ZeroRotator,FVector(0,-10500,616),FVector(13,.18,.22));
    for(int S:{-1,1}) Blocks[6].Emplace(FRotator::ZeroRotator,FVector(630*S,-10500,308),FVector(.21,.21,6.16));
    Blocks[0].Emplace(FRotator::ZeroRotator,FVector(-169,-10500,531),FVector(7.2,.2,1.62));
    Graphic(Root,TEXT("Route"),{-169,-10488,531},90,701,151);
    // A second row of towers behind the street fronts, visible through junctions.
    for(int X=-12000;X<=48000;X+=3200)
    for(int Y=-30000;Y<=30000;Y+=3300)
    {
        const FVector P(X,Y,0);
        if((P-Nearest(P)).Size()<4200) continue;
        int H=Rand.RandRange(8,23)*320;
        Blocks[0].Emplace(FRotator::ZeroRotator,P+FVector(0,0,H*.5),FVector(20,19,H*.01));
        Blocks[14].Emplace(FRotator::ZeroRotator,P+FVector(0,0,H+20),FVector(.35,.35,.4));
        for(int A=0;A<360;A+=90)
        {
            const FRotator Rot(0,A,0);
            const FVector F=Rot.Vector(),R(-F.Y,F.X,0);
            if(F.Dot(Nearest(P)-P)<0) continue;
            for(int Z=700;Z<H-100;Z+=320)
                for(int J=-3;J<=3;J++)
                    if(Rand.FRand()<.28f)
                        Blocks[Rand.RandRange(1,2)].Emplace(Rot,P+F*(A%180?954:1004)+R*J*251+FVector(0,0,Z),FVector(.1,1.63,.84));
        }
    }
    for(int Id=0;Id<Streets.Num();++Id)
    {
        if(Id==1) continue; // Imported road between station and tunnel
        const Segment& Road=Streets[Id];
        const FVector F=(Road.B-Road.A).GetSafeNormal(), R(-F.Y,F.X,0);
        const double Len=(Road.B-Road.A).Size();
        const bool Bend=Len<400;
        auto At=[&](double D,double Side,double Z){return Road.A+F*D+R*Side+FVector(0,0,Z);};
        auto Box=[&](int M,double D,double Side,double Z,double L,double W,double H){
            Blocks[M].Emplace(F.Rotation(),At(D,Side,Z),FVector(L,W,H)/100);
        };
        auto Gap=[&](double D){
            double Dist=1e6;
            for(auto J:Junctions) Dist=FMath::Min(Dist,(J-At(D,0,0)).Size());
            return Dist;
        };
        int Tiles=FMath::Max(1,FMath::RoundToInt(Len/440));
        double Step=Len/Tiles;
        for(int K=0;K<Tiles;++K)
        {
            double D=(K+.5)*Step;
            Box(3,D,0,-10.3-(Id>=OuterCount?.24:0)-(Id%2)*.08,Step+(Bend?55:2),1030,20);
            if(Gap(D)>1050 && (!Bend || Id%2)) Box(4,D,0,.58,Step*.53,12,1);
            for(int S:{-1,1})
            {
                if(Id==OuterCount+1 && S<0 && FMath::Abs(At(D,0,0).X-Workshop.X)<810) continue;
                if(Gap(D)<730 || (Id==21 && S<0 && FMath::Abs(At(D,0,0).X-Pump.X)<3540)) continue;
                if((Id==0 && D>3350)||(Id==2 && D<920)) continue;
                Box(5,D,465*S,.65,Step+(Bend?45:1),9,.8);
                Box(6,D,645*S,1,Step+(Bend?75:1),278,22);
                Box(0,D,519*S,13,Step+(Bend?52:1),17,6);
                if(!Bend && K%3==1)
                {
                    Box(0,D,490*S,.54,78,24,1);
                    for(int Grate=-5;Grate<=5;Grate++)
                        Box(6,D+Grate*6,490*S,1.2,2.6,22,1);
                }
                if(!Bend && K%6==3 && Gap(D)>1900)
                {
                    // Painted straight-ahead arrows point along the left-hand lane.
                    Box(5,D,231*S,.74,163,13,.65);
                    for(int Wing:{-1,1})
                        Blocks[5].Emplace(FRotator(0,F.Rotation().Yaw+Wing*33.,0),
                            At(D-50*S,231*S+Wing*S*19,.78),FVector(.78,.122,.007));
                }
                if(Bend)
                {
                    Box(0,D,699*S,95,390,30,180);
                    for(int Z:{54,109}) Box(6,D,534*S,Z,370,10,9);
                    Box(0,D,534*S,62,10,10,118);
                    Box(4,D,525*S,115,14,15,15);
                    if(S<0 && Id%2)
                    {
                        Box(0,D,653*S,190,154,12,79);
                        for(int N:{-1,1}) Blocks[4].Emplace(
                            FRotator(32*N,F.Rotation().Yaw,0),At(D+18,644*S,190-16*N),FVector(.67,.05,.12));
                    }
                }
                if((Bend?Id:K)%4==(S==1?0:2))
                {
                    Box(20,D,555*S,321,14,14,642);
                    Box(0,D,466*S,642,17,192,11);
                    Box(8,D,388*S,632,85,40,9);
                    Glow(At(D,365*S,558),Id>=OuterCount?FLinearColor(.48f,.77f,1):FLinearColor(1,.62f,.31f),Bend?182:208,1280);
                }
            }
        }
        if(Bend)
        {
            Box(0,Len/2,-1200,367,485,880,738);
            Box(2,Len/2,-756,379,329,8,28);
            if(Id%3==0) Glow(At(Len/2,-562,270),FLinearColor(.12f,.68f,1),80,890);
            continue;
        }
        if(Id<3) continue;
        for(int S:{-1,1})
        {
            const int Count=FMath::FloorToInt(Len/1730);
            for(int K=0;K<Count;++K)
            {
                double Width=Len/Count,D=(K+.5)*Width;
                if(Id==OuterCount+1 && S<0 && FMath::Abs(At(D,0,0).X-Workshop.X)<1750) continue;
                if(Gap(D)<2050 || D<1200 || Len-D<1200) continue;
                if(Id==21 && S<0 && FMath::Abs(At(D,0,0).X-Pump.X)<4200) continue;
                int Floors=Rand.RandRange(3,11), Tint=Rand.RandRange(1,2);
                if(Id==40){Floors=2; Tint=2;}
                if(Id==59){Floors=Rand.RandRange(2,4); Tint=1;}
                if(Id>=OuterCount){Floors+=5; Tint=2;}
                double Height=Floors*325+411;
                Box(K%3?7:6,D,1390*S,Height/2,Width-30,1170,Height);
                Box(0,D,1210*S,Height+105,640,507,210);
                Box(0,D,811*S,218,Width-35,42,428);
                for(int Floor=0;Floor<Floors;++Floor)
                {
                    double Z=580+Floor*325;
                    Box(0,D,792*S,Z-108,Width-18,62,24);
                    if(Id!=40 && (K+Id)%3==1)
                    {
                        Box(6,D,740*S,Z-100,Width-62,149,19);
                        for(int H:{-55,-13}) Box(0,D,669*S,Z+H,Width-66,6,5);
                        for(int Post=-8;Post<=8;Post++) Box(0,D+Post*98,669*S,Z-55,4,5,91);
                        Box(6,D+471,717*S,Z-61,103,51,63);
                        for(int V=-2;V<=2;V++) Box(0,D+471,690*S,Z-61+V*9,87,3,4);
                    }
                    for(int N=-3;N<=3;++N)
                    {
                        Box(0,D+N*199,799*S,Z,161,17,146);
                        if(Rand.FRand()>.38f) continue;
                        Box(Tint,D+N*199,798*S,Z,139,18,106);
                        Box(0,D+N*199,784*S,Z,6,13,111);
                    }
                }
                const int Accent=Id==40?4:Id==59?14:Id>=OuterCount?2:K%3==0?14:K%3==1?2:4;
                const int Style=Id==40?0:Id==59 && K%3!=0?4:(K+Id+(S>0?2:0))%5;
                if(Id==40)
                {
                    for(int N=-7;N<=7;++N) Box(6,D+N*105,766*S,652,12,34,615);
                    Box(4,D,748*S,850,1610,15,32);
                    Sign(At(D,735*S,742),F.Rotation().Yaw-S*90,TEXT("KIBA   /   CARGO"),83);
                }
                if(Id>=OuterCount) Box(2,D-806,767*S,Height*.5,12,19,Height-200);
                Box(0,D,742*S,325,Width-16,188,26);
                Box(Accent,D,645*S,322,Width-18,9,14);
                for(int N=-5;N<=5;++N)
                {
                    const bool Open=Style==1 || (Style==2?N<0:Style==3?N>1:Style==4?FMath::Abs(N)<4:false);
                    Box(Open?13:9,D+N*141,778*S,162,132,13,199);
                    Box(0,D+N*141,765*S,116,138,13,9);
                    Box(0,D+N*141+69,764*S,162,8,29,231);
                    if(!Open)
                        for(int H=55;H<272;H+=56) Box(6,D+N*141,769*S,H,134,6,1.7);
                    else if(N%2==0) Box(0,D+N*141,762*S,84,138,19,50);
                }
                if(K%2==0)
                {
                    Box(8,D,689*S,302,818,12,8);
                    Glow(At(D,642*S,234),Tint==1?FLinearColor(1,.24f,.09f):FLinearColor(.11f,.58f,1),41,785);
                    Box(0,D,763*S,425,846,39,137);
                    const TCHAR* Names[]={TEXT("Shop"),TEXT("Garage"),TEXT("Parking"),TEXT("Karaoke"),TEXT("Ramen")};
                    Tokyo::Graphic(Root,Id==40?TEXT("Port"):Id==59?TEXT("Diner"):Names[Rand.RandRange(0,4)],
                        At(D,741*S,425),F.Rotation().Yaw-S*90,791,132);
                    Box(0,D+693,674*S,540,49,143,498);
                    Box(10+((K+Id+(S>0?1:0))%3),D+693,674*S,540,52,122,486);
                }
                if(Style==0 || Style==3)
                {
                    // Illuminated drink machine beside a closed shutter.
                    const double V=D-558;
                    Box(Style==0?14:2,V,703*S,103,131,77,194);
                    Box(0,V,662*S,103,119,7,182);
                    Box(8,V,657*S,143,108,5,86);
                    for(int H=0;H<3;++H)
                        for(int N=-4;N<=4;++N)
                            Box(Rand.RandRange(0,1)?14:0,V+N*11,653*S,117+H*26,7,6,17);
                    Box(6,V,654*S,43,81,6,22);
                    Box(8,V-43,654*S,81,18,6,8);
                    Glow(At(V,612*S,117),FLinearColor(.24f,.62f,1),10,354);
                }
                if(Style==4)
                {
                    for(int N=-4;N<=4;N++)
                    {
                        Box(22,D+N*117,686*S,253,41,41,67);
                        Box(20,D+N*117,686*S,299,2,2,25);
                        for(int Z:{219,287}) Box(20,D+N*117,686*S,Z,23,23,8);
                    }
                    Glow(At(D,624*S,204),FLinearColor(1,.045f,.009f),49,645);
                }
                // Three suspended cables with unequal sag between the poles.
                for(int Wire=0;Wire<3;Wire++)
                {
                    const double Span=Width/8;
                    auto Sag=[&](double T){return 713.+Wire*32-(28.+Wire*11)*4*T*(1-T);};
                    for(int Piece=0;Piece<8;Piece++)
                    {
                        double A=Sag(Piece/8.),B=Sag((Piece+1)/8.);
                        Blocks[0].Emplace(FRotator(FMath::RadiansToDegrees(FMath::Atan2(B-A,Span)),F.Rotation().Yaw,0),
                            At(D-.54*Width+(Piece+.5)*Span,(566+Wire*17)*S,(A+B)*.5),
                            FVector((FMath::Sqrt(Span*Span+(B-A)*(B-A))+1)/100,.027,.027));
                    }
                }
                Box(20,D+Width*.46,596*S,408,15,15,816);
                for(int Band=0;Band<4;Band++)
                    Box(Band%2?20:21,D+Width*.46,596*S,59+Band*17,16,16,16);
                for(int H:{708,775}) Box(0,D+Width*.46,593*S,H,13,116,7);
                if(K%3==0)
                {
                    const double End=D-Width*.36;
                    Box(0,End,691*S,401,28,162,104);
                    for(int Direction:{-1,1})
                        Graphic(Root,Style==4?TEXT("Ramen"):Style==0?TEXT("Parking"):TEXT("Shop"),
                            At(End+Direction*15,691*S,399),F.Rotation().Yaw+(Direction<0?180:0),152,77);
                }
                Box(0,D+Width*.46,595*S,734,19,134,9);
                Box(6,D+Width*.46,564*S,607,34,36,87);
                Box(0,D-Width*.45,795*S,Height*.5,14,24,Height);
                if(K%3==1)
                {
                    Box(0,D-531,S*521,69,8,9,128);
                    Box(0,D-108,S*521,69,8,9,128);
                    for(int Z:{69,114}) Box(0,D-319,S*521,Z,434,8,6);
                }
            }
        }
    }
    // Hikari service area. Local +Y faces the avenue. Leave the entire front apron clear.
    auto FuelBox=[&](int M,double X,double Y,double Z,double L,double W,double H){
        Blocks[M].Emplace(FRotator::ZeroRotator,Pump+FVector(X,Y,Z),FVector(L,W,H)/100);
    };
    FuelBox(3,0,-630,-11,7040,2180,21);
    FuelBox(0,0,-1520,268,6850,430,540);
    for(int X=-3120;X<=3120;X+=160)
    {
        FuelBox(13,X,-1301,198,142,15,249);
        FuelBox(0,X,-1290,205,147,8,9);
        FuelBox(0,X,-1285,96,147,11,53);
        if((X+3120)%480==0) FuelBox(4,X,-1278,166,63,4,69);
    }
    FuelBox(0,0,-1220,348,6800,175,24);
    FuelBox(8,0,-1143,331,6530,12,9);
    FuelBox(14,0,-1295,412,6800,28,19);
    Sign(Pump+FVector(0,-1280,487),90,TEXT("HIKARI    /    MART     24 H"),78);
    FuelBox(0,0,-377,591,2620,1520,88);
    FuelBox(14,0,-377,610,2640,1530,30);
    FuelBox(8,0,-377,554,2630,1525,9);
    FuelBox(0,0,396,593,839,29,113);
    Tokyo::Graphic(Root,TEXT("Gas"),Pump+FVector(0,414,595),90,806,110);
    for(int S:{-1,1})
    {
        FuelBox(0,S*1327,-377,592,25,805,101);
        Sign(Pump+FVector(S*1341,-377,593),S>0?0:180,TEXT("HIKARI   24H"),66);
        FuelBox(6,S*1040,-504,275,61,61,550);
        FuelBox(14,S*1040,-504,138,65,65,35);
        FuelBox(4,0,S*198,1,1440,13,1);
        FuelBox(6,S*434,-491,14,510,183,28);
        FuelBox(14,S*434,-491,104,155,90,161);
        FuelBox(5,S*434,-491,188,161,99,118);
        FuelBox(0,S*434,-438,197,137,10,60);
        Sign(Pump+FVector(S*434,-430,198),90,TEXT("REGULAR"),21);
        FuelBox(0,S*434,-439,126,122,14,48);
        for(int N=-2;N<=2;N++) FuelBox(N==1?14:8,S*434+N*21,-429,127,13,6,9);
        FuelBox(0,S*434,-433,70,104,12,9);
        for(int H:{-1,1})
        {
            FuelBox(0,S*434+H*88,-474,137,9,10,177);
            FuelBox(0,S*434+H*115,-474,112,9,10,127);
            FuelBox(0,S*434+H*102,-474,48,36,10,9);
        }
        for(int N=-1;N<2;++N) FuelBox(8,S*655,N*464-344,543,824,28,6);
        auto* Strip=NewObject<URectLightComponent>(District);
        Strip->SetupAttachment(Root);
        Strip->SetMobility(EComponentMobility::Movable);
        Strip->SetRelativeLocationAndRotation(Pump+FVector(S*211,33,501),FRotator(-90,90,0));
        Strip->SetSourceWidth(378);
        Strip->SetSourceHeight(28);
        Strip->SetLightColor(FLinearColor(.78f,1,.94f));
        Strip->SetIntensityUnits(ELightUnits::Candelas);
        Strip->SetIntensity(117);
        Strip->SetAttenuationRadius(1060);
        Strip->SetMaxDrawDistance(4200);
        Strip->SetCastShadows(true);
        Strip->RegisterComponent();
        FuelBox(8,S*211,33,507,378,18,4);
        Glow(Pump+FVector(S*362,-317,253),FLinearColor(.6f,.79f,1),32,612);
    }
    FuelBox(0,-1840,-662,428,69,69,856);
    FuelBox(14,-1840,-662,832,69,436,255);
    Sign(Pump+FVector(-1877,-662,872),180,TEXT("HIKARI"),69);
    Sign(Pump+FVector(-1877,-662,764),180,TEXT("24 H"),55);
    Glow(Pump+FVector(-1840,-482,651),FLinearColor(1,.06f,.02f),87,930);
    for(int S:{-1,1})
    {
        for(int K=0;K<6;++K)
            FuelBox(5,S*(1460+K*250),-768,1,9,620,1);
        FuelBox(0,S*3440,-934,230,86,794,463);
        FuelBox(14,S*3440,-934,365,89,800,17);
        Sign(Pump+FVector(S*3394,-918,239),S>0?180:0,TEXT("HIKARI   /   24H"),64);
    }
    for(auto J:Junctions)
    {
        for(int I=0;I<4;++I)
        {
            FRotator Rot(0,90*I,0);
            FVector F=Rot.Vector(),R(-F.Y,F.X,0);
            if((Nearest(J+F*1100)-J-F*1100).Size()>100)
            {
                Blocks[6].Emplace(Rot,J+F*638+FVector(0,0,1),FVector(2.78,18,.22));
                Blocks[0].Emplace(Rot,J+F*750+FVector(0,0,65),FVector(.25,18,1.3));
                Blocks[4].Emplace(Rot,J+F*735+FVector(0,0,98),FVector(.06,18,.12));
                continue;
            }
            for(int N=-5;N<=5;++N)
                Blocks[5].Emplace(Rot,J+F*748+R*(81*N)+FVector(0,0,1.1),FVector(2.48,.4,.008));
            Blocks[5].Emplace(Rot,J+F*955+R*230+FVector(0,0,1),FVector(.32,4.25,.009));
            auto Pole=J+F*715+R*547;
            Blocks[0].Emplace(Rot,Pole+FVector(0,0,290),FVector(.14,.14,580/100.));
            Blocks[0].Emplace(Rot,Pole-R*197+FVector(0,0,570),FVector(.15,4,.13));
            Blocks[0].Emplace(Rot,Pole-R*324+FVector(0,0,515),FVector(.28,4.6,1.03));
            Sign(Pole-R*324+F*16+FVector(0,0,516),Rot.Yaw,I%2?TEXT("C2  /  KIBA"):TEXT("C1  /  SHOTO"),34);
            Blocks[8].Emplace(Rot,Pole-R*324+FVector(0,0,456),FVector(.3,2,.08));
            Glow(Pole-R*316+FVector(0,0,358),FLinearColor(.42f,.78f,1),83,1080);
        }
    }
    for(int I=0;I<23;++I) if(Groups[I])
    {
        Groups[I]->AddInstances(Blocks[I],false,false,false);
        Groups[I]->RegisterComponent();
    }
}
