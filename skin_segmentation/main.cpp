#include <iostream>
#include <opencv2/opencv.hpp>

using namespace std;
using namespace cv;

Mat skin_mask(Mat& img){
    Mat skin = Mat::zeros(img.rows, img.cols, CV_8UC1);

    vector<Mat> bgr_channels;
    split(img, bgr_channels);
    Mat b_channel = bgr_channels[0];
    Mat g_channel = bgr_channels[1];
    Mat r_channel = bgr_channels[2];


    Mat hsv_img;
    vector<Mat> hsv_channels;
    cvtColor(img, hsv_img, COLOR_BGR2HSV);
    split(hsv_img, hsv_channels);
    Mat h_channel = hsv_channels[0];
    Mat s_channel = hsv_channels[1];
    Mat v_channel = hsv_channels[2];

    /*
    Mat ycrcb_img;
    vector<Mat> ycrcb_channels;
    cvtColor(img, ycrcb_img, COLOR_BGR2YCrCb);
    split(ycrcb_img, ycrcb_channels);
    Mat y_channel = ycrcb_channels[0];
    Mat cr_channel = ycrcb_channels[1];
    Mat cb_channel = ycrcb_channels[2];
    */

    for (int i = 0; i < img.rows; i++){
        for (int j = 0; j < img.cols; j++){
            int r = r_channel.at<uchar>(i,j);
            int g = g_channel.at<uchar>(i,j);
            int b = b_channel.at<uchar>(i,j);

            // OpenCV 8-bit HSV: H in [0,180] (degrees/2), S and V in [0,255]
            float h = h_channel.at<uchar>(i,j) * 2.0f;
            float s = s_channel.at<uchar>(i,j) / 255.0f;
            float v = v_channel.at<uchar>(i,j) / 255.0f;

            if (
                0 <= h && h <= 50.0 &&
                0.23 <= s && s <= 0.68 &&
                r > 95 &&
                g > 40 &&
                b > 20 &&
                r > g &&
                r > b &&
                abs(r-g) > 15 
                // && a > 15
            ) {
                skin.at<uchar>(i,j) = 255;
            }
        }
    }

    return skin;
}

void pseudo_color(Mat& img, Mat& skin){
    for (int i = 0; i < img.rows; i++){
        Vec3b* ptr_img = img.ptr<Vec3b>(i);
        uchar* ptr_mask = skin.ptr<uchar>(i);
        for (int j = 0; j < img.cols; j++){
            if (ptr_mask[j] == 255) {
                ptr_img[j][0] = 255;
                ptr_img[j][1] = 200;
                ptr_img[j][2] = 0;
            }
        }
    }
}

int main(){
    VideoCapture camera(0);

    if (!camera.isOpened()) {
        cout << "Error abriendo la camara" << endl;
        return 1;
    }

    Mat frame;

    while (true) {
        if (!camera.read(frame)){
            cout << "Error leeyendo frame" << endl;
            return 1;
        }

        Mat skin = skin_mask(frame);
        pseudo_color(frame, skin);

        imshow("Webcam", frame);

        int key = waitKey(1);
        // ESC o la X de la ventana terminan el programa
        if (key == 27 || getWindowProperty("Webcam", WND_PROP_VISIBLE) < 1) {
             break;
        }
    }

    camera.release();
    destroyAllWindows();
    return 0;
}