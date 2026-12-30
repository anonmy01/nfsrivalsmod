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
    float roll=0, wheel=0;
    bool drifting=false, airborne=false, braking=false;
    void Place(const Point& target,const Point& heading) {
        position=target;
        forward=heading;
    }
    void Update(const Point& target,const Point* heading,lan::Tick now) {
        const bool jump=!last || now<last || now-last>250 || lan::Distance(position,target)>20;
        const float weight=jump?1.f:1.f-std::exp(-float(now-last)/36.f);
        position=target;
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
    const auto& native=world.viewProjection;
    if (world.cameraValid && esp::Finite(native) && std::hypot(native[3],native[7],native[11])>.01f &&
        lan::Distance(world.cameraPosition,player.position)<25.f) {
        matrix=world.viewProjection;
        return View::Native;
    }
    if (esp::PoseProjection(world.cameraPose,world.cameraFov,aspect,matrix) &&
        lan::Distance({world.cameraPose[12],world.cameraPose[13],world.cameraPose[14]},player.position)<25.f) {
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
                 const char* label="LAN",bool personal=false,bool solid=false,bool police=false,const char* model="") {
    if (!(meters>=1.5f && meters<=300.f)) return false;
    auto* viewport=ImGui::GetMainViewport();
    auto* draw=ImGui::GetBackgroundDrawList();
    Point heading=car.forward;
    const float magnitude=lan::Distance(heading,{});
    if (!std::isfinite(magnitude) || magnitude<.1f) return false;
    for (float& component:heading) component/=magnitude;
    const float length=std::hypot(heading[0],heading[2]);
    const float roll=std::isfinite(car.roll)?car.roll:0.f;
    const float cosine=std::cos(roll),sine=std::sin(roll);
    const Point right=length>.0001f?Point{heading[2]/length,0,-heading[0]/length}:Point{1,0,0};
    const Point vertical{heading[1]*right[2],length,-heading[1]*right[0]};
    Point lateral{},up{};
    for (int axis=0;axis<3;++axis) {
        lateral[axis]=right[axis]*cosine+vertical[axis]*sine;
        up[axis]=vertical[axis]*cosine-right[axis]*sine;
    }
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
    const auto body=solid?(police?IM_COL32(230,238,247,255):IM_COL32(224,70,18,255)):personal?IM_COL32(153,90,235,150):IM_COL32(8,168,182,173);
    const auto glass=IM_COL32(5,24,43,solid?255:213);
    const auto rim=solid?IM_COL32(180,202,225,150):personal?IM_COL32(189,128,255,195):IM_COL32(62,239,226,183);
    const auto trim=IM_COL32(4,19,36,226);
    const auto highlight=solid?(police?IM_COL32(36,48,65,255):IM_COL32(255,152,36,255)):personal?IM_COL32(219,165,255,197):IM_COL32(84,255,235,199);
    if (oriented && meters<125) {
        const float wheelHeight=car.airborne?-.26f:-.17f;
        const float phase=std::isfinite(car.wheel)?std::remainder(car.wheel,6.2831853f):0.f;
        if (!car.airborne && meters<55) {
            auto ground=[&](float across,float along) {
                return Point{across*cosine-.53f*sine,-across*sine-.53f*cosine,along};
            };
            auto pool=[&](float across,float along,float width,float reach,ImU32 color) {
                std::array<ImVec2,20> points{};
                float depth=0;
                for (size_t index=0;index<points.size();++index) {
                    const float angle=6.2831853f*index/points.size();
                    if (!project(ground(across+width*std::cos(angle),along+reach*std::sin(angle)),points[index],depth)) return;
                }
                if ((points[5].x-points[0].x)*(points[10].y-points[0].y)<(points[5].y-points[0].y)*(points[10].x-points[0].x))
                    std::reverse(points.begin(),points.end());
                draw->AddConvexPolyFilled(points.data(),int(points.size()),color);
            };
            pool(0,0,1.22f,2.52f,IM_COL32(2,11,22,45));
            pool(0,0,1.04f,2.30f,IM_COL32(2,11,22,86));
            for (float side:{-1.f,1.f}) {
                pool(side*.78f,4.22f,1.12f,2.45f,IM_COL32(149,220,255,18));
                pool(side*.65f,3.40f,.66f,1.54f,IM_COL32(195,246,255,27));
                pool(side*.61f,-2.34f,.58f,car.braking?1.18f:.62f,IM_COL32(255,29,48,car.braking?64:18));
                if (!car.drifting) continue;
                pool(side*.88f,-2.40f,.105f,1.12f,IM_COL32(9,20,31,95));
                for (int puff=0;puff<6;++puff) {
                    const float progress=(puff+.5f+.35f*std::sin(phase+puff))/6.f;
                    ImVec2 center;
                    float depth=0;
                    Point smoke=ground(side*(.88f+.52f*progress),-1.65f-2.5f*progress);
                    smoke[0]+=sine*.68f*progress;
                    smoke[1]+=cosine*.68f*progress;
                    if (project(smoke,center,depth)) {
                        const float radius=std::clamp((.13f+.45f*progress)*viewport->Size.y/depth,1.f,75.f);
                        draw->AddCircleFilled(center,radius,IM_COL32(203,233,244,52-8*puff),16);
                    }
                }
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
                index==1 || index==4?glass:index==2 || index==3?highlight:body);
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
                for (float end:{-.32f,.32f})
                    quad({side*.75f,wheelHeight,axle+end},{side*1.f,wheelHeight,axle+end},
                         {side*1.f,wheelHeight-.34f,axle+end*.75f},{side*.75f,wheelHeight-.34f,axle+end*.75f},trim);
            }
        }
        if (car.airborne) quad({-.85f,-.36f,-2.16f},{.85f,-.36f,-2.16f},{.85f,-.36f,2.16f},{-.85f,-.36f,2.16f},trim);
        quad({-.98f,.59f,-2.22f},{.98f,.59f,-2.22f},{.98f,.58f,-1.9f},{-.98f,.58f,-1.9f},trim);
        quad({-.98f,.59f,-2.22f},{.98f,.59f,-2.22f},{.98f,.54f,-2.22f},{-.98f,.54f,-2.22f},highlight);
        quad({-.92f,-.29f,-2.19f},{.92f,-.29f,-2.19f},{.84f,-.43f,-2.21f},{-.84f,-.43f,-2.21f},trim);
        quad({-.89f,-.31f,2.25f},{.89f,-.31f,2.25f},{.89f,-.38f,2.29f},{-.89f,-.38f,2.29f},trim);
        quad({-.88f,.24f,-2.18f},{.88f,.24f,-2.18f},{.91f,-.36f,-2.16f},{-.91f,-.36f,-2.16f},glass);
        quad({-.82f,.03f,2.24f},{.82f,.03f,2.24f},{.85f,-.36f,2.16f},{-.85f,-.36f,2.16f},glass);
        if (solid && police) {
            for (float side:{-1.f,1.f}) {
                const auto color=side<0?IM_COL32(255,35,52,255):IM_COL32(32,114,255,255);
                quad({0,.82f,-.32f},{side*.56f,.82f,-.32f},{side*.56f,.82f,-.1f},{0,.82f,-.1f},color);
                quad({0,.76f,-.32f},{side*.56f,.76f,-.32f},{side*.56f,.82f,-.32f},{0,.82f,-.32f},color);
                quad({0,.76f,-.1f},{side*.56f,.76f,-.1f},{side*.56f,.82f,-.1f},{0,.82f,-.1f},color);
            }
        }
        std::sort(faces.begin(),faces.begin()+count,[](const Face& left,const Face& right){return left.depth>right.depth;});
        for (size_t index=0;index<count;++index) {
            auto& face=faces[index];
            auto& vertices=face.vertices;
            const auto& start=vertices[0];
            if ((vertices[1].x-start.x)*(vertices[2].y-start.y)<(vertices[1].y-start.y)*(vertices[2].x-start.x))
                std::swap(vertices[1],vertices[3]);
            draw->AddConvexPolyFilled(vertices,4,face.color);
            if (!solid && face.color!=trim) draw->AddPolyline(vertices,4,rim,.85f,ImDrawFlags_Closed);
        }
        const float sideView=lateral[0]*matrix[3]+lateral[1]*matrix[7]+lateral[2]*matrix[11];
        if (std::abs(sideView)>.08f && meters<60) {
            const float edge=sideView>0?-1.01f:1.01f;
            for (float axle:{-1.4f,1.4f}) {
                for (float radius:{.36f,.255f,.075f}) {
                    std::array<ImVec2,20> circle;
                    bool complete=true;
                    for (size_t index=0;index<circle.size();++index) {
                        const float angle=6.2831853f*index/circle.size()-phase;
                        float depth=0;
                        if (!project({edge,wheelHeight+radius*std::sin(angle),axle+radius*std::cos(angle)},circle[index],depth)) {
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
                        ImVec2 hub;
                        float depth=0;
                        if (!project({edge,wheelHeight,axle},hub,depth)) break;
                        const float width=std::clamp(24.f/depth,1.f,4.f);
                        if (car.braking) draw->AddPolyline(circle.data(),20,IM_COL32(255,83,38,176),width*2,ImDrawFlags_Closed);
                        for (int spoke=0;spoke<20;spoke+=4) {
                            draw->AddLine(hub,circle[spoke],highlight,width);
                            draw->AddLine(hub,circle[spoke+1],rim,width*.55f);
                        }
                    }
                    draw->AddPolyline(circle.data(),20,rim,1.f,ImDrawFlags_Closed);
                }
            }
        }
        const bool rear=heading[0]*matrix[3]+heading[1]*matrix[7]+heading[2]*matrix[11]>0;
        const bool stop=rear && car.braking;
        const ImU32 glow=rear?IM_COL32(255,24,47,stop?114:53):IM_COL32(121,216,255,75);
        const ImU32 lens=rear?(stop?IM_COL32(255,115,83,255):IM_COL32(248,45,67,240)):IM_COL32(236,253,255,255);
        auto lamp=[&](Point start,Point finish,float thickness) {
            ImVec2 first,second;
            float depth=0;
            if (!project(start,first,depth) || !project(finish,second,depth)) return;
            const float width=std::clamp(thickness/depth,1.25f,stop?8.f:5.f);
            draw->AddLine(first,second,glow,width*3.6f);
            draw->AddLine(first,second,glow,width*1.9f);
            draw->AddLine(first,second,lens,width);
        };
        const float end=rear?-2.19f:2.25f, height=rear?.12f:-.04f;
        if (rear && meters<70) {
            lamp({-.82f,.10f,-2.20f},{.82f,.10f,-2.20f},stop?35.f:16.f);
            ImVec2 left,right;
            float depth=0;
            if (project({-.98f,.51f,-2.07f},left,depth) && project({.98f,.51f,-2.07f},right,depth)) {
                draw->AddLine(left,right,glass,std::clamp(94.f/centerDepth,2.f,10.f));
                draw->AddLine(left,right,rim,std::clamp(26.f/centerDepth,1.f,3.f));
            }
            if (stop) lamp({-.36f,.56f,-2.23f},{.36f,.56f,-2.23f},42.f);
        }
        for (float side:{-1.f,1.f}) {
            const Point corner{side*.78f,height+.035f,end};
            lamp({side*.34f,height,end},corner,stop?82.f:43.f);
            if (meters<60) {
                lamp(corner,{side*.84f,height-.07f,end},stop?52.f:28.f);
                if (!rear) lamp({side*.49f,height-.07f,end},{side*.69f,height-.055f,end},54.f);
            }
        }
    }
    ImVec2 roof;
    float depth=0;
    if (project({0,1.05f,0},roof,depth)) anchor=roof;
    char text[64];
    if (solid && meters<80 && model[0]) sprintf_s(text,"%.15s%s   %.0f m   %.25s",label,estimate?" ~":"",meters,model);
    else sprintf_s(text,"%.15s%s   %.0f m",label,estimate?" ~":"",meters);
    const auto size=ImGui::CalcTextSize(text);
    const float left=std::clamp(anchor.x-size.x*.5f,viewport->Pos.x+7,std::max(viewport->Pos.x+7,viewport->Pos.x+viewport->Size.x-size.x-7));
    const float top=std::max(viewport->Pos.y+5,anchor.y-size.y-17);
    draw->AddRectFilled({left-6,top-3},{left+size.x+6,top+size.y+3},IM_COL32(5,21,30,207),4);
    draw->AddText({left,top},aqua,text);
    draw->AddTriangleFilled({anchor.x-4,top+size.y+6},{anchor.x+4,top+size.y+6},{anchor.x,top+size.y+11},aqua);
    return true;
}
}
