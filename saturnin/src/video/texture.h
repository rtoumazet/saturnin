//
// texture.h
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

// Texture definition. Will be used by VDP1 and VDP2 parts.

#pragma once

#include <array> // array
#include <vector> // vector
#include <saturnin/src/emulator_defs.h>
#include <saturnin/src/memory_constants.h> // Vdp1VramRange
#include <saturnin/src/video/vdp2/vdp2.h> // ColorCount

namespace saturnin::video {

// class Opengl;
using DebugKey = std::pair<std::string, size_t>; // Debug information of the texture and its key.

enum class StorageType { current, previous };

class Texture {
  public:
    // Constructors / Destructors
    Texture() = delete;
    Texture(const VdpType    vp,
            const VdpLayer   layer,
            const u32        address,
            const u8         color_count,
            const u16        palette_number,
            std::vector<u8>& texture,
            const u16        width,
            const u16        height,
            const u64        key_extra    = 0,
            const std::array<core::Vdp1VramRange, 2>& vram_ranges = {});
    Texture(const Texture&)                      = default;
    Texture(Texture&&)                           = default;
    auto operator=(const Texture&) & -> Texture& = default;
    auto operator=(Texture&&) & -> Texture&      = default;
    ~Texture() { shutdown(); };

    // Accessors / Mutators
    auto key() const { return key_; }
    auto width() const { return width_; }
    auto height() const { return height_; }
    auto rawData() const -> const std::vector<u8>& { return raw_data_; }
    auto isDiscarded() const { return is_discarded_; }
    void isDiscarded(const bool discarded) { is_discarded_ = discarded; }
    auto isRecentlyUsed() const { return is_recently_used_; }
    void isRecentlyUsed(const bool used) { is_recently_used_ = used; }
    auto vdpType() const { return vdp_type_; }
    auto layer() const { return layer_; }
    // VDP1 VRAM ranges (offset + byte size) this texture was built from. Empty for VDP2 textures.
    auto vramRanges() const -> const std::array<core::Vdp1VramRange, 2>& { return vram_ranges_; }

    // Releases ressources.
    void shutdown();

    // Stores a texture, replacing the existing one if any.
    static auto storeTexture(Texture t) -> size_t;

    // Stores a vector of textures.
    static void storeTextures(std::vector<Texture>& textures);

    // Stores plane data needed to generate plane textures
    static void storePlaneData(AddressToPlaneData& address_to_plane_data);

    // Gets plane data
    static auto getPlaneData() -> AddressToPlaneData&;

    // Gets a texture. Returns a shared_ptr so the texture stays alive even if
    // concurrently erased from the storage by cleanCache on the emulation thread.
    static auto getTexture(const size_t key) -> std::optional<std::shared_ptr<Texture>>;

    // Deletes raw data of the texture
    static void deleteTextureData(Texture& t);

    // Checks if the texture linked to the key needs to be loaded / reloaded. Not stored ->
    // texture will be loaded. Stored but discarded -> texture will be reloaded. Stored and
    // not discarded -> texture will be reused.
    // When width/height are provided (non-zero), a dimension mismatch also triggers a reload:
    // this handles VDP1 VRAM addresses reused with different CMD_SIZE values.
    static auto isTextureLoadingNeeded(const size_t key, const u16 width = 0, const u16 height = 0) -> bool;

    static auto isTextureKeyStored(const size_t key) -> bool;

    // Calculates the texture key that will be used in the storage.
    // key_extra allows callers (VDP1) to mix additional settings that change the baked texels
    // (color bank, transparent pixel flag, color RAM configuration) into the key.
    static auto calculateKey(const VdpType vp,
                             const u32     address,
                             const u8      color_count,
                             const u16     palette_number = 0,
                             const u64     key_extra      = 0) -> size_t;

    // Marks cached VDP1 textures built from one of the given VRAM ranges as discarded, so they are
    // reloaded from the current VRAM/CRAM content at the next draw.
    static void discardVdp1TexturesInRanges(const std::vector<core::Vdp1VramRange>& ranges);

    // Clears the unused textures

    // static auto clearUnusedTextures() -> std::vector<u32>;

    // Marks textures in the pool as discarded.
    static void discardCache(const VdpType t = VdpType::not_set);

    // Sets every texture in the cache as unused.
    static void setCache(const VdpType t = VdpType::not_set);

    // Removes unused textures from the cache.
    static void cleanCache(Opengl* ogl, const VdpType t = VdpType::not_set);

    // Deletes the cache content.
    static void deleteCache();

    // Returns the detailed list of textures.
    static auto keysList() -> std::vector<DebugKey>;

    // Gets the statistics.
    static auto statistics() -> std::vector<std::string>;

    // Returns the texture size within max_size while keeping image ratio.
    static auto calculateTextureSize(const Size& max_size, const size_t texture_key) -> Size;

  private:
    static std::unordered_map<size_t, std::shared_ptr<Texture>> texture_storage_; // The current texture storage.
    static SharedMutex                         storage_mutex_;         // Used for multithreading access to the texture pool.
    static AddressToPlaneData                  address_to_plane_data_; // Information describing the address to plane

    VdpType  vdp_type_{VdpType::not_set}; // What kind of VDP type is linked to this texture.
    VdpLayer layer_;                      // Layer linked to this texture.
    u16      width_{};                    // The texture width.
    u16      height_{};                   // The texture height.
    bool     is_discarded_{false};        // True if the texture is discarded.
    bool     is_recently_used_{true};     // True if the texture was used during the current frame.
                                          //    bool    delete_on_gpu_{false};       // True to delete the texture on the GPU.
    size_t key_{};                        // The key of the part.
    u32    api_handle_{};                 // Handle to the graphics API.

    // VDP1 VRAM ranges (character data, and lookup table for color mode 1) this texture was built
    // from. Used to invalidate the texture when the game rewrites this data. Empty for VDP2.
    std::array<core::Vdp1VramRange, 2> vram_ranges_{};

    std::vector<u8> raw_data_{}; // Raw texture data.
};

} // namespace saturnin::video
