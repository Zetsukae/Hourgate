if(NOT NRI_SOURCE_DIR)
    message(FATAL_ERROR "NRI_SOURCE_DIR is required")
endif()

# NRI passes VK_LOGIC_OP_MAX_ENUM (0x7FFFFFFF) as the operation of a pipeline
# without a logic operation. Vulkan ignores the value then, but Mesa's Intel
# driver (anv 26.2, Gen9) enabled the logic operation in the hardware blend
# state with it, as CLEAR: unblended draws came out black and blended ones hung
# the GPU (VK_ERROR_DEVICE_LOST). COPY is the identity.
set(_path "${NRI_SOURCE_DIR}/Source/VK/PipelineVK.hpp")
set(_old "    colorBlendState.logicOp = GetLogicOp(om.logicOp);")
set(_new "    colorBlendState.logicOp = om.logicOp != LogicOp::NONE ? GetLogicOp(om.logicOp) : VK_LOGIC_OP_COPY; // OOT3D: a valid value while disabled")
file(READ "${_path}" _source)
string(FIND "${_source}" "${_new}" _already_patched)
if(NOT _already_patched EQUAL -1)
    return()
endif()
string(FIND "${_source}" "${_old}" _patch_site)
if(_patch_site EQUAL -1)
    message(FATAL_ERROR "NRI PipelineVK.hpp changed; update the OOT3D disabled logic operation patch")
endif()
string(REPLACE "${_old}" "${_new}" _source "${_source}")
file(WRITE "${_path}" "${_source}")
