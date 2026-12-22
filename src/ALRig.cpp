#include <ALRig.h>

#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <stdexcept>

namespace
{
    struct RigEntry
    {
        const char* name;
        const char* parent;   // nullptr for the root
        glm::vec3 pivot;
        bool movable;
    };

    // The Rig Table, ordered so that every parent appears before its children
    const RigEntry kRig[] = {
        { "pelvis",    nullptr,    { 0, 0, 0 }, false },
        { "coat",      "pelvis",   { 0, 0, 0 }, false },
        { "shirt",     "coat",     { 0, 0, 0 }, false },
        { "tie",       "coat",     { 0, 0, 0 }, false },
        { "buttons",   "coat",     { 0, 0, 0 }, false },
        { "face",      "coat",     { 0.00f, 1.00f, -0.10f }, true },   // H   neck
        { "hair",      "face",     { 0, 0, 0 }, false },
        { "hat",       "face",     { 0, 0, 0 }, false },
        { "band",      "face",     { 0, 0, 0 }, false },
        { "eyewhiteL", "face",     { 0, 0, 0 }, false },
        { "eyewhiteR", "face",     { 0, 0, 0 }, false },
        { "irisL",     "eyewhiteL",{ 0, 0, 0 }, false },
        { "irisR",     "eyewhiteR",{ 0, 0, 0 }, false },
        { "pupilL",    "irisL",    { 0, 0, 0 }, false },
        { "pupilR",    "irisR",    { 0, 0, 0 }, false },
        { "uparmL",    "coat",     {  1.28f,  0.50f, -0.36f }, true }, // 1   left shoulder
        { "uparmR",    "coat",     { -1.28f,  0.50f, -0.36f }, true }, // 2   right shoulder
        { "lowarmL",   "uparmL",   {  2.08f,  0.09f, -0.44f }, true }, // 3   left elbow
        { "lowarmR",   "uparmR",   { -2.08f,  0.09f, -0.44f }, true }, // 4   right elbow
        { "sleaveL",   "lowarmL",  { 0, 0, 0 }, false },
        { "sleaveR",   "lowarmR",  { 0, 0, 0 }, false },
        { "handL",     "lowarmL",  {  2.27f, -0.61f,  0.25f }, true }, // 5   left wrist
        { "handR",     "lowarmR",  { -2.27f, -0.61f,  0.25f }, true }, // 6   right wrist
        { "uplegL",    "pelvis",   {  0.42f, -1.25f, -0.05f }, true }, // 7   left hip
        { "uplegR",    "pelvis",   { -0.42f, -1.25f, -0.05f }, true }, // 8   right hip
        { "lowlegL",   "uplegL",   {  0.88f, -2.01f,  0.24f }, true }, // 9   left knee
        { "lowlegR",   "uplegR",   { -0.88f, -2.01f,  0.24f }, true }, // 0   right knee
        { "shoe1L",    "lowlegL",  { 0, 0, 0 }, false },
        { "shoe1R",    "lowlegR",  { 0, 0, 0 }, false },
        { "shoe2L",    "shoe1L",   { 0, 0, 0 }, false },
        { "shoe2R",    "shoe1R",   { 0, 0, 0 }, false },
        { "shoe3L",    "shoe1L",   { 0, 0, 0 }, false },
        { "shoe3R",    "shoe1R",   { 0, 0, 0 }, false },
        { "shoe4L",    "shoe1L",   { 0, 0, 0 }, false },
        { "shoe4R",    "shoe1R",   { 0, 0, 0 }, false },
    };
}

void ALRig::Load(const std::string& folder)
{
    meshes = Mesh::LoadFolder(folder);

    // Build the parts in Rig Table order
    for (const RigEntry& e : kRig)
    {
        Mesh* mesh = nullptr;
        for (auto& m : meshes)
            if (m->GetName() == e.name) mesh = m.get();
        if (!mesh)
            throw std::runtime_error(std::string("ALRig: missing mesh file for part ") + e.name);

        Part p;
        p.mesh = mesh;
        p.parent = e.parent ? Find(e.parent) : -1;
        p.pivot = e.pivot;
        p.movable = e.movable;

        parts.push_back(p);
    }
    for (auto& m : meshes)
        if (Find(m->GetName()) < 0)
            std::cout << "Warning: mesh '" << m->GetName() << "' is not in the Rig Table, it will not be drawn" << std::endl;
}

int ALRig::Find(const std::string& name) const
{
    for (size_t i = 0; i < parts.size(); i++)
        if (parts[i].mesh->GetName() == name) return (int) i;
    return -1;
}

void ALRig::UpdateGlobals()
{
    for (Part& p : parts)  // parents come first
    {
        glm::mat4 parent = (p.parent >= 0) ? parts[p.parent].M_global : glm::mat4(1.0f);
        p.M_global = parent * p.M_picking
                   * glm::translate(glm::mat4(1.0f), p.pivot) * p.R_local * glm::translate(glm::mat4(1.0f), -p.pivot);
    }
}

void ALRig::Draw(Shader& shader, const glm::mat4& view, const glm::mat4& proj) const
{
    glm::vec4 white(1.0f, 1.0f, 1.0f, 1.0f);
    glm::vec4 black(0.0f, 0.0f, 0.0f, 1.0f);
    shader.SetUniform1i("u_Texture", 0);  // the meshes have no texture: the bound white texture is used
    for (const Part& p : parts)
    {
        // Same u_MVP for the faces and for the wireframe, so the wireframe stays on its part
        shader.SetUniformMat4f("u_MVP", proj * view * p.M_global);
        shader.SetUniform4f("u_Color", white);
        p.mesh->Draw();
        // u_Color is multiplied by the mesh colors, so black gives black edges
        shader.SetUniform4f("u_Color", black);
        p.mesh->DrawWireframe();
    }
}

void ALRig::RotateSelected(int axis, float signedAngle)
{
    if (selected < 0) return;
    Part& p = parts[selected];

    glm::vec3 axisVec(0.0f);
    axisVec[axis] = 1.0f; // axis = 0 X, 1 Y or 2 Z
    glm::mat4 step = glm::rotate(glm::mat4(1.0f), glm::radians(signedAngle), axisVec);

    if (!worldAxes)
    {
        // Local axes: R_local = R_local * R_step
        p.R_local = p.R_local * step;
    }
    else
    {
        // World axes: express the world axis in the joint's coordinate system
        // R_local = R_parent^-1 * R_step * R_parent * R_local, where R_parent is the rotation part of the parent's global matrix
        // (M_global is up to date from the last frame)
        glm::mat4 Rp = (p.parent >= 0) ? glm::mat4(glm::mat3(parts[p.parent].M_global)) : glm::mat4(1.0f);
        p.R_local = glm::inverse(Rp) * step * Rp * p.R_local;
    }
}

void ALRig::Reset()
{
    for (Part& p : parts)
        p.R_local = glm::mat4(1.0f);
}
