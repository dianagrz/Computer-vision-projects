#pragma once
#include <cmath>
#include <opencv2/opencv.hpp>
#include <vector>

using namespace cv;
using namespace std;
using namespace cv;


#define vi vector<int>
#define vvi vector<vector<int>>
#define ll long long

vector<vector<int>> color_histogram(Mat matrix){
    vector<vector<int>> final_hist(3, vector<int>(256, 0));
    for (int row = 0; row < matrix.rows; row++){
        for (int col = 0; col < matrix.cols; col++){
            final_hist[0][matrix.at<cv::Vec3b>(row, col)[0]]++;
            final_hist[1][matrix.at<cv::Vec3b>(row, col)[1]]++;
            final_hist[2][matrix.at<cv::Vec3b>(row, col)[2]]++;
        }
    }
    return final_hist;
}

vector<int> grayscale_histogram(Mat& matrix){
    vector<int> hist(256, 0);
    for (int row = 0; row < matrix.rows; row++){
        for (int col = 0; col < matrix.cols; col++){
            int val = floor(matrix.at<float>(row, col));
            val = max(0, min(255, val)); //constraint del valor
            hist[val]++;
        }
    }
    return hist;
}

float intersection(vector<int>& a, vector<int>& b){
    int dis = 0;
    int total = 0;
    for (int col = 0; col < a.size(); col++) {
        dis += min(a[col], b[col]);
        total += max(a[col], b[col]);
    }
    return (float)dis/(float)total;
}

void padding(Mat& matrix, int pad_size) {
    Mat padded_matrix(matrix.rows + 2 * pad_size, matrix.cols + 2 * pad_size, matrix.type(), Scalar(0));
    for (int i = 0; i < matrix.rows; i++) {
        for (int j = 0; j < matrix.cols; j++) {
            padded_matrix.at<uchar>(i + pad_size, j + pad_size) = matrix.at<uchar>(i, j);
        }
    }
    matrix = padded_matrix;
}

float pixel_convolution(Mat& matrix, Mat& kernel, int i, int j) {
    float val = 0;
    for (int k = 0; k < kernel.rows; k++) {
        for (int l = 0; l < kernel.cols; l++) {
            val += matrix.at<float>(i + k, j + l) * kernel.at<float>(k, l);
        }
    }
    return val;
}

Mat convolution(Mat matrix, Mat& kernel) {
    int pad_size = kernel.rows / 2;
    Mat filtered_img = Mat::zeros(matrix.size(), CV_32F);
    for (int i = 0; i <= matrix.rows - kernel.rows; i++) {
        for (int j = 0; j <= matrix.cols - kernel.cols; j++) {
            filtered_img.at<float>(i + pad_size, j + pad_size) = pixel_convolution(matrix, kernel, i, j);
        }
    }
    return filtered_img;
}

/*** 
void normalize_hist(vector<int>& hist){
    float sum = 0;
    for (int i = 0; i < hist.size(); i++){
        sum += hist[i];
    }

    for (int i = 0; i < hist.size(); i++){
        hist[i] /= sum;
    }
}
    **/