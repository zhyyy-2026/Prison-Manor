#include "ManorMode.h"

#include "ManorCord.h"
#include "ManorDoors.h"
#include "ManorLift.h"
#include "ManorLighting.h"
#include "ManorWalk.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "GameFramework/DefaultPawn.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundBase.h"

namespace Manor
{
    struct FView
    {
        FKey Key;
        FVector Location;
        double Yaw;
        double Pitch;
    };

    const FView Views[] = {
        {EKeys::R, {100,480,171}, -90,0},
        {EKeys::G, {2314.,474.2,173.5},180,0},
        {EKeys::B, {1792,170,173},-90,0},
        {EKeys::N, {1465,-1713,173},-9,1.1},
        {EKeys::J, {-800,-2040,-207},90,-4},
        {EKeys::L, {1150,165,-207},0,0},
        {EKeys::K, {-1936.5,-4013.5,161.69},-78,-4.5},
        {EKeys::Z, {516,477,173},0,-10},
        {EKeys::X, {663.5,-906.6,-207},180,0},
        {EKeys::C, {-1310.7,-325,-207},90,0},
        {EKeys::V, {1960,-3400,-684.5},0,0},
        {EKeys::One, {1285.6,-735,591.9},-90,1.8},
        {EKeys::Two, {-641,-1874,-207},-129,-4},
        {EKeys::Three, {1517.8,-90,-206.2},-90,-8.75},
        {EKeys::Four, {-1040.7,-2820,172},-90,1.6},
        {EKeys::Five, {1289,360,592},89,5},
        {EKeys::Six, {-1055.25,-1695,172},90,5},
        {EKeys::Seven, {418,1277,172},32,-6},
        {EKeys::Eight, {2733.9,-463,178.8},-90,10},
        {EKeys::Nine, {2733.9,-872,178.8},90,31},
        {EKeys::Zero, {100,1843,172},-90,16},
        {EKeys::Hyphen, {-900,400,172},-90,0},
        {EKeys::Equals, {-1896,-1669,-207},0,0}
    };
}

class FManorSession
{
public:
    FManorCord Cord;
    FManorDoors Doors;
    FManorLift Lift;
    FManorWalk Walk;
    FManorLighting Lights;
    bool bFlying = false;
    bool bDoorsReady = false;
    bool bCheck = false;
    float CheckTime = 0.f;

    void Bind(UWorld* World)
    {
        for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        {
            Doors.Register(*It);
            Lift.Register(*It);
            Cord.Register(*It);
        }
        bDoorsReady = Doors.Initialize();
        bCheck = FParse::Param(FCommandLine::Get(), TEXT("ManorVerify"));
        UE_LOG(LogTemp, Display, TEXT("Manor player: doors=%d, lift=%d, cord=%d"),
               Doors.Count(), Lift.IsReady(), Cord.IsReady());
    }

    void Visit(APawn* Pawn, APlayerController* PC, const Manor::FView& View)
    {
        Cord.Cancel(Pawn, PC);
        Lift.Cancel(Pawn);
        Walk.Reset();
        bFlying = false;
        Pawn->GetMovementComponent()->StopMovementImmediately();
        Pawn->SetActorLocation(View.Location, false, nullptr, ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(View.Pitch, View.Yaw, 0));
    }

    void Verify(APawn* Pawn, APlayerController* PC);

    void Update(UWorld* World, APawn* Pawn, APlayerController* PC, float Dt)
    {
        const double Now = World->GetTimeSeconds();
        AManorHUD* Hud = Cast<AManorHUD>(PC->GetHUD());
        if (Hud)
        {
            Hud->Hint.Reset();
            if (PC->WasInputKeyJustPressed(EKeys::H)) Hud->bShowHelp = !Hud->bShowHelp;
        }
        if (PC->WasInputKeyJustPressed(EKeys::Escape))
        {
            UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
            return;
        }
        if (bCheck && (CheckTime += Dt) > 2.f)
        {
            bCheck = false;
            Verify(Pawn, PC);
            return;
        }
        for (const auto& View : Manor::Views)
        {
            if (PC->WasInputKeyJustPressed(View.Key))
            {
                Visit(Pawn, PC, View);
                return;
            }
        }
        if (!Cord.IsBusy())
        {
            if (PC->WasInputKeyJustPressed(EKeys::T)) Lights.Apply(World, !Lights.IsNight());
            if (PC->WasInputKeyJustPressed(EKeys::F) && !Lift.IsBusy())
            {
                bFlying = !bFlying;
                Walk.Reset();
                Pawn->GetMovementComponent()->StopMovementImmediately();
            }
            if (!Lift.IsBusy()) Walk.Tick(Pawn, Doors, bFlying, PC->IsInputKeyDown(EKeys::LeftShift), Dt, Now);
            Doors.Advance(Pawn->GetActorLocation(), Pawn->GetVelocity(), Dt);
            Lift.Advance(World, Pawn->GetActorLocation(), Dt);
        }
        const bool bPressed = PC->WasInputKeyJustPressed(EKeys::E);
        bool bReset = false;
        FString Prompt;
        if (Lift.IsBusy() || !Cord.Tick(Pawn, PC, bPressed, Now, Dt, Prompt, bReset))
        {
            Lift.Interact(Pawn, PC, bPressed, Now, Prompt, bReset);
        }
        if (bReset)
        {
            Walk.Reset();
            bFlying = false;
        }
        if (Hud) Hud->Hint = MoveTemp(Prompt);
    }
};

AManorMode::AManorMode()
{
    DefaultPawnClass = ADefaultPawn::StaticClass();
    HUDClass = AManorHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
}

void AManorMode::BeginPlay()
{
    Super::BeginPlay();
    Session = MakeShared<FManorSession>();
    Session->Bind(GetWorld());
}

void AManorMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    APawn* Pawn = PC ? PC->GetPawn() : nullptr;
    if (!Session || !IsValid(Pawn) || !Pawn->GetMovementComponent()) return;
    Session->Update(GetWorld(), Pawn, PC, FMath::Clamp(DeltaSeconds, 0.f, .1f));
}

void AManorHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine) return;
    const float Scale = FMath::Clamp(Canvas->SizeY / 900.f, 0.85f, 2.0f);
    UFont* Font = GEngine->GetMediumFont();
    auto Caption = [&](const FString& Line, float Y)
    {
        float W = 0.f, H = 0.f;
        GetTextSize(Line, W, H, Font, Scale);
        const float X = (Canvas->SizeX - W) * .5f;
        DrawRect(FLinearColor(.012f,.008f,.014f,.8f), X - 14*Scale, Y - 7*Scale, W + 28*Scale, H + 14*Scale);
        DrawText(Line, FLinearColor(1.f,.89f,.68f), X, Y, Font, Scale);
    };
    if (!Hint.IsEmpty()) Caption(Hint, Canvas->SizeY * .79f);
    if (bShowHelp)
    {
        Caption(TEXT("WASD   Walk     |     Shift   Run     |     E   Interact     |     T   Day / Night"), 32*Scale);
        Caption(TEXT("F   Fly     |     R   Return     |     H   Hide help     |     Esc   Exit"), 68*Scale);
    }
    else if (GetWorld()->GetTimeSeconds() < 6.f)
    {
        Caption(TEXT("H   Controls"), Canvas->SizeY * .91f);
    }
}

// Opt-in, noninteractive verification uses real cooked map actors. Run the
// packaged game with -ManorVerify to write one report under ProjectSavedDir.
void FManorSession::Verify(APawn* Pawn, APlayerController* PC)
{
    UWorld* World = Pawn->GetWorld();
    FString Report = TEXT("Prison Manor 1.1.0 | cooked map checks\n");
    bool bSuccess = true;
    const auto Check = [&](const TCHAR* Label, bool bOk)
    {
        Report += FString::Printf(TEXT("%s %s\n"), bOk ? TEXT("PASS") : TEXT("FAIL"), Label);
        bSuccess &= bOk;
    };
    Report += FString::Printf(TEXT("Doors=%d\n"), Doors.Count());
    Check(TEXT("Door registry"), bDoorsReady && Doors.Count() == 47);
    Check(TEXT("Single / paired / locked doors and water passage"), Doors.SelfTest());
    Check(TEXT("Lift mechanism"), Lift.IsReady());
    Check(TEXT("Shaft actors"), Cord.IsReady());
    Check(TEXT("Night sky and lighting"), Lights.Apply(World, true));
    Check(TEXT("Daylight restoration"), Lights.Apply(World, false));
    Report += FString::Printf(TEXT("DaylightSources=%d\n"), Lights.DaylightCount());
    for (const TCHAR* Name : {TEXT("A_Cord_Step"), TEXT("A_Cord_Travel"), TEXT("A_Cord_Unseal"), TEXT("A_Escapement_Lift")})
    {
        const FString Path = FString::Printf(TEXT("/Game/Manor/Surfaces/%s.%s"), Name, Name);
        Check(Name, LoadObject<USoundBase>(nullptr, *Path) != nullptr);
    }
    Visit(Pawn, PC, Manor::Views[0]);
    Walk.Tick(Pawn, Doors, false, false, 1.f/60.f, 0.);
    Check(TEXT("Foyer floor"), Walk.HasFloor());
    bool bReset = false;
    FString Hint;
    auto Place = [&](const FVector& P)
    {
        Pawn->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(0.,90.,0.));
    };
    if (Lift.IsReady())
    {
        Place(FVector(1426.1,-3400.,-109.1));
        for (int32 I = 0; I < 160; ++I)
        {
            Lift.Advance(World, Pawn->GetActorLocation(), .04f);
            Lift.Interact(Pawn, PC, I == 10 || I == 90, .04*I, Hint, bReset);
            if (I == 74) Check(TEXT("Lift B1 to B2"), !Lift.IsBusy() && Pawn->GetActorLocation().Z < -600.);
        }
        Check(TEXT("Lift B2 to B1"), !Lift.IsBusy() && Pawn->GetActorLocation().Z > -150.);
        Place(FVector(2682.,-3615.,-684.5));
        for (int32 I = 0; I < 60; ++I)
        {
            Lift.Advance(World, Pawn->GetActorLocation(), .04f);
            Lift.Interact(Pawn, PC, I == 0 || I == 30 || I == 45, 8. + .04*I, Hint, bReset);
            if (I == 40) Check(TEXT("Duct into cold room"), Pawn->GetActorLocation().X > 3200.);
        }
        Check(TEXT("Duct return"), Pawn->GetActorLocation().X < 2800.);
    }
    if (Cord.IsReady())
    {
        Place(FVector(-1878.8,-877.,171.9));
        for (int32 I = 0; I < 245; ++I)
        {
            Cord.Tick(Pawn, PC, I == 0 || I == 20 || I == 180 || I == 201, I*.04, .04f, Hint, bReset);
        }
        Check(TEXT("Shaft to furnace"), !Cord.IsBusy() && Pawn->GetActorLocation().Equals(FVector(-1310.7,269.,-206.6),1.));
        PC->SetControlRotation(FRotator(0.,90.,0.));
        for (int32 I = 0; I < 200; ++I)
        {
            Cord.Tick(Pawn, PC, I == 0 || I == 165, 10. + I*.04, .04f, Hint, bReset);
        }
        Check(TEXT("Shaft return"), !Cord.IsBusy() && Pawn->GetActorLocation().Equals(FVector(-1878.8,-877.,171.9),1.));
    }
    Visit(Pawn, PC, Manor::Views[0]);
    Report += bSuccess ? TEXT("RESULT PASS\n") : TEXT("RESULT FAIL\n");
    FFileHelper::SaveStringToFile(Report, *(FPaths::ProjectSavedDir() / TEXT("ManorCheck.txt")),
                                 FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
}
