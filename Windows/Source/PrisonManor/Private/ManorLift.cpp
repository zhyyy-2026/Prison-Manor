#include "ManorLift.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace ManorLiftDetail
{
    // Coordinates in UE centimetres. B2 faces east, B1 faces south.
    const FVector Pads[] = {{1426.1, -3400., -263.1}, {1466., -3400., -826.3}};
    const FVector Landings[] = {{1365., -3516.8, -261.1}, {1593.6, -3400., -827.6}};
    const FVector Vents[] = {{2682., -3780., -515.}, {3308., -3762.5, -699.}};
    const FVector Exits[] = {{2682., -3615., -684.5}, {3308., -3632.5, -684.5}};
    constexpr double FallSeconds = .91;
    constexpr const TCHAR* WheelNames[] = {
        TEXT("Crank"), TEXT("UpperLeft"), TEXT("LowerLeft"), TEXT("Crown"), TEXT("Return"),
        TEXT("Idler"), TEXT("RodA"), TEXT("RodB"), TEXT("Needle")
    };
    constexpr double Ratios[] = {1., -.8, -6./7., -20./27., -.625, 10./9.};

    double Ease(double T)
    {
        return T * T * (3. - 2. * T);
    }

    FRotator Rotation(int32 Level, double Degrees)
    {
        return Level == 0 ? FRotator(-Degrees, 0., 0.) : FRotator(0., 0., Degrees);
    }

    double Rocker(double Angle, bool bRodA)
    {
        const double A = FMath::DegreesToRadians(Angle - 32.);
        const double Rest = FMath::DegreesToRadians(-32.);
        const double X = bRodA ? .6275332341796729 : .6929626541163671;
        const double Z = bRodA ? -.586 : .451;
        return FMath::RadiansToDegrees(
            FMath::Atan2(Z + .078 * FMath::Sin(A), X + .078 * FMath::Cos(A))
          - FMath::Atan2(Z + .078 * FMath::Sin(Rest), X + .078 * FMath::Cos(Rest)));
    }

    void Fade(APlayerController* PC, bool bDark)
    {
        if (PC && PC->PlayerCameraManager)
        {
            PC->PlayerCameraManager->StartCameraFade(bDark ? 0.f : 1.f, bDark ? 1.f : 0.f,
                bDark ? .18f : .26f, FLinearColor::Black, false, bDark);
        }
    }

    void Hold(APawn* Pawn, const FVector& Position)
    {
        if (UPawnMovementComponent* Move = Pawn->GetMovementComponent())
        {
            Move->StopMovementImmediately();
        }
        Pawn->SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
    }
}

void FManorLift::Register(AStaticMeshActor* Actor)
{
    using namespace ManorLiftDetail;
    UStaticMeshComponent* Component = Actor ? Actor->GetStaticMeshComponent() : nullptr;
    const UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
    if (!Mesh) return;

    FString Key = Mesh->GetName();
    if (Key == TEXT("SM_Relay_Cover") || Key == TEXT("SM_Relief_520") || Key == TEXT("SM_Seam_520"))
    {
        Cover = Actor;
        return;
    }
    if (Key == TEXT("SM_Cog_504")) Stations[0].Leaves[0] = Actor;
    else if (Key == TEXT("SM_Cog_505")) Stations[0].Leaves[1] = Actor;
    else if (Key == TEXT("SM_Cog_506") || Key == TEXT("SM_Relief_506")) Stations[1].Leaves[0] = Actor;
    else if (Key == TEXT("SM_Cog_507") || Key == TEXT("SM_Relief_507")) Stations[1].Leaves[1] = Actor;
    else if (Key.RemoveFromStart(TEXT("SM_Escapement_")))
    {
        if (Key.Len() < 3 || Key[1] != '_' || (Key[0] != 'A' && Key[0] != 'B')) return;
        FStation& Station = Stations[Key[0] == 'B' ? 1 : 0];
        const FString Part = Key.Mid(2);
        // LA1...RD4 are diagonal braces. LS1...RS4 are the sliding axles.
        if (Part.Len() == 3 && (Part[0] == 'L' || Part[0] == 'R') && Part[2] >= '1' && Part[2] <= '4')
        {
            const int32 Index = Part[1] == 'S' ? 0 : Part[1] - 'A' + 1;
            if (Index >= 0 && Index < 5)
            {
                Station.Bars[Part[0] == 'R' ? 1 : 0][Part[2] - '1'][Index] = Actor;
            }
            return;
        }
        for (int32 I = 0; I < UE_ARRAY_COUNT(WheelNames); ++I)
        {
            if (Part == WheelNames[I])
            {
                Station.Wheels[I] = Actor;
                return;
            }
        }
    }
}

bool FManorLift::IsReady() const
{
    if (!Cover.IsValid()) return false;
    for (const FStation& Station : Stations)
    {
        for (const FPart& Leaf : Station.Leaves) if (!Leaf.IsValid()) return false;
        for (const FPart& Wheel : Station.Wheels) if (!Wheel.IsValid()) return false;
        for (const auto& Side : Station.Bars)
            for (const auto& Bay : Side)
                for (const FPart& Bar : Bay) if (!Bar.IsValid()) return false;
    }
    return true;
}

bool FManorLift::IsBusy() const
{
    return RideFrom != INDEX_NONE || DuctExit != INDEX_NONE;
}

void FManorLift::DrawGate(int32 Level)
{
    using namespace ManorLiftDetail;
    FStation& Station = Stations[Level];
    const FVector& Origin = Landings[Level];
    const double Open = Ease(Station.Opening);
    // Each brace retains its hole-to-hole length as the scissor gate folds.
    constexpr double Closed = (127.15 - 2.125) * .25;
    constexpr double Rise = 31.4;
    const double Pitch = FMath::Lerp(Closed, 3.75, Open);
    const double Height = FMath::Sqrt(Rise * Rise + (Closed - Pitch) * (Closed + Pitch));
    const double Rake = FMath::RadiansToDegrees(FMath::Atan2(Height, Pitch) - FMath::Atan2(Rise, Closed));
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const double Sign = Side == 0 ? -1. : 1.;
        if (AStaticMeshActor* Leaf = Station.Leaves[Side].Get())
        {
            const double Pivot = (Level ? Origin.Y : Origin.X) - Sign * 130.;
            const double Scale = 1. - .997 * Open;
            const double Offset = Pivot * (1. - Scale);
            Leaf->SetActorScale3D(Level ? FVector(1., Scale, 1.) : FVector(Scale, 1., 1.));
            Leaf->SetActorLocation(Level ? FVector(0., Offset, 0.) : FVector(Offset, 0., 0.),
                                   false, nullptr, ETeleportType::TeleportPhysics);
            Leaf->SetActorHiddenInGame(Station.Opening == 1.);
            Leaf->SetActorEnableCollision(Station.Opening < 1.);
        }
        for (int32 Bay = 0; Bay < 4; ++Bay)
        {
            for (int32 Kind = 0; Kind < 5; ++Kind)
            {
                AStaticMeshActor* Bar = Station.Bars[Side][Bay][Kind].Get();
                if (!Bar) continue;
                const bool bAxle = Kind == 0;
                const bool bRising = Kind == 1 || Kind == 3;
                const double X = Sign * (127.15 - (Bay + (bAxle ? 1. : .5)) * Pitch + (Level ? 20.8 * Open : 0.));
                const double Y = bAxle ? -3.6 : (bRising ? -2.5 : -1.4);
                const double Z = bAxle ? 101.2 : (Kind <= 2 ? 153.5 : 49.5);
                const double Angle = bAxle ? 0. : (bRising ? Rake : -Rake);
                const FVector Delta = Level ? FVector(-Y, -X, Z) : FVector(-X, Y, Z);
                Bar->SetActorLocationAndRotation(Origin + Delta, Rotation(Level, Angle),
                                                 false, nullptr, ETeleportType::TeleportPhysics);
            }
        }
    }
}

void FManorLift::RotateMechanism(double Angle, double Needle)
{
    using namespace ManorLiftDetail;
    Phase = Angle;
    for (int32 Level = 0; Level < 2; ++Level)
    {
        for (int32 I = 0; I < UE_ARRAY_COUNT(WheelNames); ++I)
        {
            if (AStaticMeshActor* Wheel = Stations[Level].Wheels[I].Get())
            {
                const double Degrees = I < UE_ARRAY_COUNT(Ratios) ? Ratios[I] * Angle
                                      : (I == 8 ? Needle : Rocker(Angle, I == 6));
                Wheel->SetActorRotation(Rotation(Level, Degrees), ETeleportType::TeleportPhysics);
            }
        }
    }
}

void FManorLift::Advance(UWorld* World, const FVector& Position, float Dt)
{
    using namespace ManorLiftDetail;
    if (!World || Dt <= 0.f) return;
    for (int32 Level = 0; Level < 2; ++Level)
    {
        FStation& Station = Stations[Level];
        const FVector Delta = Position - Landings[Level];
        const double Lateral = Level ? Delta.Y : Delta.X;
        const double Outside = Level ? Delta.X : -Delta.Y;
        const double Margin = Station.Opening > 0. ? 25. : 0.;
        const bool bNear = !bHoldGates && Delta.Z > -15. && Delta.Z < 280.
            && FMath::Abs(Lateral) < 165. + Margin && Outside > -245. && Outside <= 220. + Margin;
        const double Next = FMath::Clamp(Station.Opening + (bNear ? Dt / .36 : -Dt / .48), 0., 1.);
        if (Next != Station.Opening)
        {
            Station.Opening = Next;
            DrawGate(Level);
        }
    }
    if (DropStart >= 0. && Fall < 1.) DropCover(Fall + Dt / FallSeconds);
}

void FManorLift::DropCover(double Progress)
{
    using namespace ManorLiftDetail;
    AStaticMeshActor* Grille = Cover.Get();
    if (!Grille || Progress <= Fall) return;
    Grille->SetActorEnableCollision(false);
    Fall = FMath::Min(1., Progress);
    const double U = FMath::Min(1., Fall / .79);
    const double Bounce = FMath::Max(0., (Fall - .79) / .21);
    const double Rise = 4. * Bounce * (1. - Bounce);
    const double Roll = -48. * Ease(U) - 3. * Rise;
    const double C = FMath::Cos(FMath::DegreesToRadians(Roll));
    const double S = FMath::Sin(FMath::DegreesToRadians(Roll));
    // The grille's origin is offset from the vent. Rotate around its latch.
    const double Y = Vents[0].Y, Z = Vents[0].Z;
    const FVector Position(-16.5 * Ease(U), Y + 90. * Ease(U) - (Y * C + Z * S),
                           Z - 302.28 * U * U + 4. * Rise - (Z * C - Y * S));
    Grille->SetActorLocationAndRotation(Position, FRotator(0., 0., Roll),
                                        false, nullptr, ETeleportType::TeleportPhysics);
}

void FManorLift::TickRide(APawn* Pawn, APlayerController* PC, double Now, bool& bResetStanding)
{
    using namespace ManorLiftDetail;
    const double T = Now - StartedAt;
    bHoldGates = T < 1.69;
    const double U = FMath::Clamp((T - .105) / 1.825, 0., 1.);
    constexpr double Ramp = .215;
    // Integrate a trapezoidal speed profile for the three-and-a-half turns.
    const double Distance = (U < Ramp ? .5 * U * U / Ramp
        : U > 1. - Ramp ? 1. - Ramp - .5 * (1. - U) * (1. - U) / Ramp
        : U - .5 * Ramp) / (1. - Ramp);
    const double Pulse = FMath::Max(0., FMath::Sin(UE_DOUBLE_PI * U));
    const double Needle = -94. * FMath::Pow(Pulse, .84) + 2.1 * FMath::Sin(31. * U) * Pulse;
    RotateMechanism(StartAngle + (RideFrom == 0 ? 1260. : -1260.) * Distance, Needle);

    if (!bArrived && !bFadingOut && T >= .93)
    {
        Fade(PC, true);
        bFadingOut = true;
    }
    if (!bArrived && T >= 1.145)
    {
        const double Height = FMath::Clamp(RidePosition.Z - Pads[RideFrom].Z, 95., 168.);
        RidePosition = Pads[1 - RideFrom] + FVector(0., 0., Height);
        bArrived = true;
        bResetStanding = true;
        PC->SetControlRotation(FRotator(0., RideFrom == 0 ? 0. : -90., 0.));
        Fade(PC, false);
        bFadingOut = false;
    }
    if (T < 1.94 || bResetStanding) Hold(Pawn, RidePosition);
    if (T >= 2.18) RideFrom = INDEX_NONE;
}

void FManorLift::Interact(APawn* Pawn, APlayerController* PC, bool bPressed, double Now,
                          FString& Hint, bool& bResetStanding)
{
    using namespace ManorLiftDetail;
    if (!Pawn || !PC) return;
    if (RideFrom != INDEX_NONE)
    {
        TickRide(Pawn, PC, Now, bResetStanding);
        return;
    }
    const FVector P = Pawn->GetActorLocation();
    if (DuctExit != INDEX_NONE)
    {
        if (Now >= DuctExitAt)
        {
            Hold(Pawn, Exits[DuctExit]);
            PC->SetControlRotation(FRotator(0., 90., 0.));
            bResetStanding = true;
            DuctExit = INDEX_NONE;
            Fade(PC, false);
            bFadingOut = false;
        }
        else
        {
            Hold(Pawn, P);
        }
        return;
    }

    for (int32 Level = 0; Level < 2; ++Level)
    {
        const FVector Offset = P - Pads[Level];
        if (Offset.SizeSquared2D() > 83. * 83. || Offset.Z <= 65. || Offset.Z >= 215.) continue;
        if (Now < NextRideAt) return;
        if (!bPressed)
        {
            Hint = Level == 0 ? TEXT("[E]  B2") : TEXT("[E]  B1  /  Water lodge");
            return;
        }
        RideFrom = Level;
        RidePosition = P;
        StartAngle = Phase;
        StartedAt = Now;
        NextRideAt = Now + 2.34;
        bHoldGates = true;
        bArrived = false;
        if (USoundBase* Cue = LoadObject<USoundBase>(nullptr,
            TEXT("/Game/Manor/Surfaces/A_Escapement_Lift.A_Escapement_Lift")))
        {
            RideSound = UGameplayStatics::SpawnSound2D(Pawn, Cue, .55f);
        }
        return;
    }

    int32 Side = INDEX_NONE;
    if (P.Z > -804. && P.Z < -462. && Cover.IsValid())
    {
        for (int32 I = 0; I < 2; ++I)
        {
            const FVector Delta = P - Vents[I];
            if (FMath::Abs(Delta.X) <= 90. && Delta.Y >= 0. && Delta.Y <= 200.)
            {
                Side = I;
                break;
            }
        }
    }
    if (Side == INDEX_NONE || (Side == 1 && Fall < 1.))
    {
        bQueued = false;
        return;
    }
    if (DropStart >= 0. && Fall < 1.)
    {
        DropCover((Now - DropStart) / FallSeconds);
        if (Fall < 1.)
        {
            bQueued |= bPressed;
            return;
        }
    }
    if (!bPressed && !bQueued)
    {
        Hint = Fall < 1. ? TEXT("[E]  Remove vent cover")
             : Side == 0 ? TEXT("[E]  Enter freezer through duct")
                         : TEXT("[E]  Return to control room");
        return;
    }
    bQueued = false;
    if (Fall < 1.)
    {
        DropStart = Now;
        return;
    }
    Hold(Pawn, P);
    DuctExit = 1 - Side;
    DuctExitAt = Now + .18;
    Fade(PC, true);
    bFadingOut = true;
}

void FManorLift::Cancel(APawn* Pawn)
{
    if (bFadingOut && Pawn)
    {
        ManorLiftDetail::Fade(Cast<APlayerController>(Pawn->GetController()), false);
    }
    if (UAudioComponent* Sound = RideSound.Get()) Sound->Stop();
    if (RideFrom != INDEX_NONE) RotateMechanism(Phase, 0.);
    RideFrom = INDEX_NONE;
    DuctExit = INDEX_NONE;
    bHoldGates = false;
    bFadingOut = false;
    bQueued = false;
    bArrived = false;
}
