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
    glm::vec3 center = glm::vec3(0.0f);    // center of the mesh's bounding box (model space)
    glm::vec3 tip = glm::vec3(0.0f);       // the mesh vertex that is the farthest from the pivot (used for the arm limits)
    bool movable = false;                  // true for the 10 joints (neck, shoulders, elbows, wrists, hips, knees)
    glm::mat4 R_local = glm::mat4(1.0f);   // rotation around the pivot
    glm::mat4 M_picking = glm::mat4(1.0f); // translation/rotation done by the mouse in Picking Mode (identity by default)
    glm::mat4 M_global = glm::mat4(1.0f);  // computed every frame
    glm::vec3 angles = glm::vec3(0.0f);    // total degrees rotated by the keys around X, Y, Z (for the rotation limits)
};

// A solid ellipsoid that the arms can't enter (rotation limits)
struct Obstacle
{
    glm::vec3 center;
    glm::vec3 radii;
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
        bool limitsOn = false;             // bonus: rotation limits
        std::vector<Obstacle> obstacles;   // torso, head and pelvis, built from the meshes in Load()
    public:
        // Loads every .ply of the folder and builds the hierarchy from the Rig Table
        void Load(const std::string& folder);

        // Index of the part whose mesh has this name (Mesh::GetName()), -1 if there is none
        int Find(const std::string& name) const;

        // M_global(part) = M_global(parent) * M_picking * T(pivot) * R_local * T(-pivot)
        void UpdateGlobals();

        // Draws all the parts: faces, and their edges on top. Globals must be up to date.
        void Draw(Shader& shader, const glm::mat4& view, const glm::mat4& proj) const;

        // Draws all the parts without wireframe, each with a unique ID color: (index + 1) encoded in RGB
        void DrawPicking(Shader& shader, const glm::mat4& view, const glm::mat4& proj) const;

        // Rotates the selected joint around axis (0 = X, 1 = Y, 2 = Z) by signedAngle degrees
        void RotateSelected(int axis, float signedAngle);

        // Picking Mode: the part (and its children, through M_global) is moved by the mouse.
        // The deltas are in world space and are converted to the part's parent space.
        void TranslatePicked(int index, const glm::vec3& worldDelta);
        // Rotation around the part's current center, around worldAxis
        void RotatePicked(int index, const glm::vec3& worldAxis, float angleDeg);

        // Bonus: dynamic limits of an arm (side 0 = left, 1 = right), evaluated on the real pose (M_global must be up to date).
        // 0 = a valid pose, a bigger value is a worse pose: the arm enters the body / the head, or a joint is over its limit
        float ArmLimitsCost(int side) const;

        void ResetPicking();               // M_picking = identity for all the parts: they return to their places

        // Back to the first load: no joint rotations and no picking transformations
        void Reset();
};
