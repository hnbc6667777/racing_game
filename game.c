#include "common.h"

// 全局变量定义
GLFWwindow* window;
Car car;
Camera camera;
float lastTime = 0.0f;
int keys[6] = {0}; // W,A,S,D,ESC 状态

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

void update_physics(float deltaTime) {
    if (keys[0]) { // W
        car.speed += ACCELERATION * deltaTime;
        if (car.speed > MAX_SPEED) car.speed = MAX_SPEED;
    }
    if (keys[1]) { // S
        car.speed -= ACCELERATION * deltaTime;
        if (car.speed < -MAX_SPEED/2) car.speed = -MAX_SPEED/2;
    }
    car.speed *= FRICTION;
    if (fabs(car.speed) < 0.01f) car.speed = 0.0f;

    if (fabs(car.speed) > 0.1f) {
        float turn = 0.0f;
        if (keys[2]) turn = 1.0f;
        if (keys[3]) turn = -1.0f;
        car.angle += turn * TURN_SPEED * deltaTime * (car.speed / MAX_SPEED);
    }

    car.direction = vec3(0.0f, 0.0f, 1.0f);
    rotate_vector_y(&car.direction, car.angle);

    car.position.x += car.direction.x * car.speed * deltaTime;
    car.position.z += car.direction.z * car.speed * deltaTime;

    float dist = sqrtf(car.position.x*car.position.x + car.position.z*car.position.z);
    if (dist > TRACK_OUTER_RADIUS) {
        float scale = TRACK_OUTER_RADIUS / dist;
        car.position.x *= scale;
        car.position.z *= scale;
        car.speed *= -0.5f;
    } else if (dist < TRACK_INNER_RADIUS) {
        float scale = TRACK_INNER_RADIUS / dist;
        car.position.x *= scale;
        car.position.z *= scale;
        car.speed *= -0.5f;
    }

    float angle = atan2f(car.position.z, car.position.x);
    car.position.y = TRACK_HEIGHT * sinf(angle * 4.0f) * 0.5f;
}

void update_camera() {
    float distance = 8.0f;
    float height = 3.0f;
    Vec3 offset = vec3_mul(car.direction, -distance);
    offset.y = height;
    camera.position = vec3_add(car.position, offset);
    camera.target = car.position;
}
