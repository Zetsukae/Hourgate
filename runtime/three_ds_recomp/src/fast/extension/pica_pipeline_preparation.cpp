#include "fast/extension/pica_pipeline_preparation.h"
#include "fast/extension/pica_nri_vertex_input.h"
#include "fast/renderer/spirv_cache.h"
#include <stdexcept>

namespace Fast::Extension {
PicaLocallyCompiledShaders::PicaLocallyCompiledShaders(const std::filesystem::path& cacheDirectory) {
    std::error_code error;
    for (std::filesystem::directory_iterator file(Renderer::SpirvCacheDirectory(cacheDirectory), error), end;
         !error && file != end; file.increment(error)) {
        if (file->path().extension() != ".spvc") continue;
        auto entry = Renderer::ReadSpirvCacheEntry(file->path());
        // Passes of the renderer itself name a variant behind the compiler.
        if (!entry || entry->Stage == Renderer::SpirvStage::Compute ||
            entry->CompilerContract.find("/pass-") != std::string::npos) continue;
        const auto source = IdentifyPicaAotShaderSource(entry->Source);
        mShaders.insert_or_assign({entry->Stage == Renderer::SpirvStage::Vertex, source.Id, source.SecondaryHash, source.Size},
                                  std::move(entry->Words));
    }
}

std::span<const uint32_t> PicaLocallyCompiledShaders::Find(PicaAotShaderStage stage,
                                                           const PicaAotShaderSourceIdentity& source) const {
    const auto found = mShaders.find({stage == PicaAotShaderStage::Vertex, source.Id, source.SecondaryHash, source.Size});
    return found == mShaders.end() ? std::span<const uint32_t>{} : std::span<const uint32_t>(found->second);
}

PicaPipelinePreparationItem ResolvePicaPipelinePreparationItem(
    const PicaGraphicsPipelineManifestEntry& entry,
    const PicaAotShaderPack& pack, VkFormat depthFormat, PicaBuiltInFragmentLookup builtIn,
    std::span<const Renderer3ds::PicaVertexArtifact> titleVertices, const PicaLocallyCompiledShaders* compiled) {
    if (!entry.Valid() || !entry.NriFragmentAvailable ||
        entry.DescriptorSchemaVersion != pack.DescriptorSchemaVersion())
        throw std::runtime_error("incompatible NRI pipeline recipe");
    Renderer3ds::PicaDrawView draw;
    draw.Topology = entry.Topology;
    draw.CullMode = entry.CullMode;
    draw.FramebufferFlipped = entry.FramebufferFlipped;
    draw.ColorWriteMask = entry.ColorWriteMask;
    draw.FragmentOperationMode = entry.FragmentOperationMode;
    draw.LogicOperation = entry.LogicOperation;
    draw.Blend.Enabled = entry.Blend.Enabled;
    draw.Blend.EquationRgb = entry.Blend.EquationRgb;
    draw.Blend.EquationAlpha = entry.Blend.EquationAlpha;
    draw.Blend.SourceRgb = entry.Blend.SourceRgb;
    draw.Blend.DestRgb = entry.Blend.DestRgb;
    draw.Blend.SourceAlpha = entry.Blend.SourceAlpha;
    draw.Blend.DestAlpha = entry.Blend.DestAlpha;
    draw.AlphaTestEnabled = entry.AlphaTestEnabled;
    draw.DepthTestEnabled = entry.DepthTestEnabled;
    draw.DepthWriteEnabled = entry.DepthWriteEnabled;
    draw.DepthCompare = entry.DepthCompare;
    draw.Stencil.Enabled = entry.Stencil.Enabled;
    draw.Stencil.Compare = entry.Stencil.Compare;
    draw.Stencil.Reference = entry.Stencil.Reference;
    draw.Stencil.CompareMask = entry.Stencil.CompareMask;
    draw.Stencil.WriteMask = entry.Stencil.WriteMask;
    draw.Stencil.Fail = entry.Stencil.Fail;
    draw.Stencil.DepthFail = entry.Stencil.DepthFail;
    draw.Stencil.Pass = entry.Stencil.Pass;
    PicaPipelinePreparationItem item;
    item.Descriptor = BuildPicaNriPipelineState(
        draw, entry.ShaderOutputs,
        {static_cast<Renderer3ds::PicaAuxiliaryOutput>(entry.AttachmentRequirementsKey)},
        static_cast<VkSampleCountFlagBits>(entry.SampleCount), depthFormat,
        entry.WritesReactiveMask, entry.OutlineOcclusionOnly, false, entry.RequestedFeatures,
        // The inventory records specialized programs only.
        false);
    const auto& vertex = entry.VertexSource;
    item.Descriptor.VertexSpirv = Renderer3ds::FindPicaVertexArtifact(
        titleVertices, Renderer3ds::PicaShaderSourceIdentity{vertex.Id, vertex.SecondaryHash, vertex.Size}).Spirv;
    if (item.Descriptor.VertexSpirv.empty())
        item.Descriptor.VertexSpirv = pack.Find(PicaAotShaderStage::Vertex, vertex);
    const auto& source = entry.NriFragmentSource;
    if (builtIn != nullptr)
        item.Descriptor.FragmentSpirv = builtIn({source.Id, source.SecondaryHash, source.Size}, true);
    if (item.Descriptor.FragmentSpirv.empty())
        item.Descriptor.FragmentSpirv = pack.Find(PicaAotShaderStage::NriFragment, source);
    if (compiled != nullptr) {
        if (item.Descriptor.VertexSpirv.empty())
            item.Descriptor.VertexSpirv = compiled->Find(PicaAotShaderStage::Vertex, vertex);
        if (item.Descriptor.FragmentSpirv.empty())
            item.Descriptor.FragmentSpirv = compiled->Find(PicaAotShaderStage::NriFragment, source);
    }
    if (item.Descriptor.VertexSpirv.empty() || item.Descriptor.FragmentSpirv.empty())
        throw std::runtime_error("pipeline recipe shader is absent from the portable pack");
    std::vector<PicaNriSourceVertexBinding> bindings;
    std::vector<PicaNriSourceVertexAttribute> attributes;
    for (const auto& b : entry.VertexBindings)
        bindings.push_back({b.Binding, b.ByteStride, b.PerInstance});
    for (const auto& a : entry.VertexAttributes)
        attributes.push_back({a.Location, a.Binding, static_cast<PicaNriVertexScalar>(a.Format),
                              a.ComponentCount, a.ByteOffset});
    const auto layout = BuildPicaNriVertexInputLayout(bindings, attributes);
    if (!layout.Valid()) throw std::runtime_error(layout.Error);
    for (const auto& b : layout.Bindings)
        item.Bindings.push_back({b.Binding, b.ByteStride,
            b.PerInstance ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX});
    for (const auto& a : layout.Attributes)
        item.Attributes.push_back({a.Location, a.Binding, VK_FORMAT_R32G32B32A32_SFLOAT, a.ByteOffset});
    item.Descriptor.VertexBindings = item.Bindings;
    item.Descriptor.VertexAttributes = item.Attributes;
    return item;
}
} // namespace Fast::Extension
