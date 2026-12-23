#include "texture/brush_engine.hpp"
using namespace sx::texture;
namespace {
constexpr Rgba8 base{0,0,255,255}; constexpr Rgba8 red{255,0,0,255};
TextureDocument doc(){ TextureDocument d{}; d.width=5; d.height=5; d.original_pixels.resize(25,base); return d; }
bool paints_and_undoes_as_one_step(){ TextureEditBuffer b(doc()); BrushSettings s{}; s.color=red;
 if(BrushEngine::paint_stamp(b,2,2,s)!=TextureEditError::None||b.pixels()[12]!=red)return false;
 return b.undo()==TextureEditError::None&&b.pixels()[12]==base&&b.undo()==TextureEditError::InvalidHistoryState; }
bool square_footprint(){ TextureEditBuffer b(doc()); BrushSettings s{}; s.shape=BrushShape::Square;s.diameter=3;s.color=red;
 if(BrushEngine::paint_stamp(b,2,2,s)!=TextureEditError::None)return false; int n=0;for(auto p:b.pixels())if(p==red)++n;return n==9; }
bool circle_clips_at_edges(){ TextureEditBuffer b(doc()); BrushSettings s{};s.diameter=3;s.color=red;
 if(BrushEngine::paint_stamp(b,0,0,s)!=TextureEditError::None)return false;int n=0;for(auto p:b.pixels())if(p==red)++n;return n>0&&n<9; }
bool opacity_and_eraser(){ TextureEditBuffer b(doc());BrushSettings s{};s.color=red;s.opacity=128;
 if(BrushEngine::paint_stamp(b,2,2,s)!=TextureEditError::None)return false;auto p=b.pixels()[12];
 if(p.r<127||p.r>129||p.b<126||p.b>128)return false;s.eraser=true;s.opacity=255;
 return BrushEngine::paint_stamp(b,2,2,s)==TextureEditError::None&&b.pixels()[12].a==0; }
bool validates_settings(){ TextureEditBuffer b(doc());BrushSettings s{};s.color=red;s.diameter=0;
 if(BrushEngine::paint_stamp(b,2,2,s)!=TextureEditError::OutOfBounds)return false;s.diameter=1;s.opacity=0;
 return BrushEngine::paint_stamp(b,2,2,s)==TextureEditError::None&&!b.is_dirty(); }
}
int main(){return paints_and_undoes_as_one_step()&&square_footprint()&&circle_clips_at_edges()&&opacity_and_eraser()&&validates_settings()?0:1;}
