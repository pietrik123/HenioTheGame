// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AEnemyPawn.generated.h"

UCLASS()
class HENIOGAMEPROJECT_API AAEnemyPawn : public APawn
{
    GENERATED_BODY()

public:
    // Sets default values for this pawn's properties
    AAEnemyPawn();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol", meta = (ClampMin = "0.0"))
    float PatrolDistance = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol", meta = (ClampMin = "0.0"))
    float Speed = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ActionType")
    FString ActionType = FString(TEXT("Patrol"));

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

public:	
    // Called every frame
    virtual void Tick(float DeltaTime) override;

    // Called to bind functionality to input
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
    FVector PatrolOrigin;
    FVector PatrolDirection;
    FQuat InitialRotation;
    double PatrolPhase = 0.0;

    void handlePatrolActionType(float DeltaTime);
    void handlePlayerChaseActionType(float DeltaTime);
};
