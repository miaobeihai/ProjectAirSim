#include "GBufferExtractShader.h"

#include "DataDrivenShaderPlatformInfo.h"
#include "PostProcess/SceneFilterRendering.h"
#include "RHIStaticStates.h"
#include "SceneTextures.h"
#include "SceneTexturesConfig.h"
#include "ShaderParameterStruct.h"
#include "UnrealCompatibility.h"
#include "RenderGraphUtils.h"

namespace {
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
    const FMinimalSceneTextures& SceneTextures,
    const TArray<TPair<EGBufferCaptureSource, FRDGTextureRef>>& TargetTextures) {
  for (const TPair<EGBufferCaptureSource, FRDGTextureRef>& Pair : TargetTextures) {
    EGBufferCaptureSource Source = Pair.Key;
    FRDGTextureRef TargetRT = Pair.Value;

    const FGBufferExtractPS::FPermutationDomain Permutation =
        FGBufferExtractPS::GetPermutationVector(Source,
                                                Use128BitRT(TargetRT->Desc.Format));
    FGBufferExtractPS::FParameters* Params =
        GraphBuilder.AllocParameters<FGBufferExtractPS::FParameters>();
    Params->SceneTextures =
        SceneTextures.GetSceneTextureShaderParameters(SceneTextures.Config.FeatureLevel);
    Params->UVScale = FVector2f(1.0f, 1.0f);
    Params->RenderTargets[0] =
        FRenderTargetBinding(TargetRT, ERenderTargetLoadAction::ENoAction);

    FGlobalShaderMap* GlobalShaderMap =
        GetGlobalShaderMap(SceneTextures.Config.FeatureLevel);
    TShaderMapRef<FScreenVS> VertexShader(GlobalShaderMap);
    TShaderMapRef<FGBufferExtractPS> PixelShader(GlobalShaderMap, Permutation);

    const FIntPoint TargetExtent(TargetRT->Desc.Extent.X, TargetRT->Desc.Extent.Y);

    GraphBuilder.AddPass(
        RDG_EVENT_NAME("GBufferExtract[%d]", static_cast<int32>(Source)), Params,
        ERDGPassFlags::Raster,
        [Params, VertexShader, PixelShader, TargetExtent](
            FRHICommandList& RHICmdList) {
          FGraphicsPipelineStateInitializer PSOInit;
          RHICmdList.ApplyCachedRenderTargets(PSOInit);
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

          SetGraphicsPipelineState(RHICmdList, PSOInit, 0);
          SetShaderParameters(RHICmdList, PixelShader, PixelShader.GetPixelShader(),
                              *Params);
          DrawRectangle(RHICmdList, 0, 0, TargetExtent.X, TargetExtent.Y, 0, 0,
                        TargetExtent.X, TargetExtent.Y, TargetExtent,
                        TargetExtent, VertexShader,
                        EDRF_UseTriangleOptimization);
        });
  }
}
