// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PaperTileMapActor.h"
#include "PaperTileSet.h"
#include "PaperTileMap.h"
#include "PaperTileLayer.h"
#include "Containers/Map.h"
#include "RoomGenerator.generated.h"

UENUM(BlueprintType)
enum class ETileType : uint8
{
	None,
	Environment,
	Props,
	Boxes
};

USTRUCT()
struct FTileChunk
{
	GENERATED_BODY()

	UPROPERTY()
	int32 ChunkX;

	UPROPERTY()
	int32 ChunkY;

	TArray<ETileType> TileData;

	FTileChunk() : ChunkX(0), ChunkY(0) {}
	FTileChunk(int32 X, int32 Y, int32 ChunkSize) : ChunkX(X), ChunkY(Y)
	{
		TileData.Init(ETileType::None, ChunkSize * ChunkSize);
	}
};

UCLASS()
class PROJECT_EDGE_API ARoomGenerator : public APaperTileMapActor
{
	GENERATED_BODY()
public:
	ARoomGenerator();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	TObjectPtr<UPaperTileSet> EnvironmentTileSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	TObjectPtr<UPaperTileSet> PropsTileSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	TObjectPtr<UPaperTileSet> BoxesTileSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	int32 TileSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	int32 ChunkSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	int32 ViewDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	int32 RandomSeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	bool bUseRandomSeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	float EnvironmentDensity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	float PropsDensity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infinite Map")
	float BoxesDensity;

	UFUNCTION(BlueprintCallable, Category = "Infinite Map")
	void GenerateMap();

	UFUNCTION(BlueprintCallable, Category = "Infinite Map")
	void UpdateVisibleChunks(FVector PlayerPosition);

	UFUNCTION(BlueprintCallable, Category = "Infinite Map")
	void ClearMap();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	FRandomStream Stream;

	UPROPERTY()
	TObjectPtr<UPaperTileMap> TileMap;

	UPROPERTY()
	TObjectPtr<UPaperTileLayer> EnvironmentLayer;

	UPROPERTY()
	TObjectPtr<UPaperTileLayer> PropsLayer;

	UPROPERTY()
	TObjectPtr<UPaperTileLayer> BoxesLayer;

	TMap<FIntPoint, FTileChunk> LoadedChunks;

	void InitTileMap();
	void GenerateChunk(int32 ChunkX, int32 ChunkY);
	void PaintChunkToTileMap(int32 ChunkX, int32 ChunkY);
	void UnloadChunk(int32 ChunkX, int32 ChunkY);
	void ClearChunkFromTileMap(int32 ChunkX, int32 ChunkY);

	ETileType GenerateTile(int32 GlobalX, int32 GlobalY);
	FIntPoint GetChunkCoordinates(int32 GlobalX, int32 GlobalY) const;
	FIntPoint GetTileInChunk(int32 GlobalX, int32 GlobalY) const;
	int32 GetChunkTileIndex(int32 LocalX, int32 LocalY) const;

	int32 GetWindowSize() const;
	FIntPoint WrapCoordinate(int32 GlobalX, int32 GlobalY) const;

	UPaperTileSet* GetTileSet(ETileType Type) const;
};