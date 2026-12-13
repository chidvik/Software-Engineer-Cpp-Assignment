#include "MyCanvas.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <limits>

namespace {
    const double Pi = 3.14159265358979323846;
    const GLubyte Gray = 128;
    const GLubyte Blue = 35;
    const GLubyte Red = 210;
}

MyCanvas::MyCanvas(Mode mode)
    : _mode(mode), _dragging(false), _hasCircle(false), _circleRadius(0.0),
      _selected(GridSize * GridSize, false), _showFit(false), _fitValid(false),
      _fitCenter{0.0, 0.0}, _ellipseCenter{0.0, 0.0}, _fitRadius(0.0), _ellipseA(0.0), _ellipseB(0.0), _ellipseAngle(0.0)
{
}

MyCanvas::~MyCanvas() {}

MyCanvas::Point MyCanvas::gridPoint(int column, int row) const
{
    const double usableWidth = (_width > 2 * Margin) ? (_width - 2.0 * Margin) : 1.0;
    const double usableHeight = (_height > 2 * Margin) ? (_height - 2.0 * Margin) : 1.0;
    const double dx = usableWidth / (GridSize - 1);
    const double dy = usableHeight / (GridSize - 1);
    Point p = { Margin + column * dx, Margin + row * dy };
    return p;
}

bool MyCanvas::pixelToGrid(int x, int y, int& column, int& row) const
{
    const double usableWidth = (_width > 2 * Margin) ? (_width - 2.0 * Margin) : 1.0;
    const double usableHeight = (_height > 2 * Margin) ? (_height - 2.0 * Margin) : 1.0;
    const double dx = usableWidth / (GridSize - 1);
    const double dy = usableHeight / (GridSize - 1);
    const double gx = (x - Margin) / dx;
    const double gy = (y - Margin) / dy;
    if (gx < -0.5 || gy < -0.5 || gx > GridSize - 0.5 || gy > GridSize - 0.5) return false;
    column = static_cast<int>(std::floor(gx + 0.5));
    row = static_cast<int>(std::floor(gy + 0.5));
    column = std::max(0, std::min(GridSize - 1, column));
    row = std::max(0, std::min(GridSize - 1, row));
    return true;
}

void MyCanvas::reset()
{
    std::fill(_selected.begin(), _selected.end(), false);
    _dragging = false;
    _hasCircle = false;
    _showFit = false;
    _fitValid = false;
}

void MyCanvas::calculateRasterizedCircle()
{
    std::fill(_selected.begin(), _selected.end(), false);
    // A grid point represents its rectangular Voronoi cell. Select it exactly when
    // the continuous circle intersects that cell (not merely when a point is close).
    const double usableWidth = (_width > 2 * Margin) ? (_width - 2.0 * Margin) : 1.0;
    const double usableHeight = (_height > 2 * Margin) ? (_height - 2.0 * Margin) : 1.0;
    const double dx = usableWidth / (GridSize - 1);
    const double dy = usableHeight / (GridSize - 1);
    double inner = std::numeric_limits<double>::max();
    double outer = 0.0;
    bool any = false;
    for (int row = 0; row < GridSize; ++row) {
        for (int col = 0; col < GridSize; ++col) {
            Point p = gridPoint(col, row);
            const double left = p.x - (col == 0 ? dx * 0.5 : dx * 0.5);
            const double right = p.x + dx * 0.5;
            const double top = p.y - dy * 0.5;
            const double bottom = p.y + dy * 0.5;
            const double qx = std::max(left, std::min(_circleCenter.x, right));
            const double qy = std::max(top, std::min(_circleCenter.y, bottom));
            const double minDistance = std::sqrt((qx-_circleCenter.x)*(qx-_circleCenter.x) + (qy-_circleCenter.y)*(qy-_circleCenter.y));
            double maxDistance = 0.0;
            const double corners[4][2] = {{left,top},{left,bottom},{right,top},{right,bottom}};
            for (int k=0;k<4;++k) {
                const double ex=corners[k][0]-_circleCenter.x, ey=corners[k][1]-_circleCenter.y;
                maxDistance=std::max(maxDistance,std::sqrt(ex*ex+ey*ey));
            }
            if (_circleRadius >= minDistance && _circleRadius <= maxDistance) {
                _selected[row * GridSize + col] = true;
                const double d = std::sqrt((p.x-_circleCenter.x)*(p.x-_circleCenter.x) + (p.y-_circleCenter.y)*(p.y-_circleCenter.y));
                inner = std::min(inner, d);
                outer = std::max(outer, d);
                any = true;
            }
        }
    }
    _fitValid = any;
    if (any) { _fitCenter = _circleCenter; _fitRadius = (inner + outer) * 0.5; _ellipseA = outer; _ellipseB = inner; }
}

bool MyCanvas::solveLinearSystem(double matrix[5][6], int n, double* solution) const
{
    for (int col=0; col<n; ++col) {
        int pivot=col;
        for (int row=col+1; row<n; ++row)
            if (std::fabs(matrix[row][col]) > std::fabs(matrix[pivot][col])) pivot=row;
        if (std::fabs(matrix[pivot][col]) < 1e-10) return false;
        if (pivot != col) for (int j=col; j<=n; ++j) std::swap(matrix[pivot][j], matrix[col][j]);
        const double divisor=matrix[col][col];
        for (int j=col; j<=n; ++j) matrix[col][j] /= divisor;
        for (int row=0; row<n; ++row) if (row != col) {
            const double factor=matrix[row][col];
            for (int j=col; j<=n; ++j) matrix[row][j] -= factor*matrix[col][j];
        }
    }
    for (int i=0;i<n;++i) solution[i]=matrix[i][n];
    return true;
}

bool MyCanvas::fitCircle(const std::vector<Point>& points, Point& center, double& radius) const
{
    if (points.size() < 3) return false;
    double mx=0.0,my=0.0;
    for (size_t i=0;i<points.size();++i) { mx+=points[i].x; my+=points[i].y; }
    mx/=points.size(); my/=points.size();
    // Solve u^2+v^2 + A*u + B*v + C = 0 in centroid-relative coordinates.
    double m[5][6] = {{0}};
    for (size_t i=0;i<points.size();++i) {
        const double u=points[i].x-mx, v=points[i].y-my, z=-(u*u+v*v);
        const double f[3]={u,v,1.0};
        for (int r=0;r<3;++r) { for (int c=0;c<3;++c) m[r][c]+=f[r]*f[c]; m[r][3]+=f[r]*z; }
    }
    double sol[5]={0};
    if (!solveLinearSystem(m,3,sol)) return false;
    const double ox=-sol[0]*0.5, oy=-sol[1]*0.5;
    const double r2=ox*ox+oy*oy-sol[2];
    if (r2 <= 1e-8) return false;
    center.x=mx+ox; center.y=my+oy; radius=std::sqrt(r2);
    return true;
}

bool MyCanvas::fitEllipseMoments(const std::vector<Point>& points, Point& center,
                                 double& semiMajor, double& semiMinor, double& angle) const
{
    if (points.size() < 5) return false;
    center.x=center.y=0.0;
    for (size_t i=0;i<points.size();++i) { center.x+=points[i].x; center.y+=points[i].y; }
    center.x/=points.size(); center.y/=points.size();
    double xx=0.0, yy=0.0, xy=0.0;
    for (size_t i=0;i<points.size();++i) {
        const double x=points[i].x-center.x, y=points[i].y-center.y;
        xx+=x*x; yy+=y*y; xy+=x*y;
    }
    xx/=points.size(); yy/=points.size(); xy/=points.size();
    const double trace=xx+yy;
    const double disc=std::sqrt(std::max(0.0,(xx-yy)*(xx-yy)+4.0*xy*xy));
    const double lambda1=(trace+disc)*0.5, lambda2=(trace-disc)*0.5;
    if (lambda2 <= 1e-8) return false;
    // Moment-matched ellipse: its covariance equals that of the selected point cloud.
    semiMajor=2.0*std::sqrt(lambda1);
    semiMinor=2.0*std::sqrt(lambda2);
    angle=0.5*std::atan2(2.0*xy,xx-yy);
    return true;
}

void MyCanvas::calculateBestFit()
{
    std::vector<Point> points;
    for (int row=0;row<GridSize;++row) for (int col=0;col<GridSize;++col)
        if (_selected[row*GridSize+col]) points.push_back(gridPoint(col,row));
    _fitValid=fitCircle(points,_fitCenter,_fitRadius);
    _ellipseA=0.0; _ellipseB=0.0; _ellipseAngle=0.0;
    fitEllipseMoments(points,_ellipseCenter,_ellipseA,_ellipseB,_ellipseAngle);
    _showFit=true;
}

void MyCanvas::drawGrid()
{
    for (int row=0;row<GridSize;++row) for (int col=0;col<GridSize;++col) {
        Point p=gridPoint(col,row);
        const bool selected=_selected[row*GridSize+col];
        drawPoint(static_cast<GLint>(p.x),static_cast<GLint>(p.y), selected?Blue:Gray, selected?Blue:Gray, selected?255:Gray);
    }
}

void MyCanvas::drawEllipse(Point center,double a,double b,double angle,GLubyte red,GLubyte green,GLubyte blue)
{
    if (a<=0.0 || b<=0.0) return;
    glColor3ub(red,green,blue);
    glBegin(GL_LINE_LOOP);
    for (int i=0;i<120;++i) {
        const double t=2.0*Pi*i/120.0;
        const double x=a*std::cos(t), y=b*std::sin(t);
        const double px=center.x+x*std::cos(angle)-y*std::sin(angle);
        const double py=center.y+x*std::sin(angle)+y*std::cos(angle);
        glVertex2f(static_cast<GLfloat>(px+0.5),static_cast<GLfloat>(_height-py+0.5));
    }
    glEnd();
}

void MyCanvas::display()
{
    clear();
    drawGrid();
    if (_mode==RasterizeCircle && (_dragging || _hasCircle)) {
        glLineWidth(3.0f);
        drawCircle(static_cast<GLint>(_circleCenter.x),static_cast<GLint>(_circleCenter.y),
                   static_cast<GLuint>(std::max(0.0,_circleRadius)),0,70,220);
        if (_hasCircle && _fitValid) {
            glLineWidth(1.2f);
            drawCircle(static_cast<GLint>(_circleCenter.x),static_cast<GLint>(_circleCenter.y),
                       static_cast<GLuint>(std::max(0.0,_ellipseB)),Red,0,0);
            drawCircle(static_cast<GLint>(_circleCenter.x),static_cast<GLint>(_circleCenter.y),
                       static_cast<GLuint>(std::max(0.0,_ellipseA)),Red,0,0);
        }
    }
    if (_mode==FitShapes && _showFit && _fitValid) {
        glLineWidth(2.0f);
        drawCircle(static_cast<GLint>(_fitCenter.x),static_cast<GLint>(_fitCenter.y),
                   static_cast<GLuint>(_fitRadius),0,70,220);
        drawEllipse(_ellipseCenter,_ellipseA,_ellipseB,_ellipseAngle,210,30,30);
    }
    glLineWidth(1.0f);
    swapBuffers();
}

void MyCanvas::onMouseButton(int button,int state,int x,int y)
{
    if (button!=GLUT_LEFT_BUTTON) return;
    if (_mode==RasterizeCircle) {
        if (state==GLUT_DOWN) {
            reset(); _dragging=true; _circleCenter.x=x; _circleCenter.y=y; _circleRadius=0.0;
        } else if (_dragging) {
            _dragging=false; _hasCircle=true;
            const double dx=x-_circleCenter.x, dy=y-_circleCenter.y;
            _circleRadius=std::sqrt(dx*dx+dy*dy);
            calculateRasterizedCircle();
        }
    } else if (state==GLUT_DOWN) {
        int col=0,row=0;
        if (pixelToGrid(x,y,col,row)) {
            const int index=row*GridSize+col;
            _selected[index]=!_selected[index];
            _showFit=false;
        }
    }
    refresh();
}

void MyCanvas::onMouseMove(int x,int y)
{
    if (_mode==RasterizeCircle && _dragging) {
        const double dx=x-_circleCenter.x, dy=y-_circleCenter.y;
        _circleRadius=std::sqrt(dx*dx+dy*dy);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key,int,int)
{
    if (key==27) std::exit(0);
    if (_mode==FitShapes) {
        if (key=='g' || key=='G') calculateBestFit();
        else if (key=='c' || key=='C') reset();
    } else if (key=='c' || key=='C') reset();
    refresh();
}
