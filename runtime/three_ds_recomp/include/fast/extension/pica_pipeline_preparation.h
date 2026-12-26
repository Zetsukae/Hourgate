#pragma once
#include "fast/extension/pica_pipeline_manifest.h"
#include "fast/extension/pica_nri_pipeline_state.h"
#include "fast/renderer3ds/pica_shader_source_identity.h"
#include "fast/renderer3ds/pica_vertex_artifact.h"

#include <filesystem>
#include <map>
#include <tuple>

namespace Fast::Extension {
struct PicaPipelinePreparationItem {
    Renderer3ds::NriPicaGraphicsPipelineDesc Descriptor;
    std::vector<VkVertexInputBindingDescription> Bindings;
    std::vector<VkVertexInputAttributeDescription> Attributes;
    PicaPipelinePreparationItem() = default;
    PicaPipelinePreparationItem(const PicaPipelinePreparationItem&) = delete;
    PicaPipelinePreparationItem& operator=(const PicaPipelinePreparationItem&) = delete;
    PicaPipelinePreparationItem(PicaPipelinePreparationItem&&) = default;
    PicaPipelinePreparationItem& operator=(PicaPipelinePreparationItem&&) = default;
};
// A specialized fragment program's built-in SPIR-V, consulted before the
// pack (FindPicaBuiltInFragmentSpirv in a host that embeds the families).
using PicaBuiltInFragmentLookup = std::span<const uint32_t> (*)(
    const Renderer3ds::PicaShaderSourceIdentity& source, bool separateSamplers);
// The programs this computer compiled while playing, which no pack holds: the
// game reads the same files, so a pipeline prepared from them is the one drawn.
class PicaLocallyCompiledShaders {
  public:
    // Unreadable and foreign files are passed over.
    explicit PicaLocallyCompiledShaders(const std::filesystem::path& cacheDirectory);
    [[nodiscard]] std::span<const uint32_t> Find(PicaAotShaderStage stage,
                                                 const PicaAotShaderSourceIdentity& source) const;
    [[nodiscard]] size_t Size() const noexcept { return mShaders.size(); }

  private:
    std::map<std::tuple<bool, uint64_t, uint64_t, uint64_t>, std::vector<uint32_t>> mShaders;
};
// Shader spans borrow the packs and the built-in families, which must outlive
// the item.
PicaPipelinePreparationItem ResolvePicaPipelinePreparationItem(
    const PicaGraphicsPipelineManifestEntry& entry,
    const PicaAotShaderPack& pack, VkFormat depthFormat,
    PicaBuiltInFragmentLookup builtIn = nullptr,
    // The title's own vertex programs, which its draws take before the pack's:
    // a pipeline prepared with the pack's module is never the one drawn.
    std::span<const Renderer3ds::PicaVertexArtifact> titleVertices = {},
    const PicaLocallyCompiledShaders* compiled = nullptr);
} // namespace Fast::Extension
