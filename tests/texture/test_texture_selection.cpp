#include "texture/texture_selection.hpp"
using namespace sx::texture;
namespace {
constexpr Rgba8 white{255,255,255,255};
TextureDocument doc(){TextureDocument d{};d.width=4;d.height=3;d.original_pixels.resize(12,white);return d;}
bool rectangle_clips_to_texture(){
 TextureSelection s(4,3);if(s.select_rectangle({-1,1,3,4})!=TextureEditError::None)return false;
 return s.has_selection()&&s.contains(0,1)&&s.contains(1,2)&&!s.contains(2,1)&&!s.contains(0,0);
}
bool invert_and_clear(){
 TextureSelection s(4,3);if(s.invert()!=TextureEditError::None||!s.contains(3,2))return false;
 if(s.select_rectangle({1,1,2,1})!=TextureEditError::None||s.invert()!=TextureEditError::None)return false;
 return s.contains(0,0)&&!s.contains(1,1)&&!s.contains(2,1)&&s.contains(3,2)
   &&(s.clear(),!s.has_selection()&&!s.contains(0,0));
}
bool move_selection_is_one_undo_step(){
 auto d=doc();d.original_pixels[5]={255,0,0,255};TextureEditBuffer b(d);TextureSelection s(4,3);
 if(s.select_rectangle({1,1,1,1})!=TextureEditError::None)return false;
 if(s.move_contents(b,1,0)!=TextureEditError::None)return false;
 if(b.pixels()[5].a!=0||b.pixels()[6].r!=255||!s.contains(2,1))return false;
 if(b.undo()!=TextureEditError::None)return false;
 return b.pixels()[5].r==255&&b.pixels()[6]==white;
}
bool overlapping_move_preserves_every_selected_pixel(){
 auto d=doc();d.original_pixels[4]={255,0,0,255};d.original_pixels[5]={0,255,0,255};
 TextureEditBuffer b(d);TextureSelection s(4,3);
 if(s.select_rectangle({0,1,2,1})!=TextureEditError::None)return false;
 if(s.move_contents(b,1,0)!=TextureEditError::None)return false;
 return b.pixels()[4].a==0&&b.pixels()[5].r==255&&b.pixels()[5].g==0
   &&b.pixels()[6].g==255&&s.contains(1,1)&&s.contains(2,1);
}
bool rejects_dimension_mismatch(){
 TextureSelection s(4,3);TextureDocument d{};d.width=2;d.height=2;d.original_pixels.resize(4);
 TextureEditBuffer b(d);return s.move_contents(b,1,0)==TextureEditError::OutOfBounds;
}
}
int main(){return rectangle_clips_to_texture()&&invert_and_clear()&&move_selection_is_one_undo_step()&&overlapping_move_preserves_every_selected_pixel()&&rejects_dimension_mismatch()?0:1;}
