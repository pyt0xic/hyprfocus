#include "Slide.hpp"
#include "Compat.hpp"

#include <algorithm>

void CSlide::init(HANDLE pHandle, std::string animationName) {
  IFocusAnimation::init(pHandle, animationName);
  m_pSlideHeight =
      registerFloat(pHandle, configPrefix() + "slide_height", 20.f);
}

CSlide::~CSlide() {
  while (!m_vLifted.empty()) {
    const auto PWINDOW = m_vLifted.back().window.lock();
    if (PWINDOW)
      drop(PWINDOW);
    else
      m_vLifted.pop_back();
  }
}

void CSlide::onWindowFocus(PHLWINDOW pWindow, HANDLE pHandle) {
  IFocusAnimation::onWindowFocus(pWindow, pHandle);

  // A focus change often comes with a layout change, e.g. when a window closes.
  // Wait for that, or it would overwrite our goal and there'd be no bump.
  m_pPendingLift = g_pEventLoopManager->doLaterLock(
      [this, windowRef = PHLWINDOWREF{pWindow}] {
        const auto PWINDOW = windowRef.lock();
        if (PWINDOW && Desktop::View::validMapped(PWINDOW))
          lift(PWINDOW);
      });
}

void CSlide::lift(PHLWINDOW pWindow) {
  std::erase_if(m_vLifted, [](const auto &l) { return !l.window; });

  // Already going up. Lifting it again would take the raised position for the
  // original one, and the window would creep up the screen.
  if (std::ranges::any_of(m_vLifted,
                          [&](const auto &l) { return l.window == pWindow; }))
    return;

  auto &position = pWindow->positionAnimation();
  if (!position)
    return;

  const Vector2D ORIGINAL = position->goal();
  const Vector2D LIFTED = ORIGINAL - Vector2D{0.f, m_pSlideHeight->value()};
  m_vLifted.push_back({pWindow, ORIGINAL, LIFTED});

  position->setConfig(m_sFocusInAnimConfig);
  *position = LIFTED;
  position->setCallbackOnEnd([this, windowRef = PHLWINDOWREF{pWindow}](auto) {
    if (const auto PWINDOW = windowRef.lock())
      drop(PWINDOW);
  });
}

void CSlide::drop(PHLWINDOW pWindow) {
  const auto IT = std::ranges::find_if(
      m_vLifted, [&](const auto &l) { return l.window == pWindow; });
  if (IT == m_vLifted.end())
    return;

  const SLifted STATE = *IT;
  m_vLifted.erase(IT);

  auto &position = pWindow->positionAnimation();
  position->setConfig(m_sFocusOutAnimConfig);

  // If the goal isn't ours anymore, the layout or the user moved the window in
  // the meantime, and it should go there instead.
  if (position->goal() == STATE.lifted)
    *position = STATE.original;

  position->setCallbackOnEnd([windowRef = PHLWINDOWREF{pWindow}](auto) {
    if (const auto PWINDOW = windowRef.lock())
      Compat::restoreMoveConfig(PWINDOW);
  });
}
