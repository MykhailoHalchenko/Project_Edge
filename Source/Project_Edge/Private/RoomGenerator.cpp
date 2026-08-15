// Fill out your copyright notice in the Description page of Project Settings.

#include "RoomGenerator.h"
#include "PaperTileMap.h"
#include "PaperTileMapComponent.h"
#include "Kismet/GameplayStatics.h"

ARoomGenerator::ARoomGenerator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	TileSize = 16;
	ChunkSize = 16;
	ViewDistance = 2;
	RandomSeed = 0;
	bUseRandomSeed = false;
	EnvironmentDensity = 0.6f;
	PropsDensity = 0.3f;
	BoxesDensity = 0.1f;
	TileMap = nullptr;
	EnvironmentLayer = nullptr;
	PropsLayer = nullptr;
	BoxesLayer = nullptr;
}

void ARoomGenerator::BeginPlay()
{
	Super::BeginPlay();

	GenerateMap();
}

void ARoomGenerator::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		UpdateVisibleChunks(PlayerPawn->GetActorLocation());
	}
}

void ARoomGenerator::GenerateMap()
{
	if (bUseRandomSeed)
	{
		Stream.Initialize(RandomSeed);
	}
	else
	{
		Stream.GenerateNewSeed();
	}

	if (!TileMap)
	{
		InitTileMap();
	}

	UpdateVisibleChunks(GetActorLocation());
}

void ARoomGenerator::ClearMap()
{
	const int32 WindowSize = GetWindowSize();

	if (EnvironmentLayer)
	{
		for (int32 X = 0; X < WindowSize; ++X)
		{
			for (int32 Y = 0; Y < WindowSize; ++Y)
			{
				FPaperTileInfo EmptyInfo;
				EnvironmentLayer->SetCell(X, Y, EmptyInfo);
			}
		}
	}
	if (PropsLayer)
	{
		for (int32 X = 0; X < WindowSize; ++X)
		{
			for (int32 Y = 0; Y < WindowSize; ++Y)
			{
				FPaperTileInfo EmptyInfo;
				PropsLayer->SetCell(X, Y, EmptyInfo);
			}
		}
	}
	if (BoxesLayer)
	{
		for (int32 X = 0; X < WindowSize; ++X)
		{
			for (int32 Y = 0; Y < WindowSize; ++Y)
			{
				FPaperTileInfo EmptyInfo;
				BoxesLayer->SetCell(X, Y, EmptyInfo);
			}
		}
	}
	LoadedChunks.Empty();
}

void ARoomGenerator::InitTileMap()
{
	UPaperTileMapComponent* RenderComp = GetRenderComponent();
	if (!RenderComp)
	{
		return;
	}

	const int32 WindowSize = GetWindowSize();

	TileMap = NewObject<UPaperTileMap>(this);
	TileMap->SetFlags(RF_Transactional);
	TileMap->TileWidth = TileSize;
	TileMap->TileHeight = TileSize;
	TileMap->MapWidth = WindowSize;
	TileMap->MapHeight = WindowSize;
#if WITH_EDITORONLY_DATA
	TileMap->SelectedTileSet = EnvironmentTileSet;
#endif
	TileMap->TileLayers.Empty();

	EnvironmentLayer = TileMap->AddNewLayer();
	EnvironmentLayer->LayerName = FText::FromString(TEXT("Environment"));

	PropsLayer = TileMap->AddNewLayer();
	PropsLayer->LayerName = FText::FromString(TEXT("Props"));

	BoxesLayer = TileMap->AddNewLayer();
	BoxesLayer->LayerName = FText::FromString(TEXT("Boxes"));

	RenderComp->SetTileMap(TileMap);
	RenderComp->MarkRenderStateDirty();
}

void ARoomGenerator::UpdateVisibleChunks(FVector PlayerPosition)
{
	const int32 PlayerChunkX = FMath::FloorToInt(PlayerPosition.X / (ChunkSize * TileSize));
	const int32 PlayerChunkY = FMath::FloorToInt(PlayerPosition.Y / (ChunkSize * TileSize));

	TArray<FIntPoint> VisibleChunks;

	for (int32 X = PlayerChunkX - ViewDistance; X <= PlayerChunkX + ViewDistance; X++)
	{
		for (int32 Y = PlayerChunkY - ViewDistance; Y <= PlayerChunkY + ViewDistance; Y++)
		{
			FIntPoint ChunkCoord(X, Y);
			VisibleChunks.Add(ChunkCoord);

			if (!LoadedChunks.Contains(ChunkCoord))
			{
				GenerateChunk(X, Y);
				PaintChunkToTileMap(X, Y);
			}
		}
	}

	TArray<FIntPoint> ChunksToUnload;
	for (auto& Pair : LoadedChunks)
	{
		if (!VisibleChunks.Contains(Pair.Key))
		{
			ChunksToUnload.Add(Pair.Key);
		}
	}

	for (const FIntPoint& ChunkCoord : ChunksToUnload)
	{
		ClearChunkFromTileMap(ChunkCoord.X, ChunkCoord.Y);
		UnloadChunk(ChunkCoord.X, ChunkCoord.Y);
	}
}

void ARoomGenerator::GenerateChunk(int32 ChunkX, int32 ChunkY)
{
	FIntPoint ChunkCoord(ChunkX, ChunkY);

	if (LoadedChunks.Contains(ChunkCoord))
	{
		return;
	}

	FTileChunk NewChunk(ChunkX, ChunkY, ChunkSize);

	const int32 GlobalStartX = ChunkX * ChunkSize;
	const int32 GlobalStartY = ChunkY * ChunkSize;

	for (int32 Y = 0; Y < ChunkSize; Y++)
	{
		for (int32 X = 0; X < ChunkSize; X++)
		{
			const int32 GlobalX = GlobalStartX + X;
			const int32 GlobalY = GlobalStartY + Y;
			NewChunk.TileData[Y * ChunkSize + X] = GenerateTile(GlobalX, GlobalY);
		}
	}

	LoadedChunks.Add(ChunkCoord, NewChunk);
}

void ARoomGenerator::PaintChunkToTileMap(int32 ChunkX, int32 ChunkY)
{
	FIntPoint ChunkCoord(ChunkX, ChunkY);

	if (!LoadedChunks.Contains(ChunkCoord))
	{
		return;
	}

	if (!EnvironmentLayer || !PropsLayer || !BoxesLayer)
	{
		return;
	}

	FTileChunk& Chunk = LoadedChunks[ChunkCoord];

	const int32 GlobalStartX = ChunkX * ChunkSize;
	const int32 GlobalStartY = ChunkY * ChunkSize;

	for (int32 Y = 0; Y < ChunkSize; Y++)
	{
		for (int32 X = 0; X < ChunkSize; X++)
		{
			const ETileType TileType = Chunk.TileData[Y * ChunkSize + X];

			if (TileType == ETileType::None)
			{
				continue;
			}

			UPaperTileSet* TileSet = GetTileSet(TileType);
			if (!TileSet)
			{
				continue;
			}

			FPaperTileInfo TileInfo;
			TileInfo.TileSet = TileSet;
			TileInfo.PackedTileIndex = Stream.RandRange(0, 3);

			const FIntPoint Wrapped = WrapCoordinate(GlobalStartX + X, GlobalStartY + Y);

			if (TileType == ETileType::Environment)
			{
				EnvironmentLayer->SetCell(Wrapped.X, Wrapped.Y, TileInfo);
			}
			else if (TileType == ETileType::Props)
			{
				PropsLayer->SetCell(Wrapped.X, Wrapped.Y, TileInfo);
			}
			else if (TileType == ETileType::Boxes)
			{
				BoxesLayer->SetCell(Wrapped.X, Wrapped.Y, TileInfo);
			}
		}
	}

	UPaperTileMapComponent* RenderComp = GetRenderComponent();
	if (RenderComp)
	{
		RenderComp->MarkRenderStateDirty();
	}
}

void ARoomGenerator::UnloadChunk(int32 ChunkX, int32 ChunkY)
{
	FIntPoint ChunkCoord(ChunkX, ChunkY);
	LoadedChunks.Remove(ChunkCoord);
}

void ARoomGenerator::ClearChunkFromTileMap(int32 ChunkX, int32 ChunkY)
{
	if (!EnvironmentLayer || !PropsLayer || !BoxesLayer)
	{
		return;
	}

	const int32 GlobalStartX = ChunkX * ChunkSize;
	const int32 GlobalStartY = ChunkY * ChunkSize;

	for (int32 Y = 0; Y < ChunkSize; Y++)
	{
		for (int32 X = 0; X < ChunkSize; X++)
		{
			FPaperTileInfo EmptyInfo;
			const FIntPoint Wrapped = WrapCoordinate(GlobalStartX + X, GlobalStartY + Y);
			EnvironmentLayer->SetCell(Wrapped.X, Wrapped.Y, EmptyInfo);
			PropsLayer->SetCell(Wrapped.X, Wrapped.Y, EmptyInfo);
			BoxesLayer->SetCell(Wrapped.X, Wrapped.Y, EmptyInfo);
		}
	}
}

ETileType ARoomGenerator::GenerateTile(int32 GlobalX, int32 GlobalY)
{
	const float NoiseValue = Stream.FRand();

	if (NoiseValue < EnvironmentDensity)
	{
		return ETileType::Environment;
	}
	else if (NoiseValue < EnvironmentDensity + PropsDensity)
	{
		return ETileType::Props;
	}
	else if (NoiseValue < EnvironmentDensity + PropsDensity + BoxesDensity)
	{
		return ETileType::Boxes;
	}

	return ETileType::None;
}

FIntPoint ARoomGenerator::GetChunkCoordinates(int32 GlobalX, int32 GlobalY) const
{
	return FIntPoint(
		FMath::FloorToInt(GlobalX / static_cast<float>(ChunkSize)),
		FMath::FloorToInt(GlobalY / static_cast<float>(ChunkSize))
	);
}

FIntPoint ARoomGenerator::GetTileInChunk(int32 GlobalX, int32 GlobalY) const
{
	return FIntPoint(
		GlobalX - (GetChunkCoordinates(GlobalX, GlobalY).X * ChunkSize),
		GlobalY - (GetChunkCoordinates(GlobalX, GlobalY).Y * ChunkSize)
	);
}

int32 ARoomGenerator::GetChunkTileIndex(int32 LocalX, int32 LocalY) const
{
	return LocalY * ChunkSize + LocalX;
}

int32 ARoomGenerator::GetWindowSize() const
{
	return ChunkSize * (ViewDistance * 2 + 1);
}

FIntPoint ARoomGenerator::WrapCoordinate(int32 GlobalX, int32 GlobalY) const
{
	const int32 WindowSize = GetWindowSize();

	int32 WrappedX = GlobalX % WindowSize;
	if (WrappedX < 0)
	{
		WrappedX += WindowSize;
	}

	int32 WrappedY = GlobalY % WindowSize;
	if (WrappedY < 0)
	{
		WrappedY += WindowSize;
	}

	return FIntPoint(WrappedX, WrappedY);
}

UPaperTileSet* ARoomGenerator::GetTileSet(ETileType Type) const
{
	switch (Type)
	{
	case ETileType::Environment:
		return EnvironmentTileSet;
	case ETileType::Props:
		return PropsTileSet;
	case ETileType::Boxes:
		return BoxesTileSet;
	default:
		return nullptr;
	}
}