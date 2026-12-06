/*
 * Copyright (c) 2026 WangBin <wbsecg1 at gmail.com>
 * AI participated
 */
#pragma once
#include <cstdint>
#include <memory>
#if defined(GLFW_EXPOSE_NATIVE_WAYLAND)
#include <dlfcn.h>
struct wl_egl_window;
#endif

namespace glfw_example {

struct NativeSurface {
    void* window = nullptr;
    std::shared_ptr<void> egl_window;
    void (*resize_egl)(void*, int, int) = nullptr;

    void resize(int width, int height) const {
        if (resize_egl && width > 0 && height > 0)
            resize_egl(window, width, height);
    }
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
            auto* surface = glfwGetWaylandWindow(window);
            if (!surface || api == MDK_NS::RenderAPI::Vulkan)
                return {.window = surface, .type = Player::SurfaceType::Wayland};
            if (api != MDK_NS::RenderAPI::OpenGL)
                return {};
// GLFW supplies wl_surface for Vulkan. EGL needs a wl_egl_window wrapper.
            static const auto library = dlopen("libwayland-egl.so.1", RTLD_LAZY | RTLD_LOCAL);
            if (!library)
                return {};
            using Create = wl_egl_window* (*)(wl_surface*, int, int);
            using Destroy = void (*)(wl_egl_window*);
            using Resize = void (*)(wl_egl_window*, int, int, int, int);
            const auto create = reinterpret_cast<Create>(dlsym(library, "wl_egl_window_create"));
            const auto destroy = reinterpret_cast<Destroy>(dlsym(library, "wl_egl_window_destroy"));
            static const auto resize = reinterpret_cast<Resize>(dlsym(library, "wl_egl_window_resize"));
            if (!create || !destroy || !resize)
                return {};
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            auto* egl = create(surface, width, height);
            if (!egl)
                return {};
            return {
                .window = egl,
                .egl_window = std::shared_ptr<void>(egl, destroy),
                .resize_egl = [](void* handle, int w, int h) {
                    resize(static_cast<wl_egl_window*>(handle), w, h, 0, 0);
                },
                .type = Player::SurfaceType::Wayland,
            };
        }
    }
# endif
    return {};
#endif
}

} // namespace glfw_example
