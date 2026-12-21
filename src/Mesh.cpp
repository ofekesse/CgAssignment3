#include <Mesh.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

// Read a single line without the line ending ("\n" or "\r\n")
static bool ReadLine(std::ifstream& stream, std::string& line)
{
    if (!std::getline(stream, line))
    {
        return false;
    }

    while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
    {
        line.pop_back();
    }
    return true;
}

Mesh::Mesh(const std::string& filepath)
    : m_Filepath(filepath), m_Name(std::filesystem::path(filepath).stem().string())
{
    // On failure the mesh stays empty, so drawing it draws nothing
    if (!LoadPLY(filepath))
    {
        m_Vertices.clear();
        m_Indices.clear();
    }

    // Generate VAO, VBO, EBO (the VAO is bound first, so the buffers of other meshes are not affected)
    m_VA = std::make_unique<VertexArray>();
    m_VA->Bind();
    m_VB = std::make_unique<VertexBuffer>(m_Vertices.data(), (unsigned int) (m_Vertices.size() * sizeof(float)));
    m_IB = std::make_unique<IndexBuffer>(m_Indices.data(), (unsigned int) (m_Indices.size() * sizeof(unsigned int)));

    VertexBufferLayout layout;
    layout.Push<float>(3);  // positions
    layout.Push<float>(3);  // colors
    layout.Push<float>(2);  // texCoords
    m_VA->AddBuffer(*m_VB, layout);

    Unbind();
}

void Mesh::Bind() const
{
    m_VA->Bind();
    m_IB->Bind();
}

void Mesh::Unbind() const
{
    m_VA->Unbind();
    m_VB->Unbind();
    m_IB->Unbind();
}

void Mesh::Draw() const
{
    Bind();

    // The filled triangles are pushed a bit backward in the Depth Buffer, so a wireframe can be drawn in front of them
    GLCall(glEnable(GL_POLYGON_OFFSET_FILL));
    GLCall(glPolygonOffset(1.0f, 1.0f));
    GLCall(glDrawElements(GL_TRIANGLES, GetCount(), GL_UNSIGNED_INT, nullptr));
    GLCall(glDisable(GL_POLYGON_OFFSET_FILL));
}

void Mesh::DrawWireframe() const
{
    Bind();

    // Draw the same triangles as lines instead of filled triangles
    GLCall(glPolygonMode(GL_FRONT_AND_BACK, GL_LINE));
    GLCall(glDrawElements(GL_TRIANGLES, GetCount(), GL_UNSIGNED_INT, nullptr));
    GLCall(glPolygonMode(GL_FRONT_AND_BACK, GL_FILL));
}

// Minimal loader for ASCII .ply files:
// - Vertices: "x y z" positions and (optional) "red green blue" colors
// - Faces: lists of vertex indices, faces with more than 3 vertices are split into triangles
// - Everything else in the file (for example colors per face) is ignored
bool Mesh::LoadPLY(const std::string& filepath)
{
    std::ifstream stream(filepath);
    if (!stream.is_open())
    {
        std::cout << "Error: failed to open mesh file '" << filepath << "'" << std::endl;
        return false;
    }

    std::string line;
    if (!ReadLine(stream, line) || line != "ply")
    {
        std::cout << "Error: '" << filepath << "' is not a PLY file" << std::endl;
        return false;
    }

    ////////////
    // Header //
    ////////////

    struct Element
    {
        std::string name;
        unsigned int count;
    };

    std::vector<Element> elements;                    // In the order they appear in the file
    std::vector<std::string> vertexProperties;        // For example: x, y, z, red, green, blue
    std::vector<std::string> vertexPropertyTypes;     // For example: float, float, float, uchar, uchar, uchar
    bool headerEnded = false;

    while (ReadLine(stream, line))
    {
        std::istringstream ss(line);
        std::string keyword;
        ss >> keyword;

        if (keyword == "format")
        {
            std::string format;
            ss >> format;
            if (format != "ascii")
            {
                std::cout << "Error: '" << filepath << "' is a binary PLY file, only ASCII PLY files are supported" << std::endl;
                return false;
            }
        }
        else if (keyword == "element")
        {
            Element element;
            ss >> element.name >> element.count;
            elements.push_back(element);
        }
        else if (keyword == "property" && !elements.empty() && elements.back().name == "vertex")
        {
            std::string type, name;
            ss >> type >> name;
            vertexPropertyTypes.push_back(type);
            vertexProperties.push_back(name);
        }
        else if (keyword == "end_header")
        {
            headerEnded = true;
            break;
        }
    }

    // Find where each value is placed in a vertex line (-1 when it doesn't exist)
    auto findProperty = [&vertexProperties](const std::string& name)
    {
        for (int i = 0; i < (int) vertexProperties.size(); i++)
        {
            if (vertexProperties[i] == name)
            {
                return i;
            }
        }
        return -1;
    };

    const int position[3] = { findProperty("x"), findProperty("y"), findProperty("z") };
    const int color[3] = { findProperty("red"), findProperty("green"), findProperty("blue") };

    if (!headerEnded || position[0] == -1 || position[1] == -1 || position[2] == -1)
    {
        std::cout << "Error: '" << filepath << "' has no valid header with x, y, z vertices" << std::endl;
        return false;
    }

    // Colors are white when the file has no colors, and are converted from 0-255 to 0-1 when stored as bytes
    const bool hasColors = (color[0] != -1 && color[1] != -1 && color[2] != -1);
    const bool byteColors = hasColors && (vertexPropertyTypes[color[0]] == "uchar" || vertexPropertyTypes[color[0]] == "uint8");
    const float colorScale = byteColors ? (1.0f / 255.0f) : 1.0f;

    //////////
    // Body //
    //////////

    unsigned int vertexCount = 0;
    for (const Element& element : elements)
    {
        if (element.name == "vertex")
        {
            vertexCount = element.count;
        }
    }

    std::vector<float> values(vertexProperties.size());
    std::vector<unsigned int> face;

    for (const Element& element : elements)
    {
        for (unsigned int i = 0; i < element.count; i++)
        {
            if (!ReadLine(stream, line))
            {
                std::cout << "Error: '" << filepath << "' ended before all the '" << element.name << "' lines were read" << std::endl;
                return false;
            }

            std::istringstream ss(line);

            if (element.name == "vertex")
            {
                for (float& value : values)
                {
                    ss >> value;
                }
                if (ss.fail())
                {
                    std::cout << "Error: '" << filepath << "' has an invalid vertex line: " << line << std::endl;
                    return false;
                }

                // position (3)
                m_Vertices.push_back(values[position[0]]);
                m_Vertices.push_back(values[position[1]]);
                m_Vertices.push_back(values[position[2]]);

                // color (3)
                m_Vertices.push_back(hasColors ? values[color[0]] * colorScale : 1.0f);
                m_Vertices.push_back(hasColors ? values[color[1]] * colorScale : 1.0f);
                m_Vertices.push_back(hasColors ? values[color[2]] * colorScale : 1.0f);

                // texCoord (2)
                m_Vertices.push_back(0.0f);
                m_Vertices.push_back(0.0f);
            }
            else if (element.name == "face")
            {
                // A face line is: <number of vertices> <index 0> <index 1> <index 2> ...
                unsigned int faceSize = 0;
                ss >> faceSize;

                face.resize(faceSize);
                for (unsigned int& index : face)
                {
                    ss >> index;
                    if (index >= vertexCount)
                    {
                        ss.setstate(std::ios::failbit);
                    }
                }
                if (ss.fail() || faceSize < 3)
                {
                    std::cout << "Error: '" << filepath << "' has an invalid face line: " << line << std::endl;
                    return false;
                }

                // OpenGL draws only triangles, so a face with N vertices is split into N - 2 triangles
                // that all share the first vertex: (0, 1, 2), (0, 2, 3), (0, 3, 4), ...
                for (unsigned int j = 1; j + 1 < faceSize; j++)
                {
                    m_Indices.push_back(face[0]);
                    m_Indices.push_back(face[j]);
                    m_Indices.push_back(face[j + 1]);
                }
            }
            // Lines of any other element are skipped
        }
    }

    return true;
}

std::vector<std::unique_ptr<Mesh>> Mesh::LoadFolder(const std::string& folderPath)
{
    std::vector<std::unique_ptr<Mesh>> meshes;

    std::error_code error;
    if (!std::filesystem::is_directory(folderPath, error))
    {
        std::cout << "Warning: meshes folder '" << folderPath << "' doesn't exist, no meshes were loaded" << std::endl;
        return meshes;
    }

    // Collect the .ply files, sorted by name so the order is the same on every computer
    std::vector<std::string> filepaths;
    for (const auto& entry : std::filesystem::directory_iterator(folderPath, error))
    {
        std::string extension = entry.path().extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return (char) std::tolower(c); });

        if (entry.is_regular_file() && extension == ".ply")
        {
            filepaths.push_back(entry.path().string());
        }
    }
    std::sort(filepaths.begin(), filepaths.end());

    for (const std::string& filepath : filepaths)
    {
        meshes.push_back(std::make_unique<Mesh>(filepath));
    }

    std::cout << "Loaded " << meshes.size() << " meshes from '" << folderPath << "'" << std::endl;
    return meshes;
}
