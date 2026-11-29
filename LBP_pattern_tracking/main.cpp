#include "textures.h"
#include "agentes_inteligentes.h"
#include <cfloat>

int step = 5;                // paso entre ventanas
int search_radius = 40;      // desplazamiento maximo desde la ultima posicion conocida
float lost_threshold = 0.5;  // distancia chi-cuadrada a partir de la cual se considera perdida

// Busca la ventana mas parecida a la referencia alrededor de la ultima posicion conocida
// Devuelve true si se pierde; en distance deja la menor distancia LBP encontrada
bool find_texture(Mat& referencia, Mat& gris, Rect& region, float& distance) {
    Rect frame_rect(0, 0, gris.cols, gris.rows);
    Rect search_area(region.x - search_radius, region.y - search_radius,
                     region.width + 2 * search_radius, region.height + 2 * search_radius);
    search_area &= frame_rect;

    // Los mapas se calculan una sola vez para toda el area de busqueda
    Mat area = gris(search_area).clone();
    vector<Mat> maps = {LBP(area)};
    int bins = 256;

    float best_distance = FLT_MAX;
    Rect best_region = region;
    for (int dy = -search_radius; dy <= search_radius; dy += step) {
        for (int dx = -search_radius; dx <= search_radius; dx += step) {
            Rect window(region.x + dx, region.y + dy, region.width, region.height);
            if ((window & frame_rect) != window) {
                continue;
            }
            Mat hist = window_histogram(maps, window - search_area.tl(), bins);
            float distance = chi_squared(referencia, hist);
            if (distance < best_distance) {
                best_distance = distance;
                best_region = window;
            }
        }
    }

    region = best_region;
    distance = best_distance;
    return best_distance > lost_threshold;
}

const string WINDOW = "Webcam";
const int MIN_REGION_SIZE = 10;  // lado minimo (px) de la region seleccionada

// Estado del raton mientras se selecciona la textura. Es global para que el
// callback siga apuntando a memoria valida despues de la seleccion.
struct Selection {
    bool dragging = false;
    bool done = false;
    Point start, end;
};
Selection selection;

void on_mouse(int event, int x, int y, int, void*) {
    if (event == EVENT_LBUTTONDOWN) {
        selection.dragging = true;
        selection.done = false;
        selection.start = selection.end = Point(x, y);
    } else if (event == EVENT_MOUSEMOVE && selection.dragging) {
        selection.end = Point(x, y);
    } else if (event == EVENT_LBUTTONUP && selection.dragging) {
        selection.dragging = false;
        selection.end = Point(x, y);
        selection.done = true;
    }
}

// true si el usuario cerro la ventana con la X
bool window_closed(const string& name) {
    return getWindowProperty(name, WND_PROP_VISIBLE) < 1;
}

// Muestra la camara en vivo hasta que el usuario arrastra un rectangulo con el raton
// sobre la textura. Al soltar el boton, frame contiene el cuadro de la seleccion.
// Devuelve false si se cancela (ESC o cerrar la ventana) o si falla la camara.
bool select_texture(VideoCapture& camera, Mat& frame, Rect& region) {
    namedWindow(WINDOW, WINDOW_AUTOSIZE);  // tamano 1:1 para que el raton use coordenadas de imagen
    selection = Selection();
    setMouseCallback(WINDOW, on_mouse);

    Mat display;
    while (true) {
        if (!camera.read(frame)) {
            cout << "Error leeyendo frame" << endl;
            return false;
        }
        Rect rect = Rect(selection.start, selection.end) & Rect(0, 0, frame.cols, frame.rows);

        if (selection.done) {
            if (rect.width >= MIN_REGION_SIZE && rect.height >= MIN_REGION_SIZE) {
                region = rect;
                return true;
            }
            selection.done = false;  // region demasiado pequena: se ignora y se sigue esperando
        }

        display = frame.clone();
        if (selection.dragging) {
            rectangle(display, rect, Scalar(255, 255, 0), 2);
        }
        putText(display, "Arrastra el raton sobre la textura a seguir",
                Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255, 255, 0), 2);
        imshow(WINDOW, display);

        int key = waitKey(1);
        if (key == 27 || window_closed(WINDOW)) {
            return false;
        }
    }
}

int main(){
   VideoCapture camera(0);

    if (!camera.isOpened()) {
        cout << "Error abriendo la camara" << endl;
        return 1;
    }

    Mat frame, gris, textura, referencia;
    Rect region;

    if (!select_texture(camera, frame, region)) {
        cout << "Seleccion cancelada" << endl;
        return 1;
    }
    cvtColor(frame, gris, COLOR_BGR2GRAY);
    textura = gris(region).clone();
    vector<Mat> ref_temp = {LBP(textura)};
    referencia = window_histogram(ref_temp, Rect(0, 0, textura.cols, textura.rows), 256);

    int64 last_tick = getTickCount();
    while (true) {
        if (!camera.read(frame)) {
            cout << "Error leeyendo frame" << endl;
            break;
        }

        cvtColor(frame, gris, COLOR_BGR2GRAY);

        Rect found = region;
        float distance;
        bool lost = find_texture(referencia, gris, found, distance);
        // Si se pierde se conserva la ultima posicion conocida para intentar recuperarla
        if (!lost) {
            region = found;
        }

        // Cuadros procesados por segundo: inverso del tiempo que tomo este cuadro
        int64 tick = getTickCount();
        double fps = getTickFrequency() / (tick - last_tick);
        last_tick = tick;

        // Verde si se encuentra, rojo si se pierde
        Scalar color = lost ? Scalar(0, 0, 255) : Scalar(0, 255, 0);
        rectangle(frame, region, color, 2);
        putText(frame, cv::format("Distancia LBP: %.3f%s", distance, lost ? " (perdida)" : ""),
                Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.6, color, 2);
        putText(frame, cv::format("FPS: %.1f", fps),
                Point(10, 50), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255, 255, 0), 2);
        imshow(WINDOW, frame);

        int key = waitKey(1);
        // ESC o la X de la ventana terminan el programa
        if (key == 27 || window_closed(WINDOW)) {
             break;
        }
    }

    camera.release();
    destroyAllWindows();
    return 0;
}
