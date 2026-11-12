#include "ui/CanvasView.h"

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <sstream>

#include "core/PolygonClipper.h"

namespace clip {

namespace {

int RoundToInt(double value) {
    return static_cast<int>(value >= 0.0 ? value + 0.5 : value - 0.5);
}

double ClampDouble(double value, double low, double high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

}

CanvasView::CanvasView(int x, int y, int width, int height, const char* label)
    : Fl_Widget(x, y, width, height, label),
      scene_(0), mode_(CANVAS_LINES), algorithm_(LINE_MIDPOINT),
      showOriginal_(true), showClipped_(true), showWindow_(true),
      spatialIndex_(), spatialIndexReady_(false),
      scale_(1.0), fitScale_(1.0), offsetX_(0.0), offsetY_(0.0), viewValid_(false),
      callback_(0), callbackData_(0), dragMode_(DRAG_NONE),
      dragStartWindow_(), dragStartWorld_(),
      panStartX_(0.0), panStartY_(0.0), panStartOffsetX_(0.0), panStartOffsetY_(0.0),
      drawTool_(CANVAS_DRAW_NONE), segmentDraftActive_(false),
      segmentDraftStart_(), draftCursor_(), polygonDraft_(),
      lastVisibleSegments_(0), lastCandidateSegments_(0), lastClippedContours_(0),
      lastMultiplications_(0), lastDivisions_(0), lastDrawMilliseconds_(0.0) {
    box(FL_NO_BOX);
    color(FL_WHITE);
}

void CanvasView::SetScene(Scene* scene) {
    scene_ = scene;
    CancelDrawing();
    BuildSpatialIndex();
    viewValid_ = false;
    FitScene();
    redraw();
}

void CanvasView::SetMode(CanvasMode mode) {
    const bool changed = mode_ != mode;
    mode_ = mode;
    if (changed && mode_ == CANVAS_LINES) {
        BuildSpatialIndex();
    }
    redraw();
}

void CanvasView::BuildSpatialIndex() {
    spatialIndex_.Clear();
    spatialIndexReady_ = false;
    if (!scene_ || mode_ != CANVAS_LINES || scene_->segments.empty()) {
        return;
    }

    const Bounds bounds = scene_->ContentBounds();
    const int depth = scene_->segments.size() > 200000 ? 12 : 10;
    const int bucket = scene_->segments.size() > 200000 ? 32 : 16;
    spatialIndex_.Build(scene_->segments, bounds, depth, bucket);
    spatialIndexReady_ = !spatialIndex_.Empty();
}

void CanvasView::SetAlgorithm(LineClipAlgorithm algorithm) {
    algorithm_ = algorithm;
    redraw();
}

void CanvasView::SetShowOriginal(bool value) {
    showOriginal_ = value;
    redraw();
}

void CanvasView::SetShowClipped(bool value) {
    showClipped_ = value;
    redraw();
}

void CanvasView::SetShowWindow(bool value) {
    showWindow_ = value;
    redraw();
}

void CanvasView::SetChangeCallback(ChangeCallback callback, void* data) {
    callback_ = callback;
    callbackData_ = data;
}

void CanvasView::SetDrawTool(CanvasDrawTool tool) {
    if (drawTool_ == tool) {
        return;
    }
    CancelDrawing();
    drawTool_ = tool;
    if (drawTool_ != CANVAS_DRAW_NONE) {
        Fl::focus(this);
    }
    if (window()) {
        window()->cursor(drawTool_ == CANVAS_DRAW_NONE ? FL_CURSOR_DEFAULT
                                                       : FL_CURSOR_CROSS);
    }
    redraw();
}

CanvasMode CanvasView::Mode() const {
    return mode_;
}

CanvasDrawTool CanvasView::GetDrawTool() const {
    return drawTool_;
}

LineClipAlgorithm CanvasView::Algorithm() const {
    return algorithm_;
}

const Rect& CanvasView::Window() const {
    static const Rect fallback;
    return scene_ ? scene_->window : fallback;
}

void CanvasView::NotifyChanged() {
    if (callback_) {
        callback_(callbackData_);
    }
}

void CanvasView::RefreshGeometry(bool refit) {
    BuildSpatialIndex();
    if (refit) {
        viewValid_ = false;
        FitScene();
    }
    redraw();
}

void CanvasView::FinishDrawing() {
    if (drawTool_ == CANVAS_DRAW_POLYGON) {
        CompletePolygon();
    }
}

void CanvasView::CancelDrawing() {
    segmentDraftActive_ = false;
    polygonDraft_.clear();
    redraw();
}

void CanvasView::FitScene() {
    if (!scene_) {
        return;
    }
    if (scene_->segments.size() > 200000) {
        const Rect window = NormalizedRect(scene_->window);
        const double dx = std::max(1.0, window.Width()) * 0.15;
        const double dy = std::max(1.0, window.Height()) * 0.15;
        FitBounds(Bounds(window.xmin - dx, window.ymin - dy,
                         window.xmax + dx, window.ymax + dy));
        return;
    }
    FitBounds(scene_->ContentBounds());
}

void CanvasView::FitBounds(const Bounds& inputBounds) {
    const Bounds bounds = NormalizedBounds(inputBounds);
    double width = bounds.xmax - bounds.xmin;
    double height = bounds.ymax - bounds.ymin;
    if (width < 1e-9) {
        width = 1.0;
    }
    if (height < 1e-9) {
        height = 1.0;
    }

    const double margin = 48.0;
    const double availableWidth = std::max(20.0, static_cast<double>(w()) - margin * 2.0);
    const double availableHeight = std::max(20.0, static_cast<double>(h()) - margin * 2.0);
    scale_ = std::min(availableWidth / width, availableHeight / height);
    if (scale_ <= 0.0) {
        scale_ = 1.0;
    }
    fitScale_ = scale_;

    const double centerX = (bounds.xmin + bounds.xmax) * 0.5;
    const double centerY = (bounds.ymin + bounds.ymax) * 0.5;
    offsetX_ = static_cast<double>(w()) * 0.5 - centerX * scale_;
    offsetY_ = static_cast<double>(h()) * 0.5 + centerY * scale_;
    viewValid_ = true;
}

CanvasView::ScreenPoint CanvasView::ToScreen(const Point& point) const {
    return ScreenPoint(offsetX_ + point.x * scale_, offsetY_ - point.y * scale_);
}

Point CanvasView::ToWorld(double x, double y) const {
    return Point((x - offsetX_) / scale_, (offsetY_ - y) / scale_);
}

void CanvasView::ComputeViewWorld(Bounds& bounds) const {
    const Point topLeft = ToWorld(0.0, 0.0);
    const Point bottomRight = ToWorld(static_cast<double>(w()), static_cast<double>(h()));
    bounds = Bounds(std::min(topLeft.x, bottomRight.x),
                    std::min(topLeft.y, bottomRight.y),
                    std::max(topLeft.x, bottomRight.x),
                    std::max(topLeft.y, bottomRight.y));
}

Bounds CanvasView::ZoomSliderBounds() const {
    const double boxWidth = 210.0;
    const double boxHeight = 58.0;
    const double margin = 14.0;
    return Bounds(static_cast<double>(w()) - boxWidth - margin,
                  static_cast<double>(h()) - boxHeight - margin,
                  static_cast<double>(w()) - margin,
                  static_cast<double>(h()) - margin);
}

double CanvasView::SliderToScale(double value) const {
    const double base = fitScale_ > 0.0 ? fitScale_ : (scale_ > 0.0 ? scale_ : 1.0);
    const double clamped = ClampDouble(value, 0.0, 1.0);
    const double minimum = base * 0.05;
    const double maximum = base * 20.0;
    return std::exp(std::log(minimum) +
                    clamped * (std::log(maximum) - std::log(minimum)));
}

double CanvasView::ScaleToSlider(double scale) const {
    const double base = fitScale_ > 0.0 ? fitScale_ : (scale_ > 0.0 ? scale_ : 1.0);
    const double minimum = base * 0.05;
    const double maximum = base * 20.0;
    if (scale <= minimum) {
        return 0.0;
    }
    if (scale >= maximum) {
        return 1.0;
    }
    return (std::log(scale) - std::log(minimum)) /
           (std::log(maximum) - std::log(minimum));
}

bool CanvasView::HitZoomSlider(int mouseX, int mouseY) const {
    if (!scene_) {
        return false;
    }
    const Bounds box = ZoomSliderBounds();
    return static_cast<double>(mouseX) >= box.xmin &&
           static_cast<double>(mouseX) <= box.xmax &&
           static_cast<double>(mouseY) >= box.ymin &&
           static_cast<double>(mouseY) <= box.ymax;
}

void CanvasView::SetScaleAtCenter(double newScale) {
    const double clamped = ClampDouble(newScale, 1e-6, 1e9);
    if (std::fabs(clamped - scale_) <= 1e-15) {
        return;
    }
    const double centerX = static_cast<double>(w()) * 0.5;
    const double centerY = static_cast<double>(h()) * 0.5;
    const Point world = ToWorld(centerX, centerY);
    scale_ = clamped;
    offsetX_ = centerX - world.x * scale_;
    offsetY_ = centerY + world.y * scale_;
    redraw();
}

void CanvasView::UpdateZoomFromSlider(int mouseX) {
    const Bounds box = ZoomSliderBounds();
    const double left = box.xmin + 14.0;
    const double right = box.xmax - 14.0;
    const double value = (static_cast<double>(mouseX) - left) / (right - left);
    SetScaleAtCenter(SliderToScale(value));
}

double CanvasView::NiceGridStep(double target) const {
    if (target <= 0.0) {
        return 1.0;
    }
    const double exponent = std::floor(std::log10(target));
    const double power = std::pow(10.0, exponent);
    const double fraction = target / power;
    double nice = 10.0;
    if (fraction <= 1.0) {
        nice = 1.0;
    } else if (fraction <= 2.0) {
        nice = 2.0;
    } else if (fraction <= 5.0) {
        nice = 5.0;
    }
    return nice * power;
}

void CanvasView::DrawGrid() const {
    Bounds view;
    ComputeViewWorld(view);
    const double step = NiceGridStep(85.0 / scale_);
    if (step <= 0.0) {
        return;
    }

    fl_line_style(FL_SOLID, 1);
    fl_color(232, 232, 232);
    const double startX = std::floor(view.xmin / step) * step;
    const double startY = std::floor(view.ymin / step) * step;
    int guard = 0;
    for (double gridX = startX; gridX <= view.xmax + step && guard < 2000;
         gridX += step, ++guard) {
        const ScreenPoint a = ToScreen(Point(gridX, view.ymin));
        const ScreenPoint b = ToScreen(Point(gridX, view.ymax));
        fl_line(RoundToInt(a.x) + x(), RoundToInt(a.y) + y(),
                RoundToInt(b.x) + x(), RoundToInt(b.y) + y());
    }
    guard = 0;
    for (double gridY = startY; gridY <= view.ymax + step && guard < 2000;
         gridY += step, ++guard) {
        const ScreenPoint a = ToScreen(Point(view.xmin, gridY));
        const ScreenPoint b = ToScreen(Point(view.xmax, gridY));
        fl_line(RoundToInt(a.x) + x(), RoundToInt(a.y) + y(),
                RoundToInt(b.x) + x(), RoundToInt(b.y) + y());
    }

    fl_color(205, 205, 205);
    if (view.xmin <= 0.0 && view.xmax >= 0.0) {
        const ScreenPoint a = ToScreen(Point(0.0, view.ymin));
        const ScreenPoint b = ToScreen(Point(0.0, view.ymax));
        fl_line(RoundToInt(a.x) + x(), RoundToInt(a.y) + y(),
                RoundToInt(b.x) + x(), RoundToInt(b.y) + y());
    }
    if (view.ymin <= 0.0 && view.ymax >= 0.0) {
        const ScreenPoint a = ToScreen(Point(view.xmin, 0.0));
        const ScreenPoint b = ToScreen(Point(view.xmax, 0.0));
        fl_line(RoundToInt(a.x) + x(), RoundToInt(a.y) + y(),
                RoundToInt(b.x) + x(), RoundToInt(b.y) + y());
    }
    fl_line_style(FL_SOLID, 1);
}

void CanvasView::DrawWindow() const {
    if (!scene_ || !showWindow_) {
        return;
    }
    const Rect window = NormalizedRect(scene_->window);
    const ScreenPoint topLeft = ToScreen(Point(window.xmin, window.ymax));
    const ScreenPoint bottomRight = ToScreen(Point(window.xmax, window.ymin));
    const int left = RoundToInt(std::min(topLeft.x, bottomRight.x));
    const int top = RoundToInt(std::min(topLeft.y, bottomRight.y));
    const int width = std::max(1, RoundToInt(std::fabs(bottomRight.x - topLeft.x)));
    const int height = std::max(1, RoundToInt(std::fabs(bottomRight.y - topLeft.y)));

    fl_color(255, 242, 242);
    fl_rectf(left + x(), top + y(), width, height);
    fl_line_style(FL_SOLID, 2);
    fl_color(205, 45, 45);
    fl_rect(left + x(), top + y(), width, height);

    fl_color(205, 45, 45);
    fl_rectf(left + x() - 4, top + y() - 4, 8, 8);
    fl_rectf(left + x() + width - 4, top + y() - 4, 8, 8);
    fl_rectf(left + x() - 4, top + y() + height - 4, 8, 8);
    fl_rectf(left + x() + width - 4, top + y() + height - 4, 8, 8);
    fl_line_style(FL_SOLID, 1);
}

void CanvasView::DrawLine(const Point& a, const Point& b) const {
    const ScreenPoint first = ToScreen(a);
    const ScreenPoint second = ToScreen(b);
    fl_line(RoundToInt(first.x) + x(), RoundToInt(first.y) + y(),
            RoundToInt(second.x) + x(), RoundToInt(second.y) + y());
}

void CanvasView::DrawSegments() {
    lastVisibleSegments_ = 0;
    lastCandidateSegments_ = 0;
    lastMultiplications_ = 0;
    lastDivisions_ = 0;
    if (!scene_) {
        return;
    }

    Bounds viewBounds;
    ComputeViewWorld(viewBounds);
    const Rect viewRect(viewBounds.xmin, viewBounds.ymin,
                        viewBounds.xmax, viewBounds.ymax);
    const Rect clipWindow = NormalizedRect(scene_->window);

    std::vector<int> candidates;
    if (showOriginal_) {
        if (spatialIndexReady_) {
            spatialIndex_.Query(viewRect, candidates);
        } else {
            candidates.resize(scene_->segments.size());
            for (std::size_t i = 0; i < candidates.size(); ++i) {
                candidates[i] = static_cast<int>(i);
            }
        }

        fl_color(165, 165, 165);
        fl_line_style(FL_SOLID, 1);
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            const Segment& segment = scene_->segments[static_cast<std::size_t>(candidates[i])];
            DrawLine(segment.a, segment.b);
        }
    }

    if (showClipped_) {
        if (spatialIndexReady_) {
            spatialIndex_.Query(clipWindow, candidates);
        } else {
            candidates.resize(scene_->segments.size());
            for (std::size_t i = 0; i < candidates.size(); ++i) {
                candidates[i] = static_cast<int>(i);
            }
        }
        lastCandidateSegments_ = candidates.size();

        fl_color(20, 135, 65);
        fl_line_style(FL_SOLID, 3);
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            const Segment& segment = scene_->segments[static_cast<std::size_t>(candidates[i])];
            if (AabbReject(segment, clipWindow)) {
                continue;
            }
            const LineClipResult result = LineClipper::Clip(
                segment, clipWindow, algorithm_);
            lastMultiplications_ += result.stats.multiplications;
            lastDivisions_ += result.stats.divisions;
            if (result.visible) {
                ++lastVisibleSegments_;
                DrawLine(result.a, result.b);
            }
        }
    }

    fl_line_style(FL_SOLID, 1);
}

void CanvasView::DrawContourOutline(const Contour& contour) const {
    if (contour.points.size() < 2) {
        return;
    }
    fl_begin_line();
    for (std::size_t i = 0; i <= contour.points.size(); ++i) {
        const Point& point = contour.points[i % contour.points.size()];
        const ScreenPoint screen = ToScreen(point);
        fl_vertex(screen.x + x(), screen.y + y());
    }
    fl_end_line();
}

void CanvasView::FillContours(const std::vector<Contour>& contours) const {
    if (contours.empty()) {
        return;
    }

    std::vector<std::vector<ScreenPoint> > screenContours;
    double minY = 1e300;
    double maxY = -1e300;
    for (std::size_t i = 0; i < contours.size(); ++i) {
        if (contours[i].points.size() < 3) {
            continue;
        }
        std::vector<ScreenPoint> screenPoints;
        screenPoints.reserve(contours[i].points.size());
        for (std::size_t k = 0; k < contours[i].points.size(); ++k) {
            const ScreenPoint point = ToScreen(contours[i].points[k]);
            screenPoints.push_back(point);
            minY = std::min(minY, point.y);
            maxY = std::max(maxY, point.y);
        }
        screenContours.push_back(screenPoints);
    }

    if (screenContours.empty()) {
        return;
    }

    const int top = std::max(0, static_cast<int>(std::floor(minY)));
    const int bottom = std::min(h() - 1, static_cast<int>(std::ceil(maxY)));
    std::vector<double> intersections;

    for (int screenY = top; screenY <= bottom; ++screenY) {
        intersections.clear();
        for (std::size_t i = 0; i < screenContours.size(); ++i) {
            const std::vector<ScreenPoint>& points = screenContours[i];
            for (std::size_t k = 0; k < points.size(); ++k) {
                const ScreenPoint& a = points[k];
                const ScreenPoint& b = points[(k + 1) % points.size()];
                const double y1 = a.y;
                const double y2 = b.y;
                if (std::fabs(y1 - y2) < 1e-9) {
                    continue;
                }
                const double testY = static_cast<double>(screenY) + 0.5;
                if ((testY >= y1 && testY < y2) || (testY >= y2 && testY < y1)) {
                    const double t = (testY - y1) / (y2 - y1);
                    intersections.push_back(a.x + (b.x - a.x) * t);
                }
            }
        }

        if (intersections.size() < 2) {
            continue;
        }
        std::sort(intersections.begin(), intersections.end());
        for (std::size_t k = 0; k + 1 < intersections.size(); k += 2) {
            const int left = std::max(0, static_cast<int>(std::ceil(intersections[k])));
            const int right = std::min(w() - 1, static_cast<int>(std::floor(intersections[k + 1])));
            if (right >= left) {
                fl_rectf(left + x(), screenY + y(), right - left + 1, 1);
            }
        }
    }
}

void CanvasView::DrawPolygons() {
    lastClippedContours_ = 0;
    if (!scene_) {
        return;
    }

    if (showOriginal_) {
        fl_color(150, 150, 150);
        fl_line_style(FL_DASH, 1);
        for (std::size_t i = 0; i < scene_->polygons.size(); ++i) {
            DrawContourOutline(scene_->polygons[i]);
        }
    }

    if (showClipped_) {
        const std::vector<Contour> clipped =
            PolygonClipper::Clip(scene_->polygons, scene_->window);
        lastClippedContours_ = clipped.size();

        fl_color(178, 217, 244);
        FillContours(clipped);

        fl_color(25, 92, 170);
        fl_line_style(FL_SOLID, 2);
        for (std::size_t i = 0; i < clipped.size(); ++i) {
            DrawContourOutline(clipped[i]);
        }
    }

    fl_line_style(FL_SOLID, 1);
}

void CanvasView::DrawLegend() {
    std::ostringstream stream;
    if (mode_ == CANVAS_LINES) {
        stream << "Алгоритм: " << LineClipper::AlgorithmName(algorithm_) << "\n";
        stream << "Отрезков: " << (scene_ ? scene_->segments.size() : 0)
               << ", кандидатов: " << lastCandidateSegments_
               << ", видимых: " << lastVisibleSegments_ << "\n";
        stream << "Операции: * " << lastMultiplications_
               << ", / " << lastDivisions_ << "\n";
        stream << "Индекс: " << (spatialIndexReady_ ? "quadtree + AABB" : "полный перебор")
               << ", кадр: " << std::fixed << std::setprecision(2)
               << lastDrawMilliseconds_ << " мс";
    } else {
        stream << "Многоугольников: "
               << (scene_ ? scene_->polygons.size() : 0)
               << ", после отсечения: " << lastClippedContours_ << "\n";
        stream << "Серый пунктир: исходные, синий: видимая часть";
    }

    const std::string text = stream.str();
    std::vector<std::string> lines;
    std::string current;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            lines.push_back(current);
            current.clear();
        } else {
            current.push_back(text[i]);
        }
    }
    lines.push_back(current);

    fl_font(FL_HELVETICA, 12);
    int maxWidth = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        int width = 0;
        int height = 0;
        fl_measure(lines[i].c_str(), width, height, 0);
        maxWidth = std::max(maxWidth, width);
    }

    const int boxWidth = maxWidth + 20;
    const int boxHeight = static_cast<int>(lines.size()) * 18 + 12;
    fl_color(255, 255, 255);
    fl_rectf(10 + x(), 10 + y(), boxWidth, boxHeight);
    fl_color(210, 210, 210);
    fl_rect(10 + x(), 10 + y(), boxWidth, boxHeight);

    fl_color(45, 45, 45);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        fl_draw(lines[i].c_str(), 20 + x(),
                30 + y() + static_cast<int>(i) * 18);
    }
}

void CanvasView::DrawZoomSlider() const {
    if (!scene_) {
        return;
    }
    const Bounds box = ZoomSliderBounds();
    const int left = RoundToInt(box.xmin) + x();
    const int top = RoundToInt(box.ymin) + y();
    const int width = std::max(1, RoundToInt(box.xmax - box.xmin));
    const int height = std::max(1, RoundToInt(box.ymax - box.ymin));

    fl_color(255, 255, 255);
    fl_rectf(left, top, width, height);
    fl_color(198, 198, 198);
    fl_rect(left, top, width, height);

    fl_font(FL_HELVETICA, 11);
    fl_color(65, 65, 65);
    std::ostringstream label;
    label << "Масштаб " << std::fixed << std::setprecision(0)
          << (scale_ / (fitScale_ > 0.0 ? fitScale_ : 1.0) * 100.0) << "%";
    const std::string labelText = label.str();
    fl_draw(labelText.c_str(), left + 12, top + 19);

    const double trackLeft = box.xmin + 14.0;
    const double trackRight = box.xmax - 14.0;
    const double trackY = box.ymin + 37.0;
    const int trackLeftInt = RoundToInt(trackLeft) + x();
    const int trackRightInt = RoundToInt(trackRight) + x();
    const int trackYInt = RoundToInt(trackY) + y();
    const double knobX = trackLeft + ScaleToSlider(scale_) * (trackRight - trackLeft);
    const int knobXInt = RoundToInt(knobX) + x();

    fl_color(221, 221, 221);
    fl_rectf(trackLeftInt, trackYInt, trackRightInt - trackLeftInt, 4);
    fl_color(48, 112, 190);
    fl_rectf(trackLeftInt, trackYInt, std::max(0, knobXInt - trackLeftInt), 4);
    fl_rectf(knobXInt - 5, trackYInt - 7, 10, 18);
    fl_color(255, 255, 255);
    fl_rectf(knobXInt - 3, trackYInt - 5, 6, 14);

    fl_font(FL_HELVETICA, 12);
    fl_color(100, 100, 100);
    fl_draw("-", left + 7, top + 53);
    fl_draw("+", left + width - 15, top + 53);
}

void CanvasView::DrawEmptyMessage() const {
    fl_font(FL_HELVETICA, 16);
    fl_color(120, 120, 120);
    const char* text = "Нет данных. Загрузите файл, выберите пример или добавьте примитив.";
    int width = 0;
    int height = 0;
    fl_measure(text, width, height, 0);
    fl_draw(text, x() + (w() - width) / 2, y() + h() / 2 + height / 2);
}

void CanvasView::DrawDraft() const {
    if (segmentDraftActive_) {
        const ScreenPoint a = ToScreen(segmentDraftStart_);
        const ScreenPoint b = ToScreen(draftCursor_);
        fl_color(48, 112, 190);
        fl_line_style(FL_DASH, 2);
        fl_line(RoundToInt(a.x) + x(), RoundToInt(a.y) + y(),
                RoundToInt(b.x) + x(), RoundToInt(b.y) + y());
        fl_rectf(RoundToInt(a.x) + x() - 3, RoundToInt(a.y) + y() - 3, 6, 6);
        fl_rectf(RoundToInt(b.x) + x() - 3, RoundToInt(b.y) + y() - 3, 6, 6);
        fl_line_style(FL_SOLID, 1);
        return;
    }

    if (drawTool_ != CANVAS_DRAW_POLYGON || polygonDraft_.empty()) {
        return;
    }

    fl_color(48, 112, 190);
    fl_line_style(FL_DASH, 2);
    for (std::size_t i = 0; i + 1 < polygonDraft_.size(); ++i) {
        DrawLine(polygonDraft_[i], polygonDraft_[i + 1]);
    }
    DrawLine(polygonDraft_.back(), draftCursor_);
    if (polygonDraft_.size() >= 2) {
        fl_color(150, 180, 220);
        DrawLine(draftCursor_, polygonDraft_.front());
    }

    fl_color(48, 112, 190);
    for (std::size_t i = 0; i < polygonDraft_.size(); ++i) {
        const ScreenPoint point = ToScreen(polygonDraft_[i]);
        fl_rectf(RoundToInt(point.x) + x() - 3,
                 RoundToInt(point.y) + y() - 3, 6, 6);
    }
    fl_line_style(FL_SOLID, 1);
}

void CanvasView::UpdateDraftCursor(int mouseX, int mouseY) {
    draftCursor_ = ToWorld(static_cast<double>(mouseX), static_cast<double>(mouseY));
    redraw();
}

void CanvasView::CompleteSegment(int mouseX, int mouseY) {
    if (!scene_ || !segmentDraftActive_) {
        return;
    }
    const Point end = ToWorld(static_cast<double>(mouseX), static_cast<double>(mouseY));
    const Point start = segmentDraftStart_;
    segmentDraftActive_ = false;
    draftCursor_ = end;
    if (DistanceSquared(start, end) > 1e-18 &&
        scene_->AddSegment(Segment(start, end))) {
        BuildSpatialIndex();
        redraw();
        NotifyChanged();
        return;
    }
    redraw();
}

void CanvasView::CompletePolygon() {
    if (!scene_ || polygonDraft_.size() < 3) {
        polygonDraft_.clear();
        redraw();
        return;
    }
    if (scene_->AddPolygon(polygonDraft_, false)) {
        polygonDraft_.clear();
        BuildSpatialIndex();
        redraw();
        NotifyChanged();
        return;
    }
    polygonDraft_.clear();
    redraw();
}

void CanvasView::draw() {
    typedef std::chrono::high_resolution_clock Clock;
    const Clock::time_point start = Clock::now();
    fl_push_clip(x(), y(), w(), h());
    fl_color(255, 255, 255);
    fl_rectf(x(), y(), w(), h());

    if (!scene_) {
        DrawEmptyMessage();
        fl_pop_clip();
        return;
    }

    if (!viewValid_) {
        FitScene();
    }

    DrawGrid();
    DrawWindow();

    if (mode_ == CANVAS_LINES) {
        DrawSegments();
    } else {
        DrawPolygons();
    }

    DrawDraft();

    const Clock::time_point finish = Clock::now();
    lastDrawMilliseconds_ =
        std::chrono::duration<double, std::milli>(finish - start).count();
    DrawLegend();
    DrawZoomSlider();
    fl_pop_clip();
}

CanvasView::DragMode CanvasView::HitWindow(int mouseX, int mouseY) const {
    if (!scene_) {
        return DRAG_PAN;
    }
    const Rect window = NormalizedRect(scene_->window);
    const ScreenPoint topLeft = ToScreen(Point(window.xmin, window.ymax));
    const ScreenPoint bottomRight = ToScreen(Point(window.xmax, window.ymin));
    const double left = std::min(topLeft.x, bottomRight.x);
    const double right = std::max(topLeft.x, bottomRight.x);
    const double top = std::min(topLeft.y, bottomRight.y);
    const double bottom = std::max(topLeft.y, bottomRight.y);
    const double tolerance = 9.0;

    const bool nearLeft = std::fabs(static_cast<double>(mouseX) - left) <= tolerance;
    const bool nearRight = std::fabs(static_cast<double>(mouseX) - right) <= tolerance;
    const bool nearTop = std::fabs(static_cast<double>(mouseY) - top) <= tolerance;
    const bool nearBottom = std::fabs(static_cast<double>(mouseY) - bottom) <= tolerance;
    const bool insideX = mouseX > left + tolerance && mouseX < right - tolerance;
    const bool insideY = mouseY > top + tolerance && mouseY < bottom - tolerance;

    if (nearLeft && nearTop) {
        return DRAG_TOP_LEFT;
    }
    if (nearRight && nearTop) {
        return DRAG_TOP_RIGHT;
    }
    if (nearLeft && nearBottom) {
        return DRAG_BOTTOM_LEFT;
    }
    if (nearRight && nearBottom) {
        return DRAG_BOTTOM_RIGHT;
    }
    if (nearLeft && insideY) {
        return DRAG_LEFT;
    }
    if (nearRight && insideY) {
        return DRAG_RIGHT;
    }
    if (nearTop && insideX) {
        return DRAG_TOP;
    }
    if (nearBottom && insideX) {
        return DRAG_BOTTOM;
    }
    if (insideX && insideY) {
        return DRAG_MOVE;
    }
    return DRAG_PAN;
}

void CanvasView::StartDrag(int mouseX, int mouseY) {
    panStartX_ = static_cast<double>(mouseX);
    panStartY_ = static_cast<double>(mouseY);
    panStartOffsetX_ = offsetX_;
    panStartOffsetY_ = offsetY_;

    if (HitZoomSlider(mouseX, mouseY)) {
        dragMode_ = DRAG_ZOOM;
        UpdateZoomFromSlider(mouseX);
        return;
    }

    if (!scene_) {
        dragMode_ = DRAG_PAN;
        return;
    }

    dragStartWindow_ = scene_->window;
    dragStartWorld_ = ToWorld(static_cast<double>(mouseX), static_cast<double>(mouseY));

    if (Fl::event_button() != FL_LEFT_MOUSE || (Fl::event_state() & FL_SHIFT)) {
        dragMode_ = DRAG_PAN;
        return;
    }

    dragMode_ = HitWindow(mouseX, mouseY);
}

void CanvasView::UpdateDrag(int mouseX, int mouseY) {
    if (dragMode_ == DRAG_NONE) {
        return;
    }

    if (dragMode_ == DRAG_ZOOM) {
        UpdateZoomFromSlider(mouseX);
        return;
    }

    if (dragMode_ == DRAG_PAN) {
        offsetX_ = panStartOffsetX_ + (static_cast<double>(mouseX) - panStartX_);
        offsetY_ = panStartOffsetY_ + (static_cast<double>(mouseY) - panStartY_);
        redraw();
        return;
    }

    if (!scene_) {
        return;
    }

    const Point world = ToWorld(static_cast<double>(mouseX), static_cast<double>(mouseY));
    Rect window = dragStartWindow_;

    if (dragMode_ == DRAG_MOVE) {
        const double dx = world.x - dragStartWorld_.x;
        const double dy = world.y - dragStartWorld_.y;
        window.xmin = dragStartWindow_.xmin + dx;
        window.xmax = dragStartWindow_.xmax + dx;
        window.ymin = dragStartWindow_.ymin + dy;
        window.ymax = dragStartWindow_.ymax + dy;
    } else {
        const double minSize = 1e-4;
        if (dragMode_ == DRAG_LEFT || dragMode_ == DRAG_BOTTOM_LEFT ||
            dragMode_ == DRAG_TOP_LEFT) {
            window.xmin = std::min(world.x, window.xmax - minSize);
        }
        if (dragMode_ == DRAG_RIGHT || dragMode_ == DRAG_BOTTOM_RIGHT ||
            dragMode_ == DRAG_TOP_RIGHT) {
            window.xmax = std::max(world.x, window.xmin + minSize);
        }
        if (dragMode_ == DRAG_BOTTOM || dragMode_ == DRAG_BOTTOM_LEFT ||
            dragMode_ == DRAG_BOTTOM_RIGHT) {
            window.ymin = std::min(world.y, window.ymax - minSize);
        }
        if (dragMode_ == DRAG_TOP || dragMode_ == DRAG_TOP_LEFT ||
            dragMode_ == DRAG_TOP_RIGHT) {
            window.ymax = std::max(world.y, window.ymin + minSize);
        }
    }

    scene_->window = window;
    redraw();
    NotifyChanged();
}

void CanvasView::ZoomAt(int mouseX, int mouseY, double factor) {
    if (!scene_) {
        return;
    }
    const Point world = ToWorld(static_cast<double>(mouseX), static_cast<double>(mouseY));
    const double newScale = ClampDouble(scale_ * factor, 1e-6, 1e9);
    if (std::fabs(newScale - scale_) <= 1e-15) {
        return;
    }
    scale_ = newScale;
    offsetX_ = static_cast<double>(mouseX) - world.x * scale_;
    offsetY_ = static_cast<double>(mouseY) + world.y * scale_;
    redraw();
}

int CanvasView::handle(int event) {
    const int localX = Fl::event_x() - x();
    const int localY = Fl::event_y() - y();

    if (event == FL_KEYDOWN && drawTool_ != CANVAS_DRAW_NONE) {
        const int key = Fl::event_key();
        if (key == FL_Escape) {
            CancelDrawing();
            return 1;
        }
        if (key == FL_BackSpace && drawTool_ == CANVAS_DRAW_POLYGON &&
            !polygonDraft_.empty()) {
            polygonDraft_.pop_back();
            redraw();
            return 1;
        }
        if ((key == FL_Enter || key == FL_KP_Enter) &&
            drawTool_ == CANVAS_DRAW_POLYGON) {
            FinishDrawing();
            return 1;
        }
    }

    switch (event) {
        case FL_PUSH:
            if (!scene_) {
                return 1;
            }
            Fl::focus(this);
            if (HitZoomSlider(localX, localY)) {
                StartDrag(localX, localY);
                return 1;
            }
            if (drawTool_ != CANVAS_DRAW_NONE &&
                Fl::event_button() == FL_LEFT_MOUSE &&
                !(Fl::event_state() & FL_SHIFT)) {
                if (drawTool_ == CANVAS_DRAW_SEGMENT) {
                    segmentDraftActive_ = true;
                    segmentDraftStart_ = ToWorld(localX, localY);
                    draftCursor_ = segmentDraftStart_;
                    redraw();
                    return 1;
                }
                if (drawTool_ == CANVAS_DRAW_POLYGON) {
                    if (Fl::event_clicks() > 0) {
                        if (polygonDraft_.size() >= 3) {
                            FinishDrawing();
                        }
                        return 1;
                    }
                    polygonDraft_.push_back(ToWorld(localX, localY));
                    draftCursor_ = polygonDraft_.back();
                    redraw();
                    return 1;
                }
            }
            if (Fl::event_clicks() > 0) {
                FitScene();
                redraw();
                NotifyChanged();
                return 1;
            }
            StartDrag(localX, localY);
            return 1;

        case FL_DRAG:
            if (segmentDraftActive_ ||
                (drawTool_ == CANVAS_DRAW_POLYGON && !polygonDraft_.empty())) {
                UpdateDraftCursor(localX, localY);
                return 1;
            }
            UpdateDrag(localX, localY);
            return 1;

        case FL_RELEASE:
            if (segmentDraftActive_) {
                CompleteSegment(localX, localY);
                return 1;
            }
            if (drawTool_ == CANVAS_DRAW_POLYGON &&
                Fl::event_button() == FL_LEFT_MOUSE &&
                dragMode_ == DRAG_NONE) {
                return 1;
            }
            if (dragMode_ != DRAG_NONE) {
                dragMode_ = DRAG_NONE;
                NotifyChanged();
            }
            return 1;

        case FL_MOVE:
            if (drawTool_ != CANVAS_DRAW_NONE) {
                if (segmentDraftActive_ ||
                    (drawTool_ == CANVAS_DRAW_POLYGON && !polygonDraft_.empty())) {
                    UpdateDraftCursor(localX, localY);
                } else if (drawTool_ == CANVAS_DRAW_POLYGON) {
                    draftCursor_ = ToWorld(localX, localY);
                }
                return 1;
            }
            break;

        case FL_MOUSEWHEEL: {
            if (HitZoomSlider(localX, localY)) {
                return 1;
            }
            const double step = 28.0;
            const int dx = Fl::event_dx();
            const int dy = Fl::event_dy();
            if (dx != 0 || dy != 0) {
                offsetX_ += static_cast<double>(dx) * step;
                offsetY_ -= static_cast<double>(dy) * step;
                redraw();
            }
            return 1;
        }

        case FL_ENTER:
            return 1;

        default:
            break;
    }
    return Fl_Widget::handle(event);
}

}
