// Fill out your copyright notice in the Description page of Project Settings.


#include "AEnemyPawn.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AAEnemyPawn::AAEnemyPawn()
{
     // Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComponent"));
}

// Called when the game starts or when spawned
void AAEnemyPawn::BeginPlay()
{
    Super::BeginPlay();
    PatrolOrigin = GetActorLocation();
    PatrolDirection = GetActorForwardVector();
    InitialRotation = GetActorQuat();
}

// Called every frame
void AAEnemyPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (ActionType == TEXT("Patrol"))
    {
        handlePatrolActionType(DeltaTime);
    }
    else if (ActionType == TEXT("PlayerChase"))
    {
        handlePlayerChaseActionType(DeltaTime);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Unsupported ActionType %s"), *ActionType);
    }

}

// Called to bind functionality to input
void AAEnemyPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    
}

void AAEnemyPawn::handlePatrolActionType(float DeltaTime)
{
    if (PatrolDistance <= 0.0f || Speed <= 0.0f || DeltaTime <= 0.0f)
    {
        return;
    }
    
    const double Distance = PatrolDistance;
    PatrolPhase = FMath::Fmod(PatrolPhase + static_cast<double>(Speed) * DeltaTime, 4.0 * Distance);
    
    const bool bMovingBackward = PatrolPhase >= Distance && PatrolPhase < 3.0 * Distance;
    const double Offset = PatrolPhase < Distance
        ? PatrolPhase
        : (bMovingBackward ? 2.0 * Distance - PatrolPhase : PatrolPhase - 4.0 * Distance);
    SetActorLocation(PatrolOrigin + PatrolDirection * Offset);
    SetActorRotation(bMovingBackward ? InitialRotation * FQuat(FVector::UpVector, PI) : InitialRotation);
}

void AAEnemyPawn::handlePlayerChaseActionType(float DeltaTime)
{
    if (Speed <= 0.0f || DeltaTime <= 0.0f)
    {
        return;
    }

    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!PlayerPawn)
    {
        return;
    }

    const FVector EnemyLocation = GetActorLocation();
    FVector DirectionToPlayer = PlayerPawn->GetActorLocation() - EnemyLocation;
    DirectionToPlayer.Z = 0.0f;

    constexpr float ChaseDistance = 500.0f;
    if (DirectionToPlayer.SizeSquared() > FMath::Square(ChaseDistance))
    {
        return;
    }

    const FVector MovementDirection = DirectionToPlayer.GetSafeNormal();
    if (MovementDirection.IsNearlyZero())
    {
        return;
    }

    SetActorRotation(MovementDirection.Rotation());
    SetActorLocation(EnemyLocation + MovementDirection * Speed * DeltaTime);
}
