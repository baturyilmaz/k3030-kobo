// The part of SDL2 that GeaStack's raspberry-pi-os target uses, on a Kobo Clara Colour.
// The window is the E Ink framebuffer and the mouse is the touchscreen.
//
// Refresh requests follow FBInk's eink/mtk-kobo.h.
// Touch axes and protocol follow KOReader's device/kobo/device.lua and device/input.lua.
#include <SDL2/SDL.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

enum { WIDTH = 1072, HEIGHT = 1448, ALIGNMENT = 16 };
enum { FRAME_MS = 16, IDLE_AFTER_MS = 400, IDLE_POLL_MS = 100 };
enum { NO_CONTACT = -1 };

static const uint32_t BLACK = 0xFF000000;
static const uint32_t WHITE = 0xFFFFFFFF;

struct SDL_Window { char unused; };
struct SDL_Renderer { char unused; };
struct SDL_Texture { char unused; };

static struct SDL_Window window;
static struct SDL_Renderer renderer;
static struct SDL_Texture texture;
static char error[160];

static bool fail(const char *message) {
  snprintf(error, sizeof error, "%s", message);
  return false;
}

static int64_t now_ms(void) {
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

// ---- Areas -----------------------------------------------------------------

// Areas are in canvas pixels. A landscape canvas is for a Kobo held with its logo on the right.
struct area { int left, top, right, bottom; };

static int canvas_width = WIDTH;
static int canvas_height = HEIGHT;

static bool is_landscape(void) {
  return canvas_width > canvas_height;
}

static const struct area NOTHING = {0, 0, 0, 0};

static bool is_empty(struct area area) {
  return area.left >= area.right;
}

static struct area merge(struct area a, struct area b) {
  if (is_empty(a)) return b;
  if (is_empty(b)) return a;

  return (struct area){
    SDL_min(a.left, b.left),
    SDL_min(a.top, b.top),
    SDL_max(a.right, b.right),
    SDL_max(a.bottom, b.bottom),
  };
}

static bool overlaps(struct area a, struct area b) {
  return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
}

static int round_down(int value) {
  return value / ALIGNMENT * ALIGNMENT;
}

static int round_up(int value) {
  return round_down(value + ALIGNMENT - 1);
}

// The driver can cut unaligned refreshes one pixel short, so KOReader aligns them to 16 pixels too.
static struct area aligned_area(const SDL_Rect *rect) {
  int right = round_up(rect->x + rect->w);
  int bottom = round_up(rect->y + rect->h);

  return (struct area){
    round_down(rect->x),
    round_down(rect->y),
    SDL_min(right, canvas_width),
    SDL_min(bottom, canvas_height),
  };
}

// ---- Screen ----------------------------------------------------------------

enum waveform { DU = 1, GCC16 = 10 };
enum update_mode { PARTIAL = 0, FULL = 1 };

struct update {
  uint32_t top, left, width, height;
  uint32_t waveform, mode, marker, flags;
  int32_t dither;
};

struct update_marker { uint32_t marker, unused; };

#define SEND_UPDATE _IOW('F', 0x2E, struct update)
#define WAIT_FOR_UPDATE _IOWR('F', 0x2F, struct update_marker)

static int screen_fd;
static uint32_t (*screen)[WIDTH];
static uint16_t canvas[WIDTH * HEIGHT];
static uint32_t shown[WIDTH * HEIGHT];
static struct area changed;
static int64_t last_activity_ms;

static bool open_screen(void) {
  struct fb_var_screeninfo info;
  struct fb_fix_screeninfo layout;

  screen_fd = open("/dev/fb0", O_RDWR | O_CLOEXEC);
  if (screen_fd < 0) return fail("cannot open /dev/fb0");
  if (ioctl(screen_fd, FBIOGET_VSCREENINFO, &info) < 0) return fail("cannot read the screen size");
  if (ioctl(screen_fd, FBIOGET_FSCREENINFO, &layout) < 0) return fail("cannot read the screen layout");

  bool expected = info.xres == WIDTH && info.yres == HEIGHT && info.bits_per_pixel == 32
    && info.red.offset == 0 && layout.line_length == sizeof *screen;
  if (!expected) {
    snprintf(error, sizeof error,
             "expected a 1072x1448 screen, 32 bits, stride 4288, red at bit 0; got %ux%u, %u bits, stride %u, red at bit %u",
             info.xres, info.yres, info.bits_per_pixel, layout.line_length, info.red.offset);
    return false;
  }

  screen = mmap(NULL, sizeof shown, PROT_READ | PROT_WRITE, MAP_SHARED, screen_fd, 0);
  if (screen == MAP_FAILED) return fail("cannot map the screen");

  return true;
}

static uint32_t to_colour(uint16_t pixel) {
  uint32_t red = (pixel >> 11) * 255 / 31;
  uint32_t green = (pixel >> 5 & 63) * 255 / 63;
  uint32_t blue = (pixel & 31) * 255 / 31;

  return 0xFF000000 | blue << 16 | green << 8 | red;
}

static uint32_t to_black_or_white(uint16_t pixel) {
  uint32_t colour = to_colour(pixel);
  uint32_t red = colour & 255;
  uint32_t green = colour >> 8 & 255;
  uint32_t blue = colour >> 16 & 255;
  uint32_t brightness = (red * 77 + green * 150 + blue * 29) / 256;

  return brightness < 128 ? BLACK : WHITE;
}

static bool is_black_or_white(uint32_t colour) {
  return colour == BLACK || colour == WHITE;
}

static uint32_t *screen_pixel(int x, int y) {
  return is_landscape() ? &screen[x][WIDTH - 1 - y] : &screen[y][x];
}

static struct area screen_area(struct area area) {
  if (!is_landscape()) return area;

  return (struct area){WIDTH - area.bottom, area.left, WIDTH - area.top, area.right};
}

// Returns once the panel has finished, so refreshes never pile up.
static void refresh(struct area canvas_area, enum waveform waveform) {
  static uint32_t marker;
  struct area area = screen_area(canvas_area);
  marker++;

  struct update update = {
    .top = area.top,
    .left = area.left,
    .width = area.right - area.left,
    .height = area.bottom - area.top,
    .waveform = waveform,
    .mode = waveform == GCC16 ? FULL : PARTIAL,
    .marker = marker,
  };
  struct update_marker sent = {.marker = marker};

  if (ioctl(screen_fd, SEND_UPDATE, &update) < 0) perror("kobo: refresh failed");
  if (ioctl(screen_fd, WAIT_FOR_UPDATE, &sent) < 0) perror("kobo: waiting for the refresh failed");
}

// ---- Ink -------------------------------------------------------------------

// The screen acts like a black and white panel. The app asks for a full refresh when
// the scene changes, and every other change is a quick update without a flash.

// DU leaves solid black and white. A2 is about 70 ms faster, but usually leaves more of the old picture visible.
static const enum waveform QUICK = DU;

// The least difference between the strongest and the weakest channel of a pixel that keeps its colour.
enum { CLEAR_COLOUR = 64 };

// Quick updates leave faint traces. After this many a full refresh cleans the panel.
enum { MOST_STEPS_IN_A_ROW = 40 };

static int steps_in_a_row;
static bool full_refresh_requested = true;
static struct area coloured;

void kobo_request_full_refresh(void) {
  fputs("kobo: full refresh requested\n", stderr);
  full_refresh_requested = true;
}

static uint32_t to_ink(uint16_t pixel) {
  uint32_t colour = to_colour(pixel);
  uint32_t red = colour & 255;
  uint32_t green = colour >> 8 & 255;
  uint32_t blue = colour >> 16 & 255;
  uint32_t strongest = SDL_max(red, SDL_max(green, blue));
  uint32_t weakest = SDL_min(red, SDL_min(green, blue));
  bool is_clear_colour = strongest - weakest >= CLEAR_COLOUR;

  return is_clear_colour ? colour : to_black_or_white(pixel);
}

// Copies the pixels that differ to the screen and returns the area around them.
static struct area draw_ink(struct area area) {
  struct area drawn = NOTHING;

  for (int y = area.top; y < area.bottom; y++) {
    for (int x = area.left; x < area.right; x++) {
      int pixel = y * canvas_width + x;
      uint32_t colour = to_ink(canvas[pixel]);
      struct area here = aligned_area(&(SDL_Rect){x, y, 1, 1});

      if (!is_black_or_white(colour)) coloured = merge(coloured, here);
      if (colour == shown[pixel]) continue;

      shown[pixel] = colour;
      *screen_pixel(x, y) = colour;
      drawn = merge(drawn, here);
    }
  }
  return drawn;
}

static void show_scene(void) {
  struct area canvas_area = {0, 0, canvas_width, canvas_height};

  coloured = NOTHING;
  draw_ink(canvas_area);
  refresh(canvas_area, GCC16);
}

// DU turns colour black or white, so a change on two sides of the coloured area is shown in two parts.
static void show_step(struct area area) {
  struct area part = NOTHING;

  for (int top = area.top; top < area.bottom; top += ALIGNMENT) {
    struct area strip = {area.left, top, area.right, SDL_min(top + ALIGNMENT, area.bottom)};
    struct area drawn = draw_ink(strip);
    struct area joined = merge(part, drawn);
    bool both_clear = !overlaps(part, coloured) && !overlaps(drawn, coloured);
    bool joined_clear = !overlaps(joined, coloured);

    if (both_clear && !joined_clear) {
      refresh(part, QUICK);
      part = drawn;
    } else {
      part = joined;
    }
  }
  if (!is_empty(part)) refresh(part, QUICK);
}

static void show_ink(void) {
  if (is_empty(changed)) return;

  if (steps_in_a_row == MOST_STEPS_IN_A_ROW) kobo_request_full_refresh();

  if (full_refresh_requested) {
    show_scene();
    steps_in_a_row = 0;
  } else {
    show_step(changed);
    steps_in_a_row++;
  }
  full_refresh_requested = false;
  changed = NOTHING;
  last_activity_ms = now_ms();
}

// ---- Input -----------------------------------------------------------------

static struct {
  int fd;
  struct input_absinfo x_axis, y_axis;
  bool has_slots;
  int contact;  // the contact the driver is describing
  int pointer;  // the contact that acts as the mouse
  int raw_x, raw_y;
  bool named;  // this frame names the pointer
  bool pressed;
  bool traced;
} touch = {.pointer = NO_CONTACT};

static int power_fd;

static int open_input(const char *wanted) {
  for (int i = 0; i < 16; i++) {
    char path[32];
    char name[64] = "";
    snprintf(path, sizeof path, "/dev/input/event%d", i);

    int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) continue;

    ioctl(fd, EVIOCGNAME(sizeof name), name);
    if (strcmp(name, wanted) == 0) {
      if (ioctl(fd, EVIOCGRAB, 1) < 0) perror("kobo: cannot grab input");
      return fd;
    }
    close(fd);
  }
  return -1;
}

static bool open_inputs(void) {
  struct input_absinfo slots = {0};

  power_fd = open_input("bd71828-pwrkey");
  if (power_fd < 0) return fail("no power button named bd71828-pwrkey");

  touch.fd = open_input("cyttsp5_mt");
  if (touch.fd < 0) return fail("no touchscreen named cyttsp5_mt");

  ioctl(touch.fd, EVIOCGABS(ABS_MT_POSITION_X), &touch.x_axis);
  ioctl(touch.fd, EVIOCGABS(ABS_MT_POSITION_Y), &touch.y_axis);
  ioctl(touch.fd, EVIOCGABS(ABS_MT_SLOT), &slots);
  if (touch.x_axis.maximum <= touch.x_axis.minimum) return fail("the touchscreen has no X range");
  if (touch.y_axis.maximum <= touch.y_axis.minimum) return fail("the touchscreen has no Y range");

  touch.has_slots = slots.maximum > 0;
  touch.traced = getenv("KOBO_TRACE_TOUCH") != NULL;
  if (touch.traced) {
    fprintf(stderr, "kobo: touch X %d..%d, Y %d..%d, slots %d\n", touch.x_axis.minimum, touch.x_axis.maximum,
            touch.y_axis.minimum, touch.y_axis.maximum, slots.maximum);
  }
  return true;
}

static int scale(int value, struct input_absinfo axis, int size) {
  return (value - axis.minimum) * (size - 1) / (axis.maximum - axis.minimum);
}

// Some panels number contacts by slot and end them with id -1. Others only send ids and end with BTN_TOUCH 0.
static void track_contact(int id) {
  if (id < 0) {
    if (touch.contact == touch.pointer) touch.pointer = NO_CONTACT;
    return;
  }

  if (!touch.has_slots) touch.contact = id;
  if (touch.pointer == NO_CONTACT) touch.pointer = touch.contact;
  if (touch.contact == touch.pointer) touch.named = true;
}

static void read_axis(const struct input_event *input) {
  bool is_pointer = touch.contact == touch.pointer;

  if (input->code == ABS_MT_SLOT) touch.contact = input->value;
  if (input->code == ABS_MT_TRACKING_ID) track_contact(input->value);
  if (input->code == ABS_MT_POSITION_X && is_pointer) touch.raw_x = input->value;
  if (input->code == ABS_MT_POSITION_Y && is_pointer) touch.raw_y = input->value;
}

static bool mouse_event(SDL_Event *event) {
  bool touching = touch.pointer != NO_CONTACT;
  if (!touching && !touch.pressed) return false;

  // The touch panel is mounted sideways: its X axis runs down the screen, its Y axis from right to left.
  // Those are the axes of a landscape canvas.
  int down = scale(touch.raw_x, touch.x_axis, HEIGHT);
  int from_right = scale(touch.raw_y, touch.y_axis, WIDTH);
  int x = is_landscape() ? down : WIDTH - 1 - from_right;
  int y = is_landscape() ? from_right : down;

  if (touching && touch.pressed) {
    event->type = SDL_MOUSEMOTION;
    event->motion.x = x;
    event->motion.y = y;
  } else {
    event->type = touching ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    event->button.button = SDL_BUTTON_LEFT;
    event->button.x = x;
    event->button.y = y;
  }
  touch.pressed = touching;

  if (touch.traced) {
    const char *phase = event->type == SDL_MOUSEMOTION ? "move" : touching ? "down" : "up";
    fprintf(stderr, "kobo: touch %s raw %d,%d -> screen %d,%d\n", phase, touch.raw_x, touch.raw_y, x, y);
  }
  return true;
}

static bool read_input(int fd, struct input_event *input) {
  if (read(fd, input, sizeof *input) != sizeof *input) return false;

  if (touch.traced) fprintf(stderr, "kobo: event type %u code %u value %d\n", input->type, input->code, input->value);
  return true;
}

static bool next_touch_event(SDL_Event *event) {
  struct input_event input;

  while (read_input(touch.fd, &input)) {
    bool lifted = input.type == EV_KEY && input.code == BTN_TOUCH && input.value == 0;
    bool lost = input.type == EV_SYN && input.code == SYN_DROPPED;
    bool frame_ended = input.type == EV_SYN && input.code == SYN_REPORT;

    if (input.type == EV_ABS) read_axis(&input);
    if (lifted || lost) touch.pointer = NO_CONTACT;
    if (!frame_ended) continue;

    // Without slots every frame names all contacts, so a pointer that is not named has lifted.
    if (!touch.has_slots && !touch.named) touch.pointer = NO_CONTACT;
    touch.named = false;
    if (mouse_event(event)) return true;
  }
  return false;
}

static bool power_button_pressed(void) {
  struct input_event input;

  while (read_input(power_fd, &input)) {
    if (input.type == EV_KEY && input.code == KEY_POWER && input.value == 1) return true;
  }
  return false;
}

static bool next_event(SDL_Event *event) {
  if (power_button_pressed()) {
    event->type = SDL_QUIT;
    return true;
  }
  return next_touch_event(event);
}

static void wait_for_input(void) {
  struct pollfd inputs[] = {{.fd = touch.fd, .events = POLLIN}, {.fd = power_fd, .events = POLLIN}};
  poll(inputs, 2, IDLE_POLL_MS);
}

// ---- SDL2 ------------------------------------------------------------------

int SDL_Init(Uint32 flags) {
  (void)flags;
  bool opened = open_screen() && open_inputs();
  return opened ? 0 : -1;
}

const char *SDL_GetError(void) {
  return error;
}

SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int width, int height, Uint32 flags) {
  (void)title, (void)x, (void)y, (void)flags;
  bool portrait = width == WIDTH && height == HEIGHT;
  bool landscape = width == HEIGHT && height == WIDTH;
  if (!portrait && !landscape) {
    fail("the canvas must be 1072x1448 or 1448x1072 at scale 1");
    return NULL;
  }

  canvas_width = width;
  canvas_height = height;
  return &window;
}

SDL_Renderer *SDL_CreateRenderer(SDL_Window *owner, int index, Uint32 flags) {
  (void)owner, (void)index, (void)flags;
  return &renderer;
}

SDL_Texture *SDL_CreateTexture(SDL_Renderer *owner, Uint32 format, int access, int width, int height) {
  (void)owner, (void)access, (void)width, (void)height;
  if (format != SDL_PIXELFORMAT_RGB565) {
    fail("the canvas must be RGB565");
    return NULL;
  }
  return &texture;
}

// The app also presents frames that are identical to the last one, so only rows that differ count as changed.
int SDL_UpdateTexture(SDL_Texture *target, const SDL_Rect *rect, const void *pixels, int pitch) {
  (void)target;
  size_t row_bytes = rect->w * sizeof *canvas;

  for (int row = 0; row < rect->h; row++) {
    SDL_Rect line = {rect->x, rect->y + row, rect->w, 1};
    uint16_t *old_pixels = &canvas[line.y * canvas_width + line.x];
    const char *new_pixels = (const char *)pixels + row * pitch;
    if (memcmp(old_pixels, new_pixels, row_bytes) == 0) continue;

    memcpy(old_pixels, new_pixels, row_bytes);
    changed = merge(changed, aligned_area(&line));
  }
  return 0;
}

// The main loop relies on this call to pace it, so it takes at least one frame.
// The app presents each changed rectangle on its own. SDL_PollEvent shows them all at once.
void SDL_RenderPresent(SDL_Renderer *target) {
  (void)target;
  if (is_empty(changed)) usleep(FRAME_MS * 1000);
}

// The app's main loop calls this before every frame and never stops looping. Once nothing has moved for
// a while, sleep here. The timeout keeps the app's own timers running.
int SDL_PollEvent(SDL_Event *event) {
  // The app gives all touches of one frame the position of the last one, so every tap gets its own frame.
  static bool lifted;
  if (lifted) {
    lifted = false;
    return 0;
  }

  show_ink();

  bool idle = now_ms() - last_activity_ms >= IDLE_AFTER_MS;
  if (idle) wait_for_input();
  if (!next_event(event)) return 0;

  last_activity_ms = now_ms();
  lifted = event->type == SDL_MOUSEBUTTONUP;
  return 1;
}

int SDL_GetRendererInfo(SDL_Renderer *target, SDL_RendererInfo *info) {
  (void)target;
  info->name = "Kobo E Ink";
  info->flags = SDL_RENDERER_PRESENTVSYNC;
  return 0;
}

Uint32 SDL_GetWindowFlags(SDL_Window *target) {
  (void)target;
  return SDL_WINDOW_SHOWN | SDL_WINDOW_INPUT_FOCUS;
}

Uint32 SDL_GetWindowID(SDL_Window *target) {
  (void)target;
  return 1;
}

void SDL_free(void *memory) {
  free(memory);
}

// The target calls these, but a single full-screen panel has nothing to do for them.
SDL_bool SDL_SetHint(const char *name, const char *value) { (void)name, (void)value; return SDL_TRUE; }
int SDL_RenderSetLogicalSize(SDL_Renderer *target, int width, int height) { (void)target, (void)width, (void)height; return 0; }
int SDL_RenderClear(SDL_Renderer *target) { (void)target; return 0; }
int SDL_RenderCopy(SDL_Renderer *target, SDL_Texture *source, const SDL_Rect *from, const SDL_Rect *to) { (void)target, (void)source, (void)from, (void)to; return 0; }
int SDL_SetWindowFullscreen(SDL_Window *target, Uint32 flags) { (void)target, (void)flags; return 0; }
void SDL_DestroyTexture(SDL_Texture *target) { (void)target; }
void SDL_ShowWindow(SDL_Window *target) { (void)target; }
void SDL_HideWindow(SDL_Window *target) { (void)target; }
void SDL_RaiseWindow(SDL_Window *target) { (void)target; }
void SDL_StartTextInput(void) {}
