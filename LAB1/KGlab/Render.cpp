#include "Render.h"
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <cmath>
#include <vector>

namespace
{
constexpr double pi = 3.14159265358979323846;
struct Point
{
    double x, y;
};
struct Corner
{
    Point p;
    int side;
};

const Point corners[] = {{-7, 0}, {-4, 3}, {0, 1}, {3, 4}, {1, 0}, {5, -3}, {0, -7}, {-1, -1}};
const float colors[][3] = {{.20f, .75f, .39f}, {.93f, .59f, .22f}, {.29f, .67f, .83f}, {.90f, .44f, .35f},
                           {.22f, .62f, .70f}, {.67f, .36f, .91f}, {.90f, .68f, .27f}, {.43f, .57f, .84f}};

std::vector<Corner> outline()
{
    Point a = corners[0], b = corners[1];
    Point center = {(a.x + b.x) / 2, (a.y + b.y) / 2};
    double radius = std::hypot(a.x - center.x, a.y - center.y);
    double start = std::atan2(a.y - center.y, a.x - center.x);
    constexpr int segments = 48;
    std::vector<Corner> ring;
    for (int k = 0; k < segments; ++k)
    {
        double angle = start - pi * k / segments;
        ring.push_back({{center.x + radius * std::cos(angle), center.y + radius * std::sin(angle)}, 0});
    }
    for (int i = 1; i < 8; ++i)
        ring.push_back({corners[i], i});
    return ring;
}
struct Vertex
{
    GLdouble xyz[3];
};
using Ring = std::vector<Vertex>;

void cap(Ring &ring, bool top)
{

    GLUtesselator *tess = gluNewTess();
    gluTessCallback(tess, GLU_TESS_BEGIN, (void(CALLBACK *)())glBegin);
    gluTessCallback(tess, GLU_TESS_VERTEX, (void(CALLBACK *)())glVertex3dv);
    gluTessCallback(tess, GLU_TESS_END, (void(CALLBACK *)())glEnd);
    gluTessNormal(tess, 0, 0, top ? 1 : -1);
    gluTessBeginPolygon(tess, nullptr);
    gluTessBeginContour(tess);
    for (auto &vertex : ring)
        gluTessVertex(tess, vertex.xyz, vertex.xyz);
    gluTessEndContour(tess);
    gluTessEndPolygon(tess);
    gluDeleteTess(tess);
}

}

void Render(double)
{
    static const auto contour = outline();
    Ring bottom, top;
    for (const auto &corner : contour)
    {
        bottom.push_back({{corner.p.x, corner.p.y, -2}});
        top.push_back({{corner.p.x, corner.p.y, 2}});
    }

    glColor3f(.83f, .83f, .72f);
    cap(bottom, false);
    cap(top, true);

    glBegin(GL_QUADS);
    for (size_t i = 0; i < contour.size(); ++i)
    {
        size_t j = (i + 1) % contour.size();
        double dx = contour[j].p.x - contour[i].p.x;
        double dy = contour[j].p.y - contour[i].p.y;
        double shade = .78 + .20 * (dx - dy) / (std::hypot(dx, dy) * std::sqrt(2.0));
        const auto &rgb = colors[contour[i].side];
        glColor3d(rgb[0] * shade, rgb[1] * shade, rgb[2] * shade);
        glVertex3dv(bottom[i].xyz);
        glVertex3dv(top[i].xyz);
        glVertex3dv(top[j].xyz);
        glVertex3dv(bottom[j].xyz);
    }
    glEnd();
}
