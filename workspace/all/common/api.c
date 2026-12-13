#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <msettings.h>
#include "defines.h"
#include "api.h"
#include "utils.h"

///////////////////////////////

extern int fancy_mode;
int overclock = CPU_SPEED_NORMAL;
int PWR_isSleeping = 0;
#if defined(USE_SDL2)
SDL_AudioDeviceID audioDeviceID;
#else
int audioDeviceID;
#endif
int DEVICE_WIDTH;
int DEVICE_HEIGHT;
int GAME_WIDTH;
int GAME_HEIGHT;
int DEVICE_PITCH;
int TARGET_FPS;
uint32_t cur_cpu_freq;

int FIXED_SCALE;
int is_minarch = 0;
int current_scaler = SCALER_NEAREST;
int screen_scaling = SCALE_ASPECT;
////////////////////////////////

int USER_BTN_UP;
int USER_BTN_DOWN;
int USER_BTN_LEFT;
int USER_BTN_RIGHT;
int USER_BTN_A;
int USER_BTN_B;
int USER_BTN_X;
int USER_BTN_Y;
int USER_BTN_L1;
int USER_BTN_L2;
int USER_BTN_R1;
int USER_BTN_R2;
int USER_BTN_L3;
int USER_BTN_R3;
int USER_BTN_START;
int USER_BTN_SELECT;
int USER_BTN_MENU;
int USER_BTN_VOLUMEUP;
int USER_BTN_VOLUMEDOWN;
int USER_BTN_POWER;

////////////////////////////////

void LOG_note(int level, const char* fmt, ...) {
	char buf[1024] = {0};
	va_list args;
	va_start(args, fmt);
	vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);
	switch(level) {
#ifdef DEBUG
	case LOG_DEBUG:
		printf("[DEBUG] %s", buf);
		break;
#endif
	case LOG_INFO:
		printf("[INFO] %s", buf);
		break;
	case LOG_WARN:
		fprintf(stderr, "[WARN] %s", buf);
		break;
	case LOG_ERROR:
		fprintf(stderr, "[ERROR] %s", buf);
		break;
	default:
		break;
	}
	fflush(stdout);
}

///////////////////////////////

uint32_t RGB_WHITE;
uint32_t RGB_RED;
uint32_t RGB_BLACK;
uint32_t RGB_LIGHT_GRAY;
uint32_t RGB_GRAY;
uint32_t RGB_DARK_GRAY;

float currentbufferms = 20.0;

static struct GFX_Context {
	SDL_Surface* screen;
	SDL_Surface* assets;

	int mode;
	int vsync;
} gfx;

static SDL_Rect asset_rects[] = {
	[ASSET_WHITE_PILL]		= {1, 1, 30, 30},
	[ASSET_BLACK_PILL]		= {33, 1, 30, 30},
	[ASSET_DARK_GRAY_PILL]	= {65, 1, 30, 30},
	[ASSET_OPTION]			= {97, 1, 20, 20},
	[ASSET_BUTTON]			= {1, 33, 20, 20},
	[ASSET_PAGE_BG]			= {64, 33, 15, 15},
	[ASSET_STATE_BG]		= {23, 54, 8, 8},
	[ASSET_PAGE]			= {39, 54, 6, 6},
	[ASSET_BAR]				= {33, 58, 4, 4},
	[ASSET_BAR_BG]			= {15, 55, 4, 4},
	[ASSET_BAR_BG_MENU]		= {85, 56, 4, 4},
	[ASSET_UNDERLINE]		= {85, 51, 3, 3},
	[ASSET_DOT]				= {33, 54, 2, 2},
	
	[ASSET_BRIGHTNESS]		= {23, 33, 19, 19},
	[ASSET_VOLUME_MUTE]		= {44, 33, 10, 16},
	[ASSET_VOLUME]			= {44, 33, 18, 16},
	[ASSET_BATTERY]			= {47, 51, 17, 10},
	[ASSET_BATTERY_LOW]		= {66, 51, 17, 10},
	[ASSET_BATTERY_FILL]	= {81, 33, 12, 6},
	[ASSET_BATTERY_FILL_LOW]= {1, 55, 12, 6},
	[ASSET_BATTERY_BOLT]	= {81, 41, 12, 6},
	
	[ASSET_SCROLL_UP]		= {97, 23, 24, 6},
	[ASSET_SCROLL_DOWN]		= {97, 31, 24, 6},

	[ASSET_WIFI]			= {95, 39, 14, 10},
	[ASSET_HOLE]			= {1, 63, 20, 20},
	[ASSET_RED_DOT]			= {33, 54, 2, 2},
	[ASSET_RED_PAGE] 		= {92, 64, 6, 6},
};

//#define SCALE1(a) ((int)((a) * (FIXED_SCALE)))

void InitAssetRects(void) {
    
    // Helper macro locale per rendere la scrittura più rapida nella funzione
    #define SET_ASSET(id, x, y, w, h) \
        asset_rects[id] = (SDL_Rect){ SCALE1(x), SCALE1(y), \
                                      SCALE1(w), SCALE1(h) }

    SET_ASSET(ASSET_WHITE_PILL,       1, 1, 30, 30);
    SET_ASSET(ASSET_BLACK_PILL,      33, 1, 30, 30);
    SET_ASSET(ASSET_DARK_GRAY_PILL,  65, 1, 30, 30);
    SET_ASSET(ASSET_OPTION,          97, 1, 20, 20);
    SET_ASSET(ASSET_BUTTON,           1, 33, 20, 20);
    SET_ASSET(ASSET_PAGE_BG,         64, 33, 15, 15);
    SET_ASSET(ASSET_STATE_BG,        23, 54, 8, 8);
    SET_ASSET(ASSET_PAGE,            39, 54, 6, 6);
    SET_ASSET(ASSET_BAR,             33, 58, 4, 4);
    SET_ASSET(ASSET_BAR_BG,          15, 55, 4, 4);
    SET_ASSET(ASSET_BAR_BG_MENU,     85, 56, 4, 4);
    SET_ASSET(ASSET_UNDERLINE,       85, 51, 3, 3);
    SET_ASSET(ASSET_DOT,             33, 54, 2, 2);
    
    SET_ASSET(ASSET_BRIGHTNESS,      23, 33, 19, 19);
    SET_ASSET(ASSET_VOLUME_MUTE,     44, 33, 10, 16);
    SET_ASSET(ASSET_VOLUME,          44, 33, 18, 16);
    SET_ASSET(ASSET_BATTERY,         47, 51, 17, 10);
    SET_ASSET(ASSET_BATTERY_LOW,     66, 51, 17, 10);
    SET_ASSET(ASSET_BATTERY_FILL,    81, 33, 12, 6);
    SET_ASSET(ASSET_BATTERY_FILL_LOW, 1, 55, 12, 6);
    SET_ASSET(ASSET_BATTERY_BOLT,    81, 41, 12, 6);
    
    SET_ASSET(ASSET_SCROLL_UP,       97, 23, 24, 6);
    SET_ASSET(ASSET_SCROLL_DOWN,     97, 31, 24, 6);

    SET_ASSET(ASSET_WIFI,            95, 39, 14, 10);
    SET_ASSET(ASSET_HOLE,             1, 63, 20, 20);
    SET_ASSET(ASSET_RED_DOT,         33, 54, 2, 2);
    SET_ASSET(ASSET_RED_PAGE,        92, 64, 6, 6);

    #undef SET_ASSET
}


static uint32_t asset_rgbs[ASSET_COUNT];
GFX_Fonts font;

///////////////////////////////

static struct PWR_Context {
	int initialized;
	
	int can_sleep;
	int can_poweroff;
	int can_autosleep;
	int sleep_delay;
	int poweroff_delay;
	
	pthread_t battery_pt;
	int is_charging;
	int charge;
	int should_warn;

	SDL_Surface* overlay;
} pwr = {0};

typedef int (*SND_Resampler)(const SND_Frame frame);

static struct SND_Context {
	int initialized;
	double frame_rate;
	
	int sample_rate_in;
	int sample_rate_out;
	
	SND_Frame* buffer;		// buf
	size_t frame_count; 	// buf_len
	
	int frame_in;     // buf_w
	int frame_out;    // buf_r
	int frame_filled; // max_buf_w
	
	SND_Resampler resample;
} snd = {0};

///////////////////////////////

LID_Context lid = {
	.has_lid = 0,
	.is_open = 1,
};

#define FALLBACK_IMPLEMENTATION __attribute__((weak)) // used if platform doesn't provide an implementation
FALLBACK_IMPLEMENTATION void PLAT_initLid(void) {  }
FALLBACK_IMPLEMENTATION int PLAT_lidChanged(int* state) { return 0; }

///////////////////////////////

static int _;

int should_rotate = 0;
int currentcputemp = 0;
int show_debug = 0;

SDL_Surface* GFX_init(int mode) {
	PLAT_initLid();
	gfx.screen = PLAT_initVideo();
	gfx.vsync = VSYNC_STRICT;
	gfx.mode = mode;
	
	RGB_WHITE		= SDL_MapRGB(gfx.screen->format, TRIAD_WHITE);
	RGB_RED			= SDL_MapRGB(gfx.screen->format, TRIAD_RED);
	RGB_BLACK		= SDL_MapRGB(gfx.screen->format, TRIAD_BLACK);
	RGB_LIGHT_GRAY	= SDL_MapRGB(gfx.screen->format, TRIAD_LIGHT_GRAY);
	RGB_GRAY		= SDL_MapRGB(gfx.screen->format, TRIAD_GRAY);
	RGB_DARK_GRAY	= SDL_MapRGB(gfx.screen->format, TRIAD_DARK_GRAY);
	
	asset_rgbs[ASSET_WHITE_PILL]	= RGB_WHITE;
	asset_rgbs[ASSET_BLACK_PILL]	= RGB_BLACK;
	asset_rgbs[ASSET_DARK_GRAY_PILL]= RGB_DARK_GRAY;
	asset_rgbs[ASSET_OPTION]		= RGB_DARK_GRAY;
	asset_rgbs[ASSET_BUTTON]		= RGB_WHITE;
	asset_rgbs[ASSET_PAGE_BG]		= RGB_WHITE;
	asset_rgbs[ASSET_STATE_BG]		= RGB_WHITE;
	asset_rgbs[ASSET_PAGE]			= RGB_BLACK;
	asset_rgbs[ASSET_BAR]			= RGB_WHITE;
	asset_rgbs[ASSET_BAR_BG]		= RGB_BLACK;
	asset_rgbs[ASSET_BAR_BG_MENU]	= RGB_DARK_GRAY;
	asset_rgbs[ASSET_UNDERLINE]		= RGB_GRAY;
	asset_rgbs[ASSET_DOT]			= RGB_LIGHT_GRAY;
	asset_rgbs[ASSET_HOLE]			= RGB_BLACK;
	asset_rgbs[ASSET_RED_DOT]		= RGB_RED;
	asset_rgbs[ASSET_RED_PAGE] 		= RGB_RED;
	
	char asset_path[MAX_PATH];
	sprintf(asset_path, RES_PATH "/assets@%ix.png", FIXED_SCALE);
	gfx.assets = IMG_Load(asset_path);
	
	TTF_Init();
	font.large 	= TTF_OpenFont(FONT_PATH, SCALE1(FONT_LARGE));
	font.largeoutline = TTF_OpenFont(FONT_PATH, SCALE1(FONT_LARGE));
	font.medium = TTF_OpenFont(FONT_PATH, SCALE1(FONT_MEDIUM));
	font.small 	= TTF_OpenFont(FONT_PATH, SCALE1(FONT_SMALL));
	font.tiny 	= TTF_OpenFont(FONT_PATH, SCALE1(FONT_TINY));
	
	TTF_SetFontStyle(font.large, TTF_STYLE_BOLD);
	TTF_SetFontStyle(font.medium, TTF_STYLE_BOLD);
	TTF_SetFontStyle(font.small, TTF_STYLE_BOLD);
	TTF_SetFontStyle(font.tiny, TTF_STYLE_BOLD);
	TTF_SetFontStyle(font.largeoutline, TTF_STYLE_BOLD);

	TTF_SetFontOutline(font.largeoutline, 1);
	
	
	return gfx.screen;
}
void GFX_quit(void) {
	TTF_CloseFont(font.large);
	TTF_CloseFont(font.largeoutline);
	TTF_CloseFont(font.medium);
	TTF_CloseFont(font.small);
	TTF_CloseFont(font.tiny);
	
	SDL_FreeSurface(gfx.assets);
	
	GFX_freeAAScaler();
	
	GFX_clearAll();

	PLAT_quitVideo();
}

void GFX_setMode(int mode) {
	gfx.mode = mode;
}
int GFX_getVsync(void) {
	return gfx.vsync;
}
void GFX_setVsync(int vsync) {
	PLAT_setVsync(vsync);
	gfx.vsync = vsync;
}

int GFX_hdmiChanged(void) {
	static int had_hdmi = -1;
	int has_hdmi = GetHDMI();
	if (had_hdmi==-1) had_hdmi = has_hdmi;
	if (had_hdmi==has_hdmi) return 0;
	had_hdmi = has_hdmi;
	return 1;
}

#define FRAME_BUDGET 17 // 60fps
uint32_t frame_start = 0;

static uint64_t per_frame_start = 0;

void GFX_startFrame(void) {
	frame_start = MY_GetTicks();
}

void GFX_pan(void) {
	PLAT_pan();
}

void GFX_sync(void) {
	uint32_t frame_duration = MY_GetTicks() - frame_start;
	if (gfx.vsync!=VSYNC_OFF) {
		// this limiting condition helps SuperFX chip games
		if (gfx.vsync==VSYNC_STRICT || frame_start==0 || frame_duration<FRAME_BUDGET) { // only wait if we're under frame budget
			PLAT_vsync(FRAME_BUDGET-frame_duration);
		}
	}
	else {
		if (frame_duration<FRAME_BUDGET) usleep((FRAME_BUDGET-frame_duration) * 1000);
	}
}

void GFX_flip(SDL_Surface* screen) {
	int should_vsync = (gfx.vsync!=VSYNC_OFF && (gfx.vsync==VSYNC_STRICT || frame_start==0 || MY_GetTicks()-frame_start<FRAME_BUDGET));
	PLAT_flip(screen, should_vsync);
}

uint64_t MY_GetPerformanceCounter(void) {
	struct timespec ts;
    // Uses monotonic clock to avoid time jumps if system clock shifts
    clock_gettime(CLOCK_MONOTONIC, &ts); 
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}


uint64_t MY_GetTicks(void) {
    struct timespec ts;
    // CLOCK_MONOTONIC guarantees time only moves forward
    clock_gettime(CLOCK_MONOTONIC, &ts); 
    
    // Convert seconds and nanoseconds to total milliseconds
    return (uint64_t)(ts.tv_sec * 1000) + (uint64_t)(ts.tv_nsec / 1000000);
}
double screen_fps = SCREEN_FPS; //default to 60.0;
// if a fake vsycn delay is really needed 


int GFX_truncateText(TTF_Font* font, const char* in_name, char* out_name, int max_width, int padding) {
	int text_width;
	strcpy(out_name, in_name);
	TTF_SizeUTF8(font, out_name, &text_width, NULL);
	text_width += padding;
	
	while (text_width>max_width) {
		int len = strlen(out_name);
		strcpy(&out_name[len-4], "...\0");
		TTF_SizeUTF8(font, out_name, &text_width, NULL);
		text_width += padding;
	}
	
	return text_width;
}
int GFX_wrapText(TTF_Font* font, char* str, int max_width, int max_lines) {
	if (!str) return 0;
	
	int line_width;
	int max_line_width = 0;
	char* line = str;
	char buffer[MAX_PATH];
	
	TTF_SizeUTF8(font, line, &line_width, NULL);
	if (line_width<=max_width) {
		line_width = GFX_truncateText(font,line,buffer,max_width,0);
		strcpy(line,buffer);
		return line_width;
	}
	
	char* prev = NULL;
	char* tmp = line;
	int lines = 1;
	int i = 0;
	while (!max_lines || lines<max_lines) {
		tmp = strchr(tmp, ' ');
		if (!tmp) {
			if (prev) {
				TTF_SizeUTF8(font, line, &line_width, NULL);
				if (line_width>=max_width) {
					if (line_width>max_line_width) max_line_width = line_width;
					prev[0] = '\n';
					line = prev + 1;
				}
			}
			break;
		}
		tmp[0] = '\0';
		
		TTF_SizeUTF8(font, line, &line_width, NULL);

		if (line_width>=max_width) { // wrap
			if (line_width>max_line_width) max_line_width = line_width;
			tmp[0] = ' ';
			tmp += 1;
			prev[0] = '\n';
			prev += 1;
			line = prev;
			lines += 1;
		}
		else { // continue
			tmp[0] = ' ';
			prev = tmp;
			tmp += 1;
		}
		i += 1;
	}
	
	line_width = GFX_truncateText(font,line,buffer,max_width,0);
	strcpy(line,buffer);
	
	if (line_width>max_line_width) max_line_width = line_width;
	return max_line_width;
}

int GFX_getRealScaler(void){
	//scaling is SCALE_SOMETHING
	//scaler is nearest/bilinear sharp.
	return ((screen_scaling>0) & (current_scaler>0));
}

///////////////////////////////

// scale_blend (and supporting logic) from picoarch

struct blend_args {
	int w_ratio_in;
	int w_ratio_out;
	uint16_t w_bp[2];
	int h_ratio_in;
	int h_ratio_out;
	uint16_t h_bp[2];
	uint16_t *blend_line;
} blend_args;

void GFX_freeAAScaler(void) {
	if (blend_args.blend_line != NULL) {
		free(blend_args.blend_line);
		blend_args.blend_line = NULL;
	}
}

///////////////////////////////

void GFX_blitAsset(int asset, SDL_Rect* src_rect, SDL_Surface* dst, SDL_Rect* dst_rect) {
	SDL_Rect* rect = &asset_rects[asset];
	SDL_Rect adj_rect = {
		.x = rect->x,
		.y = rect->y,
		.w = rect->w,
		.h = rect->h,
	};
	if (src_rect) {
		adj_rect.x += src_rect->x;
		adj_rect.y += src_rect->y;
		adj_rect.w  = src_rect->w;
		adj_rect.h  = src_rect->h;
	}
	SDL_BlitSurface(gfx.assets, &adj_rect, dst, dst_rect);
}
void GFX_blitPill(int asset, SDL_Surface* dst, SDL_Rect* dst_rect) {
	int x = dst_rect->x;
	int y = dst_rect->y;
	int w = dst_rect->w;
	int h = dst_rect->h;

	if (h==0) h = asset_rects[asset].h;
	
	int r = h / 2;
	if (w < h) w = h;
	w -= h;
	
	GFX_blitAsset(asset, &(SDL_Rect){0,0,r,h}, dst, &(SDL_Rect){x,y});
	x += r;
	if (w>0) {
		SDL_FillRect(dst, &(SDL_Rect){x,y,w,h}, asset_rgbs[asset]);
		x += w;
	}
	GFX_blitAsset(asset, &(SDL_Rect){r,0,r,h}, dst, &(SDL_Rect){x,y});
}
void GFX_blitRect(int asset, SDL_Surface* dst, SDL_Rect* dst_rect) {
	int x = dst_rect->x;
	int y = dst_rect->y;
	int w = dst_rect->w;
	int h = dst_rect->h;
	int c = asset_rgbs[asset];
	
	SDL_Rect* rect = &asset_rects[asset];
	int d = rect->w;
	int r = d / 2;

	GFX_blitAsset(asset, &(SDL_Rect){0,0,r,r}, dst, &(SDL_Rect){x,y});
	SDL_FillRect(dst, &(SDL_Rect){x+r,y,w-d,r}, c);
	GFX_blitAsset(asset, &(SDL_Rect){r,0,r,r}, dst, &(SDL_Rect){x+w-r,y});
	SDL_FillRect(dst, &(SDL_Rect){x,y+r,w,h-d}, c);
	GFX_blitAsset(asset, &(SDL_Rect){0,r,r,r}, dst, &(SDL_Rect){x,y+h-r});
	SDL_FillRect(dst, &(SDL_Rect){x+r,y+h-r,w-d,r}, c);
	GFX_blitAsset(asset, &(SDL_Rect){r,r,r,r}, dst, &(SDL_Rect){x+w-r,y+h-r});
}
void GFX_blitBattery(SDL_Surface* dst, SDL_Rect* dst_rect) {
	// LOG_info("dst: %p\n", dst);
	
	SDL_Rect rect = asset_rects[ASSET_BATTERY];
	int x = dst_rect ? dst_rect->x : 0;
	int y = dst_rect ? dst_rect->y : 0;
	x += (SCALE1(PILL_SIZE) - (rect.w + FIXED_SCALE)) / 2;
	y += (SCALE1(PILL_SIZE) - rect.h) / 2;
	
	if (pwr.is_charging) {
		GFX_blitAsset(ASSET_BATTERY, NULL, dst, &(SDL_Rect){x,y});
		GFX_blitAsset(ASSET_BATTERY_BOLT, NULL, dst, &(SDL_Rect){x+SCALE1(3),y+SCALE1(2)});
	}
	else {
		int percent = pwr.charge;
		GFX_blitAsset(percent<=10?ASSET_BATTERY_LOW:ASSET_BATTERY, NULL, dst, &(SDL_Rect){x,y});
		
		rect = asset_rects[ASSET_BATTERY_FILL];
		SDL_Rect clip = rect;
		clip.w *= percent;
		clip.w /= 100;
		if (clip.w<=0) return;
		clip.x = rect.w - clip.w;
		clip.y = 0;
		
		GFX_blitAsset(percent<=20?ASSET_BATTERY_FILL_LOW:ASSET_BATTERY_FILL, &clip, dst, &(SDL_Rect){x+SCALE1(3)+clip.x,y+SCALE1(2)});
	}
}
int GFX_getButtonWidth(char* hint, char* button) {
	int button_width = 0;
	int width;
	
	int special_case = !strcmp(button,BRIGHTNESS_BUTTON_LABEL); // TODO: oof
	
	if (strlen(button)==1) {
		button_width += SCALE1(BUTTON_SIZE);
	}
	else {
		button_width += SCALE1(BUTTON_SIZE) / 2;
		TTF_SizeUTF8(special_case ? font.large : font.tiny, button, &width, NULL);
		button_width += width;
	}
	button_width += SCALE1(BUTTON_MARGIN);
	
	TTF_SizeUTF8(font.small, hint, &width, NULL);
	button_width += width + SCALE1(BUTTON_MARGIN);
	return button_width;
}
void GFX_blitButton(char* hint, char*button, SDL_Surface* dst, SDL_Rect* dst_rect) {
	SDL_Surface* text;
	int ox = 0;
	
	int special_case = !strcmp(button,BRIGHTNESS_BUTTON_LABEL); // TODO: oof
	
	// button
	if (strlen(button)==1) {
		GFX_blitAsset(ASSET_BUTTON, NULL, dst, dst_rect);

		// label
		text = TTF_RenderUTF8_Blended(font.medium, button, COLOR_BUTTON_TEXT);
		SDL_BlitSurface(text, NULL, dst, &(SDL_Rect){dst_rect->x+(SCALE1(BUTTON_SIZE)-text->w)/2,dst_rect->y+(SCALE1(BUTTON_SIZE)-text->h)/2});
		ox += SCALE1(BUTTON_SIZE);
		SDL_FreeSurface(text);
	}
	else {
		text = TTF_RenderUTF8_Blended(special_case ? font.large : font.tiny, button, COLOR_BUTTON_TEXT);
		GFX_blitPill(ASSET_BUTTON, dst, &(SDL_Rect){dst_rect->x,dst_rect->y,SCALE1(BUTTON_SIZE)/2+text->w,SCALE1(BUTTON_SIZE)});
		ox += SCALE1(BUTTON_SIZE)/4;
		
		int oy = special_case ? SCALE1(-2) : 0;
		SDL_BlitSurface(text, NULL, dst, &(SDL_Rect){ox+dst_rect->x,oy+dst_rect->y+(SCALE1(BUTTON_SIZE)-text->h)/2,text->w,text->h});
		ox += text->w;
		ox += SCALE1(BUTTON_SIZE)/4;
		SDL_FreeSurface(text);
	}
	
	ox += SCALE1(BUTTON_MARGIN);

	// hint text
	text = TTF_RenderUTF8_Blended(font.small, hint, COLOR_WHITE);
	SDL_BlitSurface(text, NULL, dst, &(SDL_Rect){ox+dst_rect->x,dst_rect->y+(SCALE1(BUTTON_SIZE)-text->h)/2,text->w,text->h});
	SDL_FreeSurface(text);
}
void GFX_blitMessage(TTF_Font* font, char* msg, SDL_Surface* dst, SDL_Rect* dst_rect) {
	
	// LOG_info("GFX_blitMessage: %p (%ix%i)", dst, dst_rect->w,dst_rect->h);
	int x = dst_rect ? dst_rect->x : 0;
	int y = dst_rect ? dst_rect->y : 0;
	int w = dst_rect ? dst_rect->w : dst->w;
	int h = dst_rect ? dst_rect->h : dst->h;
	
	SDL_Surface* text;
#define TEXT_BOX_MAX_ROWS 16
#define LINE_HEIGHT 24
	char* rows[TEXT_BOX_MAX_ROWS];
	int row_count = 0;

	char* tmp;
	rows[row_count++] = msg;
	while ((tmp=strchr(rows[row_count-1], '\n'))!=NULL) {
		if (row_count+1>=TEXT_BOX_MAX_ROWS) return; // TODO: bail
		rows[row_count++] = tmp+1;
	}
	
	int rendered_height = SCALE1(LINE_HEIGHT) * row_count;
	
	y += (h - rendered_height) / 2;
	
	char line[256];
	for (int i=0; i<row_count; i++) {
		int len;
		if (i+1<row_count) {
			len = rows[i+1]-rows[i]-1;
			if (len) strncpy(line, rows[i], len);
			line[len] = '\0';
		}
		else {
			len = strlen(rows[i]);
			strcpy(line, rows[i]);
		}
		
		
		if (len) {
			text = TTF_RenderUTF8_Blended(font, line, COLOR_WHITE);
			int line_x = x + (w - text->w) / 2;
			SDL_BlitSurface(text, NULL, dst, &(SDL_Rect){line_x,y});
			SDL_FreeSurface(text);
		}
		y += SCALE1(LINE_HEIGHT);
	}
}

int GFX_blitHardwareGroup(SDL_Surface* dst, int show_setting, int _fancy_mode) {
	int ox;
	int oy;
	int ow = 0;
	
	int setting_value;
	int setting_min;
	int setting_max;
	
	if (show_setting && !GetHDMI()) {
		ow = SCALE1(PILL_SIZE + SETTINGS_WIDTH + 10 + 4);
		ox = dst->w - SCALE1((PADDING - (PADDING*_fancy_mode))) - ow;
		oy = SCALE1((PADDING - (PADDING*_fancy_mode)));
		GFX_blitPill(gfx.mode==MODE_MAIN ? ASSET_DARK_GRAY_PILL : ASSET_BLACK_PILL, dst, &(SDL_Rect){
			ox,
			oy,
			ow,
			SCALE1(PILL_SIZE)
		});
		
		if (show_setting==1) {
			setting_value = GetBrightness();
			setting_min = BRIGHTNESS_MIN;
			setting_max = BRIGHTNESS_MAX;
		}
		else {
			setting_value = GetVolume();
			setting_min = VOLUME_MIN;
			setting_max = VOLUME_MAX;
		}
		
		int asset = show_setting==1?ASSET_BRIGHTNESS:(setting_value>0?ASSET_VOLUME:ASSET_VOLUME_MUTE);
		int ax = ox + (show_setting==1 ? SCALE1(6) : SCALE1(8));
		int ay = oy + (show_setting==1 ? SCALE1(5) : SCALE1(7));
		GFX_blitAsset(asset, NULL, dst, &(SDL_Rect){ax,ay});
		
		ox += SCALE1(PILL_SIZE);
		oy += SCALE1((PILL_SIZE - SETTINGS_SIZE) / 2);
		GFX_blitPill(gfx.mode==MODE_MAIN ? ASSET_BAR_BG : ASSET_BAR_BG_MENU, dst, &(SDL_Rect){
			ox,
			oy,
			SCALE1(SETTINGS_WIDTH),
			SCALE1(SETTINGS_SIZE)
		});
		
		float percent = ((float)(setting_value-setting_min) / (setting_max-setting_min));
		if (show_setting==1 || setting_value>0) {
			GFX_blitPill(ASSET_BAR, dst, &(SDL_Rect){
				ox,
				oy,
				SCALE1(SETTINGS_WIDTH) * percent,
				SCALE1(SETTINGS_SIZE)
			});
		}
	}
	else {
		// TODO: handle wifi
		int show_wifi = PLAT_isOnline(); // NOOOOO! not every frame!

		int ww = SCALE1(PILL_SIZE-3);
		ow = SCALE1(PILL_SIZE);
		if (show_wifi) ow += ww;

		ox = dst->w - SCALE1((PADDING - (PADDING*_fancy_mode))) - ow;
		oy = SCALE1((PADDING - (PADDING*_fancy_mode)));
		GFX_blitPill(gfx.mode==MODE_MAIN ? ASSET_DARK_GRAY_PILL : ASSET_BLACK_PILL, dst, &(SDL_Rect){
			ox,
			oy,
			ow,
			SCALE1(PILL_SIZE)
		});
		if (show_wifi) {
			SDL_Rect rect = asset_rects[ASSET_WIFI];
			int x = ox;
			int y = oy;
			x += (SCALE1(PILL_SIZE) - rect.w) / 2;
			y += (SCALE1(PILL_SIZE) - rect.h) / 2;
			
			GFX_blitAsset(ASSET_WIFI, NULL, dst, &(SDL_Rect){x,y});
			ox += ww;
		}
		GFX_blitBattery(dst, &(SDL_Rect){ox,oy});
	}
	
	return ow;
}
void GFX_blitHardwareHints(SDL_Surface* dst, int show_setting, int _fancy_mode) {
	if (BTN_MOD_VOLUME==BTN_SELECT && BTN_MOD_BRIGHTNESS==BTN_START) {
		if (show_setting==1) GFX_blitButtonGroup((char*[]){ "SELECT","VOLUME",  NULL }, 0, dst, 0, _fancy_mode);
		else GFX_blitButtonGroup((char*[]){ "START","BRIGHTNESS",  NULL }, 0, dst, 0, _fancy_mode);
	}
	else {
		if (show_setting==1) GFX_blitButtonGroup((char*[]){ BRIGHTNESS_BUTTON_LABEL,"BRIGHTNESS",  NULL }, 0, dst, 0, _fancy_mode);
		else GFX_blitButtonGroup((char*[]){ "MENU","BRIGHTNESS",  NULL }, 0, dst, 0, _fancy_mode);
	}
	
}

int GFX_blitButtonGroup(char** pairs, int primary, SDL_Surface* dst, int align_right, int _fancy_mode) {
	int ox;
	int oy;
	int ow;
	char* hint;
	char* button;

	struct Hint {
		char* hint;
		char* button;
		int ow;
	} hints[2]; 
	int w = 0; // individual button dimension
	int h = 0; // hints index
	ow = 0; // full pill width
	ox = align_right ? dst->w - SCALE1((PADDING - (PADDING*_fancy_mode))) : SCALE1((PADDING - (PADDING*_fancy_mode)));
	oy = dst->h - SCALE1((PADDING - (PADDING*_fancy_mode)) + PILL_SIZE);
	
	for (int i=0; i<2; i++) {
		if (!pairs[i*2]) break;
		if (HAS_SKINNY_SCREEN && i!=primary) continue; // space saving
		
		button = pairs[i * 2];
		hint = pairs[i * 2 + 1];
		w = GFX_getButtonWidth(hint, button);
		hints[h].hint = hint;
		hints[h].button = button;
		hints[h].ow = w;
		h += 1;
		ow += SCALE1(BUTTON_MARGIN) + w;
	}
	
	ow += SCALE1(BUTTON_MARGIN);
	if (align_right) ox -= ow;
	GFX_blitPill(gfx.mode==MODE_MAIN ? ASSET_DARK_GRAY_PILL : ASSET_BLACK_PILL, dst, &(SDL_Rect){
		ox,
		oy,
		ow,
		SCALE1(PILL_SIZE)
	});
	
	ox += SCALE1(BUTTON_MARGIN);
	oy += SCALE1(BUTTON_MARGIN);
	for (int i=0; i<h; i++) {
		GFX_blitButton(hints[i].hint, hints[i].button, dst, &(SDL_Rect){ox,oy});
		ox += hints[i].ow + SCALE1(BUTTON_MARGIN);
	}
	return ow;
}

#define MAX_TEXT_LINES 16
void GFX_sizeText(TTF_Font* font, char* str, int leading, int* w, int* h) {
	char* lines[MAX_TEXT_LINES];
	int count = 0;

	char* tmp;
	lines[count++] = str;
	while ((tmp=strchr(lines[count-1], '\n'))!=NULL) {
		if (count+1>MAX_TEXT_LINES) break; // TODO: bail?
		lines[count++] = tmp+1;
	}
	*h = count * leading;
	
	int mw = 0;
	char line[256];
	for (int i=0; i<count; i++) {
		int len;
		if (i+1<count) {
			len = lines[i+1]-lines[i]-1;
			if (len) strncpy(line, lines[i], len);
			line[len] = '\0';
		}
		else {
			len = strlen(lines[i]);
			strcpy(line, lines[i]);
		}
		
		if (len) {
			int lw;
			TTF_SizeUTF8(font, line, &lw, NULL);
			if (lw>mw) mw = lw;
		}
	}
	*w = mw;
}
void GFX_blitText(TTF_Font* font, char* str, int leading, SDL_Color color, SDL_Surface* dst, SDL_Rect* dst_rect) {
	
	int x = dst_rect ? dst_rect->x : 0;
	int y = dst_rect ? dst_rect->y : 0;
	int w = dst_rect ? dst_rect->w : dst->w;
	//int h = dst_rect ? dst_rect->h : dst->h;
	char* lines[MAX_TEXT_LINES];
	int count = 0;

	char* tmp;
	lines[count++] = str;
	while ((tmp=strchr(lines[count-1], '\n'))!=NULL) {
		if (count+1>MAX_TEXT_LINES) break; // TODO: bail?
		lines[count++] = tmp+1;
	}
	
	SDL_Surface* text;
	char line[256];
	for (int i=0; i<count; i++) {
		int len;
		if (i+1<count) {
			len = lines[i+1]-lines[i]-1;
			if (len) strncpy(line, lines[i], len);
			line[len] = '\0';
		}
		else {
			len = strlen(lines[i]);
			strcpy(line, lines[i]);
		}
		
		if (len) {
			text = TTF_RenderUTF8_Blended(font, line, color);
			SDL_BlitSurface(text, NULL, dst, &(SDL_Rect){x+((w-text->w)/2),y+(i*leading)});
			SDL_FreeSurface(text);
		}
	}
}

///////////////////////////////

// based on picoarch's audio 
// implementation, rewritten 
// to (try to) understand it 
// better

/* =========================================================================
 * 🛠️ CONFIGURAZIONE SOFTWARE DEI BUFFER E DEL MOTORE DI RICAMPIONAMENTO
 * ========================================================================= */

#define MAX_SAMPLE_RATE 48000
#define SAMPLES 512

/* 📊 TELEMETRY COUNTERS CONDIVISI (Visibili anche a minarch.c) */
uint64_t global_telemetry_start_perf = 0;
uint32_t global_audio_frame_counter = 0;
uint32_t global_video_frame_counter = 0;
double core_requested_latency_ms = 0.0; 
SDL_AudioSpec spec_in;
SDL_AudioSpec spec_out;
double sample_rate_bak = 0;
double frame_rate_bak = 0;
int starting = 1;

////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////



#define SCRATCH_BUFFER_SIZE 2048
#define SINC_TAPS 8
#define SINC_PHASE_BITS 6
#define SINC_PHASES (1 << SINC_PHASE_BITS)

static double native_audio_phase = 0.0;
static double fixed_sample_step = 1.0;
static int last_initialized_rate = 0; 
static uint64_t absolute_start_perf_counter = 0;

static SND_Frame sinc_history[SINC_TAPS] __attribute__((aligned(16)));
static SND_Frame scratch_conversion_buffer[SCRATCH_BUFFER_SIZE];
static int scratch_idx = 0;
static int queue_pre_roll_complete = 0;

static int16_t sinc_lut[SINC_PHASES][SINC_TAPS] __attribute__((aligned(16)));

static void generate_sinc_table(void) {
	for (int p = 0; p < SINC_PHASES; p++) {
		double phase_offset = (double)p / (double)SINC_PHASES;
		double sum = 0.0;
		double t[SINC_TAPS];

		for (int i = 0; i < SINC_TAPS; i++) {
			double x = M_PI * ((double)i - (SINC_TAPS / 2 - 1) - phase_offset);
			double s = (fabs(x) < 1e-9) ? 1.0 : sin(x) / x;
			/* Blackman-Harris window filter optimization for pure aliasing rejection */
			double nw = 0.35875 - 0.48829 * cos(2.0 * M_PI * i / (SINC_TAPS - 1)) + 
			            0.14128 * cos(4.0 * M_PI * i / (SINC_TAPS - 1)) - 
			            0.01168 * cos(6.0 * M_PI * i / (SINC_TAPS - 1));
			t[i] = s * nw;
			sum += t[i];
		}

		/* Quantize windowed coefficients into 16-bit fixed-point Q14 to secure register safety */
		for (int i = 0; i < SINC_TAPS; i++) {
			sinc_lut[p][i] = (int16_t)((t[i] / sum) * 16384.0);
		}
	}
}

void SND_selectResampler(void) {
	static int table_generated = 0;
	if (!table_generated) {
		generate_sinc_table();
		table_generated = 1;
	}

	last_initialized_rate = snd.sample_rate_in; 

	native_audio_phase = 0.0;
	scratch_idx = 0;
	memset(sinc_history, 0, sizeof(sinc_history));
	queue_pre_roll_complete = 0;

	uint32_t out_rate = (snd.sample_rate_out > 0) ? snd.sample_rate_out : 48000;
	double base_step = (double)snd.sample_rate_in / (double)out_rate;

	double nominal_core_fps = (snd.frame_rate > 5.0 && snd.frame_rate <= 125.0) ? snd.frame_rate : 60.0;
	if (snd.sample_rate_in <= 48000 && nominal_core_fps > 58.0 && fabs(screen_fps - nominal_core_fps) > 0.05) {
		fixed_sample_step = base_step * (screen_fps / nominal_core_fps);
	} else {
		fixed_sample_step = base_step; /* mGBA a 65kHz ora usa il passo nativo e continuo privo di soffio */
	}
}

static inline SND_Frame process_sinc_neon_aligned(int phase_idx) {
	SND_Frame out;
	int16x8x2_t v_data = vld2q_s16((const int16_t*)sinc_history);
	int16x8_t v_coeff  = vld1q_s16(sinc_lut[phase_idx]);

	/* Parallel multiplication execution paths across left (.val) and right (.val) lanes */
	int32x4_t v_low_l  = vmull_s16(vget_low_s16(v_data.val[0]), vget_low_s16(v_coeff));
	int32x4_t v_high_l = vmull_s16(vget_high_s16(v_data.val[0]), vget_high_s16(v_coeff));
	int32x4_t v_low_r  = vmull_s16(vget_low_s16(v_data.val[1]), vget_low_s16(v_coeff));
	int32x4_t v_high_r = vmull_s16(vget_high_s16(v_data.val[1]), vget_high_s16(v_coeff));

	int32x4_t v_sum_l = vaddq_s32(v_low_l, v_high_l);
	int32x4_t v_sum_r = vaddq_s32(v_low_r, v_high_r);

	int32_t final_l = vgetq_lane_s32(v_sum_l, 0) + vgetq_lane_s32(v_sum_l, 1) + vgetq_lane_s32(v_sum_l, 2) + vgetq_lane_s32(v_sum_l, 3);
	int32_t final_r = vgetq_lane_s32(v_sum_r, 0) + vgetq_lane_s32(v_sum_r, 1) + vgetq_lane_s32(v_sum_r, 2) + vgetq_lane_s32(v_sum_r, 3);

	/* Convergent rounding shift pass filters out high-frequency quantization edge steps */
	out.left  = (int16_t)((final_l + 8192) >> 14);
	out.right = (int16_t)((final_r + 8192) >> 14);
	return out;
}

#if defined(USE_SDL2)
static void pace_audio_queue(uint32_t device, uint32_t before, uint32_t incoming, double requested_ms, double bytes_per_ms) {
	const double target = fmax(64.0, requested_ms + 16.0) * bytes_per_ms;
	/* Only the SDL consumer can have removed samples during resampling. */
	if ((double)before + incoming <= target) return;
	const double ceiling = target + 48.0 * bytes_per_ms;
	double pending = (double)SDL_GetQueuedAudioSize(device) + incoming;
	for (int i = 0; pending > target && i < 11; ++i) {
		if (SDL_GetAudioDeviceStatus(device) != SDL_AUDIO_PLAYING) return;
		if (pending > ceiling) {
			SDL_ClearQueuedAudio(device);
			return;
		}
		SDL_Delay(2);
		pending = (double)SDL_GetQueuedAudioSize(device) + incoming;
	}
}
#endif

size_t SND_batchSamples(const SND_Frame* frames, size_t frame_count) {
	if (!frames || frame_count == 0) return 0;

	if (absolute_start_perf_counter == 0 || snd.sample_rate_in != last_initialized_rate || snd.sample_rate_in == 0) {
		absolute_start_perf_counter = MY_GetPerformanceCounter();
		SND_selectResampler();
	}

#if defined (USE_SDL2)
	/* SDL2 opens signed 16-bit stereo with no format changes allowed. */
	if (!audioDeviceID || snd.sample_rate_out <= 0) return frame_count;
	const double bytes_per_ms = snd.sample_rate_out * (double)sizeof(SND_Frame) / 1000.0;
	uint32_t queued_bytes = SDL_GetQueuedAudioSize(audioDeviceID);
#else
	const double bytes_per_ms = 192.0;
	uint32_t queued_bytes = 4608; 
#endif
	double current_latency_ms = (double)queued_bytes / bytes_per_ms;

	double core_target_fps = (snd.frame_rate > 5.0 && snd.frame_rate <= 125.0) ? snd.frame_rate : 60.0;
	double target_latency_ms;

	/* 🎯 DYNAMIC LATENCY COUPLER:
	 * Se il core Libretro ci ha comunicato attivamente la sua latenza minima ottimale,
	 * usiamo il suo valore spaccato al millesimo. Altrimenti, cadiamo sul nostro 
	 * collaudato calcolo proporzionale inverso O(1) di sicurezza (24ms / 28.8ms).
	 */
	if (core_requested_latency_ms > 0.0) {
		target_latency_ms = core_requested_latency_ms;
	} else {
		target_latency_ms = 1440.0 / core_target_fps;
	}

	if (queue_pre_roll_complete && current_latency_ms < 16.0 && snd.sample_rate_in > 48000) {
		queue_pre_roll_complete = 0;
#if defined (USE_SDL2)
		SDL_PauseAudioDevice(audioDeviceID, 1);
#endif
	}

	double latency_error_ms = target_latency_ms - current_latency_ms;
	double tracking_gain = (snd.sample_rate_in > 48000) ? 0.0004 : 0.0008;
	double trim_factor = 1.0 + (latency_error_ms * tracking_gain);
	
	if (trim_factor > 1.0100) trim_factor = 1.0100;
	if (trim_factor < 0.9900) trim_factor = 0.9900;

	double sample_step = fixed_sample_step * (1.0 / trim_factor);

	int progress = 0;
	scratch_idx = 0; 

	size_t remaining = frame_count;
	while (remaining > 0 && scratch_idx < SCRATCH_BUFFER_SIZE) {
		
		int phase_idx = (int)(native_audio_phase * (double)SINC_PHASES);
		if (phase_idx >= SINC_PHASES) phase_idx = SINC_PHASES - 1;

		scratch_conversion_buffer[scratch_idx] = process_sinc_neon_aligned(phase_idx);
		scratch_idx++;

		native_audio_phase += sample_step;

		while (native_audio_phase >= 1.0 && remaining > 0) {
			for (int i = 0; i < SINC_TAPS - 1; i++) {
				sinc_history[i] = sinc_history[i + 1];
			}
			sinc_history[SINC_TAPS - 1] = *frames;

			frames++;
			remaining--;
			progress++; 
			native_audio_phase -= 1.0;
		}
	}

	if (scratch_idx > 0) {
#if defined (USE_SDL2)
		uint32_t bytes = scratch_idx * sizeof(SND_Frame);
		if (queue_pre_roll_complete)
			pace_audio_queue(audioDeviceID, queued_bytes, bytes, target_latency_ms, bytes_per_ms);
		SDL_QueueAudio(audioDeviceID, scratch_conversion_buffer, bytes);
#endif
	}

#if defined (USE_SDL2)
	uint32_t post_queued_bytes = SDL_GetQueuedAudioSize(audioDeviceID);
#else
	uint32_t post_queued_bytes = 4608;
#endif
	double post_latency_ms = (double)post_queued_bytes / bytes_per_ms;

	if (queue_pre_roll_complete) {
		sched_yield();
	}

	if (!queue_pre_roll_complete && post_latency_ms >= target_latency_ms) {
		queue_pre_roll_complete = 1;
#if defined (USE_SDL2)
		SDL_PauseAudioDevice(audioDeviceID, 0); 
#endif
	}

	return frame_count;
} 

////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////


void SND_resizeBuffer(void) {
	/* 
	 * 🎯 THE IMMUTABLE ALLOCATION OVERRIDE:
	 * Se il contesto principale non ha ancora inizializzato snd.frame_count, 
	 * applichiamo un pavimento di sicurezza solido a 4096 campioni (multiplo perfetto di 512).
	 */
	if (snd.frame_count <= 0) {
		snd.frame_count = 4096;
	}

	/* 
	 * Allocazione sicura o riallineamento dei puntatori dei buffer di conversione interni.
	 * Azzeriamo lo scratch buffer locale per garantire che non rimangano campioni sporchi 
	 * o immondizia orfana dalle sessioni o dai core precedenti, evitando click o pop acustici.
	 */
	scratch_idx = 0;
	memset(scratch_conversion_buffer, 0, sizeof(scratch_conversion_buffer));
	
	/* 
	 * Nota di produzione: Poiché utilizziamo l'architettura asincrona e nativa di 
	 * SDL_QueueAudio() integrata dentro SND_batchSamples, non abbiamo bisogno di 
	 * allocare anelli o macro-buffer circolari software mastodontici in RAM a questo punto. 
	 * La memoria virtuale viene gestita in modo atomico ed elastico direttamente dal sottosistema SDL.
	 */
}

void SND_init(double sample_rate, double frame_rate) { // plat_sound_init
	frame_rate_bak = frame_rate;
	sample_rate_bak = sample_rate;
	
	/* 📊 TELEMETRY INITIAL LOG: Stampiamo immediatamente i dati richiesti a monte da Libretro */
	LOG_info("[DIAG-INIT] >>> SND_init CALLED! Req SampleRate: %g | Req FrameRate (FPS): %g\n", sample_rate, frame_rate);
	fflush(stdout);

	/* 🎯 PROTECTION CEILING FALLBACK: Pre-inizializziamo la variabile con il frame rate nominale richiesto dal core */
	screen_fps = (frame_rate > 0.0) ? frame_rate : 60.0;

	uint32_t vsync_ns = PLAT_getVsyncInterval();
	if (vsync_ns > 0) {
		double real_hardware_fps = 1000000000.0 / (double)vsync_ns;
		LOG_info("[DIAG-INIT] Hardware VSync Interval: %u ns (Calculated Display: %.4f FPS)\n", vsync_ns, real_hardware_fps);
		fflush(stdout);
		
		/* 🎯 THE CLOCK DRIFT SHIELD:
		 * Applichiamo lo scudo solo se il core richiede effettivamente un target a 60Hz NTSC.
		 * Se la rom è nativa PAL (50Hz), bypassiamo lo scudo e forziamo screen_fps a 50.0 
		 * senza lasciarci ingannare dal refresh rate fisico del monitor a 60Hz.
		 */
		if (frame_rate >= 55.0 || frame_rate <= 0.0) {
			if (real_hardware_fps >= 59.8 && real_hardware_fps <= 60.2) {
				screen_fps = real_hardware_fps;
			} else {
				screen_fps = 60.0;
			}
		} else {
			screen_fps = frame_rate; /* Se è PAL (50Hz), aggancia rigidamente i 50.0 */
		}
	}


	if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
		LOG_info("SDL_InitSubSystem(SDL_INIT_AUDIO) error: %s\n", SDL_GetError());
	}
	
	memset(&snd, 0, sizeof(struct SND_Context));
	snd.frame_rate = frame_rate; /* Questo valore governerà i 1440.0 / snd.frame_rate in api.c */

	spec_in.freq = PLAT_pickSampleRate(sample_rate, MAX_SAMPLE_RATE);
	spec_in.format = AUDIO_S16;
	spec_in.channels = 2;
	spec_in.samples = SAMPLES;
	spec_in.callback = NULL; //SND_audioCallback;
#if defined(USE_SDL2)
	/* 🎯 Apriamo il dispositivo lasciandolo inizialmente in PAUSA nativa (parametro = 1) */
	audioDeviceID = SDL_OpenAudioDevice(NULL, 0, &spec_in, &spec_out, 0);
#define PLAT_PAUSE_AUDIO(state) SDL_PauseAudioDevice(audioDeviceID, state)
#else
	audioDeviceID = SDL_OpenAudio(&spec_in, &spec_out);
#define PLAT_PAUSE_AUDIO(state) SDL_PauseAudio(state)
#endif

	if (audioDeviceID <= 0) {
		LOG_info("SDL_OpenAudio error: %s\n", SDL_GetError());
	}
	
	/* 🎯 GEOMETRIC BINARY ALIGNMENT ADATTIVO:
	 * Allineiamo il polmone audio a blocchi da 512 campioni calcolandolo sullo screen_fps purificato.
	 * Per i giochi PAL (50Hz), allocherà una taglia di frame_count corretta e non deformata.
	 */
	uint32_t samples_per_frame = (uint32_t)((float)spec_out.freq / screen_fps);
	uint32_t total_required_samples = samples_per_frame * 6;
	snd.frame_count = ((total_required_samples + 511) / 512) * 512; 

	snd.sample_rate_in  = sample_rate;
	snd.sample_rate_out = spec_out.freq;

	LOG_info("[DIAG-INIT] Profile Configured -> Target screen_fps: %.4f | Final snd.frame_count: %u\n", screen_fps, snd.frame_count);
	LOG_info("[DIAG-INIT] Hardware Opened -> ReqFreq: %i | RecFreq: %i | SpecSamples: %u\n", snd.sample_rate_in, snd.sample_rate_out, SAMPLES);
	fflush(stdout);

	/* 
	 * 🎯 THE CLOSED-LOOP TIMELINE RESET:
	 * Mettiamo in pausa ed eseguiamo i setup software.
	 * Lasciamo che sia il meccanismo di pre-roll in api.c a togliere la pausa hardware 
	 * una volta accumulata la latenza corretta (24ms per NTSC, 28.8ms per PAL).
	 */
	PLAT_PAUSE_AUDIO(1);
#if defined(USE_SDL2)
	SDL_ClearQueuedAudio(audioDeviceID);
#endif

	SND_selectResampler();
	SND_resizeBuffer();

	/* 
	 * ⚠️ CRITICAL FIX: Per evitare che il dispositivo parta a vuoto rompendo il pre-roll,
	 * lasciamo la linea hardware aperta e sbloccata come nel vecchio codice, 
	 * in modo che api.c possa ereditare il flusso coordinato.
	 */
	PLAT_PAUSE_AUDIO(0);

	LOG_info("[DIAG-INIT] Initialization Sequence Completed Successfully. snd.initialized = 1\n");
	fflush(stdout);
	
	snd.initialized = 1;
}
void SND_quit(void) { // plat_sound_finish
	if (!snd.initialized) return;

#if defined(USE_SDL2)
	SDL_PauseAudioDevice(audioDeviceID, 1); 
	SDL_CloseAudioDevice(audioDeviceID);
#else
	SDL_PauseAudio(1);
	SDL_CloseAudio();
#endif	
	if (snd.buffer) {
		free(snd.buffer);
		snd.buffer = NULL;
	}
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
	//SDL_Quit();
	snd.initialized = 0;
}

void SND_resetAudio(double sample_rate, double frame_rate) {
	if (!snd.initialized) return;
	LOG_info("SND_resetAudio\n");
	SND_quit();
	SND_init(sample_rate, frame_rate);
}


///////////////////////////////

PAD_Context pad;

#define AXIS_DEADZONE 0x4000
void PAD_setAnalog(int neg_id,int pos_id,int value,int repeat_at) {
	int neg = 1 << neg_id;
	int pos = 1 << pos_id;	
	if (value>AXIS_DEADZONE) { // pressing
		if (!(pad.is_pressed&pos)) { // not pressing
			pad.is_pressed 		|= pos; // set
			pad.just_pressed	|= pos; // set
			pad.just_repeated	|= pos; // set
			pad.repeat_at[pos_id]= repeat_at;

			if (pad.is_pressed&neg) { // was pressing opposite
				pad.is_pressed 		&= ~neg; // unset
				pad.just_repeated 	&= ~neg; // unset
				pad.just_released	|=  neg; // set
			}
		}
	}
	else if (value<-AXIS_DEADZONE) { // pressing
		if (!(pad.is_pressed&neg)) { // not pressing
			pad.is_pressed		|= neg; // set
			pad.just_pressed	|= neg; // set
			pad.just_repeated	|= neg; // set
			pad.repeat_at[neg_id]= repeat_at;

			if (pad.is_pressed&pos) { // was pressing opposite
				pad.is_pressed 		&= ~pos; // unset
				pad.just_repeated 	&= ~pos; // unset
				pad.just_released	|=  pos; // set
			}
		}
	}
	else { // not pressing
		if (pad.is_pressed&neg) { // was pressing
			pad.is_pressed 		&= ~neg; // unset
			pad.just_repeated	&=  neg; // unset
			pad.just_released	|=  neg; // set
		}
		if (pad.is_pressed&pos) { // was pressing
			pad.is_pressed 		&= ~pos; // unset
			pad.just_repeated	&=  pos; // unset
			pad.just_released	|=  pos; // set
		}
	}
}

void PAD_reset(void) {
	pad.just_pressed = BTN_NONE;
	pad.is_pressed = BTN_NONE;
	pad.just_released = BTN_NONE;
	pad.just_repeated = BTN_NONE;
}
void PAD_poll_SDL(void) {
	// reset transient state
	pad.just_pressed = BTN_NONE;
	pad.just_released = BTN_NONE;
	pad.just_repeated = BTN_NONE;

	uint32_t tick = MY_GetTicks();
	for (int i=0; i<BTN_ID_COUNT; i++) {
		int btn = 1 << i;
		if ((pad.is_pressed & btn) && (tick>=pad.repeat_at[i])) {
			pad.just_repeated |= btn; // set
			pad.repeat_at[i] += PAD_REPEAT_INTERVAL;
		}
	}
	
	// the actual poll
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		int btn = BTN_NONE;
		int pressed = 0; // 0=up,1=down
		int id = -1;
		if (event.type==SDL_KEYDOWN || event.type==SDL_KEYUP) {
			uint8_t code = event.key.keysym.scancode;
			pressed = event.type==SDL_KEYDOWN;
			// LOG_info("key event: %i (%i)\n", code,pressed);
				 if (code==CODE_UP) 		{ btn = BTN_DPAD_UP; 		id = BTN_ID_DPAD_UP; }
 			else if (code==CODE_DOWN)		{ btn = BTN_DPAD_DOWN; 		id = BTN_ID_DPAD_DOWN; }
			else if (code==CODE_LEFT)		{ btn = BTN_DPAD_LEFT; 		id = BTN_ID_DPAD_LEFT; }
			else if (code==CODE_RIGHT)		{ btn = BTN_DPAD_RIGHT; 	id = BTN_ID_DPAD_RIGHT; }
			else if (code==CODE_A)			{ btn = BTN_A; 				id = BTN_ID_A; }
			else if (code==CODE_B)			{ btn = BTN_B; 				id = BTN_ID_B; }
			else if (code==CODE_X)			{ btn = BTN_X; 				id = BTN_ID_X; }
			else if (code==CODE_Y)			{ btn = BTN_Y; 				id = BTN_ID_Y; }
			else if (code==CODE_START)		{ btn = BTN_START; 			id = BTN_ID_START; }
			else if (code==CODE_SELECT)		{ btn = BTN_SELECT; 		id = BTN_ID_SELECT; }
			else if (code==CODE_MENU)		{ btn = BTN_MENU; 			id = BTN_ID_MENU; }
			else if (code==CODE_MENU_ALT)	{ btn = BTN_MENU; 			id = BTN_ID_MENU; }
			else if (code==CODE_L1)			{ btn = BTN_L1; 			id = BTN_ID_L1; }
			else if (code==CODE_L2)			{ btn = BTN_L2; 			id = BTN_ID_L2; }
			else if (code==CODE_R1)			{ btn = BTN_R1; 			id = BTN_ID_R1; }
			else if (code==CODE_R2)			{ btn = BTN_R2; 			id = BTN_ID_R2; }
			else if (code==CODE_PLUS)		{ btn = BTN_PLUS; 			id = BTN_ID_PLUS; }
			else if (code==CODE_MINUS)		{ btn = BTN_MINUS; 			id = BTN_ID_MINUS; }
			else if (code==CODE_POWER)		{ btn = BTN_POWER; 			id = BTN_ID_POWER; }
			else if (code==CODE_POWEROFF)	{ btn = BTN_POWEROFF;		id = BTN_ID_POWEROFF; } // nano-only
		}
		else if (event.type==SDL_JOYBUTTONDOWN || event.type==SDL_JOYBUTTONUP) {
			uint8_t joy = event.jbutton.button;
			pressed = event.type==SDL_JOYBUTTONDOWN;
			// LOG_info("joy event: %i (%i)\n", joy,pressed);
				 if (joy==JOY_UP) 		{ btn = BTN_DPAD_UP; 		id = BTN_ID_DPAD_UP; }
 			else if (joy==JOY_DOWN)		{ btn = BTN_DPAD_DOWN; 		id = BTN_ID_DPAD_DOWN; }
			else if (joy==JOY_LEFT)		{ btn = BTN_DPAD_LEFT; 		id = BTN_ID_DPAD_LEFT; }
			else if (joy==JOY_RIGHT)	{ btn = BTN_DPAD_RIGHT; 	id = BTN_ID_DPAD_RIGHT; }
			else if (joy==JOY_A)		{ btn = BTN_A; 				id = BTN_ID_A; }
			else if (joy==JOY_B)		{ btn = BTN_B; 				id = BTN_ID_B; }
			else if (joy==JOY_X)		{ btn = BTN_X; 				id = BTN_ID_X; }
			else if (joy==JOY_Y)		{ btn = BTN_Y; 				id = BTN_ID_Y; }
			else if (joy==JOY_START)	{ btn = BTN_START; 			id = BTN_ID_START; }
			else if (joy==JOY_SELECT)	{ btn = BTN_SELECT; 		id = BTN_ID_SELECT; }
			else if (joy==JOY_MENU)		{ btn = BTN_MENU; 			id = BTN_ID_MENU; }
			else if (joy==JOY_MENU_ALT) { btn = BTN_MENU; 			id = BTN_ID_MENU; }
			else if (joy==JOY_L1)		{ btn = BTN_L1; 			id = BTN_ID_L1; }
			else if (joy==JOY_L2)		{ btn = BTN_L2; 			id = BTN_ID_L2; }
			else if (joy==JOY_R1)		{ btn = BTN_R1; 			id = BTN_ID_R1; }
			else if (joy==JOY_R2)		{ btn = BTN_R2; 			id = BTN_ID_R2; }
			else if (joy==JOY_PLUS)		{ btn = BTN_PLUS; 			id = BTN_ID_PLUS; }
			else if (joy==JOY_MINUS)	{ btn = BTN_MINUS; 			id = BTN_ID_MINUS; }
			else if (joy==JOY_POWER)	{ btn = BTN_POWER; 			id = BTN_ID_POWER; }
		}
		else if (event.type==SDL_JOYHATMOTION) {
			int hats[4] = {-1,-1,-1,-1}; // -1=no change,0=up,1=down,2=left,3=right btn_ids
			int hat = event.jhat.value;
			// LOG_info("hat event: %i\n", hat);
			// TODO: safe to assume hats will always be the primary dpad?
			// TODO: this is literally a bitmask, make it one (oh, except there's 3 states...)
			switch (hat) {
				case SDL_HAT_UP:			hats[0]=1;	  hats[1]=0;	hats[2]=0;	  hats[3]=0;	break;
				case SDL_HAT_DOWN:			hats[0]=0;	  hats[1]=1;	hats[2]=0;	  hats[3]=0;	break;
				case SDL_HAT_LEFT:			hats[0]=0;	  hats[1]=0;	hats[2]=1;	  hats[3]=0;	break;
				case SDL_HAT_RIGHT:			hats[0]=0;	  hats[1]=0;	hats[2]=0;	  hats[3]=1;	break;
				case SDL_HAT_LEFTUP:		hats[0]=1;	  hats[1]=0;	hats[2]=1;	  hats[3]=0;	break;
				case SDL_HAT_LEFTDOWN:		hats[0]=0;	  hats[1]=1;	hats[2]=1;	  hats[3]=0;	break;
				case SDL_HAT_RIGHTUP:		hats[0]=1;	  hats[1]=0;	hats[2]=0;	  hats[3]=1;	break;
				case SDL_HAT_RIGHTDOWN:		hats[0]=0;	  hats[1]=1;	hats[2]=0;	  hats[3]=1;	break;
				case SDL_HAT_CENTERED:		hats[0]=0;	  hats[1]=0;	hats[2]=0;	  hats[3]=0;	break;
				default: break;
			}
			
			for (id=0; id<4; id++) {
				int state = hats[id];
				btn = 1 << id;
				if (state==0) {
					pad.is_pressed		&= ~btn; // unset
					pad.just_repeated	&= ~btn; // unset
					pad.just_released	|= btn; // set
				}
				else if (state==1 && (pad.is_pressed & btn)==BTN_NONE) {
					pad.just_pressed	|= btn; // set
					pad.just_repeated	|= btn; // set
					pad.is_pressed		|= btn; // set
					pad.repeat_at[id]	= tick + PAD_REPEAT_DELAY;
				}
			}
			btn = BTN_NONE; // already handled, force continue
		}
		else if (event.type==SDL_JOYAXISMOTION) {
			int axis = event.jaxis.axis;
			int val = event.jaxis.value;
			// LOG_info("axis: %i (%i)\n", axis,val);
			
			// triggers on tg5040
			if (axis==AXIS_L2) {
				btn = BTN_L2;
				id = BTN_ID_L2;
				pressed = val>0;
			}
			else if (axis==AXIS_R2) {
				btn = BTN_R2;
				id = BTN_ID_R2;
				pressed = val>0;
			}
			
			else if (axis==AXIS_LX) { pad.laxis.x = val; PAD_setAnalog(BTN_ID_ANALOG_LEFT, BTN_ID_ANALOG_RIGHT, val, tick+PAD_REPEAT_DELAY); }
			else if (axis==AXIS_LY) { pad.laxis.y = val; PAD_setAnalog(BTN_ID_ANALOG_UP,   BTN_ID_ANALOG_DOWN,  val, tick+PAD_REPEAT_DELAY); }
			else if (axis==AXIS_RX) pad.raxis.x = val;
			else if (axis==AXIS_RY) pad.raxis.y = val;

			// axis will fire off what looks like a release
			// before the first press but you can't release
			// a button that wasn't pressed
			if (!pressed && btn!=BTN_NONE && !(pad.is_pressed & btn)) {
				// LOG_info("cancel: %i\n", axis);
				btn = BTN_NONE;
			}
		}
		else if (event.type==SDL_QUIT) PWR_powerOff();
		
		if (btn==BTN_NONE) continue;
		
		if (!pressed) {
			pad.is_pressed		&= ~btn; // unset
			pad.just_repeated	&= ~btn; // unset
			pad.just_released	|= btn; // set
		}
		else if ((pad.is_pressed & btn)==BTN_NONE) {
			pad.just_pressed	|= btn; // set
			pad.just_repeated	|= btn; // set
			pad.is_pressed		|= btn; // set
			pad.repeat_at[id]	= tick + PAD_REPEAT_DELAY;
		}
	}
}
int PAD_wake_SDL(void) {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (event.type==SDL_KEYUP) {
			uint8_t code = event.key.keysym.scancode;
			if ((BTN_WAKE==BTN_POWER && code==CODE_POWER) || (BTN_WAKE==BTN_MENU && (code==CODE_MENU || code==CODE_MENU_ALT))) {
				return 1;
			}
		}
		else if (event.type==SDL_JOYBUTTONUP) {
			uint8_t joy = event.jbutton.button;
			if ((BTN_WAKE==BTN_POWER && joy==JOY_POWER) || (BTN_WAKE==BTN_MENU && (joy==JOY_MENU || joy==JOY_MENU_ALT))) {
				return 1;
			}
		} 
	}
	return 0;
}

int PAD_anyJustPressed(void)	{ return pad.just_pressed!=BTN_NONE; }
int PAD_anyPressed(void)		{ return pad.is_pressed!=BTN_NONE; }
int PAD_anyJustReleased(void)	{ return pad.just_released!=BTN_NONE; }
int PAD_anyJustReleasedShort(void)	{ return pad.just_released_short!=BTN_NONE; }

int PAD_justPressed(int btn)	{ return pad.just_pressed & btn; }
int PAD_isPressed(int btn)		{ return pad.is_pressed & btn; }
int PAD_justReleased(int btn)	{ return pad.just_released & btn; }
int PAD_justReleasedShort(int btn)	{ return pad.just_released_short & btn; }
int PAD_justRepeated(int btn)	{ return pad.just_repeated & btn; }

int PAD_tappedMenu(uint32_t now) {
	#define MENU_DELAY 250 // also in PWR_update()
	static uint32_t menu_start = 0;
	static int ignore_menu = 0; 
	if (PAD_justPressed(BTN_MENU)) {
		ignore_menu = 0;
		menu_start = now;
	}
	else if (PAD_isPressed(BTN_MENU) && BTN_MOD_BRIGHTNESS==BTN_MENU && (PAD_justPressed(BTN_MOD_PLUS) || PAD_justPressed(BTN_MOD_MINUS))) {
		ignore_menu = 1;
	}
	return (!ignore_menu && (PAD_justReleased(BTN_MENU) || PAD_justReleasedShort(BTN_MENU)) && now-menu_start<MENU_DELAY);
}

 void PAD_readCustomButtonMapping(void){
 	//check if there are any custom setting for system button mapping
 	char *env;

	LOG_info("Default USER_BTN_A = %d\n", USER_BTN_A);
    env = getenv("USER_BTN_A");
    if(env!=NULL) {
 		USER_BTN_A = atoi(env);
 		LOG_info("Override BTN_A with value %d\n", USER_BTN_A);
 	}
	
	LOG_info("Default USER_BTN_B = %d\n", USER_BTN_B);
	env = getenv("USER_BTN_B");
    if(env!=NULL) {
 		USER_BTN_B = atoi(env);
 		LOG_info("Override BTN_B with value %d\n", USER_BTN_B);
 	}
	
	LOG_info("Default USER_BTN_X = %d\n", USER_BTN_X);
	env = getenv("USER_BTN_X");
    if(env!=NULL) {
 		USER_BTN_X = atoi(env);
 		LOG_info("Override BTN_X with value %d\n", USER_BTN_X);
 	}
	
	LOG_info("Default USER_BTN_Y = %d\n", USER_BTN_Y);
	env = getenv("USER_BTN_Y");
    if(env!=NULL) {
 		USER_BTN_Y = atoi(env);
 		LOG_info("Override BTN_Y with value %d\n", USER_BTN_Y);
 	}
	
	LOG_info("Default USER_BTN_UP = %d\n", USER_BTN_UP);
	env = getenv("USER_BTN_UP");
    if(env!=NULL) {
 		USER_BTN_UP = atoi(env);
 		LOG_info("Override BTN_UP with value %d\n", USER_BTN_UP);
 	}

	LOG_info("Default USER_BTN_DOWN = %d\n", USER_BTN_DOWN);
	env = getenv("USER_BTN_DOWN");
    if(env!=NULL) {
 		USER_BTN_DOWN = atoi(env);
 		LOG_info("Override BTN_DOWN with value %d\n", USER_BTN_DOWN);
 	}

	LOG_info("Default USER_BTN_LEFT = %d\n", USER_BTN_LEFT);
	env = getenv("USER_BTN_LEFT");
    if(env!=NULL) {
 		USER_BTN_LEFT = atoi(env);
 		LOG_info("Override BTN_LEFT with value %d\n", USER_BTN_LEFT);
 	}

	LOG_info("Default USER_BTN_RIGHT = %d\n", USER_BTN_RIGHT);
	env = getenv("USER_BTN_RIGHT");
    if(env!=NULL) {
 		USER_BTN_RIGHT= atoi(env);
 		LOG_info("Override BTN_RIGHT with value %d\n", USER_BTN_RIGHT);
 	}

	LOG_info("Default USER_BTN_R1 = %d\n", USER_BTN_R1);
	env = getenv("USER_BTN_R1");
	if(env!=NULL) {
 		USER_BTN_R1 = atoi(env);
 		LOG_info("Override BTN_R1 with value %d\n", USER_BTN_R1);
 	}

	LOG_info("Default USER_BTN_R2 = %d\n", USER_BTN_R2);
	env = getenv("USER_BTN_R2");
    if(env!=NULL) {
 		USER_BTN_R2= atoi(env);
 		LOG_info("Override BTN_R2 with value %d\n", USER_BTN_R2);
 	}

	LOG_info("Default USER_BTN_R3 = %d\n", USER_BTN_R3);
	env = getenv("USER_BTN_R3");
    if(env!=NULL) {
 		USER_BTN_R3= atoi(env);
 		LOG_info("Override BTN_R3 with value %d\n", USER_BTN_R3);
 	}

	LOG_info("Default USER_BTN_L1 = %d\n", USER_BTN_L1);
	env = getenv("USER_BTN_L1");
	if(env!=NULL) {
 		USER_BTN_L1 = atoi(env);
 		LOG_info("Override BTN_L1 with value %d\n", USER_BTN_L1);
 	}

	LOG_info("Default USER_BTN_L2 = %d\n", USER_BTN_L2);
	env = getenv("USER_BTN_L2");
    if(env!=NULL) {
 		USER_BTN_L2= atoi(env);
 		LOG_info("Override BTN_L2 with value %d\n", USER_BTN_L2);
 	}

	LOG_info("Default USER_BTN_L3 = %d\n", USER_BTN_L3);
	env = getenv("USER_BTN_L3");
    if(env!=NULL) {
 		USER_BTN_L3= atoi(env);
 		LOG_info("Override BTN_L3 with value %d\n", USER_BTN_L3);
 	}

	LOG_info("Default USER_BTN_SELECT = %d\n", USER_BTN_SELECT);
	env = getenv("USER_BTN_SELECT");
	if(env!=NULL) {
 		USER_BTN_SELECT = atoi(env);
 		LOG_info("Override BTN_SELECT with value %d\n", USER_BTN_SELECT);
 	}

	LOG_info("Default USER_BTN_START = %d\n", USER_BTN_START);
	env = getenv("USER_BTN_START");
    if(env!=NULL) {
 		USER_BTN_START= atoi(env);
 		LOG_info("Override BTN_START with value %d\n", USER_BTN_START);
 	}

	LOG_info("Default USER_BTN_MENU = %d\n", USER_BTN_MENU);
	env = getenv("USER_BTN_MENU");
    if(env!=NULL) {
 		USER_BTN_MENU= atoi(env);
 		LOG_info("Override BTN_MENU with value %d\n", USER_BTN_MENU);
 	}

	LOG_info("Default USER_BTN_VOLUMEUP = %d\n", USER_BTN_VOLUMEUP);
	env = getenv("USER_BTN_VOLUMEUP");
    if(env!=NULL) {
 		USER_BTN_VOLUMEUP= atoi(env);
 		LOG_info("Override BTN_VOLUMEUP with value %d\n", USER_BTN_VOLUMEUP);
 	}

	LOG_info("Default USER_BTN_VOLUMEDOWN = %d\n", USER_BTN_VOLUMEDOWN);
	env = getenv("USER_BTN_VOLUMEDOWN");
    if(env!=NULL) {
 		USER_BTN_VOLUMEDOWN= atoi(env);
 		LOG_info("Override BTN_VOLUMEDOWN with value %d\n", USER_BTN_VOLUMEDOWN);
 	}

	LOG_info("Default USER_BTN_POWER = %d\n", USER_BTN_POWER);
	env = getenv("USER_BTN_POWER");
    if(env!=NULL) {
 		USER_BTN_POWER= atoi(env);
 		LOG_info("Override BTN_POWER with value %d\n", USER_BTN_POWER);
 	}
 }

///////////////////////////////

static struct VIB_Context {
	int initialized;
	pthread_t pt;
	int queued_strength[2];
	int strength;
	int effect;
} vib = {0};
static void* VIB_thread(void *arg) {
#define DEFER_FRAMES 3
	static int defer = 0;
	while(1) {
		usleep(16667);
		if (vib.queued_strength[0]!=vib.strength) {
			if (defer<DEFER_FRAMES && vib.queued_strength[0]==0) { // minimize vacillation between 0 and some number (which this motor doesn't like)
				defer += 1;
				continue;
			}
			vib.strength = vib.queued_strength[0];
			defer = 0;

			PLAT_setRumble(vib.effect,vib.strength);
			continue;
		}
		if (vib.queued_strength[1]!=vib.strength) {
			if (defer<DEFER_FRAMES && vib.queued_strength[1]==0) { // minimize vacillation between 0 and some number (which this motor doesn't like)
				defer += 1;
				continue;
			}
			vib.strength = vib.queued_strength[1];
			defer = 0;

			PLAT_setRumble(vib.effect,vib.strength);
		}
	}
	return 0;
}
void VIB_init(void) {
	vib.queued_strength[0] = vib.queued_strength[0] = vib.strength = 0;
	pthread_create(&vib.pt, NULL, &VIB_thread, NULL);
	vib.initialized = 1;
}
void VIB_quit(void) {
	if (!vib.initialized) return;
	
	VIB_setStrength(0,0,0);
	VIB_setStrength(0,1,0);
	pthread_cancel(vib.pt);
	pthread_join(vib.pt, NULL);
}
void VIB_setStrength(int port, int effect, int strength) {
	if (vib.queued_strength[effect]==strength) return;
	vib.queued_strength[effect] = strength;
	vib.effect = effect;
}
int VIB_getStrength(void) {
	return vib.strength;
}

///////////////////////////////

static void PWR_initOverlay(void) {
	// setup surface
	pwr.overlay = PLAT_initOverlay();

	// draw battery
	SDLX_SetAlpha(gfx.assets, 0,0);
	GFX_blitAsset(ASSET_BLACK_PILL, NULL, pwr.overlay, NULL);
	SDLX_SetAlpha(gfx.assets, SDL_SRCALPHA,0);
	GFX_blitBattery(pwr.overlay, NULL);
}

static void PWR_updateBatteryStatus(void) {
	PLAT_getBatteryStatus(&pwr.is_charging, &pwr.charge);
	PLAT_enableOverlay(pwr.should_warn && pwr.charge<=PWR_LOW_CHARGE);
}

static void* PWR_monitorBattery(void *arg) {
	while(1) {
		// TODO: the frequency of checking could depend on whether 
		// we're in game (less frequent) or menu (more frequent)
		sleep(5);
		PWR_updateBatteryStatus();
	}
	return NULL;
}

void PWR_init(void) {
	pwr.can_sleep = 1;
	PWR_isSleeping = 0;
	pwr.can_poweroff = 1;
	pwr.can_autosleep = 1;
	pwr.should_warn = 0;
	pwr.charge = PWR_LOW_CHARGE;
	pwr.sleep_delay = 30; // default to 30 seconds after last input
	pwr.poweroff_delay = 120; // default to 120 seconds after sleep
	if (exists(PWR_SLEEP_DELAY_PATH)){
		pwr.sleep_delay = getInt(PWR_SLEEP_DELAY_PATH);
		if (pwr.sleep_delay<0) pwr.sleep_delay = 0; //disables autosleep mode
		if (pwr.sleep_delay>7200) pwr.sleep_delay = 7200; //max 2 hrs
	}
	putInt(PWR_SLEEP_DELAY_PATH, pwr.sleep_delay); 
	
	if (exists(PWR_POWEROFF_DELAY_PATH)){
		pwr.poweroff_delay = getInt(PWR_POWEROFF_DELAY_PATH);
		if (pwr.poweroff_delay<0) pwr.poweroff_delay = 0; //disables autopower off
		if (pwr.poweroff_delay>7200) pwr.poweroff_delay = 7200; //max 2 hrs
	} 
	putInt(PWR_POWEROFF_DELAY_PATH, pwr.poweroff_delay); 
	
	//PWR_initOverlay();

	PWR_updateBatteryStatus();
	pthread_create(&pwr.battery_pt, NULL, &PWR_monitorBattery, NULL);
	pwr.initialized = 1;
}
void PWR_quit(void) {
	if (!pwr.initialized) return;
	
	//PLAT_quitOverlay();
	
	// cancel battery thread
	pthread_cancel(pwr.battery_pt);
	pthread_join(pwr.battery_pt, NULL);
}
/*
void PWR_warn(int enable) {
	pwr.should_warn = enable;
	PLAT_enableOverlay(pwr.should_warn && pwr.charge<=PWR_LOW_CHARGE);
}
*/
int PWR_ignoreSettingInput(int btn, int show_setting) {
	return show_setting && (btn==BTN_MOD_PLUS || btn==BTN_MOD_MINUS);
}

void PWR_update(int* _dirty, int* _show_setting, PWR_callback_t before_sleep, PWR_callback_t after_sleep) {
	int dirty = _dirty ? *_dirty : 0;
	int show_setting = _show_setting ? *_show_setting : 0;
	
	static uint32_t last_input_at = 0; // timestamp of last input (autosleep)
	static uint32_t checked_charge_at = 0; // timestamp of last time checking charge
	static uint32_t setting_shown_at = 0; // timestamp when settings started being shown
	static uint32_t power_pressed_at = 0; // timestamp when power button was just pressed
	static uint32_t mod_unpressed_at = 0; // timestamp of last time settings modifier key was NOT down
	
	static int was_charging = -1;
	if (was_charging==-1) was_charging = pwr.is_charging;

	uint32_t now = MY_GetTicks();
	if (was_charging || PAD_anyPressed() || last_input_at==0) last_input_at = now;
	
	#define CHARGE_DELAY 1000
	if (dirty || now-checked_charge_at>=CHARGE_DELAY) {
		int is_charging = pwr.is_charging;
		if (was_charging!=is_charging) {
			was_charging = is_charging;
			dirty = 1;
		}
		checked_charge_at = now;
	}
	int factor = 1;
	if (exists(PWR_SLEEP_PATH)){
		factor=20;
	}
	//if (PAD_justReleased(BTN_POWEROFF) || (power_pressed_at && now-power_pressed_at>=50)) {  //50= immediate shutdown, 1000 = shutdown after 1 sec or sleep on quick button press
	if (PAD_justReleased(BTN_POWEROFF) || PAD_justReleasedShort(BTN_POWEROFF) || (power_pressed_at && now-power_pressed_at>=(50*factor))) {
		if (before_sleep) {
			before_sleep();
		}
		PWR_powerOff();
	}
	
	if (PAD_justPressed(BTN_POWER)) {
		power_pressed_at = now;
	}
	
	if (now-last_input_at>=(pwr.sleep_delay*1000) && PWR_preventAutosleep()) last_input_at = now;
	
	if (
		((now-last_input_at>=(pwr.sleep_delay*1000)) && (pwr.sleep_delay>0)) || // autosleep //only if sleep_delay is not 0.
		(pwr.can_sleep && (PAD_justReleased(BTN_SLEEP) || PAD_justReleasedShort(BTN_SLEEP))) // manual sleep
	) {
		if (before_sleep) before_sleep();
		PWR_fauxSleep();
		PWR_isSleeping = 1;
		if (after_sleep) after_sleep();
		
		last_input_at = now = MY_GetTicks();
		power_pressed_at = 0;
		dirty = 1;
	}
	
	int was_dirty = dirty; // dirty list (not including settings/battery)
	
	// TODO: only delay hiding setting changes if that setting didn't require a modifier button be held, otherwise release as soon as modifier is released
	
	int delay_settings = BTN_MOD_BRIGHTNESS==BTN_MENU; // when both volume and brighness require a modifier hide settings as soon as it is released
	#define SETTING_DELAY 500
	if (show_setting && (now-setting_shown_at>=SETTING_DELAY || !delay_settings) && !PAD_isPressed(BTN_MOD_VOLUME) && !PAD_isPressed(BTN_MOD_BRIGHTNESS)) {
		show_setting = 0;
		dirty = 1;
	}
	
	if (!show_setting && !PAD_isPressed(BTN_MOD_VOLUME) && !PAD_isPressed(BTN_MOD_BRIGHTNESS)) {
		mod_unpressed_at = now; // this feels backwards but is correct
	}
	
	#define MOD_DELAY 250
	if (
		(
			(PAD_isPressed(BTN_MOD_VOLUME) || PAD_isPressed(BTN_MOD_BRIGHTNESS)) && 
			(!delay_settings || now-mod_unpressed_at>=MOD_DELAY)
		) || 
		((!BTN_MOD_VOLUME || !BTN_MOD_BRIGHTNESS) && (PAD_justRepeated(BTN_MOD_PLUS) || PAD_justRepeated(BTN_MOD_MINUS) || PAD_justPressed(BTN_MOD_PLUS) || PAD_justPressed(BTN_MOD_MINUS)) )	
	) {
		setting_shown_at = now;
		if (PAD_isPressed(BTN_MOD_BRIGHTNESS)) {
			show_setting = 1;
		}
		else {
			show_setting = 2;
		}
	}
	
	if (show_setting) dirty = 1; // shm is slow or keymon is catching input on the next frame
	if (_dirty) *_dirty = dirty;
	if (_show_setting) *_show_setting = show_setting;
}

// TODO: this isn't whether it can sleep but more if it should sleep in response to the sleep button
void PWR_disableSleep(void) {
	pwr.can_sleep = 0;
}
void PWR_enableSleep(void) {
	pwr.can_sleep = 1;
}

void PWR_disablePowerOff(void) {
	pwr.can_poweroff = 0;
}
void PWR_powerOff(void) {
	if (pwr.can_poweroff) {
		
		char* msg;
		if (HAS_POWER_BUTTON || HAS_POWEROFF_BUTTON) {
			msg = exists(AUTO_RESUME_PATH) ? "Quicksave created,\npowering off" : "Powering off";
		} else {
			msg = exists(AUTO_RESUME_PATH) ? "Quicksave created,\npower off now" : "Power off now";
		}
		
		// LOG_info("PWR_powerOff %s (%ix%i)\n", gfx.screen, gfx.screen->w, gfx.screen->h);
		
		// TODO: for some reason screen's dimensions end up being 0x0 in GFX_blitMessage...
		PLAT_clearVideo(NULL);
		GFX_blitMessage(font.large, msg, gfx.screen, NULL); //, NULL);
		PLAT_flip(NULL,1);
		usleep(100000);
		PLAT_powerOff();
	}
}

static void PWR_enterSleep(void) {
	
	// Entering Sleep Mode: Cleanly destroy the thread
//#if defined(USE_SDL2)
//	if (audioDeviceID > 0) {
//		SDL_PauseAudioDevice(audioDeviceID, 1); // Pause
//    	SDL_CloseAudioDevice(audioDeviceID);
//	}
//#else
//	SDL_PauseAudio(1);
//#endif
	if (GetHDMI()) {
		PLAT_clearVideo(gfx.screen);
		PLAT_flip(gfx.screen, 1);
	}
	else {
		SetRawVolume(MUTE_VOLUME_RAW);
		PLAT_enableBacklight(0);
	}
	SND_quit();
	PWR_setCPUSpeed(CPU_SPEED_SLEEP); //set the cpu clock to the minimun allowed
	system("killall -STOP keymon.elf");
	
	sync();
}
static void PWR_exitSleep(void) {
	PWR_setCPUSpeed(overclock); //restore previous cpu clock
	system("killall -CONT keymon.elf");
//	if (snd.initialized) {
//#if defined(USE_SDL2)
//		// Exiting Sleep Mode: Safely open whatever the current default device is
//		audioDeviceID = SDL_OpenAudioDevice(NULL, 0, &spec_in, &spec_out, 0);
//		if (audioDeviceID > 0) {
//			SDL_PauseAudioDevice(audioDeviceID, 0); // Resume
//		}
//#else
//		SDL_PauseAudio(0);
//#endif	
//	}
	SND_init(sample_rate_bak, frame_rate_bak);
	if (GetHDMI()) {
		// buh
	}
	else {
		PLAT_enableBacklight(1);
		SetBrightness(GetBrightness());
		SetVolume(GetVolume());
	}
	sync();
}

static void PWR_waitForWake(void) {
	uint32_t sleep_ticks = MY_GetTicks();
	uint32_t sleep_delay_ms = pwr.poweroff_delay*1000;
	while (!PAD_wake()) {
		usleep(200000);
		if ((sleep_delay_ms!=0) && pwr.can_poweroff && ((MY_GetTicks()-sleep_ticks)>=sleep_delay_ms)) { // increased to two minutes
			if (pwr.is_charging) {
				sleep_ticks += 60000; // check again in a minute
			} else {
				PWR_powerOff();
			}
		}
	}	
	return;
}
void PWR_fauxSleep(void) {
	GFX_clear(gfx.screen);
	PAD_reset();
	PWR_enterSleep();
	PWR_waitForWake();
	PWR_exitSleep();
	PAD_reset();
}

void PWR_disableAutosleep(void) {
	pwr.can_autosleep = 0;
}
void PWR_enableAutosleep(void) {
	pwr.can_autosleep = 1;
}
int PWR_preventAutosleep(void) {
	return pwr.is_charging || !pwr.can_autosleep;
}

// updated by PWR_updateBatteryStatus()
int PWR_isCharging(void) {
	return pwr.is_charging;
}
int PWR_getBattery(void) { // 10-100 in 10-20% fragments
	return pwr.charge;
}


//this is the replacement of SDL_SoftStretch
int scale_mat_nearest_lut_rgb565_neon_fast_xy_pitch(
    const uint16_t *src_ptr, int src_w, int src_h, int src_pitch,
    uint16_t *dst_ptr, int dst_w, int dst_h, int dst_pitch,
    int dst_x, int dst_y, int out_w, int out_h)
{
    uint64_t incx = ((uint64_t)src_w << 16) / out_w;
    uint64_t incy = ((uint64_t)src_h << 16) / out_h;

    int *x_lut = (int *)malloc(out_w * sizeof(int));
    if (!x_lut) return -1;

    uint64_t posx = incx / 2;
    for (int x = 0; x < out_w; x++) {
        x_lut[x] = (int)(posx >> 16);
        posx += incx;
    }

    uint64_t posy = incy / 2;
    for (int y = 0; y < out_h; y++) {
        int src_y = (int)(posy >> 16);
        const uint16_t *src_row = (const uint16_t *)((const uint8_t *)src_ptr + src_y * src_pitch);
        uint16_t *dst_row = (uint16_t *)((uint8_t *)dst_ptr + (dst_y + y) * dst_pitch) + dst_x;

        int x = 0;
        for (; x + 8 <= out_w; x += 8) {
            uint16_t tmp[8] __attribute__((aligned(16)));
            tmp[0] = src_row[x_lut[x + 0]];
            tmp[1] = src_row[x_lut[x + 1]];
            tmp[2] = src_row[x_lut[x + 2]];
            tmp[3] = src_row[x_lut[x + 3]];
            tmp[4] = src_row[x_lut[x + 4]];
            tmp[5] = src_row[x_lut[x + 5]];
            tmp[6] = src_row[x_lut[x + 6]];
            tmp[7] = src_row[x_lut[x + 7]];
            vst1q_u16(dst_row + x, vld1q_u16(tmp));
        }

        for (; x < out_w; x++) {
            dst_row[x] = src_row[x_lut[x]];
        }

        posy += incy;
    }

    free(x_lut);
    return 0;
}


//this is used during flip frame, it converts the RGB565 to ABGR8888 then it copy it to the destination buffer for a limited rect
//RG35XX where Red and Blue are swapped
void convert_rgb565_to_abgr8888_neon_rect(
    const uint16_t *src,
    uint32_t *dst,
    int src_width,
    int dst_pitch, // in pixels (not bytes)
    int start_x,
    int start_y,
    int rect_width,
    int rect_height
) {
    uint8x8_t alpha = vdup_n_u8(0xFF); // Costante alpha
    int8x8_t shift_r = vdup_n_s8(3);   // Shift per R e B (5 bit -> 8 bit)
    int8x8_t shift_g = vdup_n_s8(2);   // Shift per G (6 bit -> 8 bit)

    uint16x8_t r_mask = vdupq_n_u16(0xF800); // Maschera per R
    uint16x8_t g_mask = vdupq_n_u16(0x07E0); // Maschera per G
    uint16x8_t b_mask = vdupq_n_u16(0x001F); // Maschera per B

    #pragma omp parallel for
    for (int y = 0; y < rect_height; y++) {
        const uint16_t *line_src = src + (start_y + y) * src_width + start_x;
        uint32_t *line_dst = dst + (start_y + y) * dst_pitch + start_x;

        for (int x = 0; x < rect_width; x += 16) {
            uint16x8_t pixels1 = vld1q_u16(line_src + x);
            uint16x8_t pixels2 = vld1q_u16(line_src + x + 8);

            uint16x8_t r1 = vandq_u16(pixels1, r_mask);
            uint16x8_t g1 = vandq_u16(pixels1, g_mask);
            uint16x8_t b1 = vandq_u16(pixels1, b_mask);

            uint8x8_t r5_1 = vmovn_u16(vshrq_n_u16(r1, 11));
            uint8x8_t g6_1 = vmovn_u16(vshrq_n_u16(g1, 5));
            uint8x8_t b5_1 = vmovn_u16(b1);

            uint8x8_t r8_1 = vshl_u8(r5_1, shift_r);
            uint8x8_t g8_1 = vshl_u8(g6_1, shift_g);
            uint8x8_t b8_1 = vshl_u8(b5_1, shift_r);

            uint8x8x4_t abgr1 = {r8_1, g8_1, b8_1, alpha};

            uint16x8_t r2 = vandq_u16(pixels2, r_mask);
            uint16x8_t g2 = vandq_u16(pixels2, g_mask);
            uint16x8_t b2 = vandq_u16(pixels2, b_mask);

            uint8x8_t r5_2 = vmovn_u16(vshrq_n_u16(r2, 11));
            uint8x8_t g6_2 = vmovn_u16(vshrq_n_u16(g2, 5));
            uint8x8_t b5_2 = vmovn_u16(b2);

            uint8x8_t r8_2 = vshl_u8(r5_2, shift_r);
            uint8x8_t g8_2 = vshl_u8(g6_2, shift_g);
            uint8x8_t b8_2 = vshl_u8(b5_2, shift_r);

            uint8x8x4_t abgr2 = {r8_2, g8_2, b8_2, alpha};

            vst4_u8((uint8_t *)(line_dst + x), abgr1);
            vst4_u8((uint8_t *)(line_dst + x + 8), abgr2);
        }
    }
}

//this is used during flip frame, it converts the RGB565 to ABGR8888 then it copy it to the destination buffer for a limited rect
void convert_rgb565_to_argb8888_neon_rect(
    const uint16_t *src,
    uint32_t *dst,
    int src_width,
    int dst_pitch, // in pixels (not bytes)
    int start_x,
    int start_y,
    int rect_width,
    int rect_height
) {
    uint8x8_t alpha = vdup_n_u8(0xFF); // Costante alpha
    int8x8_t shift_r = vdup_n_s8(3);   // Shift per R e B (5 bit -> 8 bit)
    int8x8_t shift_g = vdup_n_s8(2);   // Shift per G (6 bit -> 8 bit)

    uint16x8_t r_mask = vdupq_n_u16(0xF800); // Maschera per R
    uint16x8_t g_mask = vdupq_n_u16(0x07E0); // Maschera per G
    uint16x8_t b_mask = vdupq_n_u16(0x001F); // Maschera per B

    #pragma omp parallel for
    for (int y = 0; y < rect_height; y++) {
        const uint16_t *line_src = src + (start_y + y) * src_width + start_x;
        uint32_t *line_dst = dst + (start_y + y) * dst_pitch + start_x;

        for (int x = 0; x < rect_width; x += 16) {
            uint16x8_t pixels1 = vld1q_u16(line_src + x);
            uint16x8_t pixels2 = vld1q_u16(line_src + x + 8);

            uint16x8_t r1 = vandq_u16(pixels1, r_mask);
            uint16x8_t g1 = vandq_u16(pixels1, g_mask);
            uint16x8_t b1 = vandq_u16(pixels1, b_mask);

            uint8x8_t r5_1 = vmovn_u16(vshrq_n_u16(r1, 11));
            uint8x8_t g6_1 = vmovn_u16(vshrq_n_u16(g1, 5));
            uint8x8_t b5_1 = vmovn_u16(b1);

            uint8x8_t r8_1 = vshl_u8(r5_1, shift_r);
            uint8x8_t g8_1 = vshl_u8(g6_1, shift_g);
            uint8x8_t b8_1 = vshl_u8(b5_1, shift_r);

            uint8x8x4_t abgr1 = {b8_1, g8_1, r8_1, alpha};

            uint16x8_t r2 = vandq_u16(pixels2, r_mask);
            uint16x8_t g2 = vandq_u16(pixels2, g_mask);
            uint16x8_t b2 = vandq_u16(pixels2, b_mask);

            uint8x8_t r5_2 = vmovn_u16(vshrq_n_u16(r2, 11));
            uint8x8_t g6_2 = vmovn_u16(vshrq_n_u16(g2, 5));
            uint8x8_t b5_2 = vmovn_u16(b2);

            uint8x8_t r8_2 = vshl_u8(r5_2, shift_r);
            uint8x8_t g8_2 = vshl_u8(g6_2, shift_g);
            uint8x8_t b8_2 = vshl_u8(b5_2, shift_r);

            uint8x8x4_t abgr2 = {b8_2, g8_2, r8_2, alpha};

            vst4_u8((uint8_t *)(line_dst + x), abgr1);
            vst4_u8((uint8_t *)(line_dst + x + 8), abgr2);
        }
    }
}



void convert_argb1555_to_rgb565_neon(
    int width, int height,
    uint16_t *dst, int dst_stride_pixels,
    const uint16_t *src, int src_stride_pixels)
{
    for (int y = 0; y < height; ++y) {
        const uint16_t *src_row = src + y * src_stride_pixels;
        uint16_t *dst_row = dst + y * dst_stride_pixels;
        int x = 0;
        for (; x + 8 <= width; x += 8) {
            uint16x8_t vsrc = vld1q_u16(src_row + x);

            uint16x8_t r = vandq_u16(vshrq_n_u16(vsrc, 10), vdupq_n_u16(0x1F));
            uint16x8_t g = vandq_u16(vshrq_n_u16(vsrc, 5), vdupq_n_u16(0x1F));
            uint16x8_t b = vandq_u16(vsrc, vdupq_n_u16(0x1F));

            // Estendi il verde da 5 a 6 bit
            uint16x8_t g6 = vorrq_u16(vshlq_n_u16(g, 1), vshrq_n_u16(g, 4));

            uint16x8_t rgb = vorrq_u16(
                vorrq_u16(vshlq_n_u16(r, 11), vshlq_n_u16(g6, 5)),
                b
            );

            vst1q_u16(dst_row + x, rgb);
        }
        // pixel rimanenti
        for (; x < width; ++x) {
            uint16_t px = src_row[x];
            uint16_t r = (px >> 10) & 0x1F;
            uint16_t g = (px >> 5) & 0x1F;
            uint16_t b = px & 0x1F;
            uint16_t g6 = (g << 1) | (g >> 4);
            dst_row[x] = (r << 11) | (g6 << 5) | b;
        }
    }
}

int FlipRotate000_16_(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {

	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint16_t *dsttmp;
	uint16_t *srctmp;
	//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint16_t *)fbmmap + y * linewidth;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);
			*((uint16_t *)dsttmp + x ) = (uint16_t)pixel;
		}
	}	
	return 0;	
}


int FlipRotate270(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {	
	//this is actually a 90deg rotation

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint32_t *dsttmp;
	uint16_t *srctmp;
		//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint32_t *)fbmmap + y + widthminus_1 * linewidth;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			int tmp1 = x * linewidth;
			uint16_t pixel = *((uint16_t *)srctmp + x);
			uint32_t r = (pixel & 0xF800) << 8;
			uint32_t g = (pixel & 0x7E0) << 5;
			uint32_t ba = 0xFF000000 | (pixel & 0x1F) << 3;
			*((uint32_t *)dsttmp - tmp1) = (uint32_t)( r | g | ba);
		}
	}
	return 0;	
}

int FlipRotate270_16(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {	
	//this is actually a 90deg rotation

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint16_t *dsttmp;
	uint16_t *srctmp;
		//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint16_t *)fbmmap + y + widthminus_1 * linewidth;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			int tmp1 = x * linewidth;
			uint16_t pixel = *((uint16_t *)srctmp + x);
			*((uint16_t *)dsttmp - tmp1) = (uint16_t)(pixel);
		}
	}
	return 0;	
}


int FlipRotate180(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {
	//this is actually a 180deg rotation
	
	//copy a surface to the screen and flip it
	//it must be the same resolution, the bpp16 is then converted to 32bpp
	//fprintf(stdout,"Buffer has %d bpp\n", buffer->format->BitsPerPixel);fflush(stdout);

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint32_t *dsttmp;
	uint16_t *srctmp;
	//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint32_t *)fbmmap + (heightminus_1 - y) * linewidth + widthminus_1;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);
			uint32_t r = (pixel & 0xF800) << 8;
			uint32_t g = (pixel & 0x7E0) << 5;
			uint32_t ba = 0xFF000000 | (pixel & 0x1F) << 3;
			*((uint32_t *)dsttmp - x) = (uint32_t)( r | g | ba);
		}
	}
	return 0;	
}

int FlipRotate180_16(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {
	//this is actually a 180deg rotation
	
	//copy a surface to the screen and flip it
	//it must be the same resolution, the bpp16 is then converted to 32bpp
	//fprintf(stdout,"Buffer has %d bpp\n", buffer->format->BitsPerPixel);fflush(stdout);

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint16_t *dsttmp;
	uint16_t *srctmp;
	//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint16_t *)fbmmap + (heightminus_1 - y) * linewidth + widthminus_1;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);

			*((uint16_t *)dsttmp - x) = (uint16_t)( pixel);
		}
	}
	return 0;	
}

int FlipRotate090(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {
	//this is actually a 270deg rotation

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint32_t *dsttmp;
	uint16_t *srctmp;
		//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint32_t *)fbmmap + heightminus_1 - y;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);
			uint32_t r = (pixel & 0xF800) << 8;
			uint32_t g = (pixel & 0x7E0) << 5;
			uint32_t ba = 0xFF000000 | (pixel & 0x1F) << 3;
			*((uint32_t *)dsttmp + x  * linewidth) = (uint32_t)( r | g | ba);
		}
	}	
	return 0;	
}

int FlipRotate090_16(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {
	//this is actually a 270deg rotation

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint16_t *dsttmp;
	uint16_t *srctmp;
		//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint16_t *)fbmmap + heightminus_1 - y;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);
			*((uint16_t *)dsttmp + x  * linewidth) = (uint16_t)( pixel);
		}
	}	
	return 0;	
}

//rotating RGB565 to ABGR8888

int FlipRotate000bgr(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {
	//this is actually a no rotation conversion.
	
	//copy a surface to the screen and flip it
	//it must be the same resolution, the bpp16 is then converted to 32bpp
	//fprintf(stdout,"Buffer has %d bpp\n", buffer->format->BitsPerPixel);fflush(stdout);

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint32_t *dsttmp;
	uint16_t *srctmp;
	//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint32_t *)fbmmap + y * linewidth;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);
			uint32_t r = (pixel & 0xF800) >> 8;
			uint32_t g = (pixel & 0x7E0) << 5;
			uint32_t ba = 0xFF000000 | (pixel & 0x1F) << 19;
			*((uint32_t *)dsttmp + x ) = (uint32_t)( r | g | ba);
		}
	}	
	return 0;	
}

int FlipRotate270bgr(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {	
	//this is actually a 90deg rotation

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint32_t *dsttmp;
	uint16_t *srctmp;
		//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint32_t *)fbmmap + y + widthminus_1 * linewidth;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			int tmp1 = x * linewidth;
			uint16_t pixel = *((uint16_t *)srctmp + x);
			uint32_t r = (pixel & 0xF800) >> 8;
			uint32_t g = (pixel & 0x7E0) << 5;
			uint32_t ba = 0xFF000000 | (pixel & 0x1F) << 19;
			*((uint32_t *)dsttmp - tmp1) = (uint32_t)( r | g | ba);
		}
	}
	return 0;	
}

int FlipRotate180bgr(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {
	//this is actually a 180deg rotation
	
	//copy a surface to the screen and flip it
	//it must be the same resolution, the bpp16 is then converted to 32bpp
	//fprintf(stdout,"Buffer has %d bpp\n", buffer->format->BitsPerPixel);fflush(stdout);

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint32_t *dsttmp;
	uint16_t *srctmp;
	//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint32_t *)fbmmap + (heightminus_1 - y) * linewidth + widthminus_1;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);
			uint32_t r = (pixel & 0xF800) >> 8;
			uint32_t g = (pixel & 0x7E0) << 5;
			uint32_t ba = 0xFF000000 | (pixel & 0x1F) << 19;
			*((uint32_t *)dsttmp - x) = (uint32_t)( r | g | ba);
		}
	}
	return 0;	
}

int FlipRotate090bgr(SDL_Surface *buffer, void * fbmmap, int linewidth, SDL_Rect targetarea) {
	//this is actually a 270deg rotation

	//the alpha channel must be set to 0xff
	int thispitch = buffer->pitch/buffer->format->BytesPerPixel;
	int x, y, widthminus_1, heightminus_1;
	widthminus_1 = buffer->w - 1;
	heightminus_1 = buffer->h - 1;
	uint32_t *dsttmp;
	uint16_t *srctmp;
		//ok start conversion assuming it is RGB565		
	for (y = targetarea.y; y < (targetarea.y + targetarea.h) ; y++) {
		dsttmp = (uint32_t *)fbmmap + heightminus_1 - y;
		srctmp = (uint16_t *)buffer->pixels + y * thispitch;
		for (x = targetarea.x; x < (targetarea.x + targetarea.w); x++) {
			uint16_t pixel = *((uint16_t *)srctmp + x);
			uint32_t r = (pixel & 0xF800) >> 8;
			uint32_t g = (pixel & 0x7E0) << 5;
			uint32_t ba = 0xFF000000 | (pixel & 0x1F) << 19;
			*((uint32_t *)dsttmp + x  * linewidth) = (uint32_t)( r | g | ba);
		}
	}	
	return 0;	
}

void rotateIMGScalar(void *src, void*dst, int rotation, int srcw, int srch, int srcp) {
	int x, y, thispitch, width_minus_1, height_minus_1;
	thispitch = srcp / 2;
	width_minus_1 = srcw - 1;
	height_minus_1 = srch - 1;
	uint16_t *dsttmp, *srctmp;
	if (rotation == 0) {	
//		gettimeofday(&now2,NULL);	
		for (y = 0; y < srch; y++) {
			dsttmp = (uint16_t *)dst + y * srcw;
			srctmp = (uint16_t *)src + y * thispitch;
			for (x = 0; x <  srcw; x++) {	
				*((uint16_t *)dsttmp + x) = *((uint16_t *)srctmp + x );
			}
		}
	} else
	if (rotation == 1) {
	//	gettimeofday(&now2,NULL);
		for (y = 0; y < srch; y++) {
			dsttmp = (uint16_t *)dst + y;
			srctmp = (uint16_t *)src + y * thispitch;
			for (x = 0; x < srcw; x++) {
				*((uint16_t *)dsttmp + (width_minus_1 - x) *  srch) = *((uint16_t *)srctmp + x);
			}
		}
	}
	else
	if (rotation == 2) {
	//	gettimeofday(&now2,NULL);		
		for (y = 0; y < srch; y++) {
			dsttmp = (uint16_t *)dst +(height_minus_1 - y) * srcw + width_minus_1;
			srctmp = (uint16_t *)src + y * thispitch;
			for (x = 0; x < srcw; x++) {
				*((uint16_t *)dsttmp - x) = *((uint16_t *)srctmp + x);
			}
		}	
	} else
	if (rotation == 3) {
	//	gettimeofday(&now2,NULL);
		dsttmp = (uint16_t *)dst + height_minus_1 - y;
		srctmp = (uint16_t *)src + y * thispitch;
		for (x = 0; x < srcw; x++) {
			*((uint16_t *)dsttmp  + x  *  srch) = *((uint16_t *)srctmp + x );
		}
	}
}

static inline void rotate270Block_NEON(
    uint16_t *src, uint16_t *dst,
    int srcw, int srch, int src_pitch,
    int dstw, int tx, int ty, int bw, int bh)
{
    uint16_t tmp[8];
    for (int y = 0; y < bh; y++) {
        int ys = ty + y;
        uint16_t *src_row = src + ys * src_pitch + tx;
        // xd segue semplicemente ys
        int xd = ys;

        for (int x = 0; x < bw; x += 8) {
            int n = (x + 8 <= bw) ? 8 : (bw - x);
            uint16x8_t v = vld1q_u16(src_row + x);
            vst1q_u16(tmp, v);

            for (int i = 0; i < n; i++) {
                // yd è invertito rispetto a xs
                int yd = (srcw - 1) - (tx + x + i);
                dst[yd * dstw + xd] = tmp[i];
            }
        }
    }
}

static inline void rotate180Block_NEON(
    uint16_t *src, uint16_t *dst,
    int srcw, int srch, int src_pitch,
    int tx, int ty, int bw, int bh)
{
    for (int y = 0; y < bh; y++) {
        int ys = ty + y;
        uint16_t *src_row = src + ys * src_pitch + tx;
        
        // La riga di destinazione è simmetrica rispetto all'asse Y
        int yd = (srch - 1) - ys;
        uint16_t *dst_row = dst + yd * src_pitch;

        for (int x = 0; x < bw; x += 8) {
            int n = (x + 8 <= bw) ? 8 : (bw - x);
            
            if (n == 8) {
                // Carichiamo 8 pixel (128 bit)
                uint16x8_t v = vld1q_u16(src_row + x);
                
                // Invertiamo l'ordine dei pixel a blocchi di 64 bit
                // Esempio: [0,1,2,3 | 4,5,6,7] -> [3,2,1,0 | 7,6,5,4]
                uint16x8_t rev = vrev64q_u16(v);
                
                // Scambiamo la parte alta con la parte bassa per finire l'inversione
                // [3,2,1,0 | 7,6,5,4] -> [7,6,5,4,3,2,1,0]
                uint16x4_t low = vget_low_u16(rev);
                uint16x4_t high = vget_high_u16(rev);
                uint16x8_t final_v = vcombine_u16(high, low);

                // Calcoliamo la posizione di destinazione (specchiata in X)
                // Se src_row+x è l'inizio del blocco, la fine del blocco in dst 
                // è (srcw - 1) - (tx + x) - 7
                int xd_end = (srcw - 1) - (tx + x) - 7;
                vst1q_u16(dst_row + xd_end, final_v);
            } else {
                // Gestione residui (se il blocco non è multiplo di 8)
                for (int i = 0; i < n; i++) {
                    int xd = (srcw - 1) - (tx + x + i);
                    dst_row[xd] = src_row[x + i];
                }
            }
        }
    }
}

static inline void rotate090Block_NEON(
    uint16_t *src, uint16_t *dst,
    int srcw, int srch,
    int src_pitch,
    int dstw,
    int tx, int ty,
    int bw, int bh)
{
    uint16_t tmp[8];

    for (int y = 0; y < bh; y++) {
        int ys = ty + y;
        uint16_t *src_row = src + ys * src_pitch + tx;
        int xd = (srch - 1) - ys;

        for (int x = 0; x < bw; x += 8) {
            int n = (x + 8 <= bw) ? 8 : (bw - x);

            uint16x8_t v = vld1q_u16(src_row + x);
            vst1q_u16(tmp, v);

            for (int i = 0; i < n; i++) {
                int yd = tx + x + i;
                dst[yd * dstw + xd] = tmp[i];
            }
        }
    }
}

static inline void rotate000Block_NEON(
    uint16_t *src, uint16_t *dst,
    int src_pitch, // Aggiunto dst_pitch per sicurezza
    int tx, int ty, 
    int bw, int bh)
{
     for (int y = 0; y < bh; y++) {
        int ys = ty + y;
        uint16_t *src_row = src + ys * src_pitch + tx;
        uint16_t *dst_row = dst + ys * src_pitch + tx;

        for (int x = 0; x < bw; x += 8) {
            int n = (x + 8 <= bw) ? 8 : (bw - x);
            
            if (n == 8) {
                // Copia diretta di 8 pixel (128 bit) via registri
                uint16x8_t v = vld1q_u16(src_row + x);
                vst1q_u16(dst_row + x, v);
            } else {
                // Gestione bordi
                for (int i = 0; i < n; i++) {
                    dst_row[x + i] = src_row[x + i];
                }
            }
        }
    } 
}

void rotateIMG(void *src, void *dst, int rotation, int srcw, int srch, int srcp )
{
    uint16_t *src16 = (uint16_t *)src;
    uint16_t *dst16 = (uint16_t *)dst;
    int src_pitch = srcp / 2;
    const int TILE = 16;
	

    for (int ty = 0; ty < srch; ty += TILE) {
        for (int tx = 0; tx < srcw; tx += TILE) {
            int bw = (tx + TILE <= srcw) ? TILE : (srcw - tx);
            int bh = (ty + TILE <= srch) ? TILE : (srch - ty);

            if (rotation == 3) {
                rotate090Block_NEON(src16, dst16, srcw, srch, src_pitch, srch, tx, ty, bw, bh);
            } else if (rotation == 2) {
                rotate180Block_NEON(src16, dst16, srcw, srch, src_pitch, tx, ty, bw, bh);
            } else if (rotation == 1) {
                rotate270Block_NEON(src16, dst16, srcw, srch, src_pitch, srch, tx, ty, bw, bh);
            } else if (rotation == 0) {
				rotate000Block_NEON(src16, dst16, src_pitch, tx, ty, bw, bh);
			}
        }
    }
}


static inline void copyRow_NEON(uint16_t *src, uint16_t *dst, int width) {
    int x = 0;
    
    // Unrolling: processiamo 32 pixel (64 bytes) per iterazione
    // Questo satura meglio la banda passante della memoria
    for (; x <= width - 32; x += 32) {
        uint16x8_t v1 = vld1q_u16(src + x);
        uint16x8_t v2 = vld1q_u16(src + x + 8);
        uint16x8_t v3 = vld1q_u16(src + x + 16);
        uint16x8_t v4 = vld1q_u16(src + x + 24);
        
        vst1q_u16(dst + x, v1);
        vst1q_u16(dst + x + 8, v2);
        vst1q_u16(dst + x + 16, v3);
        vst1q_u16(dst + x + 24, v4);
    }

    // Gestione rimanenti a blocchi di 8
    for (; x <= width - 8; x += 8) {
        vst1q_u16(dst + x, vld1q_u16(src + x));
    }

    // Residuo finale scalare
    for (; x < width; x++) {
        dst[x] = src[x];
    }
}

int FlipRotate000_16(SDL_Surface *buffer, void *fbmmap, int linewidth, SDL_Rect targetarea) {
    int src_pitch = buffer->pitch / 2;
    uint16_t *src_pixels = (uint16_t *)buffer->pixels;
    uint16_t *dst_pixels = (uint16_t *)fbmmap;

    for (int y = 0; y < targetarea.h; y++) {
        // Calcoliamo i puntatori all'inizio della riga una sola volta
        uint16_t *src_row = src_pixels + (targetarea.y + y) * src_pitch + targetarea.x;
        uint16_t *dst_row = dst_pixels + (targetarea.y + y) * linewidth + targetarea.x;
        
        copyRow_NEON(src_row, dst_row, targetarea.w);
    }
}

/*

FlipRotate180_16 in neon actually useless, ok it is faster than scalar but who cares, it is used only during menu blitting.

static inline void copyRow180_Optimized_NEON(uint16_t *src_row_start, uint16_t *dst_row_start, int width) {
    // Puntiamo alla FINE della riga sorgente per leggere all'indietro
    // Sottraiamo 8 perché carichiamo blocchi da 8 pixel
    int x_src = width - 8;
    int x_dst = 0;

    for (; x_src >= 0; x_src -= 8, x_dst += 8) {
        // Carichiamo 8 pixel dalla sorgente
        uint16x8_t v = vld1q_u16(src_row_start + x_src);
        
        // Invertiamo completamente l'ordine dei pixel nel registro
        uint16x8_t v_rev = vrev64q_u16(v); 
        uint16x8_t v_final = vcombine_u16(vget_high_u16(v_rev), vget_low_u16(v_rev));
        
        // SCRITTURA IN AVANTI: Molto più veloce per il bus di memoria
        vst1q_u16(dst_row_start + x_dst, v_final);
    }

    // Gestione residuo (se width non è multiplo di 8)
    // Lo facciamo all'inizio della riga (quello che è rimasto fuori dal loop decrescente)
    int remaining = width % 8;
    if (remaining > 0) {
        // Riposizioniamo x_src per puntare ai pixel iniziali rimasti
        x_src += 7; 
        for (int i = 0; i < remaining; i++) {
            dst_row_start[x_dst + i] = src_row_start[remaining - 1 - i];
        }
    }
}

int FlipRotate180_16(SDL_Surface *buffer, void *fbmmap, int linewidth, SDL_Rect targetarea) {
    int src_pitch = buffer->pitch / 2;
    uint16_t *src_base = (uint16_t *)buffer->pixels;
    uint16_t *dst_base = (uint16_t *)fbmmap;

    int h_minus_1 = buffer->h - 1;
    int w_minus_1 = buffer->w - 1;

    for (int y = 0; y < targetarea.h; y++) {
        int src_y = targetarea.y + y;
        int dst_y = h_minus_1 - src_y; // Inversione asse Y

        // Riga sorgente: leggiamo dalla posizione targetarea.x
        uint16_t *src_ptr = src_base + (src_y * src_pitch) + targetarea.x;
        
        // Riga destinazione: scriviamo partendo dalla posizione specchiata
        // Se targetarea.x è 0 e w è 640, iniziamo a scrivere da 0 (ma i pixel sono invertiti)
        int dst_x_start = w_minus_1 - (targetarea.x + targetarea.w - 1);
        uint16_t *dst_ptr = dst_base + (dst_y * linewidth) + dst_x_start;

        copyRow180_Optimized_NEON(src_ptr, dst_ptr, targetarea.w);
    }
    return 0;
}
*/


static inline void copyRow_565_to_8888_NEON(uint16_t *src, uint32_t *dst, int width) {
    int x = 0;
    
    // Alpha channel costante (0xFF) per tutti gli 8 pixel
    uint8x8_t v_alpha = vdup_n_u8(0xFF);

    for (; x <= width - 8; x += 8) {
        // 1. Carichiamo 8 pixel RGB565 (128 bit totali)
        uint16x8_t v_565 = vld1q_u16(src + x);

        // 2. Estrazione componenti tramite bitwise and e shift
        // Rosso: (pixel >> 11) & 0x1F  -> poi shift a 8 bit (<< 3)
        uint8x8_t r = vmovn_u16(vshrq_n_u16(v_565, 11)); // (pixel >> 11) & 0x1F: isola il rosso prima di stringere
        r = vshl_n_u8(r, 3);                 // Porta a 8 bit (5 bit + 3)

        // Verde: (pixel >> 5) & 0x3F   -> poi shift a 8 bit (<< 2)
        uint16x8_t v_g = vshrq_n_u16(v_565, 5);
        uint8x8_t g = vmovn_u16(v_g);        // Stringi a 8 bit
        g = vshl_n_u8(g, 2);                 // Porta a 8 bit (6 bit + 2)

        // Blu: pixel & 0x1F            -> poi shift a 8 bit (<< 3)
        uint8x8_t b = vmovn_u16(v_565);      // Prendi i bit bassi
        b = vshl_n_u8(b, 3);                 // Porta a 8 bit (5 bit + 3)

        // 3. Interleaving (impacchettamento): ARGB o ABGR? 
        // Solitamente ARGB8888 in memoria Little Endian è BGRA (B, G, R, A)
        uint8x8x4_t v_argb;
        v_argb.val[0] = b;       // Blue
        v_argb.val[1] = g;       // Green
        v_argb.val[2] = r;       // Red
        v_argb.val[3] = v_alpha; // Alpha

        // Scrittura di 8 pixel a 32-bit (32 byte totali)
        vst4_u8((uint8_t *)(dst + x), v_argb);
    }

    // Residuo scalare
    for (; x < width; x++) {
        uint16_t p = src[x];
        uint8_t r = ((p >> 11) & 0x1F) << 3;
        uint8_t g = ((p >> 5) & 0x3F) << 2;
        uint8_t b = (p & 0x1F) << 3;
        dst[x] = (0xFF << 24) | (r << 16) | (g << 8) | b;
    }
}

int FlipRotate000(SDL_Surface *buffer, void *fbmmap, int linewidth, SDL_Rect targetarea) {
    int src_pitch = buffer->pitch / 2;
    uint16_t *src_pixels = (uint16_t *)buffer->pixels;
    uint32_t *dst_pixels = (uint32_t *)fbmmap; // Destinazione a 32 bit

    for (int y = 0; y < targetarea.h; y++) {
        uint16_t *src_row = src_pixels + (targetarea.y + y) * src_pitch + targetarea.x;
        // linewidth qui deve essere inteso come "pixel per riga" del buffer di destinazione
        uint32_t *dst_row = dst_pixels + (targetarea.y + y) * linewidth + targetarea.x;
        
        copyRow_565_to_8888_NEON(src_row, dst_row, targetarea.w);
    }
    return 0;
}



/**
 * Converts RGB565 (16bpp) to XRGB8888 (32bpp) using NEON.
 * 
 * @param width       Width in PIXELS
 * @param height      Height in PIXELS
 * @param dst         Pointer to destination (uint32_t - XRGB8888)
 * @param dst_pitch   Destination pitch in PIXELS
 * @param src         Pointer to source (uint16_t - RGB565)
 * @param src_pitch   Source pitch in PIXELS
 */

void neon_convert_565_to_8888_abgr(int width, int height, 
                              uint32_t *dst, int dst_pitch, 
                              const uint16_t *src, int src_pitch) 
{
    for (int y = 0; y < height; y++) {
        const uint16_t *s = src + (y * src_pitch);
        uint32_t *d = dst + (y * dst_pitch);
        
        int x = 0;
        for (; x <= width - 8; x += 8) {
            uint16x8_t rgb565 = vld1q_u16(s + x);

            // Estrazione canali (5-6-5)
            uint16x8_t r5 = vshrq_n_u16(rgb565, 11);
            uint16x8_t g6 = vshrq_n_u16(vshlq_n_u16(rgb565, 5), 10);
            uint16x8_t b5 = vshrq_n_u16(vshlq_n_u16(rgb565, 11), 11);

            // Espansione a 8 bit (Replicazione bit per coprire 0-255)
            // Rosso (5 bit): (r << 3) | (r >> 2)
            uint8x8_t r8 = vorr_u8(vmovn_u16(vshlq_n_u16(r5, 3)), vmovn_u16(vshrq_n_u16(r5, 2)));
            // Verde (6 bit): (g << 2) | (g >> 4)
            uint8x8_t g8 = vorr_u8(vmovn_u16(vshlq_n_u16(g6, 2)), vmovn_u16(vshrq_n_u16(g6, 4)));
            // Blu (5 bit): (b << 3) | (b >> 2)
            uint8x8_t b8 = vorr_u8(vmovn_u16(vshlq_n_u16(b5, 3)), vmovn_u16(vshrq_n_u16(b5, 2)));
            
            uint8x8_t a8 = vdup_n_u8(0xFF);

            // Interleave in formato [B, G, R, X] (Little Endian XRGB)
            uint8x8x4_t xrgb;
            xrgb.val[0] = r8;
            xrgb.val[1] = g8;
            xrgb.val[2] = b8;
            xrgb.val[3] = a8;

            vst4_u8((uint8_t *)(d + x), xrgb);
        }

        // Tail handling
        for (; x < width; x++) {
            uint16_t p = s[x];
            uint32_t r = (p >> 11) & 0x1F;
            uint32_t g = (p >> 5) & 0x3F;
            uint32_t b = p & 0x1F;
            r = (r << 3) | (r >> 2);
            g = (g << 2) | (g >> 4);
            b = (b << 3) | (b >> 2);
            d[x] = 0xFF000000 | (b << 16) | (g << 8) | r;
        }
    }
}



/**
 * Converts RGB565 (16bpp) to XRGB8888 (32bpp) using NEON.
 * 
 * @param width       Width in PIXELS
 * @param height      Height in PIXELS
 * @param dst         Pointer to destination (uint32_t - XRGB8888)
 * @param dst_pitch   Destination pitch in PIXELS
 * @param src         Pointer to source (uint16_t - RGB565)
 * @param src_pitch   Source pitch in PIXELS
 */

void neon_convert_565_to_8888(int width, int height, 
                              uint32_t *dst, int dst_pitch, 
                              const uint16_t *src, int src_pitch) 
{
    for (int y = 0; y < height; y++) {
        const uint16_t *s = src + (y * src_pitch);
        uint32_t *d = dst + (y * dst_pitch);
        
        int x = 0;
        for (; x <= width - 8; x += 8) {
            uint16x8_t rgb565 = vld1q_u16(s + x);

            // Estrazione canali (5-6-5)
            uint16x8_t r5 = vshrq_n_u16(rgb565, 11);
            uint16x8_t g6 = vshrq_n_u16(vshlq_n_u16(rgb565, 5), 10);
            uint16x8_t b5 = vshrq_n_u16(vshlq_n_u16(rgb565, 11), 11);

            // Espansione a 8 bit (Replicazione bit per coprire 0-255)
            // Rosso (5 bit): (r << 3) | (r >> 2)
            uint8x8_t r8 = vorr_u8(vmovn_u16(vshlq_n_u16(r5, 3)), vmovn_u16(vshrq_n_u16(r5, 2)));
            // Verde (6 bit): (g << 2) | (g >> 4)
            uint8x8_t g8 = vorr_u8(vmovn_u16(vshlq_n_u16(g6, 2)), vmovn_u16(vshrq_n_u16(g6, 4)));
            // Blu (5 bit): (b << 3) | (b >> 2)
            uint8x8_t b8 = vorr_u8(vmovn_u16(vshlq_n_u16(b5, 3)), vmovn_u16(vshrq_n_u16(b5, 2)));
            
            uint8x8_t a8 = vdup_n_u8(0xFF);

            // Interleave in formato [B, G, R, X] (Little Endian XRGB)
            uint8x8x4_t xrgb;
            xrgb.val[0] = b8;
            xrgb.val[1] = g8;
            xrgb.val[2] = r8;
            xrgb.val[3] = a8;

            vst4_u8((uint8_t *)(d + x), xrgb);
        }

        // Tail handling
        for (; x < width; x++) {
            uint16_t p = s[x];
            uint32_t r = (p >> 11) & 0x1F;
            uint32_t g = (p >> 5) & 0x3F;
            uint32_t b = p & 0x1F;
            r = (r << 3) | (r >> 2);
            g = (g << 2) | (g >> 4);
            b = (b << 3) | (b >> 2);
            d[x] = 0xFF000000 | (r << 16) | (g << 8) | b;
        }
    }
}


/**
 * Sostituto di pixman_composite_src_0565_0565_asm_neon
 * Copia un'area RGB565 da sorgente a destinazione usando NEON.
 * 
 * @param width       Larghezza in PIXEL
 * @param height      Altezza in PIXEL
 * @param dst         Puntatore alla destinazione (RGB565)
 * @param dst_pitch   Pitch di destinazione in PIXEL (non byte)
 * @param src         Puntatore alla sorgente (RGB565)
 * @param src_pitch   Pitch di sorgente in PIXEL (non byte)
 */
void neon_copy_rgb565(int width, int height, 
                      uint16_t *dst, int dst_pitch, 
                      const uint16_t *src, int src_pitch) 
{
    for (int y = 0; y < height; y++) {
        const uint16_t *s = src + (y * src_pitch);
        uint16_t *d = dst + (y * dst_pitch);
        
        int x = 0;
        // Processiamo 16 pixel alla volta (32 byte -> due registri Q da 128 bit)
        for (; x <= width - 16; x += 16) {
            // Carica 16 pixel (uint16x8_t x 2)
            uint16x8_t pixels_low = vld1q_u16(s + x);
            uint16x8_t pixels_high = vld1q_u16(s + x + 8);
            
            // Salva 16 pixel nella destinazione
            vst1q_u16(d + x, pixels_low);
            vst1q_u16(d + x + 8, pixels_high);
        }
        
        // Gestione dei pixel rimanenti (Tail) se width non è multiplo di 16
        for (; x < width; x++) {
            d[x] = s[x];
        }
    }
}

void neon_copy_argb8888(int width, int height, 
                        uint32_t *dst, int dst_pitch, 
                        const uint32_t *src, int src_pitch) 
{
    // Trasformiamo i pitch da byte a elementi uint32_t per l'aritmetica dei puntatori
    src_pitch /= 4;
    dst_pitch /= 4;

    for (int y = 0; y < height; y++) {
        const uint32_t *s = src + (y * src_pitch);
        uint32_t *d = dst + (y * dst_pitch);
        
        int x = 0;
        // Processiamo 16 pixel alla volta (16 pixel * 4 byte = 64 byte totali per ciclo)
        // Usiamo 4 registri Q da 128 bit in parallelo per saturare il bus di memoria
        for (; x <= width - 16; x += 16) {
            uint32x4_t p0 = vld1q_u32(s + x + 0);
            uint32x4_t p1 = vld1q_u32(s + x + 4);
            uint32x4_t p2 = vld1q_u32(s + x + 8);
            uint32x4_t p3 = vld1q_u32(s + x + 12);
            
            vst1q_u32(d + x + 0, p0);
            vst1q_u32(d + x + 4, p1);
            vst1q_u32(d + x + 8, p2);
            vst1q_u32(d + x + 12, p3);
        }
        
        // Gestione dei pixel rimanenti (Tail) se la larghezza non è multiplo di 16
        for (; x < width; x++) {
            d[x] = s[x];
        }
    }
}

void neon_copy_abgr8888(int width, int height, 
                             uint32_t *dst, int dst_pitch, 
                             const uint32_t *src, int src_pitch) 
{
    // Trasformiamo i pitch da byte a elementi uint32_t per l'aritmetica dei puntatori
    src_pitch /= 4;
    dst_pitch /= 4;

    // Mappa di indici per invertire Rosso (byte 2) e Blu (byte 0) in un blocco a 32-bit (A-R-G-B)
    // L'ordine dei byte da mappare per lo swap è: 2 (B), 1 (G), 0 (R), 3 (A)
    // Il secondo blocco (4,5,6,7) mappa il secondo pixel nel registro a 64-bit: 6, 5, 4, 7
    uint8x8_t v_swap_pattern = { 2, 1, 0, 3, 6, 5, 4, 7 };

    for (int y = 0; y < height; y++) {
        const uint32_t *s = src + (y * src_pitch);
        uint32_t *d = dst + (y * dst_pitch);
        
        int x = 0;
        // Processiamo 16 pixel alla volta (64 byte totali)
        for (; x <= width - 16; x += 16) {
            uint32x4_t p0 = vld1q_u32(s + x + 0);
            uint32x4_t p1 = vld1q_u32(s + x + 4);
            uint32x4_t p2 = vld1q_u32(s + x + 8);
            uint32x4_t p3 = vld1q_u32(s + x + 12);
            
            // Applichiamo lo swap hardware dei byte a coppie di pixel (64-bit alla volta)
            uint8x8_t p0_l = vtbl1_u8(vget_low_u8(vreinterpretq_u8_u32(p0)), v_swap_pattern);
            uint8x8_t p0_h = vtbl1_u8(vget_high_u8(vreinterpretq_u8_u32(p0)), v_swap_pattern);
            
            uint8x8_t p1_l = vtbl1_u8(vget_low_u8(vreinterpretq_u8_u32(p1)), v_swap_pattern);
            uint8x8_t p1_h = vtbl1_u8(vget_high_u8(vreinterpretq_u8_u32(p1)), v_swap_pattern);
            
            uint8x8_t p2_l = vtbl1_u8(vget_low_u8(vreinterpretq_u8_u32(p2)), v_swap_pattern);
            uint8x8_t p2_h = vtbl1_u8(vget_high_u8(vreinterpretq_u8_u32(p2)), v_swap_pattern);
            
            uint8x8_t p3_l = vtbl1_u8(vget_low_u8(vreinterpretq_u8_u32(p3)), v_swap_pattern);
            uint8x8_t p3_h = vtbl1_u8(vget_high_u8(vreinterpretq_u8_u32(p3)), v_swap_pattern);

            // Ricombiniamo i registri alti/bassi in vettori a 128-bit e scriviamo in destinazione
            vst1q_u32(d + x + 0, vreinterpretq_u32_u8(vcombine_u8(p0_l, p0_h)));
            vst1q_u32(d + x + 4, vreinterpretq_u32_u8(vcombine_u8(p1_l, p1_h)));
            vst1q_u32(d + x + 8, vreinterpretq_u32_u8(vcombine_u8(p2_l, p2_h)));
            vst1q_u32(d + x + 12, vreinterpretq_u32_u8(vcombine_u8(p3_l, p3_h)));
        }
        
        // Coda scalare per i pixel rimanenti a fine riga
        for (; x < width; x++) {
            uint32_t pixel = s[x];
            uint32_t a = pixel & 0xFF000000;
            uint32_t r = (pixel & 0x00FF0000) >> 16;
            uint32_t g = pixel & 0x0000FF00; // Il verde resta fermo
            uint32_t b = (pixel & 0x000000FF) << 16;
            d[x] = a | b | g | r;
        }
    }
}


void neon_copy_argb8888_scanlines(int width, int height, 
                                        uint32_t *dst, int dst_pitch, 
                                        const uint32_t *src, int src_pitch) 
{
    src_pitch /= 4;
    dst_pitch /= 4;

    // Maschera costante a 128-bit: spegne i 3 bit più bassi di ogni canale (R, G, B)
    // Preserva i gradienti del testo bilineare ma scurisce pesantemente la riga
    uint32x4_t v_heavy_scan_mask = vdupq_n_u32(0xFFF0F0F0); 
	uint32x4_t v_black_pixel = vdupq_n_u32(0xFF000000); // Nero opaco (Alpha = 255, R=0, G=0, B=0)


    for (int y = 0; y < height; y++) {
        const uint32_t *s = src + (y * src_pitch);
        uint32_t *d = dst + (y * dst_pitch);
        
        int x = 0;

        if (y & 1) {
            // RIGA DISPARI: Scanline Pesante al 75% di oscuramento
            for (; x <= width - 16; x += 16) {
            //    uint32x4_t p0 = vld1q_u32(s + x + 0);
            //    uint32x4_t p1 = vld1q_u32(s + x + 4);
            //    uint32x4_t p2 = vld1q_u32(s + x + 8);
            //    uint32x4_t p3 = vld1q_u32(s + x + 12);
            //    
            //    // Operazione atomica nei registri: impatto 0 msec
            //    p0 = vandq_u32(p0, v_heavy_scan_mask);
            //    p1 = vandq_u32(p1, v_heavy_scan_mask);
            //    p2 = vandq_u32(p2, v_heavy_scan_mask);
            //    p3 = vandq_u32(p3, v_heavy_scan_mask);
//
            //    vst1q_u32(d + x + 0, p0);
            //    vst1q_u32(d + x + 4, p1);
            //    vst1q_u32(d + x + 8, p2);
            //    vst1q_u32(d + x + 12, p3);
//
				// Non serve nemmeno caricare i pixel sorgenti 'vld1q' dalla RAM! risparmiamo banda!
				vst1q_u32(d + x + 0, v_black_pixel);
				vst1q_u32(d + x + 4, v_black_pixel);
				vst1q_u32(d + x + 8, v_black_pixel);
				vst1q_u32(d + x + 12, v_black_pixel);
            }
            
            // Coda scalare protetta (senza array di local stack)
            for (; x < width; x++) {
                d[x] = s[x] & 0xFFF0F0F0;
            }
        } else {
            // RIGA PARI: Copia Standard alla massima luminosità
            for (; x <= width - 16; x += 16) {
                uint32x4_t p0 = vld1q_u32(s + x + 0);
                uint32x4_t p1 = vld1q_u32(s + x + 4);
                uint32x4_t p2 = vld1q_u32(s + x + 8);
                uint32x4_t p3 = vld1q_u32(s + x + 12);
                
                vst1q_u32(d + x + 0, p0);
                vst1q_u32(d + x + 4, p1);
                vst1q_u32(d + x + 8, p2);
                vst1q_u32(d + x + 12, p3);
            }
            
            for (; x < width; x++) {
                d[x] = s[x];
            }
        }
    }
}



/**
 * Sostituto di pixman_composite_src_8888_0565_asm_neon
 * Converte da XRGB8888 (32bpp) a RGB565 (16bpp) usando NEON.
 * 
 * @param width       Larghezza in PIXEL
 * @param height      Altezza in PIXEL
 * @param dst         Puntatore destinazione (uint16_t - RGB565)
 * @param dst_pitch   Pitch destinazione in PIXEL
 * @param src         Puntatore sorgente (uint32_t - XRGB8888)
 * @param src_pitch   Pitch sorgente in PIXEL
 */
void neon_convert_8888_to_565(int width, int height, 
                              uint16_t *dst, int dst_pitch, 
                              const uint32_t *src, int src_pitch) 
{
    for (int y = 0; y < height; y++) {
        const uint32_t *s = src + (y * src_pitch);
        uint16_t *d = dst + (y * dst_pitch);
        
        int x = 0;
        for (; x <= width - 8; x += 8) {
            // Carica 8 pixel (32 byte) e separa i canali R, G, B, X
            // Nota: In Little Endian XRGB8888 è [B][G][R][X] in memoria
            uint8x8x4_t rgba = vld4_u8((const uint8_t *)(s + x));

            // Estraiamo i canali e promuoviamoli a 16 bit (uint16x8_t)
            uint16x8_t r = vmovl_u8(rgba.val[2]); // Rosso (8 bit -> 16 bit)
            uint16x8_t g = vmovl_u8(rgba.val[1]); // Verde (8 bit -> 16 bit)
            uint16x8_t b = vmovl_u8(rgba.val[0]); // Blu   (8 bit -> 16 bit)

            // Scaliamo e spostiamo i bit nelle posizioni RGB565:
            // Rosso:   (r >> 3) << 11  => r << 8 (ma con maschera 0xF800)
            // Verde:   (g >> 2) << 5   => g << 3 (ma con maschera 0x07E0)
            // Blu:     (b >> 3)        => b >> 3 (ma con maschera 0x001F)
            
            uint16x8_t r5 = vshlq_n_u16(vshrq_n_u16(r, 3), 11);
            uint16x8_t g6 = vshlq_n_u16(vshrq_n_u16(g, 2), 5);
            uint16x8_t b5 = vshrq_n_u16(b, 3);

            // Combiniamo i canali
            uint16x8_t rgb565 = vorrq_u16(vorrq_u16(r5, g6), b5);

            // Salviamo 8 pixel nella destinazione
            vst1q_u16(d + x, rgb565);
        }

        // Gestione pixel rimanenti
        for (; x < width; x++) {
            uint32_t p = s[x];
            uint16_t r = (p >> 19) & 0x1F;
            uint16_t g = (p >> 10) & 0x3F;
            uint16_t b = (p >> 3)  & 0x1F;
            d[x] = (r << 11) | (g << 5) | b;
        }
    }
}


// from gambatte-dms
//from RGB565
#define cR(A) (((A) & 0xf800) >> 11)
#define cG(A) (((A) & 0x7e0) >> 5)
#define cB(A) ((A) & 0x1f)
//to RGB565
#define Weight2_3(A, B)  (((((cR(A) << 1) + (cR(B) * 3)) / 5) & 0x1f) << 11 | ((((cG(A) << 1) + (cG(B) * 3)) / 5) & 0x3f) << 5 | ((((cB(A) << 1) + (cB(B) * 3)) / 5) & 0x1f))
#define Weight3_1(A, B)  ((((cR(B) + (cR(A) * 3)) >> 2) & 0x1f) << 11 | (((cG(B) + (cG(A) * 3)) >> 2) & 0x3f) << 5 | (((cB(B) + (cB(A) * 3)) >> 2) & 0x1f))
#define Weight3_2(A, B)  (((((cR(B) << 1) + (cR(A) * 3)) / 5) & 0x1f) << 11 | ((((cG(B) << 1) + (cG(A) * 3)) / 5) & 0x3f) << 5 | ((((cB(B) << 1) + (cB(A) * 3)) / 5) & 0x1f))

#define MIN(a, b) (a) < (b) ? (a) : (b)
void scale1x_line(void* __restrict src, void* __restrict dst, uint32_t sw, uint32_t sh, uint32_t sp, uint32_t dw, uint32_t dh, uint32_t dp) {
	// pitch of src image not src buffer!
	// eg. gb has a 160 pixel wide image but 
	// gambatte uses a 256 pixel wide buffer
	// (only matters when using memcpy) 
	int ip = sw * FIXED_BPP; 
	int src_stride = 2 * sp / FIXED_BPP;
	int dst_stride = 2 * dp / FIXED_BPP;
	int cpy_pitch = MIN(ip, dp);
	
	uint16_t k = 0x0000;
	uint16_t* restrict src_row = (uint16_t*)src;
	uint16_t* restrict dst_row = (uint16_t*)dst;
	for (int y=0; y<sh; y+=2) {
		memcpy(dst_row, src_row, cpy_pitch);
		dst_row += dst_stride;
		src_row += src_stride;
		for (unsigned x=0; x<sw; x++) {
			uint16_t s = *(src_row + x);
			*(dst_row + x) = Weight3_1(s, k);
		}
	}
}

void scale1x_grid(void* __restrict src, void* __restrict dst, uint32_t sw, uint32_t sh, uint32_t sp, uint32_t dw, uint32_t dh, uint32_t dp) {
	// pitch of src image not src buffer!
	// eg. gb has a 160 pixel wide image but 
	// gambatte uses a 256 pixel wide buffer
	// (only matters when using memcpy) 
	int ip = sw * FIXED_BPP; 
	int src_stride =  sp / FIXED_BPP;
	int dst_stride =  dp / FIXED_BPP;
	int cpy_pitch = MIN(ip, dp);
	
	uint16_t k = 0x0000;
	uint16_t* restrict src_row = (uint16_t*)src;
	uint16_t* restrict dst_row = (uint16_t*)dst;
	for (int y=0; y<sh; y++) {
		memcpy(dst_row, src_row, cpy_pitch);
		if (y % 2 == 0){
			for (unsigned x=0; x<sw; x++) {
				uint16_t s = *(src_row + x);
				*(dst_row + x) = Weight3_1(s, k);
				//*(dst_row + x) = k;
			}
		} else {
			for (unsigned x=0; x<sw; x+=2) {
				//uint16_t s = *(src_row + x);
				//*(dst_row + x) = Weight3_2(s, k);
				*(dst_row + x) = k;	
			}
		}
		dst_row += dst_stride;
		src_row += src_stride;
	}
}


// Assicurati che la struttura corrisponda alla definizione corretta con gli array da 8 elementi
typedef struct {
    int src_x[8];
    uint16_t w[8];
    uint16_t inv_w[8];
} NeonX_UltraLUT_32;

int scale_mat_sharp_bilinear_565_to_8888_neon(
    const uint16_t *src_ptr, int src_w, int src_h, int src_pitch,
    uint32_t *dst_ptr, int dst_w, int dst_h, int dst_pitch,
    int dst_x, int dst_y, int out_w, int out_h)
{
    float raw_scale_x = (float)out_w / (float)src_w;
    float raw_scale_y = (float)out_h / (float)src_h;
    
    float scale_x = (raw_scale_x > 1.0f) ? floorf(raw_scale_x) : 1.0f;
    float scale_y = (raw_scale_y > 1.0f) ? floorf(raw_scale_y) : 1.0f;

    int num_blocks = out_w / 8;
    
    // 1. ALLOCAZIONE PROTETTA CON PADDING E AZZERAMENTO
    NeonX_UltraLUT_32 *x_lut = (NeonX_UltraLUT_32 *)malloc((num_blocks + 2) * sizeof(NeonX_UltraLUT_32));
    if (!x_lut) return -1;
    memset(x_lut, 0, (num_blocks + 2) * sizeof(NeonX_UltraLUT_32));

    // 2. POPOLAMENTO LINEARE DI TUTTA LA CODA (Evita indici spazzatura come 16777215)
    for (int target_x = 0; target_x < out_w; target_x++) {
        int b = target_x / 8;
        int i = target_x % 8;

        float fx = ((float)target_x + 0.5f) / raw_scale_x - 0.5f;
        int sx = (int)floorf(fx);
        float f_fraction = fx - (float)sx;
        
        float sharp_fraction = (f_fraction - 0.5f) * scale_x + 0.5f;
        if (sharp_fraction < 0.0f) sharp_fraction = 0.0f;
        if (sharp_fraction > 1.0f) sharp_fraction = 1.0f;

        if (sx < 0) { sx = 0; sharp_fraction = 0.0f; }
        if (sx >= src_w - 1) { sx = src_w - 2; sharp_fraction = 1.0f; }

        x_lut[b].src_x[i] = sx;
        uint16_t weight = (uint16_t)(sharp_fraction * 32.0f);
        x_lut[b].w[i] = weight;
        x_lut[b].inv_w[i] = 32 - weight;
    }

    // Riempimento di sicurezza per gli slot vuoti rimanenti nell'ultimo blocco NEON
    int remaining_slots = (num_blocks + 1) * 8;
    for (int target_x = out_w; target_x < remaining_slots; target_x++) {
        int b = target_x / 8;
        int i = target_x % 8;
        int last_valid_idx = (out_w - 1) % 8;
        int last_valid_block = (out_w - 1) / 8;

        x_lut[b].src_x[i]   = x_lut[last_valid_block].src_x[last_valid_idx];
        x_lut[b].w[i]       = x_lut[last_valid_block].w[last_valid_idx];
        x_lut[b].inv_w[i]   = x_lut[last_valid_block].inv_w[last_valid_idx];
    }

    // 3. CONVERSIONE SICURA PITCH (Gestisce sia pixel che byte esterni)
    if (src_pitch == src_w) { src_pitch = src_w * 2; }
    if (dst_pitch == dst_w) { dst_pitch = dst_w * 4; }
    src_pitch /= 2;
    dst_pitch /= 4; 

    uint16x8_t v_mask_r = vdupq_n_u16(0xF800);
    uint16x8_t v_mask_g = vdupq_n_u16(0x07E0);
    uint16x8_t v_mask_b = vdupq_n_u16(0x001F);
    uint8x8_t v_alpha = vdup_n_u8(255);

    // 4. CICLO VERTICALE E ORIZZONTALE PRINCIPALE (NEON)
    for (int y = 0; y < out_h; y++) {
        float fy = ((float)y + 0.5f) / raw_scale_y - 0.5f;
        int src_y = (int)floorf(fy);
        float f_fraction_y = fy - (float)src_y;

        float sharp_fraction_y = (f_fraction_y - 0.5f) * scale_y + 0.5f;
        if (sharp_fraction_y < 0.0f) sharp_fraction_y = 0.0f;
        if (sharp_fraction_y > 1.0f) sharp_fraction_y = 1.0f;

        if (src_y < 0) { src_y = 0; sharp_fraction_y = 0.0f; }
        if (src_y >= src_h - 1) { src_y = src_h - 2; sharp_fraction_y = 1.0f; }

        const uint16_t *src_row = src_ptr + (src_y * src_pitch);
        uint32_t *dst_row = dst_ptr + ((dst_y + y) * dst_pitch) + dst_x;

        int b = 0;
        int x = 0;
        
        for (; b < num_blocks; b++, x += 8) {
            uint32_t pair0 = *(const uint32_t*)(src_row + x_lut[b].src_x[0]);
            uint32_t pair1 = *(const uint32_t*)(src_row + x_lut[b].src_x[1]);
            uint32_t pair2 = *(const uint32_t*)(src_row + x_lut[b].src_x[2]);
            uint32_t pair3 = *(const uint32_t*)(src_row + x_lut[b].src_x[3]);
            uint32_t pair4 = *(const uint32_t*)(src_row + x_lut[b].src_x[4]);
            uint32_t pair5 = *(const uint32_t*)(src_row + x_lut[b].src_x[5]);
            uint32_t pair6 = *(const uint32_t*)(src_row + x_lut[b].src_x[6]);
            uint32_t pair7 = *(const uint32_t*)(src_row + x_lut[b].src_x[7]);

            uint16x8_t pA = { 
                (uint16_t)pair0, (uint16_t)pair1, (uint16_t)pair2, (uint16_t)pair3,
                (uint16_t)pair4, (uint16_t)pair5, (uint16_t)pair6, (uint16_t)pair7 
            };
            uint16x8_t pB = { 
                (uint16_t)(pair0 >> 16), (uint16_t)(pair1 >> 16), (uint16_t)(pair2 >> 16), (uint16_t)(pair3 >> 16),
                (uint16_t)(pair4 >> 16), (uint16_t)(pair5 >> 16), (uint16_t)(pair6 >> 16), (uint16_t)(pair7 >> 16) 
            };
            
            uint16x8_t w     = vld1q_u16(x_lut[b].w);
            uint16x8_t inv_w = vld1q_u16(x_lut[b].inv_w);

            // Canale Rosso
            uint16x8_t rA = vandq_u16(pA, v_mask_r);
            uint16x8_t rB = vandq_u16(pB, v_mask_r);
            uint32x4_t r_res_l = vmull_u16(vget_low_u16(rA), vget_low_u16(inv_w));
            r_res_l = vmlal_u16(r_res_l, vget_low_u16(rB), vget_low_u16(w));
            uint32x4_t r_res_h = vmull_u16(vget_high_u16(rA), vget_high_u16(inv_w));
            r_res_h = vmlal_u16(r_res_h, vget_high_u16(rB), vget_high_u16(w));
            uint16x8_t r_16bit = vcombine_u16(vshrn_n_u32(r_res_l, 13), vshrn_n_u32(r_res_h, 13));
            uint8x8_t r_8bit = vmovn_u16(r_16bit);
            r_8bit = vorr_u8(r_8bit, vshr_n_u8(r_8bit, 5));

            // Canale Verde
            uint16x8_t gA = vandq_u16(pA, v_mask_g);
            uint16x8_t gB = vandq_u16(pB, v_mask_g);
            uint32x4_t g_res_l = vmull_u16(vget_low_u16(gA), vget_low_u16(inv_w));
            g_res_l = vmlal_u16(g_res_l, vget_low_u16(gB), vget_low_u16(w));
            uint32x4_t g_res_h = vmull_u16(vget_high_u16(gA), vget_high_u16(inv_w));
            g_res_h = vmlal_u16(g_res_h, vget_high_u16(gB), vget_high_u16(w));
            uint16x8_t g_16bit = vcombine_u16(vshrn_n_u32(g_res_l, 8), vshrn_n_u32(g_res_h, 8));
            uint8x8_t g_8bit = vmovn_u16(g_16bit);
            g_8bit = vorr_u8(g_8bit, vshr_n_u8(g_8bit, 6));

            // Canale Blu
            uint16x8_t bA = vandq_u16(pA, v_mask_b);
            uint16x8_t bB = vandq_u16(pB, v_mask_b);
            uint32x4_t b_res_l = vmull_u16(vget_low_u16(bA), vget_low_u16(inv_w));
            b_res_l = vmlal_u16(b_res_l, vget_low_u16(bB), vget_low_u16(w));
            uint32x4_t b_res_h = vmull_u16(vget_high_u16(bA), vget_high_u16(inv_w));
            b_res_h = vmlal_u16(b_res_h, vget_high_u16(bB), vget_high_u16(w));
            uint16x8_t b_16bit = vcombine_u16(vshrn_n_u32(b_res_l, 2), vshrn_n_u32(b_res_h, 2));
            uint8x8_t b_8bit = vmovn_u16(b_16bit);
            b_8bit = vorr_u8(b_8bit, vshr_n_u8(b_8bit, 5));

            uint8x8x4_t argb_pack = { b_8bit, g_8bit, r_8bit, v_alpha }; 
            vst4_u8((uint8_t *)(dst_row + x), argb_pack);
        }

        // 5. CODA SCALARE (GESTIONE CODA 744..746 PROTETTA DA OVERFLOW)
        for (; x < out_w; x++) {
            int block_idx = x / 8;
            int sub_idx = x % 8;
            int sx = x_lut[block_idx].src_x[sub_idx];
            uint32_t w_val = x_lut[block_idx].w[sub_idx];
            uint32_t inv_w_val = x_lut[block_idx].inv_w[sub_idx];

            uint32_t pA = src_row[sx];
            
            // CORREZIONE CRITICA: Se sx punta alla fine (367), blocca pB evitando di leggere l'indice 368 illegale fuori schermo
            uint32_t pB = (sx < src_w - 1) ? src_row[sx + 1] : pA;

            uint32_t r = (((pA & 0xF800) * inv_w_val) + ((pB & 0xF800) * w_val)) >> 5;
            uint32_t g = (((pA & 0x07E0) * inv_w_val) + ((pB & 0x07E0) * w_val)) >> 5;
            uint32_t b = (((pA & 0x001F) * inv_w_val) + ((pB & 0x001F) * w_val)) >> 5;

            uint32_t r8 = ((r & 0xF800) >> 11) << 3;
            uint32_t g8 = ((g & 0x07E0) >> 5) << 2;
            uint32_t b8 = (b & 0x001F) << 3;
            
            r8 |= (r8 >> 5);
            g8 |= (g8 >> 6);
            b8 |= (b8 >> 5);

            dst_row[x] = (255 << 24) | (r8 << 16) | (g8 << 8) | b8;
        }
    }

    free(x_lut);
    return 0;
}

int scale_mat_sharp_bilinear_565_to_8888_neon_abgr(
    const uint16_t *src_ptr, int src_w, int src_h, int src_pitch,
    uint32_t *dst_ptr, int dst_w, int dst_h, int dst_pitch,
    int dst_x, int dst_y, int out_w, int out_h)
{
    float raw_scale_x = (float)out_w / (float)src_w;
    float raw_scale_y = (float)out_h / (float)src_h;
    
    float scale_x = (raw_scale_x > 1.0f) ? floorf(raw_scale_x) : 1.0f;
    float scale_y = (raw_scale_y > 1.0f) ? floorf(raw_scale_y) : 1.0f;

    int num_blocks = out_w / 8;
    
    // 1. ALLOCAZIONE PROTETTA CON PADDING E AZZERAMENTO
    NeonX_UltraLUT_32 *x_lut = (NeonX_UltraLUT_32 *)malloc((num_blocks + 2) * sizeof(NeonX_UltraLUT_32));
    if (!x_lut) return -1;
    memset(x_lut, 0, (num_blocks + 2) * sizeof(NeonX_UltraLUT_32));

    // 2. POPOLAMENTO LINEARE DI TUTTA LA CODA (Evita indici spazzatura come 16777215)
    for (int target_x = 0; target_x < out_w; target_x++) {
        int b = target_x / 8;
        int i = target_x % 8;

        float fx = ((float)target_x + 0.5f) / raw_scale_x - 0.5f;
        int sx = (int)floorf(fx);
        float f_fraction = fx - (float)sx;
        
        float sharp_fraction = (f_fraction - 0.5f) * scale_x + 0.5f;
        if (sharp_fraction < 0.0f) sharp_fraction = 0.0f;
        if (sharp_fraction > 1.0f) sharp_fraction = 1.0f;

        if (sx < 0) { sx = 0; sharp_fraction = 0.0f; }
        if (sx >= src_w - 1) { sx = src_w - 2; sharp_fraction = 1.0f; }

        x_lut[b].src_x[i] = sx;
        uint16_t weight = (uint16_t)(sharp_fraction * 32.0f);
        x_lut[b].w[i] = weight;
        x_lut[b].inv_w[i] = 32 - weight;
    }

    // Riempimento di sicurezza per gli slot vuoti rimanenti nell'ultimo blocco NEON
    int remaining_slots = (num_blocks + 1) * 8;
    for (int target_x = out_w; target_x < remaining_slots; target_x++) {
        int b = target_x / 8;
        int i = target_x % 8;
        int last_valid_idx = (out_w - 1) % 8;
        int last_valid_block = (out_w - 1) / 8;

        x_lut[b].src_x[i]   = x_lut[last_valid_block].src_x[last_valid_idx];
        x_lut[b].w[i]       = x_lut[last_valid_block].w[last_valid_idx];
        x_lut[b].inv_w[i]   = x_lut[last_valid_block].inv_w[last_valid_idx];
    }

    // 3. CONVERSIONE SICURA PITCH (Gestisce sia pixel che byte esterni)
    if (src_pitch == src_w) { src_pitch = src_w * 2; }
    if (dst_pitch == dst_w) { dst_pitch = dst_w * 4; }
    src_pitch /= 2;
    dst_pitch /= 4; 

    uint16x8_t v_mask_r = vdupq_n_u16(0xF800);
    uint16x8_t v_mask_g = vdupq_n_u16(0x07E0);
    uint16x8_t v_mask_b = vdupq_n_u16(0x001F);
    uint8x8_t v_alpha = vdup_n_u8(255);

    // 4. CICLO VERTICALE E ORIZZONTALE PRINCIPALE (NEON)
    for (int y = 0; y < out_h; y++) {
        float fy = ((float)y + 0.5f) / raw_scale_y - 0.5f;
        int src_y = (int)floorf(fy);
        float f_fraction_y = fy - (float)src_y;

        float sharp_fraction_y = (f_fraction_y - 0.5f) * scale_y + 0.5f;
        if (sharp_fraction_y < 0.0f) sharp_fraction_y = 0.0f;
        if (sharp_fraction_y > 1.0f) sharp_fraction_y = 1.0f;

        if (src_y < 0) { src_y = 0; sharp_fraction_y = 0.0f; }
        if (src_y >= src_h - 1) { src_y = src_h - 2; sharp_fraction_y = 1.0f; }

        const uint16_t *src_row = src_ptr + (src_y * src_pitch);
        uint32_t *dst_row = dst_ptr + ((dst_y + y) * dst_pitch) + dst_x;

        int b = 0;
        int x = 0;
        
        for (; b < num_blocks; b++, x += 8) {
            uint32_t pair0 = *(const uint32_t*)(src_row + x_lut[b].src_x[0]);
            uint32_t pair1 = *(const uint32_t*)(src_row + x_lut[b].src_x[1]);
            uint32_t pair2 = *(const uint32_t*)(src_row + x_lut[b].src_x[2]);
            uint32_t pair3 = *(const uint32_t*)(src_row + x_lut[b].src_x[3]);
            uint32_t pair4 = *(const uint32_t*)(src_row + x_lut[b].src_x[4]);
            uint32_t pair5 = *(const uint32_t*)(src_row + x_lut[b].src_x[5]);
            uint32_t pair6 = *(const uint32_t*)(src_row + x_lut[b].src_x[6]);
            uint32_t pair7 = *(const uint32_t*)(src_row + x_lut[b].src_x[7]);

            uint16x8_t pA = { 
                (uint16_t)pair0, (uint16_t)pair1, (uint16_t)pair2, (uint16_t)pair3,
                (uint16_t)pair4, (uint16_t)pair5, (uint16_t)pair6, (uint16_t)pair7 
            };
            uint16x8_t pB = { 
                (uint16_t)(pair0 >> 16), (uint16_t)(pair1 >> 16), (uint16_t)(pair2 >> 16), (uint16_t)(pair3 >> 16),
                (uint16_t)(pair4 >> 16), (uint16_t)(pair5 >> 16), (uint16_t)(pair6 >> 16), (uint16_t)(pair7 >> 16) 
            };
            
            uint16x8_t w     = vld1q_u16(x_lut[b].w);
            uint16x8_t inv_w = vld1q_u16(x_lut[b].inv_w);

            // Canale Rosso
            uint16x8_t rA = vandq_u16(pA, v_mask_r);
            uint16x8_t rB = vandq_u16(pB, v_mask_r);
            uint32x4_t r_res_l = vmull_u16(vget_low_u16(rA), vget_low_u16(inv_w));
            r_res_l = vmlal_u16(r_res_l, vget_low_u16(rB), vget_low_u16(w));
            uint32x4_t r_res_h = vmull_u16(vget_high_u16(rA), vget_high_u16(inv_w));
            r_res_h = vmlal_u16(r_res_h, vget_high_u16(rB), vget_high_u16(w));
            uint16x8_t r_16bit = vcombine_u16(vshrn_n_u32(r_res_l, 13), vshrn_n_u32(r_res_h, 13));
            uint8x8_t r_8bit = vmovn_u16(r_16bit);
            r_8bit = vorr_u8(r_8bit, vshr_n_u8(r_8bit, 5));

            // Canale Verde
            uint16x8_t gA = vandq_u16(pA, v_mask_g);
            uint16x8_t gB = vandq_u16(pB, v_mask_g);
            uint32x4_t g_res_l = vmull_u16(vget_low_u16(gA), vget_low_u16(inv_w));
            g_res_l = vmlal_u16(g_res_l, vget_low_u16(gB), vget_low_u16(w));
            uint32x4_t g_res_h = vmull_u16(vget_high_u16(gA), vget_high_u16(inv_w));
            g_res_h = vmlal_u16(g_res_h, vget_high_u16(gB), vget_high_u16(w));
            uint16x8_t g_16bit = vcombine_u16(vshrn_n_u32(g_res_l, 8), vshrn_n_u32(g_res_h, 8));
            uint8x8_t g_8bit = vmovn_u16(g_16bit);
            g_8bit = vorr_u8(g_8bit, vshr_n_u8(g_8bit, 6));

            // Canale Blu
            uint16x8_t bA = vandq_u16(pA, v_mask_b);
            uint16x8_t bB = vandq_u16(pB, v_mask_b);
            uint32x4_t b_res_l = vmull_u16(vget_low_u16(bA), vget_low_u16(inv_w));
            b_res_l = vmlal_u16(b_res_l, vget_low_u16(bB), vget_low_u16(w));
            uint32x4_t b_res_h = vmull_u16(vget_high_u16(bA), vget_high_u16(inv_w));
            b_res_h = vmlal_u16(b_res_h, vget_high_u16(bB), vget_high_u16(w));
            uint16x8_t b_16bit = vcombine_u16(vshrn_n_u32(b_res_l, 2), vshrn_n_u32(b_res_h, 2));
            uint8x8_t b_8bit = vmovn_u16(b_16bit);
            b_8bit = vorr_u8(b_8bit, vshr_n_u8(b_8bit, 5));

            uint8x8x4_t argb_pack = { r_8bit, g_8bit, b_8bit, v_alpha }; 
            vst4_u8((uint8_t *)(dst_row + x), argb_pack);
        }

        // 5. CODA SCALARE (GESTIONE CODA 744..746 PROTETTA DA OVERFLOW)
        for (; x < out_w; x++) {
            int block_idx = x / 8;
            int sub_idx = x % 8;
            int sx = x_lut[block_idx].src_x[sub_idx];
            uint32_t w_val = x_lut[block_idx].w[sub_idx];
            uint32_t inv_w_val = x_lut[block_idx].inv_w[sub_idx];

            uint32_t pA = src_row[sx];
            
            // CORREZIONE CRITICA: Se sx punta alla fine (367), blocca pB evitando di leggere l'indice 368 illegale fuori schermo
            uint32_t pB = (sx < src_w - 1) ? src_row[sx + 1] : pA;

            uint32_t r = (((pA & 0xF800) * inv_w_val) + ((pB & 0xF800) * w_val)) >> 5;
            uint32_t g = (((pA & 0x07E0) * inv_w_val) + ((pB & 0x07E0) * w_val)) >> 5;
            uint32_t b = (((pA & 0x001F) * inv_w_val) + ((pB & 0x001F) * w_val)) >> 5;

            uint32_t r8 = ((r & 0xF800) >> 11) << 3;
            uint32_t g8 = ((g & 0x07E0) >> 5) << 2;
            uint32_t b8 = (b & 0x001F) << 3;
            
            r8 |= (r8 >> 5);
            g8 |= (g8 >> 6);
            b8 |= (b8 >> 5);

            dst_row[x] = (255 << 24) | (g8 << 16) | (g8 << 8) | r8;
        }
    }

    free(x_lut);
    return 0;
}