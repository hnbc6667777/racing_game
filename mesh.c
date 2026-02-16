#include "common.h"

void init_track_mesh(unsigned int* VAO, unsigned int* VBO, unsigned int* EBO, int* indexCount) {
    int numSegments = TRACK_SEGMENTS;
    float innerR = TRACK_INNER_RADIUS;
    float outerR = TRACK_OUTER_RADIUS;
    float height = TRACK_HEIGHT;

    int numVertices = (numSegments + 1) * 2;
    Vec3* vertices = malloc(numVertices * sizeof(Vec3));
    Vec3* normals = malloc(numVertices * sizeof(Vec3));

    for (int i = 0; i <= numSegments; i++) {
        float angle = (float)i / numSegments * 2.0f * M_PI;
        float cosA = cosf(angle);
        float sinA = sinf(angle);

        float x_in = innerR * cosA;
        float z_in = innerR * sinA;
        float x_out = outerR * cosA;
        float z_out = outerR * sinA;

        float y_in = height * sinf(angle * 4.0f) * 0.5f;
        float y_out = height * sinf(angle * 4.0f) * 0.5f;

        vertices[i*2]     = vec3(x_in, y_in, z_in);
        vertices[i*2 + 1] = vec3(x_out, y_out, z_out);

        normals[i*2]     = vec3(0.0f, 1.0f, 0.0f);
        normals[i*2 + 1] = vec3(0.0f, 1.0f, 0.0f);
    }

    int numIndices = numSegments * 6;
    unsigned int* indices = malloc(numIndices * sizeof(unsigned int));
    for (int i = 0; i < numSegments; i++) {
        int base = i * 6;
        indices[base]     = i*2;
        indices[base + 1] = i*2 + 1;
        indices[base + 2] = (i+1)*2;
        indices[base + 3] = i*2 + 1;
        indices[base + 4] = (i+1)*2 + 1;
        indices[base + 5] = (i+1)*2;
    }

    glGenVertexArrays(1, VAO);
    glGenBuffers(1, VBO);
    glGenBuffers(1, EBO);

    glBindVertexArray(*VAO);

    glBindBuffer(GL_ARRAY_BUFFER, *VBO);
    glBufferData(GL_ARRAY_BUFFER, numVertices * sizeof(Vec3) * 2, NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, numVertices * sizeof(Vec3), vertices);
    glBufferSubData(GL_ARRAY_BUFFER, numVertices * sizeof(Vec3), numVertices * sizeof(Vec3), normals);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), (void*)(numVertices * sizeof(Vec3)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, numIndices * sizeof(unsigned int), indices, GL_STATIC_DRAW);

    *indexCount = numIndices;

    free(vertices);
    free(normals);
    free(indices);
}

void init_car_mesh(unsigned int* VAO, unsigned int* VBO, unsigned int* EBO, int* indexCount) {
    float vertices[] = {
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f, 0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f, 0.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f, 0.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f, 0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  0.0f, 1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f, 0.0f
    };

    unsigned int indices[] = {
         0, 1, 2,  0, 2, 3,
         4, 5, 6,  4, 6, 7,
         8, 9,10,  8,10,11,
        12,13,14, 12,14,15,
        16,17,18, 16,18,19,
        20,21,22, 20,22,23
    };

    glGenVertexArrays(1, VAO);
    glGenBuffers(1, VBO);
    glGenBuffers(1, EBO);

    glBindVertexArray(*VAO);

    glBindBuffer(GL_ARRAY_BUFFER, *VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    *indexCount = sizeof(indices) / sizeof(unsigned int);
}
