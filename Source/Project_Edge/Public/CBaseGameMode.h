// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CBaseGameMode.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT_EDGE_API ACBaseGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ACBaseGameMode();
	UFUNCTION(BlueprintCallable, Category = "Stress Logic")
	void AddPlayerStress(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Game Logic")
	void AddPlayerScore(int32 PointsToAdd);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stress Logic")
	int32 CurrentStress;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stress Logic")
	int32 MaxStress;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game Logic")
	int32 CurrentScore;
};
