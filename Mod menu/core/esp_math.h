#pragma once
#include <array>
#include <cmath>
#include <algorithm>

namespace nfsmod::esp {
using Matrix = std::array<float,16>;

// Consecutive rows, row-vector input; derived from 5B22C0 in this build.
// World up/handedness are not required for a point projection and remain uncalibrated.
inline Matrix Multiply(const Matrix& a, const Matrix& b) {
    Matrix result{};
    for (int i=0;i<4;++i) for (int j=0;j<4;++j)
        for (int k=0;k<4;++k) result[4*i+j] += a[4*i+k]*b[4*k+j];
    return result;
}
inline bool Finite(const Matrix& m) {
    for (float v:m) if (!std::isfinite(v)) return false;
    return true;
}
inline bool ValidTransform(const Matrix& m) {
    if (!Finite(m)) return false;
    for (int i=0;i<3;++i) {
        float length=0;
        for (int j=0;j<3;++j) length+=m[4*i+j]*m[4*i+j];
        if (length<0.01f || length>100.f || std::abs(m[12+i])>10000000.f) return false;
    }
    return true;
}
// PATCH: 2026-12-12. Captured vehicle transform row 2 tracks the physical
// velocity vector; see docs/ESP_METROS_HEADING_20261212.md. Visual heading check pending.
inline bool VehicleForward(const Matrix& transform,std::array<float,3>& result) {
    if (!ValidTransform(transform)) return false;
    const float x=transform[8],y=transform[9],z=transform[10];
    const float length=std::sqrt(x*x+y*y+z*z);
    if (!std::isfinite(length) || length<0.1f) return false;
    result={x/length,y/length,z/length};
    return Finite(transform) && std::isfinite(result[0]) &&
        std::isfinite(result[1]) && std::isfinite(result[2]);
}
inline float VehicleRoll(const Matrix& transform,const std::array<float,3>& forward) {
    const float flat=std::hypot(forward[0],forward[2]);
    if (!(flat>.1f)) return 0;
    const float side=(transform[0]*forward[2]-transform[2]*forward[0])/flat;
    const float height=transform[1]/flat;
    const float dot=transform[0]*forward[0]+transform[1]*forward[1]+transform[2]*forward[2];
    if (!(std::abs(dot)<.02f && std::abs(std::hypot(side,height)-1.f)<.02f && side>.7f)) return 0;
    return std::clamp(std::atan2(height,side),-.6f,.6f);
}
inline bool ValidCamera(const Matrix& transform,const Matrix& view,
                        const Matrix& projection,const Matrix& vp) {
    if (!ValidTransform(transform) || !Finite(view) || !Finite(projection) || !Finite(vp)) return false;
    auto product=Multiply(view,projection);
    auto inverse=Multiply(view,transform);
    for (int i=0;i<16;++i) {
        if (!std::isfinite(product[i]) || !std::isfinite(inverse[i])) return false;
        if (std::abs(product[i]-vp[i])>0.002f*std::max({1.f,std::abs(product[i]),std::abs(vp[i])})) return false;
        if (std::abs(inverse[i]-(i%5==0?1.f:0.f))>0.05f) return false;
    }
    float energy=0;
    for (float value:projection) energy+=std::abs(value);
    return std::isfinite(energy) && energy>0.01f;
}
// Select the camera-local basis whose projection has the strongest clip-W
// contribution. Its sign is derived from this VP, not assumed to be +/-Z.
inline bool CameraForward(const Matrix& transform,const Matrix& vp,
                          std::array<float,3>& result) {
    if (!Finite(transform) || !Finite(vp)) return false;
    float best=0.f;
    std::array<float,3> candidate{};
    for (unsigned axis=0;axis<3;++axis) {
        const float x=transform[4*axis],y=transform[4*axis+1],z=transform[4*axis+2];
        const float w=x*vp[3]+y*vp[7]+z*vp[11];
        if (!std::isfinite(w) || std::abs(w)<=best) continue;
        const float sign=w>0.f?1.f:-1.f;
        candidate={x*sign,y*sign,z*sign};
        best=std::abs(w);
    }
    const float length=std::sqrt(candidate[0]*candidate[0]+candidate[1]*candidate[1]+candidate[2]*candidate[2]);
    if (!std::isfinite(best) || best<=0.001f || !std::isfinite(length) || length<=0.001f) return false;
    for (unsigned axis=0;axis<3;++axis) result[axis]=candidate[axis]/length;
    return true;
}
inline bool PoseProjection(const Matrix& pose,float fov,float aspect,Matrix& result) {
    if (!ValidTransform(pose) || !(fov>.25f && fov<2.6f && aspect>.4f && aspect<6)) return false;
    const float scale=1.f/std::tan(.5f*fov);
    Matrix projection{};
    for (int basis=0;basis<3;++basis) {
        for (int other=0;other<=basis;++other) {
            float dot=0;
            for (int axis=0;axis<3;++axis) dot+=pose[basis*4+axis]*pose[other*4+axis];
            if (std::abs(dot-(basis==other?1.f:0.f))>.015f) return false;
        }
        const int column=basis==2?3:basis;
        const float factor=basis==0?scale/aspect:basis==1?scale:-1.f;
        for (int axis=0;axis<3;++axis) {
            projection[axis*4+column]=pose[basis*4+axis]*factor;
            projection[12+column]-=pose[12+axis]*projection[axis*4+column];
        }
    }
    result=projection;
    return true;
}
struct ScreenPoint { float x=0,y=0; };
inline bool WorldToScreen(const Matrix& m,const std::array<float,3>& point,
                          float left,float top,float width,float height,ScreenPoint& result) {
    if (!Finite(m) || !std::isfinite(width) || !std::isfinite(height) || width<=0 || height<=0) return false;
    float c[4]{};
    for (int j=0;j<4;++j) {
        c[j]=m[12+j];
        for (int k=0;k<3;++k) c[j]+=point[k]*m[4*k+j];
        if (!std::isfinite(c[j])) return false;
    }
    // Positive clip-W frontal convention requires visual confirmation on this build.
    if (c[3]<=0.001f) return false;
    const float x=c[0]/c[3],y=c[1]/c[3];
    if (x< -1 || x>1 || y< -1 || y>1) return false;
    result.x=left+(1+x)*width*0.5f;
    result.y=top+(1-y)*height*0.5f;
    return std::isfinite(result.x) && std::isfinite(result.y);
}
}
