#pragma once

#define WLR_USE_UNSTABLE

#include <hyprland/src/config/values/types/FloatValue.hpp>
#include <hyprland/src/config/values/types/StringValue.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprutils/animation/AnimationConfig.hpp>

#include <deque>

using namespace Hyprutils::Memory;
using namespace Hyprutils::Animation;

// Prefix of the style name of every animation config this plugin creates.
inline constexpr const char *HYPRFOCUS_STYLE_PREFIX = "hyprfocus_";

class IFocusAnimation {
public:
  virtual ~IFocusAnimation() = default;
  virtual void onWindowFocus(PHLWINDOW pWindow, HANDLE pHandle);
  virtual void init(HANDLE pHandle, std::string animationName);

  SP<Config::Values::CFloatValue>
  registerFloat(HANDLE pHandle, const std::string &name, float def);
  SP<Config::Values::CStringValue> registerString(HANDLE pHandle,
                                                  const std::string &name,
                                                  const std::string &def);

  SP<SAnimationPropertyConfig> m_sFocusInAnimConfig;
  SP<SAnimationPropertyConfig> m_sFocusOutAnimConfig;

  std::string m_szAnimationName;

  SP<Config::Values::CStringValue> m_pInBezier;
  SP<Config::Values::CStringValue> m_pOutBezier;
  SP<Config::Values::CFloatValue> m_pInSpeed;
  SP<Config::Values::CFloatValue> m_pOutSpeed;

  // Config values only keep a const char* to their name. A deque never moves
  // its elements, so those pointers stay valid.
  std::deque<std::string> m_configNames;

  std::string configPrefix() {
    return std::string("plugin:hyprfocus:") + m_szAnimationName + ":";
  }
};
