#include <opencv2/opencv.hpp>
#include <iostream>
using namespace std;
using namespace cv;

/** 
float* img_means(Mat image){
    float means[3];

    float sums[3] = {0,0,0};
    for (int i = 0; i < image.rows; ++i){
        Vec3f* ptr = image.at<uchar>(i);
        for (int j = 0; j < image.cols; ++j){
            sums[0] += ptr[j][0];
            sums[1] += ptr[j][1];
            sums[2] += ptr[j][2];
        }
    }

    float size = (float)(image.rows * image.cols);
    for (int i = 0; i < 3; ++i){
        means[i] = sums[i]/
    }
}
**/

float transform_pixel(float pixel, float mean_s, float mean_r, float dev_s, float dev_r){
    return (pixel - mean_s) * (dev_r/dev_s) + mean_r;
}

int main(int argc, char** argv){
    String img_path = argc > 1 ? argv[1] : "image.png";
    String ref_path = argc > 2 ? argv[2] : "referencia.png";
    Mat img8 = imread(img_path, IMREAD_COLOR);
    Mat ref = imread(ref_path, IMREAD_COLOR);
    if (img8.empty() || ref.empty()){
        cerr << "No se pudieron cargar las imagenes" << endl;
        return 1;
    }

    Mat img;
    img8.convertTo(img, CV_32FC3);

    Scalar mean_s, mean_r, dev_s, dev_r;
    
    meanStdDev(img, mean_s, dev_s, cv::noArray());
    meanStdDev(ref, mean_r, dev_r, cv::noArray());

    for (int i = 0; i < img.rows; ++i){
        Vec3f* ptr = img.ptr<Vec3f>(i);
        for (int j = 0; j < img.cols; ++j){
            for (int k = 0; k < 3; ++k){
                ptr[j][k] = transform_pixel(
                    ptr[j][k],
                    (float)mean_s[k],
                    (float)mean_r[k],
                    (float)dev_s[k],
                    (float)dev_r[k]
                ) ;
            }
        }
    }
    
    const int MAX_SIDE = 800;
    double scale = (double)MAX_SIDE / max(img.rows, img.cols);
    if (scale < 1.0) resize(img, img, Size(), scale, scale, INTER_AREA);
    
    Mat out;
    img.convertTo(out, CV_8UC3);
    imshow("Imagen final", out);
    waitKey(0);
    destroyAllWindows();
}