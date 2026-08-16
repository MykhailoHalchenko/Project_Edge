#pragma once

#include "CoreMinimal.h"
#include "PaperCharacter.h"
#include "InputActionValue.h"
#include "InfoPlayerStart.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputMappingContext;
class UInputAction;
class UPaperFlipbook;
class UPaperFlipbookComponent;
class UHealthComponent;
class AInfoBaseEnemy;

UENUM(BlueprintType)
enum class EAttackMode : uint8
{
	Melee,
	Ranged
};

UENUM(BlueprintType)
enum class EPlayerAnimState : uint8
{
	Idle,
	Walk,
	Dodge,
	MeleeAttack,
	RangedAttack,
	HitReaction,
	Death
};

UCLASS()
class PROJECT_EDGE_API AInfoPlayerStart : public APaperCharacter
{
	GENERATED_BODY()

public:
	AInfoPlayerStart();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> PlayerCam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MeleeModeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RangedModeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> IdleFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> WalkFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> DodgeFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> MeleeAttackFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> RangedAttackFlipbook;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	EAttackMode CurrentAttackMode = EAttackMode::Melee;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	EPlayerAnimState CurrentAnimState = EPlayerAnimState::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> DodgeSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsDodging = false;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bCanDodge = true;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsAttacking = false;

	UPROPERTY(BlueprintReadOnly, Category = "Health")
	bool bIsDead = false;

	FVector2D LastMoveInput = FVector2D::ZeroVector;
	FVector2D LastFacingInput = FVector2D(0.f, -1.f);

	FTimerHandle DodgeCooldownTimerHandle;
	FTimerHandle AttackWindupTimerHandle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float DodgeCooldown = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float DodgeDistance = 700.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackWindupTime = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float MeleeAttackDamage = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float MeleeAttackRange = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float RangedAttackDamage = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float RangedAttackRange = 600.f;

	void Move(const FInputActionValue& Value);
	void Dodge(const FInputActionValue& Value);
	void Attack(const FInputActionValue& Value);
	void SwitchToMelee(const FInputActionValue& Value);
	void SwitchToRanged(const FInputActionValue& Value);
	void TogglePause();

	void ResetDodgeCooldown();
	void UpdateFacing();
	void SetAnimState(EPlayerAnimState NewState);
	void ExecuteAttack();

	UFUNCTION()
	void HandleFlipbookFinished();

	UFUNCTION()
	void HandleHealthChanged(UHealthComponent* HealthComp, float Health, float MaxHealth);

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnAttackModeChanged(EAttackMode NewMode);

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	float LastHealthForEffectCheck = 0.f;
};