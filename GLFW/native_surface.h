/*
 * Copyright (c) 2026 WangBin <wbsecg1 at gmail.com>
 * AI participated
 */
#pragma once
#include <cstdint>
namespace glfw_example {

struct NativeSurface {
    void* window = nullptr;
    MDK_NS::Player::SurfaceType type = MDK_NS::Player::SurfaceType::Auto;
};

inline NativeSurface nativeSurface(GLFWwindow* window, [[maybe_unused]] MDK_NS::RenderAPI::Type api, [[maybe_unused]] int platform = 0)
{
    using MDK_NS::Player;
#if defined(GLFW_EXPOSE_NATIVE_WIN32)
    return {.window = glfwGetWin32Window(window)};
#elif defined(GLFW_EXPOSE_NATIVE_COCOA)
    return {.window = glfwGetCocoaWindow(window)};
#else
# if defined(GLFW_EXPOSE_NATIVE_X11)
    if (
#  if defined(GLFW_PLATFORM_X11)
        (!platform || platform == GLFW_PLATFORM_X11) &&
#  endif
        glfwGetX11Display && glfwGetX11Window) {
        if (auto display = glfwGetX11Display()) {
            MDK_NS::SetGlobalOption("X11Display", display);
            return {
                .window = reinterpret_cast<void*>(static_cast<uintptr_t>(glfwGetX11Window(window))),
                .type = Player::SurfaceType::X11,
            };
        }
    }
# endif
# if defined(GLFW_EXPOSE_NATIVE_WAYLAND)
    if (
#  if defined(GLFW_PLATFORM_WAYLAND)
        (!platform || platform == GLFW_PLATFORM_WAYLAND) &&
#  endif
        glfwGetWaylandDisplay && glfwGetWaylandWindow) {
        if (auto display = glfwGetWaylandDisplay()) {
            MDK_NS::SetGlobalOption("wl_display*", display);
            if (api == MDK_NS::RenderAPI::Vulkan)
                return {.window = glfwGetWaylandWindow(window), .type = Player::SurfaceType::Wayland};
        }
    }
# endif
    return {};
#endif
}

} // namespace glfw_example
