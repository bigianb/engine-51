
    #include "Radian3.h"
    #include "Quaternion.h"
    
    Radian3::Radian3(const Quaternion& q)
    {
        *this = q.GetRotation();
    }
