#pragma once

#include "CoreMinimal.h"

class APawn;
class APlayerController;
class AStaticMeshActor;
class UAudioComponent;
class UWorld;

/** One instance per game world. Mesh names and asset paths survive cooking. */
class FManorLift
{
public:
    void Register(AStaticMeshActor* Actor);
    bool IsReady() const;
    bool IsBusy() const;
    void Advance(UWorld* World, const FVector& Position, float Dt);
    void Interact(APawn* Pawn, APlayerController* PC, bool bPressed, double Now,
                  FString& Hint, bool& bResetStanding);
    void Cancel(APawn* Pawn);

private:
    using FPart = TWeakObjectPtr<AStaticMeshActor>;
    struct FStation
    {
        FPart Leaves[2];        // Collision proxies authored around the world origin
        FPart Bars[2][4][5];    // Two sides, four bays, one axle and four braces
        FPart Wheels[9];
        double Opening = 0.0;
    };
    FStation Stations[2];

    void DrawGate(int32 Level);
    void RotateMechanism(double Angle, double Needle);
    void TickRide(APawn* Pawn, APlayerController* PC, double Now, bool& bResetStanding);
    void DropCover(double Progress);

    TWeakObjectPtr<UAudioComponent> RideSound;
    int32 RideFrom = INDEX_NONE;
    double StartedAt = 0.0;
    double StartAngle = 0.0;
    double Phase = 0.0;
    double NextRideAt = 0.0;
    FVector RidePosition = FVector::ZeroVector;
    bool bHoldGates = false;
    bool bFadingOut = false;
    bool bArrived = false;

    FPart Cover;
    double DropStart = -1.0;
    double Fall = 0.0;
    bool bQueued = false;
    int32 DuctExit = INDEX_NONE;
    double DuctExitAt = 0.0;
};
