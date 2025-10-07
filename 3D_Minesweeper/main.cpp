#include <C:\Users\User\Downloads\VS projects\Midterm\3D_Minesweeper\libs\include\glad\glad.h>
#include <C:\Users\User\Downloads\VS projects\Midterm\3D_Minesweeper\libs\include\GLFW\glfw3.h>
#include <C:\Users\User\Downloads\VS projects\Midterm\3D_Minesweeper\libs\include\glm\glm.hpp>
#include <C:\Users\User\Downloads\VS projects\Midterm\3D_Minesweeper\libs\include\glm\gtc\matrix_transform.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <C:\Users\User\Downloads\VS projects\Midterm\3D_Minesweeper\libs\include\glm\gtc\type_ptr.hpp>
#include <ctime>
// Window dimensions
const unsigned int WIDTH = 800, HEIGHT = 600;

// Camera settings
glm::vec3 cameraPos   = glm::vec3(5.0f, 5.0f, 15.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, -0.3f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);
float lastX = WIDTH/2.0f, lastY = HEIGHT/2.0f;
float yaw = -90.0f, pitch = -20.0f;
bool firstMouse = true;

// Timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Grid settings
const int GRID_SIZE = 5;
struct Cell { bool mine; bool revealed; };
std::vector<std::vector<Cell>> grid(GRID_SIZE, std::vector<Cell>(GRID_SIZE));

// Shader sources
const char* vertexShaderSource = R"(
#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
uniform vec3 color;
void main() {
    FragColor = vec4(color, 1.0);
}
)";

// Function declarations
void processInput(GLFWwindow* window);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
unsigned int createShaderProgram();
unsigned int createCubeVAO();

int main() {
    // Initialize GLFW
    if(!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "3D Minesweeper", nullptr, nullptr);
    if (!window) { std::cerr << "Failed to create GLFW window\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    // Initialize grid with random mines
    srand(time(nullptr));
    for(int i=0;i<GRID_SIZE;i++) {
        for(int j=0;j<GRID_SIZE;j++) {
            grid[i][j].mine = (rand()%5==0); // 20% chance of mine
            grid[i][j].revealed = false;
        }
    }

    unsigned int shaderProgram = createShaderProgram();
    unsigned int cubeVAO = createCubeVAO();

    // Projection matrix
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)WIDTH/HEIGHT, 0.1f, 100.0f);

    // Render loop
    while(!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(cubeVAO);

        for(int i=0;i<GRID_SIZE;i++) {
            for(int j=0;j<GRID_SIZE;j++) {
                glm::mat4 model = glm::mat4(1.0f);
                model = glm::translate(model, glm::vec3(i*2.0f, 0.0f, j*2.0f));
                glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

                glm::vec3 color = grid[i][j].revealed ? (grid[i][j].mine ? glm::vec3(1.0,0.0,0.0) : glm::vec3(0.0,1.0,0.0)) : glm::vec3(0.5,0.5,0.5);
                glUniform3fv(glGetUniformLocation(shaderProgram, "color"), 1, glm::value_ptr(color));

                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

// Input
void processInput(GLFWwindow* window) {
    float speed = 5.0f * deltaTime;
    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += speed * cameraFront;
    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= speed * cameraFront;
    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;

    // Reveal cells with arrow keys
    static int selectedX = 0, selectedY = 0;
    if(glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) selectedX = std::max(0, selectedX-1);
    if(glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) selectedX = std::min(GRID_SIZE-1, selectedX+1);
    if(glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) selectedY = std::max(0, selectedY-1);
    if(glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) selectedY = std::min(GRID_SIZE-1, selectedY+1);
    if(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) grid[selectedX][selectedY].revealed = true;
}

// Mouse
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if(firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos; lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity; yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;
    if(pitch > 89.0f) pitch = 89.0f;
    if(pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

// Shader compilation
unsigned int createShaderProgram() {
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader,1,&vertexShaderSource,nullptr);
    glCompileShader(vertexShader);
    int success; char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if(!success) { glGetShaderInfoLog(vertexShader,512,nullptr,infoLog); std::cerr << "Vertex Shader Error:\n" << infoLog << "\n"; }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader,1,&fragmentShaderSource,nullptr);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if(!success) { glGetShaderInfoLog(fragmentShader,512,nullptr,infoLog); std::cerr << "Fragment Shader Error:\n" << infoLog << "\n"; }

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if(!success) { glGetProgramInfoLog(shaderProgram,512,nullptr,infoLog); std::cerr << "Shader Program Error:\n" << infoLog << "\n"; }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return shaderProgram;
}

// Cube VAO
unsigned int createCubeVAO() {
    float vertices[] = {
        // positions
       -0.5f,-0.5f,-0.5f,  0.5f,-0.5f,-0.5f,  0.5f,0.5f,-0.5f,
        0.5f,0.5f,-0.5f, -0.5f,0.5f,-0.5f,-0.5f,-0.5f,-0.5f,
       -0.5f,-0.5f,0.5f,   0.5f,-0.5f,0.5f,  0.5f,0.5f,0.5f,
        0.5f,0.5f,0.5f,   -0.5f,0.5f,0.5f, -0.5f,-0.5f,0.5f,
       -0.5f,0.5f,0.5f,  -0.5f,0.5f,-0.5f, -0.5f,-0.5f,-0.5f,
       -0.5f,-0.5f,-0.5f, -0.5f,-0.5f,0.5f, -0.5f,0.5f,0.5f,
        0.5f,0.5f,0.5f,   0.5f,0.5f,-0.5f,  0.5f,-0.5f,-0.5f,
        0.5f,-0.5f,-0.5f, 0.5f,-0.5f,0.5f,   0.5f,0.5f,0.5f,
       -0.5f,-0.5f,-0.5f, 0.5f,-0.5f,-0.5f, 0.5f,-0.5f,0.5f,
        0.5f,-0.5f,0.5f, -0.5f,-0.5f,0.5f,-0.5f,-0.5f,-0.5f,
       -0.5f,0.5f,-0.5f, 0.5f,0.5f,-0.5f, 0.5f,0.5f,0.5f,
        0.5f,0.5f,0.5f, -0.5f,0.5f,0.5f,-0.5f,0.5f,-0.5f
    };
    unsigned int VAO, VBO;
    glGenVertexArrays(1,&VAO);
    glGenBuffers(1,&VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER,VBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);

    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
    return VAO;
}