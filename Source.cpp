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
        std::cerr << "[OpenGL Error] ����� " << operation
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

// ==================== Shaders ====================
// VBO layout: position(3) + color(3) + texcoord(2) = 8 floats per vertex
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
        std::cerr << "������ ������������� GLEW: "
            << glewGetErrorString(glewErr) << std::endl;
        return -1;
    }
    std::cout << "OpenGL ������: " << glGetString(GL_VERSION) << std::endl;
    CheckGlError("glewInit");

    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    GLuint shaderProgram = CreateShaderProgram(vertexShader, fragmentShader);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    CheckGlError("shader program creation");

    // Depth test нужен для 3D-тетраэдра (Task 1)
    glEnable(GL_DEPTH_TEST);

    // Uniform locations
    GLint u_mvpLoc = glGetUniformLocation(shaderProgram, "u_mvp");
    GLint u_translationLoc = glGetUniformLocation(shaderProgram, "u_translation");
    GLint u_scaleLoc = glGetUniformLocation(shaderProgram, "u_scale");

    // VAO / VBO (данные заполняются для Task 1 и Task 4)
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    CheckGlError("glGenVertexArrays / glGenBuffers");

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, VERTEX_STRIDE, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, VERTEX_STRIDE, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, VERTEX_STRIDE, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    CheckGlError("glVertexAttribPointer / glEnableVertexAttribArray");

    glBindVertexArray(0);

    // Состояние управления (передаётся в шейдер через uniform)
    float moveSpeed = 0.01f;
    float scaleSpeed = 0.01f;
    float transX = 0.0f, transY = 0.0f, transZ = 0.0f;   // Task 1: сдвиг тетраэдра
    float scaleX = 1.0f, scaleY = 1.0f;                   // Task 4: масштаб круга

    // TODO: матрицу u_mvp задать ортографией/перспективой (для 3D вида тетраэдра)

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

        // ---- Keyboard input -> uniforms ----
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) transX -= moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) transX += moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) transY += moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) transY -= moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Q)) transZ -= moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::E)) transZ += moveSpeed;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::R)) scaleX += scaleSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::F)) scaleX -= scaleSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::T)) scaleY += scaleSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::G)) scaleY -= scaleSpeed;

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        CheckGlError("glClear");

        // TODO Task 1:
        //   - сгенерировать вершины тетраэдра (4 угла, разные цвета) + texcoord=0
        //   - glBufferData / glBufferSubData в VBO
        //   - glUniform3f(u_translationLoc, transX, transY, transZ)
        //   - glUniform2f(u_scaleLoc, 1.0f, 1.0f)
        //   - glDrawArrays(GL_TRIANGLES, 0, 12)

        // TODO Task 4:
        //   - сгенерировать круг через GL_TRIANGLE_FAN: центр белый,
        //     по окружности Hue (HSV), позиции + цвета + texcoord
        //   - glBufferData / glBufferSubData в VBO
        //   - glUniform3f(u_translationLoc, 0, 0, 0)
        //   - glUniform2f(u_scaleLoc, scaleX, scaleY)
        //   - glDrawArrays(GL_TRIANGLE_FAN, 0, N)

        glBindVertexArray(0);
        glUseProgram(0);

        window.display();
    }

    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    glDeleteProgram(shaderProgram);
    CheckGlError("cleanup");

    return 0;
}
