// Fill out your copyright notice in the Description page of Project Settings.


#include "CBaseGameMode.h"
#include "EnemySpawner.h" 
#include "Kismet/GameplayStatics.h"

ACBaseGameMode::ACBaseGameMode()
{
	CurrentStress = 0;
	MaxStress = 100;
	CurrentScore = 0;
}

void ACBaseGameMode::AddPlayerStress(int32 Amount)
{
	CurrentStress += Amount;

	
	if (CurrentStress >= MaxStress)
	{
		CurrentStress = 0;

		AActor* SpawnerActor = UGameplayStatics::GetActorOfClass(this, AEnemySpawner::StaticClass());
		if (AEnemySpawner* Spawner = Cast<AEnemySpawner>(SpawnerActor))
		{
			Spawner->SpawnBoss();
		}
	}
}

void ACBaseGameMode::AddPlayerScore(int32 PointsToAdd)
{
	CurrentScore += PointsToAdd;
}
