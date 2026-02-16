#include "common.h"

void render(unsigned int shaderProgram, unsigned int trackVAO, int trackIndexCount,
            unsigned int carVAO, int carIndexCount) {
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(shaderProgram);

    float viewMatrix[16];
    float projMatrix[16];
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

    Vec3 up = vec3(0.0f, 1.0f, 0.0f);
    Vec3 f = vec3_normalize(vec3_sub(camera.target, camera.position));
    Vec3 s = vec3_normalize(vec3_cross(f, up));
    Vec3 u = vec3_cross(s, f);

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

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, projMatrix);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, viewMatrix);

    glUniform3f(glGetUniformLocation(shaderProgram, "lightPos"), 20.0f, 20.0f, 20.0f);
    glUniform3f(glGetUniformLocation(shaderProgram, "viewPos"), camera.position.x, camera.position.y, camera.position.z);
    glUniform3f(glGetUniformLocation(shaderProgram, "lightColor"), 1.0f, 1.0f, 1.0f);

    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.3f, 0.7f, 0.3f);
    float trackModel[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, trackModel);
    glBindVertexArray(trackVAO);
    glDrawElements(GL_TRIANGLES, trackIndexCount, GL_UNSIGNED_INT, 0);

    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 1.0f, 0.2f, 0.2f);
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
