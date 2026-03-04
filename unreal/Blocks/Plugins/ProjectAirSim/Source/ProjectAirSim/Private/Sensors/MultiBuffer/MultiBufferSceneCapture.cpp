#include "MultiBufferSceneCapture.h"

#include "RendererInterface.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "SceneTextures.h"
#include "GBufferExtractShader.h"

void RenderSceneCaptureDeferred_RenderThread(
    FRHICommandListImmediate& RHICmdList, FSceneRenderer* SceneRenderer,
    FRenderTarget* MainRT, FTexture* MainRTTexture,
    const TMap<EGBufferCaptureSource, FTextureRenderTargetResource*>&
        BufferRTs) {}

void CaptureSceneToMultiBuffer(
    USceneCaptureComponent2D* MainCaptureComponent,
    const TArray<TPair<EGBufferCaptureSource, FTextureRenderTargetResource*>>&
        BufferRTs) {
  if (!MainCaptureComponent || BufferRTs.IsEmpty()) {
    return;
  }

  TSharedRef<FDelegateHandle, ESPMode::ThreadSafe> CallbackHandle =
      MakeShared<FDelegateHandle, ESPMode::ThreadSafe>();

  ENQUEUE_RENDER_COMMAND(ProjectAirSim_AddMultiBufferCallback)(
      [BufferRTs, CallbackHandle](FRHICommandListImmediate& RHICmdList) {
        IRendererModule& RendererModule = GetRendererModule();
        *CallbackHandle =
            RendererModule.GetResolvedSceneColorCallbacks().AddLambda(
                [BufferRTs](FRDGBuilder& GraphBuilder,
                            const FSceneTextures& SceneTextures) {
                  TArray<TPair<EGBufferCaptureSource, FRDGTextureRef>>
                      TargetTextures;
                  TargetTextures.Reserve(BufferRTs.Num());
                  for (const TPair<EGBufferCaptureSource,
                                   FTextureRenderTargetResource*>& Pair :
                       BufferRTs) {
                    if (!Pair.Value) {
                      continue;
                    }
                    FRDGTextureRef TargetTexture = RegisterExternalTexture(
                        GraphBuilder, Pair.Value->GetRenderTargetTexture(),
                        TEXT("ProjectAirSimGBufferTarget"));
                    TargetTextures.Add(TPair<EGBufferCaptureSource, FRDGTextureRef>(
                        Pair.Key, TargetTexture));
                  }
                  CopyGBufferToTargets(GraphBuilder, SceneTextures, TargetTextures);
                });
      });

  MainCaptureComponent->CaptureScene();

  ENQUEUE_RENDER_COMMAND(ProjectAirSim_RemoveMultiBufferCallback)(
      [CallbackHandle](FRHICommandListImmediate& RHICmdList) {
        IRendererModule& RendererModule = GetRendererModule();
        if (CallbackHandle->IsValid()) {
          RendererModule.GetResolvedSceneColorCallbacks().Remove(*CallbackHandle);
        }
      });
}
