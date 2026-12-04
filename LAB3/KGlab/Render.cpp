#include "Render.h"
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <array>
#include <vector>

namespace
{
struct Point
{
    double x, y;
};
struct Cubic
{
    Point control1, control2, end;
};

constexpr Point start{23, 425};
constexpr Cubic outline[] = {{{23, 422}, {23, 419}, {23, 417}},       {{51, 415}, {58, 414}, {58, 386}},
                             {{58, 328}, {58, 255}, {58, 190}},       {{58, 95}, {78, 21}, {155, 21}},
                             {{199, 21}, {230, 46}, {230, 80}},       {{230, 118}, {201, 143}, {169, 153}},
                             {{217, 159}, {253, 195}, {253, 239}},    {{253, 291}, {219, 332}, {170, 332}},
                             {{140, 332}, {122, 319}, {109, 298}},    {{112, 296}, {115, 294}, {118, 292}},
                             {{133, 312}, {146, 319}, {164, 319}},    {{203, 319}, {214, 289}, {214, 244}},
                             {{214, 200}, {189, 168}, {165, 161}},    {{154, 158}, {144, 169}, {136, 169}},
                             {{127, 169}, {120, 161}, {120, 154}},    {{120, 145}, {127, 139}, {135, 139}},
                             {{145, 139}, {150, 146}, {160, 145}},    {{177, 143.3}, {200, 120}, {200, 88}},
                             {{200, 57}, {179, 33}, {148, 33}},       {{110, 33}, {95.5, 65}, {95.5, 112}},
                             {{95.5, 192}, {95.5, 309}, {95.5, 386}}, {{95.5, 414}, {101, 415}, {130, 417}},
                             {{130, 420}, {130, 423}, {130, 425}},    {{94, 425}, {58, 425}, {23, 425}}};

using Vertex = std::array<GLdouble, 3>;
std::vector<Vertex> buildContour()
{
    std::vector<Vertex> vertices;
    Point a = start;
    for (const Cubic &curve : outline)
    {
        for (int i = 0; i < 32; ++i)
        {
            double t = i / 32.0, s = 1 - t;
            double w0 = s * s * s, w1 = 3 * s * s * t, w2 = 3 * s * t * t, w3 = t * t * t;
            vertices.push_back({w0 * a.x + w1 * curve.control1.x + w2 * curve.control2.x + w3 * curve.end.x,
                                w0 * a.y + w1 * curve.control1.y + w2 * curve.control2.y + w3 * curve.end.y,
                                0});
        }
        a = curve.end;
    }
    return vertices;
}

GLuint compileLetter()
{
    auto vertices = buildContour();
    GLuint list = glGenLists(1);
    auto tess = gluNewTess();
    gluTessCallback(tess, GLU_TESS_BEGIN, (void(CALLBACK *)())glBegin);
    gluTessCallback(tess, GLU_TESS_VERTEX, (void(CALLBACK *)())glVertex3dv);
    gluTessCallback(tess, GLU_TESS_END, (void(CALLBACK *)())glEnd);
    glNewList(list, GL_COMPILE);
    gluTessBeginPolygon(tess, nullptr);
    gluTessBeginContour(tess);
    for (auto &vertex : vertices)
        gluTessVertex(tess, vertex.data(), vertex.data());
    gluTessEndContour(tess);
    gluTessEndPolygon(tess);
    glEndList();
    gluDeleteTess(tess);
    return list;
}
}

void Render(double)
{
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    if (!viewport[2] || !viewport[3])
        return;
    double aspect = double(viewport[2]) / viewport[3];
    double halfHeight = aspect < 280.0 / 450 ? 140 / aspect : 225;
    double halfWidth = halfHeight * aspect;
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(138 - halfWidth, 138 + halfWidth, 223 + halfHeight, 223 - halfHeight, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glColor3f(0, 0, 0);
    static const GLuint letter = compileLetter();
    glCallList(letter);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
