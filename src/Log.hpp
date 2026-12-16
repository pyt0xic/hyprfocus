#pragma once
#define WLR_USE_UNSTABLE
#include <hyprland/src/debug/log/Logger.hpp>

template <typename... Args>
void hyprfocus_log(Hyprutils::CLI::eLogLevel level,
                   std::format_string<Args...> fmt, Args &&...args) {
  if (!Log::logger)
    return;
  Log::logger->log(level, "[hyprfocus] {}",
                   std::format(fmt, std::forward<Args>(args)...));
}
