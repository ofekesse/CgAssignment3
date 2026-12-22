#pragma once

#include <glm/glm.hpp>

#include <Mesh.h>
#include <Shader.h>

#include <memory>
#include <string>
#include <vector>

// One node of AL's hierarchy
struct Part
{
    Mesh* mesh = nullptr;
    int parent = -1;                       // index in ALRig::parts, -1 for the root (pelvis)
    glm::vec3 pivot = glm::vec3(0.0f);     // joint pivot in AL's model space (0,0,0 for rigid parts)
    bool movable = false;                  // true for the 10 joints (neck, shoulders, elbows, wrists, hips, knees)
    glm::mat4 R_local = glm::mat4(1.0f);   // rotation around the pivot
    glm::mat4 M_picking = glm::mat4(1.0f); // picking transformation (identity by default)
    glm::mat4 M_global = glm::mat4(1.0f);  // computed every frame
};

class ALRig
{
    public:
        std::vector<std::unique_ptr<Mesh>> meshes;
        std::vector<Part> parts;           // parents always come before their children

        // Keyboard state
        int selected = -1;                 // index of the selected joint part, -1 = none
        float stepAngle = 10.0f;           // degrees
        bool worldAxes = false;            // false = local axes, true = world axes
    public:
        // Loads every .ply of the folder and builds the hierarchy from the Rig Table
        void Load(const std::string& folder);

        // Index of the part whose mesh has this name (Mesh::GetName()), -1 if there is none
        int Find(const std::string& name) const;

        // M_global(part) = M_global(parent) * M_picking * T(pivot) * R_local * T(-pivot)
        void UpdateGlobals();

        // Draws all the parts: faces, and their edges on top. Globals must be up to date.
        void Draw(Shader& shader, const glm::mat4& view, const glm::mat4& proj) const;

        // Rotates the selected joint around axis (0 = X, 1 = Y, 2 = Z) by signedAngle degrees
        void RotateSelected(int axis, float signedAngle);

        // Back to the first load: no joint rotations
        void Reset();
};
