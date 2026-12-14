#include "Kitsune.h"
#include "Tokyo.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    // Arc length along the perimeter in centimetres. Positive travel is clockwise.
    struct FRing
    {
        TArray<double> Start;
        double Length=0;
        FRing()
        {
            auto& City=Tokyo::City();
            for(int I=0;I<City.OuterCount;I++)
            {
                Start.Add(Length);
                Length+=(City.Streets[I].B-City.Streets[I].A).Size();
            }
        }
        double Wrap(double D) const {return FMath::Fmod(D+Length,Length);}
        FVector Center(double D) const
        {
            D=Wrap(D);
            int I=Start.Num()-1;
            while(I>0 && Start[I]>D) --I;
            auto& Road=Tokyo::City().Streets[I];
            return Road.A+(Road.B-Road.A).GetSafeNormal()*(D-Start[I]);
        }
        FVector Lane(double D,int Sign) const
        {
            FVector C=Center(D),F=(Center(D+180)-Center(D-180)).GetSafeNormal()*Sign;
            // In Unreal +Y is right at yaw zero. Always offset to the left of travel.
            double Offset=228;
            if(Sign<0 && C.X<500)
                Offset-=115*FMath::SmoothStep(0.,1.,(1750-FMath::Abs(C.Y+2420))/1200.);
            return C+FVector(F.Y,-F.X,0)*Offset;
        }
    };
    const FRing& Ring(){static FRing Road;return Road;}
}

void AKitsune::DressCity()
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Esmalte.M_Esmalte"));
    auto* Indigo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Indigo.M_Indigo"));
    UMaterialInterface *Red=nullptr,*White=nullptr,*Amber=nullptr;
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        auto* Mesh=It->GetStaticMeshComponent();
        if(It->ActorHasTag("RoadMat14")) Red=Mesh->GetMaterial(0);
        if(It->ActorHasTag("RoadMat08")) White=Mesh->GetMaterial(0);
        if(It->ActorHasTag("RoadMat04")) Amber=Mesh->GetMaterial(0);
        if(It->ActorHasTag("RoadMat13") && Indigo) Mesh->SetMaterial(0,Indigo);
    }
    auto Finish=[&](FLinearColor Tone){
        auto* M=UMaterialInstanceDynamic::Create(Enamel,this);
        if(M) M->SetVectorParameterValue(TEXT("Tono"),Tone);
        return M;
    };
    auto* Black=Finish({.009f,.011f,.014f});
    auto* Chrome=Finish({.39f,.43f,.46f});
    auto* Glass=Finish({.012f,.036f,.051f});
    auto Part=[&](USceneComponent* Parent,UMaterialInterface* Mat,FVector P,FVector Size,
        FRotator Rot=FRotator::ZeroRotator,bool Cylinder=false){
        auto* Piece=NewObject<UStaticMeshComponent>(Parent->GetOwner());
        Piece->SetupAttachment(Parent);
        Piece->SetStaticMesh(Cylinder?Round:Cube);
        Piece->SetRelativeTransform(FTransform(Rot,P,Size/100));
        Piece->SetMaterial(0,Mat);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCastShadow(Mat!=White && Mat!=Red);
        Piece->RegisterComponent();
    };
    // Body origin is 54 cm above the road.
    Part(Body,Black,{-186,0,-28},{17,162,9});
    for(int N=-3;N<=3;N++) Part(Body,Black,{-186,17.*N,-33},{20,2,8});
    for(int S:{-1,1})
    {
        Part(Body,Black,{0,S*96.,-36},{170,10,7});
        Part(Body,Chrome,{-191,S*63.,-25},{10,10,16},{90,0,0},true);
        Part(Body,Black,{-198,S*63.,-25},{8,8,4},{90,0,0},true);
    }
    Drops=NewObject<UInstancedStaticMeshComponent>(this);
    Drops->SetStaticMesh(Cube);
    Drops->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Llovizna.M_Llovizna")));
    Drops->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Drops->SetCastShadow(false);
    Drops->SetAbsolute(true,true,true);
    Drops->RegisterComponent();
    FRandomStream R(1996);
    for(int N=0;N<1950;N++)
    {
        Seeds.Add({R.FRand()*2600,R.FRand()*2600,R.FRand()*1240});
        Streaks.Emplace(FRotator(0,0,9),FVector::ZeroVector,FVector(.009,.009,R.FRandRange(.16f,.42f)));
    }
    Drops->AddInstances(Streaks,false,true,false);
    const FLinearColor Paint[]={{.045f,.14f,.12f},{.44f,.49f,.51f},{.56f,.32f,.04f},{.09f,.12f,.21f},{.5f,.52f,.42f}};
    // Keep the legacy deterministic handling test free of moving obstacles.
    if(!bTour) for(int I=0;I<18;I++)
    {
        FStreetCar Car;
        Car.Direction=I%2?-1:1;
        Car.Distance=Ring().Wrap((I/2)*Ring().Length/9+(I%2?18900:15300));
        Car.Velocity=985;
        auto* Model=GetWorld()->SpawnActor<AActor>();
        Car.Model=Model;
        auto* Root=NewObject<USceneComponent>(Model);
        Model->SetRootComponent(Root);
        Root->RegisterComponent();
        bool Van=I%3==1,Taxi=I%3==0;
        auto* Color=Finish(Paint[I%5]);
        const double L=Van?166:205,Roof=Van?169:137;
        Part(Root,Color,{0,0,61},{2*L,164,60});
        Part(Root,Glass,{-15,0,(90+Roof)/2},{Van?275.:218.,149,Roof-90});
        Part(Root,Color,{-18,0,Roof},{Van?281.:208.,154,8});
        if(!Van)
        {
            Part(Root,Glass,{110,0,114},{70,147,6},{-43,0,0});
            Part(Root,Glass,{-145,0,114},{63,146,6},{49,0,0});
        }
        Part(Root,Black,{L,0,76},{5,61,21});
        for(int N=0;N<3;++N) Part(Root,Chrome,{L+3,0,70.+N*6},{2,58,1});
        for(int S:{-1,1})
        {
            Part(Root,Black,{S*L,0,41},{12,170,16});
            Part(Root,Taxi?Amber:Chrome,{S*(L+2),0,55},{6,38,15});
            Part(Root,White,{L,S*54.,76},{7,39,14});
            Part(Root,Red,{-L,S*54.,74},{7,46,15});
            Part(Root,Black,{51,S*85.,96},{17,18,9});
            Part(Root,Taxi?Amber:Black,{0,S*82.,76},{2*L,3,5});
            for(int J:{-1,1})
            {
                const double Axle=J*(L-64);
                Part(Root,Black,{Axle,S*77.,31},{62,62,18},{0,0,90},true);
                Part(Root,Chrome,{Axle,S*87.,31},{34,34,3},{0,0,90},true);
                Part(Root,Color,{-15+J*(Van?135.:104.),S*73.,(90+Roof)/2},{9,7,Roof-87});
            }
            Part(Root,Black,{-15,S*74.,(90+Roof)/2},{8,6,Roof-90});
        }
        if(Taxi)
        {
            Part(Root,Black,{-12,0,143},{27,61,5});
            Part(Root,White,{-12,0,154},{22,54,17});
        }
        for(int S:{-1,1})
        {
            auto* Lamp=NewObject<UPointLightComponent>(Model);
            Lamp->SetupAttachment(Root);
            Lamp->SetRelativeLocation({S*(L+42),0,62});
            Lamp->SetCastShadows(false);
            Lamp->SetLightColor(S>0?FLinearColor(1,.84f,.58f):FLinearColor(1,.012f,.002f));
            Lamp->SetIntensity(S>0?6.f:1.1f);
            Lamp->SetAttenuationRadius(S>0?510:289);
            Lamp->SetMaxDrawDistance(4400);
            Lamp->RegisterComponent();
        }
        Traffic.Add(Car);
    }
    UpdateStreet(0);
    UE_LOG(LogTemp,Display,TEXT("NIGHT_READY cars=%d rain=%d paint=%s"),Traffic.Num(),Seeds.Num(),*GetNameSafe(Indigo));
}

void AKitsune::UpdateStreet(float Dt)
{
    const FVector Player=GetActorLocation();
    for(auto& Car:Traffic)
    {
        const int S=Car.Direction;
        const FVector P=Ring().Lane(Car.Distance,S);
        const FVector F=(Ring().Lane(Car.Distance+S*105,S)-Ring().Lane(Car.Distance-S*105,S)).GetSafeNormal();
        double Goal=985;
        auto YieldTo=[&](FVector Other){
            const FVector D=Other-P;
            const double Ahead=D.Dot(F);
            if(Ahead>0 && Ahead<1300 && FMath::Abs(D.X*F.Y-D.Y*F.X)<209)
                Goal=FMath::Min(Goal,FMath::Max(0.,(Ahead-530)*2.1));
        };
        YieldTo(Player);
        for(auto& Other:Traffic) if(&Car!=&Other && S==Other.Direction) YieldTo(Ring().Lane(Other.Distance,S));
        Car.Velocity=FMath::Min(Goal,Car.Velocity+Dt*425);
        Car.Distance=Ring().Wrap(Car.Distance+S*Car.Velocity*Dt);
        Car.Model->SetActorLocationAndRotation(Ring().Lane(Car.Distance,S),F.Rotation());
    }
    Drops->SetVisibility(bRain);
    if(!bRain) return;
    WeatherTime=FMath::Fmod(WeatherTime+Dt,260.f);
    for(int I=0;I<Seeds.Num();I++)
    {
        const auto& Seed=Seeds[I];
        auto Wrap=[](double X){return X-2600*FMath::FloorToDouble(X/2600)-1300;};
        double X=Player.X+Wrap(Seed.X-Player.X);
        double Y=Player.Y+Wrap(Seed.Y+WeatherTime*198-Player.Y);
        double Z=FMath::Fmod(Seed.Z+WeatherTime*1240,1240.);
        Z=1240-Z;
        if((FMath::Abs(X)<1500 && ((Y<-6070 && Y>-8810)||FMath::Abs(Y+1200)<550||FMath::Abs(Y-8850)<500))
            ||(FMath::Abs(X-9500)<1310 && FMath::Abs(Y+18317)<760)) Z+=705;
        Streaks[I].SetLocation({X,Y,Z});
    }
    Drops->BatchUpdateInstancesTransforms(0,Streaks,true,true,true);
}
