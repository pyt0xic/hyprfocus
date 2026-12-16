#include "Flash.hpp"
#include "Compat.hpp"
#include "Globals.hpp"

void CFlash::init(HANDLE pHandle, std::string animationName) {
  IFocusAnimation::init(pHandle, animationName);
  m_pFlashOpacity =
      registerFloat(pHandle, configPrefix() + "flash_opacity", 0.5f);
}

void CFlash::onWindowFocus(PHLWINDOW pWindow, HANDLE pHandle) {
  IFocusAnimation::onWindowFocus(pWindow, pHandle);

  auto &alpha = Compat::activeAlpha(pWindow);
  if (!alpha)
    return;

  // The config has to be set before the goal, so the fade uses our curve.
  alpha->setConfig(m_sFocusInAnimConfig);
  *alpha = m_pFlashOpacity->value();

  alpha->setCallbackOnEnd([windowRef = PHLWINDOWREF{pWindow},
                           outConfig = m_sFocusOutAnimConfig](auto) {
    const auto PWINDOW = windowRef.lock();
    if (!PWINDOW || !Desktop::View::validMapped(PWINDOW))
      return;

    auto &alpha = Compat::activeAlpha(PWINDOW);
    alpha->setConfig(outConfig);
    Compat::refreshOpacity(PWINDOW);

    alpha->setCallbackOnEnd([windowRef](auto) {
      if (const auto PWINDOW = windowRef.lock())
        Compat::restoreOpacityConfig(PWINDOW);
    });
  });
}
