#include "ui/main_window.h"

#include <cstdint>
#include <cstdio>
#include <string>

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Progress.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/fl_ask.H>

#include "core/clahe.h"
#include "core/image_io.h"
#include "core/processing.h"

namespace {

enum Operation {
    OP_OPEN = 1,
    OP_SAVE,
    OP_QUIT,
    OP_CONTRAST_AUTO,
    OP_CONTRAST_MANUAL,
    OP_EQUALIZE_RGB,
    OP_EQUALIZE_HSV,
    OP_CLAHE,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_NEG,
    OP_GAMMA,
    OP_AND,
    OP_OR,
    OP_XOR,
    OP_APPLY,
    OP_RESET,
    OP_REFRESH,
    OP_FULLSCREEN,
    OP_ABOUT
};

struct OpParams {
    int in_min;
    int in_max;
    double gamma;
    int constant;
    double factor;
    double clip;
    int tiles;
};

typedef ImageBuffer (*OperationFn)(const ImageBuffer&, const OpParams&, Progress*);

ImageBuffer op_contrast_auto(const ImageBuffer& image, const OpParams&, Progress* progress) {
    return linear_contrast_auto(image, progress);
}

ImageBuffer op_contrast_manual(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return linear_contrast_manual(image, params.in_min, params.in_max, progress);
}

ImageBuffer op_equalize_rgb(const ImageBuffer& image, const OpParams&, Progress* progress) {
    return equalize_rgb(image, progress);
}

ImageBuffer op_equalize_hsv(const ImageBuffer& image, const OpParams&, Progress* progress) {
    return equalize_hsv(image, progress);
}

ImageBuffer op_clahe(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return clahe(image, params.tiles, params.clip, progress);
}

ImageBuffer op_add(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_add_constant(image, params.constant, progress);
}

ImageBuffer op_sub(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_subtract_constant(image, params.constant, progress);
}

ImageBuffer op_mul(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_multiply_constant(image, params.factor, progress);
}

ImageBuffer op_div(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_divide_constant(image, params.factor, progress);
}

ImageBuffer op_neg(const ImageBuffer& image, const OpParams&, Progress* progress) {
    return pixel_negative(image, progress);
}

ImageBuffer op_gamma(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_gamma(image, params.gamma, progress);
}

ImageBuffer op_and(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_and_constant(image, params.constant, progress);
}

ImageBuffer op_or(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_or_constant(image, params.constant, progress);
}

ImageBuffer op_xor(const ImageBuffer& image, const OpParams& params, Progress* progress) {
    return pixel_xor_constant(image, params.constant, progress);
}

struct OperationEntry {
    int op;
    OperationFn fn;
};

const OperationEntry OPERATIONS[] = {
    {OP_CONTRAST_AUTO, op_contrast_auto},
    {OP_CONTRAST_MANUAL, op_contrast_manual},
    {OP_EQUALIZE_RGB, op_equalize_rgb},
    {OP_EQUALIZE_HSV, op_equalize_hsv},
    {OP_CLAHE, op_clahe},
    {OP_ADD, op_add},
    {OP_SUB, op_sub},
    {OP_MUL, op_mul},
    {OP_DIV, op_div},
    {OP_NEG, op_neg},
    {OP_GAMMA, op_gamma},
    {OP_AND, op_and},
    {OP_OR, op_or},
    {OP_XOR, op_xor},
    {0, 0}
};

OperationFn find_operation(int op) {
    for (int i = 0; OPERATIONS[i].fn != 0; ++i) {
        if (OPERATIONS[i].op == op) return OPERATIONS[i].fn;
    }
    return 0;
}

const int WINDOW_W = 1280;
const int WINDOW_H = 864;
const int MIN_WINDOW_W = 900;
const int MIN_WINDOW_H = 640;
const int MARGIN = 8;
const int GAP = 8;
const int MENU_H = 26;
const int HIST_H = 240;
const int HIST_MIN_H = 120;
const int SLIDER_BLOCK_H = 48;
const int SLIDER_H = 20;
const int STATUS_H = 22;
const int BUTTON_H = 28;
const int APPLY_BUTTON_W = 250;
const int RESET_BUTTON_W = 170;

void menu_callback(Fl_Widget* widget, void* data);

Fl_Menu_Item menu_items[] = {
    {"Файл", 0, 0, 0, FL_SUBMENU},
        {"Открыть...", FL_COMMAND + 'o', menu_callback, (void*)(intptr_t)OP_OPEN, 0},
        {"Сохранить результат (PNG)...", FL_COMMAND + 's', menu_callback, (void*)(intptr_t)OP_SAVE, FL_MENU_DIVIDER},
        {"Выход", FL_COMMAND + 'q', menu_callback, (void*)(intptr_t)OP_QUIT, 0},
        {0, 0, 0, 0, 0},
    {"Контрастирование", 0, 0, 0, FL_SUBMENU},
        {"Линейное (авто)", 0, menu_callback, (void*)(intptr_t)OP_CONTRAST_AUTO, 0},
        {"Линейное (ручное, слайдеры min/max)", 0, menu_callback, (void*)(intptr_t)OP_CONTRAST_MANUAL, 0},
        {0, 0, 0, 0, 0},
    {"Гистограмма", 0, 0, 0, FL_SUBMENU},
        {"Эквализация (по каналам RGB)", 0, menu_callback, (void*)(intptr_t)OP_EQUALIZE_RGB, 0},
        {"Эквализация (яркость HSV)", 0, menu_callback, (void*)(intptr_t)OP_EQUALIZE_HSV, 0},
        {"CLAHE (яркость HSV)", 0, menu_callback, (void*)(intptr_t)OP_CLAHE, 0},
        {"Обновить гистограммы", 0, menu_callback, (void*)(intptr_t)OP_REFRESH, FL_MENU_DIVIDER},
        {0, 0, 0, 0, 0},
    {"Поэлементные", 0, 0, 0, FL_SUBMENU},
        {"Сложить с константой", 0, menu_callback, (void*)(intptr_t)OP_ADD, 0},
        {"Вычесть константу", 0, menu_callback, (void*)(intptr_t)OP_SUB, 0},
        {"Умножить на константу", 0, menu_callback, (void*)(intptr_t)OP_MUL, 0},
        {"Разделить на константу", 0, menu_callback, (void*)(intptr_t)OP_DIV, 0},
        {"Негатив", 0, menu_callback, (void*)(intptr_t)OP_NEG, 0},
        {"Гамма-коррекция", 0, menu_callback, (void*)(intptr_t)OP_GAMMA, 0},
        {"AND с константой", 0, menu_callback, (void*)(intptr_t)OP_AND, 0},
        {"OR с константой", 0, menu_callback, (void*)(intptr_t)OP_OR, 0},
        {"XOR с константой", 0, menu_callback, (void*)(intptr_t)OP_XOR, 0},
        {0, 0, 0, 0, 0},
    {"Правка", 0, 0, 0, FL_SUBMENU},
        {"Зафиксировать результат (сделать текущим)", 0, menu_callback, (void*)(intptr_t)OP_APPLY, 0},
        {"Сброс к исходному", 0, menu_callback, (void*)(intptr_t)OP_RESET, FL_MENU_DIVIDER},
        {0, 0, 0, 0, 0},
    {"Вид", 0, 0, 0, FL_SUBMENU},
        {"Полный экран", FL_F + 11, menu_callback, (void*)(intptr_t)OP_FULLSCREEN, 0},
        {0, 0, 0, 0, 0},
    {"Справка", 0, 0, 0, FL_SUBMENU},
        {"О программе", 0, menu_callback, (void*)(intptr_t)OP_ABOUT, 0},
        {0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0}
};

void menu_callback(Fl_Widget* widget, void* data) {
    Fl_Menu_Bar* bar = static_cast<Fl_Menu_Bar*>(widget);
    MainWindow* self = static_cast<MainWindow*>(bar->user_data());
    int op = static_cast<int>(reinterpret_cast<intptr_t>(data));
    self->dispatch(op);
}

void apply_callback(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->dispatch(OP_APPLY);
}

void reset_callback(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->dispatch(OP_RESET);
}

void tick_callback(void* data) {
    MainWindow* self = static_cast<MainWindow*>(data);
    self->tick();
    Fl::add_timeout(0.05, tick_callback, data);
}

void slider_callback(Fl_Widget* widget, void* data) {
    static_cast<MainWindow*>(data)->on_slider_changed(widget);
}

Fl_Value_Slider* make_slider(const char* label,
                             double low, double high, double initial,
                             double step_value, int precision, void* data) {
    Fl_Value_Slider* slider = new Fl_Value_Slider(0, 0, 100, SLIDER_H);
    slider->type(FL_HORIZONTAL);
    slider->bounds(low, high);
    slider->step(step_value);
    slider->precision(precision);
    slider->value(initial);
    slider->label(label);
    slider->align(FL_ALIGN_TOP);
    slider->labelsize(11);
    slider->labelcolor(fl_rgb_color(220, 220, 220));
    slider->callback(slider_callback, data);
    return slider;
}

}

MainWindow::MainWindow()
    : Fl_Double_Window(WINDOW_W, WINDOW_H, "Лабораторная 3 - Обработка изображений"),
      before_view(NULL),
      after_view(NULL),
      histogram_view(NULL),
      menu_bar(NULL),
      contrast_min_slider(NULL),
      contrast_max_slider(NULL),
      gamma_slider(NULL),
      constant_slider(NULL),
      factor_slider(NULL),
      clahe_clip_slider(NULL),
      clahe_tiles_slider(NULL),
      progress_bar(NULL),
      status_box(NULL),
      apply_button(NULL),
      reset_button(NULL),
      hint_box(NULL),
      active_op(0),
      live_op(0),
      live_pending(false),
      is_fullscreen(false),
      saved_x(0),
      saved_y(0),
      saved_w(0),
      saved_h(0) {
    build_ui();
    resizable(this);
    size_range(MIN_WINDOW_W, MIN_WINDOW_H);
    color(fl_rgb_color(50, 50, 50));
    Fl::add_timeout(0.05, tick_callback, this);
    end();
}

void MainWindow::build_ui() {
    menu_bar = new Fl_Menu_Bar(0, 0, WINDOW_W, MENU_H);
    menu_bar->menu(menu_items);
    menu_bar->user_data(this);
    menu_bar->labelsize(13);

    before_view = new ImageView(0, 0, 100, 100, "");
    after_view = new ImageView(0, 0, 100, 100, "");
    before_view->set_caption("До (исходное)");
    after_view->set_caption("После (результат)");

    histogram_view = new HistogramView(0, 0, 100, HIST_H);

    contrast_min_slider = make_slider("Контраст min", 0, 255, 0, 1, 0, this);
    contrast_max_slider = make_slider("Контраст max", 0, 255, 255, 1, 0, this);
    gamma_slider = make_slider("Гамма", 0.10, 3.00, 1.00, 0.05, 2, this);
    constant_slider = make_slider("Константа", -255, 255, 30, 1, 0, this);
    factor_slider = make_slider("Множитель", 0.10, 3.00, 1.30, 0.05, 2, this);
    clahe_clip_slider = make_slider("CLAHE лимит", 0.50, 10.00, 2.00, 0.10, 2, this);
    clahe_tiles_slider = make_slider("CLAHE тайлы", 2, 16, 8, 1, 0, this);

    progress_bar = new Fl_Progress(0, 0, 100, STATUS_H);
    progress_bar->minimum(0.0);
    progress_bar->maximum(1.0);
    progress_bar->value(0.0);
    progress_bar->label("Обработка");
    progress_bar->labelsize(11);

    status_box = new Fl_Box(0, 0, 100, STATUS_H, "");
    status_box->box(FL_FLAT_BOX);
    status_box->color(fl_rgb_color(35, 35, 35));
    status_box->labelcolor(fl_rgb_color(210, 210, 210));
    status_box->align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT);
    status_box->labelsize(12);
    status_box->copy_label("Откройте изображение: Файл -> Открыть");

    apply_button = new Fl_Button(0, 0, APPLY_BUTTON_W, BUTTON_H, "Зафиксировать результат");
    apply_button->callback(apply_callback, this);
    apply_button->labelsize(12);

    reset_button = new Fl_Button(0, 0, RESET_BUTTON_W, BUTTON_H, "Сброс");
    reset_button->callback(reset_callback, this);
    reset_button->labelsize(12);

    hint_box = new Fl_Box(0, 0, 100, BUTTON_H,
                          "Слайдеры обновляют результат справа сразу; фиксируйте результат, чтобы накапливать операции");
    hint_box->align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT);
    hint_box->labelsize(11);
    hint_box->labelcolor(fl_rgb_color(170, 170, 170));

    relayout();
}

void MainWindow::relayout() {
    int width = w();
    int height = h();
    if (width < MIN_WINDOW_W) width = MIN_WINDOW_W;
    if (height < MIN_WINDOW_H) height = MIN_WINDOW_H;

    if (menu_bar) menu_bar->resize(0, 0, width, MENU_H);

    int button_y = height - MARGIN - BUTTON_H;
    int status_y = button_y - GAP - STATUS_H;
    int slider_gap = GAP + 4;
    int slider_y = status_y - slider_gap - SLIDER_BLOCK_H;

    int hist_h = HIST_H;
    int hist_y = slider_y - slider_gap - hist_h;
    if (hist_y < MENU_H + MARGIN) {
        hist_h = HIST_MIN_H;
        hist_y = slider_y - slider_gap - hist_h;
    }

    int panels_y = MENU_H + GAP;
    int panels_h = hist_y - GAP - panels_y;
    if (panels_h < 100) panels_h = 100;

    int usable_w = width - 2 * MARGIN - GAP;
    int panel_w = usable_w / 2;
    if (before_view) before_view->resize(MARGIN, panels_y, panel_w, panels_h);
    if (after_view) after_view->resize(MARGIN + panel_w + GAP, panels_y, panel_w, panels_h);

    if (histogram_view) histogram_view->resize(MARGIN, hist_y, width - 2 * MARGIN, hist_h);

    Fl_Value_Slider* sliders[7] = {
        contrast_min_slider, contrast_max_slider, gamma_slider, constant_slider,
        factor_slider, clahe_clip_slider, clahe_tiles_slider
    };
    int column_w = (width - 2 * MARGIN - 6 * GAP) / 7;
    for (int i = 0; i < 7; ++i) {
        if (!sliders[i]) continue;
        sliders[i]->resize(MARGIN + i * (column_w + GAP), slider_y, column_w, SLIDER_H);
    }

    int progress_w = width / 2;
    if (progress_bar) progress_bar->resize(MARGIN, status_y, progress_w, STATUS_H);
    if (status_box) {
        status_box->resize(MARGIN + progress_w + GAP, status_y,
                           width - (MARGIN + progress_w + GAP) - MARGIN, STATUS_H);
    }

    if (apply_button) apply_button->resize(MARGIN, button_y, APPLY_BUTTON_W, BUTTON_H);
    if (reset_button) {
        reset_button->resize(MARGIN + APPLY_BUTTON_W + GAP, button_y, RESET_BUTTON_W, BUTTON_H);
    }
    if (hint_box) {
        int hint_x = MARGIN + APPLY_BUTTON_W + GAP + RESET_BUTTON_W + GAP;
        hint_box->resize(hint_x, button_y, width - hint_x - MARGIN, BUTTON_H);
    }
}

void MainWindow::resize(int x, int y, int width, int height) {
    Fl_Double_Window::resize(x, y, width, height);
    relayout();
}

void MainWindow::toggle_fullscreen() {
    if (!is_fullscreen) {
        saved_x = x();
        saved_y = y();
        saved_w = w();
        saved_h = h();
        fullscreen();
        is_fullscreen = true;
    } else {
        fullscreen_off(saved_x, saved_y, saved_w, saved_h);
        is_fullscreen = false;
    }
    relayout();
}

void MainWindow::set_status(const char* text) {
    status_box->copy_label(text);
    status_box->redraw();
}

void MainWindow::update_views() {
    if (current.empty()) {
        before_view->set_image(NULL);
    } else {
        before_view->set_image(&current);
    }
    if (result.empty()) {
        after_view->set_image(NULL);
    } else {
        after_view->set_image(&result);
    }
}

void MainWindow::refresh_histograms() {
    int histogram[256];
    if (current.empty()) {
        for (int i = 0; i < 256; ++i) histogram[i] = 0;
        histogram_view->set_before(histogram);
        histogram_view->clear_after();
        return;
    }
    compute_histogram(current, -1, histogram);
    histogram_view->set_before(histogram);
    if (result.empty()) {
        histogram_view->clear_after();
    } else {
        compute_histogram(result, -1, histogram);
        histogram_view->set_after(histogram);
    }
}

void MainWindow::open_image() {
    if (!ensure_idle()) return;
    const char* chosen = fl_file_chooser("Открыть изображение",
                                         "Images\t*.{png,jpg,jpeg,bmp,gif,tif,tiff,pnm}\tAll Files\t*",
                                         "");
    if (!chosen) return;
    open_path(chosen);
}

void MainWindow::open_path(const char* path) {
    std::string error;
    ImageBuffer loaded = load_image(path, &error);
    if (loaded.empty()) {
        fl_alert("%s", error.c_str());
        return;
    }
    pristine = loaded;
    current = loaded;
    result = ImageBuffer();
    update_views();
    refresh_histograms();
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "%s: %dx%d, %s, %.1f Мп",
             path,
             current.width(),
             current.height(),
             current.channels() == 1 ? "серое" : "RGB",
             current.width() * current.height() / 1000000.0);
    set_status(buffer);
}

void MainWindow::save_result() {
    if (!ensure_idle()) return;
    if (result.empty()) {
        fl_message("Нет результата для сохранения. Сначала выполните операцию.");
        return;
    }
    const char* chosen = fl_file_chooser("Сохранить результат", "PNG\t*.png", "result.png");
    if (!chosen) return;
    std::string path = chosen;
    std::string error;
    if (!save_png(result, path, &error)) {
        fl_alert("%s", error.c_str());
        return;
    }
    set_status(("Сохранено: " + path).c_str());
}

void MainWindow::start_operation(int op, bool live) {
    if (worker.busy()) {
        if (!live) set_status("Идет обработка, дождитесь завершения");
        return;
    }
    if (current.empty()) {
        if (!live) set_status("Сначала откройте изображение");
        return;
    }
    active_op = op;
    OpParams params;
    params.in_min = static_cast<int>(contrast_min_slider->value());
    params.in_max = static_cast<int>(contrast_max_slider->value());
    params.gamma = gamma_slider->value();
    params.constant = static_cast<int>(constant_slider->value());
    params.factor = factor_slider->value();
    params.clip = clahe_clip_slider->value();
    params.tiles = static_cast<int>(clahe_tiles_slider->value());
    if (!live) {
        progress_bar->value(0.0);
        set_status("Обработка...");
    }

    worker.start(
        [this, op, params](Progress* progress) -> ImageBuffer {
            OperationFn fn = find_operation(op);
            if (!fn) return ImageBuffer();
            return fn(current, params, progress);
        },
        [this](const ImageBuffer& output) {
            result = output;
            update_views();
            refresh_histograms();
            progress_bar->value(1.0);
            double before_stats[4];
            double after_stats[4];
            compute_statistics(current, -1, before_stats);
            compute_statistics(result, -1, after_stats);
            char buffer[256];
            snprintf(buffer, sizeof(buffer),
                     "Готово: среднее %.1f -> %.1f, сигма %.1f -> %.1f, размах %.0f..%.0f -> %.0f..%.0f",
                     before_stats[2], after_stats[2],
                     before_stats[3], after_stats[3],
                     before_stats[0], before_stats[1],
                     after_stats[0], after_stats[1]);
            set_status(buffer);
        });
}

bool MainWindow::ensure_idle() {
    if (worker.busy()) {
        set_status("Идет обработка, дождитесь завершения");
        return false;
    }
    return true;
}

void MainWindow::apply_result() {
    if (!ensure_idle()) return;
    if (result.empty()) {
        set_status("Нет результата для фиксации");
        return;
    }
    current = result;
    result = ImageBuffer();
    update_views();
    refresh_histograms();
    set_status("Результат зафиксирован (стал исходным)");
}

int MainWindow::slider_operation(Fl_Widget* widget) const {
    if (widget == contrast_min_slider || widget == contrast_max_slider) {
        return OP_CONTRAST_MANUAL;
    }
    if (widget == gamma_slider) {
        return OP_GAMMA;
    }
    if (widget == clahe_clip_slider || widget == clahe_tiles_slider) {
        return OP_CLAHE;
    }
    if (widget == factor_slider) {
        return active_op == OP_DIV ? OP_DIV : OP_MUL;
    }
    if (widget == constant_slider) {
        return constant_operation();
    }
    return 0;
}

int MainWindow::constant_operation() const {
    if (active_op == OP_SUB || active_op == OP_AND ||
        active_op == OP_OR || active_op == OP_XOR) {
        return active_op;
    }
    return OP_ADD;
}

void MainWindow::on_slider_changed(Fl_Widget* widget) {
    if (current.empty()) return;
    int op = slider_operation(widget);
    if (op == 0) return;
    live_op = op;
    live_pending = true;
}

void MainWindow::reset_to_original() {
    if (!ensure_idle()) return;
    if (pristine.empty()) {
        set_status("Изображение не загружено");
        return;
    }
    current = pristine;
    result = ImageBuffer();
    update_views();
    refresh_histograms();
    set_status("Сброшено к исходному изображению");
}

void MainWindow::dispatch(int op) {
    switch (op) {
        case OP_OPEN:
            open_image();
            break;
        case OP_SAVE:
            save_result();
            break;
        case OP_QUIT:
            hide();
            break;
        case OP_APPLY:
            apply_result();
            break;
        case OP_RESET:
            reset_to_original();
            break;
        case OP_REFRESH:
            if (!ensure_idle()) break;
            refresh_histograms();
            set_status("Гистограммы обновлены");
            break;
        case OP_FULLSCREEN:
            toggle_fullscreen();
            break;
        case OP_ABOUT:
            fl_message("Лабораторная работа 3, вариант 1\n"
                       "Гистограмма и эквализация + линейное контрастирование\n"
                       "Поэлементные операции + линейное контрастирование\n"
                       "Интерфейс: FLTK 1.4.5");
            break;
        default:
            start_operation(op);
            break;
    }
}

void MainWindow::tick() {
    worker.poll();
    if (worker.busy()) {
        int total = worker.progress.total.load();
        int value = worker.progress.value.load();
        if (total > 0) {
            double fraction = static_cast<double>(value) / total;
            if (fraction > 1.0) fraction = 1.0;
            progress_bar->value(fraction);
        }
        return;
    }
    if (live_pending) {
        live_pending = false;
        start_operation(live_op, true);
    }
}
