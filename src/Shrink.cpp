#include "Shrink.hpp"
#include "Compat.hpp"
#include "Log.hpp"

#include <hyprland/src/animation/AnimationManager.hpp>

void CShrink::init(HANDLE pHandle, std::string animationName) {
  IFocusAnimation::init(pHandle, animationName);
  m_pShrinkPercentage =
      registerFloat(pHandle, configPrefix() + "shrink_percentage", 0.5f);
}

void CShrink::onWindowFocus(PHLWINDOW pWindow, HANDLE pHandle) {
  auto &size = pWindow->sizeAnimation();
  auto &position = pWindow->positionAnimation();
  if (!size || !position || !Animation::mgr())
    return;

  if (size->isBeingAnimated() && size->getStyle().starts_with("popin")) {
    hyprfocus_log(Log::DEBUG, "Shrink: window is still opening, skipping");
    return;
  }

  IFocusAnimation::onWindowFocus(pWindow, pHandle);

  // There is one shrink variable, so a quick focus change takes it away from
  // the previous window. That window's own animation returns it to full size.
  if (const auto PREVIOUS = m_pShrinkingWindow.lock();
      PREVIOUS && PREVIOUS != pWindow)
    Compat::restoreMoveConfig(PREVIOUS);
  m_pShrinkingWindow = pWindow;

  size->setConfig(m_sFocusOutAnimConfig);
  position->setConfig(m_sFocusOutAnimConfig);

  Animation::mgr()->createAnimation(1.0f, m_sShrinkAnimation,
                                    m_sFocusOutAnimConfig, pWindow,
                                    AVARDAMAGE_ENTIRE);
  m_sShrinkAnimation->setValue(m_pShrinkPercentage->value());

  const PHLWINDOWREF windowRef = pWindow;

  // Only the current values move, never the goals, so the client isn't resized.
  m_sShrinkAnimation->setUpdateCallback(
      [windowRef](CWeakPointer<CBaseAnimatedVariable> pAnimation) {
        const auto PWINDOW = windowRef.lock();
        const auto *SCALE =
            dynamic_cast<CAnimatedVariable<float> *>(pAnimation.get());
        if (!PWINDOW || !SCALE)
          return;

        auto &size = PWINDOW->sizeAnimation();
        auto &position = PWINDOW->positionAnimation();
        const auto GOALSIZE = size->goal();
        const auto NEWSIZE = GOALSIZE * SCALE->value();

        size->setValue(NEWSIZE);
        position->setValue(position->goal() + (GOALSIZE - NEWSIZE) / 2.f);
      });

  m_sShrinkAnimation->setCallbackOnEnd([windowRef](auto) {
    if (const auto PWINDOW = windowRef.lock())
      Compat::restoreMoveConfig(PWINDOW);
  });
}
