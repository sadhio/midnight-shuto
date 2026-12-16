#include "Kitsune.h"
#include "Tokyo.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AKitsune::Populate()
{
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Cabina.M_Cabina"));
    auto Tint=[&](FLinearColor C){
        auto* M=UMaterialInstanceDynamic::Create(Cloth,this);
        M->SetVectorParameterValue(TEXT("Tono"),C);
        M->SetVectorParameterValue(TEXT("Luz"),C*.065f);
        M->SetScalarParameterValue(TEXT("Grano"),.76f);
        return M;
    };
    UMaterialInterface* Coats[]={Tint({.54f,.115f,.052f}),Tint({.048f,.143f,.22f}),Tint({.32f,.29f,.23f}),
        Tint({.08f,.10f,.156f}),Tint({.33f,.047f,.086f}),Tint({.042f,.18f,.13f})};
    auto* Black=Tint({.014f,.012f,.016f});
    auto* Pants=Tint({.039f,.043f,.058f});
    auto* White=Tint({.69f,.68f,.59f});
    auto* Skin=Tint({.57f,.31f,.19f});
    auto* BoxMat=Tint({.47f,.29f,.13f});
    auto Add=[&](FVector P,float Yaw,double Span,int Occupation)
    {
        const int I=Walkers.Num();
        FWalker W;
        W.Role=Occupation; W.Origin=P; W.Heading=Yaw;
        W.Axis=FRotator(0,Yaw,0).Vector();
        W.Span=Span; W.Offset=I*6.37;
        auto* Person=GetWorld()->SpawnActor<AActor>();
        W.Actor=Person;
        auto Pivot=[&](USceneComponent* Parent,FVector V){
            auto* C=NewObject<USceneComponent>(Person);
            if(Parent) C->SetupAttachment(Parent);
            else Person->SetRootComponent(C);
            C->SetRelativeLocation(V);
            C->RegisterComponent();
            return C;
        };
        auto* Root=Pivot(nullptr,FVector::ZeroVector);
        auto Part=[&](USceneComponent* Parent,UStaticMesh* Mesh,UMaterialInterface* Material,
                      FVector V,FVector Scale,FRotator Rot=FRotator::ZeroRotator){
            auto* C=NewObject<UStaticMeshComponent>(Person);
            C->SetupAttachment(Parent);
            C->SetStaticMesh(Mesh);
            C->SetMaterial(0,Material);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetRelativeTransform(FTransform(Rot,V,Scale/100));
            C->SetCastShadow(false);
            C->SetCullDistance(6200);
            C->RegisterComponent();
        };
        auto* Jacket=Coats[Occupation==2?0:I%6];
        const bool LongHair=I%3==1 && Occupation!=2;
        Part(Root,Sphere,Jacket,{0,0,112},{32,47,69});
        Part(Root,Tube,Jacket,{0,0,100},{33,43,32});
        Part(Root,Tube,Black,{0,0,87},{34,43,4});
        Part(Root,Sphere,Skin,{0,0,144},{14,15,24});
        Part(Root,Sphere,Skin,{2,0,158},{21,19,27});
        Part(Root,Sphere,Black,{-1,0,163},{23,22,20});
        Part(Root,Sphere,Black,{-6,0,LongHair?148.:158.},{13,23,LongHair?40.:20.});
        Part(Root,Sphere,Skin,{12,0,156},{4,4,5});
        Part(Root,Sphere,Black,{11,0,151},{2,5,.8});
        Part(Root,Tube,Occupation?White:Pants,{0,0,138},{24,26,7});
        Part(Root,Cube,White,{15,-10,125},{2,8,4});
        if(Occupation==2)
        {
            Part(Root,Tube,Jacket,{1,0,169},{24,23,10});
            Part(Root,Sphere,Jacket,{12,0,165},{22,24,2});
            Part(Root,Tube,White,{0,0,114},{33,47,6});
        }
        if(Occupation==1)
        {
            Part(Root,Cube,BoxMat,{28,0,111},{26,44,24});
            Part(Root,Cube,White,{28,0,111},{26.4,5,24.4});
        }
        for(int J=0;J<2;J++)
        {
            double S=J?1:-1;
            Part(Root,Sphere,Black,{11.5,S*4,159},{1.6,2.1,1.1});
            Part(Root,Sphere,Skin,{0,S*9.6,155},{4,3,6});
            auto* Hip=Pivot(Root,{0,S*9,86}); W.Legs[J]=Hip;
            Part(Hip,Tube,Pants,{0,0,-19},{18,17,44});
            auto* Knee=Pivot(Hip,{0,0,-39}); W.Shins[J]=Knee;
            Part(Knee,Tube,Pants,{0,0,-19},{15,15,40});
            Part(Knee,Sphere,Black,{5,0,-41},{26,14,12});
            auto* ArmJoint=Pivot(Root,{0,S*22,133}); W.Arms[J]=ArmJoint;
            Part(ArmJoint,Sphere,Jacket,{0,0,-12},{17,16,41});
            Part(ArmJoint,Tube,Jacket,{4,0,-39},{13,13,30},{18,0,0});
            Part(ArmJoint,Sphere,Skin,{9,0,-54},{10,9,15});
        }
        if(!Occupation)
        {
            auto* Cover=Pivot(Root,{21,13,0}); W.Umbrella=Cover;
            Part(Cover,Tube,Black,{0,0,151},{1.8,1.8,110});
            Part(Cover,Sphere,I%2?Pants:Coats[(I+1)%6],{-8,0,194},{111,108,25});
            Part(Cover,Sphere,Black,{-8,0,189},{109,105,17});
            Part(Cover,Tube,Black,{-8,0,206},{2,2,9});
        }
        Person->SetActorScale3D(FVector(.95f+.025f*(I%5)));
        Person->SetActorLocationAndRotation(P,FRotator(0,Yaw,0));
        Walkers.Add(W);
    };
    Add({-600,602,12},0,0,1);
    Add(Tokyo::Pump+FVector(608,-314,0),125,0,2);
    Add({25030,-17605,12},90,0,3);
    Add({36606,6930,12},180,0,3);
    Add({11470,17605,12},-90,0,3);
    for(double S:{-1.,1.})
    {
        for(double Y:{-3890.,-2340.,2190.,5020.}) Add({619*S,Y,12},90,466,0);
        for(double X:{14200.,21800.,27500.}) Add({X,S*17612,12},0,1210,0);
        for(double Y:{-10000.,-4200.,3350.,9910.}) Add({18000+S*612,Y,12},90,1340,0);
        for(double X:{21900.,26900.,32000.}) Add({S<0 && X==26900?25400.:X,S*614,12},0,X==26900?540:1450,0);
    }
    MoveWalkers(0);
    UE_LOG(LogTemp,Display,TEXT("JOBS_PEOPLE %d"),Walkers.Num());
}

void AKitsune::MoveWalkers(float Dt)
{
    WalkClock+=Dt;
    for(auto& W:Walkers)
    {
        auto* Person=W.Actor.Get();
        if(!Person || (W.Origin-GetActorLocation()).SizeSquared()>FMath::Square(W.Span+6800)) continue;
        const double Time=WalkClock+W.Offset;
        double Stride=0,Angle=W.Heading;
        FVector P=W.Origin;
        if(W.Span>0)
        {
            const double Distance=Time*104;
            const double WalkPhase=FMath::Fmod(Distance,4*W.Span);
            const double X=W.Span-FMath::Abs(WalkPhase-2*W.Span);
            P+=W.Axis*X;
            Angle+=180*FMath::SmoothStep(-30.,30.,WalkPhase-W.Span*2);
            Angle+=180*FMath::SmoothStep(4*W.Span-60,4*W.Span,WalkPhase);
            Stride=FMath::Sin(Distance*.054)*FMath::Clamp((W.Span-FMath::Abs(X))/40.,0.,1.);
            P.Z+=1.8*Stride*Stride;
            W.Umbrella->SetVisibility(bRain,true);
        }
        else if((P-GetActorLocation()).Size()<950) Angle=(GetActorLocation()-P).Rotation().Yaw;
        Person->SetActorLocationAndRotation(P,FRotator(0,Angle,0));
        for(int J=0;J<2;J++)
        {
            const double Step=J?Stride:-Stride;
            W.Legs[J]->SetRelativeRotation(FRotator(4+Step*19,0,0));
            W.Shins[J]->SetRelativeRotation(FRotator(-6-FMath::Max(0.,Step)*13,0,0));
            double Swing=-Step*17+3;
            if(W.Role==1) Swing=48;
            else if(W.Role && J && (P-GetActorLocation()).Size()<840) Swing=131+FMath::Sin(Time*5)*12;
            else if(!W.Role && J && bRain) Swing=17;
            const double WaveOut=W.Role>1 && J && Swing>90?28:0;
            W.Arms[J]->SetRelativeRotation(FRotator(Swing,WaveOut,0));
        }
    }
}

void AKitsune::TestJobs(float Dt,bool& Interact)
{
    const float Prev=TestTime;
    TestTime+=Dt;
    auto At=[&](float T){return Prev<T&&TestTime>=T;};
    Interact=At(1.5f)||At(3.8f)||At(6)||At(6.8f)||At(7)||At(11)||At(12)||At(17.33f);
    if(At(2.5f))
    {
        FShiftWork Check;
        Check.Load(true);
        UE_LOG(LogTemp,Display,TEXT("JOBS_LOAD parcel=%d"),Check.Carrying);
        SetActorLocationAndRotation(Job.Destination(),FRotator::ZeroRotator);
    }
    if(At(5)) SetActorLocationAndRotation(Tokyo::Pump,FRotator::ZeroRotator);
    if(At(6.95f)) UE_LOG(LogTemp,Display,TEXT("JOBS_MISS yen=%d served=%d"),Job.Yen,Job.Served);
    if(At(1.3f)||At(3.6f)||At(10.55f)||At(18))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
            (TestTime<2?TEXT("Encargo.png"):TestTime<4?TEXT("Entrega.png"):TestTime<11?TEXT("Turno.png"):TEXT("Cobro.png"))),true,false);
    if(At(18.2f))
    {
        FShiftWork Cancel;
        Cancel.Update(Tokyo::Pump,0,0,true,true);
        Cancel.Update(Tokyo::Pump,120,0.1f,false,true);
        UE_LOG(LogTemp,Display,TEXT("JOBS_CANCEL pumping=%d yen=%d"),Cancel.Pumping,Cancel.Yen);
    }
    if(At(18.5f))
    {
        FShiftWork Check;
        Check.Load(true);
        UE_LOG(LogTemp,Display,TEXT("JOBS_END yen=%d xp=%d level=%d served=%d deliveries=%d parcel=%d"),Check.Yen,Check.XP,Check.Level(),Check.Served,Check.Deliveries,Check.Carrying);
    }
    if(At(19)||At(22)) SetActorLocationAndRotation(Job.Destination(),FRotator(0,-90,0));
    if(At(19.25f)||At(21.5f)||At(22.25f)||At(24.5f)) Interact=true;
    if(At(20)||At(23)) SetActorLocationAndRotation(Job.Destination(),FRotator(0,TestTime<22?90:180,0));
    if(At(21)||At(24))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
            (TestTime<22?TEXT("Kiba.png"):TEXT("Sumire.png"))),true,false);
    if(At(25))
    {
        bHUD=false;
        SetActorLocationAndRotation(Tokyo::Pump,FRotator::ZeroRotator);
        SetView(3);
    }
    if(At(27)) SetView(5);
    if(At(26.8f)||At(28.8f))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
            (TestTime<27?TEXT("Indigo.png"):TEXT("Frente.png"))),true,false);
    if(At(30))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots/Apagado.png")),true,false);
    if(At(30.4f))
    {
        SetActorLocationAndRotation(Tokyo::Workshop,FRotator(0,-90,0));
        SetView(3);
    }
    if(At(33)) SetView(5);
    if(At(32.7f)||At(34.8f))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
            (TestTime<33?TEXT("Aoba.png"):TEXT("Perla.png"))),true,false);
    if(At(35.2f))
    {
        FShiftWork Saved;
        Saved.Load(true);
        UE_LOG(LogTemp,Display,TEXT("AOBA_CHECK paint=%d cash=%d xp=%d covered=%d"),Saved.FinishIndex,Saved.Yen,Saved.XP,UnderCover());
    }
    if(At(37.1f)||At(39.1f)||At(41.1f))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
            (TestTime<38?TEXT("Ciruela.png"):TestTime<40?TEXT("Jade.png"):TEXT("Titanio.png"))),true,false);
    if(At(43.2f))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots/Cristales.png")),true,false);
    // Exercise the shared rig while stationary in the isolated garage test.
    if(TestTime>=43.35f)
    {
        Manual=true;
        Clutch=1;
        Pedal=true;
        Gear=TestTime<44.45f?1:2;
    }
    if(At(44.3f) || At(44.78f))
    {
        UE_LOG(LogTemp,Display,TEXT("EXTERIOR_DRIVER gear=%d turn=%.1f reach=%.2f calipers=%d"),Gear,WheelTurn,CurrentReach,Calipers.Num());
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            (Gear==1?TEXT("Shots/GiroPiloto.png"):TEXT("Shots/CambioPiloto.png"))),true,false);
    }
    if(At(46.55f))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots/Frenos.png")),true,false);
    if(At(47.f))
    {
        UE_LOG(LogTemp,Display,TEXT("AOBA_FINAL paint=%d"),Job.FinishIndex);
        UE_LOG(LogTemp,Display,TEXT("JOBS_LOOP deliveries=%d yen=%d xp=%d"),Job.Deliveries,Job.Yen,Job.XP);
        GetWorld()->GetFirstPlayerController()->ConsoleCommand(TEXT("quit"));
    }
}
