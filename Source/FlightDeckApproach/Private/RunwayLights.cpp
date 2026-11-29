#include "RunwayLights.h"
#include "Components/InstancedStaticMeshComponent.h"

ARunwayLights::ARunwayLights()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	auto MakeISM = [this](FName Name)
	{
		UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(RootComponent);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // el tren no debe chocar con ellas
		ISM->SetCastShadow(false);
		return ISM;
	};
	EdgeLights      = MakeISM(TEXT("EdgeLights"));
	ThresholdLights = MakeISM(TEXT("ThresholdLights"));
	EndLights       = MakeISM(TEXT("EndLights"));
	ApproachLights  = MakeISM(TEXT("ApproachLights"));
}

void ARunwayLights::AddLight(UInstancedStaticMeshComponent* ISM, float XM, float YM) const
{
	ISM->AddInstance(FTransform(FRotator::ZeroRotator, FVector(XM * 100.f, YM * 100.f, LightHeightCm), FVector(LightScale)));
}

void ARunwayLights::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	EdgeLights->ClearInstances();
	ThresholdLights->ClearInstances();
	EndLights->ClearInstances();
	ApproachLights->ClearInstances();

	const float HalfW = WidthM * 0.5f;

	// Bordes: un poco por fuera del asfalto, a ambos lados
	for (float X = 0.f; X <= LengthM; X += EdgeSpacingM)
	{
		AddLight(EdgeLights, X, -(HalfW + 3.f));
		AddLight(EdgeLights, X,  (HalfW + 3.f));
	}
	// Barra verde en el umbral y roja al final
	for (float Y = -HalfW; Y <= HalfW; Y += BarSpacingM)
	{
		AddLight(ThresholdLights, -3.f, Y);
		AddLight(EndLights, LengthM + 3.f, Y);
	}
	// Aproximación: barras de 5 luces en el eje, antes del umbral
	for (float X = ApproachSpacingM; X <= ApproachLengthM; X += ApproachSpacingM)
	{
		for (int32 i = -2; i <= 2; ++i)
		{
			AddLight(ApproachLights, -X, i * 1.5f);
		}
	}
}