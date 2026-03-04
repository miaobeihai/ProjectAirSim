#pragma once

#include "CoreMinimal.h"
#include "GlobalShader.h"
#include "SceneTextureParameters.h"
#include "ScreenPass.h"
#include "ScreenRendering.h"
#include "Sensors/MultiBuffer/MultiBufferTypes.h"

class FSceneTextures;
class FViewInfo;

class FGBufferExtractPS : public FGlobalShader {
 public:
  DECLARE_GLOBAL_SHADER(FGBufferExtractPS);
  SHADER_USE_PARAMETER_STRUCT(FGBufferExtractPS, FGlobalShader);

  BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
    SHADER_PARAMETER_STRUCT_INCLUDE(FSceneTextureShaderParameters, SceneTextures)
    SHADER_PARAMETER(FVector2f, UVScale)
    RENDER_TARGET_BINDING_SLOTS()
  END_SHADER_PARAMETER_STRUCT()

  enum class ESourceMode : uint32 {
    ColorAndOpacity,
    ColorNoAlpha,
    ColorAndSceneDepth,
    SceneDepth,
    DeviceDepth,
    Normal,
    BaseColor,
    CustomStencil,
    MAX
  };

  class FSourceModeDimension
      : SHADER_PERMUTATION_ENUM_CLASS("SOURCE_MODE", ESourceMode);
  class FEnable128BitRT : SHADER_PERMUTATION_BOOL("ENABLE_128_BIT");

  using FPermutationDomain =
      TShaderPermutationDomain<FSourceModeDimension, FEnable128BitRT>;

  static FPermutationDomain GetPermutationVector(EGBufferCaptureSource Source,
                                                 bool bUse128BitRT);

  static bool ShouldCompilePermutation(
      const FGlobalShaderPermutationParameters& Parameters);

  static void ModifyCompilationEnvironment(
      const FGlobalShaderPermutationParameters& Parameters,
      FShaderCompilerEnvironment& OutEnvironment);
};

void CopyGBufferToTargets(
    FRDGBuilder& GraphBuilder, const TMap<EGBufferCaptureSource, FRDGTextureRef>& TargetTextures,
    const FSceneViewFamily& ViewFamily, const TArray<FViewInfo>& Views);
