#ifndef CLIPPING_CANVASVIEW_H
#define CLIPPING_CANVASVIEW_H

#include <FL/Fl_Widget.H>

#include <string>
#include <vector>

#include "core/ClipAlgorithms.h"
#include "core/Geometry.h"
#include "core/Scene.h"
#include "core/SpatialIndex.h"

namespace clip {

enum CanvasMode {
    CANVAS_LINES = 0,
    CANVAS_POLYGONS = 1
};

enum CanvasDrawTool {
    CANVAS_DRAW_NONE = 0,
    CANVAS_DRAW_SEGMENT = 1,
    CANVAS_DRAW_POLYGON = 2
};

class CanvasView : public Fl_Widget {
public:
    typedef void (*ChangeCallback)(void*);

    CanvasView(int x, int y, int width, int height, const char* label = 0);

    void SetScene(Scene* scene);
    void SetMode(CanvasMode mode);
    void SetAlgorithm(LineClipAlgorithm algorithm);
    void SetShowOriginal(bool value);
    void SetShowClipped(bool value);
    void SetShowWindow(bool value);
    void SetChangeCallback(ChangeCallback callback, void* data);
    void SetDrawTool(CanvasDrawTool tool);

    CanvasMode Mode() const;
    CanvasDrawTool GetDrawTool() const;
    LineClipAlgorithm Algorithm() const;
    const Rect& Window() const;

    void FitScene();
    void FinishDrawing();
    void CancelDrawing();
    void RefreshGeometry(bool refit);
    void NotifyChanged();

    void draw() override;
    int handle(int event) override;

private:
    enum DragMode {
        DRAG_NONE,
        DRAG_MOVE,
        DRAG_LEFT,
        DRAG_RIGHT,
        DRAG_BOTTOM,
        DRAG_TOP,
        DRAG_BOTTOM_LEFT,
        DRAG_BOTTOM_RIGHT,
        DRAG_TOP_LEFT,
        DRAG_TOP_RIGHT,
        DRAG_PAN,
        DRAG_ZOOM
    };

    struct ScreenPoint {
        double x;
        double y;

        ScreenPoint() : x(0.0), y(0.0) {
        }

        ScreenPoint(double px, double py) : x(px), y(py) {
        }
    };

    ScreenPoint ToScreen(const Point& point) const;
    Point ToWorld(double x, double y) const;
    void BuildSpatialIndex();
    void FitBounds(const Bounds& bounds);
    void DrawGrid() const;
    void DrawWindow() const;
    void DrawSegments();
    void DrawPolygons();
    void DrawLegend();
    void DrawZoomSlider() const;
    void DrawEmptyMessage() const;
    void DrawDraft() const;
    void DrawLine(const Point& a, const Point& b) const;
    void DrawContourOutline(const Contour& contour) const;
    void FillContours(const std::vector<Contour>& contours) const;
    void ComputeViewWorld(Bounds& bounds) const;
    DragMode HitWindow(int mouseX, int mouseY) const;
    void StartDrag(int mouseX, int mouseY);
    void UpdateDrag(int mouseX, int mouseY);
    void UpdateDraftCursor(int mouseX, int mouseY);
    void CompleteSegment(int mouseX, int mouseY);
    void CompletePolygon();
    void ZoomAt(int mouseX, int mouseY, double factor);
    void SetScaleAtCenter(double newScale);
    void UpdateZoomFromSlider(int mouseX);
    bool HitZoomSlider(int mouseX, int mouseY) const;
    double SliderToScale(double value) const;
    double ScaleToSlider(double scale) const;
    Bounds ZoomSliderBounds() const;
    double NiceGridStep(double target) const;

    Scene* scene_;
    CanvasMode mode_;
    LineClipAlgorithm algorithm_;
    bool showOriginal_;
    bool showClipped_;
    bool showWindow_;
    SpatialIndex spatialIndex_;
    bool spatialIndexReady_;
    double scale_;
    double fitScale_;
    double offsetX_;
    double offsetY_;
    bool viewValid_;
    ChangeCallback callback_;
    void* callbackData_;

    DragMode dragMode_;
    Rect dragStartWindow_;
    Point dragStartWorld_;
    double panStartX_;
    double panStartY_;
    double panStartOffsetX_;
    double panStartOffsetY_;

    CanvasDrawTool drawTool_;
    bool segmentDraftActive_;
    Point segmentDraftStart_;
    Point draftCursor_;
    std::vector<Point> polygonDraft_;

    std::size_t lastVisibleSegments_;
    std::size_t lastCandidateSegments_;
    std::size_t lastClippedContours_;
    long long lastMultiplications_;
    long long lastDivisions_;
    double lastDrawMilliseconds_;
};

}

#endif
