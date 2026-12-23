#pragma once

#include "CoreMinimal.h"

class AStaticMeshActor;

// One instance per persistent manor map. Register the tagged actors before Initialize.
class FManorDoors
{
public:
    void Register(AStaticMeshActor* Actor);
    bool Initialize();
    int32 Count() const { return Doors.Num(); }
    void Advance(const FVector& Position, const FVector& Velocity, float Dt);
    bool Blocks(double X, double Y, double TX, double TY, double Floor) const;
    bool SelfTest();

private:
    struct FLeaf
    {
        TWeakObjectPtr<AStaticMeshActor> Actor;
        FVector ClosedLocation = FVector::ZeroVector;
        FRotator ClosedRotation = FRotator::ZeroRotator;
        FVector Pivot = FVector::ZeroVector;

        void Bind(AStaticMeshActor* Mesh, const FVector& Offset);
        void Pose(double Swing) const;
    };

    struct FDoor
    {
        FLeaf Main;
        FLeaf Mate;
        FVector Sill = FVector::ZeroVector;
        double Height = 0.;
        double NormalLimit = 0.;
        double LateralLimit = 0.;
        double Travel = 0.;
        double Direction = 1.;
        bool bAlongY = false;
        bool bPaired = false;
        bool bLocked = false;
        bool bOpen = false;

        void Advance(const FVector& Position, const FVector& Velocity, double Dt);
    };

    TMap<FName, TWeakObjectPtr<AStaticMeshActor>> Tagged;
    TArray<FDoor> Doors;
    TWeakObjectPtr<AStaticMeshActor> Shelf;
    TWeakObjectPtr<AStaticMeshActor> Hatch;
    TWeakObjectPtr<AStaticMeshActor> Panel;
    double WaterTravel = 0.;
    bool bWaterOpen = false;

    void AdvanceWater(const FVector& Position, double Dt);
};
