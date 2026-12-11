#pragma once

#include "geometry/GeometryTypes.hpp"

#include <cstdint>
#include <span>
#include <string>

namespace HyprLarp::Rendering {

class KittyRenderer {
  public:
    KittyRenderer() = default;
    ~KittyRenderer();
    KittyRenderer(const KittyRenderer&) = delete;
    KittyRenderer& operator=(const KittyRenderer&) = delete;

    bool renderImage(int width, int height, std::span<const std::uint8_t> rgba,
                     const Geometry::LayoutRender& layout, std::uint64_t sequence);
    void clear();
    static void setCursorVisible(bool visible);
    static void clearTerminal();

  private:
    std::string pendingShmName_;
};

} // namespace HyprLarp::Rendering
