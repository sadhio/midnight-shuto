#include "Kitsune.h"
#include "Tokyo.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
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
        if(It->ActorHasTag("RoadMat05"))
        {
            // The source street mesh also contained the parked car's plate.
            if(auto* Lines=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shoto/Paint/WhiteLines/StaticMeshes/WhiteLines.WhiteLines")))
            {
                auto* PaintMaterial=Mesh->GetMaterial(0);
                Mesh->SetMobility(EComponentMobility::Movable);
                Mesh->SetStaticMesh(Lines);
                Mesh->SetMaterial(0,PaintMaterial);
            }
        }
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
        return Piece;
    };
    // Body origin is 54 cm above the road.
    for(TActorIterator<AActor> It(GetWorld());It;++It)
        if(It->ActorHasTag("KitsunePart") && It->FindComponentByClass<UTextRenderComponent>()) It->SetActorHiddenInGame(true);
    Tokyo::Graphic(Body,TEXT("Kitsune"),{-200,0,11},180,35,17);
    Part(Body,Black,{-195,0,21},{11,37,2});
    Part(Body,Chrome,{-193,0,29},{4,14,2});
    Part(Body,Red,{-151,0,41},{3,34,2.3});
    Part(Body,Black,{-186,0,-28},{17,162,9});
    for(int N=-3;N<=3;N++) Part(Body,Black,{-186,17.*N,-33},{20,2,8});
    for(int S:{-1,1})
    {
        Part(Body,Black,{0,S*96.,-36},{170,10,7});
        Part(Body,Chrome,{-191,S*63.,-25},{10,10,16},{90,0,0},true);
        Part(Body,Black,{-198,S*63.,-25},{8,8,4},{90,0,0},true);
        Part(Body,Black,{-29,S*86.,23},{16,2,3});
        Part(Body,Chrome,{-29,S*87.2,23.7},{12,1,1});
        Part(Body,Black,{-14,S*71.,50},{4,3,42},{0,0,-S*29.});
        Part(Body,Chrome,{-13,S*82.,32},{125,1.2,1.1});
        Part(Body,Black,{-50,S*86.,-2},{1,2,45},{-9,0,0});
        Part(Body,Black,{45,S*86.,-2},{.9,2,45},{6,0,0});
        Part(Body,Glass,{32,S*97.,42},{14,10,9},{0,-S*12.,0});
        Part(Body,Chrome,{25,S*97.,42},{1,9,6},{0,-S*12.,0});
        Part(Body,Amber,{75,S*97.,5},{8,2,3});
        Part(Body,Black,{0,S*91.,-25},{166,5,3});
        for(int N=0;N<3;N++) Part(Body,Black,{56.+N*4,S*89.,-6},{1.7,2,17},{-15,0,0});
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
        auto* Color=Finish(Taxi?(I%2?FLinearColor(.5f,.27f,.018f):FLinearColor(.012f,.088f,.063f)):Paint[I%5]);
        const double L=Van?166:205,Roof=Van?178:Taxi?141:130;
        const TCHAR* Type=Van?TEXT("Kei"):Taxi?TEXT("Taxi"):TEXT("Saloon");
        auto Shell=[&](const TCHAR* Section,UMaterialInterface* FinishMat)
        {
            const FString Name=FString(Type)+Section;
            auto* ModelMesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Shoto/Traffic/Fleet/StaticMeshes/%s.%s"),*Name,*Name));
            auto* Surface=Part(Root,FinishMat,{0,0,0},{100,100,100});
            Surface->SetStaticMesh(ModelMesh);
        };
        Shell(TEXT("Body"),Color);
        Shell(TEXT("Glass"),Glass);
        Shell(TEXT("Trim"),Black);
        Part(Root,Black,{L,0,76},{5,61,21});
        for(int N=0;N<3;++N) Part(Root,Chrome,{L+3,0,70.+N*6},{2,58,1});
        for(int S:{-1,1})
        {
            Part(Root,Black,{S*L,0,41},{12,170,16});
            Part(Root,Black,{S*(L+3),0,54},{7,36,19});
            Tokyo::Graphic(Root,Type,{S*(L+7),0,54},S>0?0:180,33,16);
            Part(Root,Black,{L-2,S*53.,72},{9,45,17});
            Part(Root,White,{L+2,S*51.,72},{4,34,11});
            Part(Root,Amber,{L,S*72.,72},{6,7,11});
            Part(Root,Black,{-L+1,S*52.,72},{9,49,19});
            Part(Root,Red,{-L-4,S*51.,72},{3,39,12});
            Part(Root,Amber,{-L-4,S*72.,72},{3,6,12});
            Part(Root,Chrome,{-L-4,S*51.,72},{4,39,1.6});
            Part(Root,Black,{Taxi?144.:68.,S*82.,Taxi?96.:103.},{5,11,17});
            Part(Root,Color,{Taxi?144.:68.,S*88.,Taxi?102.:109.},{12,17,10});
            Part(Root,Taxi?Amber:Black,{0,S*83.,67},{2*L-26,2,Taxi?6.:2.});
            for(double X:{-104.,-19.,81.})
                Part(Root,Black,{X,S*83.,60},{1,1.4,41});
            for(double X:{-84.,3.}) Part(Root,Chrome,{X,S*83.,74},{13,1.8,2.8});
            if(Van) Part(Root,Black,{-67,S*80.,132},{5,5,73});
            for(int J:{-1,1})
            {
                const double Axle=J*(L-64);
                Part(Root,Black,{Axle,S*77.,31},{63,63,21},{0,0,90},true);
                Part(Root,Chrome,{Axle,S*88.,31},{38,38,2},{0,0,90},true);
                Part(Root,Black,{Axle,S*89.,31},{32,32,1},{0,0,90},true);
                auto* Hub=NewObject<USceneComponent>(Model);
                Hub->SetupAttachment(Root);
                Hub->SetRelativeLocation({Axle,S*90.,31});
                Hub->RegisterComponent();
                Car.Rims[(S>0?2:0)+(J>0?1:0)]=Hub;
                for(int K=0;K<4;K++) Part(Hub,Chrome,{0,0,0},{33,1.5,4},{K*45.,0,0});
                Part(Root,Chrome,{Axle,S*91.,31},{13,13,2},{0,0,90},true);
            }
        }
        if(Taxi)
        {
            Part(Root,Black,{-12,0,143},{27,61,5});
            Part(Root,White,{-17,0,157},{25,48,14});
            Part(Root,Red,{0,0,154},{5,20,6});
        }
        for(int S:{-1,1})
        {
            auto* Lamp=NewObject<UPointLightComponent>(Model);
            Lamp->SetupAttachment(Root);
            Lamp->SetRelativeLocation({S*(L+42),0,62});
            Lamp->SetCastShadows(false);
            Lamp->SetLightColor(S>0?FLinearColor(1,.84f,.58f):FLinearColor(1,.012f,.002f));
            Lamp->SetIntensity(S>0?6.f:1.1f);
            if(S<0) Car.RearGlow=Lamp;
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
        const bool Slowing=Goal<Car.Velocity-1 || Goal<15;
        if(Slowing!=Car.Braking)
        {
            Car.Braking=Slowing;
            Car.RearGlow->SetIntensity(Slowing?9.f:1.1f);
        }
        Car.Velocity=FMath::Min(Goal,Car.Velocity+Dt*425);
        Car.Spin=FMath::Fmod(Car.Spin-FMath::RadiansToDegrees(Car.Velocity*Dt/31.5),360.);
        if((Player-P).SizeSquared()<FMath::Square(3600.))
            for(auto& Hub:Car.Rims) Hub->SetRelativeRotation(FRotator(Car.Spin,0,0));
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
