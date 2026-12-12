#pragma once
#include <Core/Framework/Hash/HashCode.h>
#include <Core/Framework/Debug/ToString.h>

namespace SpaceZ_3D
{
    template<typename T>
    struct Handle
    {
    private:
        int _id = -1;
        unsigned int _generation = 0;

    public:
        constexpr Handle() = default;
        constexpr explicit Handle(int id)
        : _id(id >= 0 ? id : -1), _generation(0) {}

        template<typename U>
        constexpr explicit Handle(const Handle<U>& other)
        : _id(other.Id()), _generation(other.Generation()) {}

        constexpr explicit operator bool() const { return _id >= 0; }
        constexpr int Id() const { return _id; }
        constexpr unsigned int Generation() const { return _generation; }
        constexpr std::size_t GetHashCode() const
        {
            return HashCombine(_id, _generation);
        }
        constexpr Handle Carry() const
        {
            Handle handle;
            handle._id = this->_id;
            handle._generation = this->_generation + 1;
            return handle;
        }
        static const Handle null;
    };

    template<typename T>
    inline constexpr Handle<T> Handle<T>::null{};

    template<typename T>
    constexpr bool operator==(const Handle<T>& a, const Handle<T>& b)
    {
        return a.Id() == b.Id() && a.Generation() == b.Generation();
    }

    template<typename T>
    constexpr bool operator<(const Handle<T>& a, const Handle<T>& b)
    {
        if(a.Generation() != b.Generation())
            return a.Generation() < b.Generation();
        return a.Id() < b.Id();
    }

    template<typename T>
    constexpr string ToString(const Handle<T>& value)
    {
        return StringFormat("[", value.Id(), ", ", value.Generation(),"]");
    }
}
namespace std
{
    template<typename T>
    struct hash<SpaceZ_3D::Handle<T>>
    {
        size_t operator()(const SpaceZ_3D::Handle<T>& handle) const
        {
            return handle.GetHashCode();
        }
    };
}
