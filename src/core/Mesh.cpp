#include "core/Mesh.h"

#include <set>

namespace lab {

Mesh::Mesh() {}

int Mesh::AddVertex(const Vec3& p) {
    vertices_.push_back(p);
    return static_cast<int>(vertices_.size()) - 1;
}

void Mesh::AddTriangle(int a, int b, int c) {
    triangles_.push_back(Triangle(a, b, c));
}

void Mesh::AddTriangle(int a, int b, int c,
                       const Triangle::TexCoord& uvA,
                       const Triangle::TexCoord& uvB,
                       const Triangle::TexCoord& uvC) {
    triangles_.push_back(Triangle(a, b, c, uvA, uvB, uvC));
}

std::size_t Mesh::EdgeCount() const {
    std::set<Edge> edges;
    for (std::size_t i = 0; i < triangles_.size(); ++i) {
        const Triangle& t = triangles_[i];
        edges.insert(Edge(t.a, t.b));
        edges.insert(Edge(t.b, t.c));
        edges.insert(Edge(t.c, t.a));
    }
    return edges.size();
}

int Mesh::Euler() const {
    const int v = static_cast<int>(VertexCount());
    const int e = static_cast<int>(EdgeCount());
    const int f = static_cast<int>(TriangleCount());
    return v - e + f;
}

double Mesh::Volume() const {
    double sum = 0.0;
    for (std::size_t i = 0; i < triangles_.size(); ++i) {
        const Triangle& t = triangles_[i];
        const Vec3& a = vertices_[t.a];
        const Vec3& b = vertices_[t.b];
        const Vec3& c = vertices_[t.c];
        sum += Dot(a, Cross(b, c));
    }
    return sum / 6.0;
}

double Mesh::Area() const {
    double sum = 0.0;
    for (std::size_t i = 0; i < triangles_.size(); ++i) {
        const Triangle& t = triangles_[i];
        const Vec3& a = vertices_[t.a];
        const Vec3& b = vertices_[t.b];
        const Vec3& c = vertices_[t.c];
        sum += 0.5 * Length(Cross(b - a, c - a));
    }
    return sum;
}

Vec3 Mesh::Centroid() const {
    Vec3 sum;
    for (std::size_t i = 0; i < vertices_.size(); ++i) {
        sum = sum + vertices_[i];
    }
    if (vertices_.empty()) {
        return sum;
    }
    return sum * (1.0 / static_cast<double>(vertices_.size()));
}

void Mesh::Transform(const Mat4& m) {
    for (std::size_t i = 0; i < vertices_.size(); ++i) {
        vertices_[i] = TransformPoint(m, vertices_[i]);
    }
}

}
