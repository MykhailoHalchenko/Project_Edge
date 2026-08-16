#include "InfoBaseEnemy.h"
#include "HealthComponent.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "CBaseGameMode.h"

AInfoBaseEnemy::AInfoBaseEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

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

void AInfoBaseEnemy::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	GetCharacterMovement()->MaxFlySpeed = MoveSpeed;

	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &AInfoBaseEnemy::HandleHealthChanged);
		HealthComponent->OnDeath.AddDynamic(this, &AInfoBaseEnemy::HandleDeath);
		LastHealthForEffectCheck = HealthComponent->GetCurrentHealth();
	}

	if (GetSprite())
	{
		GetSprite()->OnFinishedPlaying.AddDynamic(this, &AInfoBaseEnemy::HandleFlipbookFinished);
	}

	SetEnemyState(EEnemyState::Idle);
}

void AInfoBaseEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDead || CurrentState == EEnemyState::HitReaction)
	{
		return;
	}

	if (!TargetPlayer)
	{
		TryFindTarget();
		return;
	}

	const float DistanceToTarget = FVector::Dist(GetActorLocation(), TargetPlayer->GetActorLocation());

	if (DistanceToTarget > LoseTargetRadius)
	{
		TargetPlayer = nullptr;
		SetEnemyState(EEnemyState::Idle);
		return;
	}

	if (DistanceToTarget <= AttackRange)
	{
		GetCharacterMovement()->StopMovementImmediately();
		PerformAttack();
	}
	else if (!bIsAttackWindingUp)
	{
		SetEnemyState(EEnemyState::Chase);
		MoveTowardsTarget(DeltaTime);
	}
}

void AInfoBaseEnemy::TryFindTarget()
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);

	if (!PlayerPawn)
	{
		return;
	}

	const float DistanceToPlayer = FVector::Dist(GetActorLocation(), PlayerPawn->GetActorLocation());

	if (DistanceToPlayer <= DetectionRadius)
	{
		TargetPlayer = PlayerPawn;
		SetEnemyState(EEnemyState::Chase);
	}
}

void AInfoBaseEnemy::MoveTowardsTarget(float DeltaTime)
{
	if (!TargetPlayer)
	{
		return;
	}

	FVector Direction = TargetPlayer->GetActorLocation() - GetActorLocation();
	Direction.Z = 0.f;
	Direction.Normalize();

	AddMovementInput(Direction, 1.f);
	UpdateFacing(Direction);
}

void AInfoBaseEnemy::PerformAttack()
{
	if (!bCanAttack || bIsAttackWindingUp)
	{
		return;
	}

	bCanAttack = false;
	bIsAttackWindingUp = true;

	SetEnemyState(EEnemyState::Attack);

	GetWorldTimerManager().SetTimer(AttackWindupTimerHandle, this, &AInfoBaseEnemy::ExecuteAttack, AttackWindupTime, false);
}

void AInfoBaseEnemy::ExecuteAttack()
{
	bIsAttackWindingUp = false;

	if (TargetPlayer && !bIsDead)
	{
		const float DistanceToTarget = FVector::Dist(GetActorLocation(), TargetPlayer->GetActorLocation());

		if (DistanceToTarget <= AttackRange * 1.5f)
		{
			UGameplayStatics::ApplyDamage(TargetPlayer, AttackDamage, GetController(), this, UDamageType::StaticClass());
		}
	}

	GetWorldTimerManager().SetTimer(AttackCooldownTimerHandle, this, &AInfoBaseEnemy::ResetAttackCooldown, AttackCooldown, false);
}

void AInfoBaseEnemy::ResetAttackCooldown()
{
	bCanAttack = true;
}

void AInfoBaseEnemy::UpdateFacing(const FVector& Direction)
{
	if (FMath::IsNearlyZero(Direction.X) || !GetSprite())
	{
		return;
	}

	const float FacingSign = Direction.X > 0.f ? 1.f : -1.f;
	FVector Scale = GetSprite()->GetRelativeScale3D();
	Scale.X = FMath::Abs(Scale.X) * FacingSign;
	GetSprite()->SetRelativeScale3D(Scale);
}

void AInfoBaseEnemy::SetEnemyState(EEnemyState NewState)
{
	if (CurrentState == NewState || CurrentState == EEnemyState::Death || !GetSprite())
	{
		return;
	}

	CurrentState = NewState;

	TObjectPtr<UPaperFlipbook> TargetFlipbook = IdleFlipbook;
	bool bLoop = true;

	switch (CurrentState)
	{
	case EEnemyState::Idle:
		TargetFlipbook = IdleFlipbook;
		bLoop = true;
		break;
	case EEnemyState::Chase:
		TargetFlipbook = ChaseFlipbook;
		bLoop = true;
		break;
	case EEnemyState::Attack:
		TargetFlipbook = AttackFlipbook;
		bLoop = false;
		break;
	case EEnemyState::HitReaction:
		TargetFlipbook = HealthComponent ? HealthComponent->GetHitReactionFlipbook() : nullptr;
		bLoop = false;
		break;
	case EEnemyState::Death:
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

void AInfoBaseEnemy::HandleFlipbookFinished()
{
	if (bIsDead)
	{
		return;
	}

	if (CurrentState == EEnemyState::HitReaction || CurrentState == EEnemyState::Attack)
	{
		SetEnemyState(TargetPlayer ? EEnemyState::Chase : EEnemyState::Idle);
	}
}

void AInfoBaseEnemy::HandleHealthChanged(UHealthComponent* HealthComp, float Health, float MaxHealth)
{
	if (bIsDead)
	{
		return;
	}

	if (Health < LastHealthForEffectCheck)
	{
		if (!TargetPlayer)
		{
			TargetPlayer = UGameplayStatics::GetPlayerPawn(this, 0);
		}

		if (CurrentState != EEnemyState::Attack)
		{
			SetEnemyState(EEnemyState::HitReaction);
			UGameplayStatics::PlaySoundAtLocation(this, HealthComponent->DamageSound, GetActorLocation());
		}
	}

	LastHealthForEffectCheck = Health;
}

void AInfoBaseEnemy::HandleDeath(AActor* Killer)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	bIsAttackWindingUp = false;
	TargetPlayer = nullptr;

	GetWorldTimerManager().ClearTimer(AttackWindupTimerHandle);
	GetWorldTimerManager().ClearTimer(AttackCooldownTimerHandle);

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	CurrentState = EEnemyState::Death;

	UPaperFlipbook* DeathFlipbook = HealthComponent ? HealthComponent->GetDeathFlipbook() : nullptr;
	float DeathAnimationDuration = 1.0f; 

	if (GetSprite() && DeathFlipbook)
	{
		GetSprite()->SetFlipbook(DeathFlipbook);
		GetSprite()->SetLooping(false);
		GetSprite()->PlayFromStart();
		DeathAnimationDuration = DeathFlipbook->GetTotalDuration();
	}

	SetActorEnableCollision(false);
	ACBaseGameMode* GameMode = Cast<ACBaseGameMode>(UGameplayStatics::GetGameMode(this));
	if (GameMode)
	{
		GameMode->AddPlayerStress(StressForKill);
		GameMode->AddPlayerScore(PointsForKill);
	}
	SetLifeSpan(DeathAnimationDuration);
}