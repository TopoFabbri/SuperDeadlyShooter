// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

// General project log category
DECLARE_LOG_CATEGORY_EXTERN(LogSuperDeadlyShooter, Log, All);

// Convenience logging macros for quick vibe-coding and debugging
#define SDS_LOG(Verbosity, Format, ...) UE_LOG(LogSuperDeadlyShooter, Verbosity, Format, ##__VA_ARGS__)

#define SDS_LOG_SCREEN(Color, Format, ...) \
	do { \
		if (GEngine) \
		{ \
			GEngine->AddOnScreenDebugMessage(-1, 4.0f, Color, FString::Printf(Format, ##__VA_ARGS__)); \
		} \
		UE_LOG(LogSuperDeadlyShooter, Log, Format, ##__VA_ARGS__); \
	} while (0)
