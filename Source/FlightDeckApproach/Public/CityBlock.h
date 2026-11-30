#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityBlock.generated.h"

class UInstancedStaticMeshComponent;

// Ciudad de fondo: cubos instanciados, más altos hacia el centro
UCLASS()
class FLIGHTDECKAPPROACH_API ACityBlock : public AActor
{
	GENERATED_BODY()

public:
	ACityBlock();
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Buildings;

	UPROPERTY(EditAnywhere, Category="City") int32 Seed = 7;
	UPROPERTY(EditAnywhere, Category="City", meta=(ClampMin="200")) float RadiusM = 2000.f;
	UPROPERTY(EditAnywhere, Category="City", meta=(ClampMin="60")) float CellM = 120.f;
	UPROPERTY(EditAnywhere, Category="City") float MinHeightM = 15.f;
	UPROPERTY(EditAnywhere, Category="City") float MaxHeightM = 260.f;
	UPROPERTY(EditAnywhere, Category="City", meta=(ClampMin="0", ClampMax="1")) float Density = 0.8f;
};