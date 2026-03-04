#pragma once

#include "CoreMinimal.h"
#include "Engine/TextureRenderTarget2D.h"
#include "core_sim/sensors/camera.hpp"

UENUM(BlueprintType)
enum class EGBufferCaptureSource : uint8 {
  SceneColorHDR,
  SceneColorNoAlpha,
  SceneColorSceneDepth,
  SceneDepth,
  DeviceDepth,
  Normal,
  BaseColor,
  CustomStencil,
  MAX
};

USTRUCT(BlueprintType)
struct FMultiBufferOutputTargets {
  GENERATED_BODY()

  UPROPERTY()
  TObjectPtr<UTextureRenderTarget2D> FinalRenderTarget = nullptr;

  UPROPERTY()
  TMap<EGBufferCaptureSource, TObjectPtr<UTextureRenderTarget2D>> BufferTargets;
};

EGBufferCaptureSource ToCaptureSource(microsoft::projectairsim::ImageType Type);

TArray<EGBufferCaptureSource> BuildUniqueCaptureSources(
    const TArray<microsoft::projectairsim::ImageType>& Types);

float ComputeDepthVisIntensity(float DepthMeters, float MaxDepthMeters);

float ComputeDisparityNormalized(float DepthMeters, float FocalLengthPixels,
                                 float ImageWidthPixels,
                                 float BaselineMeters = 0.25f);
