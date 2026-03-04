#include "MultiBufferTypes.h"

EGBufferCaptureSource ToCaptureSource(microsoft::projectairsim::ImageType Type) {
  using microsoft::projectairsim::ImageType;

  switch (Type) {
    case ImageType::kScene:
      return EGBufferCaptureSource::SceneColorHDR;
    case ImageType::kDepthPlanar:
    case ImageType::kDepthPerspective:
    case ImageType::kDepthVis:
    case ImageType::kDisparityNormalized:
      return EGBufferCaptureSource::SceneDepth;
    case ImageType::kSegmentation:
      return EGBufferCaptureSource::CustomStencil;
    case ImageType::kSurfaceNormals:
      return EGBufferCaptureSource::Normal;
    default:
      ensureMsgf(false, TEXT("Unsupported ImageType for GBuffer mapping: %d"),
                 static_cast<int>(Type));
      return EGBufferCaptureSource::SceneColorHDR;
  }
}

TArray<EGBufferCaptureSource> BuildUniqueCaptureSources(
    const TArray<microsoft::projectairsim::ImageType>& Types) {
  TArray<EGBufferCaptureSource> UniqueSources;
  TSet<EGBufferCaptureSource> SeenSources;
  UniqueSources.Reserve(Types.Num());

  for (microsoft::projectairsim::ImageType Type : Types) {
    const EGBufferCaptureSource Source = ToCaptureSource(Type);
    if (!SeenSources.Contains(Source)) {
      SeenSources.Add(Source);
      UniqueSources.Add(Source);
    }
  }

  return UniqueSources;
}

float ComputeDepthVisIntensity(float DepthMeters, float MaxDepthMeters) {
  if (MaxDepthMeters <= KINDA_SMALL_NUMBER) {
    return 1.0f;
  }
  return FMath::Clamp(DepthMeters / MaxDepthMeters, 0.0f, 1.0f);
}

float ComputeDisparityNormalized(float DepthMeters, float FocalLengthPixels,
                                 float ImageWidthPixels,
                                 float BaselineMeters) {
  if (DepthMeters <= KINDA_SMALL_NUMBER ||
      FocalLengthPixels <= KINDA_SMALL_NUMBER ||
      ImageWidthPixels <= KINDA_SMALL_NUMBER) {
    return 0.0f;
  }

  const float DisparityPixels =
      (BaselineMeters * FocalLengthPixels) / DepthMeters;
  return FMath::Clamp(DisparityPixels / ImageWidthPixels, 0.0f, 1.0f);
}
