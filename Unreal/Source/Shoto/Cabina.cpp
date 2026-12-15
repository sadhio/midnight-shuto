#include "Kitsune.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

namespace
{
    const FVector Eye(-36,36,115);
    // Coordinates on the raked windscreen, measured from the driver's eye.
    FVector Glass(double Y,double Height) {return {119-.78*Height,Y,-18+.62578*Height};}
    FVector Radial(double A,double R)
    {
        const double T=FMath::DegreesToRadians(A);
        return {0,R*FMath::Sin(T),R*FMath::Cos(T)};
    }
}

void AKitsune::SetView(int Index)
{
    if(Index==4 && !InCabin()) SavedView=View;
    View=Index;
    if(InCabin() && !Cabin) MakeCabin();
    if(Cabin) Cabin->SetVisibility(InCabin(),true);
    if(DriverRig)
    {
        DriverRig->AttachToComponent(InCabin()?GetRootComponent():Body.Get(),FAttachmentTransformRules::KeepRelativeTransform);
        DriverRig->SetRelativeLocation(InCabin()?Eye:Eye-FVector(0,0,54));
        DriverRig->SetVisibility(InCabin() || bTokyo,true);
        for(auto& Upper:UpperArms) Upper->SetVisibility(!InCabin() && bTokyo,true);
    }
    for(auto& Clamp:Calipers) Clamp->SetVisibility(!InCabin(),true);
    MirrorTime=1;
    // Only the imported shell, rims and exterior trim are hidden. Keep headlamps active.
    for(TActorIterator<AActor> It(GetWorld());It;++It)
        if(It->ActorHasTag("KitsunePart"))
            if(auto* Mesh=It->FindComponentByClass<UStaticMeshComponent>()) Mesh->SetVisibility(!InCabin());
    for(USceneComponent* Part:Body->GetAttachChildren())
        if(auto* Mesh=Cast<UStaticMeshComponent>(Part)) Mesh->SetVisibility(!InCabin());
    for(auto& Hub:Wheels)
        for(USceneComponent* Part:Hub->GetAttachChildren())
            if(Part->GetOwner()==this) Part->SetVisibility(!InCabin());
    Arm->bEnableCameraRotationLag=!InCabin();
    Arm->TargetArmLength=View==0?548:View==1?715:View==3?442:0;
    Arm->SetRelativeLocation(InCabin()?Eye:View==2?FVector(149,0,114):FVector(0,0,View==3?70:View==0?139:204));
    Arm->SetRelativeRotation(FRotator(InCabin()?-11:View==2?-3:View==3?-9:View==0?-8:-12,View==3?-54:0,0));
    const bool Portrait=View==3||View==5;
    if(Portrait)
    {
        Arm->bEnableCameraRotationLag=false;
        Arm->TargetArmLength=View==3?486:515;
        Arm->SetRelativeLocation(FVector(0,0,View==3?85:72));
        Arm->SetRelativeRotation(View==3?FRotator(4,-39,-1.7):FRotator(-7,148,0));
    }
    Camera->SetFieldOfView(InCabin()?94:Portrait?58:81);
    auto& Film=Camera->PostProcessSettings;
    Film.bOverride_VignetteIntensity=Portrait;
    Film.VignetteIntensity=.44f;
    Film.bOverride_FilmGrainIntensity=Portrait;
    Film.FilmGrainIntensity=.31f;
    Film.bOverride_ColorSaturation=Portrait;
    Film.ColorSaturation=FVector4(.91,.94,.92,.83);
    Film.bOverride_SceneFringeIntensity=Portrait;
    Film.SceneFringeIntensity=.62f;
    Camera->PostProcessSettings.MotionBlurAmount=InCabin()?.08f:.23f;
    LastSpeed=Speed;
}

void AKitsune::MakeCabin()
{
    auto Pivot=[&](USceneComponent* Parent,FVector P,FRotator R=FRotator::ZeroRotator){
        auto* C=NewObject<USceneComponent>(this);
        C->SetupAttachment(Parent);
        C->SetRelativeLocationAndRotation(P,R);
        C->RegisterComponent();
        return C;
    };
    Cabin=Pivot(GetRootComponent(),Eye);
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Cabina.M_Cabina"));
    auto* Leather=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Cuero.M_Cuero"));
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Finish=[&](FLinearColor Color,FLinearColor Light,float Rough=.68f,float Grain=0.f){
        auto* M=UMaterialInstanceDynamic::Create(Grain>0?Leather:Base,this);
        if(Grain>0) M->SetScalarParameterValue(TEXT("Escala"),Grain);
        M->SetVectorParameterValue(TEXT("Tono"),Color);
        M->SetVectorParameterValue(TEXT("Luz"),Light);
        M->SetScalarParameterValue(TEXT("Grano"),Rough);
        return M;
    };
    auto* Ink=Finish({.006f,.006f,.009f},{.002f,.002f,.003f});
    auto* Trim=Finish({.031f,.036f,.049f},{.012f,.016f,.024f},.62f,72);
    auto* Pad=Finish({.025f,.027f,.032f},{.007f,.009f,.012f},.49f,32);
    auto* Hide=Finish({.057f,.061f,.068f},{.019f,.020f,.024f},.58f,92);
    auto* Piping=Finish({.34f,.11f,.025f},{.21f,.048f,.012f},.56f);
    auto* Denim=Finish({.055f,.072f,.10f},{.016f,.023f,.039f},.83f,65);
    auto* Alloy=Finish({.16f,.17f,.19f},{.04f,.046f,.06f},.32f);
    auto* Blue=Finish({.014f,.037f,.22f},{.003f,.008f,.023f},.18f);
    auto* Amber=Finish({.2f,.06f,.01f},{2.6f,.76f,.12f});
    auto* Red=Finish({.21f,.01f,.002f},{4,.073f,.009f});
    auto* Ice=Finish({.02f,.24f,.2f},{.17f,1.5f,1.13f});
    using Group=UInstancedStaticMeshComponent;
    TArray<Group*> Batches;
    auto Instances=[&](USceneComponent* Parent,UMaterialInterface* Mat,UStaticMesh* Shape){
        auto* G=NewObject<Group>(this);
        G->SetupAttachment(Parent);
        G->SetStaticMesh(Shape);
        G->SetMaterial(0,Mat);
        G->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        G->SetCastShadow(false);
        G->SetAffectDistanceFieldLighting(false);
        Batches.Add(G);
        return G;
    };
    auto Piece=[&](USceneComponent* Parent,UMaterialInterface* Mat,FVector P,FVector Size,
                   FRotator Rot=FRotator::ZeroRotator,UStaticMesh* Shape=nullptr){
        if(!Shape) Shape=Cube;
        Group* G=nullptr;
        for(auto* Existing:Batches)
            if(Existing->GetAttachParent()==Parent && Existing->GetStaticMesh()==Shape && Existing->GetMaterial(0)==Mat)
            {G=Existing;break;}
        if(!G) G=Instances(Parent,Mat,Shape);
        G->AddInstance(FTransform(Rot,P,Size/100));
    };
    auto Line=[&](USceneComponent* Parent,UMaterialInterface* M,FVector A,FVector B,double W){
        Piece(Parent,M,(A+B)*.5,{W,W,(B-A).Size()+W*.18},FRotationMatrix::MakeFromZ(B-A).Rotator(),Cylinder);
    };
    auto* Unlit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));
    auto Text=[&](USceneComponent* Parent,FVector P,const FString& Message,float Size,FColor Color){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetupAttachment(Parent);
        T->SetRelativeLocationAndRotation(P,FRotator(0,180,0));
        T->SetHorizontalAlignment(EHTA_Center);
        T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetTextRenderColor(Color);
        if(Unlit) T->SetTextMaterial(Unlit);
        T->SetWorldSize(Size);
        T->SetText(FText::FromString(Message));
        T->RegisterComponent();
        return T;
    };
    // Hood, dashboard crash pad, A pillars and door caps.
    auto* Glazing=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Parabrisas.M_Parabrisas"));
    auto* Pane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    Piece(Cabin,Glazing,Glass(-36,33)-FVector(.65,0,0),{154,66,1},
          FRotationMatrix::MakeFromXY(FVector::RightVector,Glass(0,1)-Glass(0,0)).Rotator(),Pane);
    for(double Y:{-115.,43.}) Piece(Cabin,Glazing,{31,Y,0},{145,44,1},{0,0,90},Pane);
    Piece(Cabin,Blue,{172,-36,-26},{117,176,7},{-5,0,0});
    Piece(Cabin,Trim,{100,-36,-36},{32,170,31});
    Piece(Cabin,Pad,{91,-36,-24},{24,169,8});
    for(double Side:{-71.,35.})
    {
        const double Width=Side<0?99:27;
        Piece(Cabin,Pad,{74,Side,-24},{22,Width,8});
        Line(Cabin,Trim,{64,Side-Width*.5,-24},{64,Side+Width*.5,-24},6);
    }
    Piece(Cabin,Ink,{80,-36,-55},{34,169,38});
    Piece(Cabin,Pad,{21,-36,26},{96,168,6});
    for(double Y:{-114.,42.})
    {
        Line(Cabin,Trim,Glass(Y,0),Glass(Y,70),8.5);
        Line(Cabin,Ink,Glass(Y-4,0),Glass(Y-4,72),1.5);
        Piece(Cabin,Trim,{33,Y,-46},{134,9,51});
        Piece(Cabin,Pad,{37,Y,-22},{125,10,5});
        Piece(Cabin,Alloy,{37,Y,-25},{117,11,.42});
    }
    // Centre stack and illuminated 1990s radio.
    auto* Radio=Pivot(Cabin,{61,-35,-33},{-14,0,0});
    Piece(Radio,Trim,{1,0,-2},{8,25,32});
    for(int S:{-1,1})
    {
        Piece(Radio,Ink,{-3,S*6.,7},{1,10.9,6});
        for(int I=-2;I<=2;I++) Piece(Radio,Trim,{-3.7,S*6.,7+I*1.04},{.65,10,.42});
        Piece(Radio,Alloy,{-4,S*6.,6.8},{.42,2,.39});
    }
    Piece(Radio,Ink,{-3,0,-3},{1,23,11});
    Piece(Radio,Pad,{-3.65,0,-1},{.5,14,3.5});
    Text(Radio,{-4.1,0,-1},TEXT("FM   80.6"),2.1f,FColor(102,255,220));
    Piece(Radio,Trim,{-3.8,0,-10.4},{1,22,3.4});
    Piece(Radio,Ink,{-4.4,0,-10.4},{.8,17,.96});
    Piece(Radio,Ice,{-4.4,9.7,-10.4},{.6,1.15,.34});
    Text(Radio,{-4.1,0,2.95},TEXT("DOLBY   /   STEREO"),.64f,FColor(191,204,215));
    for(int J=0;J<15;++J)
        Piece(Radio,J==8?Amber:Ice,{-4.1,-6.1+.86*J,.29},{.1,.12,J%3?.18:.31});
    for(int I=0;I<6;++I)
    {
        Piece(Radio,Trim,{-3.9,I*3.45-8.6,-6},{1,3,1.9});
        Piece(Radio,Ice,{-4.45,I*3.45-8.6,-5.9},{.1,1,.15});
    }
    for(double Y:{-9.,9.})
    {
        Piece(Radio,Alloy,{-4,Y,-1},{3.1,3.1,1.4},{90,0,0},Cylinder);
        Piece(Radio,Pad,{-5,Y,-1},{2.7,2.7,1.4},{90,0,0},Cylinder);
        Piece(Radio,Amber,{-5.8,Y,-.12},{.1,.18,.55});
    }
    // Four mechanical instruments under a recessed binnacle.
    auto* Cluster=Pivot(Cabin,{64,0,-24},{-18,0,0});
    Piece(Cluster,Ink,{1,0,0},{4,43,18});
    Piece(Cluster,Pad,{4,0,9},{14,42,2});
    Line(Cluster,Trim,{-3,-20,9},{-3,20,9},2.1);
    for(double Y:{-21.,21.}) Piece(Cluster,Pad,{0,Y,0},{13,2,18});
    for(int I=0;I<4;I++)
    {
        const double Y=I==0?-7.:I==1?7.:I==2?17.25:-17.25;
        const double R=I<2?6.48:3.16;
        auto* Dial=Pivot(Cluster,{-1.2,Y,I<2?-1.0:-2.5});
        Piece(Dial,Alloy,{0,0,0},{2*R,2*R,.42},{90,0,0},Cylinder);
        Piece(Dial,Ink,{-.26,0,0},{2*R-.36,2*R-.36,.33},{90,0,0},Cylinder);
        int Div=I==0?40:I==1?45:8;
        for(int J=0;J<=Div;++J)
        {
            double A=(I<2?128.:84.)*(2.*J/Div-1);
            bool Major=J%(I<2?5:4)==0;
            const double H=Major?.75:.36;
            Piece(Dial,(I==0 && J>=33)||(I==2 && J<2)||(I==3 && J>=7)?Red:Amber,
                  FVector(-.48,0,0)+Radial(A,R-.37-H*.5),{.09,Major?.15:.085,H},{0,0,A});
            if(Major && (I<2 || J!=4))
            {
                FString Number=I<2?FString::FromInt(J/5*(I?20:1)):I==2?(J?TEXT("F"):TEXT("E")):(J?TEXT("H"):TEXT("C"));
                Text(Dial,FVector(-.52,0,0)+Radial(A,R-1.88),Number,I<2?1.26f:1.f,FColor(255,185,89));
            }
        }
        Text(Dial,{-.53,0,I<2?-2.7:-1.35},I==0?TEXT("x1000"):I==1?TEXT("km/h"):I==2?TEXT("FUEL"):TEXT("TEMP"),.87f,FColor(255,173,78));
        auto* Needle=Pivot(Dial,{-.66,0,0});
        Hands.Add(Needle);
        Piece(Needle,Red,{0,0,R*.36},{.15,.18,R*.99});
        Piece(Needle,Trim,{-.19,0,0},{1.35,1.35,.31},{90,0,0},Cylinder);
    }
    ShiftIndicator=Text(Cluster,{-2,0,4.2},TEXT("N"),2.5f,FColor(86,255,177));
    ShiftLamp=Text(Cluster,{-2,0,6.9},TEXT(""),1.1f,FColor(255,84,22));
    for(double S:{-1.,1.})
    {
        Line(Cluster,Pad,{-3,20*S,8.6},{-3,21*S,5.5},1.42);
        Line(Cabin,Ink,{79,25*S,-19.7},{79,40*S,-19.7},.75);
    }
    // Stitching around the instrument hood.
    for(int J=-23;J<24;++J)
        Line(Cluster,Piping,{-3.86,J*.82,8.45},{-3.86,J*.82+.44,8.45},.075);
    // Steering column, stitched rim and drilled three-spoke hub.
    DriverRig=Pivot(GetRootComponent(),Eye);
    auto* Column=Pivot(DriverRig,{35,0,-24.7},{-19,0,0});
    SteeringWheel=Pivot(Column,{0,0,0});
    Piece(Column,Pad,{13,0,0},{10,10,25},{90,0,0},Cylinder);
    for(int I=0;I<64;++I)
    {
        const double A=I*360./64;
        Line(SteeringWheel,Pad,Radial(A,17.6),Radial(A+360./64,17.6),3.25);
        Line(SteeringWheel,Alloy,FVector(-1.27,0,0)+Radial(A,16.59),FVector(-1.27,0,0)+Radial(A+3.3,16.59),.081);
    }
    Line(SteeringWheel,Amber,Radial(-1.5,17.6),Radial(1.5,17.6),3.38);
    for(double A:{-103.,103.,180.})
    {
        Piece(SteeringWheel,Trim,Radial(A,10),{1.6,3.65,14},{0,0,A});
        for(double D:{7.8,10.6,13.4}) Piece(SteeringWheel,Ink,FVector(-.85,0,0)+Radial(A,D),{1.48,1.48,.18},{90,0,0},Cylinder);
    }
    Piece(SteeringWheel,Alloy,{0,0,0},{11,11,2},{90,0,0},Cylinder);
    Piece(SteeringWheel,Ink,{-1,0,0},{10.55,10.55,2},{90,0,0},Cylinder);
    Piece(SteeringWheel,Trim,{-2,0,0},{7.8,7.8,1.4},{90,0,0},Cylinder);
    Text(SteeringWheel,{-2.8,0,0},TEXT("KITSUNE"),1.34f,FColor(229,198,146));
    for(int I=0;I<6;++I) Piece(SteeringWheel,Alloy,FVector(-2,0,0)+Radial(I*60,4.6),{.57,.57,.5},{90,0,0},Cylinder);
    for(double Y:{-21.,21.})
    {
        Line(Column,Pad,{9,0,1},{8,Y,3},1.42);
        Line(Column,Trim,{8,Y*.73,3},{8,Y,3},2.29);
    }
    // Five-speed H pattern with a short leather boot on the centre tunnel.
    Piece(Cabin,Pad,{40,-34,-53},{39,18,18},{-9,0,0});
    Piece(Cabin,Alloy,{43,-34,-43},{16,14,.7});
    for(int I=0;I<6;I++)
        Piece(Cabin,I%2?Trim:Pad,{43,-34,-42.6+I*.84},{14.-I*1.55,12.-I*1.32,1.55},{0,0,0},Cylinder);
    Shifter=Pivot(DriverRig,{43,-34,-41});
    Piece(Shifter,Alloy,{0,0,7},{1.58,1.58,12},{0,0,0},Cylinder);
    Piece(Shifter,Ink,{0,0,12},{3.45,3.45,4},{0,0,0},Cylinder);
    Piece(Shifter,Hide,{0,0,14.6},{5.6,5.6,6.2},{0,0,0},Sphere);
    auto* Cap=Pivot(Shifter,{-2.05,0,16.66},{-45,0,0});
    Piece(Cap,Alloy,{.14,0,0},{4.05,4.05,.42},{90,0,0},Cylinder);
    Piece(Cap,Ink,{0,0,0},{3.45,3.45,.32},{90,0,0},Cylinder);
    Text(Cap,{-.22,0,.86},TEXT("1 3 5"),.66f,FColor(235,221,180));
    Text(Cap,{-.22,0,-.86},TEXT("2 4 R"),.66f,FColor(235,221,180));
    for(int I=-1;I<=1;I++) Piece(Cap,Alloy,{-.24,I*.88,0},{.07,.08,.96});
    Piece(Cap,Alloy,{-.24,0,0},{.07,1.83,.08});

    // Local X reaches through the rim. Each wrist follows its own grip point.
    auto* Shell=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shoto/Interior/Palm/StaticMeshes/Palm.Palm"));
    auto* Suede=Finish({.055f,.051f,.046f},{.026f,.022f,.019f},.78f,103);
    for(int S:{-1,1})
    {
        auto* Palm=Pivot(DriverRig,{0,0,0});
        Gloves.Add(Palm);
        auto* Sleeve=Pivot(DriverRig,{0,0,0});
        Sleeves.Add(Sleeve);
        auto* Upper=Pivot(DriverRig,{0,0,0});
        UpperArms.Add(Upper);
        Piece(Upper,Denim,{0,0,.5},{11.5,11.5,1.57},{},Sphere);
        Piece(Upper,Denim,{0,0,1},{9,9,.45},{},Sphere);
        Piece(Sleeve,Denim,{0,0,.46},{10.2,10.2,1.17},{0,0,0},Sphere);
        Piece(Sleeve,Denim,{0,0,.78},{8.4,8.4,.45},{0,0,0},Cylinder);
        Piece(Sleeve,Pad,{0,0,.94},{8.6,8.6,.13},{0,0,0},Cylinder);
        Piece(Sleeve,Piping,{0,0,.90},{8.73,8.73,.012},{0,0,0},Cylinder);
        auto* GloveSurface=Instances(Palm,Hide,Shell);
        GloveSurface->SetRelativeScale3D({1,double(S),1});
        GloveSurface->AddInstance(FTransform::Identity);
        Piece(Palm,Pad,{-8.35,S*2.87,-4.36},{6.37,7.36,2.36},{48,0,0},Cylinder);
        Piece(Palm,Piping,{-7.84,S*2.87,-3.90},{6.46,7.4,.22},{48,0,0},Cylinder);
        Piece(Palm,Suede,{-5.91,S*2.28,-.09},{1.76,4.45,5.63},{39,0,0},Sphere);
        for(int J=-1;J<=1;J++)
        {
            Line(Palm,Pad,{-7.51,S*(2.62+J*.82),-1.43},{-5.52,S*(2.62+J*.82),1.12},.25);
            Piece(Palm,Ink,{-5.45,S*(2.62+J*.82),1.21},{.44,.42,.48},{0,0,0},Sphere);
        }
        for(int J=0;J<4;J++)
        {
            double Z=3.03-1.92*J;
            constexpr double Lengths[]={.96,1.04,1.,.82};
            double T=Lengths[J];
            auto* Knuckle=Pivot(Palm,{-.8,S*2.95,Z});
            Fingers.Add(Knuckle);
            Piece(Knuckle,Hide,{.4,0,0},{4.2*T,2.13,1.89*T},{0,-S*9.,0},Sphere);
            auto* Tip=Pivot(Knuckle,{1.65*T,-S*.27,0});
            Fingertips.Add(Tip);
            Line(Tip,Suede,{0,0,0},{1.83*T,-S*1.66,0},1.74*T);
            Piece(Tip,Hide,{1.72*T,-S*2.18,0},{1.98*T,3.14,1.76*T},{0,S*13.,0},Sphere);
            Piece(Tip,Pad,{.96*T,-S*3.84,0},{3.03*T,1.71,1.59*T},{0,S*39.,0},Sphere);
            Piece(Knuckle,Pad,{-1.23,S*1.02,0},{2.03,1.34,1.48*T},{0,0,0},Sphere);
            Piece(Knuckle,Ink,{.25,S*.94,0},{.18,.18,1.39*T},{0,0,0},Cylinder);
        }
        // Opposed thumbs cover the inner seam of the wheel.
        auto* Thumb=Pivot(Palm,{-4.4,-S*.32,-1.15});
        Thumbs.Add(Thumb);
        Piece(Thumb,Hide,{.58,-S*.63,1.45},{3.62,3.33,5.57},{-16,0,-S*22.},Sphere);
        Piece(Thumb,Suede,{2.09,-S*1.87,3.63},{5.21,2.56,2.49},{31,-S*9.,0},Sphere);
        Piece(Thumb,Pad,{3.87,-S*2.11,4.58},{2.75,2.4,2.15},{23,0,0},Sphere);
        Line(Thumb,Trim,{1.26,-S*2.83,3.53},{3.64,-S*3.08,4.89},.13);
        for(int J=0;J<8;J++)
            Line(Palm,Alloy,{-7.29+.31*J,S*1.31,-1.45+.36*J},{-7.15+.31*J,S*1.31,-1.26+.36*J},.069);
        Piece(Palm,Piping,{-7.05,S*2.56,-.78},{.2,2.38,.42},{39,0,0});
    }
    Piece(Cabin,Ink,{60,31,-26},{4,15,11});
    for(int I=0;I<6;I++) Piece(Cabin,Trim,{57.95,31,-29.6+I*1.42},{.8,13,.64});
    Piece(Cabin,Alloy,{57.4,31,-26},{.4,3,.41});
    for(int I=0;I<3;I++)
    {
        const double Y=25.5+5*I;
        Piece(Cabin,Pad,{59,Y,-35},{4,4.35,5.6});
        Piece(Cabin,Ice,{56.9,Y,-34},{.14,1.6,.26});
    }
    // A low-resolution rear camera is refreshed only when the driver can see it.
    auto* MirrorBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Espejo.M_Espejo"));
    if(MirrorBase)
    {
        auto* RT=NewObject<UTextureRenderTarget2D>(this);
        RT->InitCustomFormat(512,144,PF_FloatRGBA,true);
        RT->UpdateResourceImmediate(true);
        RearCamera=NewObject<USceneCaptureComponent2D>(this);
        RearCamera->SetupAttachment(GetRootComponent());
        RearCamera->SetRelativeLocationAndRotation({-168,0,122},FRotator(-8,180,0));
        RearCamera->TextureTarget=RT;
        RearCamera->FOVAngle=61;
        RearCamera->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
        RearCamera->bCaptureEveryFrame=false;
        RearCamera->bCaptureOnMovement=false;
        RearCamera->bAlwaysPersistRenderingState=true;
        RearCamera->MaxViewDistanceOverride=12000;
        RearCamera->HiddenActors.Add(this);
        RearCamera->RegisterComponent();
        auto* M=UMaterialInstanceDynamic::Create(MirrorBase,this);
        M->SetTextureParameterValue(TEXT("Trasera"),RT);
        Piece(Cabin,Ink,{57,-29,9},{2,22,6.5});
        Piece(Cabin,Pad,{58,-29,17},{2,2,12});
        auto* GlassPanel=NewObject<UStaticMeshComponent>(this);
        GlassPanel->SetupAttachment(Cabin);
        GlassPanel->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
        GlassPanel->SetMaterial(0,M);
        GlassPanel->SetCastShadow(false);
        GlassPanel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GlassPanel->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXY(FVector(0,-1,0),FVector(0,0,1)).ToQuat(),
            FVector(55.96,-29,9),FVector(.206,.055,1)));
        GlassPanel->RegisterComponent();
    }
    for(double Y:{-37.,33.})
    {
        auto* Blade=Pivot(Cabin,Glass(Y,0));
        Blades.Add(Blade);
        Piece(Blade,Ink,{0,0,19},{1.1,1.45,38});
        Piece(Blade,Pad,{.25,0,36},{1.5,1.25,51});
        Piece(Blade,Alloy,{-.55,0,36},{.13,.19,48});
    }
    Beads=Instances(Cabin,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Gota.M_Gota")),Sphere);
    Beads->SetTranslucentSortPriority(2);
    FRandomStream Rand(1996);
    for(int I=0;I<750;++I)
    {
        Water.Add({Rand.FRandRange(-108,39),Rand.FRandRange(2,64),Rand.FRandRange(0,1)});
        Spots.Add(FTransform::Identity);
    }
    Beads->AddInstances(Spots,false,false,false);
    for(auto* G:Batches) G->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("CABIN_READY dials=%d wipers=%d"),Hands.Num(),Blades.Num());
}

void AKitsune::CockpitTick(float Dt)
{
    MirrorTime+=Dt;
    if(RearCamera && MirrorTime>=1.f/20)
    {
        RearCamera->CaptureSceneDeferred();
        MirrorTime=0;
    }
    float Values[]={RPM/8000.f,FMath::Abs(Speed)*.036f/180.f,Fuel/50.f,.23f+.26f*FMath::Min(1.f,GetWorld()->GetTimeSeconds()/80.f)};
    for(int I=0;I<4;I++) Hands[I]->SetRelativeRotation(FRotator(0,0,(I<2?128:84)*(2*Values[I]-1)));
    const float Accel=FMath::Clamp((Speed-LastSpeed)/FMath::Max(.001f,Dt),-1500.f,800.f);
    HeadPitch=FMath::FInterpTo(HeadPitch,Accel*.00065f,Dt,5);
    Arm->SetRelativeRotation(FRotator(-12+HeadPitch,Steering*2.6,Steering*.75));
    LastSpeed=Speed;
    const bool Wet=bRain && bTokyo && !UnderCover();
    const bool Run=WiperMode==2 || (WiperMode==1 && Wet);
    if(Run || Sweep>0)
    {
        Sweep+=Dt*(WiperMode==2?1.32f:.72f);
        if(Sweep>=1) Sweep=Run?Sweep-1:0;
    }
    const float Angle=.023f+1.45f*(.5f-.5f*FMath::Cos(Sweep*2*PI));
    const FVector Axis=Glass(-FMath::Cos(Angle),FMath::Sin(Angle))-Glass(0,0);
    for(USceneComponent* Blade:Blades) Blade->SetRelativeRotation(FRotationMatrix::MakeFromZ(Axis).Rotator());
    for(int I=0;I<Water.Num();I++)
    {
        auto& Drop=Water[I];
        Drop.Z=FMath::Clamp(Drop.Z+Dt*(Wet?.42:-.48),-1.,1.);
        for(double Y:{-37.,33.})
        {
            const double A=FMath::Atan2(Drop.Y,Y-Drop.X);
            if(A>=FMath::Min(LastSweep,Angle)-.02 && A<=FMath::Max(LastSweep,Angle)+.02 &&
               FMath::Square(Y-Drop.X)+Drop.Y*Drop.Y<3782) Drop.Z=-.05-.12*(I%6);
        }
        const double Radius=FMath::Max(0.,Drop.Z)*(.0017+.00061*(I%11));
        Spots[I].SetLocation(Glass(Drop.X,Drop.Y));
        Spots[I].SetScale3D({Radius*.5,Radius,Radius*1.32});
    }
    LastSweep=Angle;
    Beads->BatchUpdateInstancesTransforms(0,Spots,false,true,true);
}

void AKitsune::DriverTick(float Dt)
{
    WheelTurn=FMath::FInterpTo(WheelTurn,Steering*148.f,Dt,13.f);
    SteeringWheel->SetRelativeRotation(FRotator(0,0,WheelTurn));

    if(DisplayedGear!=Gear)
    {
        ReachStart=CurrentReach;
        LeverStart=Shifter->GetRelativeRotation().RotateVector({0,0,14.6});
        LeverEnd=Gear==0?FVector(0,0,14.6):FVector(Gear>0 && Gear%2?2.9:-2.9,
            Gear<0||Gear==5?2.7:Gear<3?-2.7:0.,14.1);
        ShiftClock=DisplayedGear<-1?1:0;
    }
    ShiftClock=FMath::Min(1.f,ShiftClock+Dt/(Manual?.56f:.67f));
    const double T=ShiftClock;
    CurrentReach=FMath::Lerp(ReachStart,1.f,FMath::SmoothStep(0.f,.31f,ShiftClock))*(1-FMath::SmoothStep(.64f,1.f,ShiftClock));
    // Traverse the H gate laterally only once the lever is in neutral.
    const FVector GateIn(0,LeverStart.Y,14.4),GateOut(0,LeverEnd.Y,14.4);
    FVector Stick=FMath::Lerp(LeverStart,GateIn,FMath::SmoothStep(.30,.425,T));
    Stick=FMath::Lerp(Stick,GateOut,FMath::SmoothStep(.425,.535,T));
    Stick=FMath::Lerp(Stick,LeverEnd,FMath::SmoothStep(.535,.65,T));
    Shifter->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,Stick.GetSafeNormal()));
    const FVector Knob=Shifter->GetRelativeLocation()+Stick;
    const FString Lamp=Stalled?TEXT("START"):RPM>=6750?TEXT("SHIFT"):Manual && Clutch>.65f?TEXT("CLUTCH"):TEXT("");
    if(!ShiftLamp->Text.ToString().Equals(Lamp)) ShiftLamp->SetText(FText::FromString(Lamp));
    for(int I=0;I<2;I++)
    {
        const double S=I?1.:-1.;
        const double Move=I?0.:CurrentReach;
        // Release one hand at a time and re-grip when nearing full lock.
        const double Degrees=FMath::Abs(WheelTurn);
        const bool Rising=S*WheelTurn<0;
        const double Start=Rising?66.:39.;
        const double Slip=FMath::SmoothStep(Start,Start+26,Degrees);
        const double Target=WheelTurn-FMath::Sign(WheelTurn)*Slip*(Rising?100.:92.);
        GripRoll[I]=FMath::FInterpTo(GripRoll[I],float(Target),Dt,20.f);
        const float Sliding=FMath::Min(1.f,float(FMath::Abs(Slip-PreviousSlip[I]))/FMath::Max(.001f,Dt*5));
        GripLift[I]=FMath::FInterpTo(GripLift[I],Sliding,Dt,Sliding>0?20.f:12.f);
        PreviousSlip[I]=float(Slip);
        const double Roll=GripRoll[I];
        const double Lift=GripLift[I]*(1-Move);
        const double Open=FMath::Max(Lift,FMath::Sin(Move*PI));
        const FTransform Column=SteeringWheel->GetAttachParent()->GetRelativeTransform();
        const FVector Grip=Column.TransformPosition(Radial(S*84.+Roll,17.6));
        const FVector P=FMath::Lerp(Grip,Knob,Move)+FVector(-3.4,-1.4,3.3)*FMath::Sin(Move*PI)+FVector(-2,S*2.7,.7)*Lift;
        auto* Hand=Gloves[I].Get();
        Hand->SetRelativeLocationAndRotation(P,FRotator(-6-19*Move+Lift*5,-S*8+Move*20,Roll*.74*(1-Move)-Move*22));
        Thumbs[I]->SetRelativeRotation(FRotator(4+Open*12,-S*(Open*27+Move*12),S*(Move*21-Open*15)));
        for(int J=0;J<4;J++)
        {
            const double Spread=FMath::Clamp(Open*(1.24-.12*J),0.,1.);
            Fingers[I*4+J]->SetRelativeRotation(FRotator((1.5-J)*6*Spread,S*(Spread*27+Move*(8+J)),0));
            Fingertips[I*4+J]->SetRelativeRotation(FRotator(0,S*(Spread*42+Move*13-2*J),0));
        }
        const FVector Wrist=Hand->GetRelativeTransform().TransformPosition({-8.7,S*2.8,-4.7});
        const FVector Shoulder(12,S*16,-25);
        const FVector Elbow=InCabin()?FVector(-3,S*(23+Move*7+Lift*2),-48+P.Z*.13+Move*4):
            FVector(16+Move*6+P.X*.12,S*(21+Lift*2-Move*3),-42+P.Z*.12+Move*3);
        if(!InCabin()) UpperArms[I]->SetRelativeTransform(FTransform(
            FRotationMatrix::MakeFromZ(Elbow-Shoulder).ToQuat(),Shoulder,FVector(1,1,(Elbow-Shoulder).Size())));
        Sleeves[I]->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Wrist-Elbow).ToQuat(),
            Elbow,FVector(1,1,(Wrist-Elbow).Size())));
    }
    if(DisplayedGear!=Gear)
    {
        DisplayedGear=Gear;
        ShiftIndicator->SetText(FText::FromString(Gear<0?TEXT("R"):Gear==0?TEXT("N"):FString::FromInt(Gear)));
    }
}
