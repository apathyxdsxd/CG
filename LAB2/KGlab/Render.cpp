#include "Render.h"
#include "GUItextRectangle.h"

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
#include <stdexcept>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _DEBUG
#include <Debugapi.h>
struct debug_print
{
    template <class C> debug_print &operator<<(const C &a)
    {
        OutputDebugStringA((std::stringstream() << a).str().c_str());
        return *this;
    }
} debout;
#else
struct debug_print
{
    template <class C> debug_print &operator<<(const C &a)
    {
        return *this;
    }
} debout;
#endif

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "MyOGL.h"
extern OpenGL gl;
#include "Light.h"
Light light;
#include "Camera.h"
Camera camera;

bool texturing = true;
bool lightning = true;
bool alpha = true;

void switchModes(OpenGL *sender, KeyEventArg arg)
{

    auto key = LOWORD(MapVirtualKeyA(arg.key, MAPVK_VK_TO_CHAR));

    switch (key)
    {
    case 'L':
        lightning = !lightning;
        break;
    case 'T':
        texturing = !texturing;
        break;
    case 'A':
        alpha = !alpha;
        break;
    }
}

GuiTextRectangle text;

GLuint texId;

void initRender()
{

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glGenTextures(1, &texId);

    glBindTexture(GL_TEXTURE_2D, texId);

    int x, y, n;

    HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    auto bytes = static_cast<const stbi_uc *>(LockResource(LoadResource(nullptr, resource)));
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load_from_memory(bytes, SizeofResource(nullptr, resource), &x, &y, &n, 4);
    if (!data)
        throw std::runtime_error("Cannot decode lid texture");
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, x, y, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    stbi_image_free(data);

    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    camera.caclulateCameraPos();

    gl.WheelEvent.reaction(&camera, &Camera::Zoom);
    gl.MouseMovieEvent.reaction(&camera, &Camera::MouseMovie);
    gl.MouseLeaveEvent.reaction(&camera, &Camera::MouseLeave);
    gl.MouseLdownEvent.reaction(&camera, &Camera::MouseStartDrag);
    gl.MouseLupEvent.reaction(&camera, &Camera::MouseStopDrag);

    gl.MouseMovieEvent.reaction(&light, &Light::MoveLight);
    gl.KeyDownEvent.reaction(&light, &Light::StartDrug);
    gl.KeyUpEvent.reaction(&light, &Light::StopDrug);

    gl.KeyDownEvent.reaction(switchModes);
    text.setSize(512, 180);

    camera.setPosition(13, -16, 16);
    light.SetPosition(10, -12, 18);
}

void Render(double delta_time)
{
    glEnable(GL_DEPTH_TEST);

    if (gl.isKeyPressed('F'))
    {
        light.SetPosition(camera.x(), camera.y(), camera.z());
    }
    camera.SetUpCamera();
    light.SetUpLight();

    gl.DrawAxes();

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    if (lightning)
        glEnable(GL_LIGHTING);
    if (texturing)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    if (alpha)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    float amb[] = {0.2, 0.2, 0.1, 1.};
    float dif[] = {0.4, 0.65, 0.5, 1.};
    float spec[] = {0.9, 0.8, 0.3, 1.};
    float sh = 0.2f * 256;

    glMaterialfv(GL_FRONT, GL_AMBIENT, amb);

    glMaterialfv(GL_FRONT, GL_DIFFUSE, dif);

    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);

    glMaterialf(GL_FRONT, GL_SHININESS, sh);

    glShadeModel(GL_SMOOTH);

    struct Point
    {
        double x, y;
    };

    constexpr Point base[] = {{-7, 0}, {-4, 3}, {0, 1}, {3, 4}, {1, 0}, {5, -3}, {0, -7}, {-1, -1}};
    constexpr int triangles[][3] = {{0, 1, 7}, {1, 2, 7}, {2, 4, 7}, {2, 3, 4}, {4, 5, 7}, {5, 6, 7}};
    constexpr double floorZ = -2, lidZ = 2;

    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
    glColor3f(.28f, .58f, .70f);
    glNormal3d(0, 0, -1);
    glBegin(GL_TRIANGLES);
    for (const auto &triangle : triangles)
    {
        for (int i : triangle)
            glVertex3d(base[i].x, base[i].y, floorZ);
    }
    glEnd();

    glBegin(GL_QUADS);
    for (int i = 0; i < 8; ++i)
    {
        Point a = base[i], b = base[(i + 1) % 8];
        double dx = b.x - a.x, dy = b.y - a.y;
        double length = std::hypot(dx, dy);
        glNormal3d(-dy / length, dx / length, 0);
        glVertex3d(a.x, a.y, floorZ);
        glVertex3d(a.x, a.y, lidZ);
        glVertex3d(b.x, b.y, lidZ);
        glVertex3d(b.x, b.y, floorZ);
    }
    glEnd();

    if (texturing)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
    }
    if (alpha)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    }
    glColor4f(1, 1, 1, alpha ? .50f : 1.f);
    glNormal3d(0, 0, 1);
    glBegin(GL_TRIANGLES);
    for (const auto &triangle : triangles)
    {
        for (int k = 2; k >= 0; --k)
        {
            Point p = base[triangle[k]];
            glTexCoord2d((p.x + 7) / 12, (p.y + 7) / 12);
            glVertex3d(p.x, p.y, lidZ);
        }
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    light.DrawLightGizmo();

    glMatrixMode(GL_PROJECTION);

    glPushMatrix();

    glLoadIdentity();

    glOrtho(0, gl.getWidth() - 1, 0, gl.getHeight() - 1, 0, 1);

    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();

    glLoadIdentity();

    std::wstringstream ss;
    ss << std::fixed << std::setprecision(3) << "T - " << (texturing ? L"[вкл]выкл" : L"вкл[выкл]")
       << L" текстур\n"
       << "L - " << (lightning ? L"[вкл]выкл" : L"вкл[выкл]") << L" освещение\n"
       << "A - " << (alpha ? L"[вкл]выкл" : L"вкл[выкл]") << L" альфа-наложение\n"
       << L"F - переместить свет в позицию камеры\n"
       << L"G - двигать свет по горизонтали\n"
       << L"G+ЛКМ - двигать свет по вертикали\n"
       << L"Координаты света: (" << std::setw(7) << light.x() << "," << std::setw(7) << light.y() << ","
       << std::setw(7) << light.z() << ")\n"
       << L"Координаты камеры: (" << std::setw(7) << camera.x() << "," << std::setw(7) << camera.y() << ","
       << std::setw(7) << camera.z() << ")\n"
       << L"Параметры камеры: R=" << std::setw(7) << camera.distance() << ", fi1=" << std::setw(7)
       << camera.fi1() << ", fi2=" << std::setw(7) << camera.fi2() << '\n'
       << L"delta_time: " << std::setprecision(5) << delta_time << std::endl;

    text.setPosition(10, gl.getHeight() - 10 - 180);
    text.setText(ss.str().c_str());
    text.Draw();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}
