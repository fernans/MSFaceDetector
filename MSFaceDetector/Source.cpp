#include "pthread.h"
#include "clsocket/PassiveSocket.h"
#define MAX_PACKET 4096 

#include <windows.h>

#include <iostream>
#include <conio.h>
#include <time.h>

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/objdetect/objdetect.hpp>

#include "getoptpp/getopt_pp.h"
#include "FaceData.h"



using namespace std;
using namespace GetOpt;

#define NUM_FACES	4

//------------------------------------------------------------
	// configurable parameters
	bool showHelp=false;
	bool verbose=true;
	int camId;
	int numNeigh;
	double cw;
	double ch;
	double scaleFactor;
    double invScaleFactor;
    double scaleStep;
	int crop_left,crop_top,crop_bottom,crop_right;
    float fps=0;
	// operation variables
	cv::VideoCapture capWebcam;
	cv::CascadeClassifier faceDetector;
	//  image buffers
	cv::Mat matOriginal;
    cv::Mat matProcessed;
	std::vector<cv::Rect> faces;
	std::vector<cv::Rect>::iterator facesItr;
	clock_t t;
	// face array
	FaceData estables[NUM_FACES];
	FaceData candidatos[NUM_FACES][NUM_FACES];
	FaceData estableI;
	FaceData candidatoIN;
	int numActiveFaces=0;
	// mutex
	pthread_mutex_t	mutex = PTHREAD_MUTEX_INITIALIZER;

//------------------------------------------------------------

void detectFaces();
void *server(void *param);


int main(int argc, char *argv[]) {
	cout << "::::: MSFaceDetector :::::" << endl;

	// Parse command-line arguments
	GetOpt_pp ops(argc, argv);
	ops >> OptionPresent('?',"help", showHelp);
	ops >> Option('c', "camera", camId, 0); 
	ops >> Option('w', "width", cw, 640.0); 
	ops >> Option('h', "height", ch, 480.0); 
	ops >> Option('d', "divide", scaleFactor, 2.0); 
	ops >> Option('s', "step", scaleStep, 1.1); 
	ops >> Option('n', "neigh", numNeigh, 4);
	ops >> Option('l', "left", crop_left, 0); 
	ops >> Option('t', "top", crop_top, 0); 
	ops >> Option('r', "right", crop_right, 0); 
	ops >> Option('b', "bottom", crop_bottom, 0); 
	ops >> OptionPresent('m', "mute", verbose);
	verbose=!verbose;
	if (showHelp) {
		cout << endl;
		cout << "Parameters:" << endl;
		cout << "  -camera, -c    = camera Id (default=0)"<<endl;
		cout << "  -top, -t       = pixels to crop the input image from top" << endl;
		cout << "                      (default=0 means get all pixels from top border)" << endl;
		cout << "  -left, -l      = pixels to crop the input image from left" << endl;
		cout << "                      (default=0 means get all pixels from left border)" << endl;
		cout << "  -right, -r     = pixels to crop the input image from right" << endl;
		cout << "                      (default=0 means get all pixels to the right border)" << endl;
		cout << "  -bottom, -b    = pixels to crop the input image from bottom" << endl;
		cout << "                      (default=0 means get all pixels to the bottom border)" << endl;
		cout << "  -divide, -d    = input image scale down factor" << endl;
		cout << "                      (default=2 means scale to 50% to analyze)" << endl;
		cout << "  -step, -s      = analyze image scale up factor, for each size face search" << endl;
		cout << "                      (default=1.1 means scales up 110% each step)" << endl;
		cout << "  -neigh, -n     = num overlaping neighbs needed to be set as a 'face'" << endl;
		cout << "                      (default=4 means needs 4 overlaped candidates be a face)" << endl;
		cout << "  -mute, -m      = mute output. (do not open image windows & do not write on console)" << endl;
		cout << endl << "-----------------------" << endl;

		return 0;
	}
	// prints all parameters
	cout << "Current Parameters:" << endl;
	cout << "  camera: " << camId << endl;
	cout << "  divide: " << scaleFactor << ",  step: " << scaleStep << " ,  neigh: " << numNeigh << endl;
	cout << "  top: " << crop_right << ",   ";
	cout << "  left: " << crop_left << ",   ";
	cout << "  right: " << crop_right << ",   ";
	cout << "  bottom: " << crop_right << endl;
	cout << "-----------------------" << endl;

	if (scaleFactor<1) scaleFactor=1;
	if (scaleStep<1.1) scaleStep=1.1;
	invScaleFactor=1.0/scaleFactor;

	cout << "Init..." << endl;

	if (camId!=-1) { // live-cam
		capWebcam.open(camId);
		if (capWebcam.isOpened() == false) {
			std::cout << "error: can not acces camera" << std::endl;
			return -1;
		}
		std::cout << "got camera" << std::endl;

		cout << "setting camera resolution...  : " << cw << "x" << ch << endl;
		capWebcam.set(CV_CAP_PROP_FRAME_WIDTH, cw);
		capWebcam.set(CV_CAP_PROP_FRAME_HEIGHT, ch);
		cw=capWebcam.get(CV_CAP_PROP_FRAME_WIDTH);
		ch=capWebcam.get(CV_CAP_PROP_FRAME_HEIGHT);
		cout << "accepted camera resolution is : " << cw << "x" << ch << endl;
	}

	std::cout << "loading faceDetector..." << std::endl;
    faceDetector.load("haarcascade_frontalface_default.xml");
	std::cout << "got faceDetector" << std::endl;

	std::cout << "Starting new thread (server)..." << endl;
	// create new thread
	pthread_t threadId;
	pthread_create(&threadId, 0, server, NULL);

	Sleep(500);
	std::cout << endl << "Ready to start in 3 seconds..." << endl;
	Sleep(2000);
	cout << "START:" << endl;

	cv::namedWindow("original");
	cv::namedWindow("processed");

	while (!_kbhit())
	{

		if (camId!=-1) { // live-cam
			capWebcam.read(matOriginal);
			detectFaces();
		}
		if (verbose) { 
			//cout << "--------------------------" << endl;
			pthread_mutex_lock(&mutex);
				if (matOriginal.empty()!=true) cv::imshow("original",matOriginal);
				if (matProcessed.empty()!=true) cv::imshow("processed",matProcessed);
			pthread_mutex_unlock(&mutex);
			cv::waitKey(1); // allow to update image on windows
		}

	}
	pthread_mutex_destroy(&mutex);
	cout << "Ended." << endl;

	return 0;
};

void detectFaces() {
		if (matOriginal.empty() != true) {
			// got frame

			pthread_mutex_lock(&mutex);
				cv::cvtColor( matOriginal, matProcessed, CV_BGR2GRAY );
			pthread_mutex_unlock(&mutex);

			int roil=(int)crop_left; if (roil>cw) roil=(int)(cw-1); // left
			int roit=(int)crop_top; if (roit>ch) roit=(int)(ch-1);  // top
			int roiw=(int)(cw-roil-crop_right); if (roiw<0) roiw=1; // with
			int roih=(int)(ch-roit-crop_bottom); if (roih<0) roih=1; // height

			cv::Rect myROI(roil, roit, roiw, roih);
			matProcessed=matProcessed(myROI);

			// if no pixels after (next) scale... go out
			if ((int)(matProcessed.cols*invScaleFactor)==0 || (int)(matProcessed.rows*invScaleFactor)==0) return;

			cv::resize(matProcessed, matProcessed, cv::Size((int)(matProcessed.cols*invScaleFactor), (int)(matProcessed.rows*invScaleFactor)));
			cv::equalizeHist( matProcessed, matProcessed );

			//-- Detect faces
			t=clock();
			faceDetector.detectMultiScale(matProcessed, faces, scaleStep, numNeigh, 0|CV_HAAR_SCALE_IMAGE, cv::Size(2, 2) );
			t=clock()-t;
			if (verbose) cout << "Time Analisis: " << (1000.0*(float)t/CLOCKS_PER_SEC) << "ms. (" << (1.0/((float)t/CLOCKS_PER_SEC)) << "fps)" << endl;

			// Correlacion de Caras antiguas->nuevas
			// poner a -1 (infinito) las distancias
			for (int i=0;i<NUM_FACES;i++) for (int j=0;j<NUM_FACES;j++) candidatos[i][j].reset();
			// calcular distancia entre nuevas y estables
			int candidatoId;
			for (facesItr=faces.begin(),candidatoId=0; facesItr!=faces.end(); facesItr++,candidatoId++) {
				//cout << "detected" << endl;
				for (int i=0;i<NUM_FACES;i++) {
					estableI=estables[i];
					FaceData actual;
					actual.id=candidatoId;
					actual.pos=(*facesItr);
					int dx=estableI.pos.x-actual.pos.x; dx=dx*dx;
					int dy=estableI.pos.y-actual.pos.y; dy=dy*dy;
					int dw=estableI.pos.width-actual.pos.width; dw=dw*dw;
					//int dh=estableI.pos.height-actual.pos.height; dh=dh*dh;
					actual.distance=dx+dy+dw; //+dh;
					//cout << "   to estable[" << i << "]  :: " << actual.distance << endl;
					// almacenar los NUM_FACES mejores
					int candidatoScorePos=0; // mejor
					do {
						if (actual.distance<candidatos[i][candidatoScorePos].distance) {
							//cout << "       best" << endl;
							// desplazar mejor anteriores
							for (int ca=candidatoScorePos;(ca+1)<NUM_FACES;ca++) candidatos[i][ca+1]=candidatos[i][ca];
							candidatos[i][candidatoScorePos]=actual; // almacenar el mejor
							candidatoScorePos=NUM_FACES+1; // forzar continuar
						} else candidatoScorePos++;
					} while (candidatoScorePos<NUM_FACES);
				}
			}

			// eliminar estables (para recicbir "posibles" nuevas posiciones)
			for (int i=0;i<NUM_FACES;i++) estables[i].reset();
			numActiveFaces=0;

			// buscar coincidencias
			int estableId;
			for (int intentos=0;intentos<NUM_FACES;intentos++) { // intentar hacer NUM_FACES asignaciones (buscar para todos los estables)
				// buscar mejor (coincidencia estable<->candidato)
				estableId=-1;
				FaceData mejor;
				for (int i=0;i<NUM_FACES;i++) { // estable
					for (int j=0;j<NUM_FACES;j++) { // candidato
						if (candidatos[i][j].distance<mejor.distance) {
							mejor=candidatos[i][j];
							estableId=i;
						}
					}
				}
				if (estableId!=-1) { // encontrada (mejor) coincidencia estable<->candidato
					estables[estableId]=mejor;
					numActiveFaces++;
					//cout << "Asignado: " << estableId << " (candidato: " << mejor.id << ")" << endl;
					// eliminar al resto (de los estables==estableId) (de los candidatos==mejor.id)
					for (int i=0;i<NUM_FACES;i++) { // estables
						for (int j=0;j<NUM_FACES;j++) { // candidato
							if (i==estableId || candidatos[i][j].id==mejor.id) candidatos[i][j].reset();
						}
					}
				} // asignacion
			} // intentos

			// dibujar circulos a estables
			if (verbose)  {
				FaceData actual;
				for (int i=0; i<NUM_FACES;i++) {
					actual=estables[i];
					if (actual.id!=-1) {
						cv::Point center((int)(actual.pos.x + actual.pos.width*0.5),(int)(actual.pos.y + actual.pos.height*0.5) );
						cv::ellipse( matProcessed, center, cv::Size( (int)(actual.pos.width*0.5), (int)(actual.pos.height*0.5)), 0, 0, 360, cv::Scalar( (i+1)*64, 0, 0 ), 4, 8, 0 );
						cout << "CARA ID:" << i << "  en pos: " << actual.pos.x << ","<< actual.pos.y << endl;
					}
				}
			}
			//--------------------------------------
		} else {
			//cout << ":: NO FRAME ::" <<  endl;
		}
};


// --------------------------------------------------------------------------------------------------- SERVER --
void *server(void *param) {
	CPassiveSocket socket;
    CActiveSocket *pClient = NULL;
	std::string command;
	char lastChar;
	std::cout << "(server) Starting socket listener at 6789..." << endl;
	socket.Initialize();
    socket.Listen(NULL, 6789); // NULL=localhost [(const uint8 *)"127.0.0.1"]
	while(1) {
	// server tasks
		std::cout << "(server) Waiting for connection..." << endl;
		if ((pClient = socket.Accept()) != NULL)
		{
			cout <<"(server) Cliente Conectado!" << endl;
			while (pClient->Receive(1)>0) {
				//pClient->Send((const uint8 *)pClient->GetData(), pClient->GetBytesReceived());
				lastChar=(char)pClient->GetData()[0];
				if (lastChar!=13) command.push_back(lastChar);
				else {
					cout << "(server) RECEIVED: [" << command.c_str() << "]" << endl;
					if (command=="list") {
						FaceData actual;
						std::stringstream outputstr;
						bool firstFace=true;
						outputstr<<"{\"num\":"<<numActiveFaces<<", \"width\":"<<cw<<", \"height\":"<<ch<<",\"faces\":[";
						for (int i=0; i<NUM_FACES;i++) {
							actual=estables[i];
							if (actual.id!=-1) {
								if (!firstFace) outputstr<<",";
								outputstr<<"{\"id\":"<<i<<",\"x\":"<<(actual.pos.x*scaleFactor)+crop_left<<",\"y\":"<<(actual.pos.y*scaleFactor)+crop_top<<",\"width\":"<<actual.pos.width*scaleFactor<<",\"height\":"<<actual.pos.height*scaleFactor<<"}";
								firstFace=false;
							}
						}
						outputstr<<"]}\n";
						cout << "(server) => " << outputstr.str() << endl;
						pClient->Send((const uint8*)outputstr.str().c_str(),outputstr.str().length());
						//pClient->Send((const uint8*)'\n',1);
					} else if (command=="reset") {
						for (int i=0;i<NUM_FACES;i++) estables[i].reset();
						numActiveFaces=0;
						cout << "(server) => " << "reset old faces list" << endl;
					} else if (command=="setw") {
						command.clear();lastChar=0;
						while(lastChar!=13 && pClient->Receive(1)>0) {
							lastChar=(char)pClient->GetData()[0];
							if (lastChar!=13) command.push_back(lastChar);
						}
						cw=atoi(command.c_str());
						cout << "(server) => " << "set width to " << cw << endl;
					} else if (command=="seth") {
						command.clear();lastChar=0;
						while(lastChar!=13 && pClient->Receive(1)>0) {
							lastChar=(char)pClient->GetData()[0];
							if (lastChar!=13) command.push_back(lastChar);
						}
						ch=atoi(command.c_str());
						cout << "(server) => " << "set height to " << ch << endl;
					} else if (command=="getw") {
						std::stringstream outputstr;
						outputstr << cw << "\n";
						pClient->Send((const uint8*)outputstr.str().c_str(), outputstr.str().length());
					} else if (command=="geth") {
						std::stringstream outputstr;
						outputstr << ch << "\n";
						pClient->Send((const uint8*)outputstr.str().c_str(), outputstr.str().length());
					} else if (command=="image") {
						long numBytes=(long)(cw*ch*3);
						long received=0;
						int32 toRead=(int32)(cw*3);
						std::vector<uchar> img;
						img.reserve(img.size()+numBytes);
						cout << "(server) => " << "waiting for " << numBytes << " bytes..." << endl;
						while(numBytes>0 && (received=pClient->Receive(toRead))>0) { //numBytes
							numBytes-=received;
							if (numBytes<toRead) toRead=numBytes;
							//img.push_back(*pClient->GetData());
							img.insert(img.end(),pClient->GetData(),pClient->GetData()+pClient->GetBytesReceived());
							//cout << "received: " << received << " (pending: " << numBytes << ") (img: "<< img.size() <<")" << endl;
						}
						if (img.size()==(unsigned long)(cw*ch*3)) {
							//cout << "complete" << endl;
							cv::Mat tempImg(cv::Size((int)cw, (int)ch), CV_8UC3, img.data(), cv::Mat::AUTO_STEP);
							pthread_mutex_lock(&mutex);
								matOriginal=tempImg.clone();
							pthread_mutex_unlock(&mutex);
							cout << "(server) => " << "image loading completed " << endl;
							detectFaces();
							cout << "(server) => " << "auto-detected faces (" << numActiveFaces << ")" << endl;
						} else {
							cout << "(server) => " << "Incomplete image downloading [w"<<(cw*ch*3)<<"...r"<<img.size()<<"]" << endl;
						}
					} else {
						cout << "(server) => " << "Unknown command : ignored" << endl;
					}
					command.clear();
				}
			}
			// no receive... conexion lost.
			cout << "(server) Cliente DESconectado." << endl;
			delete pClient;
		} else break;
	// end---server tasks
	}
	socket.Close();
	return NULL;
};

