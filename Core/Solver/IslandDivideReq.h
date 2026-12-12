#pragma once
#include <Core/Solver/SolverBody.h>
#include <Core/Solver/SolvePair.h>
#include <utility>

namespace SpaceZ_3D::Solver
{
    struct IslandDivideReq
    {
        SolverBodyHandle first;
        SolverBodyHandle second;
        SolvePair solvePair;

        IslandDivideReq(const SolverBodyHandle& f, const SolverBodyHandle& s, SolvePair&& solve)
        : first(f), second(s), solvePair(std::move(solve)) {}

        inline operator bool() const
        {
            return (first || second) && solvePair;
        }
        inline bool IsStatic() const
        {
            if(!*this)
                return false;
            if(first && second)
                return false;
            return true;
        }
        inline SolverBodyHandle DynamicHandle() const
        {
            return first ? first : second;
        }
    };
}
