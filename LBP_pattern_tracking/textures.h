#pragma once
#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

enum Descriptor { DESC_LBP, DESC_UNSER, DESC_HARALICK };
const vector<string> descriptor_names = {"LBP", "Unser", "Haralick"};

// Normaliza un histograma de enteros en grayscale
void normalize_hist(vector<int>& hist){
    float sum = 0;
    for (int i = 0; i < hist.size(); i++){
        sum += hist[i];
    }

    for (int i = 0; i < hist.size(); i++){
        hist[i] /= sum;
    }
}

// Normaliza un histograma de floats en grayscale
void normalize_hist(Mat& hist){
    float sum = 0;
    for (int i = 0; i < hist.rows; i++){
        sum += hist.at<float>(i);
    }

    if (sum == 0) {
        return;
    }

    for (int i = 0; i < hist.rows; i++){
        hist.at<float>(i) /= sum;
    }
}

// Calcula la distancia chi-cuadrada entre dos histogramas
float chi_squared(Mat& hist1, Mat& hist2) {
    float sum = 0.0;
    for (int i = 0; i < hist1.rows; i++) {
        float h1 = hist1.at<float>(i);
        float h2 = hist2.at<float>(i);
        if (h1 + h2 != 0) {
            sum += ((h1 - h2) * (h1 - h2)) / (h1 + h2);
        }
    }
    return sum;
}

// Mantiene el indice dentro de la imagen (replica el borde)
int clamp_index(int val, int max_val) {
    return max(0, min(max_val - 1, val));
}

// Mapa LBP: cada pixel guarda su codigo de 8 bits (bins 0-255)
Mat LBP(Mat& region) {
    vector<pair<int, int>> neighbors = {
        {-1, -1}, {-1, 0}, {-1, 1},
        { 0, 1},  { 1, 1}, { 1, 0},
        { 1, -1}, { 0, -1}
    };

    Mat lbp_map(region.size(), CV_16U, Scalar(0));
    for (int i = 0; i < region.rows; i++) {
        for (int j = 0; j < region.cols; j++) {
            int center_val = region.at<uchar>(i, j);
            int lbp_code = 0;
            for (const auto& n  : neighbors) {
                int neighbor_i = clamp_index(i + n.first, region.rows);
                int neighbor_j = clamp_index(j + n.second, region.cols);
                int neighbor_val = region.at<uchar>(neighbor_i, neighbor_j);
                lbp_code <<= 1;
                if (neighbor_val >= center_val) {
                    lbp_code |= 1;
                }
            }
            lbp_map.at<ushort>(i, j) = lbp_code;
        }
    }

    return lbp_map;
}

// Unser: suma y diferencia con el vecino de la derecha
vector<Mat> Unser(Mat& region) {
    Mat sum_map(region.size(), CV_16U, Scalar(0));
    Mat diff_map(region.size(), CV_16U, Scalar(0));
    for (int i = 0; i < region.rows; i++) {
        for (int j = 0; j < region.cols; j++) {
            int val = region.at<uchar>(i, j);
            int neighbor_val = region.at<uchar>(i, clamp_index(j + 1, region.cols));
            sum_map.at<ushort>(i, j) = (val + neighbor_val) / 2;
            diff_map.at<ushort>(i, j) = 256 + (val - neighbor_val + 255) / 2;
        }
    }
    return {sum_map, diff_map};
}

//Haralick: co-ocurrencia con el vecino de la derecha
Mat Haralick(Mat& region) {
    const int levels = 16;
    Mat glcm_map(region.size(), CV_16U, Scalar(0));
    for (int i = 0; i < region.rows; i++) {
        for (int j = 0; j < region.cols; j++) {
            int val = region.at<uchar>(i, j) * levels / 256;
            int neighbor_val = region.at<uchar>(i, clamp_index(j + 1, region.cols)) * levels / 256;
            glcm_map.at<ushort>(i, j) = val * levels + neighbor_val;
        }
    }
    return glcm_map;
}

vector<Mat> texture_maps(Mat& gray, int descriptor) {
    if (descriptor == DESC_UNSER) {
        return Unser(gray);
    }
    if (descriptor == DESC_HARALICK) {
        return {Haralick(gray)};
    }
    return {LBP(gray)};
}

// Histograma normalizado de una ventana usando mapas ya calculados
Mat window_histogram(vector<Mat>& maps, Rect window, int bins) {
    Mat hist = Mat::zeros(bins, 1, CV_32F);
    for (Mat& map : maps) {
        for (int i = window.y; i < window.y + window.height; i++) {
            for (int j = window.x; j < window.x + window.width; j++) {
                hist.at<float>(map.at<ushort>(i, j))++;
            }
        }
    }
    normalize_hist(hist);
    return hist;
}

// Histograma LBP normalizado de toda la region
Mat texture_histogram(Mat& gray) {
    vector<Mat> maps = {LBP(gray)};
    return window_histogram(maps, Rect(0, 0, gray.cols, gray.rows), 256);
}
