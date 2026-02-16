#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 窗口尺寸
#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 720

// 物理常量
#define ACCELERATION  10.0f
#define TURN_SPEED     2.0f
#define MAX_SPEED      20.0f
#define FRICTION       0.98f

// 赛道参数
#define TRACK_INNER_RADIUS  10.0f
#define TRACK_OUTER_RADIUS  15.0f
#define TRACK_SEGMENTS      64
#define TRACK_HEIGHT        1.0f

// 向量结构体
typedef struct {
    float x, y, z;
} Vec3;

// 赛车状态
typedef struct {
    Vec3 position;      // 位置
    Vec3 direction;     // 前方向（单位向量）
    float speed;        // 当前速率（标量，沿 direction 方向）
    float angle;        // 绕 Y 轴的旋转角（弧度）
} Car;

// 摄像机状态
typedef struct {
    Vec3 position;      // 摄像机位置
    Vec3 target;        // 观察目标（赛车位置）
    float distance;     // 距离赛车的距离
    float height;       // 相对赛车的高度
} Camera;

// 全局变量
GLFWwindow* window;
Car car;
Camera camera;
float lastTime = 0.0f;
int keys[6] = {0}; // W,A,S,D,ESC 状态

// 简单向量运算
Vec3 vec3(float x, float y, float z) {
    Vec3 v = {x, y, z};
    return v;
}

Vec3 vec3_add(Vec3 a, Vec3 b) {
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

Vec3 vec3_mul(Vec3 v, float s) {
    return vec3(v.x * s, v.y * s, v.z * s);
}

float vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_normalize(Vec3 v) {
    float len = sqrtf(v.x*v.x + v.y*v.y + v.z*v.z);
    if (len > 0.0f) return vec3(v.x/len, v.y/len, v.z/len);
    return v;
}

// 矩阵函数（简化，仅用于旋转）
void rotate_vector_y(Vec3* v, float angle) {
    float c = cosf(angle);
    float s = sinf(angle);
    float x = v->x * c - v->z * s;
    float z = v->x * s + v->z * c;
    v->x = x;
    v->z = z;
}

// 着色器源码
const char* vertex_shader_src =
    "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec3 aNormal;\n"
    "out vec3 FragPos;\n"
    "out vec3 Normal;\n"
    "uniform mat4 model;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "void main() {\n"
    "    FragPos = vec3(model * vec4(aPos, 1.0));\n"
    "    Normal = mat3(transpose(inverse(model))) * aNormal;\n"
    "    gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
    "}\0";

const char* fragment_shader_src =
    "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec3 FragPos;\n"
    "in vec3 Normal;\n"
    "uniform vec3 lightPos;\n"
    "uniform vec3 viewPos;\n"
    "uniform vec3 objectColor;\n"
    "uniform vec3 lightColor;\n"
    "void main() {\n"
    "    // 环境光照\n"
    "    float ambientStrength = 0.2;\n"
    "    vec3 ambient = ambientStrength * lightColor;\n"
    "    \n"
    "    // 漫反射\n"
    "    vec3 norm = normalize(Normal);\n"
    "    vec3 lightDir = normalize(lightPos - FragPos);\n"
    "    float diff = max(dot(norm, lightDir), 0.0);\n"
    "    vec3 diffuse = diff * lightColor;\n"
    "    \n"
    "    vec3 result = (ambient + diffuse) * objectColor;\n"
    "    FragColor = vec4(result, 1.0);\n"
    "}\0";

// 编译着色器
unsigned int compile_shader(unsigned int type, const char* src) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);
    int success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::COMPILATION_FAILED\n%s\n", infoLog);
    }
    return shader;
}

unsigned int create_shader_program() {
    unsigned int vertexShader = compile_shader(GL_VERTEX_SHADER, vertex_shader_src);
    unsigned int fragmentShader = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_src);
    unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    int success;
    char infoLog[512];
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::PROGRAM::LINKING_FAILED\n%s\n", infoLog);
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

// 初始化赛道顶点数据（环形，每个分段两个三角形）
void init_track_mesh(unsigned int* VAO, unsigned int* VBO, unsigned int* EBO, int* indexCount) {
    int numSegments = TRACK_SEGMENTS;
    float innerR = TRACK_INNER_RADIUS;
    float outerR = TRACK_OUTER_RADIUS;
    float height = TRACK_HEIGHT;

    // 顶点数量：每个分段有 4 个角点，但相邻分段共享顶点，所以总顶点数 = (numSegments+1) * 2
    int numVertices = (numSegments + 1) * 2;
    Vec3* vertices = malloc(numVertices * sizeof(Vec3));
    Vec3* normals = malloc(numVertices * sizeof(Vec3));

    // 生成顶点位置和法线
    for (int i = 0; i <= numSegments; i++) {
        float angle = (float)i / numSegments * 2.0f * M_PI;
        float cosA = cosf(angle);
        float sinA = sinf(angle);

        // 内圈点
        float x_in = innerR * cosA;
        float z_in = innerR * sinA;
        // 外圈点
        float x_out = outerR * cosA;
        float z_out = outerR * sinA;

        // 为增加视觉效果，让赛道有轻微起伏（正弦波）
        float y_in = height * sinf(angle * 4.0f) * 0.5f;
        float y_out = height * sinf(angle * 4.0f) * 0.5f;

        vertices[i*2]     = vec3(x_in, y_in, z_in);
        vertices[i*2 + 1] = vec3(x_out, y_out, z_out);

        // 法线：简单指向正上方（平坦光照），但为了更好的视觉效果可以计算垂直方向
        normals[i*2]     = vec3(0.0f, 1.0f, 0.0f);
        normals[i*2 + 1] = vec3(0.0f, 1.0f, 0.0f);
    }

    // 索引：每个分段生成两个三角形（四边形分解）
    int numIndices = numSegments * 6; // 每个分段两个三角形，每个三角形3个索引
    unsigned int* indices = malloc(numIndices * sizeof(unsigned int));
    for (int i = 0; i < numSegments; i++) {
        int base = i * 6;
        // 三角形1：内圈i, 外圈i, 内圈i+1
        indices[base]     = i*2;
        indices[base + 1] = i*2 + 1;
        indices[base + 2] = (i+1)*2;
        // 三角形2：外圈i, 外圈i+1, 内圈i+1
        indices[base + 3] = i*2 + 1;
        indices[base + 4] = (i+1)*2 + 1;
        indices[base + 5] = (i+1)*2;
    }

    // 创建 VBO, VAO, EBO
    glGenVertexArrays(1, VAO);
    glGenBuffers(1, VBO);
    glGenBuffers(1, EBO);

    glBindVertexArray(*VAO);

    glBindBuffer(GL_ARRAY_BUFFER, *VBO);
    glBufferData(GL_ARRAY_BUFFER, numVertices * sizeof(Vec3) * 2, NULL, GL_STATIC_DRAW); // 位置+法线
    // 分别上传位置和法线（简单方式：交错存放）
    // 实际上我们分别上传会更清晰：先上传位置，再上传法线。但为简化，此处上传两次。
    // 更好的做法：使用结构体或分开的缓冲区。这里我们分两次调用 glBufferSubData。
    glBufferSubData(GL_ARRAY_BUFFER, 0, numVertices * sizeof(Vec3), vertices);
    glBufferSubData(GL_ARRAY_BUFFER, numVertices * sizeof(Vec3), numVertices * sizeof(Vec3), normals);

    // 位置属性
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), (void*)0);
    glEnableVertexAttribArray(0);
    // 法线属性
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), (void*)(numVertices * sizeof(Vec3)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, numIndices * sizeof(unsigned int), indices, GL_STATIC_DRAW);

    *indexCount = numIndices;

    free(vertices);
    free(normals);
    free(indices);
}

// 初始化赛车网格（简单立方体 + 轮子）
void init_car_mesh(unsigned int* VAO, unsigned int* VBO, unsigned int* EBO, int* indexCount) {
    // 顶点数据：位置和法线（一个立方体）
    float vertices[] = {
        // 位置 (x,y,z)              // 法线 (nx,ny,nz)
        // 前面
        -0.5f, -0.5f,  0.5f,         0.0f, 0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,         0.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,         0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,         0.0f, 0.0f, 1.0f,
        // 后面
        -0.5f, -0.5f, -0.5f,         0.0f, 0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,         0.0f, 0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,         0.0f, 0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,         0.0f, 0.0f, -1.0f,
        // 左面
        -0.5f, -0.5f, -0.5f,        -1.0f, 0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,        -1.0f, 0.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,        -1.0f, 0.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,        -1.0f, 0.0f, 0.0f,
        // 右面
         0.5f, -0.5f, -0.5f,         1.0f, 0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,         1.0f, 0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,         1.0f, 0.0f, 0.0f,
         0.5f,  0.5f, -0.5f,         1.0f, 0.0f, 0.0f,
        // 下面
        -0.5f, -0.5f, -0.5f,         0.0f, -1.0f, 0.0f,
         0.5f, -0.5f, -0.5f,         0.0f, -1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,         0.0f, -1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,         0.0f, -1.0f, 0.0f,
        // 上面
        -0.5f,  0.5f, -0.5f,         0.0f, 1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,         0.0f, 1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,         0.0f, 1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,         0.0f, 1.0f, 0.0f
    };

    unsigned int indices[] = {
         0, 1, 2,  0, 2, 3,  // 前面
         4, 5, 6,  4, 6, 7,  // 后面
         8, 9,10,  8,10,11,  // 左面
        12,13,14, 12,14,15,  // 右面
        16,17,18, 16,18,19,  // 下面
        20,21,22, 20,22,23   // 上面
    };

    glGenVertexArrays(1, VAO);
    glGenBuffers(1, VBO);
    glGenBuffers(1, EBO);

    glBindVertexArray(*VAO);

    glBindBuffer(GL_ARRAY_BUFFER, *VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // 位置属性 (layout=0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // 法线属性 (layout=1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    *indexCount = sizeof(indices) / sizeof(unsigned int);
}

// 处理输入
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_W: keys[0] = 1; break;
            case GLFW_KEY_S: keys[1] = 1; break;
            case GLFW_KEY_A: keys[2] = 1; break;
            case GLFW_KEY_D: keys[3] = 1; break;
            case GLFW_KEY_ESCAPE: keys[4] = 1; break;
        }
    } else if (action == GLFW_RELEASE) {
        switch (key) {
            case GLFW_KEY_W: keys[0] = 0; break;
            case GLFW_KEY_S: keys[1] = 0; break;
            case GLFW_KEY_A: keys[2] = 0; break;
            case GLFW_KEY_D: keys[3] = 0; break;
            case GLFW_KEY_ESCAPE: keys[4] = 0; break;
        }
    }
}

// 更新物理
void update_physics(float deltaTime) {
    // 加速/减速
    if (keys[0]) { // W
        car.speed += ACCELERATION * deltaTime;
        if (car.speed > MAX_SPEED) car.speed = MAX_SPEED;
    }
    if (keys[1]) { // S
        car.speed -= ACCELERATION * deltaTime;
        if (car.speed < -MAX_SPEED/2) car.speed = -MAX_SPEED/2; // 倒车限速
    }
    // 摩擦力
    car.speed *= FRICTION;
    if (fabs(car.speed) < 0.01f) car.speed = 0.0f;

    // 转向（只有速度不为零时才允许转向，模拟真实感）
    if (fabs(car.speed) > 0.1f) {
        float turn = 0.0f;
        if (keys[2]) turn = 1.0f;  // A
        if (keys[3]) turn = -1.0f; // D
        car.angle += turn * TURN_SPEED * deltaTime * (car.speed / MAX_SPEED); // 速度越快转向越敏感
    }

    // 更新方向向量
    car.direction = vec3(0.0f, 0.0f, 1.0f); // 初始指向 +Z
    rotate_vector_y(&car.direction, car.angle);

    // 移动位置
    car.position.x += car.direction.x * car.speed * deltaTime;
    car.position.z += car.direction.z * car.speed * deltaTime;

    // 简单碰撞：限制在环形赛道内
    float dist = sqrtf(car.position.x*car.position.x + car.position.z*car.position.z);
    if (dist > TRACK_OUTER_RADIUS) {
        // 推回至边界内
        float scale = TRACK_OUTER_RADIUS / dist;
        car.position.x *= scale;
        car.position.z *= scale;
        car.speed *= -0.5f; // 碰撞减速
    } else if (dist < TRACK_INNER_RADIUS) {
        float scale = TRACK_INNER_RADIUS / dist;
        car.position.x *= scale;
        car.position.z *= scale;
        car.speed *= -0.5f;
    }

    // 让车体随赛道高度起伏（简单效果：根据角度取正弦）
    float angle = atan2f(car.position.z, car.position.x);
    car.position.y = TRACK_HEIGHT * sinf(angle * 4.0f) * 0.5f; // 与赛道起伏同步
}

// 更新摄像机
void update_camera() {
    // 摄像机位于车后方 distance 距离，高度 height
    float distance = 8.0f;
    float height = 3.0f;
    Vec3 offset = vec3_mul(car.direction, -distance);
    offset.y = height;
    camera.position = vec3_add(car.position, offset);
    camera.target = car.position;
}

// 渲染场景
void render(unsigned int shaderProgram, unsigned int trackVAO, int trackIndexCount,
            unsigned int carVAO, int carIndexCount) {
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(shaderProgram);

    // 设置视图和投影矩阵
    float viewMatrix[16];
    float projMatrix[16];
    // 构建 lookAt 矩阵 (简化: 使用 gluLookAt 风格，但这里手动计算)
    // 使用数学库会更简洁，此处直接使用 glMatrixMode 的方式不适用于核心剖面，所以自己构建
    // 为了简化，我们使用内置的数学函数生成 lookAt 和 perspective 矩阵
    // 由于篇幅，这里使用近似方法：直接使用 GLM 风格但手动填充
    // 实际上更好的做法是包含一个简单的数学库，但这里我们手动设置几个常用矩阵函数
    // 为了简洁，我们省略具体实现，而是用 glUniform 传递预先计算好的矩阵
    // 注意：在核心剖面，我们必须自己提供矩阵。
    // 下面我们实现两个辅助函数来生成 lookAt 和 perspective 矩阵。

    // 由于代码已较长，这里使用一个简化的方式：假设摄像机固定，便于运行。
    // 但为了完整性，我们仍然给出正确的矩阵计算（但可能占用篇幅）。
    // 实际上，我们可以使用 glm 库，但题目要求尽量少依赖，所以手动实现。
    // 以下是一个简单的矩阵构造，读者可自行验证。

    // 投影矩阵 (透视)
    float aspect = (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT;
    float fov = 45.0f * M_PI / 180.0f;
    float nearPlane = 0.1f, farPlane = 100.0f;
    float tanHalfFov = tanf(fov / 2.0f);
    projMatrix[0] = 1.0f / (aspect * tanHalfFov);
    projMatrix[1] = 0.0f;
    projMatrix[2] = 0.0f;
    projMatrix[3] = 0.0f;
    projMatrix[4] = 0.0f;
    projMatrix[5] = 1.0f / tanHalfFov;
    projMatrix[6] = 0.0f;
    projMatrix[7] = 0.0f;
    projMatrix[8] = 0.0f;
    projMatrix[9] = 0.0f;
    projMatrix[10] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    projMatrix[11] = -1.0f;
    projMatrix[12] = 0.0f;
    projMatrix[13] = 0.0f;
    projMatrix[14] = -(2.0f * farPlane * nearPlane) / (farPlane - nearPlane);
    projMatrix[15] = 0.0f;

    // 视图矩阵 (lookAt)
    Vec3 up = vec3(0.0f, 1.0f, 0.0f);
    Vec3 f = vec3_normalize(vec3_sub(camera.target, camera.position));
    Vec3 s = vec3_normalize(vec3_cross(f, up));  // 需要实现叉乘
    Vec3 u = vec3_cross(s, f);

    // 实现叉乘
    Vec3 vec3_cross(Vec3 a, Vec3 b) {
        return vec3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
    }

    viewMatrix[0] = s.x;
    viewMatrix[1] = u.x;
    viewMatrix[2] = -f.x;
    viewMatrix[3] = 0.0f;
    viewMatrix[4] = s.y;
    viewMatrix[5] = u.y;
    viewMatrix[6] = -f.y;
    viewMatrix[7] = 0.0f;
    viewMatrix[8] = s.z;
    viewMatrix[9] = u.z;
    viewMatrix[10] = -f.z;
    viewMatrix[11] = 0.0f;
    viewMatrix[12] = -vec3_dot(s, camera.position);
    viewMatrix[13] = -vec3_dot(u, camera.position);
    viewMatrix[14] = vec3_dot(f, camera.position);
    viewMatrix[15] = 1.0f;

    // 设置 uniform
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, projMatrix);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, viewMatrix);

    // 光照位置和颜色
    glUniform3f(glGetUniformLocation(shaderProgram, "lightPos"), 20.0f, 20.0f, 20.0f);
    glUniform3f(glGetUniformLocation(shaderProgram, "viewPos"), camera.position.x, camera.position.y, camera.position.z);
    glUniform3f(glGetUniformLocation(shaderProgram, "lightColor"), 1.0f, 1.0f, 1.0f);

    // 绘制赛道
    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.3f, 0.7f, 0.3f); // 绿色
    float trackModel[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, trackModel);
    glBindVertexArray(trackVAO);
    glDrawElements(GL_TRIANGLES, trackIndexCount, GL_UNSIGNED_INT, 0);

    // 绘制赛车
    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 1.0f, 0.2f, 0.2f); // 红色
    // 赛车的模型矩阵：平移至 car.position，并旋转 car.angle
    float carModel[16] = {
        cosf(car.angle), 0.0f, sinf(car.angle), 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        -sinf(car.angle), 0.0f, cosf(car.angle), 0.0f,
        car.position.x, car.position.y, car.position.z, 1.0f
    };
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, carModel);
    glBindVertexArray(carVAO);
    glDrawElements(GL_TRIANGLES, carIndexCount, GL_UNSIGNED_INT, 0);
}

int main() {
    // 初始化 GLFW
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // Wayland 下不需要额外提示，GLFW 会自动选择

    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "3D Racing Game", NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // 隐藏鼠标

    // 初始化 OpenGL
    glEnable(GL_DEPTH_TEST);

    // 编译着色器
    unsigned int shaderProgram = create_shader_program();

    // 创建网格
    unsigned int trackVAO, trackVBO, trackEBO;
    int trackIndexCount;
    init_track_mesh(&trackVAO, &trackVBO, &trackEBO, &trackIndexCount);

    unsigned int carVAO, carVBO, carEBO;
    int carIndexCount;
    init_car_mesh(&carVAO, &carVBO, &carEBO, &carIndexCount);

    // 初始化赛车状态
    car.position = vec3(12.5f, 0.0f, 0.0f); // 放在赛道中间
    car.direction = vec3(0.0f, 0.0f, 1.0f);
    car.speed = 0.0f;
    car.angle = 0.0f;

    camera.distance = 8.0f;
    camera.height = 3.0f;

    // 主循环
    while (!glfwWindowShouldClose(window)) {
        float currentTime = (float)glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;
        if (deltaTime > 0.1f) deltaTime = 0.1f; // 防止卡顿时跳跃过大

        if (keys[4]) { // ESC
            glfwSetWindowShouldClose(window, 1);
        }

        update_physics(deltaTime);
        update_camera();

        render(shaderProgram, trackVAO, trackIndexCount, carVAO, carIndexCount);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 清理
    glDeleteVertexArrays(1, &trackVAO);
    glDeleteBuffers(1, &trackVBO);
    glDeleteBuffers(1, &trackEBO);
    glDeleteVertexArrays(1, &carVAO);
    glDeleteBuffers(1, &carVBO);
    glDeleteBuffers(1, &carEBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}
