#pragma once
#include <QString>
#include <vector>
#include <memory>

enum class UniverseNodeType { Universe, ObservableUniverse, Supercluster, GalaxyGroup, Galaxy, Cluster, Star, Planet, Nebula, Object };
class SceneNode
{
public:
    SceneNode(QString name, UniverseNodeType type, double scaleLy = 1.0);
    virtual ~SceneNode() = default;
    SceneNode *addChild(std::unique_ptr<SceneNode> child);
    QString name() const { return m_name; }
    UniverseNodeType type() const { return m_type; }
    double scaleLy() const { return m_scaleLy; }
    const std::vector<std::unique_ptr<SceneNode>> &children() const { return m_children; }
private:
    QString m_name; UniverseNodeType m_type; double m_scaleLy; std::vector<std::unique_ptr<SceneNode>> m_children;
};
using UniverseNode=SceneNode; class ObjectNode: public SceneNode{ public: using SceneNode::SceneNode;}; class StarNode: public ObjectNode{ public: StarNode(QString n,double s):ObjectNode(n,UniverseNodeType::Star,s){} }; class PlanetNode: public ObjectNode{ public: PlanetNode(QString n,double s):ObjectNode(n,UniverseNodeType::Planet,s){} }; class GalaxyNode: public ObjectNode{ public: GalaxyNode(QString n,double s):ObjectNode(n,UniverseNodeType::Galaxy,s){} }; class ClusterNode: public ObjectNode{ public: ClusterNode(QString n,double s):ObjectNode(n,UniverseNodeType::Cluster,s){} }; class SuperclusterNode: public ObjectNode{ public: SuperclusterNode(QString n,double s):ObjectNode(n,UniverseNodeType::Supercluster,s){} };
std::unique_ptr<UniverseNode> createDefaultUniverseHierarchy();
