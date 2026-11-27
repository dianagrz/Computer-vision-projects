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

// Captura un cuadro y permite seleccionar la region con la textura
bool select_texture(VideoCapture& camera, Mat& frame, Rect& region) {
    if (!camera.read(frame)) {
        cout << "Error leeyendo frame" << endl;
        return false;
    }
    Rect selected = selectROI("Seleccionar textura", frame);
    destroyWindow("Seleccionar textura");
    if (selected.area() == 0) {
        return false;
    }
    region = selected;
    return true;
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
        cout << "No se selecciono ninguna region" << endl;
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
        imshow("Webcam", frame);

        int key = waitKey(1);
        if (key == 27) {
             break;
        }
    }

    camera.release();
    destroyAllWindows();
    return 0;
}
