#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RunwayLights.generated.h"

class UInstancedStaticMeshComponent;

// Se coloca en el centro del umbral, mirando por la pista (+X), igual que BP_ILSTransmitter
UCLASS()
class FLIGHTDECKAPPROACH_API ARunwayLights : public AActor
{
	GENERATED_BODY()

public:
	ARunwayLights();
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* EdgeLights;       // blancas
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* ThresholdLights;  // verdes
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* EndLights;        // rojas
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* ApproachLights;   // antes del umbral

	UPROPERTY(EditAnywhere, Category="Runway") float LengthM = 3000.f;
	UPROPERTY(EditAnywhere, Category="Runway") float WidthM = 45.f;
	UPROPERTY(EditAnywhere, Category="Runway", meta=(ClampMin="10")) float EdgeSpacingM = 60.f;
	UPROPERTY(EditAnywhere, Category="Runway", meta=(ClampMin="1")) float BarSpacingM = 3.f;   // umbral y final
	UPROPERTY(EditAnywhere, Category="Runway") float ApproachLengthM = 900.f;
	UPROPERTY(EditAnywhere, Category="Runway", meta=(ClampMin="10")) float ApproachSpacingM = 30.f;
	UPROPERTY(EditAnywhere, Category="Runway") float LightScale = 1.f;      // esfera básica = 1 m
	UPROPERTY(EditAnywhere, Category="Runway") float LightHeightCm = 30.f;

private:
	void AddLight(UInstancedStaticMeshComponent* ISM, float XM, float YM) const;
};