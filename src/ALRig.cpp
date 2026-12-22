#include <ALRig.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>

#include <algorithm>
#include <cmath>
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

    // Rotation limits (bonus), in degrees, for the total rotation around the joint's X, Y, Z.
    // Mirrored joints (R side) flip the sign of the Z range (see LimitsFor).
    // The arms don't use these ranges: they have dynamic limits (ALRig::ArmLimitsCost).
    struct Limits { glm::vec3 min, max; };

    Limits LimitsFor(const std::string& name)
    {
        bool right = name.back() == 'R';
        Limits l;
        if (name == "face")        l = { { -40, -70, -30 }, { 40, 70, 30 } };
        else if (name.compare(0, 5, "upleg") == 0)
                                   l = { { -120, -45, -20 }, { 30, 45, 45 } };
        else if (name.compare(0, 6, "lowleg") == 0)
                                   l = { { 0, 0, 0 }, { 130, 0, 0 } };            // knee bends backward only
        else                       l = { { -180, -180, -180 }, { 180, 180, 180 } };
        if (right && name.compare(0, 5, "upleg") == 0)
        {
            // Z: outward is negative for the right side
            float zmin = l.min.z, zmax = l.max.z;
            l.min.z = -zmax;
            l.max.z = -zmin;
        }
        return l;
    }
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

        // Center of the mesh's bounding box (used as the center of rotation in Picking Mode)
        const std::vector<float>& v = mesh->GetVertices();
        if (!v.empty())
        {
            glm::vec3 lo(1e30f), hi(-1e30f);
            for (size_t i = 0; i + 2 < v.size(); i += Mesh::FloatsPerVertex)
            {
                glm::vec3 pos(v[i], v[i + 1], v[i + 2]);
                lo = glm::min(lo, pos);
                hi = glm::max(hi, pos);
            }
            p.center = (lo + hi) * 0.5f;

            float farthest = -1.0f;
            for (size_t i = 0; i + 2 < v.size(); i += Mesh::FloatsPerVertex)
            {
                glm::vec3 pos(v[i], v[i + 1], v[i + 2]);
                if (glm::distance(pos, e.pivot) > farthest)
                {
                    farthest = glm::distance(pos, e.pivot);
                    p.tip = pos;
                }
            }
        }
        parts.push_back(p);
    }
    // Solids that the arms can't enter: ellipsoids from the bounding boxes of the torso (the coat without its shoulder pads),
    // the head and the pelvis
    auto ellipsoidOf = [this](const char* name, float halfWidthX)
    {
        const Part& p = parts[Find(name)];
        glm::vec3 lo(1e30f), hi(-1e30f);
        const std::vector<float>& v = p.mesh->GetVertices();
        for (size_t i = 0; i + 2 < v.size(); i += Mesh::FloatsPerVertex)
        {
            lo = glm::min(lo, glm::vec3(v[i], v[i + 1], v[i + 2]));
            hi = glm::max(hi, glm::vec3(v[i], v[i + 1], v[i + 2]));
        }
        Obstacle o{ (lo + hi) * 0.5f, (hi - lo) * 0.5f };
        if (halfWidthX > 0.0f) o.radii.x = halfWidthX;
        return o;
    };
    obstacles.push_back(ellipsoidOf("coat", 1.0f));
    obstacles.push_back(ellipsoidOf("face", 0.0f));
    obstacles.push_back(ellipsoidOf("pelvis", 0.0f));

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
    shader.SetUniform1i("u_PickingMode", 0);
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

void ALRig::DrawPicking(Shader& shader, const glm::mat4& view, const glm::mat4& proj) const
{
    shader.SetUniform1i("u_PickingMode", 1);
    for (size_t i = 0; i < parts.size(); i++)
    {
        unsigned int id = (unsigned int) i + 1;  // 0 (black) is the background
        glm::vec4 color((id & 0xFF) / 255.0f, ((id >> 8) & 0xFF) / 255.0f, ((id >> 16) & 0xFF) / 255.0f, 1.0f);
        shader.SetUniform4f("u_Color", color);
        shader.SetUniformMat4f("u_MVP", proj * view * parts[i].M_global);
        parts[i].mesh->Draw();
    }
    shader.SetUniform1i("u_PickingMode", 0);
}

void ALRig::RotateSelected(int axis, float signedAngle)
{
    if (selected < 0) return;
    Part& p = parts[selected];

    // Rotation limits: a step that would pass the limit of the joint is ignored
    const std::string& jointName = p.mesh->GetName();
    bool isArm = jointName.compare(0, 5, "uparm") == 0 || jointName.compare(0, 6, "lowarm") == 0 || jointName.compare(0, 4, "hand") == 0;
    if (limitsOn && isArm)
    {
        // Dynamic limits: try the step on the real pose, and undo it if it makes the pose worse
        int side = (jointName.back() == 'R') ? 1 : 0;
        glm::mat4 oldRotation = p.R_local;
        UpdateGlobals();
        float oldCost = ArmLimitsCost(side);

        glm::vec3 axisVec(0.0f);
        axisVec[axis] = 1.0f;
        glm::mat4 step = glm::rotate(glm::mat4(1.0f), glm::radians(signedAngle), axisVec);
        if (!worldAxes)
        {
            p.R_local = p.R_local * step;
        }
        else
        {
            glm::mat4 Rp = (p.parent >= 0) ? glm::mat4(glm::mat3(parts[p.parent].M_global)) : glm::mat4(1.0f);
            p.R_local = glm::inverse(Rp) * step * Rp * p.R_local;
        }
        UpdateGlobals();
        float newCost = ArmLimitsCost(side);

        // A valid pose is always accepted. An invalid pose is accepted only if it is better than the previous one
        // (so a pose that was reached with the limits off never traps the arm)
        if (newCost > 1e-3f && newCost >= oldCost - 1e-4f)
        {
            p.R_local = oldRotation;
            UpdateGlobals();
            std::cout << "Rotation limit reached for " << jointName << std::endl;
        }
        return;
    }
    if (limitsOn)
    {
        Limits l = LimitsFor(p.mesh->GetName());
        float next = p.angles[axis] + signedAngle;
        if (next < l.min[axis] - 1e-3f || next > l.max[axis] + 1e-3f)
        {
            std::cout << "Rotation limit reached for " << p.mesh->GetName() << std::endl;
            return;
        }
    }
    p.angles[axis] += signedAngle;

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

float ALRig::ArmLimitsCost(int side) const
{
    const char* suffix = side == 0 ? "L" : "R";
    const Part& upper = parts[Find(std::string("uparm") + suffix)];
    const Part& lower = parts[Find(std::string("lowarm") + suffix)];
    const Part& hand = parts[Find(std::string("hand") + suffix)];

    float cost = 0.0f;
    auto overshoot = [](float x, float lo, float hi) { return std::max(0.0f, std::max(lo - x, x - hi)); };

    // 1. The arm doesn't enter the torso, the head or the pelvis.
    // Points along the arm, with the thickness of the arm around each point (added to the radii of the solids)
    struct Sample { glm::vec3 position; float thickness; };
    Sample samples[] = {
        { glm::vec3(upper.M_global * glm::vec4((upper.pivot + lower.pivot) * 0.5f, 1.0f)), 0.30f },   // middle of the upper arm
        { glm::vec3(lower.M_global * glm::vec4(lower.pivot, 1.0f)), 0.28f },                           // elbow
        { glm::vec3(lower.M_global * glm::vec4((lower.pivot + hand.pivot) * 0.5f, 1.0f)), 0.28f },     // middle of the forearm
        { glm::vec3(hand.M_global * glm::vec4(hand.pivot, 1.0f)), 0.22f },                             // wrist
        { glm::vec3(hand.M_global * glm::vec4(hand.center, 1.0f)), 0.32f },                            // hand
        { glm::vec3(hand.M_global * glm::vec4(hand.tip, 1.0f)), 0.15f },                               // fingertips
    };
    float penetration = 0.0f;
    for (const Obstacle& o : obstacles)
    {
        for (const Sample& sample : samples)
        {
            float d = glm::length((sample.position - o.center) / (o.radii + glm::vec3(sample.thickness)));
            penetration = std::max(penetration, 1.0f - d);   // > 0 when the point is inside the solid
        }
    }
    cost += penetration * 100.0f;

    // 2. Shoulder: twist around the arm's own axis is limited, and the arm can't swing too far backward.
    // The rotation is split into a swing and a twist around the arm axis (a: shoulder -> elbow)
    {
        glm::vec3 a = glm::normalize(lower.pivot - upper.pivot);
        glm::quat q = glm::quat_cast(glm::mat3(upper.R_local));
        float twist = glm::degrees(2.0f * std::atan2(glm::dot(glm::vec3(q.x, q.y, q.z), a), q.w));
        if (twist > 180.0f) twist -= 360.0f;
        if (twist < -180.0f) twist += 360.0f;
        cost += overshoot(twist, -90.0f, 90.0f);

        glm::vec3 d = glm::mat3(upper.R_local) * a;    // where the upper arm points, in the torso's space
        float backward = glm::degrees(std::asin(glm::clamp(-d.z, -1.0f, 1.0f)));  // positive = behind the body
        cost += overshoot(backward, -180.0f, 53.0f);
    }

    // 3. Elbow and wrist: the angles are taken from the real rotation (R = Rx * Ry * Rz), not from the sum of the key steps
    auto euler = [](const glm::mat4& R, float& x, float& y, float& z)
    {
        glm::extractEulerAngleXYZ(R, x, y, z);
        x = glm::degrees(x); y = glm::degrees(y); z = glm::degrees(z);
    };
    float x, y, z;
    euler(lower.R_local, x, y, z);   // the elbow bends only forward
    cost += overshoot(x, -150.0f, 0.0f) + overshoot(y, -60.0f, 60.0f) + overshoot(z, -5.0f, 5.0f);
    euler(hand.R_local, x, y, z);
    cost += overshoot(x, -70.0f, 70.0f) + overshoot(y, -45.0f, 45.0f) + overshoot(z, -40.0f, 40.0f);

    return cost;
}

void ALRig::TranslatePicked(int index, const glm::vec3& worldDelta)
{
    Part& p = parts[index];
    glm::mat4 Gp = (p.parent >= 0) ? parts[p.parent].M_global : glm::mat4(1.0f);
    // Express the world displacement in the parent's coordinate system
    glm::vec3 d = glm::inverse(glm::mat3(Gp)) * worldDelta;
    p.M_picking = glm::translate(glm::mat4(1.0f), d) * p.M_picking;
}

void ALRig::RotatePicked(int index, const glm::vec3& worldAxis, float angleDeg)
{
    Part& p = parts[index];
    glm::mat4 Gp = (p.parent >= 0) ? parts[p.parent].M_global : glm::mat4(1.0f);
    // The part's current center in world space
    glm::vec3 c = glm::vec3(p.M_global * glm::vec4(p.center, 1.0f));
    glm::mat4 W = glm::translate(glm::mat4(1.0f), c)
                * glm::rotate(glm::mat4(1.0f), glm::radians(angleDeg), glm::normalize(worldAxis))
                * glm::translate(glm::mat4(1.0f), -c);
    // M_global' = W * M_global  <=>  M_picking' = Gp^-1 * W * Gp * M_picking
    p.M_picking = glm::inverse(Gp) * W * Gp * p.M_picking;
}

void ALRig::ResetPicking()
{
    for (Part& p : parts) p.M_picking = glm::mat4(1.0f);
}

void ALRig::Reset()
{
    for (Part& p : parts)
    {
        p.R_local = glm::mat4(1.0f);
        p.M_picking = glm::mat4(1.0f);
        p.angles = glm::vec3(0.0f);
    }
}
