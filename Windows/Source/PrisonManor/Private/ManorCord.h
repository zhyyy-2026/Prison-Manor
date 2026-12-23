#pragma once

#include "CoreMinimal.h"

class APawn;
class APlayerController;
class AStaticMeshActor;
class UAudioComponent;

// The shower and furnace hatches share a separate, full-scale shaft below the map.
class FManorCord
{
public:
    void Register(AStaticMeshActor* Actor);
    bool IsReady() const;
    bool IsBusy() const { return Phase != EPhase::Idle; }
    bool Tick(APawn* Pawn, APlayerController* PC, bool bPressed, double Now, float Dt,
              FString& Hint, bool& bResetStanding);
    void Cancel(APawn* Pawn, APlayerController* PC);

private:
    enum class EPhase : uint8 { Idle, Enter, Ride, Wait, Exit };
    struct FHatch
    {
        TWeakObjectPtr<AStaticMeshActor> Cover;
        TWeakObjectPtr<AStaticMeshActor> Back;
        bool bOpen = false;
    };
    FHatch Hatches[2];
    TWeakObjectPtr<AStaticMeshActor> Rider;
    TWeakObjectPtr<UAudioComponent> Sound;
    EPhase Phase = EPhase::Idle;
    double Time = 0.0;
    int32 Source = 0;
    FVector StartLocation = FVector::ZeroVector;
    FRotator StartRotation = FRotator::ZeroRotator;
    int32 Unsealing = INDEX_NONE;
    double CoverTime = 0.0;
    bool bQueued = false;
    bool bLockedInput = false;
    bool bDark = false;
    bool bStepPlayed = false;

    void PlayCue(APawn* Pawn, const TCHAR* Cue, float Volume = 0.55f);
    void StopSound();
    void Fade(APlayerController* PC, bool bToBlack);
    void Unlock(APlayerController* PC);
    void BeginUnseal(APawn* Pawn, int32 Side);
    void AdvanceCover(APlayerController* PC, double Dt);
    void BeginRide(APawn* Pawn, APlayerController* PC, int32 Side);
    void Ride(APawn* Pawn, APlayerController* PC);
    void WaitView(APawn* Pawn, APlayerController* PC) const;
};
