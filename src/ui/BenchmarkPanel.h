#ifndef CLIPPING_BENCHMARKPANEL_H
#define CLIPPING_BENCHMARKPANEL_H

#include <FL/Fl_Group.H>

#include "core/Scene.h"

class Fl_Text_Buffer;
class Fl_Text_Display;

namespace clip {

class BenchmarkPanel : public Fl_Group {
public:
    BenchmarkPanel(int x, int y, int width, int height, Scene* scene);

    void SetScene(Scene* scene);
    void ClearOutput();

private:
    static void OnLineComparison(Fl_Widget* widget, void* data);
    static void OnDepthBenchmark(Fl_Widget* widget, void* data);
    static void OnLargeBenchmark(Fl_Widget* widget, void* data);
    static void OnClear(Fl_Widget* widget, void* data);

    void RunLineComparison();
    void RunDepthBenchmark();
    void RunLargeBenchmark();
    void ShowText(const std::string& text);

    Scene* scene_;
    Fl_Text_Buffer* buffer_;
    Fl_Text_Display* output_;
};

}

#endif
