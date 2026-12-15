// C ABI shim around DXVK's third-party DXBC → SPIR-V translator.
//
// Mirrors the original translate_dxbc_to_spirv() from android_shader_loader.cpp
// byte for byte, except that SPIR-V version capping is performed by the Rust
// caller (lsfg-shader) after translation.

#include <thirdparty/spirv.hpp>

#include <dxbc_modinfo.h>
#include <dxbc_module.h>
#include <dxbc_reader.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <new>
#include <vector>

namespace {

struct BindingOffsets {
    uint32_t bindingIndex{};
    uint32_t bindingOffset{};
    uint32_t setIndex{};
    uint32_t setOffset{};
};

} // namespace

extern "C" int32_t lsfg_dxbc_translate(const uint8_t *bytecode, size_t len,
                                       uint8_t **out, size_t *out_len,
                                       char *err, size_t err_len) {
    if (out) {
        *out = nullptr;
    }
    if (out_len) {
        *out_len = 0;
    }
    if (err && err_len > 0) {
        err[0] = '\0';
    }
    if (!bytecode || !out || !out_len) {
        if (err && err_len > 0) {
            std::snprintf(err, err_len, "invalid argument");
        }
        return -1;
    }

    try {
        dxvk::DxbcReader reader(reinterpret_cast<const char *>(bytecode), len);
        dxvk::DxbcModule module(reader);
        const dxvk::DxbcModuleInfo info{};
        auto code = module.compile(info, "CS");

        std::vector<BindingOffsets> bindingOffsets;
        std::vector<uint32_t> varIds;
        for (auto ins : code) {
            if (ins.opCode() == spv::OpDecorate) {
                if (ins.arg(2) == spv::DecorationBinding) {
                    const uint32_t varId = ins.arg(1);
                    bindingOffsets.resize(std::max(bindingOffsets.size(), size_t(varId + 1)));
                    bindingOffsets[varId].bindingIndex = ins.arg(3);
                    bindingOffsets[varId].bindingOffset = ins.offset() + 3;
                    varIds.push_back(varId);
                }
                if (ins.arg(2) == spv::DecorationDescriptorSet) {
                    const uint32_t varId = ins.arg(1);
                    bindingOffsets.resize(std::max(bindingOffsets.size(), size_t(varId + 1)));
                    bindingOffsets[varId].setIndex = ins.arg(3);
                    bindingOffsets[varId].setOffset = ins.offset() + 3;
                }
            }
            if (ins.opCode() == spv::OpFunction) {
                break;
            }
        }

        std::vector<BindingOffsets> validBindings;
        for (const auto varId : varIds) {
            const auto entry = bindingOffsets[varId];
            if (entry.bindingOffset) {
                validBindings.push_back(entry);
            }
        }

        for (size_t i = 0; i < validBindings.size(); ++i) {
            code.data()[validBindings[i].bindingOffset] = static_cast<uint8_t>(i);
        }

        const size_t byteSize = code.size();
        if (byteSize == 0) {
            return 0;
        }
        uint8_t *buffer = new (std::nothrow) uint8_t[byteSize];
        if (!buffer) {
            if (err && err_len > 0) {
                std::snprintf(err, err_len, "out of memory");
            }
            return -1;
        }
        std::memcpy(buffer, reinterpret_cast<const uint8_t *>(code.data()), byteSize);
        *out = buffer;
        *out_len = byteSize;
        return 0;
    } catch (const std::exception &e) {
        if (err && err_len > 0) {
            std::snprintf(err, err_len, "%s", e.what());
        }
        return -1;
    } catch (...) {
        if (err && err_len > 0) {
            std::snprintf(err, err_len, "unknown exception");
        }
        return -1;
    }
}

extern "C" void lsfg_dxbc_free(uint8_t *ptr, size_t len) {
    (void)len;
    delete[] ptr;
}
