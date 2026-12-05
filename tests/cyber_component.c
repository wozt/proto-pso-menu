#include "pso_cyber.h"
#include <SDL_ttf.h>
#include <assert.h>
#include <stdio.h>

int main(int argc,char **argv){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    assert(TTF_Init()==0);
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    SDL_RenderSetLogicalSize(renderer,1920,1080);
    PsoCyber *cyber=pso_cyber_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    assert(cyber);
    PsoCyberSettings settings=pso_cyber_defaults();
    pso_cyber_configure(cyber,&settings);
    assert(pso_cyber_render(cyber,0.0));
    PsoCyberStats first={0},second={0};
    pso_cyber_stats(cyber,&first);
    assert(first.geometry_rebuilds==1&&first.glyphs>0&&first.grid_points>0&&first.cache_bytes>0);
    PsoCyberGrid grid={0};
    assert(pso_cyber_grid(cyber,&grid));
    assert(grid.horizontal&&grid.vertical&&grid.horizontal_rows>0&&grid.vertical_columns>0&&grid.logical_width==1920&&grid.logical_height==1080);
    unsigned first_revision=grid.revision;
    settings.grid_intensity=20;
    pso_cyber_configure(cyber,&settings);
    assert(pso_cyber_render(cyber,.1));
    pso_cyber_stats(cyber,&second);
    assert(second.geometry_rebuilds==first.geometry_rebuilds);
    assert(pso_cyber_grid(cyber,&grid)&&grid.revision!=first_revision);
    PsoCyberPalette palette={{3,19,7,255},{20,132,55,255},{59,221,102,255}},reported={0};
    pso_cyber_palette(cyber,&palette);pso_cyber_get_palette(cyber,&reported);
    assert(SDL_memcmp(&palette,&reported,sizeof palette)==0);
    assert(pso_cyber_render(cyber,.15));pso_cyber_stats(cyber,&second);
    assert(second.geometry_rebuilds==first.geometry_rebuilds);
    settings.curvature=-140;
    pso_cyber_configure(cyber,&settings);
    assert(pso_cyber_render(cyber,.2));
    pso_cyber_stats(cyber,&second);
    assert(second.geometry_rebuilds==first.geometry_rebuilds+1);
    assert(pso_cyber_render_layers(cyber,.3,PSO_CYBER_LAYER_GLYPHS));
    assert(argc==2);
    for(int set=PSO_CYBER_GLYPH_SET_LATIN;set<PSO_CYBER_GLYPH_SET_COUNT;set++){
        assert(pso_cyber_load_glyph_set(cyber,(PsoCyberGlyphSet)set,argv[1]));
        assert(pso_cyber_render_layers(cyber,.35+set*.01,PSO_CYBER_LAYER_GLYPHS));
        pso_cyber_stats(cyber,&second);assert(second.glyphs>0);
    }
    assert(pso_cyber_load_glyph_set_tuned(cyber,PSO_CYBER_GLYPH_SET_JAPANESE,argv[1],0,100));
    assert(pso_cyber_render_layers(cyber,.6,PSO_CYBER_LAYER_GLYPHS));
    assert(pso_cyber_load_glyph_set_tuned(cyber,PSO_CYBER_GLYPH_SET_JAPANESE,argv[1],100,300));
    assert(pso_cyber_render_layers(cyber,.7,PSO_CYBER_LAYER_GLYPHS));
    char atlas_path[128];
    snprintf(atlas_path,sizeof atlas_path,"/tmp/pso-cyber-component-%u.bmp",SDL_GetTicks());
    SDL_Surface *atlas=SDL_CreateRGBSurfaceWithFormat(0,192,192,32,SDL_PIXELFORMAT_RGBA32);
    assert(atlas);
    SDL_FillRect(atlas,NULL,SDL_MapRGBA(atlas->format,255,255,255,255));
    assert(SDL_SaveBMP(atlas,atlas_path)==0);SDL_FreeSurface(atlas);
    assert(pso_cyber_load_atlas(cyber,atlas_path));
    PsoCyberGlyphBatch glyphs={0};
    assert(pso_cyber_glyph_batch(cyber,.4,&glyphs));
    assert(glyphs.atlas&&glyphs.vertices&&glyphs.indices&&glyphs.vertex_count>0&&glyphs.index_count>0);
    assert(remove(atlas_path)==0);
    pso_cyber_destroy(cyber);
    SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);TTF_Quit();SDL_Quit();
    return 0;
}
