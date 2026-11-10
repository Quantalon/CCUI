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

/* Owns a cui_texture. The context must outlive the texture. */
class Texture {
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
