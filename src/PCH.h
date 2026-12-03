#pragma once

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

#include <memory>
#include <string>
#include <string_view>

// CommonLib's CMake-generated SKSEPluginInfo translation unit uses "..."sv.
// This PCH is force-included in every plugin translation unit, including it.
using namespace std::literals::string_view_literals;

#include <spdlog/sinks/basic_file_sink.h>
