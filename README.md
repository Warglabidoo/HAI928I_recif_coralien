# procgen : base OpenGL pour génération procédurale

Refactor du moteur de jeu de course : on ne garde que le socle générique.

## Build
```
cmake -B build && cmake --build build && ./build/procgen
# avec panneau de réglages :
cmake -B build -DUSE_IMGUI=ON -DIMGUI_DIR=/chemin/vers/imgui
```
Dépendances : OpenGL 3.3, GLEW, GLFW3, GLM. Touches : WASD/Espace/Ctrl (+Maj), clic droit pour regarder,
**G** nouvelle seed, **R** recharge les shaders, Échap quitte.

## Structure
| Fichier | Rôle | Origine |
|---|---|---|
| `Shader` | compile/link, check d'erreurs, cache d'uniforms, rechargement à chaud | `shader.cpp` |
| `Texture` | `loadDDS`, `createTexture2D` (textures procédurales) | `texture.cpp` |
| `Mesh` | buffers GL, normales/tangentes, `heightfield()`, `sphere()`, `bounds()/recenter()` | `Mesh.cpp` + `calculerCentreMesh/recentrerMesh` |
| `Node`, `Transform` | graphe de scène + matériau, `drawNode()` | `Node.cpp` + `SceneRender` |
| `Camera` | caméra libre | nouvelle (l'ancienne suivait la voiture) |
| `ObjLoader` | OBJ multi-objets (optionnel : props) | `openOBJ` |
| `Noise.hpp` | Perlin + fBm + heightmap (point de départ) | nouveau |
| `shaders/` | PBR GGX + mode terrain (hauteur/pente) | `*_shader.glsl` |

## Supprimé (spécifique au jeu)
`globals.cpp` en entier, `Car`/`Map`/`Ressort`, physique et collisions (`updatePosition`, `collisionTerrain`...),
meubles de circuit (road/corner/quarterpipe/pillar/checkpoint), meilleurs temps CSV, volant/accélération,
loader BMP, `worldPenche`, HUD, tout le code commenté.

## Bugs corrigés au passage
- `computeNormals` : n'effaçait pas `normals` (doublons à chaque `setupMesh`), dupliquait tous les sommets (normales plates)
  et `computeTangents` plantait sans UV. Maintenant : normales lisses sur sommets partagés, fallback de tangente.
- `Mesh::sphere` : triangles orientés vers l'intérieur. Corrigé (testé), normales analytiques.
- Mesh non RAII (fuites GL, copie dangereuse) → move-only, libération dans le destructeur, `upload()` rappelable
  (régénération à chaud du terrain).
- Normales dans le shader : `mat3(model)` faux avec échelle non uniforme (terrain étiré) → matrice normale.
- PBR : `roughness` utilisé directement comme alpha et k de Smith → `a = r²`, `k = (r+1)²/8`.
- `LoadShaders` : statut de compilation non vérifié, fragment manquant ignoré, `getchar()` bloquant.
- `loadDDS` : texture noire si une seule mipmap (filtre par défaut incomplet), taille du buffer devinée (`linearSize*2`).
- `SceneRender` : `glGetUniformLocation` à chaque nœud/frame, déréférencement d'un `GLuint*` nul si pas de texture.
- Boucle : `deltaTime` calculé avant le sleep (faux) → vsync + dt simple.

## Pour étendre
- Terrain par chunks : appeler `Mesh::heightfield` par tuile, un `Node` par tuile (le `scalar` sert au biome).
- Autre attribut par sommet (humidité, biome) : `Mesh::scalars` est le seul canal libre ; en ajouter un = un VBO de plus dans `upload()` et un `layout(location=5)`.
- Mesh modifié après upload : `computeNormals()` puis `upload()`.
