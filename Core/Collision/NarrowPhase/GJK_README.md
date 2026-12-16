# Sample GJK Loop

```cpp
    Simplex simplex;
    Vector3 dir = /* initDir */;
    for(int i = 0; i < /* max */ ; i++)
    {
        Vector3 newPoint = /* MinkowskiDiff */;
        if(Dot(newPoint, dir) < 0.0f)
            return false;
        if(!simplex.AddPoint(newPoint))
        {
            dir = simplex.UpdateDir();
            continue;
        }
        if(simplex.ContainOrigin())
            return true;
        dir = simplex.UpdateDir();
    }
    return false;
```
