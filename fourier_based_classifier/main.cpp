#include <iostream>
#include <fstream>
#include <iomanip>
#include <filesystem>
#include <algorithm>
#include <opencv2/opencv.hpp>
#include <opencv2/core/utils/logger.hpp>
using namespace std;
using namespace cv;
namespace fs = std::filesystem;

// Carpeta raiz del proyecto; CMake la define con la ruta de CMakeLists.txt
#ifndef PROJECT_ROOT
#define PROJECT_ROOT "."
#endif

// Limites de las 4 bandas radiales en ciclos/pixel: [limits[k], limits[k+1])
// El ultimo limite (1.0) supera el radio maximo (~0.707) para incluir las esquinas.
const int NUM_BANDS = 4;
const float BAND_LIMITS[NUM_BANDS + 1] = {0.0f, 0.1f, 0.2f, 0.35f, 1.0f};
const int WINDOW_SIZE = 64;

// rows recibe, para cada ventana, la fila de la cuadricula a la que pertenece (0, 1, 2, ...)
vector<Mat> split_image(Mat& img, int window_size, vector<int>& rows){
    Mat image;
    img.convertTo(image, CV_32F);

    vector<Mat> ans;
    rows.clear();

    for (int i = 0; i + window_size <= image.rows; i += window_size){
        for (int j = 0; j + window_size <= image.cols; j += window_size){
            Rect region(j, i, window_size, window_size);
            Mat box = image(region).clone();
            ans.push_back(box);
            rows.push_back(i / window_size);
        }
    }

    return ans;
}

// Devuelve la distribucion normalizada p(u,v) = |F|^2 / sum(|F|^2)
Mat fourier_magnitudes(Mat& patch){
    Mat centered = patch - mean(patch)[0];

    Mat fourier_channels;
    dft(centered, fourier_channels, DFT_COMPLEX_OUTPUT);

    Mat parts[2];
    split(fourier_channels, parts);

    Mat magnitudes;
    magnitude(parts[0], parts[1], magnitudes);

    Mat power = magnitudes.mul(magnitudes);
    power.at<float>(0, 0) = 0;

    double total = sum(power)[0];
    if (total > 0) power /= total;
    else power.setTo(0);

    return power;
}

float radial_frequency(int i, int j, int rows, int cols){
    float v = (i < rows/2 ? i : i - rows) / (float)rows;
    float u = (j < cols/2 ? j : j - cols) / (float)cols;
    return sqrt(u*u + v*v);
}

float band_energy(Mat& patch, float radius_start, float radius_end){
    float ans = 0;
    for (int i = 0; i < patch.rows; i++){
        for (int j = 0; j < patch.cols; j++){
            float r = radial_frequency(i, j, patch.rows, patch.cols);
            if (r < radius_end && r >= radius_start){
                float val = patch.at<float>(i,j); 
                ans +=  val;
            }
        }
    }
    return ans;
}

float spectral_entropy(Mat& patch){
    float ans = 0;
    for (int i = 0; i < patch.rows; i++){
        for (int j = 0; j < patch.cols;  j++){
            float val = patch.at<float>(i,j); 
            if (val > 0) ans +=  val * log(val);
        }
    }
    ans *= -1;
    return ans;
}

float spectral_concentration(Mat& patch){
    float ans = 0;
    for (int i = 0; i < patch.rows; i++){
        for (int j = 0; j < patch.cols;  j++){
            float val = patch.at<float>(i,j); 
            ans +=  val * val;
        }
    }
    return ans;
}

float mean_radial_frequency(Mat&patch){
    float ans = 0;
    for (int i = 0; i < patch.rows; i++){
        for (int j = 0; j < patch.cols;  j++){
            float val = patch.at<float>(i,j); 
            float r = radial_frequency(i, j, patch.rows, patch.cols);
            ans +=  r * val;
        }
    }
    return ans;
}

float radial_deviation(Mat& patch, float mean_freq){
    float ans = 0;
    for (int i = 0; i < patch.rows; i++){
        for (int j = 0; j < patch.cols;  j++){
            float val = patch.at<float>(i,j); 
            float r = radial_frequency(i, j, patch.rows, patch.cols);
            ans +=  (r - mean_freq) * (r - mean_freq) * val;
        }
    }
    return sqrt(ans);
}

vector<float> feature_vector(Mat& patch){
    vector<float> ans;

    for (int k = 0; k < NUM_BANDS; k++){
        ans.push_back(band_energy(patch, BAND_LIMITS[k], BAND_LIMITS[k + 1]));
    }

    ans.push_back(spectral_entropy(patch));

    ans.push_back(spectral_concentration(patch));

    float mean_freq = mean_radial_frequency(patch);
    ans.push_back(mean_freq);

    ans.push_back(radial_deviation(patch, mean_freq));

    return ans;
}

vector<vector<float>> process_vectors(Mat& image, int window_size, vector<int>& rows){
    vector<Mat> patches = split_image(image, window_size, rows);

    vector<vector<float>> ans;
    for (Mat& patch : patches){
        Mat F = fourier_magnitudes(patch);
        ans.push_back(feature_vector(F));
    }
    return ans;
}

void write_vector(ostream& out, const string& label, int row, const vector<float>& vec){
    out << label << "," << row;
    for (float feature : vec){
        out << "," << feature;
    }
    out << "\n";
}

// Procesa una imagen y escribe una fila por ventana: label,row,E1,...,sigma_rho
// Devuelve el numero de ventanas escritas, o -1 si no se pudo leer la imagen.
int process_image(const fs::path& image_path, ostream& out){
    Mat img = imread(image_path.string(), IMREAD_GRAYSCALE);
    if (img.empty()){
        cerr << "No se pudo leer " << image_path << endl;
        return -1;
    }

    string label = image_path.stem().string();   // p. ej. "D1" para D1.gif
    vector<int> rows;
    vector<vector<float>> vectors = process_vectors(img, WINDOW_SIZE, rows);
    for (size_t k = 0; k < vectors.size(); k++){
        write_vector(out, label, rows[k], vectors[k]);
    }
    return (int)vectors.size();
}

bool is_image(const fs::path& path){
    string ext = path.extension().string();
    transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == ".gif" || ext == ".png" || ext == ".jpg" || ext == ".jpeg" ||
           ext == ".tif" || ext == ".tiff" || ext == ".bmp" || ext == ".pgm";
}

int main(int argc, char** argv){
    // Evita que los logs de OpenCV ensucien la salida
    utils::logging::setLogLevel(utils::logging::LOG_LEVEL_ERROR);

    // Rutas por defecto relativas a la carpeta del proyecto; se pueden cambiar por argumento:
    // fourier [carpeta_imagenes] [archivo_csv]
    fs::path root = PROJECT_ROOT;
    fs::path images_dir = argc > 1 ? fs::path(argv[1]) : root / "brodatz";
    fs::path output_csv = argc > 2 ? fs::path(argv[2]) : root / "features.csv";

    if (!fs::is_directory(images_dir)){
        cerr << "No existe la carpeta " << images_dir << endl;
        return 1;
    }

    // Ordenar para que el CSV salga siempre en el mismo orden
    vector<fs::path> images;
    for (const fs::directory_entry& entry : fs::directory_iterator(images_dir)){
        if (entry.is_regular_file() && is_image(entry.path())){
            images.push_back(entry.path());
        }
    }
    sort(images.begin(), images.end());

    ofstream out(output_csv);
    if (!out){
        cerr << "No se pudo crear " << output_csv << endl;
        return 1;
    }
    out << setprecision(9);
    out << "label,row,E1,E2,E3,E4,H,C,rho_mean,sigma_rho\n";

    int processed = 0, total_windows = 0;
    for (const fs::path& image_path : images){
        int n = process_image(image_path, out);
        if (n < 0) continue;
        processed++;
        total_windows += n;
        cout << image_path.filename().string() << ": " << n << " ventanas" << endl;
    }

    cout << processed << "/" << images.size() << " imagenes, "
         << total_windows << " ventanas -> " << output_csv.string() << endl;
    return processed == (int)images.size() ? 0 : 2;
}

