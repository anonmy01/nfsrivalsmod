#pragma once
#include "../core/esp_math.h"
#include "../modules/esp_service.h"
#include "../modules/lan_race.h"
#include <imgui.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace nfsmod::ui::ghost {
using lan::Point;
struct Options {
    bool enabled=true, approximate=false;
    float zoom=1.f;
    float fov=60, elevation=2.3f, tilt=9;
};
struct Motion {
    Point position{}, forward{0,0,1};
    lan::Tick last=0;
    void Place(const Point& target,const Point& heading) {
        position=target;
        forward=heading;
    }
    void Update(const Point& target,const Point* heading,lan::Tick now) {
        const bool jump=!last || now<last || now-last>250 || lan::Distance(position,target)>20;
        const float weight=jump?1.f:1.f-std::exp(-float(now-last)/36.f);
        for (int axis=0;axis<3;++axis) position[axis]+=weight*(target[axis]-position[axis]);
        if (heading) {
            for (int axis=0;axis<3;++axis) forward[axis]+=weight*((*heading)[axis]-forward[axis]);
            const float length=lan::Distance(forward,{});
            if (length>.1f) for (float& component:forward) component/=length;
            else forward=*heading;
        }
        last=now;
    }
};
inline bool Chase(const Point& origin,const Point& heading,const Options& options,bool mirror,float aspect,esp::Matrix& matrix) {
    const float length=std::hypot(heading[0],heading[2]);
    if (!(length>.15f) || !(aspect>0)) return false;
    const float horizontal=heading[0]/length, depth=heading[2]/length;
    const float angle=options.tilt*.017453293f;
    const float scale=1.f/std::tan(options.fov*.008726646f);
    const float side=(mirror?-1.f:1.f)*scale/aspect;
    const Point eye{origin[0]-6*horizontal,origin[1]+options.elevation,origin[2]-6*depth};
    matrix={depth*side,horizontal*std::sin(angle)*scale,0,horizontal*std::cos(angle),
            0,std::cos(angle)*scale,0,-std::sin(angle),
            -horizontal*side,depth*std::sin(angle)*scale,0,depth*std::cos(angle),
            0,0,0,0};
    for (int column=0;column<4;++column)
        for (int axis=0;axis<3;++axis) matrix[12+column]-=eye[axis]*matrix[axis*4+column];
    return esp::Finite(matrix);
}

enum class View { None, Native, Pose, Chase };
inline View Resolve(const esp::Snapshot& world,const esp::Entity& player,const Options& options,bool mirror,float aspect,esp::Matrix& matrix) {
    if (world.cameraValid && esp::Finite(world.viewProjection)) {
        matrix=world.viewProjection;
        return View::Native;
    }
    if (esp::PoseProjection(world.cameraPose,world.cameraFov,aspect,matrix)) {
        for (int row=0;row<4;++row) {
            matrix[4*row]*=options.zoom;
            matrix[4*row+1]*=options.zoom;
        }
        return View::Pose;
    }
    if (options.approximate && player.forwardValid && Chase(player.position,player.forward,options,mirror,aspect,matrix)) return View::Chase;
    return View::None;
}
inline bool Draw(const Motion& car,const esp::Matrix& matrix,float meters,bool estimate,bool oriented,
                 const char* label="LAN",bool personal=false) {
    if (!(meters>=1.5f && meters<=300.f)) return false;
    auto* viewport=ImGui::GetMainViewport();
    auto* draw=ImGui::GetBackgroundDrawList();
    const auto& heading=car.forward;
    const float length=std::hypot(heading[0],heading[2]);
    if (!(length>.1f)) return false;
    const Point lateral{heading[2]/length,0,-heading[0]/length};
    const Point up{-heading[1]*heading[0]/length,length,-heading[1]*heading[2]/length};
    auto project=[&](const Point& offset,ImVec2& pixel,float& depth) {
        Point vertex=car.position;
        depth=matrix[15];
        for (int axis=0;axis<3;++axis) {
            vertex[axis]+=offset[0]*lateral[axis]+offset[1]*up[axis]+offset[2]*heading[axis];
            depth+=vertex[axis]*matrix[axis*4+3];
        }
        esp::ScreenPoint screen;
        if (depth<.5f || !esp::WorldToScreen(matrix,vertex,viewport->Pos.x,viewport->Pos.y,
            viewport->Size.x,viewport->Size.y,screen)) return false;
        pixel={screen.x,screen.y};
        return true;
    };
    ImVec2 anchor;
    float centerDepth=0;
    if (!project({},anchor,centerDepth) || centerDepth<2.6f) return false;
    const auto aqua=personal?IM_COL32(226,189,255,240):IM_COL32(88,255,234,235);
    const auto body=personal?IM_COL32(153,90,235,150):IM_COL32(8,168,182,173);
    const auto glass=IM_COL32(5,24,43,213),rim=personal?IM_COL32(189,128,255,195):IM_COL32(62,239,226,183);
    const auto trim=IM_COL32(4,19,36,226);
    const auto highlight=personal?IM_COL32(219,165,255,197):IM_COL32(84,255,235,199);
    if (oriented && meters<125) {
        if (meters<55) {
            std::array<ImVec2,24> shadow{};
            bool visible=true;
            for (unsigned index=0;index<shadow.size();++index) {
                const float angle=index*6.2831853f/shadow.size();
                float depth=0;
                if (!project({1.14f*std::cos(angle),-.53f,2.45f*std::sin(angle)},shadow[index],depth)) { visible=false; break; }
            }
            if (visible) {
                if ((shadow[6].x-shadow[0].x)*(shadow[12].y-shadow[0].y)<(shadow[6].y-shadow[0].y)*(shadow[12].x-shadow[0].x))
                    std::reverse(shadow.begin(),shadow.end());
                draw->AddConvexPolyFilled(shadow.data(),int(shadow.size()),IM_COL32(2,11,22,100));
            }
        }
        struct Face { ImVec2 vertices[4]; float depth; ImU32 color; };
        std::array<Face,64> faces{};
        size_t count=0;
        auto quad=[&](Point first,Point second,Point third,Point fourth,ImU32 color) {
            if (count>=faces.size()) return;
            Face face{};
            int index=0;
            for (const auto& corner:{first,second,third,fourth}) {
                float depth=0;
                if (!project(corner,face.vertices[index++],depth)) return;
                face.depth+=depth;
            }
            face.color=color;
            faces[count++]=face;
        };
        struct Section { float longitudinal,half,height; };
        const Section profile[]={{-2.18f,.88f,.24f},{-1.42f,.99f,.32f},{-.68f,.69f,.72f},
            {-.22f,.68f,.76f},{.42f,.67f,.71f},{1.32f,.96f,.24f},{2.24f,.82f,.03f}};
        for (int index=0;index<6;++index) {
            const auto& from=profile[index];
            const auto& to=profile[index+1];
            quad({-from.half,from.height,from.longitudinal},{from.half,from.height,from.longitudinal},
                {to.half,to.height,to.longitudinal},{-to.half,to.height,to.longitudinal},
                index==1 || index==4?glass:body);
        }
        for (float side:{-1.f,1.f}) {
            const Section belt[]={{-2.18f,.88f,.24f},{-1.42f,.99f,.32f},{.5f,.93f,.17f},{1.32f,.96f,.24f},{2.24f,.82f,.03f}};
            for (int index=0;index<4;++index) {
                const auto& from=belt[index]; const auto& to=belt[index+1];
                quad({side*from.half,from.height,from.longitudinal},{side*to.half,to.height,to.longitudinal},
                     {side*to.half,-.36f,to.longitudinal},{side*from.half,-.36f,from.longitudinal},body);
            }
            quad({side*.99f,.32f,-1.42f},{side*.69f,.72f,-.68f},{side*.67f,.71f,.42f},{side*.96f,.24f,1.32f},glass);
            quad({side*.98f,.29f,-1.41f},{side*.69f,.72f,-.68f},{side*.72f,.70f,-.47f},{side*.97f,.26f,-.68f},body);
            quad({side*.99f,.04f,-.97f},{side*.98f,.13f,-.3f},{side*.98f,-.18f,-.65f},{side*.99f,-.29f,-.93f},trim);
            quad({side*.97f,-.3f,-1.16f},{side*.97f,-.26f,1.14f},{side*.99f,-.37f,1.14f},{side*.99f,-.37f,-1.16f},highlight);
            quad({side*.55f,.25f,-2.04f},{side*.55f,.59f,-2.12f},{side*.55f,.59f,-1.97f},{side*.55f,.26f,-1.88f},trim);
            quad({side*.98f,.53f,-2.22f},{side*.98f,.68f,-2.22f},{side*.98f,.64f,-1.90f},{side*.98f,.54f,-1.90f},body);
            quad({side*.33f,.23f,1.39f},{side*.52f,.22f,1.41f},{side*.38f,.095f,2.f},{side*.22f,.10f,1.97f},trim);
            for (float axle:{-1.4f,1.4f}) {
                quad({side*.75f,-.15f,axle-.32f},{side*1.f,-.15f,axle-.32f},{side*1.f,-.51f,axle-.28f},{side*.75f,-.51f,axle-.28f},trim);
                quad({side*.75f,-.15f,axle+.32f},{side*1.f,-.15f,axle+.32f},{side*1.f,-.51f,axle+.28f},{side*.75f,-.51f,axle+.28f},trim);
            }
        }
        quad({-.98f,.59f,-2.22f},{.98f,.59f,-2.22f},{.98f,.58f,-1.9f},{-.98f,.58f,-1.9f},trim);
        quad({-.98f,.59f,-2.22f},{.98f,.59f,-2.22f},{.98f,.54f,-2.22f},{-.98f,.54f,-2.22f},highlight);
        quad({-.92f,-.29f,-2.19f},{.92f,-.29f,-2.19f},{.84f,-.43f,-2.21f},{-.84f,-.43f,-2.21f},trim);
        quad({-.89f,-.31f,2.25f},{.89f,-.31f,2.25f},{.89f,-.38f,2.29f},{-.89f,-.38f,2.29f},trim);
        quad({-.88f,.24f,-2.18f},{.88f,.24f,-2.18f},{.91f,-.36f,-2.16f},{-.91f,-.36f,-2.16f},glass);
        quad({-.82f,.03f,2.24f},{.82f,.03f,2.24f},{.85f,-.36f,2.16f},{-.85f,-.36f,2.16f},glass);
        std::sort(faces.begin(),faces.begin()+count,[](const Face& left,const Face& right){return left.depth>right.depth;});
        for (size_t index=0;index<count;++index) {
            auto& face=faces[index];
            auto& vertices=face.vertices;
            const auto& start=vertices[0];
            if ((vertices[1].x-start.x)*(vertices[2].y-start.y)<(vertices[1].y-start.y)*(vertices[2].x-start.x))
                std::swap(vertices[1],vertices[3]);
            draw->AddConvexPolyFilled(vertices,4,face.color);
            if (face.color!=trim) draw->AddPolyline(vertices,4,rim,.85f,ImDrawFlags_Closed);
        }
        const float sideView=lateral[0]*matrix[3]+lateral[2]*matrix[11];
        if (std::abs(sideView)>.08f && meters<60) {
            const float edge=sideView>0?-1.01f:1.01f;
            for (float axle:{-1.4f,1.4f}) {
                for (float radius:{.36f,.255f,.075f}) {
                    std::array<ImVec2,20> circle;
                    bool complete=true;
                    for (size_t index=0;index<circle.size();++index) {
                        const float angle=6.2831853f*index/circle.size();
                        float depth=0;
                        if (!project({edge,-.17f+radius*std::sin(angle),axle+radius*std::cos(angle)},circle[index],depth)) {
                            complete=false;
                            break;
                        }
                    }
                    if (!complete) break;
                    const auto& first=circle.front();
                    if ((circle[5].x-first.x)*(circle[10].y-first.y)<(circle[5].y-first.y)*(circle[10].x-first.x))
                        std::reverse(circle.begin(),circle.end());
                    draw->AddConvexPolyFilled(circle.data(),20,radius>.3f?IM_COL32(4,20,31,230):radius>.1f?glass:rim);
                    if (radius>.2f && radius<.3f) {
                        const ImVec2 hub{(circle[0].x+circle[10].x)*.5f,(circle[0].y+circle[10].y)*.5f};
                        for (int spoke=0;spoke<20;spoke+=2) draw->AddLine(hub,circle[spoke],spoke%4?rim:highlight,1.25f);
                    }
                    draw->AddPolyline(circle.data(),20,rim,1.f,ImDrawFlags_Closed);
                }
            }
        }
        const bool rear=heading[0]*matrix[3]+heading[1]*matrix[7]+heading[2]*matrix[11]>0;
        const float end=rear?-2.19f:2.25f, height=rear?.12f:-.04f;
        if (rear && meters<70) {
            ImVec2 tailLeft,tailRight;
            float tailDepth=0;
            if (project({-.82f,.10f,-2.20f},tailLeft,tailDepth) && project({.82f,.10f,-2.20f},tailRight,tailDepth)) {
                draw->AddLine(tailLeft,tailRight,IM_COL32(255,25,64,80),std::clamp(82.f/centerDepth,2.f,9.f));
                draw->AddLine(tailLeft,tailRight,IM_COL32(255,71,91,248),std::clamp(22.f/centerDepth,1.f,3.f));
            }
            ImVec2 left,right;
            float depth=0;
            if (project({-.98f,.51f,-2.07f},left,depth) && project({.98f,.51f,-2.07f},right,depth)) {
                draw->AddLine(left,right,glass,std::clamp(94.f/centerDepth,2.f,10.f));
                draw->AddLine(left,right,rim,std::clamp(26.f/centerDepth,1.f,3.f));
            }
        }
        for (float side:{-1.f,1.f}) {
            ImVec2 inner,outer;
            float depth=0;
            if (project({side*.34f,height,end},inner,depth) && project({side*.78f,height+.035f,end},outer,depth)) {
                draw->AddLine(inner,outer,rear?IM_COL32(255,34,60,62):IM_COL32(123,230,255,70),std::clamp(110.f/centerDepth,3.f,15.f));
                draw->AddLine(inner,outer,rear?IM_COL32(255,77,94,255):IM_COL32(231,255,252,255),std::clamp(45.f/centerDepth,1.5f,6.f));
            }
        }
    }
    ImVec2 roof;
    float depth=0;
    if (project({0,1.05f,0},roof,depth)) anchor=roof;
    char text[64];
    sprintf_s(text,"%.15s%s   %.0f m",label,estimate?" ~":"",meters);
    const auto size=ImGui::CalcTextSize(text);
    const float left=std::clamp(anchor.x-size.x*.5f,viewport->Pos.x+7,std::max(viewport->Pos.x+7,viewport->Pos.x+viewport->Size.x-size.x-7));
    const float top=std::max(viewport->Pos.y+5,anchor.y-size.y-17);
    draw->AddRectFilled({left-6,top-3},{left+size.x+6,top+size.y+3},IM_COL32(5,21,30,207),4);
    draw->AddText({left,top},aqua,text);
    draw->AddTriangleFilled({anchor.x-4,top+size.y+6},{anchor.x+4,top+size.y+6},{anchor.x,top+size.y+11},aqua);
    return true;
}
}
