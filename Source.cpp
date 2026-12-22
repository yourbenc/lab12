#include <iostream>
#include <vector>
#include <cmath>
#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <windows.h>

void CheckGlError(const char* operation)
{
    GLenum err = glGetError();
    while (err != GL_NO_ERROR)
    {
        std::cerr << "[OpenGL Error] Ошибка в операции " << operation
            << ": 0x" << std::hex << err << std::dec << std::endl;
        err = glGetError();
    }
}

void ShaderLog(unsigned int shader)
{
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        std::vector<char> infoLog(infologLen);
        int charsWritten = 0;
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cerr << "[Shader]: " << infoLog.data() << std::endl;
    }
}

void ProgramLog(unsigned int program)
{
    int infologLen = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        std::vector<char> infoLog(infologLen);
        int charsWritten = 0;
        glGetProgramInfoLog(program, infologLen, &charsWritten, infoLog.data());
        std::cerr << "[Program]: " << infoLog.data() << std::endl;
    }
}

GLuint CompileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        ShaderLog(shader);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint CreateShaderProgram(GLuint vert, GLuint frag)
{
    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        ProgramLog(program);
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

out vec3 vColor;

uniform mat4 u_mvp;
uniform vec3 u_translation;
uniform vec2 u_scale;

void main()
{
    vec3 pos = aPos;
    pos.x *= u_scale.x;
    pos.y *= u_scale.y;
    pos += u_translation;
    gl_Position = u_mvp * vec4(pos, 1.0);
    vColor = aColor;
}
)glsl";

const char* fragmentShaderSource = R"glsl(
#version 330 core
in vec3 vColor;
out vec4 FragColor;

void main()
{
    FragColor = vec4(vColor, 1.0);
}
)glsl";

const int VERTEX_STRIDE = 8 * sizeof(float); // 3 pos + 3 color + 2 texcoord


void HSVtoRGB(float h, float s, float v, float& r, float& g, float& b) {
    int i = (int)(h * 6.0f);
    float f = h * 6.0f - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    i = i % 6;
    if (i == 0) { r = v; g = t; b = p; }
    else if (i == 1) { r = q; g = v; b = p; }
    else if (i == 2) { r = p; g = v; b = t; }
    else if (i == 3) { r = p; g = q; b = v; }
    else if (i == 4) { r = t; g = p; b = v; }
    else { r = v; g = p; b = q; }
}

int GenerateTetrahedronData(std::vector<float>& outVertices) {
    struct Vertex { float x, y, z; float r, g, b; float u, v; };
    Vertex corners[4] = {
        { 1.0f,  1.0f,  1.0f,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f },
        { 1.0f, -1.0f, -1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f }, 
        {-1.0f,  1.0f, -1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f }, 
        {-1.0f, -1.0f,  1.0f,  1.0f, 1.0f, 0.0f,  0.0f, 0.0f }  
    };

    int indices[12] = {
        0, 1, 2,
        0, 2, 3,
        0, 3, 1,
        1, 3, 2
    };

    outVertices.resize(12 * 8);
    for (int i = 0; i < 12; ++i) {
        Vertex v = corners[indices[i]];
        float scale = 0.3f; 

        float x = v.x * scale;
        float y = v.y * scale;
        float z = v.z * scale;

        float radX = 30.0f * 3.14159265f / 180.0f;
        float cosX = cos(radX), sinX = sin(radX);
        float y1 = y * cosX - z * sinX;
        float z1 = y * sinX + z * cosX;
        y = y1; z = z1;

        float radY = 45.0f * 3.14159265f / 180.0f;
        float cosY = cos(radY), sinY = sin(radY);
        float x1 = x * cosY + z * sinY;
        float z2 = -x * sinY + z * cosY;
        x = x1; z = z2;

        outVertices[i * 8 + 0] = x;
        outVertices[i * 8 + 1] = y;
        outVertices[i * 8 + 2] = z;
        outVertices[i * 8 + 3] = v.r;
        outVertices[i * 8 + 4] = v.g;
        outVertices[i * 8 + 5] = v.b;
        outVertices[i * 8 + 6] = v.u;
        outVertices[i * 8 + 7] = v.v;
    }
    return 12;
}

int GenerateCircleData(std::vector<float>& outVertices, int segments = 64) {
    struct Vertex { float x, y, z; float r, g, b; float u, v; };
    std::vector<Vertex> verts;

    verts.push_back({ 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f });

    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * 3.14159265f * (float)i / (float)segments;
        float x = cos(angle);
        float y = sin(angle);

        float r, g, b;
        float hue = (float)i / (float)segments; 
        HSVtoRGB(hue, 1.0f, 1.0f, r, g, b);

        verts.push_back({ x, y, 0.0f, r, g, b, 0.5f + 0.5f * x, 0.5f + 0.5f * y });
    }

    outVertices.resize(verts.size() * 8);
    for (size_t i = 0; i < verts.size(); ++i) {
        outVertices[i * 8 + 0] = verts[i].x * 0.4f; // Базовый масштаб 0.4
        outVertices[i * 8 + 1] = verts[i].y * 0.4f;
        outVertices[i * 8 + 2] = verts[i].z;
        outVertices[i * 8 + 3] = verts[i].r;
        outVertices[i * 8 + 4] = verts[i].g;
        outVertices[i * 8 + 5] = verts[i].b;
        outVertices[i * 8 + 6] = verts[i].u;
        outVertices[i * 8 + 7] = verts[i].v;
    }
    return verts.size();
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;

    sf::Window window(sf::VideoMode({ 800, 600 }, 32), "Lab 11",
        sf::State::Windowed, settings);

    window.setVerticalSyncEnabled(true);
    CheckGlError("SFML window creation");

    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK)
    {
        std::cerr << "Ошибка инициализации GLEW: "
            << glewGetErrorString(glewErr) << std::endl;
        return -1;
    }
    CheckGlError("glewInit");

    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    GLuint shaderProgram = CreateShaderProgram(vertexShader, fragmentShader);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    CheckGlError("shader program creation");

    glEnable(GL_DEPTH_TEST);

    GLint u_mvpLoc = glGetUniformLocation(shaderProgram, "u_mvp");
    GLint u_translationLoc = glGetUniformLocation(shaderProgram, "u_translation");
    GLint u_scaleLoc = glGetUniformLocation(shaderProgram, "u_scale");

    // task 1
    GLuint vaoTetra, vboTetra;
    glGenVertexArrays(1, &vaoTetra);
    glGenBuffers(1, &vboTetra);

    // task 4
    GLuint vaoCircle, vboCircle;
    glGenVertexArrays(1, &vaoCircle);
    glGenBuffers(1, &vboCircle);

    auto SetupVAO = [](GLuint vao, GLuint vbo) {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, VERTEX_STRIDE, (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, VERTEX_STRIDE, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, VERTEX_STRIDE, (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glBindVertexArray(0);
        CheckGlError("SetupVAO");
        };

    SetupVAO(vaoTetra, vboTetra);
    SetupVAO(vaoCircle, vboCircle);

    std::vector<float> tetraVertices;
    int tetraVertexCount = GenerateTetrahedronData(tetraVertices);
    glBindBuffer(GL_ARRAY_BUFFER, vboTetra);
    glBufferData(GL_ARRAY_BUFFER, tetraVertices.size() * sizeof(float), tetraVertices.data(), GL_STATIC_DRAW);
    CheckGlError("glBufferData tetra");

    std::vector<float> circleVertices;
    int circleVertexCount = GenerateCircleData(circleVertices, 64);
    glBindBuffer(GL_ARRAY_BUFFER, vboCircle);
    glBufferData(GL_ARRAY_BUFFER, circleVertices.size() * sizeof(float), circleVertices.data(), GL_STATIC_DRAW);
    CheckGlError("glBufferData circle");


    float moveSpeed = 0.01f;
    float scaleSpeed = 0.01f;
    float transX = 0.0f, transY = 0.0f, transZ = 0.0f;  
    float scaleX = 1.0f, scaleY = 1.0f;                   

    std::cout << "Controls:" << std::endl;
    std::cout << "  Task 1 (tetrahedron): A/D -> X, W/S -> Y, Q/E -> Z" << std::endl;
    std::cout << "  Task 4 (circle):      R/F -> scale X, T/G -> scale Y" << std::endl;

    bool running = true;
    while (running)
    {
        while (auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;
        }

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) transX -= moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) transX += moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) transY += moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) transY -= moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q)) transZ -= moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)) transZ += moveSpeed;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R)) scaleX += scaleSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::F)) scaleX -= scaleSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::T)) scaleY += scaleSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::G)) scaleY -= scaleSpeed;

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        CheckGlError("glClear");

        glUseProgram(shaderProgram);

        float mvp[16] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };
        glUniformMatrix4fv(u_mvpLoc, 1, GL_FALSE, mvp);

        glBindVertexArray(vaoTetra);
        glUniform3f(u_translationLoc, transX, transY, transZ);
        glUniform2f(u_scaleLoc, 1.0f, 1.0f);
        glDrawArrays(GL_TRIANGLES, 0, tetraVertexCount);

        glBindVertexArray(vaoCircle);
        glUniform3f(u_translationLoc, 0.6f, 0.0f, 0.0f);
        glUniform2f(u_scaleLoc, scaleX, scaleY);
        glDrawArrays(GL_TRIANGLE_FAN, 0, circleVertexCount);


        glBindVertexArray(0);
        glUseProgram(0);

        window.display();
    }

    glDeleteBuffers(1, &vboTetra);
    glDeleteVertexArrays(1, &vaoTetra);
    glDeleteBuffers(1, &vboCircle);
    glDeleteVertexArrays(1, &vaoCircle);
    glDeleteProgram(shaderProgram);
    CheckGlError("cleanup");

    return 0;
}