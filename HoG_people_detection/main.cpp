#include <opencv2/opencv.hpp>
#include <iostream>
using namespace std;
using namespace cv;

int search_radius = 64;
Scalar green(0, 255, 0);
/** 
int main(){
    cv::HOGDescriptor hog; //Crea el objeto que calcula las caracteristicas de hog 
    hog.setSVMDetector( // Carga los coeficientes del SVM entrenado a hog
        cv::HOGDescriptor::getDefaultPeopleDetector()
    ); 
    VideoCapture camera(0);

    if (!camera.isOpened()) {
        cout << "Error abriendo la camara" << endl;
        return 1;
    }

    vector<Rect> found_locations;
    Mat frame, gray_frame;

    while (true) {
        if (!camera.read(frame) || frame.empty()) {
            cout << "Error leyendo frame" << endl;
            break;
        }

        hog.detectMultiScale(frame, found_locations);

        for(Rect& location: found_locations){
            rectangle(frame, location, Scalar(0,255,0), 2);
        }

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
**/

bool follow_person(Rect& region, Mat& frame, HOGDescriptor& hog){
    Rect search_area(region.x - search_radius, region.y - search_radius,
                        region.width + 2*search_radius, region.height + 2*search_radius);
    search_area &= Rect(0, 0, frame.cols, frame.rows);
    if (search_area.width < hog.winSize.width || search_area.height < hog.winSize.height) {
        return false;
    }
    vector<Rect> new_reg;
    hog.detectMultiScale(frame(search_area), new_reg);
    if (!new_reg.empty()) {
        region = new_reg[0] + search_area.tl();
        return true;
    };
    return false;
}

// person esta en coordenadas de small (frame a la mitad), se escala x2 para dibujar en frame
void show_person(Mat& frame, const Rect& person){
    Rect size_back(person.x * 2, person.y * 2,
                   person.width * 2, person.height * 2);
    rectangle(frame, size_back, green, 2);
    putText(frame, "Siguiendo a persona",
            Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.6, green, 2);
}

int main(){
    cv::HOGDescriptor hog; //Crea el objeto que calcula las caracteristicas de hog 
    hog.setSVMDetector( // Carga los coeficientes del SVM entrenado a hog
        cv::HOGDescriptor::getDefaultPeopleDetector()
    );

    VideoCapture camera(0);

    if (!camera.isOpened()) {
        cout << "Error abriendo la camara" << endl;
        return 1;
    }

    vector<Rect> found_locations;
    Mat frame, small;
    bool is_following = false;
    Rect person;

    while (true) {
        if (!camera.read(frame)){
            cout << "Error leeyendo frame" << endl;
            return 1;
        }
        
        pyrDown(frame, small);

        if (!is_following){
            hog.detectMultiScale(small, found_locations);
            if (!found_locations.empty()){
                is_following = true;
                person = found_locations[found_locations.size()-1]; // Por el orden de busqueda de HOG, la última persona es la más cercana a la camara
                show_person(frame, person);
            } else {
                putText(frame, "Persona no encontrada",
                        Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 255), 2);
            }
        } else {
            bool found = follow_person(person, small, hog);
            if (found){
                show_person(frame, person);
            } else {
                is_following = false;
                putText(frame, "Persona no encontrada",
                        Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 255), 2);
            }
        }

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