/*
 * CCUI renderer layer: RAII wrappers for the software/OpenGL renderers, image
 * textures and the per-frame draw data view.
 */
#ifndef CCUI_RENDER_H
#define CCUI_RENDER_H

#include "core.hpp"

#include <cui/cui_render.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace ccui {

using ScrollBlit = cui_scroll_blit;

/* A borrowed view of cui_get_draw_data. Valid from cui_end_frame until the next
 * cui_begin_frame. */
class DrawDataView {
public:
    DrawDataView() noexcept = default;
    explicit DrawDataView(const cui_draw_data* data) noexcept : data_(data) {}

    const cui_draw_data* get() const noexcept { return data_; }
    explicit operator bool() const noexcept { return data_ != nullptr; }

    const cui_vertex* vertices() const noexcept { return data_ ? data_->vertices : nullptr; }
    int vertex_count() const noexcept { return data_ ? data_->vertex_count : 0; }

    const std::uint32_t* indices() const noexcept { return data_ ? data_->indices : nullptr; }
    int index_count() const noexcept { return data_ ? data_->index_count : 0; }

    const cui_draw_cmd* commands() const noexcept { return data_ ? data_->commands : nullptr; }
    int command_count() const noexcept { return data_ ? data_->command_count : 0; }

    int width_px() const noexcept { return data_ ? data_->width_px : 0; }
    int height_px() const noexcept { return data_ ? data_->height_px : 0; }

    cui_color clear_color() const noexcept {
        return data_ ? data_->clear_color : cui_color{0, 0, 0, 0};
    }

    cui_texture font_atlas() const noexcept { return data_ ? data_->font_atlas : 0; }

    /* Optional hints for vertical scroll areas that moved by whole pixels since
     * the previous frame; renderers may ignore them. */
    const cui_scroll_blit* scroll_blits() const noexcept {
        return data_ ? data_->scroll_blits : nullptr;
    }
    int scroll_blit_count() const noexcept { return data_ ? data_->scroll_blit_count : 0; }

private:
    const cui_draw_data* data_ = nullptr;
};

inline DrawDataView draw_data(ContextRef ui) {
    return DrawDataView(cui_get_draw_data(ui.get()));
}

/* Owns a software renderer. Declare it before the Context that uses it. */
class SwRenderer {
public:
    SwRenderer() : renderer_(cui_sw_create()) {
#if CCUI_HAS_EXCEPTIONS
        if (!renderer_) throw std::runtime_error("ccui: cui_sw_create failed");
#endif
    }

    ~SwRenderer() { cui_sw_destroy(renderer_); }

    SwRenderer(SwRenderer&& other) noexcept
        : renderer_(std::exchange(other.renderer_, nullptr)) {}

    SwRenderer& operator=(SwRenderer&& other) noexcept {
        if (this != &other) {
            cui_sw_destroy(renderer_);
            renderer_ = std::exchange(other.renderer_, nullptr);
        }
        return *this;
    }

    SwRenderer(const SwRenderer&) = delete;
    SwRenderer& operator=(const SwRenderer&) = delete;

    static std::optional<SwRenderer> try_create() {
        if (auto* renderer = cui_sw_create()) {
            SwRenderer result(no_throw_tag{});
            result.renderer_ = renderer;
            return result;
        }
        return std::nullopt;
    }

    bool valid() const noexcept { return renderer_ != nullptr; }
    explicit operator bool() const noexcept { return renderer_ != nullptr; }

    cui_renderer_iface iface() const noexcept { return cui_sw_iface(renderer_); }
    cui_sw_renderer* get() const noexcept { return renderer_; }

    void render(const cui_draw_data* data, void* pixels, int width, int height, int stride,
                cui_sw_format format = CUI_SW_RGBA) const {
        cui_sw_render(renderer_, data, pixels, width, height, stride, format);
    }

    void render(DrawDataView data, void* pixels, int width, int height, int stride,
                cui_sw_format format = CUI_SW_RGBA) const {
        render(data.get(), pixels, width, height, stride, format);
    }

    void set_threads(int threads) { cui_sw_set_threads(renderer_, threads); }
    void set_incremental(bool on) { cui_sw_set_incremental(renderer_, on); }

    bool last_damage(int& x, int& y, int& width, int& height) const {
        return cui_sw_last_damage(renderer_, &x, &y, &width, &height);
    }

private:
    struct no_throw_tag {};
    explicit SwRenderer(no_throw_tag) noexcept {}

    cui_sw_renderer* renderer_ = nullptr;
};

/* Owns an OpenGL renderer. Its destructor must run while the GL context is
 * current, exactly like cui_gl_destroy. */
class GlRenderer {
public:
    explicit GlRenderer(cui_gl_loader loader) : renderer_(cui_gl_create(loader)) {
#if CCUI_HAS_EXCEPTIONS
        if (!renderer_) throw std::runtime_error("ccui: cui_gl_create failed");
#endif
    }

    ~GlRenderer() { cui_gl_destroy(renderer_); }

    GlRenderer(GlRenderer&& other) noexcept
        : renderer_(std::exchange(other.renderer_, nullptr)) {}

    GlRenderer& operator=(GlRenderer&& other) noexcept {
        if (this != &other) {
            cui_gl_destroy(renderer_);
            renderer_ = std::exchange(other.renderer_, nullptr);
        }
        return *this;
    }

    GlRenderer(const GlRenderer&) = delete;
    GlRenderer& operator=(const GlRenderer&) = delete;

    static std::optional<GlRenderer> try_create(cui_gl_loader loader) {
        if (auto* renderer = cui_gl_create(loader)) {
            GlRenderer result(no_throw_tag{}, renderer);
            return result;
        }
        return std::nullopt;
    }

    bool valid() const noexcept { return renderer_ != nullptr; }
    explicit operator bool() const noexcept { return renderer_ != nullptr; }

    cui_renderer_iface iface() const noexcept { return cui_gl_iface(renderer_); }
    cui_gl_renderer* get() const noexcept { return renderer_; }

    void render(const cui_draw_data* data, bool clear = true) const {
        cui_gl_render(renderer_, data, clear);
    }

    void render(DrawDataView data, bool clear = true) const {
        render(data.get(), clear);
    }

    void read_pixels(int width, int height, void* rgba) const {
        cui_gl_read_pixels(renderer_, width, height, rgba);
    }

    bool is_software() const noexcept { return cui_gl_is_software(renderer_); }

private:
    struct no_throw_tag {};
    GlRenderer(no_throw_tag, cui_gl_renderer* renderer) noexcept : renderer_(renderer) {}

    cui_gl_renderer* renderer_ = nullptr;
};

/* cui_gpu_* is only linked in builds that turned on the platform's GPU renderer
 * (CUI_D3D12, CUI_VULKAN or CUI_METAL), which CUI also defines for its
 * consumers. */
#if defined(CUI_D3D12) || defined(CUI_VULKAN) || defined(CUI_METAL)
#  define CCUI_HAS_GPU_RENDERER 1
#else
#  define CCUI_HAS_GPU_RENDERER 0
#endif

#if CCUI_HAS_GPU_RENDERER
/* Owns the platform's GPU renderer: Direct3D 12 on Windows, Vulkan on Linux,
 * Metal on macOS. It draws the same draw data as the OpenGL renderer, with the
 * same shader, into the window's own swapchain or layer.
 *
 * `window` is an HWND, a cui_x11_window* on Linux (kept current and alive by the
 * app) or an NSWindow* on macOS. Returns nothing when the device or the window
 * cannot be set up; apps fall back to OpenGL or software drawing. */
class GpuRenderer {
public:
    GpuRenderer() noexcept = default;

    GpuRenderer(void* window, bool vsync) : renderer_(cui_gpu_create(window, vsync)) {
#if CCUI_HAS_EXCEPTIONS
        if (!renderer_) throw std::runtime_error("ccui: cui_gpu_create failed");
#endif
    }

    ~GpuRenderer() { cui_gpu_destroy(renderer_); }

    GpuRenderer(GpuRenderer&& other) noexcept
        : renderer_(std::exchange(other.renderer_, nullptr)) {}

    GpuRenderer& operator=(GpuRenderer&& other) noexcept {
        if (this != &other) {
            cui_gpu_destroy(renderer_);
            renderer_ = std::exchange(other.renderer_, nullptr);
        }
        return *this;
    }

    GpuRenderer(const GpuRenderer&) = delete;
    GpuRenderer& operator=(const GpuRenderer&) = delete;

    /* Never throws: a machine without the backend simply has no renderer. */
    static std::optional<GpuRenderer> try_create(void* window, bool vsync) {
        if (auto* renderer = cui_gpu_create(window, vsync)) {
            GpuRenderer result(no_throw_tag{}, renderer);
            return result;
        }
        return std::nullopt;
    }

    bool valid() const noexcept { return renderer_ != nullptr; }
    explicit operator bool() const noexcept { return renderer_ != nullptr; }

    cui_renderer_iface iface() const noexcept { return cui_gpu_iface(renderer_); }
    cui_gpu_renderer* get() const noexcept { return renderer_; }

    /* Draws and presents. */
    void render(const cui_draw_data* data) const { cui_gpu_render(renderer_, data); }

    void render(DrawDataView data) const { render(data.get()); }

    /* Draws, reads the frame back into `rgba` (width_px * height_px * 4, top-down)
     * and presents. */
    bool render_capture(const cui_draw_data* data, void* rgba) const {
        return cui_gpu_render_capture(renderer_, data, rgba);
    }

    bool render_capture(DrawDataView data, void* rgba) const {
        return render_capture(data.get(), rgba);
    }

private:
    struct no_throw_tag {};
    GpuRenderer(no_throw_tag, cui_gpu_renderer* renderer) noexcept : renderer_(renderer) {}

    cui_gpu_renderer* renderer_ = nullptr;
};
#endif /* CCUI_HAS_GPU_RENDERER */

/* Owns a cui_texture. The context must outlive the texture. */class Texture {
public:
    Texture() noexcept = default;

    Texture(ContextRef ui, int width, int height, const void* rgba)
        : ui_(ui), texture_(cui_image_create(ui.get(), width, height, rgba)) {}

    ~Texture() { reset(); }

    Texture(Texture&& other) noexcept
        : ui_(other.ui_), texture_(std::exchange(other.texture_, 0)) {}

    Texture& operator=(Texture&& other) noexcept {
        if (this != &other) {
            reset();
            ui_ = other.ui_;
            texture_ = std::exchange(other.texture_, 0);
        }
        return *this;
    }

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    static Texture load(ContextRef ui, zstring path, int* width = nullptr, int* height = nullptr) {
        Texture texture;
        texture.ui_ = ui;
        texture.texture_ = cui_image_load(ui.get(), path.c_str(), width, height);
        return texture;
    }

    /* Loads a PNG or JPEG from bytes in memory, as load() does from a path. The
     * data is not kept after the call; returns an empty texture for other bytes. */
    static Texture load_memory(ContextRef ui, const void* data, std::size_t size,
                               int* width = nullptr, int* height = nullptr) {
        Texture texture;
        texture.ui_ = ui;
        texture.texture_ = cui_image_load_memory(ui.get(), data, size, width, height);
        return texture;
    }

    /* Replaces a rectangle of an RGBA8 texture in place, for live video, a camera
     * preview or a dynamic bitmap, and asks for a redraw. `stride` is the byte
     * distance between source rows, or 0 for tightly packed (w * 4). */
    void update(int x, int y, int width, int height, const void* rgba, int stride = 0) {
        if (texture_) cui_image_update(ui_.get(), texture_, x, y, width, height, rgba, stride);
    }

    void reset() noexcept {
        if (texture_) {
            cui_image_destroy(ui_.get(), texture_);
            texture_ = 0;
        }
    }

    cui_texture get() const noexcept { return texture_; }
    explicit operator bool() const noexcept { return texture_ != 0; }

private:
    ContextRef ui_;
    cui_texture texture_ = 0;
};

} // namespace ccui

#endif /* CCUI_RENDER_H */
