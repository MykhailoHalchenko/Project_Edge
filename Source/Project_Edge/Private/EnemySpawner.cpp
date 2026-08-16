// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemySpawner.h"

// Sets default values
AEnemySpawner::AEnemySpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AEnemySpawner::BeginPlay()
{
	Super::BeginPlay();
	SpawnRandomEnemy();
}

// Called every frame
void AEnemySpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AEnemySpawner::SpawnBoss()
{
	if (BossClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		GetWorld()->SpawnActor<AInfoBaseEnemy>(BossClass, GetActorLocation(), GetActorRotation(), SpawnParams);
	}
}

void AEnemySpawner::SpawnRandomEnemy()
{
	if (RandomEnemyClasses.Num() > 0)
	{
		int32 RandomIndex = FMath::RandRange(0, RandomEnemyClasses.Num() - 1);
		TSubclassOf<AInfoBaseEnemy> SelectedEnemy = RandomEnemyClasses[RandomIndex];

		if (SelectedEnemy)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			GetWorld()->SpawnActor<AInfoBaseEnemy>(SelectedEnemy, GetActorLocation(), GetActorRotation(), SpawnParams);
		}
	}
}