#pragma once
#include "Crumbs2D/Math/AABB.h"
#include <cstdint>
#include <vector>
#include <array>
#include <cassert>

namespace Crumbs2D
{
inline constexpr uint32_t NULL_NODE = UINT32_MAX;
inline constexpr uint16_t FREE_NODE_HEIGHT = UINT16_MAX;
// DFS stack depth needed is at most tree height + 1.
inline constexpr uint32_t TREE_STACK_SIZE = 1024;

struct NodeChildren
{
    uint32_t Child1;
    uint32_t Child2;
};

struct TreeNode
{
    AABB Bound{};
    uint32_t Parent = NULL_NODE;

    union
    {
        NodeChildren Children; // nœud interne
        uint32_t UserId;       // feuille
    };

    uint16_t Height = 0;
    bool IsLeaf = true;

    TreeNode() : Children{NULL_NODE, NULL_NODE} {}
};

class DynamicTree
{
private:
    std::vector<TreeNode> m_NodePool;
    std::vector<uint32_t> m_FreeNodeIndices;
    uint32_t m_RootIndex = NULL_NODE;
    float m_Margin;

private:
    uint32_t AllocateNode();
    void FreeNode(uint32_t index);
    void InsertLeaf(uint32_t index);
    void RemoveLeaf(uint32_t index);
    void RefitFromNode(uint32_t index);
    void UpdateNode(uint32_t index);

    void Rotate(uint32_t index);
    float EstimatedInsertionCost(uint32_t childIndex, const AABB& leafBound) const;
    void InsertAsSibling(uint32_t sibling, uint32_t leaf);

public:
    explicit DynamicTree(float margin = 0.1f) : m_Margin(margin) {}

    bool Validate() const;

    // Ajoute un objet et renvoie l'index de sa feuille (stable pendant toute sa vie).
    uint32_t CreateProxy(const AABB& bound, uint32_t userId);
    void RemoveProxy(uint32_t leaf);
    // Renvoie vrai si la feuille a dû être réinsérée (sortie de sa borne agrandie).
    bool MoveProxy(const AABB& newBound, uint32_t leaf);

    uint32_t GetUserId(uint32_t leaf) const;
    const AABB& GetFatBound(uint32_t leaf) const;
    bool IsValidProxy(uint32_t leaf) const
    { return leaf < m_NodePool.size() && m_NodePool[leaf].IsLeaf && m_NodePool[leaf].Height != FREE_NODE_HEIGHT; }

    template <typename F> void Query(const AABB& query, F&& callback) const;
    template <typename F> void Query(const Ray& ray, F&& callback) const;

    template <typename F> void ForEachNode(F&& f) const
    {
        for (uint32_t i = 0; i < m_NodePool.size(); i++)
        {
            const TreeNode& node = m_NodePool[i];
            if (node.Height != FREE_NODE_HEIGHT)
                f(node.Bound, node.Height, node.IsLeaf);
        }
    }
};

template <typename F> inline void DynamicTree::Query(const AABB& query, F&& callback) const
{
    if (m_RootIndex == NULL_NODE)
        return;
    std::array<uint32_t, TREE_STACK_SIZE> nodeStack;
    uint32_t count = 0;
    nodeStack[count++] = m_RootIndex;
    while (count > 0)
    {
        uint32_t currentID = nodeStack[--count];
        const TreeNode& currentNode = m_NodePool[currentID];
        if (AABB::TestOverlap(currentNode.Bound, query))
        {
            if (currentNode.IsLeaf)
            {
                callback(currentNode.UserId);
            }
            else
            {
                assert(count < TREE_STACK_SIZE);
                nodeStack[count++] = currentNode.Children.Child1;
                assert(count < TREE_STACK_SIZE);
                nodeStack[count++] = currentNode.Children.Child2;
            }
        }
    }
}

template <typename F> inline void DynamicTree::Query(const Ray& ray, F&& callback) const
{
    if (m_RootIndex == NULL_NODE)
        return;
    std::array<uint32_t, TREE_STACK_SIZE> nodeStack;
    uint32_t count = 0;
    nodeStack[count++] = m_RootIndex;
    while (count > 0)
    {
        uint32_t currentID = nodeStack[--count];
        const TreeNode& currentNode = m_NodePool[currentID];
        if (AABB::TestRay(ray, currentNode.Bound))
        {
            if (currentNode.IsLeaf)
            {
                callback(currentNode.UserId);
            }
            else
            {
                assert(count < TREE_STACK_SIZE);
                nodeStack[count++] = currentNode.Children.Child1;
                assert(count < TREE_STACK_SIZE);
                nodeStack[count++] = currentNode.Children.Child2;
            }
        }
    }
}

} // namespace Crumbs2D