#pragma once
#include <Core/Solver/IslandDivideReq.h>
#include <Core/Framework/Container/UnionFindSet.h>
#include <unordered_map>
#include <vector>

namespace SpaceZ_3D::Solver
{
    class IslandDivider
    {
        UnionFindSet<SolverBody> _set;
        std::unordered_map<SolverBodyHandle, std::vector<SolvePair>> _islands;

    public:
        std::vector<std::vector<SolvePair>> IslandDivide(std::vector<IslandDivideReq>&& reqs);
    };
}
