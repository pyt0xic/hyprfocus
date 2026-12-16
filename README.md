# hyprfocus

A plugin which provides focus animations for us borderless folks, originally inspired by [flashfocus](https://github.com/fennerm/flashfocus)!
Modified to work with the latest Hyprland and support hyprpm as well as some other improvements.

## animations

flash

![preview](flash.gif)

shrink

![preview](shrink.gif)

## installation

instructions based on [the official wiki](https://wiki.hyprland.org/Plugins/Using-Plugins/#compiling-official-plugins)

```
hyprpm add https://github.com/daxisunder/hyprfocus
hyprpm enable hyprfocus
```

## getting started

Supports Hyprland 0.56 and 0.57.

Hyprland 0.57 only reads Lua configs, so add this to your `hyprland.lua`.
The plugin is loaded after the first pass over the config, so its settings are
guarded by `if hl.plugin.hyprfocus`:

```lua
if hl.plugin.hyprfocus then
  hl.curve("bezIn", { type = "bezier", points = { { 0.5, 0.0 }, { 1.0, 0.5 } } })
  hl.curve("bezOut", { type = "bezier", points = { { 0.0, 0.5 }, { 0.5, 1.0 } } })
  hl.curve("easeInOutBack", { type = "bezier", points = { { 0.68, -0.6 }, { 0.32, 1.6 } } })

  hl.config({
    plugin = {
      hyprfocus = {
        enabled = true,
        animate_floating = false,
        animate_workspacechange = false,
        focus_animation = "flash",
        mouse_focus_animation = "none",
        flash = {
          flash_opacity = 0.7,
          in_bezier = "bezIn",
          in_speed = 0.5,
          out_bezier = "bezOut",
          out_speed = 3,
        },
        shrink = {
          shrink_percentage = 0.99,
          in_bezier = "easeInOutBack",
          in_speed = 1.5,
          out_bezier = "easeInOutBack",
          out_speed = 3,
        },
        slide = {
          slide_height = 8,
          in_bezier = "bezOut",
          in_speed = 1.5,
          out_bezier = "bezOut",
          out_speed = 4,
        },
      },
    },
  })
end
```

With a hyprlang config on Hyprland 0.56:

```
plugin {
  hyprfocus {
    enabled = yes
    animate_floating = no
    animate_workspacechange = no
    focus_animation = flash
      # Beziers for focus animations
    bezier = bezIn, 0.5, 0.0, 1.0, 0.5
    bezier = bezOut, 0.0, 0.5, 0.5, 1.0
    bezier = overshot, 0.05, 0.9, 0.1, 1.05
    bezier = smoothOut, 0.36, 0, 0.66, -0.56
    bezier = smoothIn, 0.25, 1, 0.5, 1
    bezier = realsmooth, 0.28, 0.29, 0.69, 1.08
    bezier = easeInOutBack, 0.68, -0.6, 0.32, 1.6
      # Flash settings
    flash {
      flash_opacity = 0.7
      in_bezier = bezIn
      in_speed = 0.5
      out_bezier = bezOut
      out_speed = 3
    }
      # Shrink settings
    shrink {
      shrink_percentage = 0.99
      in_bezier = easeInOutBack
      in_speed = 1.5
      out_bezier = easeInOutBack
      out_speed = 3
    }
  }
}
```

### plugin configuration

`enabled` (yes/no) -> enable or disable the plugin

`focus_animation` (flash/shrink/slide/none) -> animation for focus changes

`mouse_focus_animation` (flash/shrink/slide/none) -> animation when the mouse changes focus. Empty, the default, uses `focus_animation`

`animate_workspacechange` (yes/no) -> Whether to trigger the focus animation when changing workspaces

`animate_floating` (yes/no) -> Whether to trigger the focus animation for floating windows

### animations configuration

animations can be configured within the plugin scope with the following syntax:

```
plugin {
    hyprfocus {
        <animation> {

        }
    }
}
```

### shared animation variables

`in_bezier` (bezier) -> bezier curve towards the animation apex

`out_bezier` (bezier) -> bezier curve towards the default window state

`in_speed` (float) -> speed for the 'in' bezier

`out_speed` (float) -> speed for the 'out' bezier

### flash

`flash_opacity` (float) -> opacity to during the flash's apex

### shrink

`shrink_percentage` (float) -> the amount a window has shrunk during the animation's apex

### slide

`slide_height` (float) -> how many pixels the window moves up before settling back down

### dispatching

hyprfocus can also animate the currently focused window on demand, through
`hl.plugin.hyprfocus.animatefocused()`:

```lua
hl.bind("SUPER + space", function() hl.plugin.hyprfocus.animatefocused() end)
```

With a hyprlang config on Hyprland 0.56, use the `animatefocused` dispatcher:

```
bind = $mod, space, animatefocused
```

# Special thanks

- [flashfocus](https://github.com/fennerm/flashfocus): An earlier project of similar nature
- [Original repo](https://github.com/VortexCoyote/hyprfocus.git)
- [upstream](https://github.com/pyt0xic/hyprfocus)
