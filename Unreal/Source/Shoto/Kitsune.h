#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Kitsune.generated.h"

UCLASS()
class SHOTO_API AShotoGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShotoGameMode();
};

UCLASS()
class SHOTO_API AKitsune : public APawn
{
    GENERATED_BODY()
public:
    AKitsune();
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;
    float Speed = 0, Steering = 0, RPM = 900;
    int32 Gear = 0;
    bool bHUD = true, bBraking = false;
    FString Prompt;
private:
    UPROPERTY() TObjectPtr<class USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USceneComponent> Body;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> Tail;
    UPROPERTY() TArray<TObjectPtr<class USpotLightComponent>> Head;
    UPROPERTY() TObjectPtr<class UAudioComponent> Motor;
    UPROPERTY() TObjectPtr<class USoundWaveProcedural> Wave;
    float Phase=0, AudioRPM=900, Volume=0;
    bool bMuted=false;
    void MixEngine(float Load);
    float WheelAngle = 0, TestTime = 0;
    bool bTest = false, bLights = true;
    int32 View = 0;
    void Park();
    void Drive(float Dt, float Throttle, float Turn, bool Handbrake);
};

UCLASS()
class SHOTO_API AShotoHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawHUD() override;
};
