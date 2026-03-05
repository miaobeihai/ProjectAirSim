#pragma once

#include "CoreMinimal.h"
#include "core_sim/sensors/camera.hpp"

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

EGBufferCaptureSource ToCaptureSource(microsoft::projectairsim::ImageType Type);

TArray<EGBufferCaptureSource> BuildUniqueCaptureSources(
    const TArray<microsoft::projectairsim::ImageType>& Types);

float ComputeDepthVisIntensity(float DepthMeters, float MaxDepthMeters);

float ComputeDisparityNormalized(float DepthMeters, float FocalLengthPixels,
                                 float ImageWidthPixels,
                                 float BaselineMeters = 0.25f);
