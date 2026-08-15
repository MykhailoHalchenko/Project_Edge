#include "HealthComponent.h"
#include "GameFramework/Actor.h"
#include "PaperCharacter.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;

	EffectSprite = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("EffectSprite"));
	EffectSprite->SetVisibility(false);
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleTakeAnyDamage);

		if (APaperCharacter* OwnerCharacter = Cast<APaperCharacter>(Owner))
		{
			if (EffectSprite && OwnerCharacter->GetSprite())
			{
				EffectSprite->SetupAttachment(OwnerCharacter->GetSprite());
				EffectSprite->RegisterComponent();
			}
		}
	}

	if (EffectSprite)
	{
		EffectSprite->OnFinishedPlaying.AddDynamic(this, &UHealthComponent::HandleEffectFinished);
		EffectSprite->SetVisibility(false);
	}
}

void UHealthComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.0f || CurrentHealth <= 0.0f)
	{
		return;
	}

	CurrentHealth -= Damage;
	CurrentHealth = FMath::Max(0.0f, CurrentHealth);

	PlayEffectFlipbook(DamageEffectFlipbook);

	OnHealthChanged.Broadcast(this, CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.0f)
	{
		OnDeath.Broadcast(DamageCauser);
	}
}

void UHealthComponent::Heal(float HealAmount)
{
	if (HealAmount <= 0.0f || CurrentHealth <= 0.0f)
	{
		return;
	}

	float OldHealth = CurrentHealth;
	CurrentHealth += HealAmount;
	CurrentHealth = FMath::Min(CurrentHealth, MaxHealth);

	if (OldHealth != CurrentHealth)
	{
		PlayEffectFlipbook(HealEffectFlipbook);
		OnHealthChanged.Broadcast(this, CurrentHealth, MaxHealth);
	}
}

void UHealthComponent::PlayEffectFlipbook(UPaperFlipbook* EffectFlipbook)
{
	if (!EffectSprite || !EffectFlipbook)
	{
		return;
	}

	EffectSprite->SetFlipbook(EffectFlipbook);
	EffectSprite->SetVisibility(true);
	EffectSprite->SetLooping(false);
	EffectSprite->PlayFromStart();
}

void UHealthComponent::HandleEffectFinished()
{
	if (EffectSprite)
	{
		EffectSprite->SetVisibility(false);
	}
}