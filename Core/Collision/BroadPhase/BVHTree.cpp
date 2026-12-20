#include <Core/Collision/BroadPhase/BVHTree.h>
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/Debug/Debug.h>
#include <stack>
#include <cfloat>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    BVHTree::~BVHTree()
    {
        Clear();
    }

    void BVHTree::Clear()
    {
        if(!_root)
            return;
        stack<pair<bool, BVHNode*>> st;
        st.emplace(false, _root);
        while(!st.empty())
        {
            auto curr = st.top();
            st.pop();

            auto node = curr.second;
            if(!node)
                continue;

            if(!curr.first)
            {
                st.emplace(true, node);
                if(node->right)
                    st.emplace(false, node->right);
                if(node->left)
                    st.emplace(false, node->left);
            }
            else
                delete node;
        }
        _root = nullptr;
        _leafMap.clear();
    }
    bool BVHTree::Insert(const ColliderHandle& handle, const RigidbodyHandle& body, const LayerMask& layer, const Bound& bound)
    {
        if(!handle || TryGet(handle) || !bound)
            return false;
        BVHObject obj(handle, body, layer, bound);
        BVHNode* node = new BVHNode(obj);
        InsertLeafNode(node);
        _leafMap[handle] = node;
        return true;
    }
    bool BVHTree::Remove(const ColliderHandle& handle)
    {
        auto it = _leafMap.find(handle);
        if(it == _leafMap.end())
            return false;
        RemoveLeafNode(it->second);
        _leafMap.erase(it);
        return true;
    }
    bool BVHTree::Update(const ColliderHandle& handle, const RigidbodyHandle& body, const LayerMask& layer, const Bound& bound)
    {
        if(!bound)
            return false;
        BVHNode* node = TryGet(handle);
        if(!node)
            return false;
        BVHObject obj(handle, body, layer, bound);
        if(Contains(node->bound, bound))
        {
            LayerMask old = node->obj.layer;
            node->obj = obj;
            if(old != layer)
                node->UpdateAll();
            return true;
        }
        RemoveLeafNode(node);
        node = new BVHNode(obj);
        InsertLeafNode(node);
        _leafMap[handle] = node;
        return true;
    }

    BVHNode* BVHTree::TryGet(const ColliderHandle& handle) const
    {
        if(!handle)
            return nullptr;
        auto it = _leafMap.find(handle);
        if(it == _leafMap.end())
            return nullptr;
        return it->second;
    }
    void BVHTree::InsertLeafNode(BVHNode* node)
    {
        if(!node)
            return;
        BVHNode* target = GetBestBro(node->bound);
        if(!target)
        {
            _root = node;
            return;
        }

        auto merge = MergeNode(target, node);
        if(!merge->parent)
            _root = merge;
        merge->UpdateAll();
    }
    void BVHTree::RemoveLeafNode(BVHNode* node)
    {
        if(!node || !node->IsLeaf())
            return;
        auto parent = GetParent(node);
        if(!parent)
        {
            delete node;
            _root = nullptr;
            return;
        }
        auto bro = GetBro(node);
        auto grandparent = GetGrandparent(node);

        // 理论不存在此路径
        if(!bro)
        {
            Debug::LogError("[BVHTree] 树结构受损，出现单节点");
            goto exit;
        }

        bro->parent = grandparent;
        if(!grandparent)
        {
            _root = bro;
            goto exit;
        }
        if(grandparent->left == parent)
            grandparent->left = bro;
        else
            grandparent->right = bro;
        grandparent->UpdateAll();

    exit:
        delete node;
        delete parent;
    }
    BVHNode* BVHTree::MergeNode(BVHNode* before, BVHNode* after)
    {
        if(!before || !after)
            return nullptr;
        auto oldParent = GetParent(before);
        auto newParent = new BVHNode(before->bound + after->bound);
        newParent->left = before;
        newParent->right = after;
        before->parent = newParent;
        after->parent = newParent;
        if(!oldParent)
            return newParent;
        if(oldParent->left == before)
            oldParent->left = newParent;
        else
            oldParent->right = newParent;
        newParent->parent = oldParent;
        return newParent;
    }
    BVHNode* BVHTree::GetBestBro(const Bound& bound) const
    {
        if(!_root)
            return nullptr;

        static auto cost = [](BVHNode* node, const Bound& bound, float totalArea)
        {
            if(!node)
                return FLT_MAX;
            return SurfaceAreaDelta(node, bound) / Max(totalArea, Epsilon) + node->height * HEIGHT_WEIGHT;
        };

        float totalArea = _root->bound.SurfaceArea();
        BVHNode* curr = _root;
        float currCost = cost(_root, bound, totalArea);
        while(!curr->IsLeaf())
        {
            float leftCost = cost(curr->left, bound, totalArea);
            float rightCost = cost(curr->right, bound, totalArea);

            if(leftCost > currCost && rightCost > currCost)
                break;
            if(leftCost < rightCost)
            {
                curr = curr->left;
                currCost = leftCost;
            }
            else
            {
                curr = curr->right;
                currCost = rightCost;
            }
        }
        return curr;
    }
}
