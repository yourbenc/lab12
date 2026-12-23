#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include <iostream>
#include <vector>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <string>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// Windows provides OpenGL 1.1 in its SDK. Load the OpenGL 3.3 functions
// from the video driver at runtime, so GLEW and SFML are not required.
constexpr GLenum GL_TEXTURE0 = 0x84C0;
constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
constexpr GLenum GL_STATIC_DRAW = 0x88E4;
constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
constexpr GLenum GL_LINK_STATUS = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84;

#define GL_FUNCTION(result, name, params) static result (APIENTRY *name) params = nullptr
GL_FUNCTION(GLuint, glCreateShader, (GLenum));
GL_FUNCTION(void, glShaderSource, (GLuint, GLsizei, const char* const*, const GLint*));
GL_FUNCTION(void, glCompileShader, (GLuint));
GL_FUNCTION(void, glGetShaderiv, (GLuint, GLenum, GLint*));
GL_FUNCTION(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei*, char*));
GL_FUNCTION(void, glDeleteShader, (GLuint));
GL_FUNCTION(GLuint, glCreateProgram, ());
GL_FUNCTION(void, glAttachShader, (GLuint, GLuint));
GL_FUNCTION(void, glLinkProgram, (GLuint));
GL_FUNCTION(void, glGetProgramiv, (GLuint, GLenum, GLint*));
GL_FUNCTION(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei*, char*));
GL_FUNCTION(void, glDeleteProgram, (GLuint));
GL_FUNCTION(void, glUseProgram, (GLuint));
GL_FUNCTION(GLint, glGetUniformLocation, (GLuint, const char*));
GL_FUNCTION(void, glUniform3f, (GLint, GLfloat, GLfloat, GLfloat));
GL_FUNCTION(void, glUniform2f, (GLint, GLfloat, GLfloat));
GL_FUNCTION(void, glUniform1f, (GLint, GLfloat));
GL_FUNCTION(void, glUniform1i, (GLint, GLint));
GL_FUNCTION(void, glUniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*));
GL_FUNCTION(void, glActiveTexture, (GLenum));
GL_FUNCTION(void, glGenVertexArrays, (GLsizei, GLuint*));
GL_FUNCTION(void, glBindVertexArray, (GLuint));
GL_FUNCTION(void, glDeleteVertexArrays, (GLsizei, const GLuint*));
GL_FUNCTION(void, glGenBuffers, (GLsizei, GLuint*));
GL_FUNCTION(void, glBindBuffer, (GLenum, GLuint));
GL_FUNCTION(void, glBufferData, (GLenum, std::ptrdiff_t, const void*, GLenum));
GL_FUNCTION(void, glDeleteBuffers, (GLsizei, const GLuint*));
GL_FUNCTION(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*));
GL_FUNCTION(void, glEnableVertexAttribArray, (GLuint));
#undef GL_FUNCTION

PROC OpenGLProc(const char* name)
{
    PROC proc = wglGetProcAddress(name);
    if (!proc || proc == reinterpret_cast<PROC>(1) ||
        proc == reinterpret_cast<PROC>(2) || proc == reinterpret_cast<PROC>(3) ||
        proc == reinterpret_cast<PROC>(-1))
        proc = GetProcAddress(GetModuleHandleW(L"opengl32.dll"), name);
    return proc;
}

bool LoadOpenGLFunctions()
{
#define LOAD(name) \
    name = reinterpret_cast<decltype(name)>(OpenGLProc(#name)); \
    if (!name) { std::cerr << "Missing OpenGL function: " << #name << '\n'; return false; }
    LOAD(glCreateShader);
    LOAD(glShaderSource);
    LOAD(glCompileShader);
    LOAD(glGetShaderiv);
    LOAD(glGetShaderInfoLog);
    LOAD(glDeleteShader);
    LOAD(glCreateProgram);
    LOAD(glAttachShader);
    LOAD(glLinkProgram);
    LOAD(glGetProgramiv);
    LOAD(glGetProgramInfoLog);
    LOAD(glDeleteProgram);
    LOAD(glUseProgram);
    LOAD(glGetUniformLocation);
    LOAD(glUniform3f);
    LOAD(glUniform2f);
    LOAD(glUniform1f);
    LOAD(glUniform1i);
    LOAD(glUniformMatrix4fv);
    LOAD(glActiveTexture);
    LOAD(glGenVertexArrays);
    LOAD(glBindVertexArray);
    LOAD(glDeleteVertexArrays);
    LOAD(glGenBuffers);
    LOAD(glBindBuffer);
    LOAD(glBufferData);
    LOAD(glDeleteBuffers);
    LOAD(glVertexAttribPointer);
    LOAD(glEnableVertexAttribArray);
#undef LOAD
    return true;
}

struct Controls
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float scaleX = 1.0f, scaleY = 1.0f;
    int colorTexture = 50;
    int twoTextures = 50;
};

Controls controls;
bool running = true;

void UpdateTitle(HWND hwnd)
{
    std::wstring title = L"Lab 12 | 1: Tetrahedron   2: Color + texture (" +
        std::to_wstring(controls.colorTexture) + L"%)   3: Two textures (" +
        std::to_wstring(controls.twoTextures) + L"%)   4: HSV circle";
    SetWindowTextW(hwnd, title.c_str());
}

void HandleKey(WPARAM key)
{
    // All keyboard-driven values are sent to the shaders as uniforms.
    constexpr float moveStep = 0.04f;
    constexpr float scaleStep = 0.05f;
    switch (key)
    {
    case 'A': controls.x -= moveStep; break;
    case 'D': controls.x += moveStep; break;
    case 'W': controls.y += moveStep; break;
    case 'S': controls.y -= moveStep; break;
    case 'Q': controls.z -= moveStep; break;
    case 'E': controls.z += moveStep; break;
    case '1': case VK_NUMPAD1: controls.colorTexture -= 5; break;
    case '2': case VK_NUMPAD2: controls.colorTexture += 5; break;
    case '3': case VK_NUMPAD3: controls.twoTextures -= 5; break;
    case '4': case VK_NUMPAD4: controls.twoTextures += 5; break;
    case 'R': controls.scaleX += scaleStep; break;
    case 'F': controls.scaleX -= scaleStep; break;
    case 'T': controls.scaleY += scaleStep; break;
    case 'G': controls.scaleY -= scaleStep; break;
    case VK_SPACE: controls = Controls{}; break;
    case VK_ESCAPE: running = false; break;
    }
    controls.x = std::clamp(controls.x, -0.65f, 0.65f);
    controls.y = std::clamp(controls.y, -0.65f, 0.65f);
    controls.z = std::clamp(controls.z, -0.85f, 0.75f);
    controls.scaleX = std::clamp(controls.scaleX, 0.3f, 1.4f);
    controls.scaleY = std::clamp(controls.scaleY, 0.3f, 1.4f);
    controls.colorTexture = std::clamp(controls.colorTexture, 0, 100);
    controls.twoTextures = std::clamp(controls.twoTextures, 0, 100);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CLOSE:
        running = false;
        return 0;
    case WM_KEYDOWN:
        HandleKey(wParam);
        UpdateTitle(hwnd);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT paint;
        BeginPaint(hwnd, &paint);
        EndPaint(hwnd, &paint);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}
struct GLWindow
{
    HWND hwnd = nullptr;
    HDC dc = nullptr;
    HGLRC context = nullptr;
    HINSTANCE instance = GetModuleHandleW(nullptr);

    bool create(bool visible)
    {
        WNDCLASSW cls = {};
        cls.style = CS_OWNDC;
        cls.lpfnWndProc = WindowProc;
        cls.hInstance = instance;
        cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        cls.lpszClassName = L"Lab12OpenGL";
        if (!RegisterClassW(&cls))
        {
            std::cerr << "RegisterClass failed: " << GetLastError() << '\n';
            return false;
        }

        RECT rect = {0, 0, 1000, 760};
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
        hwnd = CreateWindowExW(0, cls.lpszClassName, L"Lab 12",
            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
            rect.right - rect.left, rect.bottom - rect.top,
            nullptr, nullptr, instance, nullptr);
        if (!hwnd)
        {
            std::cerr << "CreateWindow failed: " << GetLastError() << '\n';
            return false;
        }

        dc = GetDC(hwnd);
        if (!dc) return false;

        PIXELFORMATDESCRIPTOR pfd = {};
        pfd.nSize = sizeof(pfd);
        pfd.nVersion = 1;
        pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType = PFD_TYPE_RGBA;
        pfd.cColorBits = 32;
        pfd.cAlphaBits = 8;
        pfd.cDepthBits = 24;
        pfd.iLayerType = PFD_MAIN_PLANE;
        const int format = ChoosePixelFormat(dc, &pfd);
        if (!format || !SetPixelFormat(dc, format, &pfd))
        {
            std::cerr << "Could not set OpenGL pixel format.\n";
            return false;
        }

        PIXELFORMATDESCRIPTOR actualFormat = {};
        if (!DescribePixelFormat(dc, format, sizeof(actualFormat), &actualFormat) ||
            actualFormat.cDepthBits < 16)
        {
            std::cerr << "A depth buffer is required for 3D rendering.\n";
            return false;
        }

        context = wglCreateContext(dc);
        if (!context || !wglMakeCurrent(dc, context))
        {
            std::cerr << "Could not create an OpenGL context.\n";
            return false;
        }

        // Request a core-profile OpenGL 3.3 context when the driver supports it.
        using CreateContextAttribs = HGLRC (WINAPI *)(HDC, HGLRC, const int*);
        auto createContext = reinterpret_cast<CreateContextAttribs>(
            OpenGLProc("wglCreateContextAttribsARB"));
        if (createContext)
        {
            const int attributes[] = {
                0x2091, 3,  // WGL_CONTEXT_MAJOR_VERSION_ARB
                0x2092, 3,  // WGL_CONTEXT_MINOR_VERSION_ARB
                0x9126, 1,  // WGL_CONTEXT_PROFILE_MASK_ARB, CORE_PROFILE_BIT_ARB
                0
            };
            HGLRC modern = createContext(dc, nullptr, attributes);
            if (modern)
            {
                if (wglMakeCurrent(dc, modern))
                {
                    wglDeleteContext(context);
                    context = modern;
                }
                else
                {
                    wglDeleteContext(modern);
                    if (!wglMakeCurrent(dc, context))
                        return false;
                }
            }
        }

        const GLubyte* version = glGetString(GL_VERSION);
        if (!version)
        {
            std::cerr << "Could not read OpenGL version.\n";
            return false;
        }
        std::cout << "OpenGL: " << version << '\n';
        std::cout << "Renderer: " << glGetString(GL_RENDERER) << '\n';

        // OpenGL 3.3 is required for the GLSL shaders used in this lab.
        if (std::strtod(reinterpret_cast<const char*>(version), nullptr) < 3.3)
        {
            std::cerr << "The graphics driver must support OpenGL 3.3 or newer.\n";
            return false;
        }

        if (!LoadOpenGLFunctions()) return false;
        UpdateTitle(hwnd);
        if (visible)
        {
            ShowWindow(hwnd, SW_SHOW);
            UpdateWindow(hwnd);
        }
        return true;
    }

    ~GLWindow()
    {
        if (context)
        {
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(context);
        }
        if (dc && hwnd) ReleaseDC(hwnd, dc);
        if (hwnd) DestroyWindow(hwnd);
        UnregisterClassW(L"Lab12OpenGL", instance);
    }
};

bool CheckGlError(const char* operation)
{
    bool ok = true;
    for (GLenum err = glGetError(); err != GL_NO_ERROR; err = glGetError())
    {
        std::cerr << "[OpenGL] " << operation << ": 0x"
            << std::hex << err << std::dec << '\n';
        ok = false;
    }
    return ok;
}

GLuint CompileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(length > 0 ? length : 1);
        glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
        std::cerr << "[Shader] " << log.data() << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint BuildProgram(const char* vertexSource, const char* fragmentSource)
{
    GLuint vert = CompileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint frag = CompileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vert || !frag)
    {
        if (vert) glDeleteShader(vert);
        if (frag) glDeleteShader(frag);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);
    glDeleteShader(vert);
    glDeleteShader(frag);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(length > 0 ? length : 1);
        glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
        std::cerr << "[Program] " << log.data() << '\n';
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

const char* vertexShaderSource = R"glsl(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 u_projection;
uniform float u_cameraDistance;
uniform vec3 u_translation;
uniform vec2 u_scale;

out vec3 vColor;
out vec2 vTexCoord;
out vec3 vPosition;

void main()
{
    vec3 pos = vec3(aPos.xy * u_scale, aPos.z) + u_translation;
    vPosition = pos;
    pos.z -= u_cameraDistance;
    gl_Position = u_projection * vec4(pos, 1.0);
    vColor = aColor;
    vTexCoord = aTexCoord;
}
)glsl";

const char* fragmentShaderSource = R"glsl(
#version 330 core
in vec3 vColor;
in vec2 vTexCoord;
in vec3 vPosition;

uniform int u_mode;
uniform float u_mix;
uniform sampler2D u_texture1;
uniform sampler2D u_texture2;

out vec4 FragColor;

void main()
{
    // Task 1 and 4: interpolated vertex colors.
    if (u_mode == 0)
    {
        FragColor = vec4(vColor, 1.0);
        return;
    }

    // Task 2: vertex colors + first texture.
    // Task 3: first texture + second texture.
    vec3 texture1 = texture(u_texture1, vTexCoord).rgb;
    vec3 texture2 = texture(u_texture2, vTexCoord).rgb;
    vec3 color = u_mode == 1
        ? mix(vColor, texture1, u_mix)
        : mix(texture1, texture2, u_mix);

    // Slight directional shading makes the three visible cube faces distinct.
    vec3 normal = normalize(cross(dFdx(vPosition), dFdy(vPosition)));
    float light = 0.73 + 0.27 * abs(dot(normal, normalize(vec3(-0.4, 0.75, 1.0))));
    FragColor = vec4(color * light, 1.0);
}
)glsl";

constexpr float Pi = 3.14159265358979323846f;
struct Vec3 { float x, y, z; };
struct Color { float r, g, b; };

// Each VBO vertex contains position, RGB color, and UV texture coordinates.
struct Vertex
{
    Vec3 position;
    Color color;
    float u, v;
};

Vec3 Rotate(Vec3 p, float ax, float ay, float az)
{
    ax *= Pi / 180.0f;
    ay *= Pi / 180.0f;
    az *= Pi / 180.0f;

    p = { p.x, p.y * std::cos(ax) - p.z * std::sin(ax),
        p.y * std::sin(ax) + p.z * std::cos(ax) };
    p = { p.x * std::cos(ay) + p.z * std::sin(ay), p.y,
        -p.x * std::sin(ay) + p.z * std::cos(ay) };
    return { p.x * std::cos(az) - p.y * std::sin(az),
        p.x * std::sin(az) + p.y * std::cos(az), p.z };
}

std::vector<Vertex> GenerateTetrahedronData()
{
    const std::array<Vec3, 4> corners = {{
        {0.55f, 0.55f, 0.55f}, {0.55f, -0.55f, -0.55f},
        {-0.55f, 0.55f, -0.55f}, {-0.55f, -0.55f, 0.55f}
    }};
    const std::array<Color, 4> colors = {{
        {1.0f, 0.08f, 0.08f}, {0.1f, 1.0f, 0.1f},
        {0.1f, 0.3f, 1.0f}, {1.0f, 1.0f, 0.1f}
    }};
    const int indices[] = {0, 1, 2, 0, 2, 3, 0, 3, 1, 1, 3, 2};

    std::vector<Vertex> vertices;
    for (int i : indices)
        vertices.push_back({Rotate(corners[i], 24.0f, -30.0f, 10.0f), colors[i], 0.0f, 0.0f});
    return vertices;
}

std::vector<Vertex> GenerateCubeData()
{
    // All six faces are composed of two triangles with a full [0,1] UV square.
    constexpr float h = 0.67f;
    const Vec3 corners[] = {
        {-h, -h, -h}, {h, -h, -h}, {h, h, -h}, {-h, h, -h},
        {-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h}
    };
    const int faces[6][4] = {
        {4, 5, 6, 7}, {1, 0, 3, 2}, {0, 4, 7, 3},
        {5, 1, 2, 6}, {7, 6, 2, 3}, {0, 1, 5, 4}
    };
    const Color colors[8] = {
        {0.25f, 0.8f, 1.0f}, {0.6f, 0.3f, 1.0f}, {1.0f, 0.45f, 0.3f},
        {0.3f, 1.0f, 0.6f}, {1.0f, 0.2f, 0.35f}, {0.3f, 0.4f, 1.0f},
        {1.0f, 0.9f, 0.2f}, {0.25f, 1.0f, 0.8f}
    };
    const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    const int triangles[] = {0, 1, 2, 0, 2, 3};

    std::vector<Vertex> vertices;
    for (const auto& face : faces)
        for (int i : triangles)
        {
            const int corner = face[i];
            vertices.push_back({Rotate(corners[corner], 23.0f, -32.0f, 0.0f),
                colors[corner], uv[i][0], uv[i][1]});
        }
    return vertices;
}

Color HSVtoRGB(float hue)
{
    // Full saturation and value along the circumference.
    const float h = (hue - std::floor(hue)) * 6.0f;
    const int sector = static_cast<int>(h);
    const float f = h - sector;
    switch (sector)
    {
    case 0: return {1, f, 0};
    case 1: return {1 - f, 1, 0};
    case 2: return {0, 1, f};
    case 3: return {0, 1 - f, 1};
    case 4: return {f, 0, 1};
    default: return {1, 0, 1 - f};
    }
}

constexpr float CircleRadius = 0.65f;

std::vector<Vertex> GenerateCircleData()
{
    constexpr int segments = 120;
    std::vector<Vertex> vertices = {{{0, 0, 0}, {1, 1, 1}, 0.5f, 0.5f}};

    // The white center is interpolated with the full HSV hue wheel on the rim.
    for (int i = 0; i <= segments; ++i)
    {
        const float hue = static_cast<float>(i) / segments;
        const float angle = 2.0f * Pi * (i % segments) / segments;
        const float x = std::cos(angle), y = std::sin(angle);
        vertices.push_back({{CircleRadius * x, CircleRadius * y, 0},
            HSVtoRGB(hue), 0.5f + 0.5f * x, 0.5f + 0.5f * y});
    }
    return vertices;
}

struct Mesh
{
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;
    GLenum mode = GL_TRIANGLES;

    void create(const std::vector<Vertex>& vertices, GLenum drawMode)
    {
        count = static_cast<GLsizei>(vertices.size());
        mode = drawMode;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<std::ptrdiff_t>(vertices.size() * sizeof(Vertex)),
            vertices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, position)));
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, color)));
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, u)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glBindVertexArray(0);
    }

    void draw() const
    {
        glBindVertexArray(vao);
        glDrawArrays(mode, 0, count);
    }

    ~Mesh()
    {
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
    }
};

// The two textures are ordinary RGB images generated once at startup and
// uploaded to GPU texture objects. No image library or external file is needed.
constexpr int TextureSize = 128;

std::vector<GLubyte> GenerateBrickTexture()
{
    std::vector<GLubyte> pixels(TextureSize * TextureSize * 3);
    for (int y = 0; y < TextureSize; ++y)
        for (int x = 0; x < TextureSize; ++x)
        {
            const int row = y / 16;
            const int shiftedX = (x + (row % 2) * 16) % TextureSize;
            const int col = shiftedX / 32;
            const bool mortar = y % 16 < 2 || shiftedX % 32 < 2;
            const int noise = (x * 17 + y * 31 + x * y % 19) % 17 - 8;
            const int tint = (row * 11 + col * 7) % 28;
            const size_t i = 3 * (y * TextureSize + x);
            pixels[i] = static_cast<GLubyte>(mortar ? 238 : 171 + tint + noise);
            pixels[i + 1] = static_cast<GLubyte>(mortar ? 208 : 69 + tint + noise);
            pixels[i + 2] = static_cast<GLubyte>(mortar ? 172 : 45 + tint / 2 + noise);
        }
    return pixels;
}

std::vector<GLubyte> GenerateTileTexture()
{
    std::vector<GLubyte> pixels(TextureSize * TextureSize * 3);
    for (int y = 0; y < TextureSize; ++y)
        for (int x = 0; x < TextureSize; ++x)
        {
            const int tileX = x / 16, tileY = y / 16;
            const int localX = x % 16, localY = y % 16;
            const bool border = localX == 0 || localY == 0;
            const bool checker = (tileX + tileY) % 2 == 0;
            const bool diamond = std::abs(localX - 8) + std::abs(localY - 8) < 5;
            const size_t i = 3 * (y * TextureSize + x);
            const std::array<GLubyte, 3> dark = {20, 72, 135};
            const std::array<GLubyte, 3> light = {70, 196, 220};
            const std::array<GLubyte, 3> accent = {242, 234, 176};
            const std::array<GLubyte, 3> grout = {10, 36, 82};
            const auto& color = border ? grout : diamond ? accent : checker ? light : dark;
            std::copy(color.begin(), color.end(), pixels.begin() + i);
        }
    return pixels;
}

void UploadTexture(GLuint texture, const std::vector<GLubyte>& pixels)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TextureSize, TextureSize, 0,
        GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
}

struct Panel { int x, y, side; };

std::array<Panel, 4> GetPanels(HWND hwnd)
{
    RECT rect{};
    GetClientRect(hwnd, &rect);
    const int width = rect.right - rect.left, height = rect.bottom - rect.top;
    const int cellWidth = width / 2, cellHeight = height / 2;
    const int side = std::max(1, std::min(cellWidth, cellHeight) - 16);
    const int x = (cellWidth - side) / 2;
    const int y = (cellHeight - side) / 2;
    // OpenGL's window origin is at the bottom left.
    return {{{x, y + cellHeight, side}, {x + cellWidth, y + cellHeight, side},
        {x, y, side}, {x + cellWidth, y, side}}};
}

std::array<float, 16> Perspective()
{
    const float nearPlane = 0.1f, farPlane = 20.0f;
    const float f = 1.0f / std::tan(46.0f * Pi / 360.0f);
    return {{f, 0, 0, 0, 0, f, 0, 0,
        0, 0, (farPlane + nearPlane) / (nearPlane - farPlane), -1,
        0, 0, 2.0f * farPlane * nearPlane / (nearPlane - farPlane), 0}};
}

const std::array<float, 16> Identity = {{1, 0, 0, 0, 0, 1, 0, 0,
    0, 0, 1, 0, 0, 0, 0, 1}};

struct Uniforms
{
    GLint projection, cameraDistance, translation, scale, mode, mix, texture1, texture2;

    explicit Uniforms(GLuint program)
        : projection(glGetUniformLocation(program, "u_projection")),
          cameraDistance(glGetUniformLocation(program, "u_cameraDistance")),
          translation(glGetUniformLocation(program, "u_translation")),
          scale(glGetUniformLocation(program, "u_scale")),
          mode(glGetUniformLocation(program, "u_mode")),
          mix(glGetUniformLocation(program, "u_mix")),
          texture1(glGetUniformLocation(program, "u_texture1")),
          texture2(glGetUniformLocation(program, "u_texture2"))
    {}

    bool valid() const
    {
        return projection >= 0 && cameraDistance >= 0 && translation >= 0 && scale >= 0
            && mode >= 0 && mix >= 0 && texture1 >= 0 && texture2 >= 0;
    }
};

struct Scene
{
    GLuint program = 0;
    GLuint textures[2] = {};
    Mesh tetrahedron, cube, circle;

    bool create()
    {
        program = BuildProgram(vertexShaderSource, fragmentShaderSource);
        if (!program) return false;
        tetrahedron.create(GenerateTetrahedronData(), GL_TRIANGLES);
        cube.create(GenerateCubeData(), GL_TRIANGLES);
        circle.create(GenerateCircleData(), GL_TRIANGLE_FAN);

        glGenTextures(2, textures);
        glActiveTexture(GL_TEXTURE0);
        UploadTexture(textures[0], GenerateBrickTexture());
        glActiveTexture(GL_TEXTURE0 + 1);
        UploadTexture(textures[1], GenerateTileTexture());

        glEnable(GL_DEPTH_TEST);
        return Uniforms(program).valid() && CheckGlError("scene setup");
    }

    bool draw(HWND hwnd) const
    {
        const Uniforms u(program);
        const auto perspective = Perspective();
        const auto panels = GetPanels(hwnd);

        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.035f, 0.045f, 0.065f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textures[0]);
        glActiveTexture(GL_TEXTURE0 + 1);
        glBindTexture(GL_TEXTURE_2D, textures[1]);
        glUniform1i(u.texture1, 0);
        glUniform1i(u.texture2, 1);

        glEnable(GL_SCISSOR_TEST);
        for (size_t i = 0; i < panels.size(); ++i)
        {
            const Panel& p = panels[i];
            glViewport(p.x, p.y, p.side, p.side);
            glScissor(p.x, p.y, p.side, p.side);
            glClearColor(0.075f, 0.09f, 0.13f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glUniformMatrix4fv(u.projection, 1, GL_FALSE,
                i == 3 ? Identity.data() : perspective.data());
            glUniform1f(u.cameraDistance, i == 3 ? 0.0f : 3.2f);
            glUniform3f(u.translation, i == 0 ? controls.x : 0.0f,
                i == 0 ? controls.y : 0.0f, i == 0 ? controls.z : 0.0f);
            glUniform2f(u.scale, i == 3 ? controls.scaleX : 1.0f,
                i == 3 ? controls.scaleY : 1.0f);
            glUniform1i(u.mode, i == 1 ? 1 : i == 2 ? 2 : 0);
            glUniform1f(u.mix, i == 1 ? controls.colorTexture / 100.0f :
                i == 2 ? controls.twoTextures / 100.0f : 0.0f);

            if (i == 0) tetrahedron.draw();
            else if (i == 3) circle.draw();
            else cube.draw();
        }

        glDisable(GL_SCISSOR_TEST);
        glBindVertexArray(0);
        glUseProgram(0);
        return CheckGlError("scene rendering");
    }

    ~Scene()
    {
        glDeleteTextures(2, textures);
        if (program) glDeleteProgram(program);
    }
};
// Rendering tests use pixels read from the real OpenGL framebuffer.
struct Image
{
    int side;
    std::vector<GLubyte> rgb;

    std::array<int, 3> pixel(int x, int y) const
    {
        const size_t i = 3 * (y * side + x);
        return {rgb[i], rgb[i + 1], rgb[i + 2]};
    }
};

Image Capture(const Panel& panel)
{
    Image image{panel.side, std::vector<GLubyte>(panel.side * panel.side * 3)};
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(panel.x, panel.y, panel.side, panel.side, GL_RGB, GL_UNSIGNED_BYTE,
        image.rgb.data());
    return image;
}

struct Bounds
{
    int left, right, bottom, top;
    int width() const { return right - left + 1; }
    int height() const { return top - bottom + 1; }
    int centerX() const { return (left + right) / 2; }
    int centerY() const { return (bottom + top) / 2; }
};

Bounds ObjectBounds(const Image& image)
{
    Bounds bounds{image.side, -1, image.side, -1};
    for (int y = 0; y < image.side; ++y)
        for (int x = 0; x < image.side; ++x)
        {
            const auto c = image.pixel(x, y);
            // The dark panel background has RGB values approximately (19,23,33).
            if (std::abs(c[0] - 19) + std::abs(c[1] - 23) + std::abs(c[2] - 33) <= 12)
                continue;
            bounds.left = std::min(bounds.left, x);
            bounds.right = std::max(bounds.right, x);
            bounds.bottom = std::min(bounds.bottom, y);
            bounds.top = std::max(bounds.top, y);
        }
    return bounds;
}

bool BlendMatches(const Image& start, const Image& middle, const Image& end)
{
    int changed = 0, correct = 0;
    for (size_t i = 0; i < start.rgb.size(); i += 3)
    {
        int difference = 0, error = 0;
        for (size_t ch = 0; ch < 3; ++ch)
        {
            difference += std::abs(static_cast<int>(start.rgb[i + ch]) - end.rgb[i + ch]);
            error += std::abs(2 * middle.rgb[i + ch] - start.rgb[i + ch] - end.rgb[i + ch]);
        }
        if (difference < 35) continue;
        ++changed;
        if (error <= 8) ++correct;
    }
    return changed > 500 && correct > changed * 0.99;
}

void Press(HWND hwnd, WPARAM key, int times = 1)
{
    for (int i = 0; i < times; ++i)
        SendMessageW(hwnd, WM_KEYDOWN, key, 0);
}

bool SelfTest(HWND hwnd, const Scene& scene)
{
    const auto panels = GetPanels(hwnd);
    bool rendered = true;
    const auto render = [&]() {
        rendered = scene.draw(hwnd) && rendered;
        glFinish();
    };

    Press(hwnd, VK_SPACE);
    render();
    const Image tetra = Capture(panels[0]);
    const Image cube1 = Capture(panels[1]);
    const Image cube2 = Capture(panels[2]);
    const Image circle = Capture(panels[3]);
    const Bounds base = ObjectBounds(tetra);
    Press(hwnd, 'D', 8);
    render();
    const Bounds movedX = ObjectBounds(Capture(panels[0]));
    Press(hwnd, 'A', 8);
    Press(hwnd, 'W', 8);
    render();
    const Bounds movedY = ObjectBounds(Capture(panels[0]));
    Press(hwnd, 'S', 8);
    Press(hwnd, 'E', 8);
    render();
    const Bounds movedZ = ObjectBounds(Capture(panels[0]));
    Press(hwnd, 'Q', 8);
    render();
    const Bounds restored = ObjectBounds(Capture(panels[0]));
    const bool task1 = base.width() > 80 && base.height() > 80 &&
        movedX.centerX() > base.centerX() + 10 && movedY.centerY() > base.centerY() + 10 &&
        movedZ.width() > base.width() + 5 && std::abs(restored.width() - base.width()) <= 2 &&
        Capture(panels[1]).rgb == cube1.rgb && Capture(panels[3]).rgb == circle.rgb;
    std::cout << "Task 1 - tetrahedron movement on X/Y/Z: " << (task1 ? "PASS" : "FAIL") << '\n';

    Press(hwnd, VK_SPACE);
    Press(hwnd, '1', 10);
    render();
    const Image colorOnly = Capture(panels[1]);
    Press(hwnd, '2', 20);
    render();
    const Image textureOnly = Capture(panels[1]);
    const bool task2 = controls.colorTexture == 100 &&
        BlendMatches(colorOnly, cube1, textureOnly) && Capture(panels[2]).rgb == cube2.rgb;
    std::cout << "Task 2 - color and texture blend: " << (task2 ? "PASS" : "FAIL") << '\n';

    Press(hwnd, VK_SPACE);
    Press(hwnd, '3', 10);
    render();
    const Image first = Capture(panels[2]);
    Press(hwnd, '4', 20);
    render();
    const Image second = Capture(panels[2]);
    const bool task3 = controls.twoTextures == 100 &&
        BlendMatches(first, cube2, second) && Capture(panels[1]).rgb == cube1.rgb;
    std::cout << "Task 3 - two textures blend: " << (task3 ? "PASS" : "FAIL") << '\n';

    Press(hwnd, VK_SPACE);
    render();
    const Bounds circleBounds = ObjectBounds(circle);
    const auto center = circle.pixel(circle.side / 2, circle.side / 2);
    bool hueOK = center[0] > 245 && center[1] > 245 && center[2] > 245;
    for (int hue = 0; hue < 3; ++hue)
    {
        const float angle = 2.0f * Pi * hue / 3.0f;
        const float radius = 0.9f * CircleRadius;
        const int x = static_cast<int>((1 + radius * std::cos(angle)) * circle.side / 2);
        const int y = static_cast<int>((1 + radius * std::sin(angle)) * circle.side / 2);
        const auto color = circle.pixel(x, y);
        hueOK = hueOK && color[hue] > 230 &&
            color[(hue + 1) % 3] < 65 && color[(hue + 2) % 3] < 65;
    }
    Press(hwnd, 'R', 6);
    render();
    const Bounds scaledX = ObjectBounds(Capture(panels[3]));
    Press(hwnd, 'F', 6);
    Press(hwnd, 'T', 6);
    render();
    const Bounds scaledY = ObjectBounds(Capture(panels[3]));
    Press(hwnd, 'G', 6);
    render();
    const Bounds circleRestored = ObjectBounds(Capture(panels[3]));
    const bool task4 = hueOK && std::abs(circleBounds.width() - circleBounds.height()) <= 2 &&
        scaledX.width() > circleBounds.width() + 20 &&
        std::abs(scaledX.height() - circleBounds.height()) <= 2 &&
        scaledY.height() > circleBounds.height() + 20 &&
        std::abs(scaledY.width() - circleBounds.width()) <= 2 &&
        std::abs(circleRestored.height() - circleBounds.height()) <= 2 &&
        Capture(panels[0]).rgb == tetra.rgb;
    std::cout << "Task 4 - HSV hue wheel and X/Y scale: " << (task4 ? "PASS" : "FAIL") << '\n';

    Press(hwnd, VK_SPACE);
    return rendered && task1 && task2 && task3 && task4 && CheckGlError("self-test");
}

int main(int argc, char** argv)
{
    SetConsoleOutputCP(CP_UTF8);
    const bool selfTest = argc > 1 && std::strcmp(argv[1], "--self-test") == 0;
    // Exercise the same window and swap loop as a normal launch, then exit.
    const bool windowTest = argc > 1 && std::strcmp(argv[1], "--window-test") == 0;
    int frames = 0;
    GLWindow window;
    if (!window.create(!selfTest)) return 1;

    Scene scene;
    if (!scene.create()) return 2;
    if (selfTest) return SelfTest(window.hwnd, scene) ? 0 : 3;

    std::cout << "LAB 12 - OpenGL attributes, uniforms and textures\n\n"
        "Top left     | Task 1: A/D = X, W/S = Y, Q/E = Z (depth)\n"
        "Top right    | Task 2: 1/2 = color/texture blend\n"
        "Bottom left  | Task 3: 3/4 = texture 1/texture 2 blend\n"
        "Bottom right | Task 4: R/F = X scale, T/G = Y scale\n\n"
        "Hold keys to change values. Space resets all tasks. Esc exits.\n";

    while (running)
    {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!running) break;
        if (IsIconic(window.hwnd))
        {
            Sleep(30);
            continue;
        }
        if (!scene.draw(window.hwnd)) return 4;
        if (!SwapBuffers(window.dc))
        {
            std::cerr << "SwapBuffers failed.\n";
            return 5;
        }
        if (windowTest && ++frames == 30)
            PostMessageW(window.hwnd, WM_CLOSE, 0, 0);
        Sleep(16);
    }
    return 0;
}
