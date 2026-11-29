#include "WeatherMood.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Materials/MaterialInstanceDynamic.h"

AWeatherMood::AWeatherMood()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

float AWeatherMood::CloudParam(FName Name) const
{
	float Value = 0.f;
	if (CloudMID && !CloudMID->GetScalarParameterValue(FHashedMaterialParameterInfo(Name), Value))
	{
		UE_LOG(LogTemp, Warning, TEXT("WeatherMood: el material de nubes no tiene el parámetro '%s'"), *Name.ToString());
	}
	return Value;
}

void AWeatherMood::CaptureClear()
{
	if (bCaptured) return;   // solo la primera vez: el atardecer tal como quedó en el nivel
	bCaptured = true;

	if (Sun)
	{
		ClearSunIntensity = Sun->GetLightComponent()->Intensity;
		ClearSunColor = Sun->GetLightComponent()->GetLightColor();
		ClearSunRotation = Sun->GetActorRotation();
	}
	if (SkyLightActor) ClearSkyIntensity = SkyLightActor->GetLightComponent()->Intensity;
	if (Fog)
	{
		ClearFogDensity = Fog->GetComponent()->FogDensity;
		ClearFogColor = Fog->GetComponent()->FogInscatteringLuminance;
	}
	if (Clouds)
	{
		UVolumetricCloudComponent* CloudComp = Clouds->FindComponentByClass<UVolumetricCloudComponent>();
		if (CloudComp && CloudComp->GetMaterial())
		{
			// Copia dinámica para no tocar el asset
			CloudMID = UMaterialInstanceDynamic::Create(CloudComp->GetMaterial(), this);
			CloudComp->SetMaterial(CloudMID);
			ClearCloudCoverage = CloudParam(CloudCoverageParam);
			ClearCloudStorm = CloudParam(CloudStormParam);
		}
	}
}

void AWeatherMood::ApplyWeather(float Gloom)
{
	CaptureClear();
	const float G = FMath::Clamp(Gloom, 0.f, 1.f);

	if (Sun)
	{
		ULightComponent* Light = Sun->GetLightComponent();
		Light->SetIntensity(ClearSunIntensity * FMath::Lerp(1.f, StormSunScale, G));
		Light->SetLightColor(FMath::Lerp(ClearSunColor, StormSunColor, G));
		FRotator SunRot = ClearSunRotation;
		SunRot.Pitch = FMath::Lerp(ClearSunRotation.Pitch, StormSunPitch, G);
		Sun->SetActorRotation(SunRot);
	}
	if (SkyLightActor)
	{
		USkyLightComponent* Sky = SkyLightActor->GetLightComponent();
		Sky->SetIntensity(ClearSkyIntensity * FMath::Lerp(1.f, StormSkyLightScale, G));
		Sky->RecaptureSky();
	}
	if (Fog)
	{
		UExponentialHeightFogComponent* FogComp = Fog->GetComponent();
		FogComp->SetFogDensity(ClearFogDensity * FMath::Lerp(1.f, StormFogDensityScale, G));
		FogComp->SetFogInscatteringColor(FMath::Lerp(ClearFogColor, StormFogColor, G));
	}
	if (CloudMID)
	{
		CloudMID->SetScalarParameterValue(CloudCoverageParam, FMath::Lerp(ClearCloudCoverage, StormCloudCoverage, G));
		CloudMID->SetScalarParameterValue(CloudStormParam, FMath::Lerp(ClearCloudStorm, StormCloudBlend, G));
	}
	if (PostProcess)
	{
		const float Sat = FMath::Lerp(1.f, StormSaturation, G);
		PostProcess->Settings.bOverride_ColorSaturation = true;
		PostProcess->Settings.ColorSaturation = FVector4(Sat, Sat, Sat, 1.f);
	}
}