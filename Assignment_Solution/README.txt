C++ SOFTWARE ENGINEER ASSIGNMENT - SOLUTION

CONTENTS
- Problem1/Assignment_Problem1.vcxproj: Problem 1 circle rasterizer
- Problem2/Assignment_Problem2.vcxproj: Problem 2 best-fit circle + extra-credit ellipse
- Common/: shared Canvas and MyCanvas implementation
- glut32.dll / glut32.lib / glut.h: dependencies supplied in the original skeleton

BUILD (Visual Studio 2013)
1. Open the desired .vcxproj file in Visual Studio 2013.
2. Select Win32 and Debug or Release.
3. Build and run. Keep glut32.dll beside the generated executable (copy it to the output folder if needed).

PROBLEM 1 CONTROLS
- Hold and drag the left mouse button to set circle center and radius.
- Release to rasterize. Blue points are grid cells intersected by the ideal circle.
- Blue thick outline: user circle. Red thin outlines: minimum and maximum radii of selected grid-point centers.
- Start another drag to clear the previous result.

PROBLEM 2 CONTROLS
- Left-click near a grid point to toggle it blue/gray.
- G: calculate and display best-fit circle (blue) and moment-matched ellipse (red).
- C: clear all selected points and fitted shapes.
- ESC: exit.

ALGORITHM NOTES
Problem 1 uses the grid's Voronoi cells. A cell is selected when the continuous circle intersects its rectangular cell region. This defines nearest-neighbor representation without snapping the circle center to the grid. The red circles are concentric bounds using the smallest and largest center-to-selected-point distances.
Problem 2 fits an algebraic circle by least squares: solve u^2+v^2+A*u+B*v+C=0 after centering the data, then recover center (-A/2,-B/2) and radius. A pivoted Gaussian elimination solver is used for the 3x3 normal system.
Extra credit uses a covariance/moment-matched ellipse. The eigenvectors of the 2x2 covariance matrix determine orientation and the eigenvalues determine semi-axis lengths. This is a least-squares second-moment fit to the selected point cloud, not a general conic least-squares fit. At least five non-collinear selected points are required for an ellipse.

NOTES
- The original Canvas framework was retained and extended only with a mouse-motion callback.
- The grid geometry is computed independently from pixel-to-grid hit testing; the circle center remains a continuous canvas coordinate.
- If the original GLUT runtime is not found, copy glut32.dll from this package into the executable's output directory.
