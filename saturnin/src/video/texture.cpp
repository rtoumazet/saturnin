//
// texture.cpp
// Saturnin
//
// Copyright (c) 2021 Renaud Toumazet
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <saturnin/src/pch.h>
#include <saturnin/src/video/texture.h>
#include <saturnin/src/video/opengl/opengl_texturing.h>
#include <saturnin/src/utilities.h> // hashCombine, format

namespace uti = saturnin::utilities;

namespace saturnin::video {

using core::Log;
using core::Logger;
using core::tr;

std::unordered_map<size_t, std::shared_ptr<Texture>> Texture::texture_storage_;
SharedMutex                                          Texture::storage_mutex_;
AddressToPlaneData                                   Texture::address_to_plane_data_;

Texture::Texture(const VdpType    vp,
                 const VdpLayer   layer,
                 const u32        address,
                 const u8         color_count,
                 const u16        palette_number,
                 std::vector<u8>& texture,
                 const u16        width,
                 const u16        height,
                 const u64        key_extra,
                 const std::array<core::Vdp1VramRange, 2>& vram_ranges) :
    vdp_type_(vp),
    layer_(layer),
    width_(width),
    height_(height),
    vram_ranges_(vram_ranges),
    raw_data_(std::move(texture)) {
    key_ = calculateKey(vp, address, color_count, palette_number, key_extra);
};

void Texture::shutdown() {
    std::vector<u8>().swap(raw_data_); // Allocated texture data is deleted.
}

auto Texture::storeTexture(Texture t) -> size_t {
    UpdatableLock lock(storage_mutex_);
    texture_storage_.erase(t.key());
    texture_storage_.try_emplace(t.key(), std::make_shared<Texture>(std::move(t)));

    return t.key();
}

void Texture::storeTextures(std::vector<Texture>& textures) {
    UpdatableLock lock(storage_mutex_);
    for (auto& t : textures) {
        texture_storage_.erase(t.key());
        texture_storage_.try_emplace(t.key(), std::make_shared<Texture>(std::move(t)));
    }
}

void Texture::storePlaneData(AddressToPlaneData& address_to_plane_data) {
    UpdatableLock lock(storage_mutex_);
    address_to_plane_data_.swap(address_to_plane_data);
}

auto Texture::getPlaneData() -> AddressToPlaneData& {
    UpdatableLock lock(storage_mutex_);
    return address_to_plane_data_;
}

auto Texture::getTexture(const size_t key) -> std::optional<std::shared_ptr<Texture>> {
    ReadOnlyLock lock(storage_mutex_);
    const auto   it = texture_storage_.find(key);
    if (it == texture_storage_.end()) {
        // Expected during normal cache eviction: cleanCache erases from storage before
        // the render thread removes the corresponding textures_link_ entry.
        return std::nullopt;
    }
    // Return a copy of the shared_ptr: the texture stays alive even if cleanCache
    // erases it from the storage right after this lock is released.
    return it->second;
}

void Texture::deleteTextureData(Texture& t) {
    std::vector<u8>().swap(t.raw_data_); // Allocated texture data is deleted.
}

auto Texture::isTextureLoadingNeeded(const size_t key, const u16 width, const u16 height) -> bool {
    // Single lock for the whole check-and-update: this runs once per VDP2 cell per frame, and the previous
    // version took up to three locks per call (contains + at + flag update).
    UpdatableLock lock(storage_mutex_);
    const auto    it = texture_storage_.find(key);
    if (it == texture_storage_.end()) { return true; }

    // Dimension mismatch: same VRAM address reused with a different CMD_SIZE (VDP1).
    // Reload so the stored texture matches the requested dimensions.
    if (width != 0 && height != 0 && (it->second->width() != width || it->second->height() != height)) {
        return true;
    }

    if (it->second->isDiscarded()) {
        it->second->isDiscarded(false);
        return true;
    }
    it->second->isRecentlyUsed(true);
    return false;
}

auto Texture::isTextureKeyStored(const size_t key) -> bool {
    ReadOnlyLock lock(storage_mutex_);
    return texture_storage_.contains(key);
}

auto Texture::calculateKey(const VdpType vp,
                           const u32     address,
                           const u8      color_count,
                           const u16     palette_number,
                           const u64     key_extra) -> size_t {
    auto key = size_t{0};
    uti::hashCombine(key, vp, address, color_count, palette_number, key_extra);
    return key;
}

void Texture::discardVdp1TexturesInRanges(const std::vector<core::Vdp1VramRange>& ranges) {
    if (ranges.empty()) { return; }
    UpdatableLock lock(storage_mutex_);
    for (auto& [key, value] : texture_storage_) {
        if (value->vdpType() != VdpType::vdp1) { continue; }
        for (const auto& tex_range : value->vramRanges()) {
            if (tex_range.size == 0) { continue; }
            for (const auto& dirty_range : ranges) {
                const auto overlaps = tex_range.offset < dirty_range.offset + dirty_range.size
                                   && dirty_range.offset < tex_range.offset + tex_range.size;
                if (overlaps) {
                    value->isDiscarded(true);
                    break;
                }
            }
            if (value->isDiscarded()) { break; }
        }
    }
}

void Texture::discardCache(const VdpType t) {
    UpdatableLock lock(storage_mutex_);
    for (auto& [key, value] : texture_storage_) {
        const auto is_found    = ((value->vdpType() == t) ? true : false);
        const auto discard_elt = (t == VdpType::not_set) ? true : is_found;
        if (discard_elt) { value->isDiscarded(true); }
    }
}

void Texture::setCache(const VdpType t) {
    UpdatableLock lock(storage_mutex_);
    for (auto& [key, value] : texture_storage_) {
        const auto is_found = ((value->vdpType() == t) ? true : false);
        auto       set_elt  = (t == VdpType::not_set) ? true : is_found;
        if (set_elt) { value->isRecentlyUsed(false); }
    }
}

void Texture::cleanCache(Opengl* ogl, const VdpType t) {
    std::vector<decltype(texture_storage_)::key_type> keys_to_erase;
    {
        UpdatableLock lock(storage_mutex_);
        for (const auto& [key, value] : texture_storage_) {
            const auto is_found        = ((value->vdpType() == t) ? true : false);
            const auto is_elt_selected = (t == VdpType::not_set) ? true : is_found;
            if (is_elt_selected) {
                if (!(value->isRecentlyUsed())) {
                    keys_to_erase.emplace_back(key);
                    continue;
                }
            }
        }

        for (const auto& key : keys_to_erase) { texture_storage_.erase(key); }
    }

    // OpenGL-side updates are done after releasing the storage lock: generateTextures() takes the
    // textures-link mutex and then the storage mutex, so taking them in the opposite order here
    // (storage -> textures-link) could deadlock.
    //
    // Race window between storage erase and link removal is safe: getTexture() returns a
    // shared_ptr, so render-thread holders keep the texture alive. Callers tolerate nullopt.
    // Discarded textures are reloaded lazily via isTextureLoadingNeeded -> storeTexture ->
    // addOrUpdateTexture; no eager readd needed here.
    for (const auto& key : keys_to_erase) { ogl->texturing()->removeTextureLink(key); }
}

void Texture::deleteCache() {
    UpdatableLock lock(storage_mutex_);
    for (auto& [key, value] : texture_storage_) {
        deleteTextureData(*value);
    }
    texture_storage_.clear();
}

auto Texture::keysList() -> std::vector<DebugKey> {
    auto         list = std::vector<DebugKey>{};
    const auto   mask = std::string("{:x}");
    ReadOnlyLock lock(storage_mutex_);
    for (auto& [key, value] : texture_storage_) {
        list.emplace_back(uti::format(mask, value->key_), value->key_);
    }
    return list;
}

auto Texture::calculateTextureSize(const Size& max_size, const size_t texture_key) -> Size {
    auto       ratio   = 0.0;
    const auto texture = getTexture(texture_key);
    if (!texture.has_value()) { return Size{0, 0}; }
    if ((*texture)->width() > (*texture)->height()) {
        if ((*texture)->width() > max_size.w) {
            ratio = (*texture)->width() / max_size.w;
        } else {
            ratio = max_size.w / (*texture)->width();
        }
    } else {
        if ((*texture)->width() > max_size.h) {
            ratio = (*texture)->height() / max_size.h;
        } else {
            ratio = max_size.h / (*texture)->height();
        }
    }
    const auto width  = (*texture)->width() % max_size.w * ratio;
    const auto height = (*texture)->height() % max_size.h * ratio;

    return Size{static_cast<u16>(width), static_cast<u16>(height)};
}

auto Texture::statistics() -> std::vector<std::string> {
    ReadOnlyLock lock(storage_mutex_);
    auto         stats = std::vector<std::string>{};
    stats.push_back(uti::format("Total number of textures : {}", texture_storage_.size()));

    const auto vdp1_nb
        = std::ranges::count_if(texture_storage_, [](const auto& t) { return t.second->vdpType() == VdpType::vdp1; });
    stats.push_back(uti::format("Number of VDP1 textures : {}", vdp1_nb));

    const auto vdp2_nb
        = std::ranges::count_if(texture_storage_, [](const auto& t) { return t.second->vdpType() == VdpType::vdp2_cell; });
    stats.push_back(uti::format("Number of VDP2 textures : {}", vdp2_nb));

    auto max_width  = 0;
    auto max_height = 0;
    for (const auto& [key, value] : texture_storage_) {
        if (value->vdpType() == VdpType::vdp1) {
            if (value->height() > max_height) { max_height = value->height(); }
            if (value->width() > max_width) { max_width = value->width(); }
        }
    }
    stats.push_back(uti::format("Maximum VDP1 texture size : {}x{}", max_height, max_width));

    return stats;
}
} // namespace saturnin::video
