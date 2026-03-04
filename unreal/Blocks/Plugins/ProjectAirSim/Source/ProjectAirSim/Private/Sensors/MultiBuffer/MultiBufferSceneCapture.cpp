#include "Sensors/MultiBuffer/MultiBufferSceneCapture.h"

#include "RendererInterface.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "ScenePrivate.h"
#include "Sensors/MultiBuffer/GBufferExtractShader.h"

void RenderSceneCaptureDeferred_RenderThread(
    FRHICommandListImmediate& RHICmdList, FSceneRenderer* SceneRenderer,
    FRenderTarget* MainRT, FTexture* MainRTTexture,
    const TMap<EGBufferCaptureSource, FTextureRenderTargetResource*>&
        BufferRTs) {
  if (!SceneRenderer || !MainRT || !MainRTTexture) {
    return;
  }

  SceneRenderer->RenderThreadBegin(RHICmdList);
  FDeferredUpdateResource::UpdateResources(RHICmdList);

  FRDGBuilder GraphBuilder(RHICmdList, RDG_EVENT_NAME("MultiGBufferCapture"));
  TMap<EGBufferCaptureSource, FRDGTextureRef> BufferTargetTextures;
  for (const TPair<EGBufferCaptureSource, FTextureRenderTargetResource*>& Pair :
       BufferRTs) {
    if (!Pair.Value) {
      continue;
    }
    FRDGTextureRef BufferTarget = RegisterExternalTexture(
        GraphBuilder, Pair.Value->GetRenderTargetTexture(), TEXT("BufferTarget"));
    BufferTargetTextures.Add(Pair.Key, BufferTarget);
  }

  IRendererModule& RendererModule = GetRendererModule();
  FDelegateHandle Handle = RendererModule.GetResolvedSceneColorCallbacks().AddLambda(
      [SceneRenderer, &BufferTargetTextures](
          FRDGBuilder& InGraphBuilder, const FSceneTextures& InSceneTextures) {
        CopyGBufferToTargets(InGraphBuilder, BufferTargetTextures,
                             SceneRenderer->ViewFamily, SceneRenderer->Views);
      });

  SceneRenderer->Render(GraphBuilder);
  RendererModule.GetResolvedSceneColorCallbacks().Remove(Handle);
  GraphBuilder.Execute();
  SceneRenderer->RenderThreadEnd(RHICmdList);
}
