#pragma once
#include <Core/Framework/Memory/MemoryPage.h>

namespace SpaceZ_3D::Memory
{
    enum class MemoryNodeColor
    {
        Red,
        Black,
    };

    class MemoryNode
    {
    public:
        MemoryNode* left = nullptr;
        MemoryNode* right = nullptr;
        MemoryNode* parent = nullptr;
        MemoryNodeColor color = MemoryNodeColor::Red;

        std::size_t maxMemorySize;
        MemoryPage page;

        MemoryNode(const MemoryPage& page) : maxMemorySize(page.size), page(page) {}

        void UpdateSelf();
        void UpdateAll();

        MemoryNode* RotateLeft();
        MemoryNode* RotateRight();
        MemoryNode* RotateLeftRight();
        MemoryNode* RotateRightLeft();
    };
    std::size_t GetMaxMemorySize(const MemoryNode* node);
    MemoryNode* GetParent(const MemoryNode* node);
    MemoryNode* GetGrandparent(const MemoryNode* node);
    MemoryNode* GetBro(const MemoryNode* node);
    bool IsBlack(const MemoryNode* node);
}
