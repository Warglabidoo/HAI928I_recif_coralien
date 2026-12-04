#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>
#include <glm/glm.hpp>

#include <cstdint>
#include <iostream>
#include <random>
#include <ctime>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Node.hpp"
#include "Shader.hpp"
#include "FastNoiseLite.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#ifndef SHADER_DIR
#define SHADER_DIR "shaders/"
#endif

struct App {
    bool regenerate = true; // génère le terrain à la première frame
    bool reloadShaders = false;
};

static void keyCallback(GLFWwindow* w, int key, int, int action, int) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(w));
    if (action != GLFW_PRESS) return;
    if (ImGui::GetIO().WantCaptureKeyboard) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
    if (key == GLFW_KEY_R) app->reloadShaders = true;
}

static void framebufferSizeCallback(GLFWwindow*, int w, int h) { glViewport(0, 0, w, h); }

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

    std::srand(std::time({}));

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

        FastNoiseLite::NoiseType noise1 = FastNoiseLite::NoiseType_OpenSimplex2;
        FastNoiseLite::NoiseType noise2 = FastNoiseLite::NoiseType_Cellular;

        Node root;
        Node terrainNode;
        terrainNode.mesh = &terrainMesh;
        terrainNode.material.mode = 1; // couleurs par hauteur/pente
        terrainNode.material.color = glm::vec3(0.80f, 0.74f, 0.58f);
        terrainNode.material.roughness = 0.f;
        root.addChild(&terrainNode);
        TerrainParams ParamsTerrain;
        // Node marker; // exemple de nœud enfant avec matériau PBR classique
        // marker.mesh = &sphereMesh;
        // marker.material.color = glm::vec3(0.9f, 0.2f, 0.2f);
        // marker.material.roughness = 0.3f;
        // marker.transform.position = glm::vec3(0.0f, 45.0f, 0.0f);
        // root.addChild(&marker);
        int longueur = 300;
        int largeur = 200;

        // ----------------------- CORAIL ----------------------------------

        std::vector<Node> Coraux(50);

        for(int i = 0; i < 50; i++){
            root.addChild(&Coraux[i]);
            Coraux[i].mesh = &sphereMesh;
            Coraux[i].material.color = glm::vec3(0.9f, 0.2f, 0.2f);
            float x = ((float)rand() / (float)RAND_MAX) * longueur;
            float z = ((float)rand() / (float)RAND_MAX) * largeur;
            float y = Mesh::getHeight(longueur, largeur, x, z, ParamsTerrain);

            Coraux[i].transform.position = glm::vec3(x, y, z);
        }

        Camera camera;
        double last = glfwGetTime();
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<int> distrib(0, 100000);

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

            if (ImGui::Button("Nouvelle seed")) {
                ParamsTerrain.seed1 = distrib(gen);
                ParamsTerrain.seed2 = distrib(gen);
                changed = true;
            }
            changed |= ImGui::SliderInt("Longueur terrain", &longueur, 100, 1000);
            changed |= ImGui::SliderInt("Largeur terrain", &largeur, 100, 1000);
            changed |= ImGui::SliderFloat("Profondeur 1ere bosse", &ParamsTerrain.height1, 0.f, 50.0f);
            changed |= ImGui::SliderFloat("Profondeur 2eme bosse", &ParamsTerrain.height2, 0.f, 50.0f);
            changed |= ImGui::SliderFloat("Profondeur 3eme bosse", &ParamsTerrain.height3, 0.f, 100.0f);
            changed |= ImGui::SliderFloat("Longueur 1ere bosse", &ParamsTerrain.length1, 0.f, 0.5f);
            changed |= ImGui::SliderFloat("Longueur 2eme bosse", &ParamsTerrain.length2, 0.f, 0.5f);
            changed |= ImGui::Combo("Bruit 1", (int*)&ParamsTerrain.noiseType1, "OpenSimplex2\0Cellular\0Perlin\0ValueCubic\0");
            changed |= ImGui::Combo("Bruit 2", (int*)&ParamsTerrain.noiseType2, "OpenSimplex2\0Cellular\0Perlin\0ValueCubic\0");
            if (changed) app.regenerate = true;
            ImGui::End();
            ParamsTerrain.length3 = 1.f - ParamsTerrain.length2 - ParamsTerrain.length1;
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
                terrainMesh = Mesh::terrainV2(longueur,largeur,ParamsTerrain);
                //terrainMesh = Mesh::terrain(200,200,pourcentage);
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
