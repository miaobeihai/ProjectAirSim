#include "Sensors/MultiBuffer/GBufferExtractShader.h"

#include "DataDrivenShaderPlatformInfo.h"
#include "PostProcess/SceneFilterRendering.h"
#include "RHIStaticStates.h"
#include "ScenePrivate.h"
#include "SceneTexturesConfig.h"
#include "ShaderParameterStruct.h"
#include "UnrealCompatibility.h"

namespace {
bool IsForwardShading(const FSceneViewFamily& ViewFamily) {
  return IsForwardShadingEnabled(ViewFamily.GetShaderPlatform());
}

bool Use128BitRT(EPixelFormat Format) {
  return Format == PF_A32B32G32R32F;
}
}  // namespace

IMPLEMENT_GLOBAL_SHADER(FGBufferExtractPS,
                        "/Plugin/ProjectAirSim/GBufferExtract.usf",
                        "Main", SF_Pixel);

FGBufferExtractPS::FPermutationDomain FGBufferExtractPS::GetPermutationVector(
    EGBufferCaptureSource Source, bool bUse128BitRT) {
  ESourceMode Mode = ESourceMode::ColorAndOpacity;
  switch (Source) {
    case EGBufferCaptureSource::SceneColorHDR:
      Mode = ESourceMode::ColorAndOpacity;
      break;
    case EGBufferCaptureSource::SceneColorNoAlpha:
      Mode = ESourceMode::ColorNoAlpha;
      break;
    case EGBufferCaptureSource::SceneColorSceneDepth:
      Mode = ESourceMode::ColorAndSceneDepth;
      break;
    case EGBufferCaptureSource::SceneDepth:
      Mode = ESourceMode::SceneDepth;
      break;
    case EGBufferCaptureSource::DeviceDepth:
      Mode = ESourceMode::DeviceDepth;
      break;
    case EGBufferCaptureSource::Normal:
      Mode = ESourceMode::Normal;
      break;
    case EGBufferCaptureSource::BaseColor:
      Mode = ESourceMode::BaseColor;
      break;
    case EGBufferCaptureSource::CustomStencil:
      Mode = ESourceMode::CustomStencil;
      break;
    default:
      ensureMsgf(false, TEXT("Unsupported GBuffer capture source: %d"),
                 static_cast<int32>(Source));
      break;
  }

  FPermutationDomain PD;
  PD.Set<FSourceModeDimension>(Mode);
  PD.Set<FEnable128BitRT>(bUse128BitRT);
  return PD;
}

bool FGBufferExtractPS::ShouldCompilePermutation(
    const FGlobalShaderPermutationParameters& Parameters) {
  FPermutationDomain PD(Parameters.PermutationId);
  const ESourceMode Mode = PD.Get<FSourceModeDimension>();
  const bool bNeed128 = FDataDrivenShaderPlatformInfo::GetRequiresExplicit128bitRT(
      Parameters.Platform);
  return (!PD.Get<FEnable128BitRT>() || bNeed128) &&
         (!IsMobilePlatform(Parameters.Platform) ||
          (Mode != ESourceMode::Normal && Mode != ESourceMode::BaseColor));
}

void FGBufferExtractPS::ModifyCompilationEnvironment(
    const FGlobalShaderPermutationParameters& Parameters,
    FShaderCompilerEnvironment& OutEnvironment) {
  static const TCHAR* Defines[] = {
      TEXT("SOURCE_MODE_SCENE_COLOR_AND_OPACITY"),
      TEXT("SOURCE_MODE_SCENE_COLOR_NO_ALPHA"),
      TEXT("SOURCE_MODE_SCENE_COLOR_SCENE_DEPTH"),
      TEXT("SOURCE_MODE_SCENE_DEPTH"),
      TEXT("SOURCE_MODE_DEVICE_DEPTH"),
      TEXT("SOURCE_MODE_NORMAL"),
      TEXT("SOURCE_MODE_BASE_COLOR"),
      TEXT("SOURCE_MODE_CUSTOM_STENCIL"),
  };

  FPermutationDomain PD(Parameters.PermutationId);
  const uint32 Index = static_cast<uint32>(PD.Get<FSourceModeDimension>());
  check(Index < UE_ARRAY_COUNT(Defines));
  OutEnvironment.SetDefine(Defines[Index], 1u);
  if (PD.Get<FEnable128BitRT>()) {
    OutEnvironment.SetRenderTargetOutputFormat(0, PF_A32B32G32R32F);
  }
}

void CopyGBufferToTargets(
    FRDGBuilder& GraphBuilder,
    const TMap<EGBufferCaptureSource, FRDGTextureRef>& TargetTextures,
    const FSceneViewFamily& ViewFamily, const TArray<FViewInfo>& Views) {
  for (const TPair<EGBufferCaptureSource, FRDGTextureRef>& Pair :
       TargetTextures) {
    EGBufferCaptureSource Source = Pair.Key;
    FRDGTextureRef TargetRT = Pair.Value;

    if (IsForwardShading(ViewFamily) &&
        (Source == EGBufferCaptureSource::Normal ||
         Source == EGBufferCaptureSource::BaseColor ||
         Source == EGBufferCaptureSource::CustomStencil)) {
      Source = EGBufferCaptureSource::SceneColorHDR;
    }

    const FGBufferExtractPS::FPermutationDomain Permutation =
        FGBufferExtractPS::GetPermutationVector(Source,
                                                Use128BitRT(TargetRT->Desc.Format));

    for (int32 ViewIdx = 0; ViewIdx < Views.Num(); ++ViewIdx) {
      const FViewInfo& View = Views[ViewIdx];
      FGBufferExtractPS::FParameters* Params =
          GraphBuilder.AllocParameters<FGBufferExtractPS::FParameters>();
      Params->View = View.ViewUniformBuffer;

#if UE_IS_5_7
      Params->SceneTextures = CreateSceneTextureShaderParameters(
          GraphBuilder, View, ESceneTextureSetupMode::All);
#elif UE_IS_5_2
      Params->SceneTextures = CreateSceneTextureShaderParameters(
          GraphBuilder, View.GetSceneTexturesChecked(), View.GetFeatureLevel(),
          ESceneTextureSetupMode::All);
#else
      Params->SceneTextures = CreateSceneTextureShaderParameters(
          GraphBuilder, View.GetSceneTexturesChecked(), View.GetFeatureLevel(),
          ESceneTextureSetupMode::All);
#endif

      Params->UVScale = FVector2f(View.ViewRect.Size()) /
                        FVector2f(View.UnconstrainedViewRect.Size());
      Params->RenderTargets[0] =
          FRenderTargetBinding(TargetRT, ERenderTargetLoadAction::ENoAction);

      TShaderMapRef<FScreenVS> VertexShader(View.ShaderMap);
      TShaderMapRef<FGBufferExtractPS> PixelShader(View.ShaderMap, Permutation);

      FGraphicsPipelineStateInitializer PSOInit;
      PSOInit.RasterizerState =
          TStaticRasterizerState<FM_Solid, CM_None>::GetRHI();
      PSOInit.DepthStencilState =
          TStaticDepthStencilState<false, CF_Always>::GetRHI();
      PSOInit.BlendState = TStaticBlendState<>::GetRHI();
      PSOInit.BoundShaderState.VertexDeclarationRHI =
          GFilterVertexDeclaration.VertexDeclarationRHI;
      PSOInit.BoundShaderState.VertexShaderRHI = VertexShader.GetVertexShader();
      PSOInit.BoundShaderState.PixelShaderRHI = PixelShader.GetPixelShader();
      PSOInit.PrimitiveType = PT_TriangleList;

      GraphBuilder.AddPass(
          RDG_EVENT_NAME("GBufferExtract[%d] View(%d)", static_cast<int32>(Source),
                         ViewIdx),
          Params, ERDGPassFlags::Raster,
          [Params, PSOInit, VertexShader, PixelShader, &View](
              FRHICommandList& RHICmdList) {
            FGraphicsPipelineStateInitializer LocalPSO = PSOInit;
            RHICmdList.ApplyCachedRenderTargets(LocalPSO);
            SetGraphicsPipelineState(RHICmdList, LocalPSO, 0);
            SetShaderParameters(RHICmdList, PixelShader,
                                PixelShader.GetPixelShader(), *Params);
            DrawRectangle(
                RHICmdList, View.UnconstrainedViewRect.Min.X,
                View.UnconstrainedViewRect.Min.Y,
                View.UnconstrainedViewRect.Width(),
                View.UnconstrainedViewRect.Height(),
                View.UnconstrainedViewRect.Min.X,
                View.UnconstrainedViewRect.Min.Y,
                View.UnconstrainedViewRect.Width(),
                View.UnconstrainedViewRect.Height(),
                View.UnconstrainedViewRect.Size(),
                View.GetSceneTexturesConfig().Extent, VertexShader,
                EDRF_UseTriangleOptimization);
          });
    }
  }
}
