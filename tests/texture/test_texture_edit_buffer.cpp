#include "texture/texture_edit_buffer.hpp"
#include <array>
#include <cstdint>

namespace {
using namespace sx::texture;
constexpr Rgba8 red{255,0,0,255};
constexpr Rgba8 green{0,255,0,255};
constexpr Rgba8 blue{0,0,255,255};
TextureDocument make_document() {
    TextureDocument d{}; d.width=2; d.height=2;
    d.original_pixels={red,green,blue,red}; return d;
}
bool validates_document_and_initial_state() {
    const auto d=make_document(); TextureEditBuffer b(d);
    return d.is_valid()&&b.is_valid()&&!b.is_dirty()&&b.width()==2&&b.height()==2;
}
bool rejects_invalid_document() {
    TextureDocument d{}; d.width=2; d.height=2; d.original_pixels={red};
    TextureEditBuffer b(d);
    return !b.is_valid()&&b.fill(blue)==TextureEditError::InvalidDocument;
}
bool sets_pixel_and_checks_bounds() {
    TextureEditBuffer b(make_document());
    return b.set_pixel(1,0,blue)==TextureEditError::None
      &&b.pixels()[1]==blue&&b.is_dirty()
      &&b.set_pixel(-1,0,red)==TextureEditError::OutOfBounds;
}
bool fills_image() {
    TextureEditBuffer b(make_document());
    return b.fill(green)==TextureEditError::None
      &&b.pixels()[0]==green&&b.pixels()[3]==green;
}
bool replaces_exact_rgba_color() {
    TextureEditBuffer b(make_document());
    return b.replace_color(red,blue)==TextureEditError::None
      &&b.pixels()[0]==blue&&b.pixels()[1]==green&&b.pixels()[3]==blue;
}
bool flips_rows_horizontally() {
    TextureEditBuffer b(make_document());
    return b.flip_horizontal()==TextureEditError::None
      &&b.pixels()[0]==green&&b.pixels()[1]==red
      &&b.pixels()[2]==red&&b.pixels()[3]==blue;
}
bool undo_redo_round_trip() {
    TextureEditBuffer b(make_document());
    if(b.set_pixel(0,0,blue)!=TextureEditError::None)return false;
    if(b.undo()!=TextureEditError::None||b.pixels()[0]!=red)return false;
    return b.redo()==TextureEditError::None&&b.pixels()[0]==blue;
}
bool rejects_empty_history() {
    TextureEditBuffer b(make_document());
    return b.undo()==TextureEditError::InvalidHistoryState
      &&b.redo()==TextureEditError::InvalidHistoryState;
}
bool new_edit_clears_redo() {
    TextureEditBuffer b(make_document());
    if(b.set_pixel(0,0,blue)!=TextureEditError::None)return false;
    if(b.undo()!=TextureEditError::None)return false;
    if(b.set_pixel(1,1,green)!=TextureEditError::None)return false;
    return b.redo()==TextureEditError::InvalidHistoryState;
}
}
int main() {
    return validates_document_and_initial_state()&&rejects_invalid_document()
      &&sets_pixel_and_checks_bounds()&&fills_image()&&replaces_exact_rgba_color()
      &&flips_rows_horizontally()&&undo_redo_round_trip()
      &&rejects_empty_history()&&new_edit_clears_redo()?0:1;
}
