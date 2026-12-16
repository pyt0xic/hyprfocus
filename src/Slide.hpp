#pragma once
#include "IFocusAnimation.hpp"

#include <hyprland/src/managers/eventLoop/EventLoopManager.hpp>

#include <vector>

class CSlide : public IFocusAnimation {
public:
  ~CSlide() override;
  void onWindowFocus(PHLWINDOW pWindow, HANDLE pHandle) override;
  void init(HANDLE pHandle, std::string animationName) override;

private:
  struct SLifted {
    PHLWINDOWREF window;
    Vector2D original;
    Vector2D lifted;
  };

  void lift(PHLWINDOW pWindow);
  void drop(PHLWINDOW pWindow);

  // Windows on their way up, whose position goal still has to be put back.
  std::vector<SLifted> m_vLifted;
  // Cancels the pending lift when the plugin is unloaded.
  UP<SEventLoopDoLaterLock> m_pPendingLift;
  SP<Config::Values::CFloatValue> m_pSlideHeight;
};
