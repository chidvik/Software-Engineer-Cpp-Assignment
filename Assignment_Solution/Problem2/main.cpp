#include "../Common/MyCanvas.h"
int main(int argc, char** argv) { glutInit(&argc, argv); MyCanvas* canvas = new MyCanvas(MyCanvas::FitShapes); canvas->create(600, 600, "Problem 2 - Best Fit Circle and Ellipse"); glutMainLoop(); return 0; }
