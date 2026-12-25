// GeaStack calls this for Display.epaperFullRefresh(). It is linked into the app itself, because the app has
// an empty weak version that would win over one in a shared library.
void kobo_request_full_refresh(void);

void gea_epaper_full_refresh(void) {
  kobo_request_full_refresh();
}
