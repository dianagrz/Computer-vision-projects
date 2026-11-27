#include <opencv2/opencv.hpp>
#include <iostream>
using namespace std;
using namespace cv;

// elemento estructurante de 3x3 (todas las posiciones activas, sin contar el centro)
pair<int, int> all_neighbors[8] = {
    {-1, -1}, {-1, 0}, {-1, 1},
    { 0, -1},          { 0, 1},
    { 1, -1}, { 1, 0}, { 1, 1}
};

// cruz: arriba, izquierda, derecha y abajo
pair<int, int> cross_neighbors[4] = {
    {-1,  0},
    { 0, -1}, { 0, 1},
    { 1,  0}
};

bool in_bounds(int i, int j, int rows, int cols){
    return (i >= 0 && i < rows &&
            j >= 0 && j < cols);
}

void dilate(Mat& mask){
    Mat original = mask.clone();
    for (int i = 0; i < mask.rows; ++i){
        for (int j = 0; j < mask.cols; ++j){
            if (!original.at<uchar>(i, j)) continue;
            for (auto neighbor: all_neighbors){
                if (in_bounds(i + neighbor.first, j + neighbor.second, mask.rows, mask.cols)){
                    mask.at<uchar>(i + neighbor.first, j + neighbor.second) = 1;
                }
            }
        }
    }
}

void erode(Mat& mask){
    Mat original = mask.clone();
    for (int i = 0; i < mask.rows; ++i){
        for (int j = 0; j < mask.cols; ++j){
            bool keep = true;
            if (!original.at<uchar>(i,j)) continue;
            for (auto neighbor: all_neighbors){
                if (!in_bounds(i + neighbor.first, j + neighbor.second,
                    mask.rows, mask.cols)) continue;
                if (!original.at<uchar>(i + neighbor.first, j + neighbor.second)){
                    keep = false;
                }
            }
            if (!keep) mask.at<uchar>(i, j) = 0;
        }
    }
}

void opening(Mat& mask, int iterations){
    for (int k = 0; k < iterations; ++k) erode(mask);
    for (int k = 0; k < iterations; ++k) dilate(mask);
}

void closing(Mat& mask, int iterations){
    for (int k = 0; k < iterations; ++k) dilate(mask);
    for (int k = 0; k < iterations; ++k) erode(mask);
}

/**
 * Segmentacion sencilla por color:
 * 1. se suaviza la imagen para quitar ruido
 * 2. se pasa a Lab y se calcula el color promedio de toda la imagen
 *    (dominado por el fondo, que ocupa la mayor parte)
 * 3. a cada pixel se le asigna su distancia de color (canales a y b) al promedio:
 *    los objetos que resaltan son los que tienen un color muy distinto al fondo
 * 4. umbral de Otsu sobre esa distancia -> mascara 0/1
 * La mascara puede traer puntos aislados y huecos; se corrigen despues
 * con apertura y cierre.
 */
Mat segment(Mat& img){
    Mat blurred, lab;
    GaussianBlur(img, blurred, Size(5, 5), 1.5);
    cvtColor(blurred, lab, COLOR_BGR2Lab);

    Scalar mean_color = mean(lab);
    Mat distance(img.rows, img.cols, CV_32F);
    for (int i = 0; i < img.rows; ++i){
        for (int j = 0; j < img.cols; ++j){
            Vec3b p = lab.at<Vec3b>(i, j);
            float da = p[1] - (float)mean_color[1];
            float db = p[2] - (float)mean_color[2];
            distance.at<float>(i, j) = sqrt(da * da + db * db);
        }
    }

    Mat distance_8u;
    normalize(distance, distance_8u, 0, 255, NORM_MINMAX, CV_8U);

    Mat mask;
    threshold(distance_8u, mask, 0, 1, THRESH_BINARY | THRESH_OTSU);
    return mask;
}

Mat skeleton(Mat& mask){
    const int INF = 1e5;
    Mat distances = Mat::zeros(mask.rows, mask.cols, CV_32S);
    for (int i = 0; i < mask.rows; ++i){
        for (int j = 0; j < mask.cols; ++j){
            if (mask.at<uchar>(i,j)) distances.at<int>(i,j) = INF;
        }
    }
    // pasada hacia adelante
    for (int i = 0; i < mask.rows; ++i){
        for (int j = 0; j < mask.cols; ++j){
            if (!mask.at<uchar>(i,j)) continue;
            int min_dis = INF;
            for (auto n : cross_neighbors){
                // fuera de la imagen cuenta como fondo (distancia 0)
                int d = in_bounds(i + n.first, j + n.second, mask.rows, mask.cols)
                    ? distances.at<int>(i + n.first, j + n.second) : 0;
                min_dis = min(min_dis, d);
            }
            distances.at<int>(i,j) = min(distances.at<int>(i,j), min_dis + 1);
        }
    }
    // pasada hacia atras
    for (int i = mask.rows - 1; i >= 0; --i){
        for (int j = mask.cols - 1; j >= 0; --j){
            if (!mask.at<uchar>(i,j)) continue;
            int min_dis = INF;
            for (auto n : cross_neighbors){
                int d = in_bounds(i + n.first, j + n.second, mask.rows, mask.cols)
                    ? distances.at<int>(i + n.first, j + n.second) : 0;
                min_dis = min(min_dis, d);
            }
            distances.at<int>(i,j) = min(distances.at<int>(i,j), min_dis + 1);
        }
    }

    // se conservan los pixeles con D >= max(arriba, abajo, izquierda, derecha)
    Mat skeleton = Mat::zeros(mask.rows, mask.cols, CV_8UC1);
    for (int i = 0; i < mask.rows; ++i){
        for (int j = 0; j < mask.cols; ++j){
            if (!mask.at<uchar>(i,j)) continue;
            int max_neighbor = 0;
            for (auto n : cross_neighbors){
                if (!in_bounds(i + n.first, j + n.second, mask.rows, mask.cols)) continue;
                max_neighbor = max(max_neighbor, distances.at<int>(i+n.first, j+n.second));
            }
            if (distances.at<int>(i,j) >= max_neighbor) skeleton.at<uchar>(i,j) = 1;
        }
    }
    return skeleton;
}

int main(int argc, char** argv){
    string path = argc > 1 ? argv[1] : "../imagen.jpg";
    Mat img = imread(path, IMREAD_COLOR);
    if (img.empty()){
        cout << "No se pudo abrir la imagen: " << path << endl;
        return 1;
    }
    
    const int MAX_SIDE = 800;
    double scale = (double)MAX_SIDE / max(img.rows, img.cols);
    if (scale < 1.0) resize(img, img, Size(), scale, scale, INTER_AREA);

    Mat segmented_img = segment(img);
    opening(segmented_img, 2);
    closing(segmented_img, 4);

    Mat skeleton_img = skeleton(segmented_img);

    // las mascaras son 0/1, se multiplican por 255 para poder verlas
    imshow("Imagen original", img);
    imshow("Segmentacion", segmented_img * 255);
    imshow("Esqueleto de la imagen", skeleton_img * 255);
    waitKey(0);
    destroyAllWindows();
    return 0;
}
