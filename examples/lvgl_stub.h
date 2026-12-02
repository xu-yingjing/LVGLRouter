#ifndef LVGL_STUB_H
#define LVGL_STUB_H

#include <stdbool.h>

/* Minimal stand-in for the LVGL object type. The router only ever holds
   opaque page-root pointers and toggles their visibility or deletes them, so
   the example can exercise the whole state machine without linking LVGL. */

typedef struct {
    int id;
    bool hidden;
    bool deleted;
} lv_obj_t;

void lv_obj_set_hidden(lv_obj_t *obj, bool en);

void lv_obj_delete(lv_obj_t *obj);

#endif
