#pragma once
#include <QVector3D>
#include <QVector>
#include <array>
#include <memory>
#include <vector>

// Axis-aligned bounding box used by the octree and frustum tests.
struct SpatialBounds {
    QVector3D min {0, 0, 0};
    QVector3D max {0, 0, 0};

    QVector3D center() const { return (min + max) * 0.5f; }
    QVector3D size() const { return max - min; }
    bool isValid() const { return max.x() >= min.x() && max.y() >= min.y() && max.z() >= min.z(); }
    bool contains(const QVector3D &p) const;
    bool intersectsSphere(const QVector3D &c, float radius) const;
    float squaredDistanceTo(const QVector3D &p) const;
    SpatialBounds expanded(float pad) const;
    static SpatialBounds fromPoints(const QVector<QVector3D> &points);
};

// A single frustum plane in the form dot(normal, p) + d >= 0 for the inside.
struct FrustumPlane {
    QVector3D normal {0, 0, 1};
    float d = 0.0f;
    float signedDistance(const QVector3D &p) const { return QVector3D::dotProduct(normal, p) + d; }
};

// Six-plane view frustum supporting point and AABB intersection tests.
class Frustum {
public:
    Frustum() = default;
    static Frustum fromPlanes(const std::array<FrustumPlane, 6> &planes);
    // Build a perspective frustum from camera parameters.
    static Frustum perspective(const QVector3D &eye, const QVector3D &forward, const QVector3D &up,
                               float fovYDeg, float aspect, float nearPlane, float farPlane);

    bool isValid() const { return m_valid; }
    bool containsPoint(const QVector3D &p) const;
    bool intersects(const SpatialBounds &b) const;

private:
    std::array<FrustumPlane, 6> m_planes {};
    bool m_valid = false;
};

// One indexed point in space. `payload` is an opaque caller-defined id
// (e.g. an index into a record array).
struct SpatialItem {
    QVector3D position {0, 0, 0};
    int payload = -1;
};

// Loose-free octree supporting radius (distance-culling), frustum-culling and
// k-nearest-neighbour queries. Designed to back large catalogs where rendering
// or processing every object is not feasible.
class Octree {
public:
    Octree() = default;

    void build(const QVector<SpatialItem> &items, int maxItemsPerLeaf = 16, int maxDepth = 16);
    void clear();

    int size() const { return m_count; }
    bool isEmpty() const { return m_count == 0; }
    SpatialBounds bounds() const { return m_root ? m_root->bounds : SpatialBounds {}; }

    // All payloads whose point lies within `radius` of `center` (distance culling).
    QVector<int> queryRadius(const QVector3D &center, float radius) const;
    // All payloads whose point lies inside the frustum (view-frustum culling).
    QVector<int> queryFrustum(const Frustum &frustum) const;
    // The `k` payloads closest to `point`, ordered nearest first (LOD selection).
    QVector<int> kNearest(const QVector3D &point, int k) const;

private:
    struct Node {
        SpatialBounds bounds;
        std::vector<SpatialItem> items;
        std::array<std::unique_ptr<Node>, 8> children;
        bool leaf = true;
    };

    void insert(Node *node, const SpatialItem &item, int depth);
    void subdivide(Node *node);
    void collectRadius(const Node *node, const QVector3D &c, float r, float r2, QVector<int> &out) const;
    void collectFrustum(const Node *node, const Frustum &f, QVector<int> &out) const;

    std::unique_ptr<Node> m_root;
    int m_count = 0;
    int m_maxItemsPerLeaf = 16;
    int m_maxDepth = 16;
};
