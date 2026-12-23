#include "ManorLighting.h"

#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/LightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialInstanceDynamic.h"

bool FManorLighting::Apply(UWorld* World, bool bNight)
{
    UMaterialParameterCollection* Sky = LoadObject<UMaterialParameterCollection>(
        nullptr, TEXT("/Game/Manor/Surfaces/MPC_Sidereal.MPC_Sidereal"));
    if (!Sky)
    {
        return false;
    }
    const float Level = bNight ? 1.f : 0.f;
    UKismetMaterialLibrary::SetScalarParameterValue(World, Sky, TEXT("NightLevel"), Level);

    // Capture the original daylight once. Neither repeated toggles nor a return
    // to daytime should multiply a light's already reduced intensity.
    int32 SunCount = 0;
    int32 WindowCount = 0;
    bool bCloudFound = false;
    bool bLightsMatch = true;
    for (TActorIterator<ALight> It(World); It; ++It)
    {
        ULightComponent* Light = It->GetLightComponent();
        if (!Light) continue;
        const bool bSun = It->IsA<ADirectionalLight>();
        if (!bSun)
        {
            if (!It->IsA<APointLight>()) continue;
            if (It->ActorHasTag(TEXT("ArcDay")) || It->ActorHasTag(TEXT("ArcNight")))
            {
                Light->SetVisibility(It->ActorHasTag(bNight ? TEXT("ArcNight") : TEXT("ArcDay")), true);
                continue;
            }
            if (!Light->IsVisible() || !(It->ActorHasTag(TEXT("ManorSkyBounce")) ||
                                        It->ActorHasTag(TEXT("ManorWindow")))) continue;
            ++WindowCount;
        }
        const TWeakObjectPtr<ULightComponent> Key(Light);
        if (!Brightness.Contains(Key))
        {
            Brightness.Add(Key, FSource{ Light->Intensity, Light->GetLightColor() });
        }
        const FSource& Day = Brightness.FindChecked(Key);
        const float Scale = bSun ? .133f : (It->ActorHasTag(TEXT("ManorSkyBounce")) ? .14f : .16f);
        if (bSun)
        {
            ++SunCount;
            Light->SetLightColor(bNight ? FLinearColor(.485f, .645f, 1.f) : Day.Color, true);
        }
        const float Target = bNight ? Day.Intensity * Scale : Day.Intensity;
        Light->SetIntensity(Target);
        bLightsMatch &= FMath::IsNearlyEqual(Light->Intensity, Target, .001f);
    }
    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
    {
        auto* Fog = It->FindComponentByClass<UExponentialHeightFogComponent>();
        if (!Fog) continue;
        const TWeakObjectPtr<UExponentialHeightFogComponent> Key(Fog);
        if (!Haze.Contains(Key)) Haze.Add(Key, Fog->FogInscatteringLuminance);
        Fog->SetFogInscatteringColor(bNight ? FLinearColor(.014f, .028f, .065f) : Haze.FindChecked(Key));
    }
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        UStaticMeshComponent* Component = It->GetStaticMeshComponent();
        if (!Component) continue;
        const UStaticMesh* Mesh = Component->GetStaticMesh();
        if (Mesh && Mesh->GetFName() == TEXT("SM_AX_Cloud_00X1"))
        {
            bCloudFound = true;
            if (!bInitialized) bCloudInitiallyVisible = Component->IsVisible();
            Component->SetVisibility(bCloudInitiallyVisible && !bNight);
        }
        if (!It->ActorHasTag(TEXT("ArcTint"))) continue;
        auto* Tint = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
        if (!Tint) Tint = Component->CreateDynamicMaterialInstance(0);
        if (Tint) Tint->SetScalarParameterValue(TEXT("Night"), Level);
    }
    bInitialized = true;
    bIsNight = bNight;
    return SunCount > 0 && WindowCount > 0 && bCloudFound && bLightsMatch &&
        UKismetMaterialLibrary::GetScalarParameterValue(World, Sky, TEXT("NightLevel")) == Level;
}
