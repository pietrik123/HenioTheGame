// Fill out your copyright notice in the Description page of Project Settings.


#include "AHenioPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "HenioBasePlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

// Sets default values
AAHenioPawn::AAHenioPawn()
{
     // Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;

    CapsuleComponent = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleComponent"));
    RootComponent = CapsuleComponent;
    CapsuleComponent->SetSimulatePhysics(true);
    CapsuleComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CapsuleComponent->SetCollisionObjectType(ECC_Pawn);
    CapsuleComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
    CapsuleComponent->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
    CapsuleComponent->SetGenerateOverlapEvents(true);
    
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 500.0f;
    CameraBoom->bUsePawnControlRotation = false;
    CameraBoom->bInheritPitch = false;
    CameraBoom->bInheritYaw = false;
    CameraBoom->bInheritRoll = false;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    bIsInAir = false;
    bIsRunning = false;
    
}

// Called when the game starts or when spawned
void AAHenioPawn::BeginPlay()
{
    Super::BeginPlay();

    if (CapsuleComponent)
    {
        // Remove first to prevent double-binding if called multiple times
        CapsuleComponent->OnComponentBeginOverlap.RemoveDynamic(this, &AAHenioPawn::OnCapsuleBeginOverlap);
        CapsuleComponent->OnComponentBeginOverlap.AddDynamic(this, &AAHenioPawn::OnCapsuleBeginOverlap);
    }

    UE_LOG(LogTemp, Warning, TEXT("Test log"), *GetNameSafe(this));
    
}

// Called every frame
void AAHenioPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    FVector Velocity = CapsuleComponent->GetPhysicsLinearVelocity();
    const FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.0f);
    if (HorizontalVelocity.SizeSquared() > FMath::Square(MaxMoveSpeed))
    {
        const FVector LimitedHorizontalVelocity = HorizontalVelocity.GetSafeNormal() * MaxMoveSpeed;
        Velocity.X = LimitedHorizontalVelocity.X;
        Velocity.Y = LimitedHorizontalVelocity.Y;
        CapsuleComponent->SetPhysicsLinearVelocity(Velocity);
    }

    // Trace slightly below the capsule bottom to detect ground
    const FVector Start = GetActorLocation();
    const FVector End = Start - FVector(0.f, 0.f, CapsuleComponent->GetScaledCapsuleHalfHeight() + 5.0f);
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    FHitResult Hit;
    const bool bOnGround = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
    bIsInAir = !bOnGround;
}

// Called to bind functionality to input
void AAHenioPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveAxisX"), this, &AAHenioPawn::MoveAxisX);
    PlayerInputComponent->BindAxis(TEXT("MoveAxisY"), this, &AAHenioPawn::MoveAxisY);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &AAHenioPawn::Jump);
}

void AAHenioPawn::OnCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)

{
    if (!HasAuthority() || !IsValid(OtherActor))
    {
        return;
    }

    const bool bHitShark = !bIsHit && OtherActor->ActorHasTag(TEXT("Shark"));
    const bool bCollectedFish = OtherActor->ActorHasTag(TEXT("Fish"));
    if (!bHitShark && !bCollectedFish)
    {
        return;
    }

    AHenioBasePlayerState* PlayerStatePtr = Cast<AHenioBasePlayerState>(GetPlayerState());
    if (!PlayerStatePtr)
    {
        UE_LOG(LogTemp, Warning, TEXT("Pawn %s does not have an AHenioBasePlayerState"), *GetNameSafe(this));
        return;
    }

    if (bHitShark)
    {
        const FVector HitLocation = bFromSweep ? SweepResult.ImpactPoint : OtherActor->GetActorLocation();
        PlayerStatePtr->OnPlayerHit.Broadcast(HitLocation);
        HandleSharkHit();
        return;
    }

    if (!bCollectedFish)
    {
        return;
    }

    ++PlayerStatePtr->FishScore;
    PlayerStatePtr->OnScoreChanged.Broadcast(PlayerStatePtr->FishScore);
}

void AAHenioPawn::MoveAxisX(float Value)
{
    if (bIsHit)
    {
        return;
    }

    CapsuleComponent->AddForce(FVector::ForwardVector * Value * MoveAcceleration, NAME_None, true);
    MoveAxisXValue = Value;
    UpdateMovementState();
}

void AAHenioPawn::MoveAxisY(float Value)
{
    if (bIsHit)
    {
        return;
    }

    CapsuleComponent->AddForce(FVector::RightVector * (-1) * Value * MoveAcceleration, NAME_None, true);
    MoveAxisYValue = Value;
    UpdateMovementState();
}

void AAHenioPawn::UpdateMovementState()
{
    const FVector MovementDirection(MoveAxisXValue, -MoveAxisYValue, 0.0f);
    bIsRunning = !MovementDirection.IsNearlyZero();

    if (bIsRunning)
    {
        SetActorRotation(MovementDirection.Rotation());
    }
}
    
void AAHenioPawn::Jump()
{
    if (bIsHit || bIsInAir)
    {
        return;
    }
    CapsuleComponent->AddImpulse(GetActorUpVector() * 500.0f, NAME_None, true);
}

void AAHenioPawn::HandleSharkHit()
{
    bIsHit = true;
    MoveAxisXValue = 0.0f;
    MoveAxisYValue = 0.0f;
    bIsRunning = false;

    CapsuleComponent->SetPhysicsLinearVelocity(FVector::ZeroVector);
    CapsuleComponent->SetSimulatePhysics(false);
    CapsuleComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetActorHiddenInGame(true);

    GetWorldTimerManager().SetTimer(RestartLevelTimerHandle, this, &AAHenioPawn::RestartCurrentLevel, 2.0f, false);
}

void AAHenioPawn::RestartCurrentLevel()
{
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
