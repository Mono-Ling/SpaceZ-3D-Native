#include <Core/Framework/Memory/MemoryTree.h>
#include <stack>
#include <utility>
using namespace std;

namespace SpaceZ_3D::Memory
{
    MemoryTree::~MemoryTree()
    {
        Clear();
    }

    void MemoryTree::Clear()
    {
        lock_guard<mutex> guard(_mutex);
        if(!_root)
            return;
        using Item = std::pair<MemoryNode*, bool>;
        stack<Item, deque<Item, NativeAllocator<Item>>> st;
        st.emplace(_root, false);
        while(!st.empty())
        {
            auto curr = st.top();
            st.pop();
            auto node = curr.first;
            if(!node)
                continue;
            if(!curr.second)
            {
                st.emplace(node,true);
                if(node->right)
                    st.emplace(node->right, false);
                if(node->left)
                    st.emplace(node->left, false);
            }
            else
                DestroyMemoryNode(node);
        }
        _root = nullptr;
    }
    void* MemoryTree::Alloc(size_t size)
    {
        lock_guard<mutex> guard(_mutex);
        if(!size || !_root)
            return nullptr;

        auto curr = _root;
        while (GetMaxMemorySize(curr) >= size)
        {
            auto currSize = curr->page.size;
            auto leftSize = GetMaxMemorySize(curr->left);
            auto rightSize = GetMaxMemorySize(curr->right);
            bool canCurr = currSize >= size;
            bool canRight = rightSize >= size;

            if(leftSize >= size
            && (!canRight || leftSize < rightSize)
            && (!canCurr || leftSize < currSize))
                curr = curr->left;
            else if(rightSize >= size && (!canCurr || rightSize < currSize))
                curr = curr->right;
            else
                break;
        }
        if(!curr)
            return nullptr;
        auto ptr = curr->page.Cut(size);
        if(!curr->page)
            RemoveNode(curr);
        else
            curr->UpdateAll();
        return ptr;
    }
    void MemoryTree::Free(MemoryPage page)
    {
        if(!page)
            return;

        lock_guard<mutex> guard(_mutex);
        auto next = PeekNextNode(page);
        if(next && page.TryMerge(next->page))
            RemoveNode(next);

        auto pre = PeekPreNode(page);
        if(pre && pre->page.TryMerge(page))
            pre->UpdateAll();
        else
            InsertNode(CreateMemoryNode(page));
    }

    MemoryNode* MemoryTree::CreateMemoryNode(const MemoryPage& page)
    {
        MemoryNode* ptr = _allocator.allocate(1);
        ptr = new(ptr) MemoryNode(page);
        return ptr;
    }
    void MemoryTree::DestroyMemoryNode(MemoryNode* node) noexcept
    {
        if(!node)
            return;
        node->~MemoryNode();
        _allocator.deallocate(node, 1);
    }
    MemoryNode* MemoryTree::PeekNextNode(const MemoryPage& page) const
    {
        if(!_root)
            return nullptr;
        MemoryNode* ans = nullptr;
        auto curr = _root;
        while (curr)
        {
            if(page < curr->page)
            {
                if(!ans || curr->page < ans->page)
                    ans = curr;
                curr = curr->left;
            }
            else
                curr = curr->right;
        }
        return ans;
    }
    MemoryNode* MemoryTree::PeekPreNode(const MemoryPage& page) const
    {
        if(!_root)
            return nullptr;
        MemoryNode* ans = nullptr;
        auto curr = _root;
        while (curr)
        {
            if(curr->page < page)
            {
                if(!ans || ans->page < curr->page)
                    ans = curr;
                curr = curr->right;
            }
            else
                curr = curr->left;
        }
        return ans;
    }

    // 按 page.address 定序（MemoryPage::operator<）
    void MemoryTree::InsertNode(MemoryNode* node)
    {
        if(!node)
            return;

        node->left = nullptr;
        node->right = nullptr;
        node->parent = nullptr;
        node->color = MemoryNodeColor::Red;

        if(!_root)
        {
            _root = node;
            node->UpdateSelf();
            FixInsert(node);
            return;
        }

        auto curr = _root;
        while(true)
        {
            if(node->page < curr->page)
            {
                if(!curr->left)
                {
                    curr->left = node;
                    break;
                }
                curr = curr->left;
            }
            else
            {
                if(!curr->right)
                {
                    curr->right = node;
                    break;
                }
                curr = curr->right;
            }
        }

        node->parent = curr;
        node->UpdateAll();
        FixInsert(node);
    }

    void MemoryTree::Transplant(MemoryNode* target, MemoryNode* replacement)
    {
        if(!target->parent)
            _root = replacement;
        else if(target == target->parent->left)
            target->parent->left = replacement;
        else
            target->parent->right = replacement;

        if(replacement)
            replacement->parent = target->parent;
    }

    void MemoryTree::RemoveNode(MemoryNode* node)
    {
        if(!node)
            return;

        MemoryNode* moved = node;
        auto movedColor = node->color;
        MemoryNode* fixup = nullptr;
        MemoryNode* fixupParent = nullptr;

        if(!node->left || !node->right)
        {
            auto child = node->left ? node->left : node->right;
            fixup = child;
            fixupParent = node->parent;
            Transplant(node, child);
        }
        else
        {
            moved = node->right;
            while(moved->left)
                moved = moved->left;

            movedColor = moved->color;
            fixup = moved->right;

            if(moved->parent == node)
            {
                fixupParent = moved;                // 后继就是右子，缺口直接挂在它下面
            }
            else
            {
                fixupParent = moved->parent;
                Transplant(moved, moved->right);     // 先把后继从原位摘出来
                moved->right = node->right;
                moved->right->parent = moved;
            }

            Transplant(node, moved);         // 后继顶到被删节点的位置
            moved->left = node->left;
            moved->left->parent = moved;
            moved->color = node->color;             // 继承被删节点的颜色，这条路径黑高不变
        }

        if(fixupParent)
            fixupParent->UpdateAll();
        else if(fixup)
            fixup->UpdateSelf();

        if(movedColor == MemoryNodeColor::Black)
            FixRemove(fixup, fixupParent);

        DestroyMemoryNode(node);
    }

    void MemoryTree::FixInsert(MemoryNode* node)
    {
        while(node->parent && node->parent->color == MemoryNodeColor::Red)
        {
            auto parent = node->parent;
            auto grand = parent->parent;

            if(parent == grand->left)
            {
                auto uncle = grand->right;
                if(uncle && uncle->color == MemoryNodeColor::Red)   // 叔叔红：只染色，缺口上移
                {
                    parent->color = MemoryNodeColor::Black;
                    uncle->color = MemoryNodeColor::Black;
                    grand->color = MemoryNodeColor::Red;
                    node = grand;
                    continue;
                }
                if(node == parent->right)       // LR：先左旋红父，转成 LL
                {
                    parent->RotateLeft();       // 旋转内部已把 grand->left 重链到新根
                    swap(node, parent);         // 换完之后 parent 才是即将顶上去的那个
                }
                parent->color = MemoryNodeColor::Black;
                grand->color = MemoryNodeColor::Red;
                const bool wasRoot = (grand == _root);
                auto lifted = grand->RotateRight();
                if(wasRoot)
                    _root = lifted;
            }
            else
            {
                auto uncle = grand->left;
                if(uncle && uncle->color == MemoryNodeColor::Red)
                {
                    parent->color = MemoryNodeColor::Black;
                    uncle->color = MemoryNodeColor::Black;
                    grand->color = MemoryNodeColor::Red;
                    node = grand;
                    continue;
                }
                if(node == parent->left)        // RL：先右旋红父，转成 RR
                {
                    parent->RotateRight();
                    swap(node, parent);
                }
                parent->color = MemoryNodeColor::Black;
                grand->color = MemoryNodeColor::Red;
                const bool wasRoot = (grand == _root);
                auto lifted = grand->RotateLeft();
                if(wasRoot)
                    _root = lifted;
            }
        }

        if(_root)
            _root->color = MemoryNodeColor::Black;
    }

    void MemoryTree::FixRemove(MemoryNode* node, MemoryNode* parent)
    {
        if(!parent)
            parent = GetParent(node);

        while(node != _root && IsBlack(node))
        {
            if(!parent)
                break;

            if(node == parent->left)
            {
                auto bro = parent->right;
                if(!bro)
                {
                    node = parent;
                    parent = node->parent;
                    continue;
                }
                if(bro->color == MemoryNodeColor::Red)
                {
                    bro->color = MemoryNodeColor::Black;
                    parent->color = MemoryNodeColor::Red;
                    const bool wasRoot = (parent == _root);
                    auto lifted = parent->RotateLeft();
                    if(wasRoot)
                        _root = lifted;
                    bro = parent->right;
                }
                auto near = bro->left;
                auto far = bro->right;
                if(IsBlack(near) && IsBlack(far))       // 两个侄子都黑：兄弟染红，缺口上移
                {
                    bro->color = MemoryNodeColor::Red;
                    node = parent;
                    parent = node->parent;
                    continue;
                }
                if(IsBlack(far))                        // 近侄子红、远侄子黑 → 先转成「远侄子红」
                {
                    near->color = MemoryNodeColor::Black;
                    bro->color = MemoryNodeColor::Red;
                    bro->RotateRight();
                    bro = parent->right;
                    far = bro->right;
                }
                bro->color = parent->color;             // 远侄子红：借它的红补回黑高
                parent->color = MemoryNodeColor::Black;
                if(far)
                    far->color = MemoryNodeColor::Black;
                const bool wasRoot = (parent == _root);
                auto lifted = parent->RotateLeft();
                if(wasRoot)
                    _root = lifted;
                node = _root;
                parent = nullptr;
            }
            else
            {
                auto bro = parent->left;
                if(!bro)
                {
                    node = parent;
                    parent = node->parent;
                    continue;
                }
                if(bro->color == MemoryNodeColor::Red)
                {
                    bro->color = MemoryNodeColor::Black;
                    parent->color = MemoryNodeColor::Red;
                    const bool wasRoot = (parent == _root);
                    auto lifted = parent->RotateRight();
                    if(wasRoot)
                        _root = lifted;
                    bro = parent->left;
                }
                auto near = bro->right;
                auto far = bro->left;
                if(IsBlack(near) && IsBlack(far))
                {
                    bro->color = MemoryNodeColor::Red;
                    node = parent;
                    parent = node->parent;
                    continue;
                }
                if(IsBlack(far))
                {
                    near->color = MemoryNodeColor::Black;
                    bro->color = MemoryNodeColor::Red;
                    bro->RotateLeft();
                    bro = parent->left;
                    far = bro->left;
                }
                bro->color = parent->color;
                parent->color = MemoryNodeColor::Black;
                if(far)
                    far->color = MemoryNodeColor::Black;
                const bool wasRoot = (parent == _root);
                auto lifted = parent->RotateRight();
                if(wasRoot)
                    _root = lifted;
                node = _root;
                parent = nullptr;
            }
        }

        if(node)
            node->color = MemoryNodeColor::Black;
        else if(_root)
            _root->color = MemoryNodeColor::Black;
    }
}
