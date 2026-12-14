#include "Kitsune.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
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
}

void AKitsune::BeginPlay()
{
    Super::BeginPlay();
    // The imported meshes have world-space pivots. Attach at the authored
    // position first, then move the complete assembly into the left lane.
    SetActorLocationAndRotation(FVector(-350,1300,0),FRotator(0,-90,0));
    bTest = FParse::Param(FCommandLine::Get(),TEXT("ShotoTest"));
    int Attached=0;
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        AActor* Part=*It;
        if(!Part->ActorHasTag(TEXT("KitsunePart"))) continue;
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
    Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(24000);
    Wave->NumChannels=1;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Motor->SetSound(Wave);
    MixEngine(0);
    Motor->Play();
}

void AKitsune::MixEngine(float Load)
{
    // Continuous crank phase prevents clicks through gear changes.
    const int32 Count=2400-Wave->GetAvailableAudioByteCount()/2;
    if(Count<=0) return;
    int16 Buffer[2400];
    for(int i=0;i<Count;++i)
    {
        AudioRPM+=(RPM-AudioRPM)*.0011f;
        Volume+=((bMuted?0.f:.045f+.092f*Load)-Volume)*.002f;
        Phase+=AudioRPM*(2.f*PI/(60.f*24000.f));
        if(Phase>=2*PI) Phase-=2*PI;
        float Cycle=Phase*2.f+.045f*FMath::Sin(Phase);
        float Sample=FMath::Sin(Cycle)+.45f*FMath::Sin(Cycle*2.f)+.24f*FMath::Sin(Cycle*3.f)
            +(.06f+.11f*Load)*FMath::Sin(Cycle*5.f)+.15f*FMath::Sin(Phase);
        Buffer[i]=int16(Volume*Sample*32767);
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer),Count*2);
}

void AKitsune::Drive(float Dt,float Throttle,float Turn,bool Handbrake)
{
    Steering=FMath::FInterpTo(Steering,Turn,Dt,9.f);
    bBraking=Handbrake || Throttle*Speed<0;
    float Target=Throttle>0? 2450*Throttle : 680*Throttle;
    float Rate=bBraking?1340.f:(Throttle==0?198.f:(Throttle>0?685.f:410.f));
    Speed=FMath::FInterpConstantTo(Speed,Handbrake?0.f:Target,Dt,Rate);
    float Limit=FMath::Lerp(34.f,11.f,FMath::Abs(Speed)/2450.f);
    float YawRate=Speed/224.f*FMath::Tan(FMath::DegreesToRadians(Steering*Limit));
    FRotator Heading=GetActorRotation();
    Heading.Yaw+=FMath::RadiansToDegrees(YawRate)*Dt*(Handbrake?1.4f:1.f);
    FVector Next=GetActorLocation()+Heading.Vector()*Speed*Dt;
    // Project the car footprint onto the two axes of the straight avenue.
    const float Fx=FMath::Abs(Heading.Vector().X), Fy=FMath::Abs(Heading.Vector().Y);
    const float HalfX=Fx*197+Fy*107, HalfY=Fy*197+Fx*107;
    float Bound=475-HalfX;
    if(FMath::Abs(Next.Y+2420)<HalfY+198 && Next.X+HalfX>267)
    {
        const FVector Old=GetActorLocation();
        if(Old.X+HalfX<=267) Next.X=266-HalfX;
        else Next.Y=-2420+FMath::Sign(Old.Y+2420)*(HalfY+200);
        Speed=FMath::Clamp(Speed,-130.f,130.f);
    }
    if(FMath::Abs(Next.X)>Bound)
    {
        Next.X=FMath::Clamp(Next.X,-Bound,Bound);
        Speed=FMath::Clamp(Speed,-260.f,260.f);
    }
    if(Next.Y<-7800+HalfY || Next.Y>7840-HalfY)
    {
        Speed=0;
        Next.Y=FMath::Clamp(Next.Y,double(-7800+HalfY),double(7840-HalfY));
    }
    SetActorLocationAndRotation(Next,Heading);
    WheelAngle=FMath::Fmod(WheelAngle-FMath::RadiansToDegrees(Speed*Dt/32.f),360.f);
    for(int i=0;i<4;++i)
        Wheels[i]->SetRelativeRotation(FRotator(WheelAngle,i<2?Steering*Limit:0,0));
    Body->SetRelativeRotation(FMath::RInterpTo(Body->GetRelativeRotation(),
        FRotator(bBraking?-1.3:Throttle*.55,0,Steering*FMath::Abs(Speed)*.0012),Dt,6.f));
    for(auto& Light:Tail) Light->SetIntensity(bBraking?2.2f:.27f);
    const float Kmh=FMath::Abs(Speed)*.036f;
    Gear=Speed< -2?-1:Speed<2?0:1+int(Kmh/31);
    RPM=FMath::FInterpTo(RPM,Gear==0?900.f:1350.f+FMath::Fmod(Kmh,31.f)*181,Dt,7.f);
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView,81+Kmh*.085f,Dt,3.f));
    Prompt=FMath::Abs(Next.Y)>5000?TEXT("Fin del tramo   |   T  dar vuelta"):TEXT("");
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
    if(Press(EKeys::R)) Park();
    if(Press(EKeys::T)||(bTest && TestTime>=11.1f && TestTime<11.2f && GetActorForwardVector().Y<0))
    {
        const bool North=GetActorForwardVector().Y>0;
        const float Lane=North?-228.f:(GetActorLocation().Y<-1940?100.f:228.f);
        SetActorLocationAndRotation(FVector(Lane,GetActorLocation().Y,0),FRotator(0,North?-90:90,0));
        Speed=Steering=0;
    }
    if(Press(EKeys::H)) bHUD=!bHUD;
    if(Press(EKeys::M)) bMuted=!bMuted;
    if(Press(EKeys::Escape) && GetWorld()->WorldType==EWorldType::Game) PC->ConsoleCommand(TEXT("quit"));
    if(Press(EKeys::L))
    {
        bLights=!bLights;
        for(auto& Beam:Head) Beam->SetVisibility(bLights);
    }
    if(Press(EKeys::C)||Press(EKeys::Gamepad_FaceButton_Top)||
       (bTest && ((View==0 && TestTime>=11.1f)||(View==1 && TestTime>=14.8f))))
    {
        View=(View+1)%3;
        Arm->TargetArmLength=View==0?548:View==1?715:0;
        Arm->SetRelativeLocation(View==2?FVector(149,0,114):FVector(0,0,View==0?139:204));
        Arm->SetRelativeRotation(FRotator(View==2?-3:View==0?-8:-12,0,0));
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
    float Remaining=FMath::Min(Dt,.1f);
    while(Remaining>0)
    {
        float Step=FMath::Min(Remaining,1.f/90);
        Drive(Step,Gas,Turn,Brake);
        Remaining-=Step;
    }
    MixEngine(bBraking?0.f:FMath::Abs(Gas));
    PC->SetControlRotation(GetActorRotation());
}

void AShotoHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Car=Cast<AKitsune>(GetOwningPawn());
    if(!Car||!Car->bHUD||!Canvas) return;
    const float S=Canvas->SizeY/900.f;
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
    Label(TEXT("MATSUKAGE    /    TOKYO  1996"),42*S,38*S,1.1f,Paper);
    Label(Car->Prompt.IsEmpty()?TEXT("WASD  Conducir    ESP  Freno    C  Vista    L  Luces    M  Audio    T  Girar    R  Reiniciar    H  HUD"):Car->Prompt,
        30*S,Canvas->SizeY-58*S,1.04f,Paper);
}
