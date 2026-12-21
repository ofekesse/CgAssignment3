#pragma once

#include <Debugger.h>
#include <VertexBuffer.h>
#include <VertexBufferLayout.h>
#include <IndexBuffer.h>
#include <VertexArray.h>

#include <memory>
#include <string>
#include <vector>

// A shape that is loaded from a mesh file (ASCII .ply), ready to be drawn with glDrawElements.
// Every vertex is stored like the vertices in main.cpp: position (3), color (3), texCoord (2).
// The mesh files have no texture, so texCoord is always (0, 0): draw them with a white texture.
class Mesh
{
    private:
        std::string m_Filepath;
        std::string m_Name;                    // File name without the extension, for example: "handL"
        std::vector<float> m_Vertices;         // 8 floats per vertex
        std::vector<unsigned int> m_Indices;   // 3 indices per triangle

        // Held by pointers, so a Mesh can't be copied by mistake (a copy would delete the same buffers twice)
        std::unique_ptr<VertexArray> m_VA;
        std::unique_ptr<VertexBuffer> m_VB;
        std::unique_ptr<IndexBuffer> m_IB;
    public:
        Mesh(const std::string& filepath);

        void Bind() const;
        void Unbind() const;

        // Draw the mesh as filled triangles. Set the shader uniforms (u_MVP, u_Color, ...) before calling
        void Draw() const;

        // Draw only the edges of the mesh's triangles (wireframe), to make its shape visible.
        // Call it right after Draw() with the same u_MVP, so the wireframe always stays on its mesh.
        // The lines get u_Color multiplied by the mesh colors, so set u_Color to black before calling
        void DrawWireframe() const;

        // Number of indices to pass to glDrawElements
        inline unsigned int GetCount() const { return (unsigned int) m_Indices.size(); }

        inline const std::string& GetName() const { return m_Name; }
        inline const std::vector<float>& GetVertices() const { return m_Vertices; }
        inline const std::vector<unsigned int>& GetIndices() const { return m_Indices; }

        // Number of floats per vertex in GetVertices(): position (3), color (3), texCoord (2)
        static constexpr unsigned int FloatsPerVertex = 8;

        // Load all the mesh files (.ply) of a folder, sorted by their file names
        static std::vector<std::unique_ptr<Mesh>> LoadFolder(const std::string& folderPath);
    private:
        bool LoadPLY(const std::string& filepath);
};
