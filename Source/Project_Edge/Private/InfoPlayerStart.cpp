#include "InfoPlayerStart.h"
#include "HealthComponent.h"
#include "InfoBaseEnemy.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionShape.h"
#include "Blueprint/UserWidget.h"
#include "CBaseGameMode.h"

AInfoPlayerStart::AInfoPlayerStart()
{
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;

	PlayerCam = CreateDefaultSubobject<UCameraComponent>(TEXT("PlayerCam"));
	PlayerCam->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	PlayerCam->bUsePawnControlRotation = false;

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->SetPlaneConstraintNormal(FVector(0.f, 0.f, 1.f));
	GetCharacterMovement()->GravityScale = 1.f;
	GetCharacterMovement()->BrakingDecelerationFlying = 2048.f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.f;
}

void AInfoPlayerStart::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->SetMovementMode(MOVE_Flying);

	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	if (GetSprite())
	{
		GetSprite()->OnFinishedPlaying.AddDynamic(this, &AInfoPlayerStart::HandleFlipbookFinished);
	}

	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &AInfoPlayerStart::HandleHealthChanged);
		HealthComponent->OnDeath.AddDynamic(this, &AInfoPlayerStart::HandleDeath);
		LastHealthForEffectCheck = HealthComponent->GetCurrentHealth();
	}
}

void AInfoPlayerStart::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AInfoPlayerStart::Move);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AInfoPlayerStart::Move);
		EnhancedInputComponent->BindAction(DodgeAction, ETriggerEvent::Started, this, &AInfoPlayerStart::Dodge);
		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &AInfoPlayerStart::Attack);
		EnhancedInputComponent->BindAction(MeleeModeAction, ETriggerEvent::Started, this, &AInfoPlayerStart::SwitchToMelee);
		EnhancedInputComponent->BindAction(RangedModeAction, ETriggerEvent::Started, this, &AInfoPlayerStart::SwitchToRanged);
		EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &AInfoPlayerStart::TogglePause);
	}
}

void AInfoPlayerStart::Move(const FInputActionValue& Value)
{
	if (bIsDead)
	{
		return;
	}

	LastMoveInput = Value.Get<FVector2D>();

	if (bIsDodging || bIsAttacking)
	{
		return;
	}

	if (!LastMoveInput.IsNearlyZero())
	{
		AddMovementInput(FVector::ForwardVector, LastMoveInput.Y);
		AddMovementInput(FVector::RightVector, LastMoveInput.X);

		LastFacingInput = LastMoveInput;
		UpdateFacing();

		SetAnimState(EPlayerAnimState::Walk);
	}
	else
	{
		GetCharacterMovement()->StopMovementImmediately();
		SetAnimState(EPlayerAnimState::Idle);
	}
}

void AInfoPlayerStart::Dodge(const FInputActionValue& Value)
{
	if (bIsDead || bIsDodging || !bCanDodge || bIsAttacking)
	{
		return;
	}

	FVector Direction = FVector(LastMoveInput.Y, LastMoveInput.X, 0.f);

	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector();
	}

	Direction.Normalize();

	bIsDodging = true;
	bCanDodge = false;

	LaunchCharacter(Direction * DodgeDistance, true, true);

	SetAnimState(EPlayerAnimState::Dodge);

	GetWorldTimerManager().SetTimer(DodgeCooldownTimerHandle, this, &AInfoPlayerStart::ResetDodgeCooldown, DodgeCooldown, false);
	if (DodgeSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DodgeSound, GetActorLocation());
	}
}

void AInfoPlayerStart::Attack(const FInputActionValue& Value)
{
	if (bIsDead || bIsDodging || bIsAttacking)
	{
		return;
	}

	bIsAttacking = true;

	SetAnimState(CurrentAttackMode == EAttackMode::Melee ? EPlayerAnimState::MeleeAttack : EPlayerAnimState::RangedAttack);

	GetWorldTimerManager().SetTimer(AttackWindupTimerHandle, this, &AInfoPlayerStart::ExecuteAttack, AttackWindupTime, false);
}

void AInfoPlayerStart::ExecuteAttack()
{
	if (bIsDead)
	{
		return;
	}

	const float Range = (CurrentAttackMode == EAttackMode::Melee) ? MeleeAttackRange : RangedAttackRange;
	const float Damage = (CurrentAttackMode == EAttackMode::Melee) ? MeleeAttackDamage : RangedAttackDamage;

	const FVector FacingDirection = (GetActorForwardVector() * LastFacingInput.Y + GetActorRightVector() * LastFacingInput.X).GetSafeNormal();
	const FVector TraceStart = GetActorLocation();
	const FVector TraceEnd = TraceStart + FacingDirection * Range;

	TArray<FHitResult> HitResults;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(50.f);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	if (GetWorld()->SweepMultiByChannel(HitResults, TraceStart, TraceEnd, FQuat::Identity, ECC_Pawn, Sphere, QueryParams))
	{
		for (const FHitResult& Hit : HitResults)
		{
			if (AInfoBaseEnemy* Enemy = Cast<AInfoBaseEnemy>(Hit.GetActor()))
			{
				UGameplayStatics::ApplyDamage(Enemy, Damage, GetController(), this, UDamageType::StaticClass());
			}
		}
	}
}

void AInfoPlayerStart::SwitchToMelee(const FInputActionValue& Value)
{
	if (bIsDead)
	{
		return;
	}

	if (CurrentAttackMode != EAttackMode::Melee)
	{
		CurrentAttackMode = EAttackMode::Melee;
		OnAttackModeChanged(CurrentAttackMode);
	}
}

void AInfoPlayerStart::SwitchToRanged(const FInputActionValue& Value)
{
	if (bIsDead)
	{
		return;
	}

	if (CurrentAttackMode != EAttackMode::Ranged)
	{
		CurrentAttackMode = EAttackMode::Ranged;
		OnAttackModeChanged(CurrentAttackMode);
	}
}

void AInfoPlayerStart::TogglePause()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return; 
	}

	bool bIsCurrentlyPaused = UGameplayStatics::IsGamePaused(this);
	PC->SetPause(!bIsCurrentlyPaused);

	if (!bIsCurrentlyPaused) 
	{
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeGameAndUI());
	}
	else 
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());

	}
}

void AInfoPlayerStart::ResetDodgeCooldown()
{
	bCanDodge = true;
}

void AInfoPlayerStart::UpdateFacing()
{
	if (FMath::IsNearlyZero(LastFacingInput.X) || !GetSprite())
	{
		return;
	}

	const float Direction = LastFacingInput.X > 0.f ? 1.f : -1.f;
	FVector Scale = GetSprite()->GetRelativeScale3D();
	Scale.X = FMath::Abs(Scale.X) * Direction;
	GetSprite()->SetRelativeScale3D(Scale);
}

void AInfoPlayerStart::SetAnimState(EPlayerAnimState NewState)
{
	if (CurrentAnimState == NewState || CurrentAnimState == EPlayerAnimState::Death || !GetSprite())
	{
		return;
	}

	CurrentAnimState = NewState;

	TObjectPtr<UPaperFlipbook> TargetFlipbook = IdleFlipbook;
	bool bLoop = true;

	switch (CurrentAnimState)
	{
	case EPlayerAnimState::Idle:
		TargetFlipbook = IdleFlipbook;
		bLoop = true;
		break;
	case EPlayerAnimState::Walk:
		TargetFlipbook = WalkFlipbook;
		bLoop = true;
		break;
	case EPlayerAnimState::Dodge:
		TargetFlipbook = DodgeFlipbook;
		bLoop = false;
		break;
	case EPlayerAnimState::MeleeAttack:
		TargetFlipbook = MeleeAttackFlipbook;
		bLoop = false;
		break;
	case EPlayerAnimState::RangedAttack:
		TargetFlipbook = RangedAttackFlipbook;
		bLoop = false;
		break;
	case EPlayerAnimState::HitReaction:
		TargetFlipbook = HealthComponent ? HealthComponent->GetHitReactionFlipbook() : nullptr;
		bLoop = false;
		break;
	case EPlayerAnimState::Death:
		TargetFlipbook = HealthComponent ? HealthComponent->GetDeathFlipbook() : nullptr;
		bLoop = false;
		break;
	}

	if (TargetFlipbook)
	{
		GetSprite()->SetFlipbook(TargetFlipbook);
		GetSprite()->SetLooping(bLoop);
		GetSprite()->PlayFromStart();
	}
}

void AInfoPlayerStart::HandleFlipbookFinished()
{
	if (bIsDead)
	{
		return;
	}

	if (CurrentAnimState == EPlayerAnimState::Dodge)
	{
		bIsDodging = false;
	}
	else if (CurrentAnimState == EPlayerAnimState::MeleeAttack || CurrentAnimState == EPlayerAnimState::RangedAttack)
	{
		bIsAttacking = false;
	}
	else if (CurrentAnimState != EPlayerAnimState::HitReaction)
	{
		return;
	}

	SetAnimState(LastMoveInput.IsNearlyZero() ? EPlayerAnimState::Idle : EPlayerAnimState::Walk);
}

void AInfoPlayerStart::HandleHealthChanged(UHealthComponent* HealthComp, float Health, float MaxHealth)
{
	if (bIsDead)
	{
		return;
	}

	if (Health < LastHealthForEffectCheck && !bIsDodging && !bIsAttacking)
	{
		SetAnimState(EPlayerAnimState::HitReaction);
	}

	LastHealthForEffectCheck = Health;
}

void AInfoPlayerStart::HandleDeath(AActor* Killer)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	bIsDodging = false;
	bIsAttacking = false;

	GetWorldTimerManager().ClearTimer(DodgeCooldownTimerHandle);
	GetWorldTimerManager().ClearTimer(AttackWindupTimerHandle);

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	CurrentAnimState = EPlayerAnimState::Death;

	UPaperFlipbook* DeathFlipbook = HealthComponent ? HealthComponent->GetDeathFlipbook() : nullptr;

	if (GetSprite() && DeathFlipbook)
	{
		GetSprite()->SetFlipbook(DeathFlipbook);
		GetSprite()->SetLooping(false);
		GetSprite()->PlayFromStart();
	}
	DisableInput(Cast<APlayerController>(GetController()));
}