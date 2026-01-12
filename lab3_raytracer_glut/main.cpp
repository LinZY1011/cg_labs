#include <GL/freeglut.h>
#include <cmath>
#include <vector>
#include <limits>
#include <cstdint>
#include <chrono>
#include <string>
#include <sstream>
#include <iostream>

// Simple vector math
struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator/(float s) const { return Vec3(x / s, y / s, z / s); }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
};

static inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float length(const Vec3& v) { return std::sqrt(dot(v, v)); }
static inline Vec3 normalize(const Vec3& v) {
    float len = length(v);
    if (len <= 1e-6f) return Vec3(0, 0, 0);
    return v / len;
}
static inline Vec3 clamp01(const Vec3& v) {
    auto c = [](float x) { return x < 0 ? 0.f : (x > 1 ? 1.f : x); };
    return Vec3(c(v.x), c(v.y), c(v.z));
}

struct Ray { Vec3 origin, dir; };

struct Material {
    Vec3 color;
    float shininess;
};

struct HitInfo {
    float t;
    Vec3 position;
    Vec3 normal;
    Material mat;
};

struct Sphere {
    Vec3 center;
    float radius;
    Material mat;
    bool intersect(const Ray& r, HitInfo& hit) const {
        Vec3 oc = r.origin - center;
        float b = dot(oc, r.dir);
        float c = dot(oc, oc) - radius * radius;
        float disc = b * b - c;
        if (disc < 0) return false;
        float s = std::sqrt(disc);
        float t = -b - s;
        if (t < 1e-4f) t = -b + s;
        if (t < 1e-4f) return false;
        if (t < hit.t) {
            hit.t = t;
            hit.position = r.origin + r.dir * t;
            hit.normal = normalize(hit.position - center);
            hit.mat = mat;
            return true;
        }
        return false;
    }
};

struct Plane {
    Vec3 point;
    Vec3 normal;
    Material mat;
    bool intersect(const Ray& r, HitInfo& hit) const {
        float denom = dot(normal, r.dir);
        if (std::fabs(denom) < 1e-5f) return false;
        float t = dot(point - r.origin, normal) / denom;
        if (t < 1e-4f || t >= hit.t) return false;
        hit.t = t;
        hit.position = r.origin + r.dir * t;
        hit.normal = denom < 0 ? normal : normal * -1.0f;
        hit.mat = mat;
        return true;
    }
};

struct Camera {
    Vec3 pos;
    float yaw;
    float pitch;
    float fov;
    Vec3 forward() const {
        float cy = std::cos(yaw), sy = std::sin(yaw);
        float cp = std::cos(pitch), sp = std::sin(pitch);
        return normalize(Vec3(cy * cp, sp, sy * cp ));
    }
    Vec3 right() const {
        // Use world up first to keep a consistent up orientation
        return normalize(cross(Vec3(0, 1, 0), forward()));
    }
    Vec3 up() const {
        return normalize(cross(forward(), right()));
    }
};

// Scene data
static int g_width = 640;
static int g_height = 480;
static std::vector<uint8_t> g_frame;
static Camera g_cam;
static Vec3 g_lightPos(1.5f, 2.5f, 1.5f);
static std::vector<Sphere> g_spheres;
static std::vector<Plane> g_planes;
static bool g_dirty = true;
static auto g_lastFpsTime = std::chrono::steady_clock::now();
static int g_frameCount = 0;

static void buildScene() {
    g_spheres.clear();
    g_planes.clear();

    Material red{Vec3(1.0f, 0.2f, 0.2f), 64.0f};
    Material blue{Vec3(0.2f, 0.4f, 1.0f), 64.0f};
    Material wall{Vec3(0.95f, 0.95f, 0.95f), 32.0f};
    Material floor{Vec3(0.45f, 0.3f, 0.16f), 16.0f};

    g_spheres.push_back({Vec3(-0.9f, 0.6f, -2.2f), 0.6f, red});
    g_spheres.push_back({Vec3(0.9f, 0.55f, -3.0f), 0.55f, blue});

    // Floor y=0
    g_planes.push_back({Vec3(0, 0, 0), Vec3(0, 1, 0), floor});
    // Back wall z=-4
    g_planes.push_back({Vec3(0, 0, -4.0f), Vec3(0, 0, 1), wall});
    // Right wall x=2.5
    g_planes.push_back({Vec3(2.5f, 0, 0), Vec3(-1, 0, 0), wall});
    // Left wall x=-2.5
    g_planes.push_back({Vec3(-2.5f, 0, 0), Vec3(1, 0, 0), wall});
}

static bool trace(const Ray& ray, HitInfo& hit) {
    bool found = false;
    for (const auto& s : g_spheres) found |= s.intersect(ray, hit);
    for (const auto& p : g_planes) found |= p.intersect(ray, hit);
    return found;
}

static Vec3 shade(const Ray& ray, const HitInfo& hit) {
    Vec3 lightDir = normalize(g_lightPos - hit.position);
    Vec3 viewDir = normalize(ray.origin - hit.position);
    float nDotL = std::max(0.0f, dot(hit.normal, lightDir));

    // Shadow check
    Ray shadowRay{hit.position + hit.normal * 1e-3f, lightDir};
    HitInfo shadowHit; shadowHit.t = std::numeric_limits<float>::max();
    bool inShadow = false;
    if (trace(shadowRay, shadowHit)) {
        float lightDist = length(g_lightPos - hit.position);
        if (shadowHit.t < lightDist) inShadow = true;
    }

    Vec3 ambient = hit.mat.color * 0.1f;
    Vec3 diffuse(0, 0, 0);
    Vec3 specular(0, 0, 0);
    if (!inShadow) {
        diffuse = hit.mat.color * (0.8f * nDotL);
        Vec3 halfDir = normalize(lightDir + viewDir);
        float nDotH = std::max(0.0f, dot(hit.normal, halfDir));
        float spec = std::pow(nDotH, hit.mat.shininess);
        specular = Vec3(1.0f, 1.0f, 1.0f) * (0.4f * spec);
    }
    return ambient + diffuse + specular;
}

static void render() {
    g_frame.resize(g_width * g_height * 3);

    float aspect = static_cast<float>(g_width) / g_height;
    float fovRad = g_cam.fov * 3.1415926f / 180.0f;
    float scale = std::tan(fovRad * 0.5f);
    Vec3 fwd = g_cam.forward();
    Vec3 right = g_cam.right();
    Vec3 up = g_cam.up();

    for (int y = 0; y < g_height; ++y) {
        for (int x = 0; x < g_width; ++x) {
            float px = (2.0f * ((x + 0.5f) / g_width) - 1.0f) * aspect * scale;
            float py = (1.0f - 2.0f * ((y + 0.5f) / g_height)) * scale;
            Vec3 dir = normalize(fwd + right * px + up * py);
            Ray ray{g_cam.pos, dir};

            HitInfo hit; hit.t = std::numeric_limits<float>::max();
            Vec3 color(0.05f, 0.05f, 0.06f); // background
            if (trace(ray, hit)) {
                color = shade(ray, hit);
            }
            color = clamp01(color);
            // Flip vertically so row 0 is bottom (GL expects origin at lower-left for glDrawPixels)
            size_t idx = ((g_height - 1 - y) * g_width + x) * 3;
            g_frame[idx + 0] = static_cast<uint8_t>(color.x * 255.0f + 0.5f);
            g_frame[idx + 1] = static_cast<uint8_t>(color.y * 255.0f + 0.5f);
            g_frame[idx + 2] = static_cast<uint8_t>(color.z * 255.0f + 0.5f);
        }
    }
    g_dirty = false;
}

static void display() {
    if (g_dirty) render();

    glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glRasterPos2f(-1.0f, -1.0f);
    glPixelZoom(1, 1);
    glDrawPixels(g_width, g_height, GL_RGB, GL_UNSIGNED_BYTE, g_frame.data());
    glutSwapBuffers();

    // FPS in title
    g_frameCount++;
    auto now = std::chrono::steady_clock::now();
    float elapsed = std::chrono::duration<float>(now - g_lastFpsTime).count();
    if (elapsed > 1.0f) {
        float fps = g_frameCount / elapsed;
        std::ostringstream oss;
        oss << "Lab3 Ray Tracer - FPS: " << static_cast<int>(fps)
            << " | Light:" << g_lightPos.x << "," << g_lightPos.y << "," << g_lightPos.z
            << " | Cam:" << g_cam.pos.x << "," << g_cam.pos.y << "," << g_cam.pos.z;
        glutSetWindowTitle(oss.str().c_str());
        g_lastFpsTime = now;
        g_frameCount = 0;
    }
}

static void reshape(int w, int h) {
    if (w <= 0 || h <= 0) return;
    g_width = w;
    g_height = h;
    g_dirty = true;
    glViewport(0, 0, w, h);
}

static void keyboard(unsigned char key, int, int) {
    const float moveStep = 0.2f;
    bool changed = false;
    if (key == 27) { // ESC
        std::exit(0);
    }

    // Camera movement (WASD + Space/C)
    if (key == 'w') { g_cam.pos += g_cam.forward() * moveStep; changed = true; }
    if (key == 's') { g_cam.pos -= g_cam.forward() * moveStep; changed = true; }
    if (key == 'a') { g_cam.pos -= g_cam.right() * moveStep; changed = true; }
    if (key == 'd') { g_cam.pos += g_cam.right() * moveStep; changed = true; }
    if (key == ' ') { g_cam.pos.y += moveStep; changed = true; }
    if (key == 'c') { g_cam.pos.y -= moveStep; changed = true; }

    // Light movement (IJKL plane, U/O height)
    if (key == 'j') { g_lightPos.x -= moveStep; changed = true; }
    if (key == 'l') { g_lightPos.x += moveStep; changed = true; }
    if (key == 'i') { g_lightPos.z -= moveStep; changed = true; }
    if (key == 'k') { g_lightPos.z += moveStep; changed = true; }
    if (key == 'u') { g_lightPos.y += moveStep; changed = true; }
    if (key == 'o') { g_lightPos.y -= moveStep; changed = true; }

    if (changed) g_dirty = true;
    glutPostRedisplay();
}

static void specialKeys(int key, int, int) {
    const float angleStep = 0.05f;
    bool changed = false;
    if (key == GLUT_KEY_LEFT)  { g_cam.yaw -= angleStep; changed = true; }
    if (key == GLUT_KEY_RIGHT) { g_cam.yaw += angleStep; changed = true; }
    if (key == GLUT_KEY_UP)    { g_cam.pitch += angleStep; changed = true; }
    if (key == GLUT_KEY_DOWN)  { g_cam.pitch -= angleStep; changed = true; }
    if (changed) g_dirty = true;
    glutPostRedisplay();
}

static void idle() {
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutInitWindowSize(g_width, g_height);
    glutCreateWindow("Lab3 Ray Tracer");

    g_frame.resize(g_width * g_height * 3);
    // Start camera looking toward the scene corner (down -Z)
    g_cam.pos = Vec3(0.0f, 1.2f, 2.5f);
    g_cam.yaw = -1.5708f;   // -90 degrees to face -Z
    g_cam.pitch = -0.05f;
    g_cam.fov = 50.0f;
    buildScene();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutIdleFunc(idle);

    g_lastFpsTime = std::chrono::steady_clock::now();
    glutMainLoop();
    return 0;
}
