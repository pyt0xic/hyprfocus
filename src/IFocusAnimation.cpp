#include "IFocusAnimation.hpp"
#include "Log.hpp"

SP<Config::Values::CFloatValue>
IFocusAnimation::registerFloat(HANDLE pHandle, const std::string &name,
                               float def) {
  auto value = makeShared<Config::Values::CFloatValue>(
      m_configNames.emplace_back(name).c_str(), "hyprfocus animation setting",
      def);
  if (!HyprlandAPI::addConfigValueV2(pHandle, value))
    hyprfocus_log(Log::ERR, "Failed to register config value {}", name);
  return value;
}

SP<Config::Values::CStringValue>
IFocusAnimation::registerString(HANDLE pHandle, const std::string &name,
                                const std::string &def) {
  auto value = makeShared<Config::Values::CStringValue>(
      m_configNames.emplace_back(name).c_str(), "hyprfocus animation setting",
      def);
  if (!HyprlandAPI::addConfigValueV2(pHandle, value))
    hyprfocus_log(Log::ERR, "Failed to register config value {}", name);
  return value;
}

static SP<SAnimationPropertyConfig> makeConfig(const std::string &style) {
  auto config = makeShared<SAnimationPropertyConfig>();
  config->internalEnabled = 1;
  config->internalStyle = style;
  config->pValues = config;
  return config;
}

void IFocusAnimation::init(HANDLE pHandle, std::string animationName) {
  m_szAnimationName = animationName;

  m_pInBezier = registerString(pHandle, configPrefix() + "in_bezier", "default");
  m_pOutBezier =
      registerString(pHandle, configPrefix() + "out_bezier", "default");
  m_pInSpeed = registerFloat(pHandle, configPrefix() + "in_speed", 1.f);
  m_pOutSpeed = registerFloat(pHandle, configPrefix() + "out_speed", 5.f);

  m_sFocusInAnimConfig =
      makeConfig(HYPRFOCUS_STYLE_PREFIX + animationName + "_in");
  m_sFocusOutAnimConfig =
      makeConfig(HYPRFOCUS_STYLE_PREFIX + animationName + "_out");
}

void IFocusAnimation::onWindowFocus(PHLWINDOW pWindow, HANDLE pHandle) {
  m_sFocusInAnimConfig->internalBezier = m_pInBezier->value();
  m_sFocusInAnimConfig->internalSpeed = m_pInSpeed->value();

  m_sFocusOutAnimConfig->internalBezier = m_pOutBezier->value();
  m_sFocusOutAnimConfig->internalSpeed = m_pOutSpeed->value();
}
