#include "fast/extension/pica_nri_pipeline_state.h"
#include "fast/extension/pica_alpha_coverage_policy.h"
#include "fast/extension/pica_attachment_formats.h"
#include "fast/extension/outline_occlusion_pass.h"
#include <cstdlib>
#include <stdexcept>

namespace Fast::Extension {
namespace {
uint32_t gPicaAbOverride = 0U;
bool IsFloatColorFormat(VkFormat format) {
    switch (format) {
        case VK_FORMAT_R16_SFLOAT: case VK_FORMAT_R16G16_SFLOAT: case VK_FORMAT_R16G16B16A16_SFLOAT:
        case VK_FORMAT_R32_SFLOAT: case VK_FORMAT_R32G32_SFLOAT: case VK_FORMAT_R32G32B32A32_SFLOAT:
        case VK_FORMAT_B10G11R11_UFLOAT_PACK32: case VK_FORMAT_E5B9G9R9_UFLOAT_PACK32:
            return true;
        default:
            return false;
    }
}
}
void SetPicaAbOverride(uint32_t switches) { gPicaAbOverride = switches; }
uint32_t PicaAbOverride() { return gPicaAbOverride; }
using Renderer3ds::kPicaColorAttachmentCount;
VkFormat FindPicaDepthFormat(VkPhysicalDevice physicalDevice) {
    for (auto format : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT}) {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(physicalDevice, format, &properties);
        constexpr auto required = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
        if ((properties.optimalTilingFeatures & required) == required) return format;
    }
    throw std::runtime_error("Vulkan device has no sampleable depth attachment format");
}
VkCompareOp ToNativeVkCompare(Renderer3ds::PicaCompareFunction compare) {
    switch (compare) {
        case Renderer3ds::PicaCompareFunction::Never:
            return VK_COMPARE_OP_NEVER;
        case Renderer3ds::PicaCompareFunction::Always:
            return VK_COMPARE_OP_ALWAYS;
        case Renderer3ds::PicaCompareFunction::Equal:
            return VK_COMPARE_OP_EQUAL;
        case Renderer3ds::PicaCompareFunction::NotEqual:
            return VK_COMPARE_OP_NOT_EQUAL;
        case Renderer3ds::PicaCompareFunction::Less:
            return VK_COMPARE_OP_LESS;
        case Renderer3ds::PicaCompareFunction::LessOrEqual:
            return VK_COMPARE_OP_LESS_OR_EQUAL;
        case Renderer3ds::PicaCompareFunction::Greater:
            return VK_COMPARE_OP_GREATER;
        case Renderer3ds::PicaCompareFunction::GreaterOrEqual:
            return VK_COMPARE_OP_GREATER_OR_EQUAL;
    }
    throw std::runtime_error("invalid native PICA compare function");
}

VkStencilOp ToNativeVkStencil(Renderer3ds::PicaStencilAction action) {
    switch (action) {
        case Renderer3ds::PicaStencilAction::Keep:
            return VK_STENCIL_OP_KEEP;
        case Renderer3ds::PicaStencilAction::Zero:
            return VK_STENCIL_OP_ZERO;
        case Renderer3ds::PicaStencilAction::Replace:
            return VK_STENCIL_OP_REPLACE;
        case Renderer3ds::PicaStencilAction::Increment:
            return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
        case Renderer3ds::PicaStencilAction::Decrement:
            return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
        case Renderer3ds::PicaStencilAction::Invert:
            return VK_STENCIL_OP_INVERT;
        case Renderer3ds::PicaStencilAction::IncrementWrap:
            return VK_STENCIL_OP_INCREMENT_AND_WRAP;
        case Renderer3ds::PicaStencilAction::DecrementWrap:
            return VK_STENCIL_OP_DECREMENT_AND_WRAP;
    }
    throw std::runtime_error("invalid native PICA stencil action");
}

VkLogicOp ToNativeVkLogic(Renderer3ds::PicaLogicOperation operation) {
    switch (operation) {
        case Renderer3ds::PicaLogicOperation::Clear:
            return VK_LOGIC_OP_CLEAR;
        case Renderer3ds::PicaLogicOperation::And:
            return VK_LOGIC_OP_AND;
        case Renderer3ds::PicaLogicOperation::AndReverse:
            return VK_LOGIC_OP_AND_REVERSE;
        case Renderer3ds::PicaLogicOperation::Copy:
            return VK_LOGIC_OP_COPY;
        case Renderer3ds::PicaLogicOperation::Set:
            return VK_LOGIC_OP_SET;
        case Renderer3ds::PicaLogicOperation::CopyInverted:
            return VK_LOGIC_OP_COPY_INVERTED;
        case Renderer3ds::PicaLogicOperation::NoOp:
            return VK_LOGIC_OP_NO_OP;
        case Renderer3ds::PicaLogicOperation::Invert:
            return VK_LOGIC_OP_INVERT;
        case Renderer3ds::PicaLogicOperation::Nand:
            return VK_LOGIC_OP_NAND;
        case Renderer3ds::PicaLogicOperation::Or:
            return VK_LOGIC_OP_OR;
        case Renderer3ds::PicaLogicOperation::Nor:
            return VK_LOGIC_OP_NOR;
        case Renderer3ds::PicaLogicOperation::Xor:
            return VK_LOGIC_OP_XOR;
        case Renderer3ds::PicaLogicOperation::Equivalent:
            return VK_LOGIC_OP_EQUIVALENT;
        case Renderer3ds::PicaLogicOperation::AndInverted:
            return VK_LOGIC_OP_AND_INVERTED;
        case Renderer3ds::PicaLogicOperation::OrReverse:
            return VK_LOGIC_OP_OR_REVERSE;
        case Renderer3ds::PicaLogicOperation::OrInverted:
            return VK_LOGIC_OP_OR_INVERTED;
    }
    throw std::runtime_error("invalid native PICA logic operation");
}

VkPrimitiveTopology ToNativeVkTopology(Renderer3ds::PicaTopology topology) {
    switch (topology) {
        case Renderer3ds::PicaTopology::TriangleList:
            return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        case Renderer3ds::PicaTopology::TriangleStrip:
            return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
        case Renderer3ds::PicaTopology::TriangleFan:
            throw std::runtime_error(
                "native PICA triangle fan requires index expansion");
        case Renderer3ds::PicaTopology::GeometryShader:
            // PICA topology 3 selects the programmable primitive setup path,
            // whose assembled output is a triangle list. Geometry shader
            // enablement is tracked independently by pipeline.use_gs.
            return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    }
    throw std::runtime_error("invalid native PICA topology");
}

bool UsesTranslucentBlend(const Renderer3ds::NativeBlendState& blend) {
    return !Renderer3ds::PicaBlendReplacesDestination(blend);
}

VkBlendOp ToNativeVkBlendOperation(Renderer3ds::NativeBlendEquation equation) {
    switch (equation) {
        case Renderer3ds::NativeBlendEquation::Add:
            return VK_BLEND_OP_ADD;
        case Renderer3ds::NativeBlendEquation::Subtract:
            return VK_BLEND_OP_SUBTRACT;
        case Renderer3ds::NativeBlendEquation::ReverseSubtract:
            return VK_BLEND_OP_REVERSE_SUBTRACT;
        case Renderer3ds::NativeBlendEquation::Min:
            return VK_BLEND_OP_MIN;
        case Renderer3ds::NativeBlendEquation::Max:
            return VK_BLEND_OP_MAX;
    }
    throw std::runtime_error("invalid native PICA blend equation");
}

VkBlendFactor ToNativeVkBlendFactor(Renderer3ds::NativeBlendFactor factor) {
    switch (factor) {
        case Renderer3ds::NativeBlendFactor::Zero:
            return VK_BLEND_FACTOR_ZERO;
        case Renderer3ds::NativeBlendFactor::One:
            return VK_BLEND_FACTOR_ONE;
        case Renderer3ds::NativeBlendFactor::SourceColor:
            return VK_BLEND_FACTOR_SRC_COLOR;
        case Renderer3ds::NativeBlendFactor::OneMinusSourceColor:
            return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
        case Renderer3ds::NativeBlendFactor::DestColor:
            return VK_BLEND_FACTOR_DST_COLOR;
        case Renderer3ds::NativeBlendFactor::OneMinusDestColor:
            return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
        case Renderer3ds::NativeBlendFactor::SourceAlpha:
            return VK_BLEND_FACTOR_SRC_ALPHA;
        case Renderer3ds::NativeBlendFactor::OneMinusSourceAlpha:
            return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        case Renderer3ds::NativeBlendFactor::DestAlpha:
            return VK_BLEND_FACTOR_DST_ALPHA;
        case Renderer3ds::NativeBlendFactor::OneMinusDestAlpha:
            return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
        case Renderer3ds::NativeBlendFactor::ConstantColor:
            return VK_BLEND_FACTOR_CONSTANT_COLOR;
        case Renderer3ds::NativeBlendFactor::OneMinusConstantColor:
            return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
        case Renderer3ds::NativeBlendFactor::ConstantAlpha:
            return VK_BLEND_FACTOR_CONSTANT_ALPHA;
        case Renderer3ds::NativeBlendFactor::OneMinusConstantAlpha:
            return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
        case Renderer3ds::NativeBlendFactor::SourceAlphaSaturate:
            return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
    }
    throw std::runtime_error("invalid native PICA blend factor");
}


Renderer3ds::NriPicaGraphicsPipelineDesc BuildPicaNriPipelineState(
    const Renderer3ds::PicaDrawView& draw,
    const PicaFragmentInstrumentationOutputLayout& outputs,
    Renderer3ds::PicaAttachmentRequirements attachments,
    VkSampleCountFlagBits samples, VkFormat depthFormat,
    bool writesReactiveMask, bool outlineOcclusionOnly, bool geometryGuideAtReset,
    PicaShaderInstrumentationFeature requestedFeatures, bool supersetProgram) {
    VkPipelineDepthStencilStateCreateInfo depthStencil{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depthStencil.depthTestEnable = draw.DepthTestEnabled ||
                                   draw.DepthWriteEnabled;
    depthStencil.depthWriteEnable = draw.DepthWriteEnabled;
    depthStencil.depthCompareOp = draw.DepthTestEnabled
                                      ? ToNativeVkCompare(draw.DepthCompare)
                                      : VK_COMPARE_OP_ALWAYS;
    depthStencil.stencilTestEnable = draw.Stencil.Enabled;
    const VkStencilOpState stencil{
        ToNativeVkStencil(draw.Stencil.Fail),
        ToNativeVkStencil(draw.Stencil.Pass),
        ToNativeVkStencil(draw.Stencil.DepthFail),
        ToNativeVkCompare(draw.Stencil.Compare), draw.Stencil.CompareMask,
        draw.Stencil.WriteMask, draw.Stencil.Reference};
    depthStencil.front = stencil;
    depthStencil.back = stencil;

    VkPipelineColorBlendAttachmentState attachment{};
    const bool shadowProducer = draw.FragmentOperationMode == 3U;
    attachment.blendEnable = !shadowProducer && draw.Blend.Enabled;
    attachment.colorBlendOp =
        ToNativeVkBlendOperation(draw.Blend.EquationRgb);
    attachment.alphaBlendOp =
        ToNativeVkBlendOperation(draw.Blend.EquationAlpha);
    attachment.srcColorBlendFactor =
        ToNativeVkBlendFactor(draw.Blend.SourceRgb);
    attachment.dstColorBlendFactor =
        ToNativeVkBlendFactor(draw.Blend.DestRgb);
    attachment.srcAlphaBlendFactor =
        ToNativeVkBlendFactor(draw.Blend.SourceAlpha);
    attachment.dstAlphaBlendFactor =
        ToNativeVkBlendFactor(draw.Blend.DestAlpha);
    attachment.colorWriteMask = 0;
    if (!shadowProducer && (draw.ColorWriteMask & 1U) != 0U) {
        attachment.colorWriteMask |= VK_COLOR_COMPONENT_R_BIT;
    }
    if (!shadowProducer && (draw.ColorWriteMask & 2U) != 0U) {
        attachment.colorWriteMask |= VK_COLOR_COMPONENT_G_BIT;
    }
    if (!shadowProducer && (draw.ColorWriteMask & 4U) != 0U) {
        attachment.colorWriteMask |= VK_COLOR_COMPONENT_B_BIT;
    }
    if (!shadowProducer && (draw.ColorWriteMask & 8U) != 0U) {
        attachment.colorWriteMask |= VK_COLOR_COMPONENT_A_BIT;
    }
    VkPipelineColorBlendAttachmentState guideAttachment{};
    const bool writesNormalGuide = !shadowProducer && draw.DepthTestEnabled &&
                                   draw.DepthWriteEnabled &&
                                   (draw.ColorWriteMask & 7U) != 0U;
    const bool sceneDomainBlendedOverlay =
        outputs.SceneDomainBlendedOverlay;
    const bool sceneDomainNormalOverlay =
        outputs.SceneDomainNormalOverlay;
    const bool sceneDomainAmbientOverlay =
        outputs.SceneDomainAmbientOverlay;
    const bool sceneDomainTransparentDepthOverlay =
        outputs.SceneDomainTransparentDepthOverlay;
    const auto configureOverlayCoverage =
        [sceneDomainBlendedOverlay, &draw](
            VkPipelineColorBlendAttachmentState& state) {
            state.colorWriteMask = VK_COLOR_COMPONENT_A_BIT;
            state.blendEnable =
                sceneDomainBlendedOverlay ? VK_TRUE : VK_FALSE;
            if (sceneDomainBlendedOverlay) {
                state.alphaBlendOp = VK_BLEND_OP_ADD;
                state.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
                // Coverage follows native RGB destination transmission, not
                // output opacity: additive particles must retain the scene.
                state.dstAlphaBlendFactor =
                    ToNativeVkBlendFactor(draw.Blend.DestRgb);
            }
        };
    if (sceneDomainNormalOverlay) {
        configureOverlayCoverage(guideAttachment);
    } else {
        guideAttachment.colorWriteMask = writesNormalGuide
            ? VK_COLOR_COMPONENT_R_BIT |
                  VK_COLOR_COMPONENT_G_BIT |
                  VK_COLOR_COMPONENT_B_BIT |
                  VK_COLOR_COMPONENT_A_BIT
            : 0U;
    }
    VkPipelineColorBlendAttachmentState materialAttachment{};
    materialAttachment.colorWriteMask = writesNormalGuide
        ? VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
              VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
        : 0U;
    if (writesReactiveMask) {
        materialAttachment.colorWriteMask |= VK_COLOR_COMPONENT_A_BIT;
        materialAttachment.blendEnable = VK_TRUE;
        materialAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        materialAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        materialAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
        materialAttachment.alphaBlendOp = VK_BLEND_OP_MAX;
        materialAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        materialAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    }
    VkPipelineColorBlendAttachmentState rigidMotionAttachment{};
    if (sceneDomainTransparentDepthOverlay) {
        // Only the isolated coverage pass may publish native occlusion. The
        // primary color pass tests mixed depth, which can contain extension Grass.
        rigidMotionAttachment.colorWriteMask = 0;
        rigidMotionAttachment.blendEnable = VK_TRUE;
        rigidMotionAttachment.alphaBlendOp = VK_BLEND_OP_MAX;
        rigidMotionAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        rigidMotionAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    } else {
        rigidMotionAttachment.colorWriteMask = writesNormalGuide
            ? VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                  VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
            : 0U;
    }
    VkPipelineColorBlendAttachmentState ambientAttachment{};
    if (sceneDomainAmbientOverlay) {
        configureOverlayCoverage(ambientAttachment);
    } else if (outputs.WritesAmbientGuide) {
        ambientAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    }
    VkPipelineColorBlendAttachmentState outlineGeometryAttachment{};
    // Integer channels, never blended: R/A native normal and depth, G/B the
    // visible surface's face normal and kind.
    outlineGeometryAttachment.colorWriteMask =
        (outputs.WritesOutlineGeometryGuide ? VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_A_BIT : 0U) |
        (outputs.WritesFaceNormalGuide ? VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT : 0U);
    // A depth-initializing atmosphere draw (the title's sky: depth compare
    // Always with depth writes, the instrumentation's raster initializer) is no
    // geometric surface: its specialized program stores the cleared geometry
    // guide (normal 0, kind 0, depth 1.0) in the channels it writes (R|A for
    // outlines, G|B for the face normal). When the guide already holds those
    // values everywhere (geometryGuideAtReset: a full colour fill reset it and
    // nothing wrote it since - MM3D fills the scene colour right before its
    // sky), the write is a partial read-modify-write of 16 B per pixel that
    // changes nothing, and is masked. (The always-available program would
    // also store a face normal and kind 1; masked, it keeps the cleared values
    // its specialized program writes.) A sky that initializes the guide itself
    // (no fill before it, as in OoT3D) keeps the write.
    // TRIAEVUM_ATMOSPHERE_GEOMETRY_WRITE=1 keeps it always (developer A/B).
    static const bool atmosphereGeometryWrite = std::getenv("TRIAEVUM_ATMOSPHERE_GEOMETRY_WRITE") != nullptr;
    if (geometryGuideAtReset && !atmosphereGeometryWrite &&
        (PicaAbOverride() & kPicaAbAtmosphereGeometryWrite) == 0U &&
        draw.Composition.Layer == Renderer3ds::PicaCompositionLayer::Atmosphere && draw.DepthWriteEnabled &&
        draw.DepthCompare == Renderer3ds::PicaCompareFunction::Always &&
        (outputs.WritesOutlineGeometryGuide || outputs.WritesFaceNormalGuide))
        outlineGeometryAttachment.colorWriteMask = 0U;
    // Full geometry guide write (default; TRIAEVUM_GEOMETRY_GUIDE_FULL_WRITE=0
    // keeps the partial one). A specialized program that stores the face
    // normal (G|B) and no outline geometry first sets the whole output to the
    // cleared value (0, 0, 0, 1.0f) and leaves R/A there. With the draw not
    // requesting the outline geometry (Toon outlines off, which is global for
    // depth-writing scene draws), nothing in the frame stores anything but the
    // cleared value in R/A (clears, fills and the outline-clear programs; grass
    // and the superset program write G/B only, or R/A cleared), so the
    // unmasked store writes the bits already there and replaces a 16 B
    // read-modify-write by a full write. R/A are read only by the outline
    // passes (Toon outline, scanout outline), which run only with outlines on.
    // Not for the superset program (it may store a different G/B than its
    // specialized program would, see above).
    static const bool fullGeometryWrite = [] {
        const char* value = std::getenv("TRIAEVUM_GEOMETRY_GUIDE_FULL_WRITE");
        return value == nullptr || value[0] != '0';
    }();
    constexpr VkColorComponentFlags kFaceNormalChannels = VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT;
    if (fullGeometryWrite && !supersetProgram && (PicaAbOverride() & kPicaAbGeometryGuidePartial) == 0U &&
        outputs.WritesFaceNormalGuide && !outputs.WritesOutlineGeometryGuide &&
        !HasPicaShaderInstrumentationFeature(requestedFeatures, PicaShaderInstrumentationFeature::OutlineGeometryGuide) &&
        outlineGeometryAttachment.colorWriteMask == kFaceNormalChannels)
        outlineGeometryAttachment.colorWriteMask = 0xFU;
    VkPipelineColorBlendAttachmentState fogAttachment{};
    fogAttachment.colorWriteMask = outputs.WritesFogGuide ? 0xfU : 0U;
    VkPipelineColorBlendAttachmentState albedoAttachment{};
    if (outputs.SceneDomainAlbedoOverlay)
        configureOverlayCoverage(albedoAttachment);
    else
        albedoAttachment.colorWriteMask = outputs.WritesDiffuseAlbedoGuide ? 0xfU : 0U;
    std::array<VkPipelineColorBlendAttachmentState, kPicaColorAttachmentCount> colorAttachments{
        attachment,        guideAttachment, materialAttachment,       rigidMotionAttachment,
        ambientAttachment, fogAttachment,   outlineGeometryAttachment, albedoAttachment
    };
    if ((PicaAbOverride() & kPicaAbProbeNoColorWrite) != 0U) colorAttachments[0].colorWriteMask = 0U;
    if (outlineOcclusionOnly) ConfigureOutlineOcclusionPass(depthStencil, colorAttachments);

    Renderer3ds::NriPicaGraphicsPipelineDesc result;
    result.Topology = ToNativeVkTopology(draw.Topology);
    result.CullMode = draw.CullMode == Renderer3ds::NativeCullMode::KeepAll
        ? VK_CULL_MODE_NONE
        : (draw.FramebufferFlipped ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_BACK_BIT);
    result.FrontFace = draw.CullMode == Renderer3ds::NativeCullMode::KeepCounterClockwise
        ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
    result.Samples = samples;
    result.AlphaToCoverage = ResolvePicaAlphaCoveragePolicy(
        samples, draw.AlphaTestEnabled, draw.DepthTestEnabled, draw.DepthWriteEnabled,
        UsesTranslucentBlend(draw.Blend), draw.ColorWriteMask).Enable;
    result.DepthTest = depthStencil.depthTestEnable != VK_FALSE;
    result.DepthWrite = depthStencil.depthWriteEnable != VK_FALSE;
    result.DepthCompare = depthStencil.depthCompareOp;
    result.StencilTest = depthStencil.stencilTestEnable != VK_FALSE;
    result.FrontStencil = depthStencil.front;
    result.BackStencil = depthStencil.back;
    // An unbound guide declares no format and no writes.
    result.ColorFormats = BoundPicaColorAttachmentFormats(attachments);
    for (size_t index = 0; index < colorAttachments.size(); ++index)
        if (result.ColorFormats[index] == VK_FORMAT_UNDEFINED) colorAttachments[index] = {};
    result.Colors = colorAttachments;
    result.LogicOpEnabled = !shadowProducer && !draw.Blend.Enabled;
    result.LogicOp = ToNativeVkLogic(draw.LogicOperation);
    // Destination-replacing state without the destination read (default;
    // TRIAEVUM_REPLACE_BLEND_OFF=0 keeps it). ONE/ZERO with ADD stores the
    // (clamped, converted) source: exact for UNORM colour targets, where the
    // destination term is 0 * d = 0; a float target is left blended (0 * Inf
    // or NaN is NaN). The COPY logic op is the identity on integer and
    // normalized attachments; it is dropped only when no such attachment that
    // is written has blending configured (the logic op disables it there).
    static const bool replaceBlendOff = [] {
        const char* value = std::getenv("TRIAEVUM_REPLACE_BLEND_OFF");
        return value == nullptr || value[0] != '0';
    }();
    if (replaceBlendOff && (PicaAbOverride() & kPicaAbReplaceBlend) == 0U) {
        if (result.Colors[0].blendEnable != VK_FALSE && Renderer3ds::PicaBlendReplacesDestination(draw.Blend) &&
            !IsFloatColorFormat(result.ColorFormats[0]))
            result.Colors[0].blendEnable = VK_FALSE;
        if (result.LogicOpEnabled && result.LogicOp == VK_LOGIC_OP_COPY) {
            bool blendedFixedPoint = false;
            for (size_t index = 0; index < result.Colors.size(); ++index)
                blendedFixedPoint = blendedFixedPoint ||
                    (result.ColorFormats[index] != VK_FORMAT_UNDEFINED && !IsFloatColorFormat(result.ColorFormats[index]) &&
                     result.Colors[index].colorWriteMask != 0U && result.Colors[index].blendEnable != VK_FALSE);
            if (!blendedFixedPoint) result.LogicOpEnabled = false;
        }
    }
    result.ColorAttachmentCount = attachments.ColorAttachmentCount();
    result.DepthStencilFormat = depthFormat;
    return result;
}
PicaPrepassEligibility ResolvePicaPrepassEligibility(const Renderer3ds::NriPicaGraphicsPipelineDesc& state) {
    PicaPrepassEligibility result;
    const VkCompareOp compare = state.DepthCompare;
    bool blends = false;
    uint64_t masks = 0;
    for (size_t location = 0; location < state.Colors.size(); ++location) {
        // ONE/ZERO with ADD replaces the destination exactly (no read).
        const auto& color = state.Colors[location];
        const bool replaces = color.colorBlendOp == VK_BLEND_OP_ADD && color.alphaBlendOp == VK_BLEND_OP_ADD &&
            color.srcColorBlendFactor == VK_BLEND_FACTOR_ONE && color.dstColorBlendFactor == VK_BLEND_FACTOR_ZERO &&
            color.srcAlphaBlendFactor == VK_BLEND_FACTOR_ONE && color.dstAlphaBlendFactor == VK_BLEND_FACTOR_ZERO;
        blends = blends || (color.blendEnable != VK_FALSE && color.colorWriteMask != 0U && !replaces);
        masks |= static_cast<uint64_t>(state.Colors[location].colorWriteMask & 0xfU) << (4U * location);
    }
    if (!state.DepthTest || !state.DepthWrite) result.Reason = 1;
    else if (compare != VK_COMPARE_OP_LESS_OR_EQUAL && compare != VK_COMPARE_OP_GREATER_OR_EQUAL &&
             compare != VK_COMPARE_OP_LESS && compare != VK_COMPARE_OP_GREATER)
        result.Reason = 4;
    else if (state.StencilTest) result.Reason = 5;
    else if (blends) result.Reason = 6;
    else if (state.LogicOpEnabled && state.LogicOp != VK_LOGIC_OP_COPY) result.Reason = 7;
    else if (state.AlphaToCoverage || state.Samples != VK_SAMPLE_COUNT_1_BIT) result.Reason = 8;
    // Strict compare without culling: a two-sided surface drawn as two
    // coincident triangles of one draw has two fragments at the same depth
    // per pixel, where LESS keeps the first and the EQUAL pass the last.
    else if ((compare == VK_COMPARE_OP_LESS || compare == VK_COMPARE_OP_GREATER) &&
             state.CullMode == VK_CULL_MODE_NONE)
        result.Reason = 12;
    else result.Signature = masks | (static_cast<uint64_t>(compare) << 40U) | (1ULL << 63U);
    return result;
}

void ApplyPicaPrepassVariant(Renderer3ds::NriPicaGraphicsPipelineDesc& state, PicaPrepassVariant variant) {
    if (variant == PicaPrepassVariant::DepthOnly || variant == PicaPrepassVariant::DepthOnlyProgram) {
        for (auto& color : state.Colors) color.colorWriteMask = 0U;
    } else if (variant == PicaPrepassVariant::Equal) {
        state.DepthCompare = VK_COMPARE_OP_EQUAL;
        state.DepthWrite = false;
    }
}

std::span<const uint32_t> PicaEmptyFragmentSpirv() noexcept {
    // OpCapability Shader; OpMemoryModel Logical GLSL450; OpEntryPoint
    // Fragment %1 "main"; OpExecutionMode %1 OriginUpperLeft; %2 void;
    // %3 fn(void); %1 = OpFunction; OpLabel; OpReturn; OpFunctionEnd.
    static constexpr uint32_t kEmptyFragmentSpirv[] = {
        0x07230203U, 0x00010000U, 0U, 5U, 0U,
        0x00020011U, 1U,
        0x0003000EU, 0U, 1U,
        0x0005000FU, 4U, 1U, 0x6E69616DU, 0U,
        0x00030010U, 1U, 7U,
        0x00020013U, 2U,
        0x00030021U, 3U, 2U,
        0x00050036U, 2U, 1U, 0U, 3U,
        0x000200F8U, 4U,
        0x000100FDU,
        0x00010038U,
    };
    return kEmptyFragmentSpirv;
}

PicaFragmentEffects FindPicaFragmentEffects(std::span<const uint32_t> spirv) noexcept {
    constexpr uint32_t kExecutionMode = 16U, kDepthReplacing = 12U, kImageTexelPointer = 60U, kImageWrite = 99U,
                       kAtomicFirst = 227U, kAtomicLast = 242U, kKill = 252U, kTerminateInvocation = 4416U,
                       kDemoteToHelper = 5380U;
    PicaFragmentEffects result;
    for (size_t at = 5U; at < spirv.size();) {
        const uint32_t operation = spirv[at] & 0xffffU, words = spirv[at] >> 16U;
        if (words == 0U) break;
        if (operation == kKill || operation == kTerminateInvocation || operation == kDemoteToHelper)
            result.Discards = true;
        else if (operation == kImageWrite || operation == kImageTexelPointer ||
                 (operation >= kAtomicFirst && operation <= kAtomicLast) ||
                 (operation == kExecutionMode && words > 2U && at + 2U < spirv.size() &&
                  spirv[at + 2U] == kDepthReplacing))
            result.WritesDepthOrImages = true;
        at += words;
    }
    return result;
}

} // namespace Fast::Extension
