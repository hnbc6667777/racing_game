#include "common.h"

int main() {
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "3D Racing Game", NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glEnable(GL_DEPTH_TEST);

    unsigned int shaderProgram = create_shader_program();

    unsigned int trackVAO, trackVBO, trackEBO;
    int trackIndexCount;
    init_track_mesh(&trackVAO, &trackVBO, &trackEBO, &trackIndexCount);

    unsigned int carVAO, carVBO, carEBO;
    int carIndexCount;
    init_car_mesh(&carVAO, &carVBO, &carEBO, &carIndexCount);

    car.position = vec3(12.5f, 0.0f, 0.0f);
    car.direction = vec3(0.0f, 0.0f, 1.0f);
    car.speed = 0.0f;
    car.angle = 0.0f;

    camera.distance = 8.0f;
    camera.height = 3.0f;

    lastTime = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float currentTime = (float)glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        if (keys[4]) {
            glfwSetWindowShouldClose(window, 1);
        }

        update_physics(deltaTime);
        update_camera();

        render(shaderProgram, trackVAO, trackIndexCount, carVAO, carIndexCount);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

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
