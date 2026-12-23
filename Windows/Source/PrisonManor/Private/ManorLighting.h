#pragma once

#include "CoreMinimal.h"

class ULightComponent;
class UExponentialHeightFogComponent;
class UWorld;

class FManorLighting
{
public:
    bool Apply(UWorld* World, bool bNight);
    bool IsNight() const { return bIsNight; }
    int32 DaylightCount() const { return Brightness.Num(); }
private:
    struct FSource
    {
        float Intensity;
        FLinearColor Color;
    };
    TMap<TWeakObjectPtr<ULightComponent>, FSource> Brightness;
    TMap<TWeakObjectPtr<UExponentialHeightFogComponent>, FLinearColor> Haze;
    bool bCloudInitiallyVisible = false;
    bool bInitialized = false;
    bool bIsNight = false;
};
