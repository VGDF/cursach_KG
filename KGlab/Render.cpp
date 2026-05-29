#include "Render.h"
#include "MyOGL.h"

#include <GL/gl.h>
#include <cmath>

extern OpenGL gl;

struct Point
{
    double x, y, z;
    double u, v;
};

struct Vec3
{
    double x, y, z;
};

GLuint prismTexture = 0;
bool textureCreated = false;

bool texturesEnabled = true;
bool lightingEnabled = true;
bool cameraLightEnabled = false;

bool keyTWasDown = false;
bool keyLWasDown = false;
bool keyFWasDown = false;

double lightMove = 0.0;

Vec3 Sub(Point a, Point b)
{
    return { a.x - b.x, a.y - b.y, a.z - b.z };
}

Vec3 Cross(Vec3 a, Vec3 b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

void Normalize(Vec3& n)
{
    double len = sqrt(n.x * n.x + n.y * n.y + n.z * n.z);

    if (len > 0.000001)
    {
        n.x /= len;
        n.y /= len;
        n.z /= len;
    }
}

Vec3 CalcNormal(Point a, Point b, Point c)
{
    Vec3 ab = Sub(b, a);
    Vec3 ac = Sub(c, a);

    Vec3 n = Cross(ab, ac);
    Normalize(n);

    return n;
}

Point MakePoint(double gx, double gy, double z)
{
    double scale = 0.25;

    Point p;

    // Оставляем твою исходную фигуру.
    p.x = (gx - 8.0) * scale;
    p.y = (gy - 8.0) * scale;
    p.z = z;

    // Координаты текстуры.
    p.u = gx / 16.0;
    p.v = gy / 16.0;

    return p;
}

void CheckControlKeys(double delta_time)
{
    bool keyT = OpenGL::isKeyPressed('T');
    bool keyL = OpenGL::isKeyPressed('L');
    bool keyF = OpenGL::isKeyPressed('F');

    if (keyT && !keyTWasDown)
        texturesEnabled = !texturesEnabled;

    if (keyL && !keyLWasDown)
        lightingEnabled = !lightingEnabled;

    if (keyF && !keyFWasDown)
        cameraLightEnabled = !cameraLightEnabled;

    keyTWasDown = keyT;
    keyLWasDown = keyL;
    keyFWasDown = keyF;

    // G — движение источника света по горизонтали.
    if (OpenGL::isKeyPressed('G'))
        lightMove += delta_time * 1.8;
}

void CreateProceduralTexture()
{
    if (textureCreated)
        return;

    const int texSize = 64;
    unsigned char texture[texSize][texSize][3];

    for (int y = 0; y < texSize; y++)
    {
        for (int x = 0; x < texSize; x++)
        {
            int checker = ((x / 8) + (y / 8)) % 2;

            double wave1 = sin(x * 0.35 + y * 0.17);
            double wave2 = cos(x * 0.12 - y * 0.28);
            double k = (wave1 + wave2 + 2.0) / 4.0;

            unsigned char r = (unsigned char)(35 + checker * 35 + k * 80);
            unsigned char g = (unsigned char)(20 + checker * 20 + k * 45);
            unsigned char b = (unsigned char)(80 + checker * 60 + k * 110);

            texture[y][x][0] = r;
            texture[y][x][1] = g;
            texture[y][x][2] = b;
        }
    }

    glGenTextures(1, &prismTexture);
    glBindTexture(GL_TEXTURE_2D, prismTexture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB,
        texSize,
        texSize,
        0,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        texture
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    textureCreated = true;
}

void BindPrismTexture()
{
    if (!texturesEnabled)
    {
        glDisable(GL_TEXTURE_2D);
        return;
    }

    CreateProceduralTexture();

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, prismTexture);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

void DrawTexturedQuad(Point a, Point b, Point c, Point d, double u0, double u1)
{
    Vec3 n = CalcNormal(a, b, c);
    glNormal3d(n.x, n.y, n.z);

    glTexCoord2d(u0, 0.0);
    glVertex3d(a.x, a.y, a.z);

    glTexCoord2d(u0, 1.0);
    glVertex3d(b.x, b.y, b.z);

    glTexCoord2d(u1, 1.0);
    glVertex3d(c.x, c.y, c.z);

    glTexCoord2d(u1, 0.0);
    glVertex3d(d.x, d.y, d.z);
}

void SetupLighting(float lightX, float lightY, float lightZ)
{
    if (!lightingEnabled)
    {
        glDisable(GL_LIGHT2);
        glDisable(GL_LIGHT1);
        glDisable(GL_LIGHT0);
        glDisable(GL_LIGHTING);
        return;
    }

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_NORMALIZE);

    glShadeModel(GL_SMOOTH);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);

    float globalAmbient[] = { 0.12f, 0.12f, 0.14f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

    // Основной источник света.
    float light0Amb[] = { 0.18f, 0.18f, 0.20f, 1.0f };
    float light0Dif[] = { 0.95f, 0.92f, 0.88f, 1.0f };
    float light0Spec[] = { 0.75f, 0.75f, 0.80f, 1.0f };
    float light0Pos[] = { lightX, lightY, lightZ, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, light0Amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Dif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0Spec);
    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);

    // Слабая боковая подсветка.
    float light1Amb[] = { 0.02f, 0.02f, 0.03f, 1.0f };
    float light1Dif[] = { 0.25f, 0.30f, 0.45f, 1.0f };
    float light1Spec[] = { 0.10f, 0.10f, 0.14f, 1.0f };
    float light1Pos[] = { -3.0f, -2.0f, 2.0f, 1.0f };

    glLightfv(GL_LIGHT1, GL_AMBIENT, light1Amb);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Dif);
    glLightfv(GL_LIGHT1, GL_SPECULAR, light1Spec);
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);

    // F — свет от камеры.
    if (cameraLightEnabled)
    {
        glEnable(GL_LIGHT2);

        float cameraAmb[] = { 0.04f, 0.04f, 0.04f, 1.0f };
        float cameraDif[] = { 0.65f, 0.65f, 0.70f, 1.0f };
        float cameraSpec[] = { 0.35f, 0.35f, 0.40f, 1.0f };
        float cameraPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };

        glLightfv(GL_LIGHT2, GL_AMBIENT, cameraAmb);
        glLightfv(GL_LIGHT2, GL_DIFFUSE, cameraDif);
        glLightfv(GL_LIGHT2, GL_SPECULAR, cameraSpec);

        // Загружаем позицию света в координатах камеры.
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        glLightfv(GL_LIGHT2, GL_POSITION, cameraPos);
        glPopMatrix();
    }
    else
    {
        glDisable(GL_LIGHT2);
    }

    float matAmb[] = { 0.25f, 0.25f, 0.28f, 1.0f };
    float matDif[] = { 0.88f, 0.88f, 0.88f, 1.0f };
    float matSpec[] = { 0.35f, 0.35f, 0.40f, 1.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matAmb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matDif);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 42.0f);
}

void DrawLightPoint(float x, float y, float z)
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glPointSize(8.0f);

    glBegin(GL_POINTS);
    glColor3f(1.0f, 0.7f, 0.0f);
    glVertex3f(x, y, z);
    glEnd();

    glPointSize(1.0f);
    glColor3f(1.0f, 1.0f, 1.0f);

    if (lightingEnabled)
        glEnable(GL_LIGHTING);
}

void Render(double delta_time)
{
    CheckControlKeys(delta_time);

    // ================== ПРИЗМА НА 35 ==================

    double zBottom = -0.35;
    double zTop = 0.35;

    // Твои исходные вершины фигуры:
    // A(0,3), B(3,7), C(7,6), D(11,13),
    // E(16,7), F(9,4), G(10,0), H(7,4)

    Point bottom[8] =
    {
        MakePoint(0,  3,  zBottom), // A
        MakePoint(3,  7,  zBottom), // B
        MakePoint(7,  6,  zBottom), // C
        MakePoint(11, 13, zBottom), // D
        MakePoint(16, 7,  zBottom), // E
        MakePoint(9,  4,  zBottom), // F
        MakePoint(10, 0,  zBottom), // G
        MakePoint(7,  4,  zBottom)  // H
    };

    Point top[8] =
    {
        MakePoint(0,  3,  zTop), // A1
        MakePoint(3,  7,  zTop), // B1
        MakePoint(7,  6,  zTop), // C1
        MakePoint(11, 13, zTop), // D1
        MakePoint(16, 7,  zTop), // E1
        MakePoint(9,  4,  zTop), // F1
        MakePoint(10, 0,  zTop), // G1
        MakePoint(7,  4,  zTop)  // H1
    };

    // Положение основного источника света.
    float lightX = (float)(2.8 + sin(lightMove) * 2.0);
    float lightY = 3.2f;
    float lightZ = 4.2f;

    SetupLighting(lightX, lightY, lightZ);

    // ================== БОКОВЫЕ ГРАНИ ==================

    if (texturesEnabled)
    {
        BindPrismTexture();
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else
    {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.55f, 0.25f, 0.85f);
    }

    glBegin(GL_QUADS);

    for (int i = 0; i < 8; i++)
    {
        int j = (i + 1) % 8;

        DrawTexturedQuad(
            bottom[i],
            top[i],
            top[j],
            bottom[j],
            i / 8.0,
            (i + 1) / 8.0
        );
    }

    glEnd();

    // ================== НИЖНЯЯ ГРАНЬ БЕЗ ТЕКСТУРЫ ==================

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    float bottomMat[] = { 0.42f, 0.42f, 0.45f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, bottomMat);

    if (!lightingEnabled)
        glColor3f(0.42f, 0.42f, 0.45f);

    glNormal3d(0.0, 0.0, -1.0);

    Point centerBottom;
    centerBottom.x = 0.0;
    centerBottom.y = 0.0;
    centerBottom.z = zBottom;
    centerBottom.u = 0.0;
    centerBottom.v = 0.0;

    for (int i = 0; i < 8; i++)
    {
        centerBottom.x += bottom[i].x;
        centerBottom.y += bottom[i].y;
    }

    centerBottom.x /= 8.0;
    centerBottom.y /= 8.0;

    glBegin(GL_TRIANGLE_FAN);

    glVertex3d(centerBottom.x, centerBottom.y, centerBottom.z);

    for (int i = 0; i < 8; i++)
    {
        glVertex3d(bottom[i].x, bottom[i].y, bottom[i].z);
    }

    glVertex3d(bottom[0].x, bottom[0].y, bottom[0].z);

    glEnd();

    // ================== ВЕРХНЯЯ ГРАНЬ ==================

    float topMat[] = { 0.88f, 0.88f, 0.88f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, topMat);

    if (texturesEnabled)
    {
        BindPrismTexture();
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else
    {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.70f, 0.30f, 0.95f);
    }

    glNormal3d(0.0, 0.0, 1.0);

    Point centerTop;
    centerTop.x = 0.0;
    centerTop.y = 0.0;
    centerTop.z = zTop;
    centerTop.u = 0.0;
    centerTop.v = 0.0;

    for (int i = 0; i < 8; i++)
    {
        centerTop.x += top[i].x;
        centerTop.y += top[i].y;
        centerTop.u += top[i].u;
        centerTop.v += top[i].v;
    }

    centerTop.x /= 8.0;
    centerTop.y /= 8.0;
    centerTop.u /= 8.0;
    centerTop.v /= 8.0;

    glBegin(GL_TRIANGLE_FAN);

    glTexCoord2d(centerTop.u, centerTop.v);
    glVertex3d(centerTop.x, centerTop.y, centerTop.z);

    for (int i = 7; i >= 0; i--)
    {
        glTexCoord2d(top[i].u, top[i].v);
        glVertex3d(top[i].x, top[i].y, top[i].z);
    }

    glTexCoord2d(top[7].u, top[7].v);
    glVertex3d(top[7].x, top[7].y, top[7].z);

    glEnd();

    // Жёлтая точка — положение основного источника света.
    DrawLightPoint(lightX, lightY, lightZ);

    // ================== СБРОС СОСТОЯНИЙ OPENGL ==================

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 1.0f, 1.0f);
}