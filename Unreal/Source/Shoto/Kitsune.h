#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "RainSynth.h"
#include "StreetLife.h"
#include "Kitsune.generated.h"

struct FStreetCar
{
    TWeakObjectPtr<AActor> Model;
    TWeakObjectPtr<USceneComponent> Rims[4];
    TWeakObjectPtr<class UPointLightComponent> RearGlow;
    double Spin=0;
    bool Braking=false;
    double Distance=0, Velocity=0;
    int Direction=1;
};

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
    bool Manual=false, Stalled=false;
    float Clutch=0;
    FString ShiftHint;
    bool bHUD = true, bBraking = false, bTokyo=false;
    FString Prompt;
    float Fuel=31, Added=0;
    bool bRain=true;
    bool InCabin() const {return View==4;}
    int WiperMode=1;
    FShiftWork Job;
private:
    TArray<FWalker> Walkers;
    bool JobsTest=false;
    float WalkClock=0;
    void Populate();
    void MoveWalkers(float Dt);
    void TestJobs(float Dt,bool& Interact);
    bool Pedal=false, ManualTest=false;
    float HintTime=0, StallTime=0;
    void Hint(const TCHAR* Message);
    void ToggleBox();
    void SelectGear(int32 Next);
    void ManualDrive(float Dt,float Gas,bool Brake);
    void TestManual(float Dt,float& Gas,bool& Brake);
    UPROPERTY() TObjectPtr<USceneComponent> Cabin;
    UPROPERTY() TObjectPtr<USceneComponent> DriverRig;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> UpperArms;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Calipers;
    UPROPERTY() TObjectPtr<USceneComponent> SteeringWheel;
    UPROPERTY() TObjectPtr<USceneComponent> Shifter;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Gloves;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Sleeves;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Fingers;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Fingertips;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Thumbs;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> ShiftLamp;
    float GripRoll[2]={0,0};
    float GripLift[2]={0,0};
    float PreviousSlip[2]={0,0};
    float ReachStart=0, CurrentReach=0;
    float ShiftClock=1;
    FVector LeverStart=FVector::ZeroVector;
    FVector LeverEnd=FVector::ZeroVector;
    void DriverTick(float Dt);
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Hands;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Blades;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> ShiftIndicator;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Beads;
    UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> RearCamera;
    float MirrorTime=0;
    TArray<FVector> Water;
    TArray<FTransform> Spots;
    float Sweep=0, LastSweep=0, WheelTurn=0, LastSpeed=0, HeadPitch=0;
    bool bCabinTest=false;
    int SavedView=0;
    int DisplayedGear=INDEX_NONE-1;
    void MakeCabin();
    void CockpitTick(float Dt);
    void SetView(int Index);
    TArray<FStreetCar> Traffic;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Drops;
    TArray<FVector> Seeds;
    TArray<FTransform> Streaks;
    float WeatherTime=0;
    bool bServiceTest=false;
    void DressCity();
    void UpdateStreet(float Dt);
    void Service(float Dt,bool Request);
    UPROPERTY() TObjectPtr<class USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USceneComponent> Body;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> Tail;
    UPROPERTY() TArray<TObjectPtr<class USpotLightComponent>> Head;
    void ApplyPaint();
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Lacquer;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Projectors;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> StopRings;
    UPROPERTY() TObjectPtr<class UAudioComponent> Motor;
    UPROPERTY() TObjectPtr<class USoundWaveProcedural> Wave;
    float Phase=0, AudioRPM=900, Volume=0;
    bool bMuted=false;
    FRainSynth WeatherAudio;
    bool UnderCover() const;
    void CheckRainSound();
    void MixEngine(float Load);
    float WheelAngle = 0, TestTime = 0;
    bool bTest = false, bLights = true;
    bool bTour=false, bRingDone=false, bCrossShot=false;
    int32 Section=1;
    int32 Crossing=INDEX_NONE, LastSection=INDEX_NONE;
    float TourTime=0;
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
