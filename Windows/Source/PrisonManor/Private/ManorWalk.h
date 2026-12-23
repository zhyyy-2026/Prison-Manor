#pragma once

#include "CoreMinimal.h"

class APawn;
class FManorDoors;

// Apply after the default pawn's movement. Feet track the actual stair surface
// while the view converges smoothly to standing height.
class FManorWalk
{
public:
    void Tick(APawn* Pawn, const FManorDoors& Doors, bool bFlying, bool bSprint, float Dt, double Now);
    void Reset();
    bool HasFloor() const { return bGrounded; }

private:
    FVector Feet = FVector::ZeroVector;
    double EyeZ = 0.;
    double NextSurfaceCheck = 0.;
    bool bGrounded = false;
};
