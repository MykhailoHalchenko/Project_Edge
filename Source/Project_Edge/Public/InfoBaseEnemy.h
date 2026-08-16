#pragma once

#include "CoreMinimal.h"
#include "PaperCharacter.h"
#include "InfoBaseEnemy.generated.h"

class UHealthComponent;
class UPaperFlipbook;
class UPaperFlipbookComponent;

UENUM(BlueprintType)
enum class EEnemyState : uint8
{
	Idle,
	Chase,
	Attack,
	HitReaction,
	Death
};

UCLASS()
class PROJECT_EDGE_API AInfoBaseEnemy : public APaperCharacter
{
	GENERATED_BODY()

public:
	AInfoBaseEnemy();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> IdleFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> ChaseFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> AttackFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float DetectionRadius = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float LoseTargetRadius = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float AttackRange = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float MoveSpeed = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackDamage = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackWindupTime = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackCooldown = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int32 PointsForKill = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int32 StressForKill = 20;

	UPROPERTY(BlueprintReadOnly, Category = "AI")
	EEnemyState CurrentState = EEnemyState::Idle;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsDead = false;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY()
	TObjectPtr<APawn> TargetPlayer;

	bool bCanAttack = true;
	bool bIsAttackWindingUp = false;
	float LastHealthForEffectCheck = 0.f;

	FTimerHandle AttackWindupTimerHandle;
	FTimerHandle AttackCooldownTimerHandle;

	UFUNCTION()
	void HandleHealthChanged(UHealthComponent* HealthComp, float Health, float MaxHealth);

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	UFUNCTION()
	void HandleFlipbookFinished();

	void SetEnemyState(EEnemyState NewState);
	void UpdateFacing(const FVector& Direction);
	void TryFindTarget();
	void MoveTowardsTarget(float DeltaTime);
	void PerformAttack();
	void ExecuteAttack();
	void ResetAttackCooldown();
};