// Fill out your copyright notice in the Description page of Project Settings.


#include "AircraftPawn.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Components/SkeletalMeshComponent.h"
#include "InputActionValue.h"
#include "GameFramework/PlayerController.h"
#include "ILSComponent.h"
#include "Engine/Engine.h"
#include "DrawDebugHelpers.h"
#include "FlightInstrumentWidget.h"
#include "WindSubsystem.h"
#include "LandingScoreComponent.h"
#include "Blueprint/UserWidget.h"
#include "FDAGameMode.h"
#include "ILSTransmitter.h"
#include "Particles/ParticleSystemComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"

// Sets default values
AAircraftPawn::AAircraftPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
    
    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    AirframeMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("AirframeMesh"));
    AirframeMesh->SetupAttachment(Root);
    AirframeMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    AirframeMesh->SetCollisionResponseToAllChannels(ECR_Block);
    EngineFlameL = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("EngineFlameL"));
    EngineFlameL->SetupAttachment(AirframeMesh, TEXT("lf_thruster_jnt"));

    EngineFlameR = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("EngineFlameR"));
    EngineFlameR->SetupAttachment(AirframeMesh, TEXT("rt_thruster_jnt"));
    
    auto MakeEngineLight = [this](FName Name, FName Bone)
    {
        UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(Name);
        Light->SetupAttachment(AirframeMesh, Bone);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetLightColor(FLinearColor(0.35f, 0.5f, 1.f));   // azul de postcombustión
        Light->SetAttenuationRadius(800.f);
        Light->SetCastShadows(false);                           // barato
        return Light;
    };
    EngineLightL = MakeEngineLight(TEXT("EngineLightL"), TEXT("lf_thruster_jnt"));
    EngineLightR = MakeEngineLight(TEXT("EngineLightR"), TEXT("rt_thruster_jnt"));
    WreckMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WreckMesh"));
    WreckMesh->SetupAttachment(Root);
    WreckMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WreckMesh->SetHiddenInGame(true);

    WreckFire = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("WreckFire"));
    WreckFire->SetupAttachment(WreckMesh);
    WreckFire->bAutoActivate = false;   // solo al chocar
    WreckFire->SetUsingAbsoluteRotation(true);   // el humo sube recto aunque los restos estén inclinados
   
    auto MakeAudio = [this, Root](FName Name)
    {
        UAudioComponent* Audio = CreateDefaultSubobject<UAudioComponent>(Name);
        Audio->SetupAttachment(Root);
        Audio->bAutoActivate = false;   // arrancan en BeginPlay
        return Audio;
    };
    EngineAudio = MakeAudio(TEXT("EngineAudio"));
    WindAudio   = MakeAudio(TEXT("WindAudio"));
    RainAudio   = MakeAudio(TEXT("RainAudio"));
    
    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(Root);        // ← al Root, no al mesh
    SpringArm->TargetArmLength = 1200.f;
    SpringArm->SocketOffset = FVector(0.f, 0.f, 300.f);
    SpringArm->bEnableCameraLag = true;
    SpringArm->CameraLagSpeed = 8.f;
    SpringArm->bInheritRoll = false;
    SpringArm->bDoCollisionTest = false;
    
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm);
    
    // Lluvia y estelas viven alrededor de la cámara (Local Space en el Niagara)
    RainFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RainFX"));
    RainFX->SetupAttachment(Camera);
    WindFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("WindFX"));
    WindFX->SetupAttachment(Camera);
    
    ILS = CreateDefaultSubobject<UILSComponent>(TEXT("ILS"));
    LandingScore = CreateDefaultSubobject<ULandingScoreComponent>(TEXT("LandingScore"));
    MainGearContact = CreateDefaultSubobject<USceneComponent>(TEXT("MainGearContact"));
    MainGearContact->SetupAttachment(Root);
    AutoPossessPlayer = EAutoReceiveInput::Player0; 

}

void AAircraftPawn::SetInstrumentsVisible(bool bVisible)
{
    if (InstrumentsWidget)
    {
        InstrumentsWidget->SetVisibility(bVisible ? ESlateVisibility::SelfHitTestInvisible: ESlateVisibility::Collapsed);
    }
}

// Called when the game starts or when spawned
void AAircraftPawn::BeginPlay()
{
	Super::BeginPlay();
    // Estado inicial seguro: avión intacto, sin restos ni fuego
    AirframeMesh->SetHiddenInGame(false, true);
    WreckMesh->SetHiddenInGame(true);
    WreckFire->Deactivate();
    // Arranca sobre la senda: la velocidad baja a -3° y la nariz queda 0.8° por encima (AoA de equilibrio)
    FRotator StartRot = GetActorRotation();
    StartRot.Pitch = StartPitchDeg;
    SetActorRotation(StartRot);

    FRotator PathRot = StartRot;
    PathRot.Pitch = StartFlightPathDeg;
    Velocity = PathRot.Vector() * (StartSpeedKnots / 1.94384f) * 100.f;
    
    if (const UWindSubsystem* Wind = GetWorld()->GetSubsystem<UWindSubsystem>())
    {
        Velocity += Wind->GetWindVelocity();
    }
    bGearCommandDown = bStartGearDown;
    GearExtension = bStartGearDown ? 1.f : 0.f;
    ThrottleTarget = Throttle;
    
    // --- Audio ---
    EngineAudio->Play();
    WindAudio->SetVolumeMultiplier(0.f);   // UpdateAudio lo sube según el viento
    WindAudio->Play();
    if (const UWindSubsystem* Weather = GetWorld()->GetSubsystem<UWindSubsystem>(); Weather && Weather->IsRaining())
    {
        RainAudio->FadeIn(2.f, RainVolume);
    }
    
    SetupForController();
	
}

void AAircraftPawn::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();

    // En el Retry, BeginPlay corre ANTES de poseer: aquí llega el controller
    if (HasActorBegunPlay())
    {
        SetupForController();
    }
}

void AAircraftPawn::SetupForController()
{
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;   // también se llama al hacer UnPossess, con controller nulo

    if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
        ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
    {
        if (FlightMappingContext)
        {
            Subsystem->AddMappingContext(FlightMappingContext, 0);
        }
    }

    // Solo un HUD por avión
    if (InstrumentsWidgetClass && !InstrumentsWidget)
    {
        InstrumentsWidget = CreateWidget<UFlightInstrumentWidget>(PC, InstrumentsWidgetClass);
        if (InstrumentsWidget)
        {
            InstrumentsWidget->AddToViewport();
        }
    }
}

void AAircraftPawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // Al destruir el avión (Retry) se va su HUD con él
    if (InstrumentsWidget)
    {
        InstrumentsWidget->RemoveFromParent();
        InstrumentsWidget = nullptr;
    }
    Super::EndPlay(EndPlayReason);
}

bool AAircraftPawn::IsRunway(const FHitResult& Hit) const
{
    const AActor* HitActor = Hit.GetActor();
    const UPrimitiveComponent* HitComp = Hit.GetComponent();
    return (HitActor && HitActor->ActorHasTag(RunwayTag))
        || (HitComp && HitComp->ComponentHasTag(RunwayTag));
}

void AAircraftPawn::HandleTouchdown(const FHitResult& Hit, const FVector& GearOffset)
{
    SetActorLocation(Hit.Location - GearOffset);
    if (!IsGearDown()) { Crash(ECrashReason::GearUp); return; }
    FTouchdownData Data;
    Data.VerticalSpeedFPM = GetVerticalSpeedFPM();
    Data.RollDeg          = GetRollDeg();
    Data.PitchDeg         = GetPitchDeg();
    Data.AirspeedKnots    = GetAirspeedKnots();
    Data.Location         = GetActorLocation();

    UE_LOG(LogTemp, Warning, TEXT("TOUCHDOWN on %s — VS: %.0f fpm | Roll: %.1f | Pitch: %.1f | IAS: %.0f kt"),
        *GetNameSafe(Hit.GetActor()), Data.VerticalSpeedFPM, Data.RollDeg, Data.PitchDeg, Data.AirspeedKnots);

    if (!IsRunway(Hit))                                 { Crash(ECrashReason::OffRunway);     return; }
    if (-Data.VerticalSpeedFPM > MaxTouchdownSinkFPM)   { Crash(ECrashReason::HardLanding);   return; }
    if (FMath::Abs(Data.RollDeg) > MaxTouchdownBankDeg) { Crash(ECrashReason::ExcessiveBank); return; }
    if (Data.PitchDeg < MinTouchdownPitchDeg)           { Crash(ECrashReason::NoseFirst);     return; }

    Velocity.Z = 0.f;
    State = EAircraftState::Rolling;
    OnTouchdown.Broadcast(Data);
}

void AAircraftPawn::Crash(ECrashReason Reason)
{
    if (State == EAircraftState::Crashed) return;

    State = EAircraftState::Crashed;
    Velocity = FVector::ZeroVector;
    Throttle = ThrottleTarget = 0.f;
    EngineAudio->FadeOut(0.3f, 0.f);   

    UE_LOG(LogTemp, Error, TEXT("CRASH — %s"), *UEnum::GetValueAsString(Reason));
    OnCrash.Broadcast(Reason);
    
    if (Reason != ECrashReason::OutOfBounds)
    {
        ShowWreck();
    }

}

void AAircraftPawn::ShowWreck()
{
    // Conservar parte del ángulo del impacto, sin pasar de WreckMaxTiltDeg
    const FRotator Impact = GetActorRotation();
    const float Pitch = FMath::Clamp(Impact.Pitch * WreckKeepAngle, -WreckMaxTiltDeg, WreckMaxTiltDeg);
    const float Roll  = FMath::Clamp(Impact.Roll  * WreckKeepAngle, -WreckMaxTiltDeg, WreckMaxTiltDeg);
    SetActorRotation(FRotator(Pitch, Impact.Yaw, Roll));

    // Bajar el origen del actor hasta el suelo (en el BP los restos tocan Z = 0)
    if (bWreckSnapToGround)
    {
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(this);
        FHitResult Hit;
        const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 500.f);
        const FVector End   = GetActorLocation() - FVector(0.f, 0.f, 5000.f);
        if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params))
        {
            SetActorLocation(Hit.Location);
        }
    }

    AirframeMesh->SetHiddenInGame(true, true);   // true, true = también sus hijos (llamas y luces)
    WreckMesh->SetHiddenInGame(false);
    WreckFire->SetWorldRotation(FRotator::ZeroRotator);   // humo y fuego siempre hacia arriba
    WreckFire->Activate(true);
    
    if (CrashSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, CrashSound, GetActorLocation());
    }
}

void AAircraftPawn::UpdateAudio()
{
    if (State == EAircraftState::Crashed) return;   // Crash() ya apagó el motor; el viento se queda

    EngineAudio->SetVolumeMultiplier(FMath::Lerp(EngineVolumeRange.X, EngineVolumeRange.Y, Throttle));
    EngineAudio->SetPitchMultiplier(FMath::Lerp(EnginePitchRange.X, EnginePitchRange.Y, Throttle));

    if (const UWindSubsystem* Wind = GetWorld()->GetSubsystem<UWindSubsystem>())
    {
        // GetSpeedKt incluye la ráfaga del momento: el viento "sopla" en el audio
        const float Strength = FMath::GetMappedRangeValueClamped(WindAudioKtRange, FVector2D(0.f, 1.f), Wind->GetSpeedKt());
        WindAudio->SetVolumeMultiplier(Strength);
        WindAudio->SetPitchMultiplier(FMath::Lerp(0.9f, 1.1f, Strength));
    }
}

void AAircraftPawn::UpdateWeatherFX()
{
    const UWindSubsystem* Weather = GetWorld()->GetSubsystem<UWindSubsystem>();
    if (!Weather) return;

    // Cómo se mueve el aire visto desde la cámara: el viento menos lo que avanzamos
    const FVector AirRel = Weather->GetWindVelocity() - Velocity;
    const FTransform& CamXform = Camera->GetComponentTransform();

    // Lluvia: el aire relativo más la caída, pasado al espacio de la cámara
    RainFX->SetVariableFloat(TEXT("SpawnRate"), Weather->IsRaining() ? RainSpawnRate : 0.f);
    RainFX->SetVariableVec3(TEXT("RelVelocity"),
        CamXform.InverseTransformVectorNoScale(AirRel + FVector(0.f, 0.f, -RainFallSpeed)));

    // Estelas: más cuanto más fuerte el viento (ráfaga incluida); ninguna con el avión estrellado
    const float Strength = (State == EAircraftState::Crashed) ? 0.f
        : FMath::GetMappedRangeValueClamped(WindFXKtRange, FVector2D(0.f, 1.f), Weather->GetSpeedKt());
    WindFX->SetVariableFloat(TEXT("SpawnRate"), MaxStreakSpawnRate * Strength);
    WindFX->SetVariableVec3(TEXT("RelVelocity"), CamXform.InverseTransformVectorNoScale(AirRel));
}

void AAircraftPawn::CheckStillOnRunway()
{
    // Trace corto hacia abajo desde el tren: si ya no hay pista debajo, se salió
    const FVector Start = MainGearContact->GetComponentLocation() + FVector(0.f, 0.f, 50.f);
    const FVector End   = Start - FVector(0.f, 0.f, 300.f);

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    FHitResult Hit;
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params);

    if (!bHit || !IsRunway(Hit))
    {
        Crash(ECrashReason::RunwayExcursion);
    }
}

float AAircraftPawn::GetBoundsUsage() const
{
    const AILSTransmitter* T = ILS ? ILS->GetTransmitter() : nullptr;
    if (!T) return 0.f;

    // Espacio de la pista: X = cm pasado el umbral, Y = cm laterales (1 NM = 185200 cm)
    const FVector Local = T->GetActorTransform().InverseTransformPosition(GetActorLocation());

    const float Past     = Local.X / (RunwayLengthM * 100.f);                              // negativo antes del umbral
    const float Distance = FVector2D(Local.X, Local.Y).Size() / (MaxDistanceNM * 185200.f);
    const float Lateral  = FMath::Abs(Local.Y) / (MaxLateralNM * 185200.f);
    const float Altitude = GetAltitudeFeet() / MaxAltitudeFt;

    return FMath::Max(FMath::Max(Past, Distance), FMath::Max(Lateral, Altitude));
}

void AAircraftPawn::CheckOutOfBounds()
{
    // Por debajo del mundo, o fuera de la zona de aproximación
    if (GetActorLocation().Z < MinWorldZ || GetBoundsUsage() > 1.f)
    {
        Crash(ECrashReason::OutOfBounds);
    }
}

void AAircraftPawn::ApplyFlightForces(float DeltaTime)
{
	const FVector Fwd = GetActorForwardVector();
    const FVector Up  = GetActorUpVector();

    FVector WindMS = FVector::ZeroVector;
    if (const UWindSubsystem* Wind = GetWorld()->GetSubsystem<UWindSubsystem>())
    {
        WindMS = Wind->GetWindVelocity() * 0.01f;
    }
    const FVector VelMS = Velocity * 0.01f - WindMS;
    const float Speed = VelMS.Size();
    DebugSpeed = Speed; 
    // --- Ángulo de ataque (AoA): ángulo entre el eje longitudinal y el vector velocidad,
    // proyectado en el plano vertical del avión ---
    float AoADeg = 0.f;
    if (Speed > 1.f)
    {
        const FVector VelDir = VelMS.GetSafeNormal();
        const float SinAoA = FVector::DotProduct(FVector::CrossProduct(VelDir, Fwd),GetActorRightVector());
        DebugSinAoA = SinAoA;
        AoADeg = -FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(SinAoA, -1.f, 1.f)));
    }
    DebugAoA = AoADeg;
    // --- Presión dinámica: q = 0.5 * rho * V^2 ---
    const float Rho = 1.225f; // densidad del aire a nivel del mar, kg/m^3
    const float Q = 0.5f * Rho * Speed * Speed;
    DebugQ = Q; 
    // --- Sustentación: CL crece linealmente con AoA hasta la pérdida (~15°) ---
    const float StallAoA = 15.f;
    float CL = LiftCoefficient * (AoADeg / 10.f);
    if (FMath::Abs(AoADeg) > StallAoA)
    {
        // Pérdida: la sustentación cae bruscamente. Simple pero se SIENTE.
        CL *= FMath::Max(0.f, 1.f - (FMath::Abs(AoADeg) - StallAoA) * 0.15f);
    }
    DebugCL = CL; 
    const float LiftN = Q * WingAreaM2 * CL;
    DebugLiftN = LiftN;

    // --- Arrastre: parásito + inducido (el inducido crece con CL^2) ---
    const float CD = DragCoefficient + InducedDragFactor * CL * CL;
    const float DragN = Q * WingAreaM2 * CD;
    DebugDragN = DragN;
    // --- Empuje ---
    const float ThrustN = Throttle * MaxThrustN;
    DebugThrustN = ThrustN;
    // --- Suma de fuerzas (Newtons) → aceleración (m/s^2) ---
    FVector ForceN = FVector::ZeroVector;
    ForceN += Fwd * ThrustN;
    ForceN += Up * LiftN;
    if (Speed > 0.1f)
    {
        ForceN -= VelMS.GetSafeNormal() * DragN;
    }
    ForceN += FVector(0, 0, -9.81f * MassKg); // gravedad

    // Fuerza lateral: si el aire te llega de lado (derrape), el fuselaje te empuja a alinearte
    if (Speed > 1.f)
    {
        const FVector Right = GetActorRightVector();
        const float SideSpeed = FVector::DotProduct(VelMS, Right);
        ForceN -= Right * (Q * WingAreaM2 * SideForceCoefficient * (SideSpeed / Speed));
    }    

    const FVector AccelMS2 = ForceN / MassKg;

    // Integración semi-implícita: primero velocidad, luego posición
    Velocity += AccelMS2 * DeltaTime * 100.f; // de vuelta a cm/s

    const FVector Start = GetActorLocation();
    const FVector Delta = Velocity * DeltaTime;
    const FVector End = Start + Delta;

    FHitResult GroundHit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    
    const FVector GearStart = MainGearContact->GetComponentLocation();
    const FVector GearEnd = GearStart + Delta;

    if (bDrawDebug)
    {
        DrawDebugLine(GetWorld(), GearStart, GearEnd, FColor::Red, false, 0.f, 0, 2.f);
    }

    if (GetWorld()->LineTraceSingleByChannel(GroundHit, GearStart, GearEnd, ECC_WorldStatic, Params))
    {
        HandleTouchdown(GroundHit, GearStart - Start);
        return;
    }
    
    FHitResult BodyHit;
    if (GetWorld()->LineTraceSingleByChannel(BodyHit, Start, End, ECC_WorldStatic, Params))
    {
        SetActorLocation(BodyHit.Location);
        Crash(ECrashReason::Collision);
        return;
    }

    AddActorWorldOffset(Delta, false);
}

void AAircraftPawn::ApplyRotationInput(float DeltaTime)
{
    FRotator Delta(PitchInput * PitchRateDeg * DeltaTime,
                   0.f,
                   RollInput * RollRateDeg * DeltaTime);
    AddActorLocalRotation(Delta);

    // Yaw coordinado: el avión "sigue" suavemente al banking (giro coordinado de mentira)
    const float RollDeg = GetActorRotation().Roll;
    const float YawRate = FMath::Sin(FMath::DegreesToRadians(RollDeg)) * YawRateDeg;
    AddActorWorldRotation(FRotator(0.f, YawRate * DeltaTime, 0.f));
}

void AAircraftPawn::ApplyGroundRoll(float DeltaTime)
{
    // Nivelar la actitud y alinear el morro con la trayectoria (quita el crab al tocar)
    FRotator R = GetActorRotation();
    R.Pitch = FMath::FInterpTo(R.Pitch, 0.f, DeltaTime, 3.f);
    R.Roll  = FMath::FInterpTo(R.Roll,  0.f, DeltaTime, 3.f);
    if (Velocity.SizeSquared2D() > 1.f)
    {
        // FixedTurn gira a velocidad constante y maneja el salto 359° → 0°
        R.Yaw = FMath::FixedTurn(R.Yaw, Velocity.Rotation().Yaw, GroundAlignRateDeg * DeltaTime);
    }
    SetActorRotation(R);

    // Fricción de rodadura + frenos (throttle bajo = más freno)
    const float DecelMS2 = RollingFrictionMS2 + BrakeDecelMS2 * (1.f - Throttle);
    const float SpeedCMS = Velocity.Size2D();
    const float NewSpeed = FMath::Max(0.f, SpeedCMS - DecelMS2 * 100.f * DeltaTime);

    if (NewSpeed > 1.f)
    {
        // Seguimos la trayectoria con la que tocamos: si tocaste derivando, sigues derivando
        Velocity = Velocity.GetSafeNormal2D() * NewSpeed;
        AddActorWorldOffset(Velocity * DeltaTime, false);
        CheckStillOnRunway();
    }
    else
    {
        Velocity = FVector::ZeroVector;
        State = EAircraftState::Stopped;
        UE_LOG(LogTemp, Warning, TEXT("STOPPED — aterrizaje completado"));
        OnStopped.Broadcast();
    }
}

void AAircraftPawn::OnPitch(const FInputActionValue& Value)
{
    PitchInput = Value.Get<float>();
}

void AAircraftPawn::OnRoll(const FInputActionValue& Value)
{
    RollInput = Value.Get<float>();
}

void AAircraftPawn::OnThrottle(const FInputActionValue& Value)
{
    const float Dt = GetWorld()->GetDeltaSeconds();
    ThrottleTarget = FMath::Clamp(ThrottleTarget + Value.Get<float>() * ThrottleRatePerSec * Dt, 0.f, 1.f);
}

void AAircraftPawn::OnPause()
{
    if (AFDAGameMode* GM = GetWorld()->GetAuthGameMode<AFDAGameMode>())
    {
        GM->TogglePause();
    }
}


void AAircraftPawn::OnGear()
{
    if (State != EAircraftState::Airborne) return;   // en tierra no se sube el tren
    bGearCommandDown = !bGearCommandDown;
}

void AAircraftPawn::UpdateGear(float DeltaTime)
{
    const float Target = bGearCommandDown ? 1.f : 0.f;
    GearExtension = FMath::FInterpConstantTo(GearExtension, Target, DeltaTime, 1.f / FMath::Max(GearTransitSeconds, 0.1f));
}

void AAircraftPawn::UpdateEngineFlames()
{
    const bool bOn = State != EAircraftState::Crashed && Throttle > FlameMinThrottle;

    // 0 en el throttle mínimo, 1 al máximo
    const float T = FMath::GetMappedRangeValueClamped(FVector2D(FlameMinThrottle, 1.f), FVector2D(0.f, 1.f), Throttle);
    // Ruido suave para que la llama no se vea congelada
    const float Flicker = 1.f + FlameFlicker * FMath::PerlinNoise1D(GetWorld()->GetTimeSeconds() * 12.f);
    const FVector Scale = FMath::Lerp(FlameIdleScale, FlameMaxScale, T) * Flicker;

    for (UParticleSystemComponent* Flame : { EngineFlameL, EngineFlameR })
    {
        if (!Flame) continue;

        // Ocultar en vez de desactivar: los conos de malla se crean una sola vez
        // y no vuelven a aparecer si el sistema se reinicia
        Flame->SetVisibility(bOn);
        Flame->SetRelativeScale3D(Scale);
    }
    
    // Con 20 % de luz en ralentí, 100 % al máximo, y apagada si no hay llama
    const float LightCd = bOn ? EngineLightMaxCandelas * FMath::Lerp(0.2f, 1.f, T) * Flicker : 0.f;
    for (UPointLightComponent* Light : { EngineLightL, EngineLightR })
    {
        if (Light) Light->SetIntensity(LightCd);
    }
}

void AAircraftPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
    UpdateGear(DeltaTime);
    UpdateEngineFlames();
    UpdateAudio();
    UpdateWeatherFX();
    Throttle = FMath::FInterpConstantTo(Throttle, ThrottleTarget, DeltaTime, ThrottleResponse);
    switch (State)
    {
    case EAircraftState::Airborne:
        ApplyRotationInput(DeltaTime);
        ApplyFlightForces(DeltaTime);
        // ApplyFlightForces puede haber cambiado el estado (toque o choque)
        if (State == EAircraftState::Airborne) CheckOutOfBounds();
        break;
    case EAircraftState::Rolling:
        ApplyGroundRoll(DeltaTime);
        break;
    default: // Stopped / Crashed: quieto
        break;
    }
    
    if (GEngine && bShowDebugText)
    {
        const float WeightN = MassKg * 9.81f;
        const float LiftRatio = (WeightN > 0.f) ? DebugLiftN / WeightN : 0.f;

        GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Cyan,
            FString::Printf(TEXT(
                "IAS: %.0f kt | ALT: %.0f ft | VS: %.0f fpm | THR: %.2f\n"
                "AoA: %.2f deg | Pitch: %.1f | Roll: %.1f\n"
                "LIFT: %.0f N  vs  PESO: %.0f N   (ratio %.2f)\n"
                "Thrust: %.0f N | Drag: %.0f N\n"
                "Q: %.0f | CL: %.4f | SinAoA-raw: %.4f | Speed(m/s): %.1f\n"    
                "PitchInput: %.2f | RollInput: %.2f\n"
                "State: %s"),
                GetAirspeedKnots(), GetAltitudeFeet(), GetVerticalSpeedFPM(), Throttle,
                DebugAoA, GetPitchDeg(), GetRollDeg(),
                DebugLiftN, WeightN, LiftRatio,
                DebugThrustN, DebugDragN,
                DebugQ, DebugCL, DebugSinAoA, DebugSpeed,                          
                PitchInput, RollInput,
                *UEnum::GetValueAsString(State)));
    }
    
    if (GEngine && bShowDebugText && ILS && ILS->IsSignalValid())
    {
        const float Loc = ILS->GetLocalizerDeviationDeg();
        const float GS  = ILS->GetGlideslopeDeviationDeg();

        GEngine->AddOnScreenDebugMessage(2, 0.f, FColor::Yellow,
            FString::Printf(TEXT(
                "ILS  DME: %.2f NM\n"
                "LOC: %+.2f deg (%s)  [aguja %+.2f]\n"
                "GS:  %+.2f deg (%s)  [aguja %+.2f]"),
                ILS->GetDistanceNM(),
                Loc, Loc > 0 ? TEXT("estas a la DER, corrige izq") : TEXT("estas a la IZQ, corrige der"),
                ILS->GetLocalizerNormalized(),
                GS, GS > 0 ? TEXT("ALTO, baja") : TEXT("BAJO, sube"),
                ILS->GetGlideslopeNormalized()));
    }

}

// Called to bind functionality to input
void AAircraftPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
    
    if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EIC->BindAction(PitchAction, ETriggerEvent::Triggered, this, &AAircraftPawn::OnPitch);
        EIC->BindAction(PitchAction, ETriggerEvent::Completed, this, &AAircraftPawn::OnPitch);

        EIC->BindAction(RollAction, ETriggerEvent::Triggered, this, &AAircraftPawn::OnRoll);
        EIC->BindAction(RollAction, ETriggerEvent::Completed, this, &AAircraftPawn::OnRoll);

        EIC->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AAircraftPawn::OnThrottle);
        
        if (PauseAction)
        {
            EIC->BindAction(PauseAction, ETriggerEvent::Started, this, &AAircraftPawn::OnPause);
        }
        
        if (GearAction)
        {
            EIC->BindAction(GearAction, ETriggerEvent::Started, this, &AAircraftPawn::OnGear);
        }
    }

}

float AAircraftPawn::GetAirspeedKnots() const
{
    // En vuelo, la velocidad que importa es respecto al aire (IAS)
    FVector AirVel = Velocity;
    if (State == EAircraftState::Airborne)
    {
        if (const UWorld* World = GetWorld())
        {
            if (const UWindSubsystem* Wind = World->GetSubsystem<UWindSubsystem>())
            {
                AirVel -= Wind->GetWindVelocity();
            }
        }
    }
    return AirVel.Size() * 0.01f * 1.94384f;
}

float AAircraftPawn::GetVerticalSpeedFPM() const
{
    return Velocity.Z * 0.01f * 196.85f;
}

float AAircraftPawn::GetAltitudeFeet() const
{
    return GetActorLocation().Z * 0.01f * 3.28084f;
}

