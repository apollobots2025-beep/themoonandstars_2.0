#include "SpatialIndex.h"
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

bool SpatialBounds::contains(const QVector3D &p) const
{
    return p.x() >= min.x() && p.x() <= max.x() &&
           p.y() >= min.y() && p.y() <= max.y() &&
           p.z() >= min.z() && p.z() <= max.z();
}

float SpatialBounds::squaredDistanceTo(const QVector3D &p) const
{
    float sq = 0.0f;
    const float px[3] = {p.x(), p.y(), p.z()};
    const float lo[3] = {min.x(), min.y(), min.z()};
    const float hi[3] = {max.x(), max.y(), max.z()};
    for (int i = 0; i < 3; ++i) {
        if (px[i] < lo[i]) {
            const float d = lo[i] - px[i];
            sq += d * d;
        } else if (px[i] > hi[i]) {
            const float d = px[i] - hi[i];
            sq += d * d;
        }
    }
    return sq;
}

bool SpatialBounds::intersectsSphere(const QVector3D &c, float radius) const
{
    return squaredDistanceTo(c) <= radius * radius;
}

SpatialBounds SpatialBounds::expanded(float pad) const
{
    SpatialBounds b = *this;
    b.min -= QVector3D(pad, pad, pad);
    b.max += QVector3D(pad, pad, pad);
    return b;
}

SpatialBounds SpatialBounds::fromPoints(const QVector<QVector3D> &points)
{
    SpatialBounds b;
    if (points.isEmpty())
        return b;
    b.min = b.max = points.first();
    for (const QVector3D &p : points) {
        b.min.setX(std::min(b.min.x(), p.x()));
        b.min.setY(std::min(b.min.y(), p.y()));
        b.min.setZ(std::min(b.min.z(), p.z()));
        b.max.setX(std::max(b.max.x(), p.x()));
        b.max.setY(std::max(b.max.y(), p.y()));
        b.max.setZ(std::max(b.max.z(), p.z()));
    }
    return b;
}

Frustum Frustum::fromPlanes(const std::array<FrustumPlane, 6> &planes)
{
    Frustum f;
    f.m_planes = planes;
    for (FrustumPlane &p : f.m_planes) {
        const float len = p.normal.length();
        if (len > 0.0f) {
            p.normal /= len;
            p.d /= len;
        }
    }
    f.m_valid = true;
    return f;
}

Frustum Frustum::perspective(const QVector3D &eye, const QVector3D &forward, const QVector3D &up,
                             float fovYDeg, float aspect, float nearPlane, float farPlane)
{
    const QVector3D f = forward.normalized();
    QVector3D u = up.normalized();
    QVector3D right = QVector3D::crossProduct(f, u);
    if (right.lengthSquared() < 1e-8f)
        right = QVector3D(1, 0, 0);
    right.normalize();
    u = QVector3D::crossProduct(right, f).normalized();

    const float halfV = std::tan(qDegreesToRadians(fovYDeg) * 0.5f);
    const float halfH = halfV * aspect;

    const QVector3D nearCenter = eye + f * nearPlane;
    const QVector3D farCenter = eye + f * farPlane;

    std::array<FrustumPlane, 6> planes;
    auto makePlane = [](const QVector3D &n, const QVector3D &pointOnPlane) {
        FrustumPlane p;
        p.normal = n.normalized();
        p.d = -QVector3D::dotProduct(p.normal, pointOnPlane);
        return p;
    };

    planes[0] = makePlane(f, nearCenter);   // near
    planes[1] = makePlane(-f, farCenter);   // far

    // Side planes: normals point inward.
    const QVector3D leftNormal = QVector3D::crossProduct(u, (f + right * halfH).normalized());
    const QVector3D rightNormal = QVector3D::crossProduct((f - right * halfH).normalized(), u);
    const QVector3D topNormal = QVector3D::crossProduct((f + u * halfV).normalized(), right);
    const QVector3D bottomNormal = QVector3D::crossProduct(right, (f - u * halfV).normalized());

    planes[2] = makePlane(leftNormal, eye);
    planes[3] = makePlane(rightNormal, eye);
    planes[4] = makePlane(topNormal, eye);
    planes[5] = makePlane(bottomNormal, eye);

    return fromPlanes(planes);
}

bool Frustum::containsPoint(const QVector3D &p) const
{
    if (!m_valid)
        return true;
    for (const FrustumPlane &plane : m_planes) {
        if (plane.signedDistance(p) < 0.0f)
            return false;
    }
    return true;
}

bool Frustum::intersects(const SpatialBounds &b) const
{
    if (!m_valid)
        return true;
    for (const FrustumPlane &plane : m_planes) {
        // Positive-vertex test: if the farthest corner in the plane normal
        // direction is still behind the plane, the box is fully outside.
        QVector3D positive(
            plane.normal.x() >= 0 ? b.max.x() : b.min.x(),
            plane.normal.y() >= 0 ? b.max.y() : b.min.y(),
            plane.normal.z() >= 0 ? b.max.z() : b.min.z());
        if (plane.signedDistance(positive) < 0.0f)
            return false;
    }
    return true;
}

void Octree::clear()
{
    m_root.reset();
    m_count = 0;
}

void Octree::build(const QVector<SpatialItem> &items, int maxItemsPerLeaf, int maxDepth)
{
    clear();
    m_maxItemsPerLeaf = std::max(1, maxItemsPerLeaf);
    m_maxDepth = std::max(1, maxDepth);
    if (items.isEmpty())
        return;

    QVector<QVector3D> points;
    points.reserve(items.size());
    for (const SpatialItem &it : items)
        points.push_back(it.position);

    m_root = std::make_unique<Node>();
    m_root->bounds = SpatialBounds::fromPoints(points).expanded(1.0f);
    for (const SpatialItem &it : items)
        insert(m_root.get(), it, 0);
    m_count = items.size();
}

void Octree::subdivide(Node *node)
{
    const QVector3D c = node->bounds.center();
    const QVector3D mn = node->bounds.min;
    const QVector3D mx = node->bounds.max;
    for (int i = 0; i < 8; ++i) {
        SpatialBounds b;
        b.min = QVector3D((i & 1) ? c.x() : mn.x(),
                          (i & 2) ? c.y() : mn.y(),
                          (i & 4) ? c.z() : mn.z());
        b.max = QVector3D((i & 1) ? mx.x() : c.x(),
                          (i & 2) ? mx.y() : c.y(),
                          (i & 4) ? mx.z() : c.z());
        node->children[i] = std::make_unique<Node>();
        node->children[i]->bounds = b;
    }
    node->leaf = false;

    std::vector<SpatialItem> moved = std::move(node->items);
    node->items.clear();
    for (const SpatialItem &it : moved) {
        const QVector3D c2 = node->bounds.center();
        int idx = 0;
        if (it.position.x() >= c2.x()) idx |= 1;
        if (it.position.y() >= c2.y()) idx |= 2;
        if (it.position.z() >= c2.z()) idx |= 4;
        node->children[idx]->items.push_back(it);
    }
}

void Octree::insert(Node *node, const SpatialItem &item, int depth)
{
    if (node->leaf) {
        node->items.push_back(item);
        if (int(node->items.size()) > m_maxItemsPerLeaf && depth < m_maxDepth) {
            const QVector3D s = node->bounds.size();
            // Avoid subdividing a degenerate (zero-volume) cell forever.
            if (s.x() > 1e-6f || s.y() > 1e-6f || s.z() > 1e-6f)
                subdivide(node);
        }
        return;
    }
    const QVector3D c = node->bounds.center();
    int idx = 0;
    if (item.position.x() >= c.x()) idx |= 1;
    if (item.position.y() >= c.y()) idx |= 2;
    if (item.position.z() >= c.z()) idx |= 4;
    insert(node->children[idx].get(), item, depth + 1);
}

void Octree::collectRadius(const Node *node, const QVector3D &c, float r, float r2, QVector<int> &out) const
{
    if (!node || !node->bounds.intersectsSphere(c, r))
        return;
    if (node->leaf) {
        for (const SpatialItem &it : node->items) {
            if ((it.position - c).lengthSquared() <= r2)
                out.push_back(it.payload);
        }
        return;
    }
    for (const auto &child : node->children)
        collectRadius(child.get(), c, r, r2, out);
}

QVector<int> Octree::queryRadius(const QVector3D &center, float radius) const
{
    QVector<int> out;
    if (m_root && radius > 0.0f)
        collectRadius(m_root.get(), center, radius, radius * radius, out);
    return out;
}

void Octree::collectFrustum(const Node *node, const Frustum &f, QVector<int> &out) const
{
    if (!node || !f.intersects(node->bounds))
        return;
    if (node->leaf) {
        for (const SpatialItem &it : node->items) {
            if (f.containsPoint(it.position))
                out.push_back(it.payload);
        }
        return;
    }
    for (const auto &child : node->children)
        collectFrustum(child.get(), f, out);
}

QVector<int> Octree::queryFrustum(const Frustum &frustum) const
{
    QVector<int> out;
    if (m_root)
        collectFrustum(m_root.get(), frustum, out);
    return out;
}

QVector<int> Octree::kNearest(const QVector3D &point, int k) const
{
    QVector<int> result;
    if (!m_root || k <= 0)
        return result;

    // Max-heap of the best k candidates keyed on squared distance.
    std::vector<std::pair<float, int>> heap;
    heap.reserve(k);
    auto worst = [&]() {
        return heap.empty() ? std::numeric_limits<float>::max() : heap.front().first;
    };

    // Best-first traversal: visit nodes ordered by their minimum distance to the
    // query point and prune any node that cannot improve the current k-th best.
    std::vector<const Node *> stack;
    stack.push_back(m_root.get());
    while (!stack.empty()) {
        const Node *node = stack.back();
        stack.pop_back();
        if (!node)
            continue;
        if (int(heap.size()) >= k && node->bounds.squaredDistanceTo(point) >= worst())
            continue;
        if (node->leaf) {
            for (const SpatialItem &it : node->items) {
                const float d2 = (it.position - point).lengthSquared();
                if (int(heap.size()) < k) {
                    heap.emplace_back(d2, it.payload);
                    std::push_heap(heap.begin(), heap.end());
                } else if (d2 < heap.front().first) {
                    std::pop_heap(heap.begin(), heap.end());
                    heap.back() = {d2, it.payload};
                    std::push_heap(heap.begin(), heap.end());
                }
            }
        } else {
            for (const auto &child : node->children)
                stack.push_back(child.get());
        }
    }

    std::sort(heap.begin(), heap.end(),
              [](const std::pair<float, int> &a, const std::pair<float, int> &b) { return a.first < b.first; });
    result.reserve(int(heap.size()));
    for (const auto &entry : heap)
        result.push_back(entry.second);
    return result;
}
