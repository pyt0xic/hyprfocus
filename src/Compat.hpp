#pragma once

// Hyprland's plugin API has no stability guarantees. Everything that differs
// between the Hyprland releases this plugin supports is kept in this file.

#define WLR_USE_UNSTABLE

#if __has_include(<hyprland/src/desktop/view/window/Window.hpp>)
// Hyprland >= 0.57: CWindow was split up, opacity lives in CWindowPresentation.
#define HYPRFOCUS_HL_057 1
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/window/WindowPresentation.hpp>
#else
// Hyprland 0.56
#define HYPRFOCUS_HL_057 0
#include <hyprland/src/desktop/view/Window.hpp>
#endif

#include <hyprland/src/config/shared/animation/AnimationTree.hpp>
#include <hyprland/src/desktop/state/FocusState.hpp>

namespace Compat {

inline bool isMouseReason(Desktop::eFocusReason reason) {
#if HYPRFOCUS_HL_057
  // Flags. CLICK_DOWN and CLICK_UP both include CLICK.
  return reason & (Desktop::FOCUS_REASON_CLICK | Desktop::FOCUS_REASON_FFM);
#else
  return reason == Desktop::FOCUS_REASON_CLICK ||
         reason == Desktop::FOCUS_REASON_FFM;
#endif
}

inline bool isFloating(const PHLWINDOW &pWindow) {
#if HYPRFOCUS_HL_057
  return pWindow->isFloating();
#else
  return pWindow->m_isFloating;
#endif
}

inline PHLANIMVAR<float> &activeAlpha(const PHLWINDOW &pWindow) {
  return pWindow->alpha()[Desktop::View::WINDOW_ALPHA_ACTIVE];
}

// Let Hyprland pick the opacity goal again (rules, active/inactive/fullscreen).
inline void refreshOpacity(const PHLWINDOW &pWindow) {
#if HYPRFOCUS_HL_057
  pWindow->presentation().refreshValues();
#else
  pWindow->updateDecorationValues();
#endif
}

// Give a window's animations back to Hyprland. Our configs must not stay
// attached: later moves and fades would use the focus animation's curve, and
// once the plugin is unloaded they would not animate at all.
inline void restoreOpacityConfig(const PHLWINDOW &pWindow) {
  activeAlpha(pWindow)->setConfig(
      Config::animationTree()->getAnimationPropertyConfig("fadeSwitch"));
}

inline void restoreMoveConfig(const PHLWINDOW &pWindow) {
  const auto CONFIG =
      Config::animationTree()->getAnimationPropertyConfig("windowsMove");
  pWindow->sizeAnimation()->setConfig(CONFIG);
  pWindow->positionAnimation()->setConfig(CONFIG);
}

} // namespace Compat
