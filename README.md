# MSFaceDetector

MSFaceDetector is a small Windows C++ console application that detects faces in webcam frames or in raw RGB images received through a local TCP socket. It uses OpenCV 2.4.7 Haar cascades, a pthreads-win32 worker thread for the socket server and returns detected face rectangles as JSON through simple text commands.

> **This project is shared ONLY for educational purposes. Its use, direct or derived, for professional or economic purposes is not permitted.**

For security reasons, some parts of the project may have been edited or removed. Machine-specific build paths, external contact emails and debug paths embedded in binaries were replaced with `XXX-XXX-XXX` placeholders; set your own local OpenCV paths before rebuilding.

## Requirements / How to run

- OS: Windows.
- Toolchain: Visual Studio Express 2012 for Windows Desktop (MSVC `v110`), Win32 (`Release|Win32`).
- Languages and libraries: C++ (MSVC), OpenCV 2.4.7 (`core`, `imgproc`, `highgui`, `objdetect`), pthreads-win32, clsocket and getopt_pp. Bundled DLLs/libs are in `Release/`, `MSFaceDetector/pthread_win32/` and `MSFaceDetector/clsocket/`.
- Build: open `MSFaceDetector.sln`, select `Release|Win32`, replace the two anonymized OpenCV include/library paths in `MSFaceDetector/MSFaceDetector.vcxproj` with your local OpenCV 2.4.7 installation, then build.
- Run: keep `haarcascade_frontalface_default.xml` next to the executable and run `Release\Launch_Face_Detector.bat` for image-input mode (`-c -1`) or `Release\MSFaceDetector.exe -c 0` for webcam mode. Use `-?` / `--help` to list all options.
- Socket mode: the server listens on `127.0.0.1:6789` and accepts `list`, `reset`, `setw`, `seth`, `getw`, `geth` and `image`.
- Third-party components retain their original credits; their contact details were anonymized. The repository license is CC-BY-NC-4.0 (see `LICENSE`).

## DISCLAIMER

The software is provided "as is", without warranty of any kind. No liability is accepted for errors, data loss or damages resulting from its use.

> **AI training**: the use of the content of this repository (code, assets, documentation) to train or fine-tune machine learning models or AI systems is expressly **not permitted**. All of the repository is licensed under CC-BY-NC-4.0 (see the `LICENSE` file).

---

# MSFaceDetector

MSFaceDetector es una pequeña aplicación de consola en C++ para Windows que detecta rostros en imágenes de webcam o en imágenes RGB crudas recibidas por un socket TCP local. Utiliza cascadas Haar de OpenCV 2.4.7, un hilo de pthreads-win32 para el servidor de sockets y devuelve los rectángulos detectados como JSON mediante comandos de texto sencillos.

> **Este proyecto se comparte SOLO con valor educativo. No está permitido su uso (directo o derivado) para fines profesionales o económicos.**

Por motivos de seguridad, es posible que algunas partes del proyecto se encuentren editadas o eliminadas. Las rutas de compilación específicas de la máquina, los correos de contacto externos y las rutas de depuración incrustadas en binarios se sustituyeron por marcadores `XXX-XXX-XXX`; configura tus propias rutas de OpenCV antes de recompilar.

## Requisitos / Cómo ejecutar

- Sistema operativo: Windows.
- Herramientas: Visual Studio Express 2012 for Windows Desktop (MSVC `v110`), Win32 (`Release|Win32`).
- Lenguajes y librerías: C++ (MSVC), OpenCV 2.4.7 (`core`, `imgproc`, `highgui`, `objdetect`), pthreads-win32, clsocket y getopt_pp. Los DLL/lib incluidos están en `Release/`, `MSFaceDetector/pthread_win32/` y `MSFaceDetector/clsocket/`.
- Compilación: abre `MSFaceDetector.sln`, selecciona `Release|Win32`, sustituye las dos rutas de OpenCV anonimizadas en `MSFaceDetector/MSFaceDetector.vcxproj` por las de tu instalación local de OpenCV 2.4.7 y compila.
- Ejecución: mantén `haarcascade_frontalface_default.xml` junto al ejecutable y ejecuta `Release\Launch_Face_Detector.bat` para el modo de imagen (`-c -1`) o `Release\MSFaceDetector.exe -c 0` para la webcam. Usa `-?` / `--help` para ver todas las opciones.
- Modo socket: el servidor escucha en `127.0.0.1:6789` y acepta `list`, `reset`, `setw`, `seth`, `getw`, `geth` e `image`.
- Los componentes de terceros conservan sus créditos originales; sus datos de contacto se anonimizaron. La licencia del repositorio es CC-BY-NC-4.0 (ver `LICENSE`).

## AVISO

El software se proporciona «tal cual», sin ningún tipo de garantía. No se acepta responsabilidad por errores, pérdida de datos ni daños derivados de su uso.

> **Entrenamiento de IA**: no se permite expresamente el uso del contenido de este repositorio (código, recursos, documentación) para entrenar o ajustar (*fine-tune*) modelos de aprendizaje automático o sistemas de IA. Todo el repositorio se publica con licencia CC-BY-NC-4.0 (ver el archivo `LICENSE`).
