/**
 ******************************************************************************
 * @file    TopoBackground.cpp
 * @brief   Shows the map file under the route (see TopoBackground.hpp).
 ******************************************************************************
 */

#include "gui/widgets/TopoBackground.hpp"

void TopoBackground::prepare(const MapProjection& projection, const MapZoom::Level& zoom)
{
    const MapFile::View* view = mFile.isOpen() ? mFile.view(projection.centre, zoom.radiusM) : nullptr;
    mReady = view != nullptr;
    if (mReady) {
        mPainter.setView(*view, mFile, projection, static_cast<uint8_t>(&zoom - MapZoom::kLevels));
    }
}

void TopoBackground::draw(lv_layer_t* layer, const lv_area_t& area, const MapProjection& projection,
                          const MapZoom::Level& zoom)
{
    SolidBackground::draw(layer, area, projection, zoom);
    if (!mReady || !mFile.isOpen()) {
        return;
    }
    // The painter writes to the buffer itself, so what LVGL was asked to draw so
    // far has to be there first (as lv_canvas_finish_layer() does it).
    while (layer->draw_task_head) {
        lv_draw_dispatch_wait_for_request();
        if (!lv_draw_dispatch_layer(lv_display_get_default(), layer)) {
            lv_draw_wait_for_finish();
            lv_draw_dispatch_request();
        }
    }
    lv_draw_buf_t* buffer = layer->draw_buf;
    if (!buffer || buffer->header.cf != LV_COLOR_FORMAT_RGB565) {
        return;
    }
    const auto stride = static_cast<int32_t>(buffer->header.stride / sizeof(uint16_t));
    auto* pixels = reinterpret_cast<uint16_t*>(buffer->data) +
                   (area.y1 - layer->buf_area.y1) * stride + (area.x1 - layer->buf_area.x1);
    mPainter.paint({ pixels, stride, area.x1, area.y1, area.x2, area.y2 });
}
