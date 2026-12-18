#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>
#include <glm/glm.hpp>

#include <cstdint>
#include <iostream>
#include <random>
#include <ctime>
#include <deque>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Node.hpp"
#include "Shader.hpp"
#include "FastNoiseLite.h"
#include "Coral.hpp"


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
        
        Node root;
        Node terrainNode;
        terrainNode.mesh = &terrainMesh;
        terrainNode.material.mode = 1; // couleurs par hauteur/pente
        root.addChild(&terrainNode);
        TerrainParams ParamsTerrain;
        // root.addChild(&marker);
        
        Mesh merMesh;
        Node merNode;
        merNode.mesh = &merMesh;
        merNode.material.color = glm::vec3(0.1, 0.1, 0.6);
        merNode.material.opacity = 0.6;
        root.addChild(&merNode);
        
        Mesh arrowsMesh;
        Node arrowsNode;
        arrowsNode.mesh = &arrowsMesh;
        arrowsNode.material.color = glm::vec3(0.1, 0.7, 0.1);
        root.addChild(&arrowsNode);
        
        // ----------------------- CORAIL ----------------------------------
        
        CoralColony colony;
        Node coralProto;
        coralProto.mesh = &sphereMesh;

        int nbCorail = 10;
        int addNbCoral = 0;

        std::vector<std::vector<int>> nbCoralGrid(ParamsTerrain.largeur, std::vector<int>(ParamsTerrain.longueur));
        /* corail1.max_depth = 70;
        corail1.ideal_depth = 20; */

        auto spawnAdults = [&](int n) {
            for (int i = 0; i < n; i++) {
                CoralInstance c;
                c.state  = CoralState::Adult;
                c.growth = 1.f;
                //c.timer  = 5.f + i;
                c.pos    = coralInstanciate(CoralType::ChiliPepper, ParamsTerrain, 100);
                colony.add(c);
            }
        };
        /* std::deque<Node> CorauxR(nbCorail);
        std::vector<CoralInstance> coraux(nbCorail);
        for (int i = 0; i < nbCorail; i++){
            CorauxR[i].mesh = &sphereMesh;
            CorauxR[i].material.color = glm::vec3(0.9f, 0.2f, 0.2f);
            root.addChild(&CorauxR[i]);
            coraux[i].node = &CorauxR[i];
        }*/

        Camera camera;
        double last = glfwGetTime();
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<int> distrib(0, 100000);
        float time = 0.f;
        bool sim = false;
        int speedSim = 1;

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
            bool waterFLow = false;
            if (ImGui::Button("Nouvelle seed")) {
                ParamsTerrain.seed1 = distrib(gen);
                ParamsTerrain.seed2 = distrib(gen);
                changed = true;
            }
            if (ImGui::Button("Lancer/pause simu")) {
                if (sim){
                    sim = false;
                }else{
                    sim = true;
                }
            }
            if (ImGui::Button("Calcul courant marin")) {
                waterFLow = true;
            }
            ImGui::SliderInt("Vitesse Simu", &speedSim, 1, 100);
            ImGui::InputInt("Ajouter des coraux", &addNbCoral);
            changed |= ImGui::SliderInt("Longueur terrain", &ParamsTerrain.longueur, 100, 1000);
            changed |= ImGui::SliderInt("Largeur terrain", &ParamsTerrain.largeur, 100, 1000);
            changed |= ImGui::SliderFloat("Profondeur 1ere bosse", &ParamsTerrain.height1, 0.f, 50.0f);
            changed |= ImGui::SliderFloat("Profondeur 2eme bosse", &ParamsTerrain.height2, 0.f, 50.0f);
            changed |= ImGui::SliderFloat("Profondeur 3eme bosse", &ParamsTerrain.height3, 0.f, 300.0f);
            changed |= ImGui::SliderFloat("Longueur 1ere bosse", &ParamsTerrain.length1, 0.f, 0.5f);
            changed |= ImGui::SliderFloat("Longueur 2eme bosse", &ParamsTerrain.length2, 0.f, 0.5f);
            changed |= ImGui::SliderFloat("Hauteur de la mer", &ParamsTerrain.sea_height, -10.f, 10.f);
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
                arrowsMesh = Mesh{};
                ParamsTerrain.grid.clear();
                //terrainMesh = buildTerrain(app.terrain); // l'ancien mesh est libéré (move-assign)
                terrainMesh = Mesh::terrainV2(ParamsTerrain);
                nbCoralGrid = std::vector<std::vector<int>>(ParamsTerrain.largeur, std::vector<int>(ParamsTerrain.longueur));
                //terrainMesh = Mesh::terrain(200,200,pourcentage);
                //terrainMesh = Mesh::sphere(200,200);
                if (terrainMesh.uploaded() == false){
                    terrainMesh.upload();
                }
                nbCoralGrid.assign(ParamsTerrain.largeur, std::vector<int>(ParamsTerrain.longueur, 0));

                colony.corals.clear();
                spawnAdults(10);
                colony.rebuildGrid(nbCoralGrid);



                /* for(int i = 0; i < nbCorail; i++){
                    coraux[i].node->transform.position = corail1.instanciate(ParamsTerrain, 100);
                    coraux[i].type = CoralType::ChiliPepper;
                    coraux[i].state = CoralState::Adult;
                    //CorauxR[i].transform.position = corail1.instanciate(ParamsTerrain, 100);
                    int posX = static_cast<int>(CorauxR[i].transform.position.x);
                    int posZ = static_cast<int>(CorauxR[i].transform.position.z);
                    nbCoralGrid[posZ][posX] += 1;
                } */
                merMesh = Mesh::mer(ParamsTerrain);
            }
            if (addNbCoral > 0){

                spawnAdults(addNbCoral);
                addNbCoral = 0;
                /* int nbCoraux = CorauxR.size();
                for(int i = 0; i < addNbCoral ; i++){
                    CorauxR.emplace_back();
                    CorauxR[nbCoraux + i].mesh = &sphereMesh;
                    CorauxR[nbCoraux + i].material.color = glm::vec3(0.9f, 0.2f, 0.2f);
                    root.addChild(&CorauxR[nbCoraux + i]);
                    CorauxR[nbCoraux + i].transform.position = corail1.instanciate(ParamsTerrain, 100);
                    int posX = static_cast<int>(CorauxR[nbCoraux + i].transform.position.x);
                    int posZ = static_cast<int>(CorauxR[nbCoraux + i].transform.position.z);
                    nbCoralGrid[posZ][posX] += 1;
                }
                nbCorail += addNbCoral;
                addNbCoral = 0; */
            }
            
            if (waterFLow){
                colony.rebuildGrid(nbCoralGrid);
                Mesh::waterFlow(ParamsTerrain, nbCoralGrid);
                arrowsMesh = Mesh::currentVectors(ParamsTerrain,1.f);
                if (arrowsMesh.uploaded() == false){
                    arrowsMesh.upload();
                }
                waterFLow = false;
            }

            //TODO : la simu n'est pas la meme suivant la speed
            time += dt;
            if (time >= 1.f && sim == true){
                colony.rebuildGrid(nbCoralGrid);
                Mesh::waterFlow(ParamsTerrain, nbCoralGrid);
                arrowsMesh = Mesh::currentVectors(ParamsTerrain,1.f);
                if (arrowsMesh.uploaded() == false){
                    arrowsMesh.upload();
                }
                colony.update(time * speedSim, ParamsTerrain);
                colony.removeDead();
                time = 0.f;
                std::cout << "update colony" << std::endl;
            }




            int w, h;
            glfwGetFramebufferSize(window, &w, &h);
            if (w == 0 || h == 0) { glfwSwapBuffers(window); continue; } // fenêtre minimisée
            glm::mat4 viewProj = camera.projection(float(w) / float(h)) * camera.view();

            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            shader.use();
            shader.setVec3("uCamPos", camera.position);
            drawNode(root, glm::mat4(1.0f), viewProj, shader);

            for (const auto& c : colony.corals) {
                coralProto.transform.position = c.pos;
                //coralProto.transform.scale = glm::vec3(0.3f + 0.7f * c.growth);
                coralProto.material.color =
                    c.state == CoralState::Larva    ? glm::vec3(0.9f, 0.9f, 0.3f) :
                    c.state == CoralState::Juvenile ? glm::vec3(0.9f, 0.6f, 0.2f) :
                    c.state == CoralState::Dead ? glm::vec3(0.f, 0.f, 0.f) :
                    c.state == CoralState::Skeleton ? glm::vec3(1.f, 1.f, 1.f) :
                                                      glm::vec3(0.9f, 0.2f, 0.2f);
                drawNode(coralProto, glm::mat4(1.f), viewProj, shader);
            }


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
