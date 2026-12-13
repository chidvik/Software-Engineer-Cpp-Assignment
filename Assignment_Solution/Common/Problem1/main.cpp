#include "../Common/MyCanvas.h"
int main(int argc, char** argv) { glutInit(&argc, argv); MyCanvas* canvas = new MyCanvas(MyCanvas::RasterizeCircle); canvas->create(600, 600, "Problem 1 - Circle Rasterization"); glutMainLoop(); return 0; }
