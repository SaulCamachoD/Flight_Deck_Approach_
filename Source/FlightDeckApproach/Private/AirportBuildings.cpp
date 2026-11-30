#include "AirportBuildings.h"
#include "Components/InstancedStaticMeshComponent.h"

AAirportBuildings::AAirportBuildings()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	auto MakeISM = [this](FName Name)
	{
		UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(RootComponent);
		return ISM;
	};
	Pavement = MakeISM(TEXT("Pavement"));
	Walls    = MakeISM(TEXT("Walls"));
	Roofs    = MakeISM(TEXT("Roofs"));
	Windows  = MakeISM(TEXT("Windows"));
	Lamps    = MakeISM(TEXT("Lamps"));

	Pavement->SetCastShadow(false);
	Lamps->SetCastShadow(false);
	Lamps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAirportBuildings::Add(UInstancedStaticMeshComponent* ISM, const FVector& LocM, const FVector& SizeM, const FRotator& Rot) const
{
	ISM->AddInstance(FTransform(Rot, LocM * 100.f, SizeM));
}

void AAirportBuildings::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (UInstancedStaticMeshComponent* ISM : { Pavement, Walls, Roofs, Windows, Lamps })
	{
		ISM->ClearInstances();
	}

	// --- Pavimento (20 cm de alto, más bajo que la pista) ---
	Add(Pavement, FVector(1500.f, 120.f, 0.f), FVector(2800.f, 25.f, 0.2f));   // calle de rodaje
	Add(Pavement, FVector(1000.f, 240.f, 0.f), FVector(800.f, 160.f, 0.2f));   // plataforma
	Add(Pavement, FVector(1000.f, 146.25f, 0.f), FVector(25.f, 27.5f, 0.2f));  // rodaje -> plataforma
	for (const float X : { 150.f, 1000.f, 2850.f })                            // pista -> rodaje
	{
		Add(Pavement, FVector(X, 65.f, 0.f), FVector(25.f, 85.f, 0.2f));
	}

	// --- Tres hangares con techo curvo ---
	for (const float X : { 680.f, 780.f, 880.f })
	{
		Add(Walls, FVector(X, 310.f, 9.f), FVector(80.f, 50.f, 18.f));
		// Cilindro acostado a lo largo de X: el tercer valor es el largo
		Add(Roofs, FVector(X, 310.f, 18.f), FVector(14.f, 50.f, 80.f), FRotator(90.f, 0.f, 0.f));
	}

	// --- Terminal de dos pisos ---
	Add(Windows, FVector(1080.f, 305.f, 6.f), FVector(150.f, 35.f, 12.f));
	Add(Walls,   FVector(1080.f, 305.f, 12.5f), FVector(156.f, 41.f, 1.f));

	// --- Torre de control ---
	Add(Walls,   FVector(1220.f, 300.f, 16.f), FVector(8.f, 8.f, 32.f));
	Add(Windows, FVector(1220.f, 300.f, 34.5f), FVector(13.f, 13.f, 5.f));
	Add(Walls,   FVector(1220.f, 300.f, 37.5f), FVector(15.f, 15.f, 1.f));

	// --- Postes de luz de la plataforma ---
	for (float X = 640.f; X <= 1360.f; X += 120.f)
	{
		Add(Walls, FVector(X, 270.f, 9.f), FVector(0.5f, 0.5f, 18.f));
		Add(Lamps, FVector(X, 270.f, 18.3f), FVector(1.2f, 1.2f, 1.2f));
	}
}