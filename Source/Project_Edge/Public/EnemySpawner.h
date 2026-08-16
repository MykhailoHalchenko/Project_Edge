// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InfoBaseEnemy.h" 
#include "EnemySpawner.generated.h"

UCLASS()
class PROJECT_EDGE_API AEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AEnemySpawner();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	TArray<TSubclassOf<AInfoBaseEnemy>> RandomEnemyClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	TSubclassOf<AInfoBaseEnemy> BossClass;

	UFUNCTION(BlueprintCallable, Category = "Spawning")
	void SpawnBoss();

	UFUNCTION(BlueprintCallable, Category = "Spawning")
	void SpawnRandomEnemy();
};