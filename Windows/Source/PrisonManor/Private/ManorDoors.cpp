#include "ManorDoors.h"

#include "Dom/JsonObject.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogManorDoors, Log, All);

namespace ManorDoorMotion
{
    // Offsets are in UE world centimetres. Several imported leaves have
    // asymmetric handles or mouldings and need an individual hinge position.
    static FVector HingeOffset(int32 Id, double Width, bool bAlongY)
    {
        const double Half = Width * .5 - 1.9;
        if (Id >= 25 && Id <= 31) return FVector(41.5, 5., 0.);
        if (Id >= 32 && Id <= 39) return FVector(Half - 4.5, 0., 0.);
        if (Id >= 41 && Id <= 43) return FVector(8. - Half, 0., 0.);
        switch (Id)
        {
        case 8:  return FVector(0., -51.45, 0.);
        case 9:  return FVector(0., -47.2, 0.);
        case 17: return FVector(0., -61.85, 0.);
        case 23: return FVector(3., 55., 0.);
        default: break;
        }
        const double Arm = Half - ((Id == 44 || Id == 45) ? 12. : 7.25);
        return bAlongY ? FVector(0., -Arm, 0.) : FVector(Arm, 0., 0.);
    }

    static double Ease(double T)
    {
        T = FMath::Clamp(T, 0., 1.);
        return T * T * (3. - 2. * T);
    }
}

void FManorDoors::Register(AStaticMeshActor* Actor)
{
    if (!IsValid(Actor)) return;
    for (const FName& Tag : Actor->Tags)
    {
        if (Tag == TEXT("LarchShelf")) Shelf = Actor;
        else if (Tag == TEXT("LarchHatch")) Hatch = Actor;
        else if (Tag == TEXT("LarchPanel")) Panel = Actor;
        else
        {
            const FString Name = Tag.ToString();
            if (Name.StartsWith(TEXT("Door_")) || Name.StartsWith(TEXT("Mate_")))
            {
                Tagged.Add(Tag, Actor);
            }
        }
    }
}

bool FManorDoors::Initialize()
{
    FString Json;
    TSharedPtr<FJsonObject> Root;
    const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
    if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectContentDir() / TEXT("Python/Paths.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) ||
        !Root.IsValid() || !Root->TryGetArrayField(TEXT("doors"), Rows))
    {
        UE_LOG(LogManorDoors, Error, TEXT("Cannot read door definitions from Content/Python/Paths.json"));
        return false;
    }

    Doors.Reset(Rows->Num());
    TSet<int32> Seen;
    int32 Expected = 0;
    for (const TSharedPtr<FJsonValue>& Row : *Rows)
    {
        const TSharedPtr<FJsonObject>* Object = nullptr;
        if (!Row.IsValid() || !Row->TryGetObject(Object) || !Object->IsValid())
        {
            UE_LOG(LogManorDoors, Error, TEXT("Invalid door record"));
            return false;
        }
        const FJsonObject& Spec = **Object;
        FString Style, Motion, Axis;
        Spec.TryGetStringField(TEXT("style"), Style);
        if (Style == TEXT("open")) continue; // Walk-through arches have no moving leaf.
        ++Expected;

        int32 Id = 0;
        double X, Y, Z, Width, Height, Depth;
        if (!Spec.TryGetNumberField(TEXT("id"), Id) || Id <= 0 || Seen.Contains(Id) ||
            !Spec.TryGetStringField(TEXT("axis"), Axis) || (Axis != TEXT("x") && Axis != TEXT("y")) ||
            !Spec.TryGetNumberField(TEXT("x"), X) || !Spec.TryGetNumberField(TEXT("y"), Y) ||
            !Spec.TryGetNumberField(TEXT("z"), Z) || !Spec.TryGetNumberField(TEXT("w"), Width) ||
            !Spec.TryGetNumberField(TEXT("h"), Height) || !Spec.TryGetNumberField(TEXT("d"), Depth) ||
            Width <= 0. || Height <= 0. || Depth < 0.)
        {
            UE_LOG(LogManorDoors, Error, TEXT("Invalid or duplicate door definition %d"), Id);
            continue;
        }
        Seen.Add(Id);
        bool bPaired = false;
        Spec.TryGetBoolField(TEXT("paired"), bPaired);
        Spec.TryGetStringField(TEXT("motion"), Motion);
        AStaticMeshActor* Main = Tagged.FindRef(FName(*FString::Printf(TEXT("Door_%03d"), Id))).Get();
        AStaticMeshActor* Mate = bPaired ? Tagged.FindRef(FName(*FString::Printf(TEXT("Mate_%03d"), Id))).Get() : nullptr;
        if (!Main || (bPaired && (!Mate || Main == Mate)))
        {
            UE_LOG(LogManorDoors, Error, TEXT("Missing leaf or mate for door %03d"), Id);
            continue;
        }

        // Paths.json stores Blender metres with the opposite Y direction.
        FDoor& Door = Doors.AddDefaulted_GetRef();
        Door.Sill = FVector(X, -Y, Z) * 100.;
        Door.Height = Height * 100.;
        Door.NormalLimit = Depth * 50. + 157.;
        Door.LateralLimit = Width * 50. + 61.;
        Door.bAlongY = Axis == TEXT("x");
        Door.bPaired = bPaired;
        Door.bLocked = Id == 49 || Motion == TEXT("locked");
        const FVector Offset = ManorDoorMotion::HingeOffset(Id, Width * 100., Door.bAlongY);
        Door.Main.Bind(Main, bPaired ? -Offset : Offset);
        if (bPaired) Door.Mate.Bind(Mate, Offset);
        if (Door.bLocked)
        {
            Main->SetActorEnableCollision(true);
            if (Mate) Mate->SetActorEnableCollision(true);
        }
    }

    if (Panel.IsValid()) Panel->SetActorEnableCollision(false);
    const bool bWaterReady = Shelf.IsValid() && Hatch.IsValid() && Panel.IsValid();
    UE_LOG(LogManorDoors, Display, TEXT("Doors %d/%d, water passage %s"),
        Doors.Num(), Expected, bWaterReady ? TEXT("ready") : TEXT("incomplete"));
    return Expected > 0 && Doors.Num() == Expected && bWaterReady;
}

void FManorDoors::FLeaf::Bind(AStaticMeshActor* Mesh, const FVector& Offset)
{
    Actor = Mesh;
    ClosedLocation = Mesh->GetActorLocation();
    ClosedRotation = Mesh->GetActorRotation();
    Pivot = Offset;
}

void FManorDoors::FLeaf::Pose(double Swing) const
{
    FRotator Rotation = ClosedRotation;
    Rotation.Yaw += Swing;
    const FVector Location = ClosedLocation + Pivot - Pivot.RotateAngleAxis(Swing, FVector::UpVector);
    Actor->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void FManorDoors::FDoor::Advance(const FVector& Position, const FVector& Velocity, double Dt)
{
    if (bLocked) return;
    const FVector Relative = Position - Sill;
    const double Normal = bAlongY ? Relative.X : Relative.Y;
    const double Lateral = bAlongY ? Relative.Y : Relative.X;
    const double Speed = bAlongY ? Velocity.X : Velocity.Y;
    const double Lead = Speed * Normal < 0. ? FMath::Min(185., FMath::Abs(Speed) * .155) : 0.;
    const double Margin = bOpen ? 55. : 0.;
    bOpen = Relative.Z > -20. && Relative.Z < Height + 15. &&
        FMath::Abs(Normal) < NormalLimit + FMath::Max(Lead, Margin) &&
        FMath::Abs(Lateral) < LateralLimit + Margin * .55;
    const double Next = FMath::Clamp(Travel + (bOpen ? Dt / .30 : -Dt / .44), 0., 1.);
    if (Next == Travel || !Main.Actor.IsValid() || (bPaired && !Mate.Actor.IsValid())) return;

    // Latch the opening side at rest. Crossing or reversing mid-swing must
    // never flip a door through the player, even for the paired front doors.
    if (Travel == 0.)
    {
        const double Away = FMath::Abs(Normal) > .01 ? -Normal : Speed;
        const double Arm = bAlongY ? Main.Pivot.Y : -Main.Pivot.X;
        Direction = Away * Arm < 0. ? -1. : 1.;
    }
    Travel = Next;
    const double Swing = Direction * 90. * ManorDoorMotion::Ease(Travel);
    Main.Pose(Swing);
    if (bPaired) Mate.Pose(-Swing);
}

void FManorDoors::Advance(const FVector& Position, const FVector& Velocity, float Dt)
{
    if (Dt <= 0.f) return;
    AdvanceWater(Position, Dt);
    for (FDoor& Door : Doors) Door.Advance(Position, Velocity, Dt);
}

void FManorDoors::AdvanceWater(const FVector& Position, double Dt)
{
    const double X = Position.X, Y = Position.Y, Z = Position.Z;
    if (WaterTravel == 0. && (Y > -3170. || Y < -3908. || X < 1390. || X > 1706.)) return;
    const double Margin = bWaterOpen ? 32. : 0.;
    const bool bUpstairs = X > 1390. - Margin && X < 1706. &&
        Y > -3650. - Margin && Y < -3170. + Margin && Z > 119. && Z < 362.;
    const bool bOnStairs = X > 1520. - Margin && X < 1706. &&
        Y > -3908. - Margin && Y < -3230. + Margin && Z > -181. &&
        Z <= FMath::Clamp(328. + .70 * (Y + 3320.), -42., 229.);
    bWaterOpen = bUpstairs || bOnStairs;

    const double Next = FMath::Clamp(WaterTravel + (bWaterOpen ? Dt / .94 : -Dt / 1.10), 0., 1.);
    if (Next == WaterTravel || !Shelf.IsValid() || !Hatch.IsValid() || !Panel.IsValid()) return;
    if (WaterTravel == 0. || WaterTravel == 1.)
    {
        Shelf->SetActorEnableCollision(false);
        Hatch->SetActorEnableCollision(false);
    }

    // One reversible timeline. Retract the shelf first, then slide its back
    // clear while lifting the hatch. The step guard below covers the gap.
    if (WaterTravel < .36 || Next < .36)
    {
        const double Offset = -60.5 * ManorDoorMotion::Ease(Next / .36);
        Shelf->SetActorLocation(FVector(0., Offset, 0.), false, nullptr, ETeleportType::TeleportPhysics);
    }
    if (FMath::Max(WaterTravel, Next) > .36 && FMath::Min(WaterTravel, Next) < .86)
    {
        const double Offset = 140. * ManorDoorMotion::Ease((Next - .36) / .50);
        Panel->SetActorLocation(FVector(Offset, 0., 0.), false, nullptr, ETeleportType::TeleportPhysics);
    }
    if (WaterTravel > .36 || Next > .36)
    {
        const double Pitch = -83. * ManorDoorMotion::Ease((Next - .36) / .64);
        Hatch->SetActorRotation(FRotator(Pitch, 0., 0.), ETeleportType::TeleportPhysics);
    }
    WaterTravel = Next;
    if (Next == 0. || Next == 1.)
    {
        Hatch->SetActorEnableCollision(true);
        Shelf->SetActorEnableCollision(true);
    }
}

bool FManorDoors::Blocks(double X, double Y, double TX, double TY, double Floor) const
{
    if (WaterTravel == 1. || TX <= 1514. || TX >= 1710.) return false;
    if (Floor > 22. && Floor < 95. && TY > -3651. && TY < -3287.)
    {
        return X <= 1514. || Y >= -3287.;
    }
    return Floor > -285. && Floor < -124. && Y <= -3676. && TY > -3676.;
}

bool FManorDoors::SelfTest()
{
    // Exercise the cooked actors synchronously. Keep the live animation clocks
    // untouched and restore the pre-test transforms, even on a failed check.
    if (!Shelf.IsValid() || !Hatch.IsValid() || !Panel.IsValid()) return false;
    bool bSingle = false, bPair = false, bLocked = false;
    for (FDoor Probe : Doors)
    {
        bool& bPassed = Probe.bLocked ? bLocked : (Probe.bPaired ? bPair : bSingle);
        // Check every instance, including the middle seam of every paired opening.
        if (!Probe.Main.Actor.IsValid() || (Probe.bPaired && !Probe.Mate.Actor.IsValid())) return false;
        const FTransform MainBefore = Probe.Main.Actor->GetActorTransform();
        const FTransform MateBefore = Probe.bPaired ? Probe.Mate.Actor->GetActorTransform() : FTransform::Identity;
        const FVector Normal = Probe.bAlongY ? FVector::ForwardVector : FVector::RightVector;
        const FVector Center = Probe.Sill + FVector(0., 0., 154.);
        const auto AtRest = [](const FLeaf& Leaf)
        {
            return Leaf.Actor->GetActorLocation().Equals(Leaf.ClosedLocation, .01) &&
                Leaf.Actor->GetActorRotation().Equals(Leaf.ClosedRotation, .01);
        };
        Probe.Travel = 0.;
        Probe.bOpen = false;
        if (Probe.bLocked)
        {
            Probe.Advance(Center, FVector::ZeroVector, .35);
            bPassed = Probe.Travel == 0. && AtRest(Probe.Main) && Probe.Main.Actor->GetActorEnableCollision();
        }
        else
        {
            // Sprint in, cross the sill before the swing ends, then leave.
            Probe.Advance(Center + Normal * (Probe.NormalLimit + 35.), Normal * -476., .05);
            const bool bAnticipated = Probe.Travel > 0. && Probe.Travel < 1.;
            Probe.Advance(Center - Normal * 20., Normal * -476., .3);
            const auto SwungAway = [&Normal](const FLeaf& Leaf)
            {
                const FVector Delta = Leaf.Actor->GetActorLocation() - Leaf.ClosedLocation;
                return FVector::DotProduct(Delta, Normal) < -1.;
            };
            const bool bOpened = Probe.Travel == 1. && SwungAway(Probe.Main) &&
                (!Probe.bPaired || SwungAway(Probe.Mate));
            Probe.Advance(Center - Normal * 800., FVector::ZeroVector, .5);
            bPassed = bAnticipated && bOpened && Probe.Travel == 0. && AtRest(Probe.Main) &&
                (!Probe.bPaired || AtRest(Probe.Mate));
        }
        if (!Probe.bLocked) Probe.Main.Actor->SetActorTransform(MainBefore, false, nullptr, ETeleportType::TeleportPhysics);
        if (Probe.bPaired && !Probe.bLocked) Probe.Mate.Actor->SetActorTransform(MateBefore, false, nullptr, ETeleportType::TeleportPhysics);
        if (!bPassed) return false;
    }

    const FTransform ShelfBefore = Shelf->GetActorTransform();
    const FTransform HatchBefore = Hatch->GetActorTransform();
    const FTransform PanelBefore = Panel->GetActorTransform();
    const bool bShelfCollision = Shelf->GetActorEnableCollision();
    const bool bHatchCollision = Hatch->GetActorEnableCollision();
    const double SavedTravel = WaterTravel;
    const bool bWasOpen = bWaterOpen;
    AdvanceWater(FVector::ZeroVector, 1.2);
    const FVector Upstairs(1480., -3400., 220.);
    AdvanceWater(Upstairs, .2);
    const bool bGuarded = Blocks(1510., -3400., 1520., -3400., 65.) &&
        !Hatch->GetActorEnableCollision() && !Shelf->GetActorEnableCollision();
    AdvanceWater(Upstairs, .8);
    const bool bClear = !Blocks(1510., -3400., 1520., -3400., 65.) &&
        FMath::IsNearlyEqual(Shelf->GetActorLocation().Y, -60.5, .01) &&
        FMath::IsNearlyEqual(Panel->GetActorLocation().X, 140., .01) &&
        FMath::IsNearlyEqual(Hatch->GetActorRotation().Pitch, -83., .01);
    AdvanceWater(FVector::ZeroVector, 1.2);
    const bool bClosed = WaterTravel == 0. && Shelf->GetActorEnableCollision() &&
        Hatch->GetActorEnableCollision() && Shelf->GetActorLocation().IsNearlyZero(.01) &&
        Panel->GetActorLocation().IsNearlyZero(.01) && Hatch->GetActorRotation().IsNearlyZero(.01);
    Shelf->SetActorTransform(ShelfBefore, false, nullptr, ETeleportType::TeleportPhysics);
    Hatch->SetActorTransform(HatchBefore, false, nullptr, ETeleportType::TeleportPhysics);
    Panel->SetActorTransform(PanelBefore, false, nullptr, ETeleportType::TeleportPhysics);
    Shelf->SetActorEnableCollision(bShelfCollision);
    Hatch->SetActorEnableCollision(bHatchCollision);
    WaterTravel = SavedTravel;
    bWaterOpen = bWasOpen;
    return bSingle && bPair && bLocked && bGuarded && bClear && bClosed;
}
