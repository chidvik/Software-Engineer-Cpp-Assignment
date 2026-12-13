#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include <vector>

class MyCanvas : public Canvas
{
public:
    enum Mode { RasterizeCircle, FitShapes };
    explicit MyCanvas(Mode mode);
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;

private:
    struct Point { double x, y; };
    static const int GridSize = 20;
    static const int Margin = 28;
    Mode _mode;
    bool _dragging;
    bool _hasCircle;
    Point _circleCenter;
    double _circleRadius;
    std::vector<bool> _selected;
    bool _showFit;
    bool _fitValid;
    Point _fitCenter;
    Point _ellipseCenter;
    double _fitRadius;
    double _ellipseA, _ellipseB, _ellipseAngle;

    Point gridPoint(int column, int row) const;
    bool pixelToGrid(int x, int y, int& column, int& row) const;
    void reset();
    void calculateRasterizedCircle();
    void calculateBestFit();
    bool fitCircle(const std::vector<Point>& points, Point& center, double& radius) const;
    bool fitEllipseMoments(const std::vector<Point>& points, Point& center,
                           double& semiMajor, double& semiMinor, double& angle) const;
    bool solveLinearSystem(double matrix[5][6], int n, double* solution) const;
    void drawGrid();
    void drawEllipse(Point center, double a, double b, double angle,
                     GLubyte red, GLubyte green, GLubyte blue);
};

#endif // MyCanvas_h
