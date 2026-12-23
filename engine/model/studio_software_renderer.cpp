#include "model/studio_software_renderer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>

namespace sx::model {
namespace {
struct Vec3 { float x{}, y{}, z{}; };
Vec3 sub(StudioVector3V10 a, StudioVector3V10 b) noexcept {
    return {a.x-b.x,a.y-b.y,a.z-b.z};
}
float dot(Vec3 a, Vec3 b) noexcept { return a.x*b.x+a.y*b.y+a.z*b.z; }
Vec3 cross(Vec3 a, Vec3 b) noexcept {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
bool normalize(Vec3& v) noexcept {
    const float n=std::sqrt(dot(v,v));
    if (!std::isfinite(n) || n < 1.0e-7f) return false;
    v.x/=n; v.y/=n; v.z/=n; return true;
}
struct ScreenVertex { float x{}, y{}, z{}, u{}, v{}; };

void put_pixel(StudioSoftwareFrameV10& frame, std::size_t index,
               const StudioTextureV10* texture, float u, float v) noexcept {
    std::uint8_t r=190,g=195,b=205;
    if (texture && texture->width>0 && texture->height>0) {
        const auto w=static_cast<std::size_t>(texture->width);
        const auto h=static_cast<std::size_t>(texture->height);
        if (w <= std::numeric_limits<std::size_t>::max()/h
            && texture->indexed_pixels.size() >= w*h) {
            const auto wrap=[](int value,int extent) {
                const int m=value%extent; return m<0?m+extent:m;
            };
            const int tx=wrap(static_cast<int>(std::floor(u*w)),texture->width);
            const int ty=wrap(static_cast<int>(std::floor(v*h)),texture->height);
            const auto palette_index=texture->indexed_pixels[
                static_cast<std::size_t>(ty)*w+static_cast<std::size_t>(tx)];
            const auto p=static_cast<std::size_t>(palette_index)*3;
            r=texture->palette_rgb[p]; g=texture->palette_rgb[p+1]; b=texture->palette_rgb[p+2];
        }
    }
    frame.rgba[index*4]=r; frame.rgba[index*4+1]=g;
    frame.rgba[index*4+2]=b; frame.rgba[index*4+3]=255;
}
} // namespace

StudioSoftwareRenderResultV10 render_studio_model_software_v10(
    const StudioModelDocument& document, const StudioOrbitCameraV10& camera,
    std::uint32_t width, std::uint32_t height,
    const StudioSoftwareRenderOptionsV10& options) noexcept {
    StudioSoftwareRenderResultV10 result{};
    if (!document.is_loaded() || !document.triangles() || !document.render_batches()
        || !document.textures()) {
        result.error=StudioSoftwareRenderErrorV10::ModelNotLoaded; return result;
    }
    if (width==0 || height==0 || width>8192 || height>8192) {
        result.error=StudioSoftwareRenderErrorV10::InvalidDimensions; return result;
    }
    if (!std::isfinite(camera.target.x) || !std::isfinite(camera.target.y)
        || !std::isfinite(camera.target.z) || !std::isfinite(camera.yaw_degrees)
        || !std::isfinite(camera.pitch_degrees) || !std::isfinite(camera.distance)
        || camera.distance<=0.0f) {
        result.error=StudioSoftwareRenderErrorV10::InvalidCamera; return result;
    }
    if (!std::isfinite(options.vertical_fov_degrees)
        || options.vertical_fov_degrees<=1.0f || options.vertical_fov_degrees>=179.0f
        || !std::isfinite(options.near_plane) || !std::isfinite(options.far_plane)
        || options.near_plane<=0.0f || options.far_plane<=options.near_plane) {
        result.error=StudioSoftwareRenderErrorV10::InvalidOptions; return result;
    }
    try {
        const auto pixel_count=static_cast<std::size_t>(width)*height;
        if (pixel_count>std::numeric_limits<std::size_t>::max()/4) {
            result.error=StudioSoftwareRenderErrorV10::InvalidDimensions; return result;
        }
        result.frame.width=width; result.frame.height=height;
        result.frame.rgba.resize(pixel_count*4);
        std::vector<float> depth(pixel_count,std::numeric_limits<float>::infinity());
        for (std::size_t i=0;i<pixel_count;++i) {
            for (std::size_t c=0;c<4;++c) result.frame.rgba[i*4+c]=options.clear_color[c];
        }

        const auto eye=camera.eye_position();
        Vec3 forward=sub(camera.target,eye);
        if (!normalize(forward)) {
            result.error=StudioSoftwareRenderErrorV10::InvalidCamera; return result;
        }
        Vec3 world_up{0,0,1};
        Vec3 right=cross(forward,world_up);
        if (!normalize(right)) {
            world_up={0,1,0}; right=cross(forward,world_up);
            if (!normalize(right)) {
                result.error=StudioSoftwareRenderErrorV10::InvalidCamera; return result;
            }
        }
        Vec3 up=cross(right,forward);
        if (!normalize(up)) {
            result.error=StudioSoftwareRenderErrorV10::InvalidCamera; return result;
        }
        const float tangent=std::tan(options.vertical_fov_degrees*0.00872664625997f);
        const float aspect=static_cast<float>(width)/static_cast<float>(height);
        const float focal=1.0f/tangent;

        const auto project=[&](const StudioRenderVertexV10& vertex,ScreenVertex& out) {
            const Vec3 relative=sub(vertex.position,eye);
            const float cx=dot(relative,right), cy=dot(relative,up), cz=dot(relative,forward);
            if (!std::isfinite(cz) || cz<options.near_plane || cz>options.far_plane) return false;
            const float nx=(cx*focal/aspect)/cz;
            const float ny=(cy*focal)/cz;
            out.x=(nx*0.5f+0.5f)*static_cast<float>(width);
            out.y=(0.5f-ny*0.5f)*static_cast<float>(height);
            out.z=cz; out.u=vertex.u; out.v=vertex.v;
            return std::isfinite(out.x)&&std::isfinite(out.y);
        };

        for (std::size_t batch_index=0;batch_index<document.render_batches()->size();++batch_index) {
            const auto batch=document.render_batch_view(batch_index);
            if (!batch) continue;
            for (const auto& triangle:batch->triangles) {
                ScreenVertex a{},b{},c{};
                if (!project(triangle.vertices[0],a)||!project(triangle.vertices[1],b)
                    ||!project(triangle.vertices[2],c)) continue;
                const float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
                if (!std::isfinite(area)||std::abs(area)<1.0e-7f) continue;
                const int min_x=std::max(0,static_cast<int>(std::floor(std::min({a.x,b.x,c.x}))));
                const int max_x=std::min(static_cast<int>(width)-1,static_cast<int>(std::ceil(std::max({a.x,b.x,c.x}))));
                const int min_y=std::max(0,static_cast<int>(std::floor(std::min({a.y,b.y,c.y}))));
                const int max_y=std::min(static_cast<int>(height)-1,static_cast<int>(std::ceil(std::max({a.y,b.y,c.y}))));
                for (int y=min_y;y<=max_y;++y) for (int x=min_x;x<=max_x;++x) {
                    const float px=static_cast<float>(x)+0.5f,py=static_cast<float>(y)+0.5f;
                    const float wa=((b.x-px)*(c.y-py)-(b.y-py)*(c.x-px))/area;
                    const float wb=((c.x-px)*(a.y-py)-(c.y-py)*(a.x-px))/area;
                    const float wc=1.0f-wa-wb;
                    if (wa<0.0f||wb<0.0f||wc<0.0f) continue;
                    const float reciprocal=wa/a.z+wb/b.z+wc/c.z;
                    if (!std::isfinite(reciprocal)||reciprocal<=0.0f) continue;
                    const float z=1.0f/reciprocal;
                    const auto pixel=static_cast<std::size_t>(y)*width+static_cast<std::size_t>(x);
                    if (z>=depth[pixel]) continue;
                    const float u=(wa*a.u/a.z+wb*b.u/b.z+wc*c.u/c.z)/reciprocal;
                    const float v=(wa*a.v/a.z+wb*b.v/b.z+wc*c.v/c.z)/reciprocal;
                    depth[pixel]=z;
                    put_pixel(result.frame,pixel,batch->texture,u,v);
                }
            }
        }
        return result;
    } catch (const std::bad_alloc&) {
        result.frame={}; result.error=StudioSoftwareRenderErrorV10::AllocationFailure; return result;
    } catch (...) {
        result.frame={}; result.error=StudioSoftwareRenderErrorV10::AllocationFailure; return result;
    }
}

} // namespace sx::model
