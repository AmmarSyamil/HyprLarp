#pragma once

#include "utils/FileDescriptor.hpp"

namespace HyprLarp::App {

class InstanceManager {
  public:
    InstanceManager();
    [[nodiscard]] bool isFirstInstance() const noexcept;

  private:
    Utils::FileDescriptor lock_;
};

} // namespace HyprLarp::App
