#include "Kitsune.h"
#include "Tokyo.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"

AShotoGameMode::AShotoGameMode()
{
    DefaultPawnClass = AKitsune::StaticClass();
    HUDClass = AShotoHUD::StaticClass();
}

AKitsune::AKitsune()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>("DriveRoot"));
    Body = CreateDefaultSubobject<USceneComponent>("Suspension");
    Body->SetupAttachment(RootComponent);
    Body->SetRelativeLocation(FVector(0,0,54));
    Motor=CreateDefaultSubobject<UAudioComponent>("EngineSound");
    Motor->SetupAttachment(Body);
    Motor->bAutoActivate=false;
    for(int i=0;i<4;++i)
    {
        auto* Pivot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Wheel%d"),i));
        Pivot->SetupAttachment(RootComponent);
        Pivot->SetRelativeLocation(FVector(i<2?113:-111,i%2?104:-104,32));
        Wheels.Add(Pivot);
    }
    Arm = CreateDefaultSubobject<USpringArmComponent>("Boom");
    Arm->SetupAttachment(RootComponent);
    Arm->TargetArmLength = 548;
    Arm->SetRelativeLocation(FVector(0,0,139));
    Arm->SetRelativeRotation(FRotator(-8,0,0));
    Arm->bDoCollisionTest = false;
    Arm->bEnableCameraRotationLag = true;
    Arm->CameraRotationLagSpeed = 10;
    Camera = CreateDefaultSubobject<UCameraComponent>("Chase");
    Camera->SetupAttachment(Arm,USpringArmComponent::SocketName);
    Camera->SetFieldOfView(81);
    Camera->PostProcessSettings.bOverride_MotionBlurAmount=true;
    Camera->PostProcessSettings.MotionBlurAmount=.23f;
    for(int i=0;i<2;++i)
    {
        auto* Beam = CreateDefaultSubobject<USpotLightComponent>(i?"RightBeam":"LeftBeam");
        Beam->SetupAttachment(Body);
        Beam->SetRelativeLocation(FVector(195,i?61:-61,9));
        Beam->SetRelativeRotation(FRotator(-5,i?4:-4,0));
        Beam->SetIntensity(130);
        Beam->SetLightColor(FLinearColor(1,.87f,.62f));
        Beam->SetAttenuationRadius(3100);
        Beam->SetOuterConeAngle(27);
        Beam->SetInnerConeAngle(12);
        Beam->SetCastShadows(false);
        Head.Add(Beam);
    }
}

void AKitsune::Park()
{
    SetActorLocationAndRotation(FVector(-231,1300,0),FRotator(0,-90,0));
    Speed=Steering=WheelAngle=0;
    Gear=0;
    Clutch=StallTime=0;
    Stalled=false;
}

void AKitsune::BeginPlay()
{
    Super::BeginPlay();
    bTokyo=GetWorld()->GetMapName().EndsWith(TEXT("Matsukage_Tokyo"));
    if(bTokyo) Tokyo::City().Build(GetWorld());
    bTour=bTokyo && FParse::Param(FCommandLine::Get(),TEXT("ShotoTour"));
    // The imported meshes have world-space pivots. Attach at the authored
    // position first, then move the complete assembly into the left lane.
    SetActorLocationAndRotation(FVector(-350,1300,0),FRotator(0,-90,0));
    bTest = FParse::Param(FCommandLine::Get(),TEXT("ShotoTest"));
    int Attached=0;
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        AActor* Part=*It;
        if(!Part->ActorHasTag(TEXT("KitsunePart"))) continue;
        if(bTokyo)
        {
            if(auto* OldLight=Part->FindComponentByClass<UPointLightComponent>())
            {
                // Keep the original brake spill on the road, not its disc on the trunk.
                OldLight->SetSpecularScale(0);
            }
            else
            {
                Part->Tags.Remove(TEXT("KitsunePart"));
                Part->SetActorHiddenInGame(true);
                Part->SetActorEnableCollision(false);
                continue;
            }
        }
        USceneComponent* Parent=Body;
        for(int i=0;i<4;++i)
            if(Part->ActorHasTag(*FString::Printf(TEXT("Rim%d"),i))) Parent=Wheels[i];
        Part->GetRootComponent()->SetMobility(EComponentMobility::Movable);
        Part->SetActorEnableCollision(false);
        if(Part->AttachToComponent(Parent,FAttachmentTransformRules::KeepWorldTransform)) ++Attached;
        if(auto* Lamp=Part->FindComponentByClass<UPointLightComponent>()) Tail.Add(Lamp);
    }
    UE_LOG(LogTemp,Display,TEXT("KITSUNE_ATTACHED %d LIGHTS %d"),Attached,Tail.Num());
    Park();
    bServiceTest=bTokyo && FParse::Param(FCommandLine::Get(),TEXT("ShotoService"));
    if(bTokyo)
    {
        DressCity();
        MakeCabin();
        SetView(View);
    }
    bCabinTest=bTokyo && FParse::Param(FCommandLine::Get(),TEXT("ShotoCabin"));
    if(bCabinTest) SetView(4);
    ManualTest=bTokyo && FParse::Param(FCommandLine::Get(),TEXT("ShotoManual"));
    if(ManualTest)
    {
        SetActorLocationAndRotation({18228,-15200,0},FRotator(0,90,0));
        ToggleBox();
        SetView(4);
    }
    JobsTest=bTokyo && FParse::Param(FCommandLine::Get(),TEXT("ShotoJobs"));
    if(bTokyo)
    {
        Populate();
        if(!JobsTest && !bServiceTest && !bCabinTest && !ManualTest && !bTour && !bTest) Job.Load(false);
        ApplyPaint();
    }
    Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(24000);
    Wave->NumChannels=2;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Motor->SetSound(Wave);
    MixEngine(0);
    Motor->Play();
    if(bCabinTest) CheckRainSound();
}

void AKitsune::ApplyPaint()
{
    const FLinearColor Colors[]={{.021f,.103f,.372f},{.94f,.87f,.72f},{.35f,.039f,.078f},{.038f,.23f,.16f},{.32f,.35f,.41f}};
    if(Lacquer) Lacquer->SetVectorParameterValue(TEXT("Tono"),Colors[Job.FinishIndex]*.53f);
}

bool AKitsune::UnderCover() const
{
    const FVector P=GetActorLocation();
    return (FMath::Abs(P.X)<1400 && ((P.Y<-6070 && P.Y>-8810)||FMath::Abs(P.Y+1200)<550||FMath::Abs(P.Y-8850)<500))
        || Tokyo::InWorkshop(P) || (FMath::Abs(P.X-9500)<1310 && FMath::Abs(P.Y+18317)<760);
}

void AKitsune::CheckRainSound()
{
    // Exercise the same generator on headless runs, which have no audio device.
    FRainSynth Preview;
    TArray<int16> PCM;
    constexpr int N=24000;
    PCM.SetNumUninitialized(6*N*2);
    for(int Sec=0;Sec<6;++Sec)
    {
        int16* Data=PCM.GetData()+Sec*N*2;
        Preview.Render(Data,N,Sec<3?1.f:Sec<5?.13f:0.f,Sec>0,.48f);
        double Power=0;
        for(int J=N;J<2*N;J++) Power+=double(Data[J])*Data[J];
        UE_LOG(LogTemp,Display,TEXT("RAIN_AUDIO sec=%d rms=%.2f"),Sec,FMath::Sqrt(Power/N));
    }
    FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*2),
        *(FPaths::ProjectSavedDir()/TEXT("Lluvia.pcm")));
}

void AKitsune::MixEngine(float Load)
{
    // Continuous crank phase prevents clicks through gear changes.
    const int32 Count=2400-Wave->GetAvailableAudioByteCount()/4;
    if(Count<=0) return;
    int16 Buffer[4800];
    const float Rain=bRain && bTokyo && !bMuted?(UnderCover()?.13f:1.f):0.f;
    WeatherAudio.Render(Buffer,Count,Rain,InCabin(),FMath::Abs(Speed)/2450.f);
    for(int i=0;i<Count;++i)
    {
        AudioRPM+=(RPM-AudioRPM)*.0011f;
        Volume+=((bMuted||Stalled?0.f:.045f+.092f*Load)-Volume)*.002f;
        Phase+=AudioRPM*(2.f*PI/(60.f*24000.f));
        if(Phase>=2*PI) Phase-=2*PI;
        float Cycle=Phase*2.f+.045f*FMath::Sin(Phase);
        float Sample=FMath::Sin(Cycle)+.45f*FMath::Sin(Cycle*2.f)+.24f*FMath::Sin(Cycle*3.f)
            +(.06f+.11f*Load)*FMath::Sin(Cycle*5.f)+.15f*FMath::Sin(Phase);
        for(int J=2*i;J<2*i+2;++J)
            Buffer[J]=int16(FMath::Clamp(Buffer[J]+Volume*Sample*32767,-32767.f,32767.f));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer),Count*4);
}

void AKitsune::Drive(float Dt,float Throttle,float Turn,bool Handbrake)
{
    if(bTokyo && Fuel<=0 && (!Manual || Throttle>0)) Throttle=0;
    Steering=FMath::FInterpTo(Steering,Turn,Dt,9.f);
    const bool WasBraking=bBraking;
    bBraking=Handbrake || Throttle*Speed<0;
    if(StopRings && WasBraking!=bBraking)
        StopRings->SetVectorParameterValue(TEXT("Luz"),bBraking?FLinearColor(11,.12f,.018f):FLinearColor(3.2f,.025f,.005f));
    float Target=Throttle>0? 2450*Throttle : 680*Throttle;
    float Rate=bBraking?1340.f:(Throttle==0?198.f:(Throttle>0?685.f:410.f));
    if(Manual) ManualDrive(Dt,Throttle,Handbrake);
    else Speed=FMath::FInterpConstantTo(Speed,Handbrake?0.f:Target,Dt,Rate);
    float Limit=FMath::Lerp(34.f,11.f,FMath::Abs(Speed)/2450.f);
    float YawRate=Speed/224.f*FMath::Tan(FMath::DegreesToRadians(Steering*Limit));
    FRotator Heading=GetActorRotation();
    Heading.Yaw+=FMath::RadiansToDegrees(YawRate)*Dt*(Handbrake?1.4f:1.f);
    FVector Next=GetActorLocation()+Heading.Vector()*Speed*Dt;
    // Project the car footprint onto the two axes of the straight avenue.
    const float Fx=FMath::Abs(Heading.Vector().X), Fy=FMath::Abs(Heading.Vector().Y);
    const float HalfX=Fx*197+Fy*107, HalfY=Fy*197+Fx*107;
    float Bound=475-HalfX;
    if(FMath::Abs(Next.Y+2420)<HalfY+198 && Next.X+HalfX>267 && Next.X<700)
    {
        const FVector Old=GetActorLocation();
        if(Old.X+HalfX<=267) Next.X=266-HalfX;
        else Next.Y=-2420+FMath::Sign(Old.Y+2420)*(HalfY+200);
        Speed=FMath::Clamp(Speed,-130.f,130.f);
    }
    if(bTokyo)
    {
        const FVector Center=Tokyo::City().Nearest(Next);
        const FVector Delta=Next-Center;
        if(Delta.Size()>264)
        {
            const double Cross=FMath::Abs(Delta.GetSafeNormal().Dot(Heading.Vector()));
            const double Width=107*FMath::Sqrt(FMath::Max(0.,1-Cross*Cross))+197*Cross;
            if(Delta.Size()>475-Width)
            {
                Next=Center+Delta.GetSafeNormal()*(475-Width);
                Speed=FMath::Clamp(Speed,-390.f,490.f);
            }
        }
    }
    else if(FMath::Abs(Next.X)>Bound)
    {
        Next.X=FMath::Clamp(Next.X,-Bound,Bound);
        Speed=FMath::Clamp(Speed,-260.f,260.f);
    }
    if(!bTokyo && (Next.Y<-7800+HalfY || Next.Y>7840-HalfY))
    {
        Speed=0;
        Next.Y=FMath::Clamp(Next.Y,double(-7800+HalfY),double(7840-HalfY));
    }
    for(const auto& Other:Traffic)
    {
        auto* Auto=Other.Model.Get();
        const FVector Local=Auto->GetActorTransform().InverseTransformPosition(Next);
        const double Alignment=FMath::Abs(Heading.Vector().Dot(Auto->GetActorForwardVector()));
        if(FMath::Abs(Local.Y)<190+94*(1-Alignment) && FMath::Abs(Local.X)<405-80*(1-Alignment)
            && (Next-Auto->GetActorLocation()).SizeSquared()<(GetActorLocation()-Auto->GetActorLocation()).SizeSquared())
        {
            Next=GetActorLocation();
            Speed=0;
            break;
        }
    }
    if(bTokyo) Fuel=FMath::Max(0.f,Fuel-float((Next-GetActorLocation()).Size())*.000024f);
    SetActorLocationAndRotation(Next,Heading);
    WheelAngle=FMath::Fmod(WheelAngle-FMath::RadiansToDegrees(Speed*Dt/32.f),360.f);
    for(int i=0;i<4;++i)
        Wheels[i]->SetRelativeRotation(FRotator(WheelAngle,i<2?Steering*Limit:0,0));
    for(int i=0;i<Calipers.Num();++i)
        Calipers[i]->SetRelativeRotation(FRotator(0,i<2?Steering*Limit:0,0));
    Body->SetRelativeRotation(FMath::RInterpTo(Body->GetRelativeRotation(),
        FRotator(bBraking?-1.3:Throttle*.55,0,Steering*FMath::Abs(Speed)*.0012),Dt,6.f));
    for(auto& Light:Tail) Light->SetIntensity(bBraking?2.2f:.27f);
    const float Kmh=FMath::Abs(Speed)*.036f;
    if(!Manual)
    {
        Gear=Speed< -2?-1:Speed<2?0:1+int(Kmh/31);
        RPM=FMath::FInterpTo(RPM,Gear==0?900.f:1350.f+FMath::Fmod(Kmh,31.f)*181,Dt,7.f);
    }
    if(!InCabin() && View!=3 && View!=5) Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView,81+Kmh*.085f,Dt,3.f));
    Prompt=FMath::Abs(Next.Y)>5000?TEXT("Fin del tramo   |   T  dar vuelta"):TEXT("");
    if(bTokyo)
    {
        Prompt.Reset();
        for(auto J:Tokyo::City().Junctions)
            if((J-Next).Size()<3250) Prompt=TEXT("Cruce   /   Reduce la velocidad para girar");
        if(FMath::Abs(Next.Y)>11600 && (Next.X<5200 || Next.X>30800))
            Prompt=TEXT("Curva   /   40 km/h");
    }
}

void AKitsune::Service(float Dt,bool Request)
{
    const FVector P=GetActorLocation();
    if(!Tokyo::InBay(P))
    {
        Added=0;
        if((P-Tokyo::Pump).Size()<4200) Prompt=TEXT("HIKARI   /   Estaciona dentro de las lineas amarillas");
        if(Fuel<=0) Prompt=TEXT("Sin combustible   /   R  Asistencia en Hikari");
        return;
    }
    if(FMath::Abs(Speed)>1){Prompt=TEXT("HIKARI    /    Frena para repostar");return;}
    if(Request)
    {
        const float Amount=FMath::Min(50.f-Fuel,4.f*Dt);
        Added+=Amount;
        Fuel+=Amount;
    }
    Prompt=Fuel>=50?TEXT("HIKARI   /   Deposito lleno"):Request?
        FString::Printf(TEXT("HIKARI   /   Repostando   + %.1f L"),Added):TEXT("HIKARI   /   Manten F o X para repostar gratis");
}

void AKitsune::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return;
    auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
    float Gas=float(Down(EKeys::W)||Down(EKeys::Up))-float(Down(EKeys::S)||Down(EKeys::Down));
    float Turn=float(Down(EKeys::D)||Down(EKeys::Right))-float(Down(EKeys::A)||Down(EKeys::Left));
    if(!Gas) Gas=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)-PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
    if(!Turn) Turn=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    if(FMath::Abs(Turn)<.14f) Turn=0;
    if(FMath::Abs(Gas)<.05f) Gas=0;
    bool Brake=Down(EKeys::SpaceBar)||Down(EKeys::Gamepad_FaceButton_Bottom);
    HintTime-=Dt;
    if(HintTime<=0) ShiftHint.Reset();
    if(Press(EKeys::G)||Press(EKeys::Gamepad_DPad_Down)) ToggleBox();
    if(Manual)
    {
        Pedal=Down(EKeys::LeftShift)||Down(EKeys::RightShift)||Down(EKeys::Gamepad_LeftShoulder);
        const FKey Slots[]={EKeys::N,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        for(int I=0;I<7;I++) if(Press(Slots[I])) SelectGear(I==6?-1:I);
        if(Press(EKeys::E)||Press(EKeys::Gamepad_DPad_Right)) SelectGear(Gear+1);
        if(Press(EKeys::Q)||Press(EKeys::Gamepad_DPad_Left)) SelectGear(Gear-1);
    }
    if(Press(EKeys::R))
    {
        Park();
        if(bTokyo && Fuel<=0) SetActorLocationAndRotation(Tokyo::Pump,FRotator::ZeroRotator);
    }
    if(bTokyo && Press(EKeys::K) && FMath::Abs(Speed)<1)
    {
        Park();
        SetActorLocationAndRotation(Tokyo::Workshop,FRotator(0,-90,0));
        SetView(3);
    }
    if(Press(EKeys::P)) bRain=!bRain;
    if(Press(EKeys::V)||Press(EKeys::Gamepad_FaceButton_Right)) SetView(InCabin()?SavedView:4);
    if(Press(EKeys::B)||Press(EKeys::Gamepad_DPad_Up)) WiperMode=(WiperMode+1)%3;
    if(Press(EKeys::T)||(bTest && TestTime>=11.1f && TestTime<11.2f && GetActorForwardVector().Y<0))
    {
        const bool North=GetActorForwardVector().Y>0;
        const float Lane=North?-228.f:(GetActorLocation().Y<-1940?100.f:228.f);
        FVector Dest(Lane,GetActorLocation().Y,0);
        FRotator Facing(0,North?-90:90,0);
        if(bTokyo && (GetActorLocation().X>500 || FMath::Abs(GetActorLocation().Y)>13000))
        {
            double Best=DBL_MAX;
            for(auto& Road:Tokyo::City().Streets)
            {
                const FVector Q=Road.Closest(GetActorLocation());
                const double D=(Q-GetActorLocation()).SizeSquared();
                if(D>=Best) continue;
                Best=D;
                FVector F=(Road.B-Road.A).GetSafeNormal();
                if(F.Dot(GetActorForwardVector())>0) F=-F;
                Facing=F.Rotation();
                Dest=Q+FVector(F.Y,-F.X,0)*228;
            }
        }
        if(!Traffic.ContainsByPredicate([&](const FStreetCar& C){return (C.Model->GetActorLocation()-Dest).Size()<510;}))
            SetActorLocationAndRotation(Dest,Facing);
        Speed=Steering=0;
        if(Manual) Gear=0;
    }
    if(Press(EKeys::H)) bHUD=!bHUD;
    if(Press(EKeys::O)) SetView(View==3?5:View==5?0:3);
    if(Press(EKeys::M)) bMuted=!bMuted;
    if(Press(EKeys::Escape) && GetWorld()->WorldType==EWorldType::Game) PC->ConsoleCommand(TEXT("quit"));
    if(Press(EKeys::L) || (JobsTest && TestTime>=29 && bLights))
    {
        bLights=!bLights;
        for(auto& Beam:Head) Beam->SetVisibility(bLights);
        if(Projectors) Projectors->SetVectorParameterValue(TEXT("Luz"),bLights?FLinearColor(9,7.9f,5.8f):FLinearColor::Black);
    }
    if(Press(EKeys::C)||Press(EKeys::Gamepad_FaceButton_Top)||
       (bTest && ((View==0 && TestTime>=11.1f)||(View==1 && TestTime>=14.8f))) ||
       (bServiceTest && TestTime>=12 && View!=3))
    {
        SetView(bServiceTest?3:(View+1)%5);
    }
    if(bTest)
    {
        const float Previous=TestTime;
        TestTime+=FMath::Min(Dt,.1f);
        for(float Mark : {1.2f,2.8f,4.55f,5.95f,11.1f,14.4f,16.1f})
        {
            if(Previous<Mark && TestTime>=Mark)
            {
                UE_LOG(LogTemp,Display,TEXT("KITSUNE_SAMPLE %.2f speed=%.1f loc=%s"),Mark,Speed,*GetActorLocation().ToString());
                const TCHAR* Shot=Mark==1.2f?TEXT("Conduccion.png"):Mark==2.8f?TEXT("Marcha.png"):
                    Mark==14.4f?TEXT("Regreso.png"):Mark==16.1f?TEXT("Capo.png"):nullptr;
                if(Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/Shot),true,false);
            }
        }
        Gas=TestTime<2.8f?1:TestTime>4.6f?-1:0;
        Turn=TestTime>.35f&&TestTime<.7f?.34f:TestTime>=.7f&&TestTime<.98f?-.27f:0.f;
        Brake=TestTime>=2.8f&&TestTime<4.6f;
        if(Previous<6 && TestTime>=6) Park();
        if(TestTime>=6) Gas=1;
        if(TestTime>=17)
        {
            UE_LOG(LogTemp,Display,TEXT("SHOTO_DRIVE_DONE Pos=%s Speed=%.1f"),*GetActorLocation().ToString(),Speed);
            PC->ConsoleCommand(TEXT("quit"));
            bTest=false;
        }
    }
    if(bTour)
    {
        const auto& City=Tokyo::City();
        const FVector P=GetActorLocation();
        TourTime+=Dt;
        if(Crossing==INDEX_NONE && (P-City.Streets[Section].B).Size()<235)
        {
            ++Section;
            if(Section==City.OuterCount) Section=0;
            if(Section==1)
            {
                UE_LOG(LogTemp,Display,TEXT("TOKYO_RING %.2f"),TourTime);
                bRingDone=true;
            }
        }
        FVector Aim=City.Streets[Section].B;
        int Id=Section;
        while((Aim-P).Size()<780) {Id=(Id+1)%City.OuterCount; Aim=City.Streets[Id].B;}
        const FVector Local=GetActorTransform().InverseTransformPosition(Aim);
        Turn=FMath::Clamp(float(FMath::Atan2(Local.Y,Local.X)*2.1),-1.f,1.f);
        Gas=.89f;
        Brake=false;
        if(Section==21 && bRingDone && Crossing==INDEX_NONE) Crossing=0;
        if(Crossing!=INDEX_NONE)
        {
            static const FVector Route[]={{17100,-17000,0},{17736,-16736,0},{18000,-16100,0},
                {18000,-900,0},{18264,-264,0},{18900,0,0},{35100,0,0},{35736,264,0},
                {36000,900,0},{36000,9000,0}};
            if((P-Route[Crossing]).Size()<285)
            {
                UE_LOG(LogTemp,Display,TEXT("TOKYO_TURN %d %s"),Crossing,*P.ToString());
                if(Crossing==2 || Crossing==5)
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/FString::Printf(TEXT("Interior%d.png"),Crossing)),true,false);
                if(++Crossing==UE_ARRAY_COUNT(Route))
                {
                    UE_LOG(LogTemp,Display,TEXT("TOKYO_FINISH %.2f"),TourTime);
                    PC->ConsoleCommand(TEXT("quit"));
                    bTour=false;
                    return;
                }
            }
            const auto Target=GetActorTransform().InverseTransformPosition(Route[Crossing]);
            Turn=FMath::Clamp(float(FMath::Atan2(Target.Y,Target.X)*2.2),-1.f,1.f);
            Gas=Target.Size()<2700?.32f:.72f;
        }
        if(TourTime>145) PC->ConsoleCommand(TEXT("quit"));
        if(LastSection!=Section)
        {
            LastSection=Section;
            UE_LOG(LogTemp,Display,TEXT("TOKYO_STEP %d %s %.0f"),Section,*P.ToString(),Speed);
            if(Section==2||Section==10||Section==21||Section==40||Section==0)
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/FString::Printf(TEXT("Ruta%d.png"),Section)),true,false);
        }
        if(Section==21 && P.X>=14900 && !bCrossShot)
        {
            bCrossShot=true;
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots/CruceTokyo.png")),true,false);
        }
    }
    bool Request=Down(EKeys::F)||Down(EKeys::Gamepad_FaceButton_Left);
    if(bServiceTest)
    {
        float Prev=TestTime;
        TestTime+=FMath::Min(Dt,.1f);
        if(Prev<3 && TestTime>=3)
        {
            SetActorLocationAndRotation({5600,-17228,0},FRotator::ZeroRotator);
            Speed=640;
            Steering=0;
        }
        Gas=TestTime<3?.48f:.32f;
        if(TestTime>=3)
        {
            const FVector Aim=GetActorTransform().InverseTransformPosition(Tokyo::Pump);
            Turn=FMath::Clamp(float(FMath::Atan2(Aim.Y,Aim.X)*1.6),-1.f,1.f);
            Brake=GetActorLocation().X>=9230;
        }
        Request=TestTime<8 || TestTime>9;
        for(float Mark:{1.8f,4.2f,11.f,15.f}) if(Prev<Mark && TestTime>=Mark)
        {
            UE_LOG(LogTemp,Display,TEXT("NIGHT_TEST %.1f %s speed=%.1f fuel=%.2f added=%.2f"),Mark,*GetActorLocation().ToString(),Speed,Fuel,Added);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
               (Mark<2?TEXT("Lluvia.png"):Mark<5?TEXT("Hikari.png"):Mark<12?TEXT("Surtidor.png"):TEXT("Lleno.png"))),true,false);
        }
        if(TestTime>16) PC->ConsoleCommand(TEXT("quit"));
    }
    if(bCabinTest)
    {
        const float Prev=TestTime;
        TestTime+=FMath::Min(Dt,.1f);
        Gas=TestTime<4.5f?.65f:0.f;
        Brake=TestTime>=4.5f;
        Turn=TestTime>.6f && TestTime<.88f?.28f:TestTime>=.88f && TestTime<1.05f?-.28f:0.f;
        if(Prev<2 && TestTime>=2) WiperMode=2;
        if(Prev<4 && TestTime>=4) bRain=false;
        if(Prev<5 && TestTime>=5) WiperMode=0;
        if(Prev<6 && TestTime>=6) SetView(0);
        if(Prev<7 && TestTime>=7) SetView(4);
        if(TestTime>7) Turn=1;
        if(Prev<8.3f && TestTime>=8.3f)
            UE_LOG(LogTemp,Display,TEXT("GRIP_LOCK wheel=%.0f left=%.2f right=%.2f"),WheelTurn,GripLift[0],GripLift[1]);
        for(float Mark:{.85f,1.60f,1.9f,3.3f,5.8f,6.8f,7.8f}) if(Prev<Mark && TestTime>=Mark)
        {
            UE_LOG(LogTemp,Display,TEXT("CABIN_SAMPLE %.2f view=%d kmh=%.1f rpm=%.0f wheel=%.1f sweep=%.2f"),Mark,View,Speed*.036f,RPM,WheelTurn,LastSweep);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/
                (Mark<1?TEXT("Volante.png"):Mark<1.8f?TEXT("Cambio.png"):Mark<2?TEXT("Cabina.png"):Mark<4?TEXT("Barrido.png"):Mark<6?TEXT("Seco.png"):Mark<7?TEXT("Exterior.png"):TEXT("RegresoCabina.png"))),true,false);
        }
        if(TestTime>8.4f) PC->ConsoleCommand(TEXT("quit"));
    }
    if(ManualTest) TestManual(Dt,Gas,Brake);
    bool Interact=Press(EKeys::J)||Press(EKeys::Gamepad_RightShoulder);
    if(JobsTest)
    {
        TestJobs(FMath::Min(Dt,.1f),Interact);
        if(TestTime>=43.35f) Turn=.42f;
    }
    if(bTokyo) UpdateStreet(FMath::Min(Dt,.1f));
    float Remaining=FMath::Min(Dt,.1f);
    while(Remaining>0)
    {
        float Step=FMath::Min(Remaining,1.f/90);
        Drive(Step,Gas,Turn,Brake);
        Remaining-=Step;
    }
    if(bTokyo)
    {
        MoveWalkers(FMath::Min(Dt,.1f));
        Job.Update(GetActorLocation(),Speed,FMath::Min(Dt,.1f),Interact,
            JobsTest||bServiceTest||bCabinTest||ManualTest||bTour||bTest);
        if(Tokyo::InWorkshop(GetActorLocation()) && Lacquer)
        {
            const TCHAR* Names[]={TEXT("Indigo"),TEXT("Perla"),TEXT("Ciruela"),TEXT("Jade"),TEXT("Titanio")};
            const bool Stopped=FMath::Abs(Speed)<1;
            if(Stopped && (Press(EKeys::I) || (JobsTest && ((TestTime>=41.6f && TestTime-Dt<41.6f) || (TestTime>=45.4f && TestTime-Dt<45.4f)))))
            {
                const bool Wheel=View==5 && Arm->GetRelativeLocation().Z==96;
                SetView(5);
                Arm->TargetArmLength=Wheel?134:231;
                Arm->SetRelativeLocation(Wheel?FVector(113,93,35):FVector(0,0,96));
                Arm->SetRelativeRotation(Wheel?FRotator(-6,-108,0):FRotator(-10,-139,0));
            }
            if(Stopped && (View==3||View==5))
            {
                float DX=0,DY=0;
                if(Down(EKeys::RightMouseButton)) PC->GetInputMouseDelta(DX,DY);
                const float Orbit=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX)*Dt*82;
                const float Tilt=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY)*Dt*36;
                const float Demo=JobsTest && TestTime>35.3f && TestTime<41.6f ? Dt*45:0;
                const FRotator Aim=Arm->GetRelativeRotation();
                Arm->SetRelativeRotation(FRotator(FMath::Clamp(Aim.Pitch+DY*.18+Tilt,-27.,4.),Aim.Yaw+DX*.25+Orbit+Demo,Aim.Roll));
                const int Zoom=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
                if(Zoom) Arm->TargetArmLength=FMath::Clamp(Arm->TargetArmLength+Zoom*24.f,Arm->GetRelativeLocation().Z==35?108.f:229.f,520.f);
            }
            const int Sample=TestTime<31?0:TestTime<35.3f?1:TestTime<37.3f?2:TestTime<39.3f?3:4;
            if((Press(EKeys::U) || (JobsTest && Job.FinishIndex<Sample)) && Stopped)
            {
                Job.FinishIndex=(Job.FinishIndex+1)%UE_ARRAY_COUNT(Names);
                ApplyPaint();
                Job.Save(JobsTest||bServiceTest||bCabinTest||ManualTest||bTour||bTest);
            }
            Prompt=FString::Printf(TEXT("AOBA   /   U  Pintura   %s   /   O  Camara"),Names[Job.FinishIndex]);
        }
        else if(!Job.Pumping) Service(FMath::Min(Dt,.1f),Request);
        else Prompt=TEXT("HIKARI   /   Turno de Aki");
    }
    if(DriverRig && (bTokyo || InCabin())) DriverTick(FMath::Min(Dt,.1f));
    if(InCabin()) CockpitTick(FMath::Min(Dt,.1f));
    MixEngine(bBraking?0.f:FMath::Abs(Gas));
    PC->SetControlRotation(GetActorRotation());
}

void AShotoHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Car=Cast<AKitsune>(GetOwningPawn());
    if(!Car||!Car->bHUD||!Canvas) return;
    const float S=Canvas->SizeY/900.f;
    const float BoxX=Canvas->SizeX-334*S;
    const auto& Work=Car->Job;
    const FLinearColor Gold(1,.72f,.13f);
    if(Car->bTokyo)
    {
        float Y=(Car->Manual||!Car->ShiftHint.IsEmpty()?110:22)*S;
        DrawRect(FLinearColor(.004f,.008f,.016f,.85f),BoxX,Y,310*S,78*S);
        DrawText(FString::Printf(TEXT("NV %d     %d / 100 XP      %d yen"),Work.Level(),Work.XP%100,Work.Yen),
            Gold,BoxX+12*S,Y+7*S,GEngine->GetMediumFont(),S);
        DrawText(Work.Objective(Car->GetActorLocation()),FLinearColor::White,BoxX+12*S,Y+34*S,GEngine->GetMediumFont(),.93f*S);
        const float X=BoxX+12*S,Bar=Y+63*S;
        DrawRect(FLinearColor(.1f,.14f,.16f),X,Bar,285*S,5*S);
        if(Work.Pumping)
        {
            const float Unit=285*S/(Work.Target()+3);
            DrawRect(FLinearColor(.04f,.83f,.45f),X+Unit*(Work.Target()-1),Bar-3*S,2*Unit,11*S);
            DrawRect(Gold,X+Unit*Work.Litres,Bar-5*S,3*S,15*S);
        }
        else DrawRect(Gold,X,Bar,2.85f*S*(Work.XP%100),5*S);
    }
    if(Car->Manual || !Car->ShiftHint.IsEmpty())
    {
        const FLinearColor Orange(1,.54f,.13f);
        DrawRect(FLinearColor(0,0,0,.81f),BoxX,22*S,310*S,79*S);
        const FString Status=FString::Printf(TEXT("%s   %s     %04d RPM    EMB %d%%"),
            Car->Manual?TEXT("MT5"):TEXT("AT"),Car->Gear<0?TEXT("R"):Car->Gear==0?TEXT("N"):*FString::FromInt(Car->Gear),
            int(Car->RPM),FMath::RoundToInt(Car->Clutch*100));
        DrawText(Status,Orange,BoxX+12*S,30*S,GEngine->GetMediumFont(),S);
        DrawRect(Orange,BoxX+12*S,57*S,285*S*Car->Clutch,3*S);
        const FString Help=Car->Stalled?TEXT("Calado   /   Pisa embrague"):!Car->ShiftHint.IsEmpty()?Car->ShiftHint:TEXT("Shift + 1-5    N neutro    6 reversa");
        DrawText(Help,FLinearColor::White,BoxX+12*S,66*S,GEngine->GetMediumFont(),S);
    }
    if(Car->InCabin())
    {
        DrawRect(FLinearColor(0,0,0,.68f),22*S,22*S,309*S,38*S);
        const FString Status=FString::Printf(TEXT("V  Vista     B  Limpia  %s     %.1f L"),
          Car->WiperMode==0?TEXT("OFF"):Car->WiperMode==1?TEXT("AUTO"):TEXT("HI"),Car->Fuel);
        DrawText(Status,FLinearColor::White,35*S,30*S,GEngine->GetMediumFont(),S);
        if(!Car->Prompt.IsEmpty()) DrawText(Car->Prompt,FLinearColor::White,32*S,70*S,GEngine->GetMediumFont(),S);
        return;
    }
    if(Car->bTokyo)
    {
        auto Map=[S](FVector P){return FVector2D(53+P.X*.005,191+P.Y*.005)*S;};
        DrawRect(FLinearColor(.003f,.008f,.015f,.75f),28*S,88*S,229*S,206*S);
        for(auto Road:Tokyo::City().Streets)
        {
            auto A=Map(Road.A),B=Map(Road.B);
            DrawLine(A.X,A.Y,B.X,B.Y,FLinearColor(.54f,.65f,.7f),4*S);
        }
        const auto Shop=Map(Tokyo::Workshop);
        DrawRect(FLinearColor(.15f,.53f,.92f),Shop.X-7*S,Shop.Y-7*S,14*S,15*S);
        DrawText(TEXT("K"),FLinearColor::White,Shop.X-4*S,Shop.Y-10*S,GEngine->GetMediumFont(),S);
        const auto Pump=Map(Tokyo::Pump);
        const auto Stop=Map(Work.Destination());
        DrawRect(Gold,Stop.X-5*S,Stop.Y-5*S,10*S,10*S);
        DrawRect(FLinearColor(.02f,.85f,.55f),Pump.X-7*S,Pump.Y-8*S,14*S,15*S);
        DrawText(TEXT("F"),FLinearColor::Black,Pump.X-4*S,Pump.Y-10*S,GEngine->GetMediumFont(),S);
        const auto P=Map(Car->GetActorLocation());
        for(int I:{-1,1})
        {
            FVector D=FRotator(0,Car->GetActorRotation().Yaw+I*145,0).Vector();
            DrawLine(P.X,P.Y,P.X+D.X*13*S,P.Y+D.Y*13*S,FLinearColor(1,.18f,.02f),5*S);
        }
    }
    const float X=Canvas->SizeX-330*S,Y=Canvas->SizeY-156*S;
    const FLinearColor Paper(.9f,.92f,.83f),Red(1,.13f,.055f),Ink(.005f,.008f,.012f,.82f);
    auto Label=[&](FString Text,float A,float B,float Scale,FLinearColor Color){
        DrawText(Text,Color,A,B,GEngine->GetMediumFont(),S*Scale,false);
    };
    DrawRect(Ink,X,Y,300*S,126*S);
    for(int i=0;i<36;++i)
        DrawRect(i*220<Car->RPM?(i>28?Red:Paper):FLinearColor(.08f,.09f,.09f),X+(16+7.5f*i)*S,Y+14*S,5.6f*S,11*S);
    const int Kmh=FMath::RoundToInt(FMath::Abs(Car->Speed)*.036f);
    static constexpr uint8 Masks[]={63,6,91,79,102,109,125,7,127,111};
    static constexpr float Segments[][4]={{4,0,26,5},{30,4,5,21},{30,29,5,21},{4,49,26,5},{0,29,5,21},{0,4,5,21},{4,24.5f,26,5}};
    for(int i=0;i<3;++i)
    {
        int Digit=(Kmh/(i==0?100:i==1?10:1))%10;
        for(int j=0;j<7;++j)
        {
            const auto& Line=Segments[j];
            bool Lit=(Masks[Digit]&(1<<j))!=0;
            DrawRect(Lit?Paper:FLinearColor(.045f,.056f,.052f),X+(16+44*i+Line[0])*S,
                Y+(33+Line[1])*S,Line[2]*S,Line[3]*S);
        }
    }
    Label(TEXT("km/h"),X+159*S,Y+58*S,1.1f,Paper);
    Label(Car->Gear<0?TEXT("R"):Car->Gear==0?TEXT("N"):FString::FromInt(Car->Gear),X+241*S,Y+32*S,2.6f,Red);
    Label(FString::Printf(TEXT("KITSUNE   /   %04d RPM"),int(Car->RPM)),X+17*S,Y+94*S,1,Paper);
    DrawRect(Ink,28*S,25*S,305*S,49*S);
    Label(FString(Tokyo::DistrictName(Car->GetActorLocation()))+TEXT("   /   1996"),42*S,38*S,1.1f,Paper);
    if(Car->bTokyo)
    {
        DrawRect(Ink,28*S,299*S,229*S,52*S);
        Label(FString::Printf(TEXT("%.1f L   /   HIKARI  %.0f m"),Car->Fuel,(Car->GetActorLocation()-Tokyo::Pump).Size()/100),40*S,305*S,1,Paper);
        DrawRect(Car->Fuel<8?Red:FLinearColor(.02f,.85f,.55f),40*S,336*S,205*S*Car->Fuel/50,5*S);
    }
    Label(Car->Prompt.IsEmpty()?TEXT("WASD  Conducir    K  Taller    ESP  Freno    G  AT/MT    C  Vista    V  Cabina    L  Luces    P  Lluvia    M  Audio    T  Girar    R  Reiniciar    H  HUD"):Car->Prompt,
        30*S,Canvas->SizeY-58*S,1.04f,Paper);
}
