#include "Compat.hpp"
#include "Flash.hpp"
#include "Globals.hpp"
#include "Log.hpp"
#include "Shrink.hpp"
#include "Slide.hpp"

#include <hyprland/src/config/values/types/BoolValue.hpp>
#include <hyprland/src/desktop/state/WindowState.hpp>
#include <hyprland/src/event/EventBus.hpp>

static PHLWINDOWREF g_pPreviouslyFocusedWindow;
static PHLWORKSPACEREF g_pPreviousWorkspace;

static std::unordered_map<std::string, std::unique_ptr<IFocusAnimation>>
    g_mAnimations;

static CHyprSignalListener g_activeWindowListener;

static SP<Config::Values::CBoolValue> g_pEnabled;
static SP<Config::Values::CBoolValue> g_pAnimateWorkspaceChange;
static SP<Config::Values::CBoolValue> g_pAnimateFloating;
static SP<Config::Values::CStringValue> g_pFocusAnimation;
static SP<Config::Values::CStringValue> g_pMouseFocusAnimation;


static void flashWindow(PHLWINDOW pWindow, bool mouse = false) {
  std::string name = mouse ? g_pMouseFocusAnimation->value() : "";
  if (name.empty())
    name = g_pFocusAnimation->value();

  const auto it = g_mAnimations.find(name);
  if (it == g_mAnimations.end()) {
    hyprfocus_log(Log::WARN, "Unknown focus animation: {}", name);
    return;
  }

  hyprfocus_log(Log::DEBUG, "Animating window with: {}", name);
  it->second->onWindowFocus(pWindow, PHANDLE);
}

static SDispatchResult flashCurrentWindow(std::string) {
  if (!g_pEnabled->value())
    return {.success = false, .error = "hyprfocus is disabled"};

  const auto PWINDOW = g_pPreviouslyFocusedWindow.lock();
  if (!PWINDOW || !Desktop::View::validMapped(PWINDOW))
    return {.success = false, .error = "hyprfocus: no focused window"};

  flashWindow(PWINDOW);
  return {};
}

// hl.plugin.hyprfocus.animatefocused()
static int luaAnimateFocused(lua_State *) {
  const auto RESULT = flashCurrentWindow("");
  if (!RESULT.success)
    hyprfocus_log(Log::WARN, "animatefocused: {}", RESULT.error);
  return 0;
}

static void onActiveWindowChange(PHLWINDOW pWindow,
                                 Desktop::eFocusReason reason) {
  if (!pWindow || pWindow == g_pPreviouslyFocusedWindow)
    return;

  const bool SAMEWORKSPACE = pWindow->m_workspace == g_pPreviousWorkspace;
  g_pPreviouslyFocusedWindow = pWindow;
  g_pPreviousWorkspace = pWindow->m_workspace;

  if (!g_pEnabled->value())
    return;

  if (Compat::isFloating(pWindow) && !g_pAnimateFloating->value())
    return;

  if (!SAMEWORKSPACE && !g_pAnimateWorkspaceChange->value())
    return;

  flashWindow(pWindow, Compat::isMouseReason(reason));
}

static SP<Config::Values::CBoolValue>
registerBool(const char *name, const char *description, bool def) {
  auto value =
      makeShared<Config::Values::CBoolValue>(name, description, def);
  if (!HyprlandAPI::addConfigValueV2(PHANDLE, value))
    hyprfocus_log(Log::ERR, "Failed to register config value {}", name);
  return value;
}

// Do NOT change this function.
APICALL EXPORT std::string PLUGIN_API_VERSION() { return HYPRLAND_API_VERSION; }

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
  PHANDLE = handle;

  // Class layouts change between Hyprland builds, so running against a build
  // other than the one we were compiled for would crash the compositor.
  const std::string SERVERHASH = __hyprland_api_get_hash();
  const std::string CLIENTHASH = __hyprland_api_get_client_hash();
  if (SERVERHASH != CLIENTHASH) {
    HyprlandAPI::addNotification(
        PHANDLE,
        "[hyprfocus] Not loaded: it was built for another Hyprland version. "
        "Rebuild it, then reload.",
        CHyprColor{1.0, 0.2, 0.2, 1.0}, 10000);
    throw std::runtime_error("[hyprfocus] Hyprland version mismatch");
  }

  g_pEnabled = registerBool("plugin:hyprfocus:enabled", "enable hyprfocus", false);
  g_pAnimateWorkspaceChange =
      registerBool("plugin:hyprfocus:animate_workspacechange",
                   "animate when the workspace changes", true);
  g_pAnimateFloating = registerBool("plugin:hyprfocus:animate_floating",
                                    "animate floating windows", true);
  g_pFocusAnimation = makeShared<Config::Values::CStringValue>(
      "plugin:hyprfocus:focus_animation", "flash, shrink, slide or none",
      "flash");
  HyprlandAPI::addConfigValueV2(PHANDLE, g_pFocusAnimation);
  g_pMouseFocusAnimation = makeShared<Config::Values::CStringValue>(
      "plugin:hyprfocus:mouse_focus_animation",
      "animation for mouse focus, empty for the same as focus_animation", "");
  HyprlandAPI::addConfigValueV2(PHANDLE, g_pMouseFocusAnimation);

  g_mAnimations["flash"] = std::make_unique<CFlash>();
  g_mAnimations["shrink"] = std::make_unique<CShrink>();
  g_mAnimations["slide"] = std::make_unique<CSlide>();
  g_mAnimations["none"] = std::make_unique<IFocusAnimation>();

  for (auto &[name, pAnimation] : g_mAnimations)
    pAnimation->init(PHANDLE, name);

#if !HYPRFOCUS_HL_057
  // Hyprland 0.57 dropped plugin dispatchers along with the hyprlang config.
  HyprlandAPI::addDispatcherV2(PHANDLE, "animatefocused", &flashCurrentWindow);
#endif
  // Does nothing on 0.56 when it runs with a hyprlang config.
  HyprlandAPI::addLuaFunction(PHANDLE, "hyprfocus", "animatefocused",
                              &luaAnimateFocused);

  g_activeWindowListener =
      Event::bus()->m_events.window.active.listen(onActiveWindowChange);

  return {"hyprfocus", "animate windows on focus", "Vortex", "2.2.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
  g_activeWindowListener.reset();

  // Puts windows that are still sliding up back where they belong.
  g_mAnimations.erase("slide");

  // Our code and configs are about to go away, detach them from all windows.
  for (const auto &w : Desktop::windowState()->windows()) {
    auto &alpha = Compat::activeAlpha(w);
    if (alpha && alpha->getStyle().starts_with(HYPRFOCUS_STYLE_PREFIX)) {
      alpha->resetAllCallbacks();
      Compat::restoreOpacityConfig(w);
      if (Desktop::View::validMapped(w))
        Compat::refreshOpacity(w);
    }

    auto &size = w->sizeAnimation();
    if (size && size->getStyle().starts_with(HYPRFOCUS_STYLE_PREFIX))
      Compat::restoreMoveConfig(w);

    // The slide's config is gone already, so its windows have no style left.
    auto &position = w->positionAnimation();
    if (position && (!position->getConfig() ||
                     position->getStyle().starts_with(HYPRFOCUS_STYLE_PREFIX))) {
      position->setCallbackOnEnd(nullptr);
      Compat::restoreMoveConfig(w);
    }
  }

  g_mAnimations.clear();
}
