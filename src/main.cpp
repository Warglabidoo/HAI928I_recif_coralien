// Squelette minimal pour un projet de génération procédurale :
// fenêtre + caméra libre + shader PBR + graphe de scène + terrain régénérable.
//
// Touches : WASD/Espace/Ctrl (+Maj) déplacement | clic droit : regarder
//           G : nouvelle seed | R : recharger les shaders | Échap : quitter

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <cstdint>
#include <iostream>
#include <random>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Node.hpp"
#include "Noise.hpp"
#include "Shader.hpp"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#ifndef SHADER_DIR
#define SHADER_DIR "shaders/"
#endif

struct TerrainParams {
    uint32_t seed = 1337;
    int resolution = 256;
    float frequency = 4.0f;
    int octaves = 5;
    float lacunarity = 2.0f;
    float gain = 0.5f;
    glm::vec3 size{200.0f, 40.0f, 200.0f};
};

struct App {
    bool regenerate = true; // génère le terrain à la première frame
    bool reloadShaders = false;
    TerrainParams terrain;
};

static void keyCallback(GLFWwindow* w, int key, int, int action, int) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(w));
    if (action != GLFW_PRESS) return;
    if (ImGui::GetIO().WantCaptureKeyboard) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
    if (key == GLFW_KEY_R) app->reloadShaders = true;
    if (key == GLFW_KEY_G) {
        app->terrain.seed = std::random_device{}();
        app->regenerate = true;
    }
}

static void framebufferSizeCallback(GLFWwindow*, int w, int h) { glViewport(0, 0, w, h); }

static Mesh buildTerrain(const TerrainParams& p) {
    auto heights = noise::heightmap(p.resolution, p.resolution, p.seed, p.frequency, p.octaves,
                                    p.lacunarity, p.gain);
    Mesh m = Mesh::heightfield(p.resolution, p.resolution, heights, p.size, 8.0f);
    m.upload();
    return m;
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Erreur d'initialisation de GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Procgen", nullptr, nullptr);
    if (!window) {
        std::cerr << "Impossible de créer la fenêtre (OpenGL 3.3 requis)\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Erreur d'initialisation de GLEW\n";
        glfwTerminate();
        return -1;
    }

    App app;
    glfwSetWindowUserPointer(window, &app);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glClearColor(0.55f, 0.70f, 0.90f, 1.0f);
    {
        int fw, fh;
        glfwGetFramebufferSize(window, &fw, &fh);
        glViewport(0, 0, fw, fh);
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Tout ce qui possède des ressources GL vit dans ce bloc : il est détruit
    // avant glfwTerminate().
    {
        Shader shader;
        if (!shader.load(SHADER_DIR "vertex.glsl", SHADER_DIR "fragment.glsl")) {
            std::cerr << "Échec du chargement des shaders\n";
            glfwTerminate();
            return -1;
        }

        // --- Scène ---
        Mesh terrainMesh;
        Mesh sphereMesh = Mesh::sphere(3.0f, 32);
        sphereMesh.upload();
        float pourcentage = 0.2f;
        // terrainMesh = Mesh::terrain(200,200,pourcentage);
        // terrainMesh.upload();


        Node root;
        Node terrainNode;
        terrainNode.mesh = &terrainMesh;
        terrainNode.material.mode = 1; // couleurs par hauteur/pente
        terrainNode.material.color = glm::vec3(0.9f, 0.2f, 0.2f);
        terrainNode.material.roughness = 0.3f;
        root.addChild(&terrainNode);

        // Node marker; // exemple de nœud enfant avec matériau PBR classique
        // marker.mesh = &sphereMesh;
        // marker.material.color = glm::vec3(0.9f, 0.2f, 0.2f);
        // marker.material.roughness = 0.3f;
        // marker.transform.position = glm::vec3(0.0f, 45.0f, 0.0f);
        // root.addChild(&marker);

        Camera camera;
        double last = glfwGetTime();

        while (!glfwWindowShouldClose(window)) {
            double now = glfwGetTime();
            float dt = float(now - last);
            last = now;
            glfwPollEvents();

            bool uiCapture = false;
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            ImGui::Begin("Terrain");
            bool changed = false;
            int seed = (int)app.terrain.seed;
            // changed |= ImGui::InputInt("seed", &seed);
            // app.terrain.seed = (uint32_t)seed;
            // changed |= ImGui::SliderFloat("frequency", &app.terrain.frequency, 0.5f, 16.0f);
            // changed |= ImGui::SliderInt("octaves", &app.terrain.octaves, 1, 10);
            // changed |= ImGui::SliderFloat("lacunarity", &app.terrain.lacunarity, 1.0f, 4.0f);
            // changed |= ImGui::SliderFloat("gain", &app.terrain.gain, 0.1f, 0.9f);
            // changed |= ImGui::SliderFloat("height", &app.terrain.size.y, 1.0f, 100.0f);
            changed |= ImGui::SliderFloat("pourcentage", &pourcentage, 0.f, 1.0f);
            if (changed) app.regenerate = true;
            ImGui::End();
            uiCapture = ImGui::GetIO().WantCaptureMouse || ImGui::GetIO().WantCaptureKeyboard;
            camera.update(window, dt, !uiCapture);

            if (app.reloadShaders) {
                app.reloadShaders = false;
                if (shader.load(SHADER_DIR "vertex.glsl", SHADER_DIR "fragment.glsl"))
                    std::cout << "Shaders rechargés\n";
            }
            if (app.regenerate) {
                app.regenerate = false;
                //terrainMesh = buildTerrain(app.terrain); // l'ancien mesh est libéré (move-assign)
                terrainMesh = Mesh::terrain(200,200,pourcentage);
                //terrainMesh = Mesh::sphere(200,200);
                if (terrainMesh.uploaded() == false){
                    terrainMesh.upload();
                }
            }

            int w, h;
            glfwGetFramebufferSize(window, &w, &h);
            if (w == 0 || h == 0) { glfwSwapBuffers(window); continue; } // fenêtre minimisée
            glm::mat4 viewProj = camera.projection(float(w) / float(h)) * camera.view();

            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            shader.use();
            shader.setVec3("uCamPos", camera.position);
            drawNode(root, glm::mat4(1.0f), viewProj, shader);

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}
