#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AirportBuildings.generated.h"

class UInstancedStaticMeshComponent;

// Se coloca en el umbral (0,0,0), igual que BP_RunwayLights
UCLASS()
class FLIGHTDECKAPPROACH_API AAirportBuildings : public AActor
{
	GENERATED_BODY()

public:
	AAirportBuildings();
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Pavement;   // cubo
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Walls;      // cubo
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Roofs;      // cilindro
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Windows;    // cubo con ventanas
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Lamps;      // esfera brillante

private:
	// Posición del centro y tamaño, en metros
	void Add(UInstancedStaticMeshComponent* ISM, const FVector& LocM, const FVector& SizeM, const FRotator& Rot = FRotator::ZeroRotator) const;
};