#ifndef COMMON_H
#define COMMON_H

#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#define GLFW_INCLUDE_NONE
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

// 全局变量声明（extern）
extern GLFWwindow* window;
extern Car car;
extern Camera camera;
extern float lastTime;
extern int keys[6]; // W,A,S,D,ESC 状态

// 向量函数声明
Vec3 vec3(float x, float y, float z);
Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_mul(Vec3 v, float s);
float vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);
Vec3 vec3_normalize(Vec3 v);
void rotate_vector_y(Vec3* v, float angle);

// 着色器函数声明
unsigned int compile_shader(unsigned int type, const char* src);
unsigned int create_shader_program();

// 网格初始化函数声明
void init_track_mesh(unsigned int* VAO, unsigned int* VBO, unsigned int* EBO, int* indexCount);
void init_car_mesh(unsigned int* VAO, unsigned int* VBO, unsigned int* EBO, int* indexCount);

// 物理和输入
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void update_physics(float deltaTime);
void update_camera();

// 渲染
void render(unsigned int shaderProgram, unsigned int trackVAO, int trackIndexCount,
            unsigned int carVAO, int carIndexCount);

#endif
