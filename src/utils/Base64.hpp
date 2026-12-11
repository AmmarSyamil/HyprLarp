#pragma once

#include <string>
#include <string_view>

namespace HyprLarp::Utils {

std::string encodeBase64(std::string_view input);

} // namespace HyprLarp::Utils
