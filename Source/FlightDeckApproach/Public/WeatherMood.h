#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeatherMood.generated.h"

class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class AVolumetricCloud;
class APostProcessVolume;
class UMaterialInstanceDynamic;

// Mezcla la iluminación del nivel entre el atardecer (Gloom 0) y un día de tormenta (Gloom 1)
UCLASS()
class FLIGHTDECKAPPROACH_API AWeatherMood : public AActor
{
	GENERATED_BODY()

public:
	AWeatherMood();
	void ApplyWeather(float Gloom);

protected:
	// --- Actores del nivel (se asignan en el Details de la instancia) ---
	UPROPERTY(EditInstanceOnly, Category="Weather|Level") ADirectionalLight* Sun;
	UPROPERTY(EditInstanceOnly, Category="Weather|Level") ASkyLight* SkyLightActor;
	UPROPERTY(EditInstanceOnly, Category="Weather|Level") AExponentialHeightFog* Fog;
	UPROPERTY(EditInstanceOnly, Category="Weather|Level") AVolumetricCloud* Clouds;
	UPROPERTY(EditInstanceOnly, Category="Weather|Level") APostProcessVolume* PostProcess;

	// --- Cómo se ve con Gloom = 1 ---
	UPROPERTY(EditAnywhere, Category="Weather|Storm") float StormSunScale = 0.15f;        // × intensidad del sol
	UPROPERTY(EditAnywhere, Category="Weather|Storm") FLinearColor StormSunColor = FLinearColor(0.75f, 0.78f, 0.82f);
	UPROPERTY(EditAnywhere, Category="Weather|Storm") float StormSunPitch = -35.f;
	UPROPERTY(EditAnywhere, Category="Weather|Storm") float StormSkyLightScale = 0.6f;
	UPROPERTY(EditAnywhere, Category="Weather|Storm") float StormFogDensityScale = 4.f;
	UPROPERTY(EditAnywhere, Category="Weather|Storm") FLinearColor StormFogColor = FLinearColor(0.35f, 0.37f, 0.4f);
	UPROPERTY(EditAnywhere, Category="Weather|Storm") float StormSaturation = 0.55f;
	UPROPERTY(EditAnywhere, Category="Weather|Storm") float StormCloudCoverage = 0.8f;
	UPROPERTY(EditAnywhere, Category="Weather|Storm") float StormCloudBlend = 1.f;

	// Nombres de los parámetros del material de nubes (verificar en MI_Clouds)
	UPROPERTY(EditAnywhere, Category="Weather|Clouds") FName CloudCoverageParam = TEXT("Cloud_GlobalCoverage");
	UPROPERTY(EditAnywhere, Category="Weather|Clouds") FName CloudStormParam = TEXT("StormClouds");

private:
	void CaptureClear();
	float CloudParam(FName Name) const;

	bool bCaptured = false;
	float ClearSunIntensity = 0.f;
	FLinearColor ClearSunColor = FLinearColor::White;
	FRotator ClearSunRotation = FRotator::ZeroRotator;
	float ClearSkyIntensity = 0.f;
	float ClearFogDensity = 0.f;
	FLinearColor ClearFogColor = FLinearColor::White;
	float ClearCloudCoverage = 0.f;
	float ClearCloudStorm = 0.f;

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudMID;
};