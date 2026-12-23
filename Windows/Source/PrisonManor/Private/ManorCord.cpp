#include "ManorCord.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace ManorCord
{
    // Index 0 is the shower room, index 1 is the furnace. Both handles face -Y.
    const FVector Covers[] = {{-1878.8, -745.3, 153.1}, {-1310.7, 391.9, -294.2}};
    const FVector Eyes[] = {{-1878.8, -730.0, 153.1}, {-1310.7, 443.0, -294.2}};
    const FVector Exits[] = {{-1878.8, -877.0, 171.9}, {-1310.7, 269.0, -206.6}};
    constexpr double ShaftTop = -5000.0;
    constexpr double ShaftLength = 640.0;
    constexpr double UnsealDuration = 0.64;

    static FVector BackLocation(int32 Side)
    {
        return FVector(0.0, -85.0, ShaftTop - ShaftLength * Side);
    }

    static double Ease(double T)
    {
        const double U = FMath::Clamp(T, 0.0, 1.0);
        return U * U * (3.0 - 2.0 * U);
    }

    static int32 Aim(const FVector& Position, const FRotator& Rotation)
    {
        // Test the horizontal cone only, so the low handle is reachable while standing.
        const double Pitch = FRotator::NormalizeAxis(Rotation.Pitch);
        if (Pitch <= -86.0 || Pitch >= 47.0)
        {
            return INDEX_NONE;
        }
        const FVector Forward = FRotator(0.0, Rotation.Yaw, 0.0).Vector();
        if (Forward.Y < 0.28)
        {
            return INDEX_NONE;
        }
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const FVector D = Covers[Side] - Position;
            if (D.Y >= 8.0 && D.Y <= 206.0 && FMath::Abs(D.X) <= 94.0 &&
                FMath::Abs(D.Z) < 151.0 && FVector::DotProduct(Forward, D) >= 0.5 * D.Size2D())
            {
                return Side;
            }
        }
        return INDEX_NONE;
    }

    static void Camera(APawn* Pawn, APlayerController* PC, const FVector& Location, double Yaw, double Pitch)
    {
        if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
        {
            Movement->StopMovementImmediately();
        }
        Pawn->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(Pitch, Yaw, 0.0));
    }
}

void FManorCord::Register(AStaticMeshActor* Actor)
{
    if (!IsValid(Actor) || IsReady())
    {
        return;
    }
    static const FName CoverTags[] = {TEXT("Cord_Cover0"), TEXT("Cord_Cover1")};
    static const FName BackTags[] = {TEXT("Cord_Back0"), TEXT("Cord_Back1")};
    static const FName RiderTag(TEXT("Cord_Rider"));
    auto BindPart = [Actor](TWeakObjectPtr<AStaticMeshActor>& Slot, const FVector& Location, bool bHidden)
    {
        if (!Slot.IsValid())
        {
            Slot = Actor;
            Actor->SetActorLocationAndRotation(Location, FRotator::ZeroRotator, false, nullptr,
                                               ETeleportType::TeleportPhysics);
            Actor->SetActorHiddenInGame(bHidden);
        }
    };
    for (int32 Side = 0; Side < 2; ++Side)
    {
        FHatch& Hatch = Hatches[Side];
        if (Actor->ActorHasTag(CoverTags[Side]))
        {
            BindPart(Hatch.Cover, ManorCord::Covers[Side], Hatch.bOpen);
            return;
        }
        if (Actor->ActorHasTag(BackTags[Side]))
        {
            BindPart(Hatch.Back, ManorCord::BackLocation(Side), Hatch.bOpen);
            return;
        }
    }
    if (Actor->ActorHasTag(RiderTag))
    {
        BindPart(Rider, FVector(15.0, 0.0, ManorCord::ShaftTop - 43.0), true);
    }
}

bool FManorCord::IsReady() const
{
    return Rider.IsValid() && Hatches[0].Cover.IsValid() && Hatches[0].Back.IsValid() &&
           Hatches[1].Cover.IsValid() && Hatches[1].Back.IsValid();
}

void FManorCord::PlayCue(APawn* Pawn, const TCHAR* Cue, float Volume)
{
    StopSound();
    const FString Path = FString::Printf(TEXT("/Game/Manor/Surfaces/A_Cord_%s.A_Cord_%s"), Cue, Cue);
    if (USoundBase* Audio = LoadObject<USoundBase>(nullptr, *Path))
    {
        Sound = UGameplayStatics::SpawnSound2D(Pawn, Audio, Volume);
    }
}

void FManorCord::StopSound()
{
    if (UAudioComponent* Audio = Sound.Get())
    {
        Audio->Stop();
    }
    Sound.Reset();
}

void FManorCord::Fade(APlayerController* PC, bool bToBlack)
{
    if (bToBlack != bDark && IsValid(PC) && PC->PlayerCameraManager)
    {
        PC->PlayerCameraManager->StartCameraFade(bToBlack ? 0.f : 1.f, bToBlack ? 1.f : 0.f,
            bToBlack ? 0.18f : 0.26f, FLinearColor::Black, false, bToBlack);
    }
    bDark = bToBlack;
}

void FManorCord::Unlock(APlayerController* PC)
{
    if (bLockedInput && IsValid(PC))
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
    }
    bLockedInput = false;
}

void FManorCord::BeginUnseal(APawn* Pawn, int32 Side)
{
    Unsealing = Side;
    CoverTime = 0.0;
    bQueued = false;
    PlayCue(Pawn, TEXT("Unseal"));
}

void FManorCord::AdvanceCover(APlayerController* PC, double Dt)
{
    FHatch& Hatch = Hatches[Unsealing];
    CoverTime += Dt;
    const double U = FMath::Min(CoverTime / ManorCord::UnsealDuration, 1.0);
    const double Pull = ManorCord::Ease(U / 0.35);
    const double Fall = ManorCord::Ease((U - 0.25) / 0.75);

    // The exterior lid and its shaft-side counterpart detach at the same time.
    const FVector CoverOffset(10.0 * Fall, -11.0 * Pull - 8.0 * Fall,
                              2.5 * Pull - (Unsealing == 1 ? 63.0 : 93.0) * Fall);
    const FVector BackOffset(7.0 * Fall, -2.0 * Pull, -114.0 * Fall);
    Hatch.Cover->SetActorLocationAndRotation(ManorCord::Covers[Unsealing] + CoverOffset,
        FRotator(0.0, 0.0, -9.0 * Fall), false, nullptr, ETeleportType::TeleportPhysics);
    Hatch.Back->SetActorLocation(ManorCord::BackLocation(Unsealing) + BackOffset, false, nullptr,
                                 ETeleportType::TeleportPhysics);
    if (Phase == EPhase::Wait && U > 0.62)
    {
        Fade(PC, true);
    }
    if (U >= 1.0)
    {
        Hatch.Cover->SetActorHiddenInGame(true);
        Hatch.Back->SetActorHiddenInGame(true);
        Hatch.Cover->SetActorEnableCollision(false);
        Hatch.Back->SetActorEnableCollision(false);
        Hatch.bOpen = true;
        Unsealing = INDEX_NONE;
        Fade(PC, false);
    }
}

void FManorCord::BeginRide(APawn* Pawn, APlayerController* PC, int32 Side)
{
    Source = Side;
    StartLocation = Pawn->GetActorLocation();
    StartRotation = PC->GetControlRotation().GetNormalized();
    Phase = EPhase::Enter;
    Time = 0.0;
    if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
    {
        Movement->StopMovementImmediately();
    }
    PC->SetIgnoreMoveInput(true);
    PC->SetIgnoreLookInput(true);
    bLockedInput = true;
}

void FManorCord::Cancel(APawn* /*Pawn*/, APlayerController* PC)
{
    StopSound();
    bQueued = false;
    Phase = EPhase::Idle;
    Time = 0.0;
    if (Unsealing != INDEX_NONE)
    {
        if (IsReady())
        {
            AdvanceCover(PC, ManorCord::UnsealDuration);
        }
        Unsealing = INDEX_NONE;
    }
    if (Rider.IsValid())
    {
        Rider->SetActorHiddenInGame(true);
    }
    Fade(PC, false);
    Unlock(PC);
}

void FManorCord::Ride(APawn* Pawn, APlayerController* PC)
{
    // Integrate a trapezoidal speed profile with equal acceleration and braking.
    const double U = FMath::Min(Time / 4.5, 1.0);
    constexpr double Ramp = 0.195;
    const double Distance = (U < Ramp ? 0.5 * U * U / Ramp :
        U > 1.0 - Ramp ? 1.0 - Ramp - 0.5 * FMath::Square(1.0 - U) / Ramp :
        U - 0.5 * Ramp) / (1.0 - Ramp);
    const double Angle = UE_DOUBLE_PI * U;
    const double Load = FMath::Square(FMath::Sin(Angle));
    const double Swing = FMath::Sin(4.0 * Angle) * Load;
    const double Settle = ManorCord::Ease((U - 0.74) / 0.26);
    const double Height = ManorCord::ShaftTop - ManorCord::ShaftLength * (Source == 1 ? 1.0 - Distance : Distance);
    const FVector Location(-6.0 + 2.5 * Swing - 16.0 * Settle,
                           43.0 + 1.9 * FMath::Sin(7.0 * Angle) * Load - 46.0 * Settle,
                           Height + 0.86 * Load * FMath::Sin(13.0 * Angle));
    const double Pitch = ((Source == 1 ? -36.0 : -47.0) + 2.6 * FMath::Sin(2.0 * Angle)) * (1.0 - Settle);
    ManorCord::Camera(Pawn, PC, Location, -80.0 + 1.65 * Swing + 6.0 * Settle, Pitch);
    Rider->SetActorHiddenInGame(false);
    Rider->SetActorLocationAndRotation(FVector(15.0, 0.0, Height - 43.0 - 11.0 * Settle),
        FRotator(0.0, 3.6 * Load * FMath::Sin(16.0 * Angle), 0.0), false, nullptr, ETeleportType::TeleportPhysics);
    if (U > 0.925 && Hatches[1 - Source].bOpen)
    {
        Fade(PC, true);
    }
    if (U >= 1.0)
    {
        Rider->SetActorHiddenInGame(true);
        Phase = EPhase::Wait;
        Time = 0.0;
        Fade(PC, false);
        WaitView(Pawn, PC);
    }
}

void FManorCord::WaitView(APawn* Pawn, APlayerController* PC) const
{
    const int32 Destination = 1 - Source;
    if (Hatches[Destination].bOpen)
    {
        ManorCord::Camera(Pawn, PC, ManorCord::Eyes[Destination], -90.0, 0.0);
    }
    else
    {
        const double Z = ManorCord::ShaftTop - ManorCord::ShaftLength * Destination;
        ManorCord::Camera(Pawn, PC, FVector(-22.0, -3.0, Z), -74.0, 0.0);
    }
}

bool FManorCord::Tick(APawn* Pawn, APlayerController* PC, bool bPressed, double /*Now*/, float Dt,
                      FString& Hint, bool& bResetStanding)
{
    if (!IsReady())
    {
        // Never strand the player in the staging shaft if a fitting disappears.
        const bool bWasRiding = IsBusy();
        if (bWasRiding || Unsealing != INDEX_NONE)
        {
            Cancel(Pawn, PC);
        }
        if (bWasRiding)
        {
            ManorCord::Camera(Pawn, PC, ManorCord::Exits[Source], -90.0, 0.0);
            bResetStanding = true;
        }
        return bWasRiding;
    }

    const int32 Destination = 1 - Source;
    if (Phase == EPhase::Idle || Phase == EPhase::Wait)
    {
        const bool bInside = Phase == EPhase::Wait;
        const int32 Side = bInside ? Destination : ManorCord::Aim(Pawn->GetActorLocation(), PC->GetControlRotation());
        if (Unsealing != INDEX_NONE)
        {
            // Only another E press at the same lid queues the next action.
            const int32 MovingSide = Unsealing;
            bQueued |= bPressed && Side == MovingSide;
            AdvanceCover(PC, Dt);
            if (Unsealing != INDEX_NONE)
            {
                if (bInside)
                {
                    WaitView(Pawn, PC);
                }
                return true;
            }
            bPressed = bQueued && Side == MovingSide;
            bQueued = false;
        }
        if (Side == INDEX_NONE)
        {
            return false;
        }
        if (bInside)
        {
            WaitView(Pawn, PC);
        }
        if (!Hatches[Side].bOpen)
        {
            if (bPressed)
            {
                BeginUnseal(Pawn, Side);
            }
            else if (bInside)
            {
                Hint = Side == 1 ? TEXT("[E]  Remove furnace door from inside") : TEXT("[E]  Remove access cover from inside");
            }
            else
            {
                Hint = Side == 1 ? TEXT("[E]  Remove furnace door") : TEXT("[E]  Remove access cover");
            }
        }
        else if (bInside)
        {
            if (bPressed)
            {
                Phase = EPhase::Exit;
                Time = 0.0;
                bStepPlayed = false;
            }
            else
            {
                Hint = Side == 1 ? TEXT("[E]  Enter furnace room") : TEXT("[E]  Return to shower room");
            }
        }
        else if (bPressed)
        {
            BeginRide(Pawn, PC, Side);
            bResetStanding = true;
        }
        else
        {
            Hint = Side == 1 ? TEXT("[E]  Climb up to shower room") : TEXT("[E]  Climb down to furnace room");
        }
        return true;
    }

    Time += Dt;
    if (Phase == EPhase::Enter)
    {
        const double A = ManorCord::Ease(Time / 0.8);
        const FVector Target = ManorCord::Covers[Source] - FVector(0.0, 4.0, 0.0);
        const double Yaw = StartRotation.Yaw + FRotator::NormalizeAxis(90.0 - StartRotation.Yaw) * A;
        ManorCord::Camera(Pawn, PC, FMath::Lerp(StartLocation, Target, A), Yaw,
                          StartRotation.Pitch * (1.0 - A) - 9.0 * FMath::Sin(UE_DOUBLE_PI * A));
        if (Time >= 0.44)
        {
            Fade(PC, true);
        }
        if (Time >= 0.8)
        {
            Phase = EPhase::Ride;
            Time = 0.0;
            PlayCue(Pawn, TEXT("Travel"), 0.52f);
            Ride(Pawn, PC);
            Fade(PC, false);
        }
    }
    else if (Phase == EPhase::Ride)
    {
        Ride(Pawn, PC);
    }
    else if (Phase == EPhase::Exit)
    {
        const double A = ManorCord::Ease(Time / 0.86);
        const FVector& Eye = ManorCord::Eyes[Destination];
        const FVector& Exit = ManorCord::Exits[Destination];
        const double Lift = Destination == 1 ? ManorCord::Ease((Time - 0.35) / 0.51) :
                                               ManorCord::Ease((Time - 0.1) / 0.76);
        const double Bob = FMath::Sin(UE_DOUBLE_PI * Lift);
        FVector Location = FMath::Lerp(Eye, Exit, A);
        Location.Z = FMath::Lerp(Eye.Z, Exit.Z, Lift) + 2.0 * Bob;
        ManorCord::Camera(Pawn, PC, Location, -90.0, -4.0 * Bob);
        if (Time > 0.57 && !bStepPlayed)
        {
            PlayCue(Pawn, TEXT("Step"));
            bStepPlayed = true;
        }
        if (Time >= 0.86)
        {
            Phase = EPhase::Idle;
            Time = 0.0;
            Unlock(PC);
            bResetStanding = true;
        }
    }
    return true;
}
