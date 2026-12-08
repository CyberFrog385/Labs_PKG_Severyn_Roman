#ifndef LABA6_MESH_H
#define LABA6_MESH_H

#include <cstddef>
#include <vector>

#include "core/Mat4.h"
#include "core/Vec3.h"

namespace lab {

struct Triangle {
    int a;
    int b;
    int c;
    struct TexCoord {
        double u;
        double v;

        TexCoord() : u(0.0), v(0.0) {}
        TexCoord(double au, double av) : u(au), v(av) {}
    } uvA, uvB, uvC;

    Triangle() : a(0), b(0), c(0) {}
    Triangle(int ia, int ib, int ic) : a(ia), b(ib), c(ic) {}
    Triangle(int ia, int ib, int ic, const TexCoord& ta,
             const TexCoord& tb, const TexCoord& tc)
        : a(ia), b(ib), c(ic), uvA(ta), uvB(tb), uvC(tc) {}
};

struct Edge {
    int a;
    int b;

    Edge() : a(0), b(0) {}
    Edge(int ia, int ib) : a(ia < ib ? ia : ib), b(ia < ib ? ib : ia) {}
    bool operator<(const Edge& other) const {
        return a != other.a ? a < other.a : b < other.b;
    }
    bool operator==(const Edge& other) const {
        return a == other.a && b == other.b;
    }
};

class Mesh {
public:
    Mesh();

    int AddVertex(const Vec3& p);
    void AddTriangle(int a, int b, int c);
    void AddTriangle(int a, int b, int c,
                     const Triangle::TexCoord& uvA,
                     const Triangle::TexCoord& uvB,
                     const Triangle::TexCoord& uvC);

    std::size_t VertexCount() const { return vertices_.size(); }
    std::size_t TriangleCount() const { return triangles_.size(); }
    const std::vector<Vec3>& Vertices() const { return vertices_; }
    const std::vector<Triangle>& Triangles() const { return triangles_; }
    std::vector<Vec3>& MutableVertices() { return vertices_; }

    std::size_t EdgeCount() const;
    int Euler() const;
    double Volume() const;
    double Area() const;
    Vec3 Centroid() const;
    void Transform(const Mat4& m);

private:
    std::vector<Vec3> vertices_;
    std::vector<Triangle> triangles_;
};

}

#endif
