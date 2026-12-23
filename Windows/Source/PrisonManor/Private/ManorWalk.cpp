#include "ManorWalk.h"

#include "ManorDoors.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/Pawn.h"

namespace ManorFooting
{
    constexpr double EyeHeight = 154.;

    // A shallow joint between flagstones can lower a single floor ray. Only
    // bridge it if points on opposite sides agree, so stairs still descend.
    static double SupportedFloor(const UWorld& World, const FCollisionQueryParams& Query,
                                 const FVector& Contact, double PreviousZ, bool bReset)
    {
        for (double Dy : {2.4, -2.4})
        {
            double FirstZ = 0.;
            for (double Sign : {-1., 1.})
            {
                const FVector Point = Contact + FVector(Sign * 2.4, Sign * Dy, 0.);
                FHitResult Hit;
                if (!World.LineTraceSingleByChannel(Hit, Point + FVector(0., 0., 3.3),
                                                    Point + FVector(0., 0., .11), ECC_Visibility, Query))
                {
                    break;
                }
                const double Z = Hit.ImpactPoint.Z;
                if (Z - Contact.Z > 3.2 || (!bReset && FMath::Abs(PreviousZ - Z) > .5)) break;
                if (Sign > 0. && FMath::Abs(Z - FirstZ) <= .45)
                {
                    return bReset ? (Z + FirstZ) * .5 : PreviousZ;
                }
                FirstZ = Z;
            }
        }
        return Contact.Z;
    }

    static bool Step(const UWorld& World, const FCollisionQueryParams& Query, FVector& Feet,
                     FVector2D Delta, bool bReset)
    {
        // At most one slide retry. Both attempts must have a valid floor and
        // a clear body sweep, even at a corner or on an uneven landing.
        for (int32 Attempt = 0; Attempt < 2; ++Attempt)
        {
            FVector Target(Feet.X + Delta.X, Feet.Y + Delta.Y, Feet.Z);
            FHitResult Ground;
            if (!World.LineTraceSingleByChannel(Ground, Target + FVector(0., 0., bReset ? 56. : 25.8),
                                                Target - FVector(0., 0., bReset ? 210. : 48.),
                                                ECC_Visibility, Query))
            {
                return false;
            }
            Target.Z = Ground.ImpactPoint.Z;
            const double Drop = Feet.Z - Target.Z;
            if (bReset || (Drop > .20 && Drop <= 3.2))
            {
                Target.Z = SupportedFloor(World, Query, Target, Feet.Z, bReset);
            }
            if (bReset || FMath::Abs(Delta.X) + FMath::Abs(Delta.Y) <= .001)
            {
                Feet = Target;
                return true;
            }

            const double Middle = FMath::Max(Feet.Z, Target.Z) + 95.;
            FHitResult Wall;
            if (!World.SweepSingleByChannel(Wall, FVector(Feet.X, Feet.Y, Middle),
                                            FVector(Target.X, Target.Y, Middle), FQuat::Identity,
                                            ECC_Visibility, FCollisionShape::MakeCapsule(30.f, 71.f), Query))
            {
                Feet = Target;
                return true;
            }
            if (Attempt != 0) return false;

            // Use the normal facing the swept capsule, not a triangle's face
            // normal. Never divert a head-on push sideways at a mesh seam.
            const FVector2D Normal(Wall.Normal.X, Wall.Normal.Y);
            const double NormalSq = Normal.SizeSquared();
            if (NormalSq < .80) return false;
            const double Into = FVector2D::DotProduct(Delta, Normal) / NormalSq;
            const FVector2D Slide = Delta - Normal * Into;
            if (Into >= 0. || Slide.SizeSquared() < .25 * Delta.SizeSquared()) return false;
            Delta = Slide;
        }
        return false;
    }
}

void FManorWalk::Reset()
{
    bGrounded = false;
    NextSurfaceCheck = 0.;
}

void FManorWalk::Tick(APawn* Pawn, const FManorDoors& Doors, bool bFlying, bool bSprint, float Dt, double Now)
{
    using namespace ManorFooting;
    UFloatingPawnMovement* Movement = IsValid(Pawn) ? Cast<UFloatingPawnMovement>(Pawn->GetMovementComponent()) : nullptr;
    if (!IsValid(Movement) || !Pawn->GetWorld())
    {
        Reset();
        return;
    }

    Movement->MaxSpeed = bSprint ? 476.f : 265.f;
    Movement->Acceleration = 1600.f;
    Movement->Deceleration = 2100.f;
    if (bFlying)
    {
        if (Movement->bConstrainToPlane) Movement->SetPlaneConstraintEnabled(false);
        Reset();
        return;
    }
    if (!Movement->bConstrainToPlane || Movement->GetPlaneConstraintNormal() != FVector::UpVector)
    {
        Movement->SetPlaneConstraintNormal(FVector::UpVector);
        Movement->SetPlaneConstraintEnabled(true);
    }

    const FVector Position = Pawn->GetActorLocation();
    const FVector2D Delta(Position.X - Feet.X, Position.Y - Feet.Y);
    const double Travel = Delta.Size();
    const bool bReset = !bGrounded || Travel > 300. || FMath::Abs(EyeZ - Position.Z) > 60.;
    if (!bReset && Travel == 0. && Position.Z == EyeZ &&
        FMath::Abs(EyeZ - Feet.Z - EyeHeight) < .1 && Now < NextSurfaceCheck)
    {
        return;
    }

    const UWorld& World = *Pawn->GetWorld();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ManorWalk), true, Pawn);
    if (bReset)
    {
        Feet = Position - FVector(0., 0., EyeHeight);
        bGrounded = Step(World, Query, Feet, FVector2D::ZeroVector, true);
        if (!bGrounded) return;
    }
    else
    {
        // Subdivide slow frames so a sprint cannot skip steps or pass through
        // furniture. Keep the hatch lip blocked until the passage clears.
        const int32 Count = FMath::Max(1, FMath::CeilToInt32(Travel / 18.));
        const FVector2D Stride = Delta / double(Count);
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const bool bBlocked = Doors.Blocks(Feet.X, Feet.Y, Feet.X + Stride.X, Feet.Y + Stride.Y, Feet.Z);
            if (bBlocked || !Step(World, Query, Feet, Stride, false))
            {
                if (bBlocked || Travel > .001) Movement->StopMovementImmediately();
                break;
            }
        }
    }
    NextSurfaceCheck = Now + .12;
    const double Goal = Feet.Z + EyeHeight;
    if (bReset) EyeZ = Goal;
    else if (FMath::Abs(EyeZ - Goal) > .09)
    {
        EyeZ = Goal + (EyeZ - Goal) * FMath::Exp(-17. * Dt);
        if (FMath::Abs(EyeZ - Goal) <= .09) EyeZ = Goal;
    }

    const FVector Eye(Feet.X, Feet.Y, EyeZ);
    if (Position != Eye) Pawn->SetActorLocation(Eye, false, nullptr, ETeleportType::TeleportPhysics);
}
