#pragma once
#include "Mesh.hpp"
#include <map>
#include <string>

// Charge un .obj (optionnel : utile pour des props à instancier : arbres, rochers...).
// Retourne un Mesh par objet/groupe ("o"/"g"), indexé et dédupliqué (v/vt/vn).
// Aucun appel GL ici : appelez mesh.upload() une fois le contexte créé.
// Pour réutiliser l'ancien "recentrage" : mesh.recenter().
std::map<std::string, Mesh> loadOBJ(const std::string& path);
