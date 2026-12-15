#include "Tokyo.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/RectLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void Tokyo::BuildWorkshop(USceneComponent* Root,UMaterialInterface** Mats,TArray<FTransform>* Blocks)
{
    auto* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shoto/Acabados/M_Esmalte.M_Esmalte"));
    auto Paint=[&](int Slot,FLinearColor Color){
        auto* M=UMaterialInstanceDynamic::Create(Enamel,Root);
        M->SetVectorParameterValue(TEXT("Tono"),Color);
        Mats[Slot]=M;
    };
    Paint(15,{.035f,.071f,.062f});
    Paint(16,{.34f,.023f,.014f});
    Paint(17,{.102f,.124f,.117f});
    Paint(18,{.016f,.017f,.019f});
    Paint(19,{.48f,.51f,.53f});
    auto Box=[&](int M,double X,double Y,double Z,double L,double W,double H,double Yaw=0.){
        Blocks[M].Emplace(FRotator(0,Yaw,0),Workshop+FVector(X,Y,Z),FVector(L,W,H)/100);
    };
    auto Tube=[&](double X,double Y,double H,double Yaw,float Power,FLinearColor Tint){
        Box(18,X,Y,H+5,326,28,8,Yaw);
        for(int S:{-1,1}) Box(8,X-S*6*FMath::Sin(FMath::DegreesToRadians(Yaw)),Y+S*6*FMath::Cos(FMath::DegreesToRadians(Yaw)),H,314,6,4,Yaw);
        auto* L=NewObject<URectLightComponent>(Root->GetOwner());
        L->SetupAttachment(Root);
        L->SetMobility(EComponentMobility::Movable);
        L->SetRelativeLocationAndRotation(Workshop+FVector(X,Y,H-6),FRotator(-90,Yaw+90,0));
        L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetSourceWidth(313);
        L->SetSourceHeight(16);
        L->SetIntensity(Power);
        L->SetLightColor(Tint);
        L->SetAttenuationRadius(862);
        L->SetMaxDrawDistance(3500);
        L->SetCastShadows(true);
        L->RegisterComponent();
    };
    // Dry jointed floor, threshold and open approach.
    Box(3,0,977,-9,1760,310,17);
    Box(18,0,0,-10,1520,1650,19);
    for(int X=-3;X<=3;X++)
        for(int Y=-3;Y<=3;Y++)
            Box(17,X*214,Y*234,-4,213,233,8);
    Box(19,0,812,1,966,22,2);
    Box(0,0,-818,250,1520,32,500);
    Box(0,0,0,490,1540,1680,39);
    Box(0,0,817,424,1590,45,154);
    Box(15,0,844,422,1310,19,139);
    Graphic(Root,TEXT("Garage"),Workshop+FVector(0,855,422),90,780,126);
    Graphic(Root,TEXT("Garage"),Workshop+FVector(0,-789,276),90,257,57);
    for(int X=-15;X<=15;X++) Box(17,X*49,-798,227,4,6,454);
    for(int S:{-1,1})
    {
        Box(0,S*770,0,250,36,1650,500);
        Box(7,S*1280,0,416,1030,1650,832);
        Box(9,S*1280,833,168,874,18,327);
        Box(15,S*615,814,180,275,40,360);
        Box(16,S*483,836,184,19,8,337);
        Box(18,S*477,831,63,42,27,126);
        for(int K=0;K<4;K++) Box(4,S*477,846,18+K*28,43,4,14);
        Box(4,S*160,0,1,6,613,.8);
        for(int End:{-1,1}) Box(4,S*131,End*304,1,62,6,.8);
        Box(15,S*732,0,79,28,1600,158);
        for(int J=-5;J<=5;J++)
        {
            Box(17,S*747,J*145,308,12,131,287);
            Box(18,S*733,J*145,314,10,9,296);
        }
        for(int J=-2;J<=2;J++)
        {
            Box(18,0,J*336,454,1510,14,29);
            Box(18,S*722,J*336,224,21,21,448);
            Box(19,S*690,J*336,124,9,17,247);
        }
        Tube(S*172,-38,420,90,103,{.79f,1,.93f});
        Tube(S*539,313,397,0,64,{.67f,.8f,1});
        // Bench, tool chests, spare parts and a slotted backboard.
        Box(18,S*401,-734,51,530,110,102);
        Box(19,S*401,-728,104,542,121,6);
        Box(15,S*405,-785,178,521,12,132);
        for(int J=-2;J<=2;J++)
        {
            const double X=S*402+J*101;
            Box(J%2?15:16,X,-674,52,97,11,93);
            for(int K=0;K<5;K++) Box(19,X,-666,24+K*17,83,5,3);
            for(int K=0;K<4;K++)
            {
                double H=20+(K+J+4)%4*9;
                Box(19,X+K*16,-773,216-H*.5,4,6,H);
                Box(18,X+K*16,-772,216,9,6,9);
                Box(K==0?16:18,X+K*16,-772,216-H,7,8,15);
            }
            Box(17,X,-751,318,97,81,102);
            Box(18,X+37,-708,296,4,5,35);
        }
        Tube(S*415,-618,252,0,30,{1,.68f,.36f});
        Box(16,S*590,72,50,90,176,92);
        Box(18,S*590,72,100,99,184,9);
        for(int K=0;K<6;K++) Box(19,S*542,72,16+K*14,7,156,3);
        for(int K=0;K<4;K++)
        {
            Box(K%2?15:16,S*590,23+K*29,121,17,22,35);
            Box(18,S*590,23+K*29,141,9,10,5);
        }
    }
    auto* Stack=NewObject<UInstancedStaticMeshComponent>(Root->GetOwner());
    Stack->SetupAttachment(Root);
    Stack->SetMobility(EComponentMobility::Static);
    Stack->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    Stack->SetMaterial(0,Mats[18]);
    Stack->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for(int J=0;J<3;J++)
        for(int K=0;K<3+J;K++)
            for(int Rib=-2;Rib<=2;Rib++)
                Stack->AddInstance(FTransform(FRotator::ZeroRotator,Workshop+FVector(-640+J*72,-449,13+K*24+Rib*4.6),FVector(.665-.012*FMath::Abs(Rib),.665-.012*FMath::Abs(Rib),.043)));
    Stack->RegisterComponent();
}
