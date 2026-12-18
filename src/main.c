#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <stdio.h>
#include <stdlib.h>
#include "lua_scripts.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#define WIDTH 640
#define HEIGHT 520
#define TITLE "Gem Tunnel"

static SDL_Window *window;
static SDL_Renderer *renderer;
static lua_State *L;
static int running = 1, left, top, tile, cols, rows;
static Uint32 last_tick;

static void check(int result) {
    if (result != LUA_OK) { fprintf(stderr, "Lua: %s\n", lua_tostring(L, -1)); exit(1); }
}
static void load_game(void) {
    check(luaL_loadbuffer(L, (const char *)lua_game, sizeof lua_game - 1, "game"));
    check(lua_pcall(L, 0, 1, 0));
    lua_getglobal(L, "package");
    lua_getfield(L, -1, "loaded");
    lua_pushvalue(L, -3);
    lua_setfield(L, -2, "game");
    lua_pop(L, 3);
    check(luaL_loadbuffer(L, (const char *)lua_bridge, sizeof lua_bridge - 1, "bridge"));
    check(lua_pcall(L, 0, 0, 0));
}
static void command(const char *name, int x, int y) {
    lua_getglobal(L, "game_command");
    lua_pushstring(L, name);
    lua_pushinteger(L, x);
    lua_pushinteger(L, y);
    check(lua_pcall(L, 3, 0, 0));
}
static void advance(void) {
    lua_getglobal(L, "game_tick");
    check(lua_pcall(L, 0, 0, 0));
}
static const char *key(SDL_Keycode k) {
    switch (k) {
        case SDLK_UP: case SDLK_w: return "up";
        case SDLK_DOWN: case SDLK_s: return "down";
        case SDLK_LEFT: case SDLK_a: return "left";
        case SDLK_RIGHT: case SDLK_d: return "right";
        case SDLK_RETURN: case SDLK_SPACE: return "action";
        case SDLK_r: return "restart";
        case SDLK_p: return "pause";
        default: return NULL;
    }
}
static void events(void) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) running = 0;
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_ESCAPE) running = 0;
            const char *name = key(e.key.keysym.sym);
            if (name) command(name, 0, 0);
        }
        if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT && tile > 0) {
            int x = e.button.x - left, y = e.button.y - top;
            if (x >= 0 && y >= 0 && x < cols * tile && y < rows * tile)
                command("click", x / tile + 1, y / tile + 1);
        }
    }
}
static void rect(int x, int y, int w, int h, int r, int g, int b) {
    SDL_Rect a = {x,y,w,h};
    SDL_SetRenderDrawColor(renderer,r,g,b,255);
    SDL_RenderFillRect(renderer,&a);
}
static void circle(int x, int y, int radius, int r, int g, int b) {
    SDL_SetRenderDrawColor(renderer,r,g,b,255);
    for (int dy=-radius; dy<=radius; ++dy) {
        int dx=radius;
        while (dx*dx+dy*dy>radius*radius) --dx;
        SDL_RenderDrawLine(renderer,x-dx,y+dy,x+dx,y+dy);
    }
}
static void cell(int x,int y,char c) {
    int px=left+x*tile, py=top+y*tile, h=tile/2, q=tile/4;
    rect(px,py,tile-1,tile-1,26,41,54);
    int selected = c == 'x' || c == 'o';
    if(selected) c = c == 'x' ? 'X' : 'O';
    switch(c) {
        case '#': rect(px,py,tile-1,tile-1,60,91,114); break;
        case '=': rect(px,py,tile-1,tile-1,48,55,66); break;
        case '~': rect(px,py,tile-1,tile-1,27,75,112); break;
        case 't': rect(px,py,tile-1,tile-1,95,72,55); break;
        case ' ': rect(px,py,tile-1,tile-1,15,24,38); break;
        case 'P': rect(px+q,py+q,tile-2*q,tile-2*q,255,204,87); break;
        case 'X':
            SDL_SetRenderDrawColor(renderer,241,184,72,255);
            for(int i=-2;i<=2;++i) {
                SDL_RenderDrawLine(renderer,px+q,py+q+i,px+tile-q,py+tile-q+i);
                SDL_RenderDrawLine(renderer,px+q,py+tile-q+i,px+tile-q,py+q+i);
            }
            break;
        case 'O': circle(px+h,py+h,h-4,103,197,227); break;
        case 'B': rect(px+3,py+3,tile-7,tile-7,104,176,226); break;
        case 'G': circle(px+h,py+h,h/2,86,224,157); break;
        case '+': circle(px+h,py+h,tile/9+1,239,202,110); break;
        case '!': rect(px+q/2,py+q/2,tile-q-1,tile-q-1,240,100,111); break;
        case 'E': rect(px+3,py+3,tile-7,tile-7,56,168,133); break;
        case 'H':
            rect(px+q,py,3,tile,175,149,100);
            rect(px+tile-q-3,py,3,tile,175,149,100);
            for(int i=4;i<tile;i+=tile/4) rect(px+q,py+i,tile-2*q,2,175,149,100);
            break;
        case '*': circle(px+h,py+h,h/2,244,243,223); break;
        case 'V': rect(px+2,py+2,tile-5,tile-5,69,158,140); break;
        case 'C': {
            SDL_Rect b={px+2,py+2,tile-5,tile-5};
            SDL_SetRenderDrawColor(renderer,255,204,87,255);
            SDL_RenderDrawRect(renderer,&b);
            break;
        }
        default: break;
    }
    if(selected) {
        SDL_Rect b={px+2,py+2,tile-5,tile-5};
        SDL_SetRenderDrawColor(renderer,255,204,87,255);
        SDL_RenderDrawRect(renderer,&b);
    }
}
static void draw(void) {
    lua_getglobal(L,"game_state");
    check(lua_pcall(L,0,2,0));
    rows=(int)lua_rawlen(L,-2);
    lua_rawgeti(L,-2,1); cols=(int)lua_rawlen(L,-1); lua_pop(L,1);
    if (rows<1||cols<1) { lua_pop(L,2); return; }
    tile=(WIDTH-48)/cols;
    if (tile>(HEIGHT-52)/rows) tile=(HEIGHT-52)/rows;
    left=(WIDTH-cols*tile)/2; top=(HEIGHT-rows*tile)/2;
    SDL_SetRenderDrawColor(renderer,15,24,38,255); SDL_RenderClear(renderer);
    rect(left-3,top-3,cols*tile+5,rows*tile+5,73,109,128);
    for(int y=0;y<rows;++y) {
        lua_rawgeti(L,-2,y+1);
        const char *row=lua_tostring(L,-1);
        for(int x=0;x<cols;++x) cell(x,y,row[x]);
        lua_pop(L,1);
    }
    char title[240];
    snprintf(title,sizeof title,"%s | %s | R: restart  P: pause",TITLE,lua_tostring(L,-1));
    if(SDL_strcmp(SDL_GetWindowTitle(window),title)!=0) SDL_SetWindowTitle(window,title);
    lua_pop(L,2);
    SDL_RenderPresent(renderer);
}
static void cleanup(void) {
    lua_close(L); SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();
}
static void tick(void) {
    events();
    if(running) {
        Uint32 now=SDL_GetTicks();
        if(now-last_tick>=150) { advance(); last_tick=now; }
        draw();
    }
#ifdef __EMSCRIPTEN__
    else { emscripten_cancel_main_loop(); cleanup(); }
#endif
}
static int smoke(void) {
    draw();
    SDL_Event e={0}; e.type=SDL_KEYDOWN; e.key.keysym.sym=SDLK_RETURN;
    if(SDL_PushEvent(&e)!=1) return 1;
    events(); advance(); draw();
    e.key.keysym.sym=SDLK_r;
    if(SDL_PushEvent(&e)!=1) return 1;
    events(); draw();
    puts("SDL smoke test passed."); return 0;
}
int main(int argc,char **argv) {
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO)!=0) { fprintf(stderr,"SDL: %s\n",SDL_GetError()); return 1; }
    window=SDL_CreateWindow(TITLE,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,WIDTH,HEIGHT,SDL_WINDOW_RESIZABLE);
    if(window) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
    if(window&&!renderer) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if(!renderer) { fprintf(stderr,"SDL: %s\n",SDL_GetError()); SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer,WIDTH,HEIGHT);
    L=luaL_newstate();
    if(!L) { SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    luaL_openlibs(L); load_game(); draw();
    if(argc>1&&SDL_strcmp(argv[1],"--smoke")==0) { int result=smoke(); cleanup(); return result; }
    last_tick=SDL_GetTicks();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(tick,0,1);
#else
    while(running) { tick(); SDL_Delay(16); } cleanup();
#endif
    return 0;
}
